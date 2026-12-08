#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define C_RST  "\033[0m"
#define C_BOLD "\033[1m"
#define C_DIM  "\033[2m"
#define C_RED  "\033[1;31m"
#define C_GRN  "\033[1;32m"
#define C_YEL  "\033[1;33m"
#define C_BLU  "\033[1;34m"
#define C_MAG  "\033[1;35m"
#define C_CYN  "\033[1;36m"

#define MAX_REF    128
#define MAX_FRAMES 32
#define MAX_TLB    16
#define TLB_NS     10.0
#define MEM_NS     100.0

typedef enum { ALGO_FIFO = 1, ALGO_LRU = 2, ALGO_OPT = 3 } AlgoType;

static const char *algo_titre(AlgoType a) {
    return a == ALGO_FIFO ? "FIFO" : (a == ALGO_LRU ? "LRU" : "OPTIMAL");
}

/* Le PC (CPU) genere une suite d'adresses logiques realiste avec localite */
static void generer_adresses_pc(int addr[], int n, int page_sz) {
    static unsigned int seed = 0x5E514E05u;
    int max_pages = 8;
    int cur_page = 1;

    for (int i = 0; i < n; i++) {
        seed = seed * 1664525u + 1013904223u;
        if (i % 3 != 0) {
            cur_page = (int)((seed >> 24) % (unsigned int)max_pages);
        }
        seed = seed * 1664525u + 1013904223u;
        int offset = (int)((seed >> 16) % (unsigned int)page_sz);
        addr[i] = cur_page * page_sz + offset;
    }
}

static int simuler(AlgoType algo, const int addr[], int n, int page_sz, int num_frames, int tlb_sz) {
    int frames[MAX_FRAMES], age[MAX_FRAMES];
    int tlb_p[MAX_TLB], tlb_f[MAX_TLB], tlb_age[MAX_TLB], tlb_count = 0, tlb_tick = 0;
    int faults = 0, hits = 0, fifo_ptr = 0;

    for (int f = 0; f < num_frames; f++) { frames[f] = -1; age[f] = 0; }
    for (int k = 0; k < tlb_sz; k++) { tlb_p[k] = -1; tlb_f[k] = -1; tlb_age[k] = 0; }

    printf(C_BLU "\n╔══════════════════════════════════════════════════════════════════════════════╗\n"
                 "║  " C_BOLD C_CYN "GESTION MEMOIRE ESINOS" C_RST C_BLU " │ Algo: " C_BOLD C_YEL "%-7s" C_RST C_BLU
                 " │ Cadres: %-2d │ Page: %-3d o │ TLB: %-2d ║\n"
                 "╠════╦════════╦══════╦══════╦════════╦════════╦════════╦══════════════════════╣\n"
                 "║ t  ║ Logiq  ║ Page ║ Off  ║  TLB   ║ Table  ║ Physiq ║ Etat des Cadres      ║\n"
                 "╠════╬════════╬══════╬══════╬════════╬════════╬════════╬══════════════════════╣\n" C_RST,
           algo_titre(algo), num_frames, page_sz, tlb_sz);

    for (int t = 0; t < n; t++) {
        int page = addr[t] / page_sz;
        int off  = addr[t] % page_sz;
        int frame = -1, tlb_hit = 0, pt_hit = 0;

        for (int k = 0; k < tlb_count; k++) {
            if (tlb_p[k] == page) { frame = tlb_f[k]; tlb_hit = 1; tlb_age[k] = ++tlb_tick; break; }
        }
        if (tlb_hit) {
            hits++;
        } else {
            for (int f = 0; f < num_frames; f++) {
                if (frames[f] == page) { frame = f; pt_hit = 1; break; }
            }
            if (!pt_hit) {
                faults++;
/////////FIFO
                int victim = -1;
                for (int f = 0; f < num_frames; f++) if (frames[f] == -1) { victim = f; break; }
                if (victim == -1) {
                    if (algo == ALGO_FIFO) {
                        victim = fifo_ptr;
                        fifo_ptr = (fifo_ptr + 1) % num_frames;
////////////LRU
                    } else if (algo == ALGO_LRU) {
                        victim = 0;
                        for (int f = 1; f < num_frames; f++) if (age[f] < age[victim]) victim = f;
//////////// OPTIMAL
                    } else {
                        int farthest = -1;
                        for (int f = 0; f < num_frames; f++) {
                            int next_use = n + 1;
                            for (int k = t + 1; k < n; k++) {
                                if (addr[k] / page_sz == frames[f]) { next_use = k; break; }
                            }
                            if (next_use > farthest) { farthest = next_use; victim = f; }
                        }
                    }
                }
                frames[victim] = page;
                frame = victim;
            }
            if (tlb_sz > 0) {
                int slot = -1;
                for (int k = 0; k < tlb_count; k++) if (tlb_p[k] == page) { slot = k; break; }
                if (slot == -1) {
                    if (tlb_count < tlb_sz) slot = tlb_count++;
                    else {
                        slot = 0;
                        for (int k = 1; k < tlb_sz; k++) if (tlb_age[k] < tlb_age[slot]) slot = k;
                    }
                }
                tlb_p[slot] = page;
                tlb_f[slot] = frame;
                tlb_age[slot] = ++tlb_tick;
            }
        }

        for (int f = 0; f < num_frames; f++) {
            if (frames[f] != -1) {
                if (algo == ALGO_LRU && f == frame) age[f] = t + 1;
                else if (algo == ALGO_FIFO && !pt_hit && f == frame) age[f] = t + 1;
                else if (age[f] == 0) age[f] = t + 1;
            }
        }

        int phys = frame * page_sz + off;
        const char *tlb_str   = tlb_hit ? (C_GRN "  HIT " C_RST) : (C_RED " MISS " C_RST);
        const char *table_str = tlb_hit ? (C_DIM "  -   " C_RST) : (pt_hit ? (C_GRN "  HIT " C_RST) : (C_YEL " FAULT" C_RST));

        printf(C_BLU "║" C_RST " %-2d " C_BLU "║" C_RST " %6d " C_BLU "║" C_RST " %4d " C_BLU "║" C_RST " %4d "
               C_BLU "║" C_RST " %s " C_BLU "║" C_RST " %s " C_BLU "║" C_RST " " C_CYN "%6d" C_RST " " C_BLU "║" C_RST " [",
               t, addr[t], page, off, tlb_str, table_str, phys);
        for (int f = 0; f < num_frames; f++) {
            if (frames[f] == -1) printf(C_DIM " - " C_RST);
            else if (f == frame && !tlb_hit && !pt_hit) printf(C_RED "%2d " C_RST, frames[f]);
            else if (f == frame) printf(C_GRN "%2d " C_RST, frames[f]);
            else printf("%2d ", frames[f]);
        }
        printf("]" C_BLU " ║\n" C_RST);
    }

    double h_rate = (n > 0) ? ((double)hits / n) : 0.0;
    double eat = h_rate * (TLB_NS + MEM_NS) + (1.0 - h_rate) * (TLB_NS + 2.0 * MEM_NS);

    printf(C_BLU "╚════╩════════╩══════╩══════╩════════╩════════╩════════╩══════════════════════╝\n" C_RST);
    printf(C_MAG "  ▶ Defauts de page : " C_BOLD C_RED "%d/%d" C_RST C_MAG "   │   "
           C_GRN "Taux TLB : " C_BOLD "%.1f%%" C_RST C_MAG "   │   "
           C_CYN "EAT : " C_BOLD "%.1f ns" C_RST "\n\n",
           faults, n, h_rate * 100.0, eat);
    return faults;
}

void memory_menu(void) {
    int choix = 0, n = 0, page_sz = 100, num_frames = 4, tlb_sz = 2;
    int addr[MAX_REF];

    printf(C_YEL "  Nombre de references (1..%d): " C_RST, MAX_REF);
    if (scanf("%d", &n) != 1 || n <= 0) {
        while (getchar() != '\n');
        printf(C_RED "  Valeur invalide.\n" C_RST);
        return;
    }
    if (n > MAX_REF) n = MAX_REF;

    printf(C_YEL "  Nombre de cadres physiques (1..%d): " C_RST, MAX_FRAMES);
    scanf("%d", &num_frames);
    if (num_frames < 1) num_frames = 1;
    if (num_frames > MAX_FRAMES) num_frames = MAX_FRAMES;

    printf(C_YEL "  Taille de page (ex: 100): " C_RST);
    scanf("%d", &page_sz);
    if (page_sz <= 0) page_sz = 100;

    printf(C_YEL "  Taille du TLB (0..%d): " C_RST, MAX_TLB);
    scanf("%d", &tlb_sz);
    if (tlb_sz < 0) tlb_sz = 0;
    if (tlb_sz > MAX_TLB) tlb_sz = MAX_TLB;

    generer_adresses_pc(addr, n, page_sz);

    printf(C_CYN "\n  [1] FIFO   [2] LRU   [3] Optimal   [4] Comparer les 3\n" C_RST);
    printf(C_YEL "  Choix: " C_RST);
    scanf("%d", &choix);

    if (choix >= 1 && choix <= 3) {
        simuler((AlgoType)choix, addr, n, page_sz, num_frames, tlb_sz);
    } else if (choix == 4) {
        int f_fifo = simuler(ALGO_FIFO, addr, n, page_sz, num_frames, tlb_sz);
        int f_lru  = simuler(ALGO_LRU,  addr, n, page_sz, num_frames, tlb_sz);
        int f_opt  = simuler(ALGO_OPT,  addr, n, page_sz, num_frames, tlb_sz);
        printf(C_BOLD C_MAG "=== COMPARAISON GLOBALE (Defauts de page) ===\n" C_RST);
        printf("  FIFO : %s%d%s   |   LRU : %s%d%s   |   OPTIMAL : %s%d%s\n\n",
               C_YEL, f_fifo, C_RST, C_CYN, f_lru, C_RST, C_GRN, f_opt, C_RST);
    } else {
        printf(C_RED "  Choix invalide.\n" C_RST);
    }
}
