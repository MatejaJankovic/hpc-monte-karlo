/* Vektorska simulacija (AVX2): osam putanja odjednom, po jedna u svakoj stazi.
 *
 * Koraci jedne putanje zavise jedan od drugog, pa se ne mogu racunati zajedno.
 * Putanje su nezavisne, zato svaka staza registra vodi svoju putanju. Operacije
 * su iste i istim redom kao u skalarnoj verziji, pa su i rezultati isti. */
#include <immintrin.h>

#include "model.h"
#include "slucajni.h"

#define STAZA 8
#define BR(x) _mm256_set1_ps(x)

typedef struct {
    __m256i s0, s1, s2, s3;
} Generator8;

static inline void generator8_init(Generator8 *g, uint64_t seme, long prva)
{
    uint32_t s[4][STAZA] __attribute__((aligned(32)));
    for (int i = 0; i < STAZA; i++) {
        Generator jedan;
        generator_init(&jedan, seme, (uint64_t)(prva + i));
        for (int j = 0; j < 4; j++)
            s[j][i] = jedan.s[j];
    }
    g->s0 = _mm256_load_si256((const __m256i *)s[0]);
    g->s1 = _mm256_load_si256((const __m256i *)s[1]);
    g->s2 = _mm256_load_si256((const __m256i *)s[2]);
    g->s3 = _mm256_load_si256((const __m256i *)s[3]);
}

static inline __m256 uniforman8(Generator8 *g)
{
    __m256i rezultat = _mm256_add_epi32(g->s0, g->s3);
    __m256i t = _mm256_slli_epi32(g->s1, 9);
    g->s2 = _mm256_xor_si256(g->s2, g->s0);
    g->s3 = _mm256_xor_si256(g->s3, g->s1);
    g->s1 = _mm256_xor_si256(g->s1, g->s2);
    g->s0 = _mm256_xor_si256(g->s0, g->s3);
    g->s2 = _mm256_xor_si256(g->s2, t);
    g->s3 = _mm256_or_si256(_mm256_slli_epi32(g->s3, 11), _mm256_srli_epi32(g->s3, 21));

    __m256 broj = _mm256_cvtepi32_ps(_mm256_srli_epi32(rezultat, 9));
    return _mm256_mul_ps(_mm256_add_ps(broj, BR(0.5f)), BR(1.0f / 8388608.0f));
}

/* y * x + c */
static inline __m256 korak_polinoma(__m256 y, __m256 x, float c)
{
    return _mm256_fmadd_ps(y, x, BR(c));
}

static inline __m256 log8(__m256 x)
{
    __m256i bitovi = _mm256_castps_si256(x);
    __m256 e = _mm256_cvtepi32_ps(
        _mm256_sub_epi32(_mm256_srli_epi32(bitovi, 23), _mm256_set1_epi32(126)));
    bitovi = _mm256_or_si256(_mm256_and_si256(bitovi, _mm256_set1_epi32(0x007fffff)),
                             _mm256_set1_epi32(0x3f000000));
    __m256 m = _mm256_castsi256_ps(bitovi);

    /* Umesto grananja: maska bira u kojim stazama se menja vrednost. */
    __m256 manje = _mm256_cmp_ps(m, BR(0.707106781186547524f), _CMP_LT_OQ);
    e = _mm256_sub_ps(e, _mm256_and_ps(manje, BR(1.0f)));
    m = _mm256_sub_ps(_mm256_add_ps(m, _mm256_and_ps(manje, m)), BR(1.0f));

    __m256 z = _mm256_mul_ps(m, m);
    __m256 z2 = _mm256_mul_ps(z, z);
    __m256 p01 = _mm256_fmadd_ps(m, BR(-2.4999993993e-1f), BR(3.3333331174e-1f));
    __m256 p23 = _mm256_fmadd_ps(m, BR(-1.6668057665e-1f), BR(2.0000714765e-1f));
    __m256 p45 = _mm256_fmadd_ps(m, BR(-1.2420140846e-1f), BR(1.4249322787e-1f));
    __m256 p67 = _mm256_fmadd_ps(m, BR(-1.1514610310e-1f), BR(1.1676998740e-1f));
    __m256 p03 = _mm256_fmadd_ps(p23, z, p01);
    __m256 p47 = _mm256_fmadd_ps(p67, z, p45);
    __m256 p48 = _mm256_fmadd_ps(z2, BR(7.0376836292e-2f), p47);
    __m256 y = _mm256_fmadd_ps(p48, z2, p03);
    y = _mm256_mul_ps(_mm256_mul_ps(y, m), z);
    y = _mm256_fmadd_ps(e, BR(-2.12194440e-4f), y);
    y = _mm256_fmadd_ps(z, BR(-0.5f), y);
    return _mm256_fmadd_ps(e, BR(0.693359375f), _mm256_add_ps(m, y));
}

static inline void sincos8(__m256 u, __m256 *sinus, __m256 *kosinus)
{
    __m256 t = _mm256_mul_ps(u, BR(4.0f));
    __m256i k = _mm256_cvttps_epi32(_mm256_add_ps(t, BR(0.5f)));
    __m256 r = _mm256_mul_ps(_mm256_sub_ps(t, _mm256_cvtepi32_ps(k)), BR(1.57079632679489662f));
    __m256 z = _mm256_mul_ps(r, r);

    __m256 s = BR(-1.9515295891e-4f);
    s = korak_polinoma(s, z, 8.3321608736e-3f);
    s = korak_polinoma(s, z, -1.6666654611e-1f);
    s = _mm256_fmadd_ps(_mm256_mul_ps(s, z), r, r);

    __m256 c = BR(2.443315711809948e-5f);
    c = korak_polinoma(c, z, -1.388731625493765e-3f);
    c = korak_polinoma(c, z, 4.166664568298827e-2f);
    c = _mm256_fmadd_ps(_mm256_mul_ps(c, z), z, _mm256_fmadd_ps(z, BR(-0.5f), BR(1.0f)));

    /* Bit 0 od k menja mesta sinusu i kosinusu, a bit 1 odredjuje znak. */
    __m256 zameni = _mm256_castsi256_ps(_mm256_slli_epi32(k, 31));
    __m256i dva = _mm256_set1_epi32(2);
    __m256i kp = _mm256_add_epi32(k, _mm256_set1_epi32(1));
    __m256 znak_s = _mm256_castsi256_ps(_mm256_slli_epi32(_mm256_and_si256(k, dva), 30));
    __m256 znak_c = _mm256_castsi256_ps(_mm256_slli_epi32(_mm256_and_si256(kp, dva), 30));
    *sinus = _mm256_xor_ps(_mm256_blendv_ps(s, c, zameni), znak_s);
    *kosinus = _mm256_xor_ps(_mm256_blendv_ps(c, s, zameni), znak_c);
}

/* Stanje jedne grupe od osam putanja. */
typedef struct {
    Generator8 g;
    __m256 x, najvise, najnize;
} Grupa;

static inline void grupa_init(Grupa *a, uint64_t seme, long prva)
{
    generator8_init(&a->g, seme, prva);
    a->x = a->najvise = a->najnize = _mm256_setzero_ps();
}

static inline __attribute__((always_inline)) void grupa_korak(Grupa *a, const Parametri *p)
{
    __m256 u1 = uniforman8(&a->g);
    __m256 u2 = uniforman8(&a->g);
    __m256 u3 = uniforman8(&a->g);

    __m256 r = _mm256_sqrt_ps(_mm256_mul_ps(BR(-2.0f), log8(u1)));
    __m256 s, c;
    sincos8(u2, &s, &c);

    __m256 pomeraj = _mm256_fmadd_ps(BR(p->vol), _mm256_mul_ps(r, c), BR(p->pomak));
    a->x = _mm256_add_ps(a->x, pomeraj);

    /* Skok se racuna za sve staze, a maska ga ostavlja samo tamo gde se desio. */
    __m256 skok = _mm256_fmadd_ps(BR(p->skok_st), _mm256_mul_ps(r, s), BR(p->skok_sr));
    __m256 desio_se = _mm256_cmp_ps(u3, BR(p->p_skok), _CMP_LT_OQ);
    a->x = _mm256_add_ps(a->x, _mm256_and_ps(desio_se, skok));

    a->najvise = _mm256_max_ps(a->x, a->najvise);
    a->najnize = _mm256_min_ps(a->x, a->najnize);
}

static inline void grupa_prebroj(const Grupa *a, const Parametri *p, long pogoci[])
{
    for (int j = 0; j < p->n; j++) {
        __m256 granica = BR(p->granica[j]), ispunjeno;
        if (p->tip[j] == IZNAD)
            ispunjeno = _mm256_cmp_ps(a->x, granica, _CMP_GT_OQ);
        else if (p->tip[j] == DODIR_GORE)
            ispunjeno = _mm256_cmp_ps(a->najvise, granica, _CMP_GE_OQ);
        else
            ispunjeno = _mm256_cmp_ps(a->najnize, granica, _CMP_LE_OQ);
        pogoci[j] += __builtin_popcount((unsigned)_mm256_movemask_ps(ispunjeno));
    }
}

void simuliraj_simd(const Parametri *p, uint64_t seme, long prva, long kraj, long pogoci[])
{
    long i = prva;
    for (; i + STAZA <= kraj; i += STAZA) {
        Grupa a;
        grupa_init(&a, seme, i);
        for (int k = 0; k < p->koraka; k++)
            grupa_korak(&a, p);
        grupa_prebroj(&a, p, pogoci);
    }
    simuliraj(p, seme, i, kraj, pogoci); /* ostatak, manje od osam putanja */
}

/* Ogled sa ILP-om: dve nezavisne grupe u istoj petlji, da procesor izvrsava
 * instrukcije jedne dok druga ceka. Merenja ne pokazuju dobitak, jer procesor i
 * bez toga preklapa uzastopne korake iste grupe. */
void simuliraj_ilp(const Parametri *p, uint64_t seme, long prva, long kraj, long pogoci[])
{
    long i = prva;
    for (; i + 2 * STAZA <= kraj; i += 2 * STAZA) {
        Grupa a, b;
        grupa_init(&a, seme, i);
        grupa_init(&b, seme, i + STAZA);
        for (int k = 0; k < p->koraka; k++) {
            grupa_korak(&a, p);
            grupa_korak(&b, p);
        }
        grupa_prebroj(&a, p, pogoci);
        grupa_prebroj(&b, p, pogoci);
    }
    simuliraj_simd(p, seme, i, kraj, pogoci);
}
