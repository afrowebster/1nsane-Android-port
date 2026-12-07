#pragma once
#include <stdint.h>
/* The two clocks (see GLOSSARY.md).
 *
 * Game time is what the game, and everything that has to keep step with it (timers, holding and pulsing keys,
 * videos), goes by. It normally runs like real time; for tests it can advance by exactly 1/fps second per frame
 * shown, whatever the machine's speed, so that a run is repeatable.
 * Real time is for measuring and pacing frames. */
void clock_start(int test_fps);      /* once, before anything else; 0: game time is real time */
int clock_is_real(void);

uint64_t game_us(void);              /* both start at 100 s */
uint32_t game_ms(void);
uint64_t game_us_polled(void);       /* for the game's own clock reads: each one advances test time by 1 us, so
                                        that loops waiting for time to pass end */
void game_frame_shown(void);

uint64_t real_us(void);
