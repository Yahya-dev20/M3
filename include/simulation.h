#ifndef SIMULATION_H
#define SIMULATION_H
#include <stdint.h>

typedef enum { MM1, MMC, MM1K } Modele;
typedef struct {
    Modele modele;
    double lambda, mu;
    int c, k, n; // k = 0 si capacite infinie
    uint64_t graine;
} Config;
typedef struct { double x, s, w, pb, utilisation; } Mesures;
typedef struct {
    Mesures valeurs;
    int servis, refuses;
    double observation, fin;
} Bilan;

int valide(Config p);
#define NB_POINTS 240
typedef struct {
    int taille;
    double date[NB_POINTS];
    int population[NB_POINTS];
} Trace;
int simuler_trace(Config p, Bilan *b, Trace *trace);
int simuler(Config p, Bilan *b);
#endif
