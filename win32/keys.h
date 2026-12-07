#pragma once
#include <stdint.h>
/* Key input: the one way to press a key in the game (see GLOSSARY.md).
 *
 * The game looks at the keyboard in two ways: races read DirectInput (by position on the keyboard, "dik"),
 * menus read virtual keys and window messages ("vk"). A holder - a key of the real keyboard, a controller
 * button, a touch button - keeps one key down in either or both; a key is up when its last holder let go.
 * A press is never lost: a key released before the game looked still reads as down once. */

/* holders: base + number */
enum {
    KH_KEYBOARD = 0,      /* + SDL scancode */
    KH_PAD = 512,         /* + controller button */
    KH_STICK = 544,       /* + controller axis */
    KH_PULSE = 560,       /* + pulsed key (steering, pedals) */
    KH_TOUCH = 576,       /* + touch button */
    KH_TEXT = 640,        /* the soft keyboard */
    KH_SCRIPT = 1024,     /* + C2_KEYS code */
    KH_COUNT = 1536
};
/* dik / vk 0: not in that view. Holding the same key again is a key repeat; another one replaces it */
void key_hold(int holder, int dik, int vk);
void key_release(int holder);      /* nothing held: no effect */

/* names of keys (0 / NULL: no such key) */
int key_dik(int sdl_scancode);
int key_vk(int dik);               /* on a US keyboard */
int key_dik_from_vk(int vk);
const char *key_name(int dik);

/* ---- for the Win32 side: what the game sees ---- */
typedef struct { uint8_t dik, down; uint32_t time; } KeyEvent;
void keys_dinput_state(uint8_t out[256]);      /* 0x80: down; counts as the game having looked */
int keys_dinput_event(int i, KeyEvent *e);     /* the i-th waiting event; 0: there is none */
void keys_dinput_drop(int n);                  /* the first n events were read */
int keys_vk_state(int vk);                     /* as GetAsyncKeyState; counts as having looked */
