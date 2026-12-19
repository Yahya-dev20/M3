#include "exponentielle.h"
#include "theorie.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void proche(double a, double b, double tolerance) {
    assert(fabs(a - b) < tolerance);
}

static Bilan essai(Config p) {
    Bilan b;
    assert(simuler(p, &b));
    assert(b.servis + b.refuses == p.n && b.servis > 0);
    assert(b.observation > 0 && b.fin >= b.observation);
    Mesures m = b.valeurs;
    assert(m.w >= 0 && m.s >= m.w && m.x >= 0);
    assert(m.pb >= 0 && m.pb <= 1);
    assert(m.utilisation >= 0 && m.utilisation <= 1);
    if (p.k) assert(m.x <= p.k);
    else assert(!b.refuses);
    return b;
}

int main(void) {
    uint64_t etat = 123;
    double somme = 0;
    for (int i = 0; i < 1000000; ++i) {
        double x = exponentielle(5, &etat);
        assert(x > 0 && isfinite(x));
        somme += x;
    }
    proche(somme / 1e6, 0.2, 0.001);
    Config p = {MM1, 5, 10, 1, 0, 1, 42};
    Bilan seul = essai(p);
    assert(seul.fin > seul.observation && !seul.valeurs.x
        && !seul.valeurs.utilisation && !seul.valeurs.w);
    proche(seul.fin - seul.observation, seul.valeurs.s, 1e-12);
    p.n = 1000000;
    Mesures a = essai(p).valeurs;
    p.modele = MMC;
    Mesures b = essai(p).valeurs;
    assert(a.x == b.x && a.s == b.s && a.w == b.w && a.utilisation == b.utilisation);
    proche(theorie(p).s, 0.2, 1e-12);
    p.c = 2;
    p.lambda = 10;
    proche(theorie(p).w, 1.0 / 30, 1e-12);
    p.lambda = 20;
    assert(!valide(p));
    p.c = 0;
    assert(!valide(p));
    p = (Config){MM1K, 1000000, 1, 1, 1, 2, 77};
    Bilan plein = essai(p);
    assert(plein.refuses == 1 && !plein.valeurs.w && plein.valeurs.pb == 0.5);
    p = (Config){MM1K, 10, 10, 1, 8, 1000000, 42};
    Mesures uniforme = theorie(p);
    proche(uniforme.pb, 1.0 / 9, 1e-12);
    proche(uniforme.x, 4, 1e-12);
    proche(uniforme.s, 0.45, 1e-12);
    Config cas[] = {{MM1, 8, 10, 1, 0, 1, 3101}, {MMC, 24, 10, 3, 0, 1, 3102},
                    {MM1K, 12, 10, 1, 8, 1, 3103}, p, {MM1K, 8, 10, 1, 8, 1, 123}};
    for (int i = 0; i < 5; ++i) {
        Mesures m = {0}, t = theorie(cas[i]);
        for (int n = 1000; n <= 1000000; n *= 10) {
            cas[i].n = n;
            m = essai(cas[i]).valeurs;
        }
        proche(m.x, t.x, 0.03 * t.x);
        proche(m.s, t.s, 0.03 * t.s);
        proche(m.w, t.w, 0.03 * t.w);
        proche(m.pb, t.pb, 0.005);
        proche(m.utilisation, t.utilisation, 0.005);
    }
    puts("Tous les tests ont reussi.");
}
