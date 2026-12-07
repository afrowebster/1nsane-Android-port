#include "test.h"
#include "../win32/widescreen.h"

static const float ASPECTS[] = { 4.0f / 3, 16.0f / 10, 16.0f / 9, 20.0f / 9 };
#define EACH_ASPECT(a) for (int ai_ = 0; ai_ < 4; ai_++) for (float a = ASPECTS[ai_], *o_ = &a; o_; o_ = NULL)

/* a 4:3 perspective as the game makes it (row vectors; w = z) */
static void persp43(float *m) { memset(m, 0, 64); m[0] = 1.5f; m[5] = 2.0f; m[10] = 1; m[11] = 1; m[14] = -1; }

static void modes(void) {
    EACH_ASPECT(a) {
        int m[WIDE_MODES][2]; wide_modes(a, m);
        CHECK(m[0][0] == 640 && m[0][1] == 480);
        for (int i = 1; i < WIDE_MODES; i++) {
            CHECK(m[i][0] % 8 == 0 && NEAR(m[i][0], m[i][1] * a, 4.01), "%dx%d at %.3f", m[i][0], m[i][1], a);
            int w, h; wide_race_mode(a, m[i][1], &w, &h);
            CHECK(w == m[i][0] && h == m[i][1], "the registry must name an offered mode");
        }
        int w, h; wide_race_mode(a, 1234, &w, &h);
        CHECK(h == 480 && w == m[1][0]);
    }
    int w, h; wide_race_mode(0.6f, 600, &w, &h);   /* narrower than 4:3 */
    CHECK(w == 800 && h == 600);
}
static void camera(void) {
    EACH_ASPECT(a) {
        float fov = 60, asp = 4.0f / 3; wide_camera(a, &fov, &asp);
        float v0 = tanf(30 * (float)M_PI / 180) * 0.75f, v1 = tanf(fov * (float)M_PI / 360) / asp;
        CHECK(NEAR(v0, v1, 1e-5), "the vertical view must not change");
        CHECK(NEAR(asp, a, 1e-5));
    }
    float fov = 60, asp = 1; wide_camera(16.0f / 9, &fov, &asp);
    CHECK(fov == 60 && asp == 1, "only the 4:3 camera is widened");
}
static void world(void) {
    EACH_ASPECT(a) {
        int w, h; wide_race_mode(a, 720, &w, &h);
        WideView v = wide_view(w, h, 0, 0, w, h);
        float m[16]; persp43(m);
        CHECK(wide_projection(&v, m) == 0);
        CHECK(m[5] == 2.0f && NEAR(m[0] * w, m[5] * h, 1e-2), "a square must be square on the screen");
        CHECK(v.x == 0 && v.w == w && !v.sub);
    }
    /* a camera already widened by wide_camera stays as it is */
    WideView v = wide_view(1280, 720, 0, 0, 1280, 720);
    float m[16]; persp43(m); m[0] = 2.0f * 720 / 1280; float was = m[0];
    wide_projection(&v, m); CHECK(m[0] == was);
}
static void quad(float *p, float x0, float x1, float w) {
    float x[4] = { x0, x1, x0, x1 };
    for (int i = 0; i < 4; i++) { p[i * 4] = x[i] * w; p[i * 4 + 1] = 0; p[i * 4 + 2] = 0; p[i * 4 + 3] = w; }
}
static void hud(void) {
    float m[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
    WideView v = wide_view(1280, 720, 0, 0, 1280, 720);
    CHECK(wide_projection(&v, m) == 1);
    float p[32]; quad(p, 0.8f, 1.0f, 2); quad(p + 16, -1, 1, 1);
    wide_flat(&v, p, 4, 8);
    CHECK(NEAR(p[4] / p[7], 0.75, 1e-6), "the right edge of the HUD is the right edge of the centre 4:3 area");
    CHECK(NEAR((p[4] - p[0]) / p[3] * 1280 / 2, 0.2 * 960 / 2, 1e-3), "and as wide as at 4:3");
    CHECK(p[16] == -1 && p[20] == 1, "a fade keeps covering the whole screen");
    v = wide_view(640, 480, 0, 0, 640, 480); quad(p, 0.8f, 1.0f, 1); wide_flat(&v, p, 4, 4);
    CHECK(p[4] == 1.0f, "menus stay");
}
static void sub_viewports(void) {
    EACH_ASPECT(a) for (int scale = 1; scale <= 3; scale++) {
        int w, h; wide_race_mode(a, 480, &w, &h);
        /* the game stretches the checkpoint arrow's viewport (290..350 of 640) by width / 640 */
        unsigned x0 = 290 * w / 640, x1 = 350 * w / 640;
        WideView v = wide_view(w, h, x0, 390, x1 - x0, 60);
        CHECK(v.sub && NEAR(v.w, 60, 1.5) && NEAR(v.h, 60, 0), "%.1fx%.1f", v.w, v.h);
        CHECK(NEAR(v.x + v.w / 2, w / 2.0, 1.5));
        float m[16]; persp43(m); wide_projection(&v, m);
        CHECK(NEAR(m[0], 1.5, 1e-6), "its contents stay 4:3");
        int sc[4]; wide_scissor(&v, scale, sc);
        CHECK(sc[0] >= 0 && sc[0] + sc[2] <= w * scale && sc[1] == (h - 450) * scale && sc[3] == 60 * scale);
        CHECK(NEAR(sc[0], v.x * scale, 1) && NEAR(sc[2], v.w * scale, 0.51));
    }
    WideView v = wide_view(1280, 720, 0, 0, 0, 0);   /* no viewport set: the whole picture */
    int sc[4]; wide_scissor(&v, 2, sc);
    CHECK(!v.sub && sc[0] == 0 && sc[1] == 0 && sc[2] == 2560 && sc[3] == 1440);
}
static void on_screen(void) {
    static const int scr[][2] = { { 1280, 720 }, { 2992, 1344 }, { 1024, 768 }, { 600, 800 } };
    for (int i = 0; i < 4; i++) {
        int sw = scr[i][0], sh = scr[i][1], r[4]; wide_fit(640, 480, sw, sh, r);
        CHECK(r[0] >= 0 && r[1] >= 0 && (r[2] == sw || r[3] == sh) && NEAR(r[2] * 3.0, r[3] * 4.0, 4));
        for (int x = 1; x < 640; x += 71) for (int y = 1; y < 480; y += 67) {
            int px, py; wide_unfit(640, 480, sw, sh, (r[0] + (x + .5f) * r[2] / 640) / sw, (r[1] + (y + .5f) * r[3] / 480) / sh, &px, &py);
            CHECK(abs(px - x) <= 1 && abs(py - y) <= 1, "%d,%d -> %d,%d", x, y, px, py);
        }
        int px, py; wide_unfit(640, 480, sw, sh, 0, 0, &px, &py); CHECK(px == 0 && py == 0);
        wide_unfit(640, 480, sw, sh, 1, 1, &px, &py); CHECK(px == 639 && py == 479);
    }
}
int main(void) { modes(); camera(); world(); hud(); sub_viewports(); on_screen(); return test_done("widescreen"); }
