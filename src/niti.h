#ifndef NITI_H
#define NITI_H

#include "program.h"

/* Broj putanja u jednom poslu koji nit preuzima. Deljiv je sa 16, pa SIMD i ILP
 * jezgro nemaju ostatak osim na samom kraju. */
#define BLOK 64

/* Simulira putanje [prva, kraj) svih dogadjaja sa OpenMP nitima. */
void izracunaj_nitima(const Dogadjaj *d, int n, const Opcije *o, long prva, long kraj,
                      Pogoci *pogoci);

#endif
