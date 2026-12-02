#include <math.h>
#include "DSP.h"

void PulseReset(PulseFilter *f)
{
    int i;
    f->y1 = 0.0f;
    f->idx = 0;
    f->zeros = 0;
    for (i = 0; i < PULSE_RING; i++) f->x[i] = 0.0f;
}

int PulseInit(PulseFilter *f, float Ts, float td, float tr, float Timp, float gate)
{
    float C1, C2, C3;
    int N;

    f->N = 0;
    PulseReset(f);
    if (Ts <= 0.0f || td <= 0.0f || tr <= 0.0f || Timp <= 0.0f)
        return -1;

    N = (int)(Timp / Ts + 0.5f);
    if (N < 1 || N > PULSE_MAX_N)
        return -1;

    C2 = expf(-Ts / td);
    C3 = expf(-Ts * (1.0f / td + 1.0f / tr));
    if (C2 - C3 <= 0.0f)
        return -1;
    C1 = 1.0f / (C2 - C3);                   /* A = B = 1 */

    f->c1   = C1;
    f->c23  = C1 * (C2 + C3);
    f->c123 = C1 * C2 * C3;
    f->gate = gate > 0.0f ? gate : 0.0f;
    f->N    = N;
    return 0;
}

/* Элемент истории x[n-k] из кольца размера N+3 (k = 1..N+2), idx указывает на место для X[n]. */
static float hist(const PulseFilter *f, int k)
{
    int R = f->N + 3;
    int i = f->idx - k;
    if (i < 0) i += R;// todo переделать через bool
    return f->x[i];
}

float PulseStep(PulseFilter *f, float xn)
{
    float y;
    int R;

    if (f->N == 0)
        return 0.0f;
    R = f->N + 3;

    {
        float xn1  = hist(f, 1);
        float xn2  = hist(f, 2);
        float xnN  = hist(f, f->N);
        float xnN1 = hist(f, f->N + 1);
        float xnN2 = hist(f, f->N + 2);

        f->y1 += f->c1   * (xn  - xnN)
               - f->c23  * (xn1 - xnN1)
               + f->c123 * (xn2 - xnN2);
    }

    f->x[f->idx] = xn;
    if (++f->idx >= R) f->idx = 0; // todo переделать через bool

    /* Пауза: N+3 нулей подряд -> вся история нулевая, точный выход равен 0.
       Сбрасываем накопленную ошибку округления. */
    if (xn == 0.0f) {
        if (++f->zeros >= R) { f->y1 = 0.0f; f->zeros = R; } // todo переделать через bool
    } else {
        f->zeros = 0;
    }

    y = f->y1;
    return (y > f->gate) ? y : 0.0f;         /* отрицательные и шум ниже порога -> 0 */
}

uint8_t PulseStepU8(PulseFilter *f, uint8_t x)
{
    float y = PulseStep(f, (float)x);
    if (y >= 254.5f) return 255;
    return (uint8_t)(y + 0.5f); //static_cast?
}
