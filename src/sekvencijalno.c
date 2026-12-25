/* Jedna nit i jedan proces. Podrazumevano koristi skalarno jezgro, a sa "simd"
 * ili "ilp" kao trecim argumentom meri se dobitak od vektorizacije. */
#include <stdio.h>
#include <stdlib.h>

#include "program.h"

int main(int argc, char *argv[])
{
    Opcije o;
    Dogadjaj *d;
    if (procitaj_opcije(argc, argv, "skalarno", &o) != 0)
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

    double pocetak = sada();
    for (int i = 0; i < n; i++) {
        Parametri p = pripremi(&d[i]);
        o.jezgro(&p, seme_dogadjaja(o.seme, i), 0, o.putanja, pogoci[i]);
    }
    double vreme = sada() - pocetak;

    ispisi(d, n, pogoci, &o);
    ispisi_brzinu(d, n, &o, 1, 1, vreme);
    free(pogoci);
    free(d);
    return 0;
}
