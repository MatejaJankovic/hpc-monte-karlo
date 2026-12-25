/* Zajednicki delovi programa: argumenti komandne linije i ispis. */
#ifndef PROGRAM_H
#define PROGRAM_H

#include "model.h"

typedef long Pogoci[MAX_TRZISTA];

typedef struct {
    const char *datoteka;
    long putanja;
    uint64_t seme;
    const char *naziv_jezgra; /* skalarno, simd ili ilp */
    Simulacija jezgro;
} Opcije;

/* Argumenti: <datoteka> [broj_putanja] [jezgro] [seme]. Vraca 0 ako su ispravni. */
int procitaj_opcije(int argc, char *argv[], const char *podrazumevano_jezgro, Opcije *o);

void ispisi(const Dogadjaj *d, int n, Pogoci *pogoci, const Opcije *o);
void ispisi_brzinu(const Dogadjaj *d, int n, const Opcije *o, int procesa, int niti, double vreme);
double sada(void);

#endif
