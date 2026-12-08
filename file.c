#include "file.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

#define C_RST   "\033[0m"
#define C_BOLD  "\033[1m"
#define C_DIM   "\033[2m"
#define C_RED   "\033[1;31m"
#define C_GRN   "\033[1;32m"
#define C_YEL   "\033[1;33m"
#define C_BLU   "\033[1;34m"
#define C_MAG   "\033[1;35m"
#define C_CYN   "\033[1;36m"
#define FS_MAGIC 0x4553494E

static const char *mode_tag(int m) {
    return m == FS_ALLOC_CONTIGUOUS ? C_GRN "CONTIGUE" C_RST
         : (m == FS_ALLOC_INDEXED   ? C_YEL "INDEXEE " C_RST : C_CYN "DIRECTE " C_RST);
}
static int blocks_needed(int len) { int n = (len + FS_BLOCK_SIZE - 1) / FS_BLOCK_SIZE; return n < 1 ? 1 : n; }
static int sync_disk(const esinos_fs_t *fs) {
    FILE *f = fopen(FS_DISK_PATH, "wb"); if (!f) return -1;
    size_t w = fwrite(fs, sizeof(esinos_fs_t), 1, f); fclose(f); return w == 1 ? 0 : -1;
}
//// ALLOCATION DIRECTE 
static int alloc_block(esinos_fs_t *fs) {
    for (int i = 1; i < fs->num_blocks; i++)
        if (!fs->block_used[i]) { fs->block_used[i] = 1; memset(fs->blocks[i], 0, FS_BLOCK_SIZE); return i; }
    return -1;
}
//////ALLOCATION CONTIGUE
static int alloc_contiguous(esinos_fs_t *fs, int n) {
    for (int i = 1; i <= fs->num_blocks - n; i++) {
        int ok = 1;
        for (int j = 0; j < n; j++) if (fs->block_used[i + j]) { ok = 0; break; }
        if (ok) {
            for (int j = 0; j < n; j++) { fs->block_used[i + j] = 1; memset(fs->blocks[i + j], 0, FS_BLOCK_SIZE); }
            return i;
        }
    }
    return -1;
}
static void free_blocks(esinos_fs_t *fs, fs_inode_t *in) {
    int nb = blocks_needed(in->size);
    if (in->mode == FS_ALLOC_CONTIGUOUS && in->start_block > 0)
        for (int j = 0; j < nb; j++) fs->block_used[in->start_block + j] = 0;
    else if (in->mode == FS_ALLOC_INDEXED && in->index_block > 0) {
        int *idx = (int *)fs->blocks[in->index_block];
        for (int j = 0; j < nb; j++) if (idx[j] > 0) fs->block_used[idx[j]] = 0;
        fs->block_used[in->index_block] = 0;
    } else if (in->mode == FS_ALLOC_DIRECT)
        for (int j = 0; j < FS_DIRECT_PTRS; j++) if (in->direct[j] > 0) fs->block_used[in->direct[j]] = 0;
}
static void write_chunks(esinos_fs_t *fs, const fs_inode_t *in, const char *data, int len, int nb) {
    for (int j = 0; j < nb; j++) {
        int blk = (in->mode == FS_ALLOC_CONTIGUOUS) ? (in->start_block + j)
                : (in->mode == FS_ALLOC_INDEXED)    ? ((const int *)fs->blocks[in->index_block])[j]
                : in->direct[j];
        int off = j * FS_BLOCK_SIZE, cpy = len - off > FS_BLOCK_SIZE ? FS_BLOCK_SIZE : len - off;
        if (cpy > 0) memcpy(fs->blocks[blk], data + off, (size_t)cpy);
    }
}
static int owner_of_block(const esinos_fs_t *fs, int b, int *is_idx) {
    *is_idx = 0;
    for (int i = 0; i < fs->num_inodes; i++) {
        const fs_inode_t *in = &fs->inodes[i];
        if (!in->used) continue;
        int nb = blocks_needed(in->size);
        if (in->mode == FS_ALLOC_CONTIGUOUS && b >= in->start_block && b < in->start_block + nb) return i;
        if (in->mode == FS_ALLOC_INDEXED) {
            if (b == in->index_block) { *is_idx = 1; return i; }
            const int *idx = (const int *)fs->blocks[in->index_block];
            for (int j = 0; j < nb; j++) if (idx[j] == b) return i;
        }
        if (in->mode == FS_ALLOC_DIRECT)
            for (int j = 0; j < FS_DIRECT_PTRS; j++) if (in->direct[j] == b) return i;
    }
    return -1;
}
//////FORMATAGE DE DISQUE VIRTUEL
int fs_format(esinos_fs_t *fs) {
    memset(fs, 0, sizeof(esinos_fs_t));
    fs->magic = FS_MAGIC; fs->num_blocks = FS_MAX_BLOCKS; fs->block_size = FS_BLOCK_SIZE; fs->num_inodes = FS_MAX_FILES;
    fs->block_used[0] = 1;
    printf(C_CYN "⚡ [ESINOS-FS] Disque formate (4 Ko) | Zone Inodes @ offset +%zuB\n" C_RST, offsetof(esinos_fs_t, inodes));
    return sync_disk(fs);
}
int fs_init(esinos_fs_t *fs, const char *path) {
    FILE *f = fopen(path, "rb");
    if (f && fread(fs, sizeof(esinos_fs_t), 1, f) == 1 && fs->magic == FS_MAGIC) {
        fclose(f);
        printf(C_GRN "✔ [ESINOS-FS] Disque '%s' monte | Zone Inodes @ +%zuB\n" C_RST, path, offsetof(esinos_fs_t, inodes));
        return 0;
    }
    if (f) fclose(f);
    return fs_format(fs);
}
////// creation de fichiers
int fs_create_file(esinos_fs_t *fs, const char *name, const char *data) {
    if (!fs || !name || !name[0] || !data) return -1;
    fs_delete_file(fs, name);
    int slot = -1;
    for (int i = 0; i < fs->num_inodes; i++) if (!fs->inodes[i].used) { slot = i; break; }
    if (slot < 0) return -1;
    int mode = FS_ALLOC_DIRECT, len = (int)strlen(data), nb = blocks_needed(len);
    printf(C_YEL "⚙ Strategie d'allocation [0=Contigue | 1=Indexee | 2=Directe]: " C_RST);
    if (scanf("%d", &mode) != 1) { while (getchar() != '\n'); mode = FS_ALLOC_DIRECT; }
    while (getchar() != '\n');
    if (mode < FS_ALLOC_CONTIGUOUS || mode > FS_ALLOC_DIRECT) mode = FS_ALLOC_DIRECT;
    if (mode == FS_ALLOC_DIRECT && nb > FS_DIRECT_PTRS) mode = FS_ALLOC_INDEXED;
    fs_inode_t *in = &fs->inodes[slot];
    memset(in, 0, sizeof(fs_inode_t));
    in->used = 1; in->size = len; in->mode = mode; snprintf(in->name, FS_NAME_LEN, "%s", name);
    if (mode == FS_ALLOC_CONTIGUOUS) {
        if ((in->start_block = alloc_contiguous(fs, nb)) < 0) { in->used = 0; return -1; }
////ALLOCATION INDEXEE
    } else if (mode == FS_ALLOC_INDEXED) {
        if ((in->index_block = alloc_block(fs)) < 0) { in->used = 0; return -1; }
        int *idx = (int *)fs->blocks[in->index_block];
        for (int j = 0; j < nb; j++) if ((idx[j] = alloc_block(fs)) < 0) { free_blocks(fs, in); in->used = 0; return -1; }
    } else {
        for (int j = 0; j < nb; j++) if ((in->direct[j] = alloc_block(fs)) < 0) { free_blocks(fs, in); in->used = 0; return -1; }
    }
    write_chunks(fs, in, data, len, nb); sync_disk(fs);
    fs_print_inode_table(fs);
    return slot;
}
///LECTURE DE FICHIERS
int fs_read_file(const esinos_fs_t *fs, const char *name, char *out, int max_len) {
    if (!fs || !name || !out || max_len <= 0) return -1;
    for (int i = 0; i < fs->num_inodes; i++) {
        const fs_inode_t *in = &fs->inodes[i];
        if (!in->used || strcmp(in->name, name) != 0) continue;
        int to_copy = in->size < max_len - 1 ? in->size : max_len - 1, pos = 0, j = 0;
        while (pos < to_copy) {
            int blk = (in->mode == FS_ALLOC_CONTIGUOUS) ? (in->start_block + j)
                    : (in->mode == FS_ALLOC_INDEXED)    ? ((const int *)fs->blocks[in->index_block])[j] : in->direct[j];
            int chunk = to_copy - pos > FS_BLOCK_SIZE ? FS_BLOCK_SIZE : to_copy - pos;
            memcpy(out + pos, fs->blocks[blk], (size_t)chunk); pos += chunk; j++;
        }
        out[pos] = '\0';
        printf(C_CYN "\n┌─ LECTURE INODE #%02d (%s) ─────────────────────────────\n" C_RST, i, mode_tag(in->mode));
        return pos;
    }
    return -1;
}
/////// SUPPRIMER UN FICHIER 
int fs_delete_file(esinos_fs_t *fs, const char *name) {
    if (!fs || !name) return -1;
    for (int i = 0; i < fs->num_inodes; i++)
        if (fs->inodes[i].used && strcmp(fs->inodes[i].name, name) == 0) {
            free_blocks(fs, &fs->inodes[i]); fs->inodes[i].used = 0; sync_disk(fs); return 0;
        }
    return -1;
}
////////// TABLE DES INODES 
void fs_print_inode_table(const esinos_fs_t *fs) {
    const char *pal[6] = {C_GRN, C_CYN, C_YEL, C_MAG, C_BLU, C_RED};
    int used_b = 0;
    for (int b = 0; b < fs->num_blocks; b++) if (fs->block_used[b]) used_b++;
    int pct = (used_b * 100) / fs->num_blocks, bars = (pct * 20) / 100;
    printf(C_MAG "\n╔══════════════════════════════════════════════════════════════════╗\n"
                 "║  " C_BOLD "TABLE DES INODES ESINOS" C_RST C_MAG "  │  Offset Disque: +%03zu octets         ║\n"
                 "╠═══════╦════════════════╦════════╦══════════╦═════════════════════╣\n"
                 "║ INODE ║ NOM DU FICHIER ║ TAILLE ║   MODE   ║ POINTEURS / BLOCS   ║\n"
                 "╠═══════╬════════════════╬════════╬══════════╬═════════════════════╣\n" C_RST, offsetof(esinos_fs_t, inodes));
    for (int i = 0; i < fs->num_inodes; i++) {
        const fs_inode_t *in = &fs->inodes[i];
        if (!in->used) continue;
        printf(C_MAG "║" C_RST " %s#%02d" C_RST "   " C_MAG "║" C_RST " %-14s " C_MAG "║" C_RST " %4d o " C_MAG "║" C_RST " %s " C_MAG "║" C_RST " ",
               pal[i % 6], i, in->name, in->size, mode_tag(in->mode));
        if (in->mode == FS_ALLOC_CONTIGUOUS) printf("start=%02d..%02d        " C_MAG "║\n" C_RST, in->start_block, in->start_block + blocks_needed(in->size) - 1);
        else if (in->mode == FS_ALLOC_INDEXED) printf("idx_blk=#%02d         " C_MAG "║\n" C_RST, in->index_block);
        else printf("dir=[%02d,%02d,%02d,%02d]  " C_MAG "║\n" C_RST, in->direct[0], in->direct[1], in->direct[2], in->direct[3]);
    }
    printf(C_MAG "╚═══════╩════════════════╩════════╩══════════╩═════════════════════╝\n" C_RST);
    printf(C_BOLD "Occupation Disque : " C_GRN "[");
    for (int k = 0; k < 20; k++) printf(k < bars ? "█" : C_DIM "░" C_RST C_GRN);
    printf("] %d%% (%d/%d blocs)\n" C_RST, pct, used_b, fs->num_blocks);
    for (int b = 0; b < fs->num_blocks; b++) {
        int is_idx = 0, own = owner_of_block(fs, b, &is_idx);
        if (b == 0) printf(C_MAG "[SB]" C_RST);
        else if (own >= 0 && is_idx) printf("%s[IX]" C_RST, pal[own % 6]);
        else if (own >= 0) printf("%s[%02d]" C_RST, pal[own % 6], own);
        else printf(C_DIM "[··]" C_RST);
        if ((b + 1) % 16 == 0) printf("\n");
    }
}
