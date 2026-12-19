#include "simulation.h"
#include "exponentielle.h"
#include <math.h>
#include <stdlib.h>

typedef struct {
    double *dates;
    size_t tete, taille, capacite;
} File;

static int ajouter(File *f, double date) {
    if (f->taille == f->capacite) {
        size_t cap = f->capacite ? 2 * f->capacite : 16;
        if (cap > SIZE_MAX / sizeof(double)) return 0;
        double *dates = malloc(cap * sizeof *dates);
        if (!dates) return 0;
        for (size_t i = 0; i < f->taille; ++i)
            dates[i] = f->dates[(f->tete + i) % f->capacite];
        free(f->dates);
        f->dates = dates;
        f->tete = 0;
        f->capacite = cap;
    }
    f->dates[(f->tete + f->taille++) % f->capacite] = date;
    return 1;
}

static double retirer(File *f) {
    double date = f->dates[f->tete];
    f->tete = (f->tete + 1) % f->capacite;
    --f->taille;
    return date;
}

int valide(Config p) {
    if (!isfinite(p.lambda) || !isfinite(p.mu) || p.lambda <= 0 ||
        p.mu <= 0 || p.n <= 0 || p.c <= 0) return 0;
    if (p.modele == MM1K) return p.c == 1 && p.k > 0;
    return (p.modele == MMC || (p.modele == MM1 && p.c == 1))
        && p.k == 0 && p.lambda < p.c * p.mu;
}

int simuler(Config p, Bilan *b) {
    return simuler_trace(p, b, NULL);
}

int simuler_trace(Config p, Bilan *b, Trace *trace) {
    if (!valide(p) || !b) return 0;
    if (trace) trace->taille = 0;
    *b = (Bilan){0};
    File file = {0};
    // Les serveurs occupes sont regroupes au debut du tableau.
    int limites = p.c < p.n ? p.c : p.n;
    double *fins = calloc(limites, sizeof *fins);
    if (!fins) return 0;
    int actifs = 0, entrees = 0, succes = 0;
    double t = 0, aire = 0, occupation = 0, attente = 0, service = 0;
    double arrivee = exponentielle(p.lambda, &p.graine);
    while (entrees < p.n || actifs) {
        int premier = 0;
        for (int i = 1; i < actifs; ++i)
            if (fins[i] < fins[premier]) premier = i;
        int depart = actifs && fins[premier] <= arrivee;
        double date = depart ? fins[premier] : arrivee;
        if (!isfinite(date)) goto sortie;
        // Population constante jusqu'a la date de cet evenement.
        if (trace && trace->taille < NB_POINTS) {
            int i = trace->taille++;
            trace->date[i] = date;
            trace->population[i] = actifs + (int)file.taille;
        }
        if (entrees < p.n) {
            aire += (date - t) * (actifs + file.taille);
            occupation += (date - t) * actifs;
        }
        t = date;
        if (depart) {
            ++b->servis;
            fins[premier] = fins[--actifs];
            if (!file.taille) continue;
            attente += t - retirer(&file);
        } else {
            if (++entrees == p.n) {
                arrivee = INFINITY;
                b->observation = t;
            } else {
                arrivee = t + exponentielle(p.lambda, &p.graine);
                if (arrivee <= t) goto sortie;
            }
            if (p.k && actifs + file.taille >= (size_t)p.k) {
                ++b->refuses;
                continue;
            }
            if (actifs == p.c) {
                if (!ajouter(&file, t)) goto sortie;
                continue;
            }
        }
        // Admission directe ou reprise du premier client en file.
        // Tous les services demarres iront a terme, vidage compris.
        double duree = exponentielle(p.mu, &p.graine);
        if (t + duree <= t) goto sortie;
        service += duree;
        fins[actifs++] = t + duree;
    }
    b->fin = t;
    b->valeurs = (Mesures){aire / b->observation, (attente + service) / b->servis,
        attente / b->servis, (double)b->refuses / p.n,
        occupation / b->observation / p.c};
    succes = isfinite(b->valeurs.x) && isfinite(b->valeurs.s)
          && isfinite(b->valeurs.utilisation);
sortie:
    free(file.dates);
    free(fins);
    return succes;
}
