/* see keys.h */
#include <SDL_scancode.h>
#include "win32.h"
#include "keys.h"

/* every key the game can see: DirectInput code, SDL scancode, virtual key and name (US layout). A DirectInput
   code is the keyboard's scan code, plus 0x80 for the extended (E0) keys; plain keys come first, so that a
   virtual key two keys share (Enter, Shift, ...) finds the plain one */
#define SC(k) SDL_SCANCODE_##k
static const struct { uint8_t dik; int sdl; uint8_t vk; const char *name; } keys[] = {
    {0x01, SC(ESCAPE), 0x1B, "Esc"}, {0x02, SC(1), '1', "1"}, {0x03, SC(2), '2', "2"}, {0x04, SC(3), '3', "3"},
    {0x05, SC(4), '4', "4"}, {0x06, SC(5), '5', "5"}, {0x07, SC(6), '6', "6"}, {0x08, SC(7), '7', "7"},
    {0x09, SC(8), '8', "8"}, {0x0A, SC(9), '9', "9"}, {0x0B, SC(0), '0', "0"}, {0x0C, SC(MINUS), 0xBD, "-"},
    {0x0D, SC(EQUALS), 0xBB, "="}, {0x0E, SC(BACKSPACE), 0x08, "Backspace"}, {0x0F, SC(TAB), 0x09, "Tab"},
    {0x10, SC(Q), 'Q', "Q"}, {0x11, SC(W), 'W', "W"}, {0x12, SC(E), 'E', "E"}, {0x13, SC(R), 'R', "R"},
    {0x14, SC(T), 'T', "T"}, {0x15, SC(Y), 'Y', "Y"}, {0x16, SC(U), 'U', "U"}, {0x17, SC(I), 'I', "I"},
    {0x18, SC(O), 'O', "O"}, {0x19, SC(P), 'P', "P"}, {0x1A, SC(LEFTBRACKET), 0xDB, "["},
    {0x1B, SC(RIGHTBRACKET), 0xDD, "]"}, {0x1C, SC(RETURN), 0x0D, "Enter"}, {0x1D, SC(LCTRL), 0x11, "Ctrl"},
    {0x1E, SC(A), 'A', "A"}, {0x1F, SC(S), 'S', "S"}, {0x20, SC(D), 'D', "D"}, {0x21, SC(F), 'F', "F"},
    {0x22, SC(G), 'G', "G"}, {0x23, SC(H), 'H', "H"}, {0x24, SC(J), 'J', "J"}, {0x25, SC(K), 'K', "K"},
    {0x26, SC(L), 'L', "L"}, {0x27, SC(SEMICOLON), 0xBA, ";"}, {0x28, SC(APOSTROPHE), 0xDE, "'"},
    {0x29, SC(GRAVE), 0xC0, "`"}, {0x2A, SC(LSHIFT), 0x10, "Shift"}, {0x2B, SC(BACKSLASH), 0xDC, "\\"},
    {0x2C, SC(Z), 'Z', "Z"}, {0x2D, SC(X), 'X', "X"}, {0x2E, SC(C), 'C', "C"}, {0x2F, SC(V), 'V', "V"},
    {0x30, SC(B), 'B', "B"}, {0x31, SC(N), 'N', "N"}, {0x32, SC(M), 'M', "M"}, {0x33, SC(COMMA), 0xBC, ","},
    {0x34, SC(PERIOD), 0xBE, "."}, {0x35, SC(SLASH), 0xBF, "/"}, {0x36, SC(RSHIFT), 0x10, "Right Shift"},
    {0x37, SC(KP_MULTIPLY), 0x6A, "Num *"}, {0x38, SC(LALT), 0x12, "Alt"}, {0x39, SC(SPACE), 0x20, "Space"},
    {0x3A, SC(CAPSLOCK), 0x14, "Caps Lock"}, {0x3B, SC(F1), 0x70, "F1"}, {0x3C, SC(F2), 0x71, "F2"},
    {0x3D, SC(F3), 0x72, "F3"}, {0x3E, SC(F4), 0x73, "F4"}, {0x3F, SC(F5), 0x74, "F5"},
    {0x40, SC(F6), 0x75, "F6"}, {0x41, SC(F7), 0x76, "F7"}, {0x42, SC(F8), 0x77, "F8"},
    {0x43, SC(F9), 0x78, "F9"}, {0x44, SC(F10), 0x79, "F10"}, {0x45, SC(NUMLOCKCLEAR), 0, NULL},
    {0x46, SC(SCROLLLOCK), 0, NULL}, {0x47, SC(KP_7), 0x67, "Num 7"}, {0x48, SC(KP_8), 0x68, "Num 8"},
    {0x49, SC(KP_9), 0x69, "Num 9"}, {0x4A, SC(KP_MINUS), 0x6D, "Num -"}, {0x4B, SC(KP_4), 0x64, "Num 4"},
    {0x4C, SC(KP_5), 0x65, "Num 5"}, {0x4D, SC(KP_6), 0x66, "Num 6"}, {0x4E, SC(KP_PLUS), 0x6B, "Num +"},
    {0x4F, SC(KP_1), 0x61, "Num 1"}, {0x50, SC(KP_2), 0x62, "Num 2"}, {0x51, SC(KP_3), 0x63, "Num 3"},
    {0x52, SC(KP_0), 0x60, "Num 0"}, {0x53, SC(KP_PERIOD), 0x6E, "Num Del"}, {0x57, SC(F11), 0x7A, "F11"},
    {0x58, SC(F12), 0x7B, "F12"}, {0x9C, SC(KP_ENTER), 0x0D, "Num Enter"},
    {0x9D, SC(RCTRL), 0x11, "Right Ctrl"}, {0xB5, SC(KP_DIVIDE), 0x6F, "Num /"},
    {0xB8, SC(RALT), 0x12, "Right Alt"}, {0xC5, SC(PAUSE), 0, NULL}, {0xC7, SC(HOME), 0x24, "Home"},
    {0xC8, SC(UP), 0x26, "Up"}, {0xC9, SC(PAGEUP), 0x21, "Page Up"}, {0xCB, SC(LEFT), 0x25, "Left"},
    {0xCD, SC(RIGHT), 0x27, "Right"}, {0xCF, SC(END), 0x23, "End"}, {0xD0, SC(DOWN), 0x28, "Down"},
    {0xD1, SC(PAGEDOWN), 0x22, "Page Down"}, {0xD2, SC(INSERT), 0x2D, "Insert"},
    {0xD3, SC(DELETE), 0x2E, "Delete"},
};
#undef SC
#define EACH_KEY(i) for (int i = 0; i < (int)(sizeof keys / sizeof *keys); i++)

int key_dik(int scancode) {
    if (scancode == SDL_SCANCODE_AC_BACK) scancode = SDL_SCANCODE_ESCAPE;   /* Android's back */
    EACH_KEY(i) if (keys[i].sdl == scancode) return keys[i].dik;
    return 0;
}
int key_vk(int dik) { EACH_KEY(i) if (keys[i].dik == dik) return keys[i].vk; return 0; }
int key_dik_from_vk(int vk) { if (vk) EACH_KEY(i) if (keys[i].vk == vk) return keys[i].dik; return 0; }
const char *key_name(int dik) { EACH_KEY(i) if (keys[i].dik == dik) return keys[i].name; return NULL; }

/* ---- what is held, and by how many ---- */
static struct { uint8_t dik, vk; } held[KH_COUNT];
static uint8_t dik_n[256], vk_n[256];

/* DirectInput: a key released before the game has polled stays down until the next poll */
static uint8_t dik_state[256], dik_seen[256], dik_pending_up[256];
static KeyEvent ev[256];
static int ev_head, ev_tail;
/* virtual keys: pressed since the game last looked */
static uint8_t vk_tapped[256];

static void dik_edge(int dik, int down) {
    if (down) { dik_seen[dik] = 0; dik_pending_up[dik] = 0; dik_state[dik] = 0x80; }
    else if (dik_seen[dik]) dik_state[dik] = 0;
    else dik_pending_up[dik] = 1;
    int n = (ev_tail + 1) & 255;
    if (n != ev_head) { ev[ev_tail] = (KeyEvent){ (uint8_t)dik, (uint8_t)down, game_ms() }; ev_tail = n; }
}
static void vk_message(int vk, int down, int was_down) {
    uint32_t h = user32_main_hwnd(), lp = 1 | (uint32_t)vk << 16;
    if (!h) return;
    if (down) user32_post(h, vk == 0x12 ? WM_SYSKEYDOWN : WM_KEYDOWN, vk, lp | (was_down ? 1u << 30 : 0));
    else user32_post(h, vk == 0x12 ? WM_SYSKEYUP : WM_KEYUP, vk, lp | 0xC0000000u);
}

void key_release(int holder) {
    int dik = held[holder].dik, vk = held[holder].vk;
    held[holder].dik = held[holder].vk = 0;
    if (dik && --dik_n[dik] == 0) dik_edge(dik, 0);
    if (vk && --vk_n[vk] == 0) vk_message(vk, 0, 1);
}
void key_hold(int holder, int dik, int vk) {
    dik &= 0xff; vk &= 0xff;
    int again = (dik || vk) && held[holder].dik == dik && held[holder].vk == vk;
    if (!again) {
        key_release(holder);
        held[holder].dik = dik; held[holder].vk = vk;
        if (dik && dik_n[dik]++ == 0) dik_edge(dik, 1);
    }
    if (vk) {
        vk_tapped[vk] = 1;
        vk_message(vk, 1, vk_n[vk] > 0);
        if (!again) vk_n[vk]++;
    }
}

/* ---- the game's two views ---- */
void keys_dinput_state(uint8_t out[256]) {
    memcpy(out, dik_state, 256);
    for (int i = 0; i < 256; i++) {
        dik_seen[i] = 1;
        if (dik_pending_up[i]) { dik_pending_up[i] = 0; dik_state[i] = 0; }
    }
}
int keys_dinput_event(int i, KeyEvent *e) {
    int at = (ev_head + i) & 255;
    if (i >= ((ev_tail - ev_head) & 255)) return 0;
    *e = ev[at];
    return 1;
}
void keys_dinput_drop(int n) { ev_head = (ev_head + n) & 255; }
int keys_vk_state(int vk) {
    vk &= 0xff;
    int r = (vk_n[vk] || vk_tapped[vk] ? 0x8000 : 0) | vk_tapped[vk];
    vk_tapped[vk] = 0;
    return r;
}
