#ifndef DSP_H
#define DSP_H

#include <stdint.h>

/*
 * Формирователь прямоугольного импульса из экспоненты с фронтом (рекурсивная форма).
 *
 *   C2 = exp(-Tд/tau_d),  C3 = exp(-Tд*(1/tau_d + 1/tau_r)),  C1 = B / (A*(C2 - C3))
 *
 *   Y[n] = Y[n-1] + C1*X[n]       - C1*(C2+C3)*X[n-1]     + C1*C2*C3*X[n-2]
 *                 - C1*X[n-N]     + C1*(C2+C3)*X[n-N-1]   - C1*C2*C3*X[n-N-2]
 *
 * A = B = 1. N = Timp/Tд. Высота прямоугольника = a (множитель перед экспонентой).
 * Все вычисления во float; в целое переводится только выход (PulseStepU8).
 */
#define PULSE_MAX_N    64
#define PULSE_RING     (PULSE_MAX_N + 3)     /* история X: N + 3 отсчёта */

typedef struct {
    float c1;                 /* C1 */
    float c23;                /* C1*(C2+C3) */
    float c123;               /* C1*C2*C3 */
    float gate;               /* порог шума: y <= gate -> 0 (0 = только отсечь отрицательные) */
    float y1;                 /* Y[n-1] - состояние, не округляется */
    float x[PULSE_RING];      /* кольцо истории входа */
    int   N;                  /* длительность импульса в отсчётах; 0 = ошибка параметров */
    int   idx;                /* куда писать следующий X */
    int   zeros;              /* сколько подряд пришло нулевых X (для сброса в паузах) */
} PulseFilter;

/* Времена в мкс. Возвращает 0 при успехе, -1 при ошибке (N вне 1..PULSE_MAX_N и т.п.). */
int   PulseInit(PulseFilter *f, float Ts, float td, float tr, float Timp, float gate);
void  PulseReset(PulseFilter *f);

/* Один шаг: X[n] -> Y[n] (float, не меньше 0). */
float PulseStep(PulseFilter *f, float x);

/* То же, но выход переводится в байт: округление и насыщение 0..255. */
uint8_t PulseStepU8(PulseFilter *f, uint8_t x);

#endif
