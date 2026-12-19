#include "exponentielle.h"
#include <math.h>

// SplitMix64 : arithmetique modulo 2^64, reproductible entre plateformes.
double exponentielle(double taux, uint64_t *etat) {
    uint64_t z = (*etat += UINT64_C(0x9e3779b97f4a7c15));
    z = (z ^ (z >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94d049bb133111eb);
    z ^= z >> 31;
    double u = ((z >> 12) + 0.5) * 0x1p-52;
    return -log(u) / taux;
}
