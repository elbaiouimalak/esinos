#include <stdio.h>
#include "ordonnanceur.h"

#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define DIM     "\033[2m"
#define RED     "\033[1;31m"
#define GREEN   "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define BLUE    "\033[1;34m"
#define MAGENTA "\033[1;35m"
#define CYAN    "\033[1;36m"
#define BRED    "\033[0;31m"

static const char* couleur_pid(int pid) {
    switch (pid) {
        case 1:  return RED;
        case 2:  return GREEN;
        case 3:  return YELLOW;
        case 4:  return BLUE;
        case 5:  return MAGENTA;
        case 6:  return CYAN;
        case 7:  return BRED;
        default: return RESET;
    }
}

void afficher(Process p[], int n, int completion[], int timeline[], int total_time, const char *algo_name, const char *algo_desc) {
    int totalW = 0, totalT = 0;

    printf(BLUE "\n╔══════════════════════════════════════════════════════════════════════╗\n"
                "║  " BOLD CYAN "GANTT & ANALYSE" RESET BLUE " │ " BOLD YELLOW "%-10s" RESET BLUE " │ %-36s║\n"
                "╚══════════════════════════════════════════════════════════════════════╝\n" RESET,
           algo_name, algo_desc);

    printf(BOLD "Diagramme de Gantt (pas de 1 unite de temps) :\n" RESET);

    // 1. Ligne des temps
    printf("        ");
    for (int t = 0; t <= total_time; t++) {
        printf(DIM "%-4d" RESET, t);
    }
    printf("\n");

    // 2. Bordure superieure
    printf("        ");
    for (int t = 0; t < total_time; t++) {
        printf("+---");
    }
    printf("+\n");

    // 3. Ligne des processus avec couleur par PID
    printf("        ");
    for (int t = 0; t < total_time; t++) {
        if (timeline[t] == -1) {
            printf(DIM "|   " RESET);
        } else {
            const char *col = couleur_pid(timeline[t]);
            printf("|%s" BOLD "P%-2d" RESET, col, timeline[t]);
        }
    }
    printf("|\n");

    // 4. Bordure inferieure
    printf("        ");
    for (int t = 0; t < total_time; t++) {
        printf("+---");
    }
    printf("+\n");
    printf(DIM "        (cases vides = CPU inactif / en attente d'arrivee)\n\n" RESET);

    // 5. Tableau des resultats encadre
    printf(MAGENTA "┌───────────╦═════════╦═══════╦══════╦═════════╦═════════╗\n"
                   "│ Processus ║ Arrivee ║ Duree ║ Fin  ║ Attente ║ Sejour  ║\n"
                   "╞═══════════╬═════════╬═══════╬══════╬═════════╬═════════╣\n" RESET);

    int fin_list[MAX], sejour_list[MAX], attente_list[MAX];

    for (int i = 0; i < n; i++) {
        int fin = completion[p[i].pid];
        int sejour = fin - p[i].arrival;
        int attente = sejour - p[i].burst;

        fin_list[i] = fin;
        sejour_list[i] = sejour;
        attente_list[i] = attente;

        const char *col = couleur_pid(p[i].pid);
        printf(MAGENTA "│" RESET " %s" BOLD "P%-8d" RESET MAGENTA "║" RESET
               "   %3d   " MAGENTA "║" RESET
               "  %3d  " MAGENTA "║" RESET
               "  %3d " MAGENTA "║" RESET
               "   %3d   " MAGENTA "║" RESET
               "   %3d   " MAGENTA "║\n" RESET,
               col, p[i].pid, p[i].arrival, p[i].burst, fin, attente, sejour);

        totalW += attente;
        totalT += sejour;
    }

    printf(MAGENTA "└───────────╩═════════╩═══════╩══════╩═════════╩═════════╝\n\n" RESET);
// cast: int /float 
    float moy_attente = (float)totalW / n;
    float moy_sejour = (float)totalT / n;

    printf(GREEN "  ▶ Attente moyenne : " BOLD "%.2f" RESET GREEN "   │   " RESET
           CYAN "▶ Sejour moyen : " BOLD "%.2f" RESET "\n\n", moy_attente, moy_sejour);

    // 6. Formules avec les chiffres par processus
    printf(BOLD "Detail des calculs :" RESET " Sejour = Fin - Arrivee  ;  Attente = Sejour - Duree\n");
    for (int i = 0; i < n; i++) {
        const char *col = couleur_pid(p[i].pid);
        printf("  %sP%d" RESET " : Sejour = %d - %d = " BOLD "%d" RESET " ; Attente = %d - %d = " BOLD "%d" RESET "\n",
               col, p[i].pid,
               fin_list[i], p[i].arrival, sejour_list[i],
               sejour_list[i], p[i].burst, attente_list[i]);
    }

    // 7. Moyennes detaillees avec les chiffres
    printf("\n" BOLD "Moyennes :" RESET "\n");
    printf("  Attente = (");
    for (int i = 0; i < n; i++) {
        printf("%d%s", attente_list[i], (i < n - 1) ? "+" : "");
    }
    printf(")/%d = " GREEN BOLD "%.2f" RESET "\n", n, moy_attente);

    printf("  Sejour  = (");
    for (int i = 0; i < n; i++) {
        printf("%d%s", sejour_list[i], (i < n - 1) ? "+" : "");
    }
    printf(")/%d = " CYAN BOLD "%.2f" RESET "\n\n", n, moy_sejour);
}

// FCFS (tri stable par arrivee)
void fcfs(Process p[], int n) {
    Process temp[MAX];
    int completion[MAX] = {0};
    int timeline[1000];
    int time = 0;

    for (int i = 0; i < n; i++)
        temp[i] = p[i];

    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            if (temp[j].arrival < temp[i].arrival) {
                Process t = temp[i];
                temp[i] = temp[j];
                temp[j] = t;
            }
        }
    }

    for (int i = 0; i < n; i++) {
        while (time < temp[i].arrival) {
            timeline[time++] = -1;
        }
        // execution du processus 
        for (int b = 0; b < temp[i].burst; b++) {
            timeline[time++] = temp[i].pid;
        }
        completion[temp[i].pid] = time;
    }

    afficher(p, n, completion, timeline, time, "FCFS",
             "Ordre d'arrivee, non preemptif");
}

// SJF (non preemptif, selection du plus petit burst parmi les processus prets)
void sjf(Process p[], int n) {
    int completion[MAX] = {0};
    int done[MAX] = {0};
    int timeline[1000];
    int time = 0, finished = 0;

    while (finished < n) {
        int idx = -1;
        int min_burst = 999999;
        int min_arrival = 999999;

        for (int i = 0; i < n; i++) {
            if (!done[i] && p[i].arrival <= time) {
                if (p[i].burst < min_burst ||
                    (p[i].burst == min_burst && p[i].arrival < min_arrival)) {
                    min_burst = p[i].burst;
                    min_arrival = p[i].arrival;
                    idx = i;
                }
            }
        }

        if (idx == -1) {
            timeline[time++] = -1;
        } else {
            for (int b = 0; b < p[idx].burst; b++) {
                timeline[time++] = p[idx].pid;
            }
            completion[p[idx].pid] = time;
            done[idx] = 1;
            finished++;
        }
    }

    afficher(p, n, completion, timeline, time, "SJF",
             "Plus court burst parmi les prets");
}

// Priority (non preemptif)
void priority(Process p[], int n) {
    int completion[MAX] = {0};
    int done[MAX] = {0};
    int timeline[1000];
    int time = 0, finished = 0;

    while (finished < n) {
        int idx = -1;
        int best_prio = 999999;
        int best_arrival = 999999;

        for (int i = 0; i < n; i++) {
            if (!done[i] && p[i].arrival <= time) {
                if (p[i].priority < best_prio ||
                    (p[i].priority == best_prio && p[i].arrival < best_arrival)) {
                    best_prio = p[i].priority;
                    best_arrival = p[i].arrival;
                    idx = i;
                }
            }
        }

        if (idx == -1) {
            timeline[time++] = -1;
        } else {
            for (int b = 0; b < p[idx].burst; b++) {
                timeline[time++] = p[idx].pid;
            }
            completion[p[idx].pid] = time;
            done[idx] = 1;
            finished++;
        }
    }

    afficher(p, n, completion, timeline, time, "PRIORITY",
             "Priorite numerique la plus basse");
}

// Round Robin
void rr(Process p[], int n, int quantum) {
    int remaining[MAX], completion[MAX] = {0};
    int timeline[1000];
    int time = 0, finished = 0;

    for (int i = 0; i < n; i++)
        remaining[i] = p[i].burst;

    while (finished < n) {
        int executed = 0;
        for (int i = 0; i < n; i++) {
            if (remaining[i] > 0 && p[i].arrival <= time) {
                executed = 1;
                int run = (remaining[i] < quantum) ? remaining[i] : quantum;

                for (int b = 0; b < run; b++) {
                    timeline[time++] = p[i].pid;
                }
                remaining[i] -= run;

                if (remaining[i] == 0) {
                    completion[p[i].pid] = time;
                    finished++;
                }
            }
        }
        if (!executed) {
            timeline[time++] = -1;
        }
    }

    afficher(p, n, completion, timeline, time, "RR",
             "Execution circulaire par quantum");
}
