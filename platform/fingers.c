/* see fingers.h */
#include <math.h>
#include <SDL_scancode.h>
#include "fingers.h"
#include "touch_atlas.h"
#include "../win32/keys.h"

/* mode: 1 race, 2 menu */
typedef struct { float x, y, r; int sc, vk, art, mode; } Btn;
static Btn btns[TOUCH_MAX];
static int nbtn;
/* the last slot: an invisible "button" for touches on empty screen (Enter: start a race, skip screens) */
#define B_TAP (TOUCH_MAX - 1)

static void add(float x, float y, float r, int sc, int vk, int art, int mode) {
    if (nbtn < B_TAP) btns[nbtn++] = (Btn){x, y, r, sc, vk, art, mode};
}
static void layout(float a) {
    nbtn = 0;
    btns[B_TAP] = (Btn){-1, -1, 0, SDL_SCANCODE_RETURN, 0x0D, 0, 0};
    /* Races fill the screen (widescreen); the HUD runs along the bottom (map and standings left,
       checkpoint centre, speedometer right) and the lap count sits top left, so the race buttons stay
       between those. Menus are 4:3 with free side bars. */
    /* race, left: steering, and a row of rear view / map / diff lock under the lap count */
    add(0.13f, 0.58f, 0.11f, SDL_SCANCODE_LEFT, 0x25, TA_LEFT, 1);
    add(0.37f, 0.58f, 0.11f, SDL_SCANCODE_RIGHT, 0x27, TA_RIGHT, 1);
    add(0.075f, 0.26f, 0.06f, SDL_SCANCODE_RSHIFT, 0, TA_REAR, 1);
    add(0.215f, 0.26f, 0.06f, SDL_SCANCODE_LALT, 0, TA_MAP, 1);
    add(0.37f, 0.26f, 0.075f, SDL_SCANCODE_L, 'L', TA_DIFF, 1);
    /* race, right: pedals, handbrake, rescue / repair / rollover row, camera and pause on top */
    add(a - 0.14f, 0.58f, 0.13f, SDL_SCANCODE_UP, 0x26, TA_GAS, 1);
    add(a - 0.40f, 0.64f, 0.10f, SDL_SCANCODE_DOWN, 0x28, TA_BRAKE, 1);
    add(a - 0.37f, 0.43f, 0.075f, SDL_SCANCODE_SPACE, 0, TA_HAND, 1);
    add(a - 0.075f, 0.26f, 0.06f, SDL_SCANCODE_R, 'R', TA_RESCUE, 1);
    add(a - 0.215f, 0.26f, 0.06f, SDL_SCANCODE_BACKSPACE, 0, TA_REPAIR, 1);
    add(a - 0.355f, 0.26f, 0.06f, SDL_SCANCODE_KP_0, 0, TA_ROLL, 1);
    add(a - 0.075f, 0.085f, 0.06f, SDL_SCANCODE_ESCAPE, 0x1B, TA_PAUSE, 1);
    add(a - 0.215f, 0.085f, 0.06f, SDL_SCANCODE_F9, 0x78, TA_CAM, 1);
    /* menus (4:3, side bars free): left/right bottom left, up above down on the right, OK beside them */
    add(0.13f, 0.82f, 0.11f, SDL_SCANCODE_LEFT, 0x25, TA_LEFT, 2);
    add(0.37f, 0.82f, 0.11f, SDL_SCANCODE_RIGHT, 0x27, TA_RIGHT, 2);
    add(a - 0.13f, 0.47f, 0.10f, SDL_SCANCODE_UP, 0x26, TA_UP, 2);
    add(a - 0.13f, 0.80f, 0.10f, SDL_SCANCODE_DOWN, 0x28, TA_DOWN, 2);
    add(a - 0.36f, 0.635f, 0.10f, SDL_SCANCODE_RETURN, 0x0D, TA_OK, 2);
    add(a - 0.075f, 0.085f, 0.06f, SDL_SCANCODE_ESCAPE, 0x1B, TA_BACK, 2);
}
float fingers_aspect(int w, int h) {
    float a = w > 0 && h > 0 ? (float)w / h : 16.0f / 9.0f;
    return a < 1.4f ? 1.4f : a;
}

/* every press lasts at least MIN_HOLD ms and MIN_FRAMES frames, however slow the device: a quick tap
   released before the game polled would be lost */
enum { MIN_HOLD = 120, MIN_FRAMES = 3 };
static struct { int held, pending, frame; uint32_t ms; } st[TOUCH_MAX];   /* held: fingers on it; pending: to be released */

static int long_enough(const TouchNow *t, int b) {
    return t->ms - st[b].ms >= MIN_HOLD && t->frame - st[b].frame >= MIN_FRAMES;
}
static void press(const TouchNow *t, int b) {
    if (b < 0) return;
    if (st[b].pending) { st[b].pending = 0; return; }   /* pressed again before it was released */
    st[b].ms = t->ms; st[b].frame = t->frame;
    if (st[b].held++ == 0) key_hold(KH_TOUCH + b, key_dik(btns[b].sc), btns[b].vk);
}
static void release(const TouchNow *t, int b) {
    if (b < 0 || !st[b].held) return;
    if (st[b].held == 1 && !long_enough(t, b)) st[b].pending = 1;   /* fingers_tick releases it */
    else if (--st[b].held == 0) key_release(KH_TOUCH + b);
}

typedef struct { int64_t id; int active, btn; uint32_t ms; } Finger;   /* btn -1: on nothing; ms: when it landed */
static Finger fingers[10];
#define EACH_FINGER(f) for (Finger *f = fingers; f < fingers + 10; f++) if (f->active)
static Finger *find(int64_t id) { EACH_FINGER(f) if (f->id == id) return f; return 0; }
static Finger *land(const TouchNow *t, int64_t id) {
    Finger *f = find(id);
    for (int i = 0; i < 10 && !f; i++) if (!fingers[i].active) f = &fingers[i];
    if (f) *f = (Finger){id, 1, -1, t->ms};
    return f;
}
static int hit(const TouchNow *t, float x, float y) {
    int best = -1; float bd = 1e9f;
    layout(t->aspect);
    for (int i = 0; i < nbtn; i++) {
        if (btns[i].mode != (t->racing ? 1 : 2)) continue;
        float d = hypotf(x - btns[i].x, y - btns[i].y);
        if (d < btns[i].r * 1.2f && d < bd) { bd = d; best = i; }
    }
    return best;
}

#define TOGETHER 250   /* ms */
int fingers_down(const TouchNow *t, int64_t id, float x, float y, int readout_shown) {
    fingers_up(t, id);   /* in case its lifting was missed */
    Finger *f = land(t, id);
    if (readout_shown && y < 0.07f && x < 1.0f) return TOUCH_NEXT_CAP;
    if (!f) return TOUCH_NONE;
    f->btn = hit(t, x, y);
    if (f->btn < 0) f->btn = B_TAP;
    press(t, f->btn);
    if (f->btn != B_TAP) return TOUCH_NONE;
    /* three fingers on empty screen at nearly the same time; fingers on buttons are just driving */
    int n = 0;
    EACH_FINGER(o) n += o->btn == B_TAP && t->ms - o->ms <= TOGETHER;
    if (n < 3) return TOUCH_NONE;
    EACH_FINGER(o) if (o->btn == B_TAP) { release(t, B_TAP); o->btn = -1; }
    return TOUCH_READOUT;
}
void fingers_move(const TouchNow *t, int64_t id, float x, float y) {
    Finger *f = find(id);
    if (!f || f->btn == B_TAP) return;   /* a tap stays a tap */
    /* sliding between buttons (steer left <-> right, gas <-> brake) */
    int b = hit(t, x, y);
    if (b != f->btn) { release(t, f->btn); f->btn = b; press(t, b); }
}
void fingers_up(const TouchNow *t, int64_t id) {
    Finger *f = find(id);
    if (f) { release(t, f->btn); f->active = 0; }
}
void fingers_let_go(const TouchNow *t) { EACH_FINGER(f) { release(t, f->btn); f->btn = -1; } }
void fingers_tick(const TouchNow *t) {
    for (int b = 0; b < TOUCH_MAX; b++) if (st[b].pending && long_enough(t, b)) { st[b].pending = 0; release(t, b); }
    /* buttons of the other mode can't stay held when the screen changes */
    EACH_FINGER(f) if (f->btn >= 0 && f->btn != B_TAP && btns[f->btn].mode != (t->racing ? 1 : 2)) { release(t, f->btn); f->btn = -1; }
}

int fingers_buttons(const TouchNow *t, TouchButton out[TOUCH_MAX]) {
    int n = 0;
    layout(t->aspect);
    for (int i = 0; i < nbtn; i++)
        if (btns[i].mode == (t->racing ? 1 : 2)) out[n++] = (TouchButton){btns[i].x, btns[i].y, btns[i].r, btns[i].art, st[i].held > 0};
    return n;
}
