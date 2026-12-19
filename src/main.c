#include "simulation.h"
#include "theorie.h"
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *noms[] = {"M/M/1", "M/M/c", "M/M/1/K"};
static const char *indicateurs[] = {"X", "S", "W", "PB", "utilisation"};

static int calcul(Config p, FILE *csv, double *sejour) {
    Bilan b;
    if (!simuler(p, &b)) {
        fprintf(stderr, "Simulation impossible : verifier stabilite, plage numerique et memoire.\n");
        return 0;
    }
    Mesures m = b.valeurs, t = theorie(p);
    double emp[] = {m.x, m.s, m.w, m.pb, m.utilisation};
    double th[] = {t.x, t.s, t.w, t.pb, t.utilisation};
    if (sejour) *sejour = m.s;
    if (csv) {
        fprintf(csv, "%s,%.12g,%.12g,%d,%d,%d,%" PRIu64 ",%.12g,%d,%d,%.12g,%.12g",
            noms[p.modele], p.lambda, p.mu, p.c, p.k, p.n, p.graine,
            p.lambda / p.mu / p.c, b.servis, b.refuses, b.observation, b.fin);
    } else {
        printf("\n%s   lambda=%g   mu=%g   c=%d   K=%d (0 = infini)   N=%d\n",
            noms[p.modele], p.lambda, p.mu, p.c, p.k, p.n);
        printf("Charge offerte par serveur : %.8g   Graine : %" PRIu64 "\n",
            p.lambda / p.mu / p.c, p.graine);
        printf("Admis et servis : %d   Refuses : %d\nDerniere arrivee : %.9g   Fin : %.9g\n",
            b.servis, b.refuses, b.observation, b.fin);
        printf("%-14s%16s%16s%16s\n", "Indicateur", "Theorie", "Simulation", "Ecart absolu");
    }
    for (int i = 0; i < 5; ++i) {
        double ecart = fabs(emp[i] - th[i]);
        if (csv) fprintf(csv, ",%.12g,%.12g,%.12g", th[i], emp[i], ecart);
        else printf("%-14s%16.8g%16.8g%16.8g\n", indicateurs[i], th[i], emp[i], ecart);
    }
    if (csv) fputc('\n', csv);
    return 1;
}

static FILE *ouvrir(const char *nom) {
    FILE *f = fopen(nom, "w");
    if (!f) { perror(nom); exit(EXIT_FAILURE); }
    fprintf(f, "modele,lambda,mu,c,K,N,graine,charge,servis,refuses,observation,fin");
    for (int i = 0; i < 5; ++i)
        fprintf(f, ",%s_th,%s_emp,%s_abs", indicateurs[i], indicateurs[i], indicateurs[i]);
    fputc('\n', f);
    return f;
}

static void fermer(FILE *f) {
    int erreur = ferror(f);
    if (fclose(f) || erreur) {
        fprintf(stderr, "Erreur d'ecriture CSV.\n");
        exit(EXIT_FAILURE);
    }
}

static int experiences(void) {
    Config cas[] = {{MM1, 8, 10, 1, 0, 0, 3101}, {MMC, 24, 10, 3, 0, 0, 3102},
                    {MM1K, 12, 10, 1, 8, 0, 3103}};
    FILE *f = ouvrir("resultats/convergence.csv");
    for (int i = 0; i < 3; ++i) {
        Config p = cas[i];
        for (p.n = 1000; p.n <= 1000000; p.n *= 10)
            if (!calcul(p, f, NULL)) { fclose(f); return 0; }
    }
    fermer(f);
    f = ouvrir("resultats/comparaison.csv");
    for (int i = 0; i < 3; ++i) {
        Config p = cas[i];
        p.n = 1000000;
        for (int j = 2; j <= (i == MM1K ? 32 : 19); ++j) {
            p.lambda = p.c * p.mu * j / 20;
            if (!calcul(p, f, NULL)) { fclose(f); return 0; }
        }
    }
    fermer(f);
    f = ouvrir("resultats/web.csv");
    const double cible = 0.120;
    puts("Objectif web : sejour moyen <= 120 ms (mu = 10/s)");
    for (int l = 5; l <= 45; l += 10) {
        int minimum = 0, observe = 0;
        for (int c = 1; c <= 9; ++c) {
            Config p = {MMC, l, 10, c, 0, 1000000, 4000 + l};
            if (!valide(p)) continue;
            double s;
            if (!calcul(p, f, &s)) { fclose(f); return 0; }
            if (!minimum && theorie(p).s <= cible) minimum = c;
            if (!observe && s <= cible) observe = c;
        }
        printf("lambda=%d/s : minimum theorique %d, observe %d\n", l, minimum, observe);
    }
    fermer(f);
    puts("CSV generes dans resultats/. Pour les figures : gnuplot courbes/graphiques.gnuplot");
    return 1;
}

static double lire(const char *invite, int entier) {
    char ligne[128], *fin;
    for (;;) {
        printf("%s", invite);
        fflush(stdout);
        if (!fgets(ligne, sizeof ligne, stdin)) exit(EXIT_FAILURE);
        if (!strchr(ligne, '\n') && !feof(stdin)) {
            int ch;
            do { ch = getchar(); } while (ch != '\n' && ch != EOF);
            puts("Saisie trop longue.");
            continue;
        }
        errno = 0;
        double v = strtod(ligne, &fin);
        if (!errno && v > 0 && isfinite(v) && !fin[strspn(fin, " \t\r\n")]
            && (!entier || (v <= INT_MAX && floor(v) == v))) return v;
        puts(entier ? "Entier positif attendu." : "Taux positif attendu (point decimal).");
    }
}

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "--etude"))
        return experiences() ? EXIT_SUCCESS : EXIT_FAILURE;
    if (argc != 1) { fprintf(stderr, "Usage : %s [--etude]\n", argv[0]); return EXIT_FAILURE; }
    puts("FILES D'ATTENTE\n1. M/M/1\n2. M/M/c\n3. M/M/1/K\n4. Etude complete (CSV)");
    int choix;
    do { choix = (int)lire("Choix (1-4) : ", 1); } while (choix > 4);
    if (choix == 4) return experiences() ? EXIT_SUCCESS : EXIT_FAILURE;
    Config p = {choix - 1, 0, 0, 1, 0, 1, 3100 + choix};
    if (p.modele == MMC) p.c = (int)lire("Serveurs c : ", 1);
    if (p.modele == MM1K) p.k = (int)lire("Capacite totale K : ", 1);
    p.mu = lire("Taux de service par serveur mu : ", 0);
    do {
        p.lambda = lire("Taux d'arrivee lambda : ", 0);
        if (!valide(p)) puts("Regime instable. Il faut lambda < c * mu.");
    } while (!valide(p));
    p.n = (int)lire("Nombre d'arrivees N : ", 1);
    return calcul(p, NULL, NULL) ? EXIT_SUCCESS : EXIT_FAILURE;
}
