/* Slucajni brojevi i matematicke funkcije koje koristi simulacija.
 *
 * Svaka putanja ima svoj generator, cije stanje zavisi samo od semena i rednog
 * broja putanje. Zato rezultat ne zavisi od broja niti, procesa ni SIMD staza.
 *
 * Logaritam, sinus i kosinus su racunati polinomima (koeficijenti iz biblioteke
 * Cephes), da bi skalarna i vektorska verzija davale iste bitove. */
#ifndef SLUCAJNI_H
#define SLUCAJNI_H

#include <math.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    uint32_t s[4];
} Generator;

/* Splitmix64: dobro promesa bitove 64-bitnog broja. */
static inline uint64_t promesaj(uint64_t z)
{
    z += 0x9e3779b97f4a7c15ull;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    return z ^ (z >> 31);
}

static inline void generator_init(Generator *g, uint64_t seme, uint64_t putanja)
{
    uint64_t z = promesaj(promesaj(seme) ^ promesaj(putanja + 1));
    uint64_t a = promesaj(z);
    uint64_t b = promesaj(a);
    g->s[0] = (uint32_t)a;
    g->s[1] = (uint32_t)(a >> 32);
    g->s[2] = (uint32_t)b;
    g->s[3] = (uint32_t)(b >> 32);
}

/* Xoshiro128+ */
static inline uint32_t generator_sledeci(Generator *g)
{
    uint32_t *s = g->s;
    uint32_t rezultat = s[0] + s[3];
    uint32_t t = s[1] << 9;
    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = (s[3] << 11) | (s[3] >> 21);
    return rezultat;
}

/* Uniforman broj iz (0, 1); nikad nije tacno 0 ni 1. */
static inline float uniforman(Generator *g)
{
    return ((float)(int32_t)(generator_sledeci(g) >> 9) + 0.5f) * (1.0f / 8388608.0f);
}

/* Prirodni logaritam za x > 0. */
static inline float brzi_log(float x)
{
    uint32_t bitovi;
    memcpy(&bitovi, &x, sizeof bitovi);
    float e = (float)((int32_t)(bitovi >> 23) - 126);
    bitovi = (bitovi & 0x007fffffu) | 0x3f000000u; /* mantisa u [0.5, 1) */
    float m;
    memcpy(&m, &bitovi, sizeof m);

    if (m < 0.707106781186547524f) {
        e = e - 1.0f;
        m = m + m;
    }
    m = m - 1.0f;

    float z = m * m;
    float y = 7.0376836292e-2f;
    y = y * m + -1.1514610310e-1f;
    y = y * m + 1.1676998740e-1f;
    y = y * m + -1.2420140846e-1f;
    y = y * m + 1.4249322787e-1f;
    y = y * m + -1.6668057665e-1f;
    y = y * m + 2.0000714765e-1f;
    y = y * m + -2.4999993993e-1f;
    y = y * m + 3.3333331174e-1f;
    y = y * m * z;
    y = y + e * -2.12194440e-4f;
    y = y - z * 0.5f;
    return (m + y) + e * 0.693359375f;
}

/* Sinus i kosinus ugla 2*pi*u, za u iz (0, 1). */
static inline void brzi_sincos(float u, float *sinus, float *kosinus)
{
    float t = u * 4.0f;
    int32_t k = (int32_t)(t + 0.5f);               /* najblizi umnozak od pi/2 */
    float r = (t - (float)k) * 1.57079632679489662f; /* ostatak u [-pi/4, pi/4] */
    float z = r * r;

    float s = -1.9515295891e-4f;
    s = s * z + 8.3321608736e-3f;
    s = s * z + -1.6666654611e-1f;
    s = s * z * r + r;

    float c = 2.443315711809948e-5f;
    c = c * z + -1.388731625493765e-3f;
    c = c * z + 4.166664568298827e-2f;
    c = c * z * z - z * 0.5f + 1.0f;

    float a = (k & 1) ? c : s;
    float b = (k & 1) ? s : c;
    *sinus = (k & 2) ? -a : a;
    *kosinus = ((k + 1) & 2) ? -b : b;
}

#endif
