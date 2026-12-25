/* Podaci o trzistima i model kretanja cene. */
#ifndef MODEL_H
#define MODEL_H

#include <stdint.h>

#define MAX_TRZISTA 64
#define MAX_NAZIV 64

typedef enum {
    IZNAD = 0,       /* cena na kraju je iznad praga */
    DODIR_GORE = 1,  /* cena je bar jednom dostigla visi prag */
    DODIR_DOLE = 2   /* cena je bar jednom pala do nizeg praga */
} Tip;

/* Jedan dogadjaj (npr. "cena BTC-a 26. decembra") ima vise trzista, po jedno za
 * svaki prag. Sva trzista jednog dogadjaja koriste iste simulirane putanje. */
typedef struct {
    char naziv[MAX_NAZIV];
    double cena;      /* trenutna cena */
    int koraka;       /* minuta do kraja; jedan korak je jedan minut */
    double sigma;     /* godisnja volatilnost */
    double lambda;    /* prosecan broj skokova godisnje */
    double skok_sr;   /* srednja vrednost skoka (logaritam cene) */
    double skok_st;   /* standardna devijacija skoka */
    int n;            /* broj trzista */
    int tip[MAX_TRZISTA];
    double prag[MAX_TRZISTA];
    double trziste[MAX_TRZISTA]; /* verovatnoca prema ceni na trzistu */
} Dogadjaj;

/* Velicine koje se racunaju jednom, pre petlje simulacije. */
typedef struct {
    int koraka;
    float pomak;      /* pomeraj logaritma cene po koraku */
    float vol;        /* volatilnost po koraku */
    float p_skok;     /* verovatnoca skoka u jednom koraku */
    float skok_sr;
    float skok_st;
    int n;
    int tip[MAX_TRZISTA];
    float granica[MAX_TRZISTA]; /* log(prag / cena) */
} Parametri;

#define MINUTA_GODISNJE (365.25 * 24 * 60)

Parametri pripremi(const Dogadjaj *d);

/* Ucitava dogadjaje iz CSV datoteke; vraca broj dogadjaja ili -1 za gresku. */
int ucitaj(const char *putanja, Dogadjaj **dogadjaji);

/* Seme je razlicito za svaki dogadjaj, da putanje ne bi bile iste. */
uint64_t seme_dogadjaja(uint64_t seme, int redni_broj);

/* Simulira putanje [prva, kraj) i dodaje broj ispunjenih ishoda u pogoci[]. */
typedef void (*Simulacija)(const Parametri *p, uint64_t seme, long prva, long kraj,
                           long pogoci[]);

void simuliraj(const Parametri *p, uint64_t seme, long prva, long kraj, long pogoci[]);
void simuliraj_simd(const Parametri *p, uint64_t seme, long prva, long kraj, long pogoci[]);
void simuliraj_ilp(const Parametri *p, uint64_t seme, long prva, long kraj, long pogoci[]);

#endif
