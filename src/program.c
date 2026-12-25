#include "program.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int procitaj_opcije(int argc, char *argv[], const char *podrazumevano_jezgro, Opcije *o)
{
    if (argc < 2 || argc > 5) {
        fprintf(stderr, "Upotreba: %s <datoteka> [broj_putanja] [skalarno|simd|ilp] [seme]\n",
                argv[0]);
        return -1;
    }
    o->datoteka = argv[1];
    o->putanja = argc > 2 ? atol(argv[2]) : 10000;
    o->naziv_jezgra = argc > 3 ? argv[3] : podrazumevano_jezgro;
    o->seme = argc > 4 ? strtoull(argv[4], NULL, 10) : 1;

    if (o->putanja <= 0) {
        fprintf(stderr, "Broj putanja mora biti pozitivan.\n");
        return -1;
    }
    if (strcmp(o->naziv_jezgra, "skalarno") == 0)
        o->jezgro = simuliraj;
    else if (strcmp(o->naziv_jezgra, "simd") == 0)
        o->jezgro = simuliraj_simd;
    else if (strcmp(o->naziv_jezgra, "ilp") == 0)
        o->jezgro = simuliraj_ilp;
    else {
        fprintf(stderr, "Nepoznato jezgro '%s'.\n", o->naziv_jezgra);
        return -1;
    }
    return 0;
}

void ispisi(const Dogadjaj *d, int n, Pogoci *pogoci, const Opcije *o)
{
    static const char *naziv_tipa[] = {"iznad", "dodir gore", "dodir dole"};

    for (int i = 0; i < n; i++, d++) {
        printf("\n%s (cena %.2f, %d koraka)\n", d->naziv, d->cena, d->koraka);
        printf("  %-10s %12s %10s %8s %10s %10s\n", "tip", "prag", "model", "+/-", "trziste",
               "pogoci");
        for (int j = 0; j < d->n; j++) {
            double v = (double)pogoci[i][j] / (double)o->putanja;
            double greska = 1.96 * sqrt(v * (1.0 - v) / (double)o->putanja);
            printf("  %-10s %12.2f %9.2f%% %7.2f%% %9.2f%% %10ld\n", naziv_tipa[d->tip[j]],
                   d->prag[j], 100 * v, 100 * greska, 100 * d->trziste[j], pogoci[i][j]);
        }
    }
}

void ispisi_brzinu(const Dogadjaj *d, int n, const Opcije *o, int procesa, int niti, double vreme)
{
    double koraka = 0;
    for (int i = 0; i < n; i++)
        koraka += (double)o->putanja * d[i].koraka;
    printf("\nputanja: %ld  jezgro: %s  procesa: %d  niti: %d  vreme: %.4f s  "
           "brzina: %.1f miliona koraka/s\n",
           o->putanja, o->naziv_jezgra, procesa, niti, vreme, koraka / vreme / 1e6);
}

double sada(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + 1e-9 * (double)t.tv_nsec;
}
