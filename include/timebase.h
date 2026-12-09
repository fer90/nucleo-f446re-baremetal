#ifndef TIMEBASE_H
#define TIMEBASE_H

#include <stdint.h>

/* Both counters are 1 kHz and share a reset. More than this is a fault,
 * not interrupt latency. */
#define TIMEBASE_SKEW_LIMIT_MS 50U
/* Consecutive bad samples before the fault latches. Caller samples at 1 Hz. */
#define TIMEBASE_FAULT_STREAK  3U

typedef struct {
    uint32_t streak;   /* consecutive samples over the limit */
    uint32_t faults;   /* times the fault latched; kept across clear */
    int32_t  skew_ms;  /* systick - tim2, wrap-safe within ±2^31 ms */
    int      latched;
} timebase_t;

void timebase_init(timebase_t *t);

/* Returns 1 on the sample that newly latches the fault. */
int timebase_sample(timebase_t *t, uint32_t systick_ms, uint32_t tim2_ms);

/* Clears the latch and the streak. The fault count stays. */
void timebase_clear(timebase_t *t);

#endif
