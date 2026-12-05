#ifndef MEMORY_H
#define MEMORY_H

#define PAGE_SIZE 100   /* taille d'une page = taille d'un cadre (octets) */
#define MAX_FRAMES 10   /* maximum de cadres saisissables                 */
#define TLB_SIZE  2     /* nombre d'entrees dans la TLB                   */
#define TLB_NS    10    /* temps d'acces a la TLB (ns)                    */
#define MEM_NS    100   /* temps d'acces a la memoire (ns)                */

typedef enum { FIFO, LRU, OPTIMAL } Algo;

/* Simule une suite d'adresses logiques avec l'algo choisi, retourne les defauts */
int  memory_run(Algo algo, const int *addr, int n);
/* Menu interactif : FIFO / LRU / Optimal / comparaison */
void memory_menu(void);

#endif