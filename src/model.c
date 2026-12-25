#include "model.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "slucajni.h"

Parametri pripremi(const Dogadjaj *d)
{
    Parametri p;
    double dt = 1.0 / MINUTA_GODISNJE;
    double p_skok = d->lambda * dt;
    double rast_skoka = exp(d->skok_sr + 0.5 * d->skok_st * d->skok_st) - 1.0;

    memset(&p, 0, sizeof p);
    p.koraka = d->koraka;
    /* Pomak je izabran tako da ocekivana cena ostane jednaka trenutnoj. */
    p.pomak = (float)(-0.5 * d->sigma * d->sigma * dt - log(1.0 + p_skok * rast_skoka));
    p.vol = (float)(d->sigma * sqrt(dt));
    p.p_skok = (float)p_skok;
    p.skok_sr = (float)d->skok_sr;
    p.skok_st = (float)d->skok_st;
    p.n = d->n;
    for (int j = 0; j < d->n; j++) {
        p.tip[j] = d->tip[j];
        p.granica[j] = (float)log(d->prag[j] / d->cena);
    }
    return p;
}

uint64_t seme_dogadjaja(uint64_t seme, int redni_broj)
{
    return promesaj(seme ^ promesaj(0x5eedull + (uint64_t)redni_broj));
}

int ucitaj(const char *putanja, Dogadjaj **dogadjaji)
{
    FILE *f = fopen(putanja, "r");
    if (!f) {
        perror(putanja);
        return -1;
    }

    Dogadjaj *niz = NULL;
    int n = 0, red = 0;
    char linija[512];
    while (fgets(linija, sizeof linija, f)) {
        red++;
        if (linija[0] == '#' || linija[0] == '\n' || linija[0] == '\r')
            continue;

        Dogadjaj d;
        char tip[16];
        double prag, trziste;
        memset(&d, 0, sizeof d);
        if (sscanf(linija, "%63[^;];%lf;%d;%lf;%lf;%lf;%lf;%15[^;];%lf;%lf", d.naziv, &d.cena,
                   &d.koraka, &d.sigma, &d.lambda, &d.skok_sr, &d.skok_st, tip, &prag,
                   &trziste) != 10 ||
            d.cena <= 0 || d.koraka <= 0 || prag <= 0) {
            fprintf(stderr, "%s:%d: neispravan red\n", putanja, red);
            goto greska;
        }

        /* Uzastopni redovi sa istim nazivom pripadaju istom dogadjaju. */
        if (n == 0 || strcmp(niz[n - 1].naziv, d.naziv) != 0) {
            Dogadjaj *novi = realloc(niz, (size_t)(n + 1) * sizeof *niz);
            if (!novi) {
                perror("realloc");
                goto greska;
            }
            niz = novi;
            niz[n++] = d;
        }

        Dogadjaj *e = &niz[n - 1];
        if (e->n == MAX_TRZISTA) {
            fprintf(stderr, "%s:%d: previse trzista za jedan dogadjaj\n", putanja, red);
            goto greska;
        }
        if (strcmp(tip, "iznad") == 0)
            e->tip[e->n] = IZNAD;
        else if (strcmp(tip, "gore") == 0)
            e->tip[e->n] = DODIR_GORE;
        else if (strcmp(tip, "dole") == 0)
            e->tip[e->n] = DODIR_DOLE;
        else {
            fprintf(stderr, "%s:%d: nepoznat tip '%s'\n", putanja, red, tip);
            goto greska;
        }
        e->prag[e->n] = prag;
        e->trziste[e->n] = trziste;
        e->n++;
    }
    fclose(f);
    *dogadjaji = niz;
    return n;

greska:
    fclose(f);
    free(niz);
    return -1;
}

void ispisi(const Dogadjaj *d, const long pogoci[], long putanja)
{
    static const char *naziv_tipa[] = {"iznad", "dodir gore", "dodir dole"};

    printf("\n%s (cena %.2f, %d koraka)\n", d->naziv, d->cena, d->koraka);
    printf("  %-10s %12s %10s %8s %10s %10s\n", "tip", "prag", "model", "+/-", "trziste",
           "pogoci");
    for (int j = 0; j < d->n; j++) {
        double v = (double)pogoci[j] / (double)putanja;
        double greska = 1.96 * sqrt(v * (1.0 - v) / (double)putanja);
        printf("  %-10s %12.2f %9.2f%% %7.2f%% %9.2f%% %10ld\n", naziv_tipa[d->tip[j]],
               d->prag[j], 100 * v, 100 * greska, 100 * d->trziste[j], pogoci[j]);
    }
}

double sada(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + 1e-9 * (double)t.tv_nsec;
}
