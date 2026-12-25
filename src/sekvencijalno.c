/* Sekvencijalna verzija: ./sekvencijalno <datoteka> [broj_putanja] [seme] */
#include <stdio.h>
#include <stdlib.h>

#include "model.h"

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Upotreba: %s <datoteka> [broj_putanja] [seme]\n", argv[0]);
        return 1;
    }
    long putanja = argc > 2 ? atol(argv[2]) : 10000;
    uint64_t seme = argc > 3 ? strtoull(argv[3], NULL, 10) : 1;
    if (putanja <= 0) {
        fprintf(stderr, "Broj putanja mora biti pozitivan.\n");
        return 1;
    }

    Dogadjaj *d;
    int n = ucitaj(argv[1], &d);
    if (n <= 0)
        return 1;

    long(*pogoci)[MAX_TRZISTA] = calloc((size_t)n, sizeof *pogoci);
    if (!pogoci) {
        perror("calloc");
        free(d);
        return 1;
    }

    double pocetak = sada();
    double koraka = 0;
    for (int i = 0; i < n; i++) {
        Parametri p = pripremi(&d[i]);
        simuliraj(&p, seme_dogadjaja(seme, i), 0, putanja, pogoci[i]);
        koraka += (double)putanja * p.koraka;
    }
    double vreme = sada() - pocetak;

    for (int i = 0; i < n; i++)
        ispisi(&d[i], pogoci[i], putanja);
    printf("\nputanja: %ld  vreme: %.3f s  brzina: %.1f miliona koraka/s\n", putanja, vreme,
           koraka / vreme / 1e6);

    free(pogoci);
    free(d);
    return 0;
}
