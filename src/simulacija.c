/* Skalarna simulacija: jedna putanja za drugom. */
#include "model.h"
#include "slucajni.h"

void simuliraj(const Parametri *p, uint64_t seme, long prva, long kraj, long pogoci[])
{
    for (long i = prva; i < kraj; i++) {
        Generator g;
        generator_init(&g, seme, (uint64_t)i);

        float x = 0.0f; /* logaritam odnosa trenutne i pocetne cene */
        float najvise = 0.0f, najnize = 0.0f;

        for (int k = 0; k < p->koraka; k++) {
            float u1 = uniforman(&g);
            float u2 = uniforman(&g);
            float u3 = uniforman(&g);

            /* Box-Muller: dva uniformna broja daju dva normalna. */
            float r = sqrtf(-2.0f * brzi_log(u1));
            float s, c;
            brzi_sincos(u2, &s, &c);

            x = x + fmaf(p->vol, r * c, p->pomak);
            if (u3 < p->p_skok)
                x = x + fmaf(p->skok_st, r * s, p->skok_sr);

            if (x > najvise)
                najvise = x;
            if (x < najnize)
                najnize = x;
        }

        for (int j = 0; j < p->n; j++) {
            if (p->tip[j] == IZNAD)
                pogoci[j] += x > p->granica[j];
            else if (p->tip[j] == DODIR_GORE)
                pogoci[j] += najvise >= p->granica[j];
            else
                pogoci[j] += najnize <= p->granica[j];
        }
    }
}
