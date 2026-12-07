/* see clock.h */
#include <time.h>
#include "clock.h"

#define START 100000000ull
static int fps;
static uint64_t t0, test_us;   /* test_us: several threads read the clock */

uint64_t real_us(void) {
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000ull + ts.tv_nsec / 1000;
}
void clock_start(int test_fps) { fps = test_fps > 0 ? test_fps : 0; t0 = real_us(); test_us = 0; }
int clock_is_real(void) { return !fps; }

uint64_t game_us(void) { return START + (fps ? __atomic_load_n(&test_us, __ATOMIC_RELAXED) : real_us() - t0); }
uint32_t game_ms(void) { return (uint32_t)(game_us() / 1000); }
uint64_t game_us_polled(void) { return fps ? START + __atomic_fetch_add(&test_us, 1, __ATOMIC_RELAXED) : game_us(); }
void game_frame_shown(void) { if (fps) __atomic_fetch_add(&test_us, 1000000ull / fps, __ATOMIC_RELAXED); }
