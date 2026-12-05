# ESINOS — Mini-noyau simulé

## Présentation

ESINOS est un projet en langage C qui simule plusieurs mécanismes étudiés en systèmes d'exploitation. Il fonctionne dans le terminal à travers un menu interactif.

Le projet comporte trois parties :
1. **Gestion des processus** : saisie de processus et simulation d'algorithmes d'ordonnancement.
2. **Gestion de la mémoire** : pagination, cadres physiques, TLB et défauts de page.
3. **Gestion des fichiers (bonus)** : simulation d'un système de fichiers avec inodes et stratégies d'allocation.

## Fonctionnalités

### 1. Gestion des processus

Chaque processus est défini par un PID, un temps d'arrivée, une durée d'exécution CPU (*burst*) et une priorité.

Algorithmes disponibles :
- **FCFS** (*First Come, First Served*) : exécution dans l'ordre d'arrivée.
- **SJF** (*Shortest Job First*) : choix du processus prêt ayant le plus petit *burst*.
- **Round Robin** : partage du processeur selon un quantum.
- **Priority** : choix du processus prêt ayant la valeur numérique de priorité la plus basse.

Les résultats comprennent un diagramme de Gantt, les temps de fin, d'attente et de séjour, ainsi que les moyennes.

### 2. Gestion de la mémoire

Le programme génère automatiquement une suite d'adresses logiques et simule leur traduction en adresses physiques.

Paramètres configurables :
- nombre de références ;
- nombre de cadres physiques ;
- taille d'une page ;
- taille du TLB.

Algorithmes de remplacement :
- **FIFO** ;
- **LRU** ;
- **Optimal**.

Les résultats affichent l'état des cadres, les accès au TLB, les défauts de page, le taux de succès du TLB et le temps moyen d'accès effectif (EAT).

### 3. Gestion des fichiers — Bonus

Le module permet de :
- créer un fichier ;
- lire le contenu d'un fichier ;
- supprimer un fichier ;
- afficher la table des inodes et l'occupation du disque ;
- formater le disque virtuel.

Stratégies d'allocation disponibles :
- allocation contiguë ;
- allocation indexée ;
- allocation directe.

L'état du disque virtuel est sauvegardé dans `esinos.disk`.

## Organisation des fichiers

| Fichier | Description |
|---|---|
| `main.c` | Point d'entrée et menus principaux |
| `ordonnanceur.c` | Algorithmes d'ordonnancement et affichage des résultats |
| `ordonnanceur.h` | Structure `Process` et prototypes des fonctions |
| `memory.c` | Simulation de la mémoire, du TLB et des algorithmes de remplacement |
| `memory.h` | Définitions et déclarations liées à la mémoire |
| `file.c` | Opérations du système de fichiers simulé |
| `file.h` | Structures, constantes et prototypes du système de fichiers |
| `esinos.disk` | Fichier de sauvegarde du disque virtuel, créé à l'exécution |

## Prérequis

- GCC (par exemple MinGW-w64 sous Windows).
- Un terminal ou un environnement de développement comme Visual Studio Code.

## Compilation et exécution

### Windows — GCC / MinGW

Dans un terminal ouvert dans le dossier du projet :

```bash
gcc -Wall -Wextra main.c ordonnanceur.c memory.c file.c -o esinos.exe
```

Puis lancer :

```bash
./esinos.exe
```

### Linux

Dans `main.c`, vérifier la casse du nom de l'en-tête mémoire : le fichier fourni s'appelle `memory.h`, alors que `main.c` inclut actuellement `Memory.h`. Sur un système sensible à la casse, remplacer cette ligne par :

```c
#include "memory.h"
```

Compiler puis lancer :

```bash
gcc main.c ordonnanceur.c memory.c file.c -o esinos
./esinos
```

## Utilisation

Après le lancement, le menu principal propose :

```text
[1] Gestion de processus
[2] Gestion de memoire
[3] Gestion de fichiers (bonus)
[0] Quitter
```

Choisir une option et suivre les instructions affichées dans le terminal.

## Remarques

- Les processus sont saisis pendant l'exécution.
- Les adresses logiques de la simulation mémoire sont générées automatiquement.
- `esinos.disk` conserve l'état du disque virtuel entre les exécutions.
- ESINOS est une simulation pédagogique ; ce n'est pas un véritable système d'exploitation ni un noyau exécuté sur du matériel.

## Auteurs

MARWA BETTACHI
MALAK EL BAIOUI
SALMA BEL ARMIA
MARYAM BELQADI
