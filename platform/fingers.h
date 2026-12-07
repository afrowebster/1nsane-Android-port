#pragma once
#include <stdint.h>
/* Fingers on the touch buttons: which button a finger is on, and which keys that holds (through keys.h).
 * Knows nothing of drawing, SDL events or clocks: the caller says what time and what kind of screen it is.
 * Coordinates: y 0..1 from the top, x 0..aspect from the left. */

typedef struct {
    uint32_t ms; int frame;   /* now */
    int racing;               /* race buttons, else menu buttons */
    float aspect;             /* of the screen, see fingers_aspect */
} TouchNow;
float fingers_aspect(int w, int h);    /* the layout's width for a screen of w x h pixels */

enum { TOUCH_NONE, TOUCH_READOUT, TOUCH_NEXT_CAP };   /* what a finger asked for, besides keys */
int fingers_down(const TouchNow *t, int64_t id, float x, float y, int readout_shown);
void fingers_move(const TouchNow *t, int64_t id, float x, float y);
void fingers_up(const TouchNow *t, int64_t id);
void fingers_tick(const TouchNow *t);       /* every frame: ends short taps, lets go of buttons that are gone */
void fingers_let_go(const TouchNow *t);     /* as if every finger were lifted off its button */

/* the buttons to draw */
enum { TOUCH_MAX = 24 };
typedef struct { float x, y, r; int art, held; } TouchButton;
int fingers_buttons(const TouchNow *t, TouchButton out[TOUCH_MAX]);
