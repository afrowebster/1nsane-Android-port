/* key input with fake sources: what the game sees in its two views */
#include <SDL_scancode.h>
#include "test.h"
#include "../win32/win32.h"
#include "../win32/keys.h"

static uint32_t hwnd = 5, now;
static struct { uint32_t msg, vk, lp; } posted[64];
static int nposted;
uint32_t user32_main_hwnd(void) { return hwnd; }
void user32_post(uint32_t h, uint32_t msg, uint32_t wp, uint32_t lp) {
    if (nposted < 64) { posted[nposted].msg = msg; posted[nposted].vk = wp; posted[nposted].lp = lp; nposted++; }
}
uint32_t game_ms(void) { return now; }

static int dik(int k) { uint8_t s[256]; keys_dinput_state(s); return s[k] != 0; }
static int events(void) { int n = 0; KeyEvent e; while (keys_dinput_event(n, &e)) n++; keys_dinput_drop(n); return n; }
enum { UP = 0xC8, LEFT = 0xCB, RETURN = 0x1C };

int main(void) {
    /* names */
    CHECK(key_dik(SDL_SCANCODE_UP) == UP); CHECK(key_dik(SDL_SCANCODE_AC_BACK) == 1); CHECK(key_dik(SDL_SCANCODE_MUTE) == 0);
    CHECK(key_dik(0) == 0); CHECK(key_vk(UP) == 0x26); CHECK(key_vk(0x9C) == 0x0D); CHECK(key_dik_from_vk(0x0D) == RETURN, "the plain Enter");
    CHECK(key_dik_from_vk(0) == 0); CHECK(!strcmp(key_name(0x9C), "Num Enter")); CHECK(key_name(0x7F) == NULL);
    for (int i = 1; i < SDL_NUM_SCANCODES; i++) if (key_dik(i) && i != SDL_SCANCODE_AC_BACK)
        for (int j = i + 1; j < SDL_NUM_SCANCODES; j++) CHECK(key_dik(i) != key_dik(j) || j == SDL_SCANCODE_AC_BACK, "%d %d", i, j);

    /* one holder, both views */
    now = 1234;
    key_hold(KH_KEYBOARD + 1, UP, 0x26);
    KeyEvent e;
    CHECK(keys_dinput_event(0, &e) && e.dik == UP && e.down && e.time == 1234); CHECK(!keys_dinput_event(1, &e));
    CHECK(events() == 1); CHECK(events() == 0);
    CHECK(nposted == 1 && posted[0].msg == WM_KEYDOWN && posted[0].vk == 0x26 && posted[0].lp == (1 | 0x26 << 16));
    CHECK(dik(UP)); CHECK(dik(UP)); CHECK(keys_vk_state(0x26) == 0x8001); CHECK(keys_vk_state(0x26) == 0x8000);
    /* a key repeat: a message, nothing in DirectInput */
    key_hold(KH_KEYBOARD + 1, UP, 0x26);
    CHECK(nposted == 2 && posted[1].msg == WM_KEYDOWN && (posted[1].lp & 1u << 30)); CHECK(events() == 0);
    key_release(KH_KEYBOARD + 1);
    CHECK(nposted == 3 && posted[2].msg == WM_KEYUP && posted[2].lp == (0xC0000001u | 0x26 << 16)); CHECK(events() == 1); CHECK(!dik(UP));
    keys_vk_state(0x26); CHECK(keys_vk_state(0x26) == 0);
    key_release(KH_KEYBOARD + 1);
    CHECK(nposted == 3 && events() == 0, "releasing twice does nothing");

    /* a tap between two looks is seen once, in both views */
    key_hold(KH_TOUCH, RETURN, 0x0D); key_release(KH_TOUCH);
    CHECK(dik(RETURN)); CHECK(!dik(RETURN)); CHECK(keys_vk_state(0x0D)); CHECK(!keys_vk_state(0x0D)); CHECK(events() == 2);

    /* several holders: DirectInput sees one press */
    key_hold(KH_PAD, UP, 0); key_hold(KH_TOUCH, UP, 0); CHECK(events() == 1); CHECK(dik(UP));
    key_release(KH_PAD); CHECK(events() == 0); CHECK(dik(UP), "touch still holds it");
    key_release(KH_TOUCH); CHECK(events() == 1); CHECK(!dik(UP));

    /* ... and so do the menus */
    nposted = 0; keys_vk_state(0x26);
    key_hold(KH_PAD, UP, 0x26); key_hold(KH_TOUCH, UP, 0x26); key_hold(KH_PAD, UP, 0x26); keys_vk_state(0x26);
    nposted = 0; key_release(KH_PAD); CHECK(nposted == 0 && keys_vk_state(0x26), "touch still holds it");
    key_release(KH_TOUCH); CHECK(nposted == 1 && posted[0].msg == WM_KEYUP && !keys_vk_state(0x26)); CHECK(dik(UP)); CHECK(events() == 2);

    /* one view only */
    nposted = 0;
    key_hold(KH_PAD, UP, 0); CHECK(nposted == 0 && events() == 1); key_release(KH_PAD); CHECK(nposted == 0 && events() == 1);
    key_hold(KH_TEXT, 0, 'A'); key_release(KH_TEXT); CHECK(nposted == 2 && events() == 0); CHECK(keys_vk_state('A') == 0x8001);

    /* a stick going from one side to the other changes keys */
    nposted = 0; dik(UP);
    key_hold(KH_STICK, LEFT, 0x25); dik(LEFT); key_hold(KH_STICK, UP, 0x26);
    CHECK(!dik(LEFT)); CHECK(dik(UP)); CHECK(nposted == 3 && posted[1].msg == WM_KEYUP && posted[1].vk == 0x25);
    key_release(KH_STICK);

    /* Alt sends system key messages; before there is a window nothing is sent, but the state is right */
    nposted = 0; key_hold(KH_PAD, 0x38, 0x12); key_release(KH_PAD);
    CHECK(nposted == 2 && posted[0].msg == WM_SYSKEYDOWN && posted[1].msg == WM_SYSKEYUP);
    nposted = 0; hwnd = 0; key_hold(KH_PAD, 0, 'B'); CHECK(nposted == 0 && keys_vk_state('B') == 0x8001 && keys_vk_state('B') == 0x8000);
    key_release(KH_PAD); CHECK(!keys_vk_state('B'));
    hwnd = 5;
    return test_done("keys");
}
