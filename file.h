#ifndef ESINOS_FILE_H
#define ESINOS_FILE_H

#define FS_DISK_PATH    "esinos.disk"
#define FS_MAX_FILES    16
#define FS_MAX_BLOCKS   64
#define FS_BLOCK_SIZE   64
#define FS_NAME_LEN     24
#define FS_DIRECT_PTRS  4

typedef enum {
    FS_ALLOC_CONTIGUOUS = 0,
    FS_ALLOC_INDEXED    = 1,
    FS_ALLOC_DIRECT     = 2
} fs_alloc_mode_t;

typedef struct {
    int used, size, mode, start_block, index_block, direct[FS_DIRECT_PTRS];
    char name[FS_NAME_LEN];
} fs_inode_t;

typedef struct {
    unsigned int magic;
    int num_blocks, block_size, num_inodes;
    unsigned char block_used[FS_MAX_BLOCKS];
    fs_inode_t inodes[FS_MAX_FILES];
    unsigned char blocks[FS_MAX_BLOCKS][FS_BLOCK_SIZE];
} esinos_fs_t;

int  fs_init(esinos_fs_t *fs, const char *path);
int  fs_format(esinos_fs_t *fs);
int  fs_create_file(esinos_fs_t *fs, const char *name, const char *data);
int  fs_read_file(const esinos_fs_t *fs, const char *name, char *out, int max_len);
int  fs_delete_file(esinos_fs_t *fs, const char *name);
void fs_print_inode_table(const esinos_fs_t *fs);

#endif