#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ordonnanceur.h"
#include "Memory.h"
#include "file.h"

#define BLUE    "\033[1;34m"
#define CYAN    "\033[1;36m"
#define GREEN   "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define RED     "\033[1;31m"
#define RESET   "\033[0m"

static void vider_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

static void saisir_processus(Process p[], int *n) {
    int nb = 0;
    printf(CYAN "\n  Nombre de processus (1..%d): " RESET, MAX);
    if (scanf("%d", &nb) != 1 || nb < 1) {
        vider_buffer();
        printf(RED "  Nombre invalide.\n" RESET);
        return;
    }
    if (nb > MAX) nb = MAX;

    for (int i = 0; i < nb; i++) {
        p[i].pid = i + 1;
        printf("\n" CYAN "  === Processus P%d ===" RESET "\n", i + 1);
        printf("  Temps d'arrivee (Arrival): ");
        scanf("%d", &p[i].arrival);
        printf("  Temps CPU (Burst):         ");
        scanf("%d", &p[i].burst);
        printf("  Priorite:                  ");
        scanf("%d", &p[i].priority);
    }
    *n = nb;
    printf(GREEN "\n  ✔ %d processus enregistres en memoire.\n" RESET, *n);
}

static void afficher_processus(const Process p[], int n) {
    if (n <= 0) {
        printf(YELLOW "\n  Aucun processus enregistre pour le moment.\n" RESET);
        return;
    }
    printf(BLUE "\n  ┌──────╦═════════╦═══════╦══════════╗\n"
                "  │ PID  ║ Arrivee ║ Burst ║ Priorite ║\n"
                "  ╞══════╬═════════╬═══════╬══════════╣\n" RESET);
    for (int i = 0; i < n; i++) {
        printf(BLUE "  │" RESET " P%-3d " BLUE "║" RESET "   %3d   " BLUE "║" RESET "  %3d  " BLUE "║" RESET "   %4d   " BLUE "║\n" RESET,
               p[i].pid, p[i].arrival, p[i].burst, p[i].priority);
    }
    printf(BLUE "  └──────╩═════════╩═══════╩══════════╝\n" RESET);
}

static void menu_ordonnanceur(Process p[], int *n) {
    int choix = -1;

    if (*n == 0) {
        saisir_processus(p, n);
        if (*n == 0) return;
    }

    while (choix != 0) {
        afficher_processus(p, *n);
        printf(BLUE "\n----- ORDONNANCEMENT -----\n" RESET);
        printf(GREEN "  [1] " RESET "FCFS (First Come, First Served)\n");
        printf(GREEN "  [2] " RESET "SJF (Shortest Job First)\n");
        printf(GREEN "  [3] " RESET "Round Robin (Quantum)\n");
        printf(GREEN "  [4] " RESET "Priority (Priorite)\n");
        printf(CYAN  "  [5] " RESET "Modifier / resaisir les processus\n");
        printf(GREEN "  [0] " RESET "Retour au menu principal\n");
        printf(YELLOW "\n  Votre choix: " RESET);

        if (scanf("%d", &choix) != 1) {
            vider_buffer();
            printf(RED "  Choix invalide.\n" RESET);
            continue;
        }

        switch (choix) {
            case 1:
                fcfs(p, *n);
                break;
            case 2:
                sjf(p, *n);
                break;
            case 3: {
                int quantum = 2;
                printf("  Quantum: ");
                scanf("%d", &quantum);
                if (quantum < 1) quantum = 1;
                rr(p, *n, quantum);
                break;
            }
            case 4:
                priority(p, *n);
                break;
            case 5:
                saisir_processus(p, n);
                break;
            case 0:
                break;
            default:
                printf(RED "  Choix invalide.\n" RESET);
        }
    }
}

static void menu_filesystem(esinos_fs_t *fs) {
    int choix = -1;
    char nom[FS_NAME_LEN + 1];
    char contenu[4096];

    while (choix != 0) {
        printf(BLUE "\n----- GESTION DE FICHIERS (BONUS) -----\n" RESET);
        printf(GREEN "  [1] " RESET "Creer un fichier\n");
        printf(GREEN "  [2] " RESET "Lire un fichier\n");
        printf(GREEN "  [3] " RESET "Supprimer un fichier\n");
        printf(GREEN "  [4] " RESET "Afficher la table des inodes\n");
        printf(GREEN "  [5] " RESET "Formater le disque virtuel\n");
        printf(GREEN "  [0] " RESET "Retour au menu principal\n");
        printf(YELLOW "\n  Votre choix: " RESET);

        if (scanf("%d", &choix) != 1) {
            vider_buffer();
            continue;
        }
        vider_buffer();

        switch (choix) {
            case 1:
                printf("Nom du fichier: ");
                if (fgets(nom, sizeof(nom), stdin)) {
                    nom[strcspn(nom, "\n")] = '\0';
                    printf("Contenu: ");
                    if (fgets(contenu, sizeof(contenu), stdin)) {
                        contenu[strcspn(contenu, "\n")] = '\0';
                        if (fs_create_file(fs, nom, contenu) >= 0)
                            printf(GREEN "Fichier '%s' cree.\n" RESET, nom);
                        else
                            printf(RED "Erreur creation fichier.\n" RESET);
                    }
                }
                break;
            case 2:
                printf("Nom du fichier a lire: ");
                if (fgets(nom, sizeof(nom), stdin)) {
                    nom[strcspn(nom, "\n")] = '\0';
                    if (fs_read_file(fs, nom, contenu, sizeof(contenu)) >= 0)
                        printf("Contenu: %s\n", contenu);
                    else
                        printf(RED "Fichier introuvable.\n" RESET);
                }
                break;
            case 3:
                printf("Nom du fichier a supprimer: ");
                if (fgets(nom, sizeof(nom), stdin)) {
                    nom[strcspn(nom, "\n")] = '\0';
                    if (fs_delete_file(fs, nom) == 0)
                        printf(GREEN "Fichier '%s' supprime.\n" RESET, nom);
                    else
                        printf(RED "Erreur suppression.\n" RESET);
                }
                break;
            case 4:
                fs_print_inode_table(fs);
                break;
            case 5:
                if (fs_format(fs) == 0)
                    printf(GREEN "Disque virtuel formate.\n" RESET);
                break;
            case 0:
                break;
            default:
                printf(RED "Choix invalide.\n" RESET);
        }
    }
}

int main(void) {
    int menu = -1;
    Process proc[MAX];
    int nb_proc = 0;

    esinos_fs_t fs;
    fs_init(&fs, FS_DISK_PATH);

    do {
        printf("\n");
        printf(BLUE "====================================\n" RESET);
        printf(BLUE "             PROJET ESINOS          \n" RESET);
        printf(BLUE "====================================\n" RESET);

        printf(CYAN "  [1] " RESET "Gestion de processus\n");
        printf(CYAN "  [2] " RESET "Gestion de memoire\n");
        printf(CYAN "  [3] " RESET "Gestion de fichiers (bonus)\n");
        printf(CYAN "  [0] " RESET "Quitter\n");

        printf(YELLOW "\n  Votre choix: " RESET);
        if (scanf("%d", &menu) != 1) {
            vider_buffer();
            printf(RED "\nChoix invalide.\n" RESET);
            continue;
        }

        if (menu == 1) {
            menu_ordonnanceur(proc, &nb_proc);
        } else if (menu == 2) {
            printf(BLUE "\n----- GESTION DE MEMOIRE -----\n" RESET);
            memory_menu();
        } else if (menu == 3) {
            menu_filesystem(&fs);
        } else if (menu != 0) {
            printf(RED "\nChoix invalide.\n" RESET);
        }

    } while (menu != 0);

    printf(GREEN "\nFermeture de eSINOS...\n" RESET);
    return 0;
}