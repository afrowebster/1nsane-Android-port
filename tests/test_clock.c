#include "test.h"
#include "../platform/clock.h"
int main(void) {
    /* test time: only frames and the game's own reads move it */
    clock_start(30); CHECK(!clock_is_real());
    CHECK(game_us() == 100000000 && game_ms() == 100000); CHECK(game_us() == 100000000);
    for (int i = 0; i < 30; i++) game_frame_shown();
    CHECK(game_us() == 100000000 + 30 * 33333); CHECK(game_ms() == 100999);
    uint64_t a = game_us_polled(); CHECK(game_us_polled() == a + 1 && game_us() == a + 2);
    clock_start(120); game_frame_shown(); CHECK(game_us() == 100008333);
    /* real time */
    clock_start(0); CHECK(clock_is_real());
    uint64_t r = real_us(), g = game_us();
    CHECK(g >= 100000000 && g < 101000000); CHECK(game_us_polled() >= g);
    game_frame_shown(); CHECK(game_us() - g <= real_us() - r, "frames don't move it");
    while (real_us() - r < 3000) ;
    CHECK(game_us() - g >= 2900); CHECK(game_ms() >= 100002);
    return test_done("clock");
}
