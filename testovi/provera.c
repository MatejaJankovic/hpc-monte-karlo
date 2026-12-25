/* Poredi simulaciju sa slucajevima za koje postoji tacna formula. */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../src/model.h"
#include "../src/slucajni.h"

static int neuspeha = 0;

/* Funkcija raspodele standardne normalne raspodele. */
static double fi(double x)
{
    return 0.5 * erfc(-x / sqrt(2.0));
}

static void uporedi(const char *opis, double dobijeno, double tacno, double dozvoljeno)
{
    int ok = fabs(dobijeno - tacno) <= dozvoljeno;
    printf("%-4s %-34s dobijeno %.5f  tacno %.5f  dozvoljeno %.5f\n", ok ? "OK" : "LOSE", opis,
           dobijeno, tacno, dozvoljeno);
    neuspeha += !ok;
}

/* Cena na kraju je iznad praga. Broj skokova ima binomnu raspodelu, a uz dati
 * broj skokova logaritam cene ima normalnu raspodelu. */
static double tacno_iznad(const Dogadjaj *d, double prag)
{
    double dt = 1.0 / MINUTA_GODISNJE, q = d->lambda * dt;
    double rast = exp(d->skok_sr + 0.5 * d->skok_st * d->skok_st) - 1.0;
    double sredina = d->koraka * (-0.5 * d->sigma * d->sigma * dt - log(1.0 + q * rast));
    double varijansa = d->koraka * d->sigma * d->sigma * dt;
    double tezina = pow(1.0 - q, d->koraka), zbir = 0;
    for (int k = 0; k <= 60 && k <= d->koraka; k++) {
        double sr = sredina + k * d->skok_sr;
        double st = sqrt(varijansa + k * d->skok_st * d->skok_st);
        zbir += tezina * fi((sr - log(prag / d->cena)) / st);
        tezina *= q / (1.0 - q) * (d->koraka - k) / (k + 1);
    }
    return zbir;
}

/* Dodir praga bez skokova. Formula vazi za neprekidno pracenje cene, pa se prag
 * pomera za 0.5826 * sigma * sqrt(dt) (Broadie, Glasserman i Kou, 1997). */
static double tacno_dodir(const Dogadjaj *d, double prag)
{
    double dt = 1.0 / MINUTA_GODISNJE, T = d->koraka * dt;
    double smer = prag > d->cena ? 1.0 : -1.0;
    double b = fabs(log(prag / d->cena)) + 0.5826 * d->sigma * sqrt(dt);
    double a = smer * -0.5 * d->sigma * d->sigma;
    double st = d->sigma * sqrt(T);
    return fi((a * T - b) / st) + exp(2 * a * b / (d->sigma * d->sigma)) * fi((-b - a * T) / st);
}

static void proveri_funkcije(void)
{
    double najveca_log = 0, najveca_sc = 0;
    for (int i = 0; i < 2000000; i++) {
        float u = ((float)(i * 4) + 0.5f) / 8388608.0f, s, c;
        double tacan = log(u), g = fabs(brzi_log(u) - tacan) / fmax(1.0, fabs(tacan));
        brzi_sincos(u, &s, &c);
        double ugao = 2 * M_PI * (double)u;
        najveca_log = fmax(najveca_log, g);
        najveca_sc = fmax(najveca_sc, fmax(fabs(s - sin(ugao)), fabs(c - cos(ugao))));
    }
    int ok = najveca_log < 3e-7 && najveca_sc < 3e-7;
    printf("%-4s najveca greska: logaritam %.1e, sinus i kosinus %.1e\n", ok ? "OK" : "LOSE",
           najveca_log, najveca_sc);
    neuspeha += !ok;
}

static void proveri_dogadjaj(const char *opis, Dogadjaj d, long putanja, uint64_t seme)
{
    const long deo = 1000; /* provera se deli na niti samo da bi krace trajala */
    long pogoci[MAX_TRZISTA] = {0};
    Parametri p = pripremi(&d);

#pragma omp parallel for reduction(+ : pogoci) schedule(dynamic)
    for (long i = 0; i < putanja; i += deo)
        simuliraj(&p, seme, i, i + deo, pogoci);

    for (int j = 0; j < d.n; j++) {
        double v = d.tip[j] == IZNAD ? tacno_iznad(&d, d.prag[j]) : tacno_dodir(&d, d.prag[j]);
        char tekst[96];
        snprintf(tekst, sizeof tekst, "%s, prag %.0f", opis, d.prag[j]);
        uporedi(tekst, (double)pogoci[j] / putanja, v, 4 * sqrt(v * (1 - v) / putanja));
    }
}

int main(void)
{
    const long putanja = 200000;
    Dogadjaj d = {.cena = 100, .koraka = 1440, .sigma = 0.6, .n = 3,
                  .tip = {IZNAD, IZNAD, IZNAD}, .prag = {97, 100, 104}};

    proveri_funkcije();
    proveri_dogadjaj("iznad, bez skokova", d, putanja, 1);

    Dogadjaj dodir = d;
    dodir.n = 4;
    int tipovi[] = {DODIR_GORE, DODIR_GORE, DODIR_DOLE, DODIR_DOLE};
    double pragovi[] = {102, 106, 98, 94};
    memcpy(dodir.tip, tipovi, sizeof tipovi);
    memcpy(dodir.prag, pragovi, sizeof pragovi);
    proveri_dogadjaj("dodir, bez skokova", dodir, putanja, 2);

    d.lambda = 500;
    d.skok_sr = -0.01;
    d.skok_st = 0.03;
    proveri_dogadjaj("iznad, sa skokovima", d, putanja, 3);

    /* Deljenje posla na delove ne sme da promeni rezultat. */
    Parametri p = pripremi(&d);
    long celo[MAX_TRZISTA] = {0}, delovi[MAX_TRZISTA] = {0};
    simuliraj(&p, 5, 0, 3001, celo);
    simuliraj(&p, 5, 0, 1000, delovi);
    simuliraj(&p, 5, 1000, 1007, delovi);
    simuliraj(&p, 5, 1007, 3001, delovi);
    int isto = memcmp(celo, delovi, sizeof celo) == 0;
    printf("%-4s podela posla daje isti rezultat\n", isto ? "OK" : "LOSE");
    neuspeha += !isto;

    printf("\n%s\n", neuspeha ? "PROVERA NIJE PROSLA" : "Sve provere su prosle.");
    return neuspeha != 0;
}
