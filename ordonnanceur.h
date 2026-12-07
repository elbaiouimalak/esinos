#ifndef ORDONNANCEURS_H
#define ORDONNANCEURS_H

#define MAX 100

typedef struct {
    int pid;
    int arrival;
    int burst;
    int priority;
} Process;

void afficher(Process p[], int n, int completion[], int timeline[], int total_time, const char *algo_name, const char *algo_desc);
void fcfs(Process p[], int n);
void sjf(Process p[], int n);
void rr(Process p[], int n, int quantum);
void priority(Process p[], int n);

#endif
