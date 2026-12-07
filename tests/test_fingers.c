/* synthetic fingers on the touch buttons; the keys they hold are read back through the key input module */
#include "test.h"
#include "../win32/win32.h"
#include "../win32/keys.h"
#include "../platform/fingers.h"
#include "../platform/touch_atlas.h"

uint32_t user32_main_hwnd(void) { return 0; }
void user32_post(uint32_t h, uint32_t msg, uint32_t wp, uint32_t lp) { }
uint32_t game_ms(void) { return 0; }
enum { UP = 0xC8, DOWN = 0xD0, LEFT = 0xCB, RIGHT = 0xCD, SPACE = 0x39, ENTER = 0x1C };

static TouchNow t = { 1000, 100, 1, 16.0f / 9 };
static void frames(int n) { while (n--) { uint8_t s[256]; t.ms += 16; t.frame++; fingers_tick(&t); keys_dinput_state(s); } }
/* held now (not just tapped) */
static int down(int k) { uint8_t s[256]; keys_dinput_state(s); keys_dinput_state(s); return s[k] != 0; }
static TouchButton at(int art) {
    TouchButton b[TOUCH_MAX]; int n = fingers_buttons(&t, b);
    for (int i = 0; i < n; i++) if (b[i].art == art) return b[i];
    return (TouchButton){ -9, -9, 0, -1, 0 };
}
static int on(int id, int art) { TouchButton b = at(art); CHECK(b.art == art, "no button %d", art); return fingers_down(&t, id, b.x, b.y, 0); }
static void slide(int id, int art) { TouchButton b = at(art); fingers_move(&t, id, b.x, b.y); }
static int empty(int id) { return fingers_down(&t, id, t.aspect / 2, 0.5f + id * 0.01f, 0); }
static void up(int id) { fingers_up(&t, id); }
static void all_up(void) { for (int i = 0; i < 10; i++) up(i); frames(20); }

int main(void) {
    /* two buttons at once; held as long as the fingers are there */
    on(1, TA_LEFT); on(2, TA_GAS); frames(50);
    CHECK(down(LEFT) && down(UP)); CHECK(at(TA_GAS).held && !at(TA_BRAKE).held);
    up(1); CHECK(!down(LEFT) && down(UP));
    /* slide from gas to brake, and off it */
    slide(2, TA_BRAKE); CHECK(!down(UP) && down(DOWN)); frames(20);
    fingers_move(&t, 2, t.aspect / 2, 0.5f); CHECK(!down(DOWN)); slide(2, TA_GAS); CHECK(down(UP)); frames(20); all_up(); CHECK(!down(UP));

    /* a quick tap lasts 120 ms ... */
    on(1, TA_HAND); up(1); frames(7); CHECK(down(SPACE)); frames(1); CHECK(!down(SPACE));
    /* ... and three frames */
    on(1, TA_HAND); up(1); t.ms += 500; frames(2); CHECK(down(SPACE)); frames(1); CHECK(!down(SPACE));
    /* tapped again meanwhile: stays down */
    on(1, TA_HAND); up(1); frames(3); on(1, TA_HAND); frames(50); CHECK(down(SPACE)); all_up(); CHECK(!down(SPACE));
    /* two fingers on one button: the last one counts */
    on(1, TA_HAND); on(2, TA_HAND); frames(20); up(1); CHECK(down(SPACE)); up(2); CHECK(!down(SPACE));

    /* empty screen is Enter, and sliding doesn't change that */
    empty(1); frames(20); CHECK(down(ENTER)); slide(1, TA_GAS); CHECK(down(ENTER) && !down(UP)); up(1); CHECK(!down(ENTER));

    /* race over: race buttons let go; the finger can slide onto a menu button */
    on(1, TA_GAS); frames(20); t.racing = 0; frames(1); CHECK(!down(UP)); CHECK(at(TA_GAS).art < 0 && at(TA_OK).art == TA_OK);
    slide(1, TA_OK); CHECK(down(ENTER)); frames(20); all_up(); CHECK(!down(ENTER));
    /* a controller takes over */
    on(1, TA_DOWN); frames(20); fingers_let_go(&t); CHECK(!down(DOWN)); up(1);
    t.racing = 1;

    /* the readout */
    CHECK(fingers_down(&t, 1, 0.3f, 0.03f, 1) == TOUCH_NEXT_CAP); frames(20); CHECK(!down(ENTER)); all_up();
    CHECK(empty(1) == TOUCH_NONE && empty(2) == TOUCH_NONE && empty(3) == TOUCH_READOUT); frames(20); CHECK(!down(ENTER)); all_up();
    /* steering, gas and handbrake together is driving, and so is a stray finger beside them */
    CHECK(on(1, TA_LEFT) == TOUCH_NONE && on(2, TA_GAS) == TOUCH_NONE && on(3, TA_HAND) == TOUCH_NONE); frames(20);
    CHECK(down(LEFT) && down(UP) && down(SPACE));
    CHECK(empty(4) == TOUCH_NONE && empty(5) == TOUCH_NONE && empty(6) == TOUCH_READOUT); frames(20);
    CHECK(down(LEFT) && down(UP) && down(SPACE) && !down(ENTER)); all_up();
    /* one after the other is not together */
    empty(1); empty(2); t.ms += 300; CHECK(empty(3) == TOUCH_NONE); all_up();
    empty(1); up(1); empty(2); up(2); CHECK(empty(3) == TOUCH_NONE); all_up();

    /* unknown fingers, and more than there is room for */
    up(77); slide(77, TA_GAS); CHECK(!down(UP));
    for (int i = 0; i < 12; i++) on(i, TA_GAS);
    for (int i = 0; i < 12; i++) up(i);
    frames(20); CHECK(!down(UP));

    /* on every screen the buttons of a mode stay on the screen and don't overlap */
    float as[] = { fingers_aspect(1024, 768), 1.6f, 16.0f / 9, 20.0f / 9, 2.4f };
    CHECK(NEAR(as[0], 1.4, 1e-6)); CHECK(NEAR(fingers_aspect(0, 0), 16.0 / 9, 1e-6));
    for (int i = 0; i < 5; i++) for (t.racing = 0; t.racing < 2; t.racing++) {
        TouchButton b[TOUCH_MAX]; t.aspect = as[i];
        int n = fingers_buttons(&t, b); CHECK(n == (t.racing ? 13 : 6));
        for (int j = 0; j < n; j++) {
            CHECK(b[j].x - b[j].r >= 0 && b[j].x + b[j].r <= t.aspect && b[j].y - b[j].r >= 0 && b[j].y + b[j].r <= 1);
            for (int k = 0; k < j; k++) CHECK(hypotf(b[j].x - b[k].x, b[j].y - b[k].y) > (b[j].r + b[k].r) * 0.9f, "aspect %g: %d %d", t.aspect, b[j].art, b[k].art);
        }
    }
    return test_done("fingers");
}
