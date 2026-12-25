#include "niti.h"

#include <stdio.h>
#include <stdlib.h>

void izracunaj_nitima(const Dogadjaj *d, int n, const Opcije *o, long prva, long kraj,
                      Pogoci *pogoci)
{
    if (prva >= kraj)
        return;

    Parametri *p = malloc((size_t)n * sizeof *p);
    if (!p) {
        perror("malloc");
        exit(1);
    }
    for (int i = 0; i < n; i++)
        p[i] = pripremi(&d[i]);

    /* Svi blokovi svih dogadjaja cine jednu listu poslova. Dogadjaji imaju od 300
     * do skoro 10000 koraka, pa poslovi ne traju jednako. Raspored se zadaje
     * promenljivom OMP_SCHEDULE (podrazumevano dynamic,1). */
    long blokova = (kraj - prva + BLOK - 1) / BLOK;
    long poslova = blokova * n;
    long *zbir = pogoci[0];

#pragma omp parallel for schedule(runtime) reduction(+ : zbir[ : n * MAX_TRZISTA])
    for (long b = 0; b < poslova; b++) {
        int i = (int)(b / blokova);
        long od = prva + (b % blokova) * BLOK;
        long to = od + BLOK < kraj ? od + BLOK : kraj;
        o->jezgro(&p[i], seme_dogadjaja(o->seme, i), od, to, &zbir[i * MAX_TRZISTA]);
    }
    free(p);
}
