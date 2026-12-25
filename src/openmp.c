/* OpenMP verzija; broj niti se zadaje promenljivom OMP_NUM_THREADS. */
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

#include "niti.h"

int main(int argc, char *argv[])
{
    Opcije o;
    Dogadjaj *d;
    if (procitaj_opcije(argc, argv, "simd", &o) != 0)
        return 1;
    int n = ucitaj(o.datoteka, &d);
    if (n <= 0)
        return 1;
    Pogoci *pogoci = calloc((size_t)n, sizeof *pogoci);
    if (!pogoci) {
        perror("calloc");
        free(d);
        return 1;
    }

    double pocetak = omp_get_wtime();
    izracunaj_nitima(d, n, &o, 0, o.putanja, pogoci);
    double vreme = omp_get_wtime() - pocetak;

    ispisi(d, n, pogoci, &o);
    ispisi_brzinu(d, n, &o, 1, omp_get_max_threads(), vreme);
    free(pogoci);
    free(d);
    return 0;
}
