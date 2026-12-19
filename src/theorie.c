#include "theorie.h"

// Distribution tronquee. On part de l'etat le plus probable pour
// multiplier uniquement par des rapports <= 1, meme en surcharge.
static Mesures finie(Config p) {
    int inverse = p.lambda > p.mu;
    double ratio = inverse ? p.mu / p.lambda : p.lambda / p.mu;
    double poids = 1, total = 0, presents = 0, occupe = 0, file = 0, plein = 0;
    for (int i = 0; ; ++i) {
        int n = inverse ? p.k - i : i;
        total += poids;
        presents += n * poids;
        if (n == p.k) plein = poids;
        if (n) {
            occupe += poids;
            file += (n - 1) * poids;
        }
        if (i == p.k) break;
        poids *= ratio;
        if (!poids) break;
    }
    // Debit effectif = mu * utilisation (equilibre des flux).
    double w = (file / occupe) / p.mu;
    return (Mesures){presents / total, w + 1 / p.mu, w, plein / total, occupe / total};
}

Mesures theorie(Config p) {
    if (p.modele == MM1K) return finie(p);
    double a = p.lambda / p.mu, rho = a / p.c;
    if (p.c == 1) {
        double s = 1 / (p.mu - p.lambda);
        return (Mesures){p.lambda * s, s, rho * s, 0, rho};
    }
    // Recurrence d'Erlang B puis conversion en Erlang C sans factorielles.
    double b = 1;
    for (long long i = 1; i <= p.c; ++i) b = a * b / (i + a * b);
    double attente = b / (1 - rho + rho * b);
    double w = attente / (p.c * p.mu - p.lambda);
    double s = w + 1 / p.mu;
    return (Mesures){p.lambda * s, s, w, 0, rho};
}
