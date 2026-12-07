/* see widescreen.h */
#include <math.h>
#include "widescreen.h"

static const int race_h_list[WIDE_MODES - 1] = { 480, 600, 720, 768, 960 };

static int race_width(float a, int h) {
    if (a < 4.0f / 3.0f) a = 4.0f / 3.0f;
    return ((int)(h * a + 4) / 8) * 8;
}
void wide_modes(float a, int modes[WIDE_MODES][2]) {
    modes[0][0] = 640; modes[0][1] = 480;
    for (int i = 1; i < WIDE_MODES; i++) { modes[i][1] = race_h_list[i - 1]; modes[i][0] = race_width(a, modes[i][1]); }
}
void wide_race_mode(float a, int h, int *race_w, int *race_h) {
    int known = 0;
    for (int i = 0; i < WIDE_MODES - 1; i++) known |= race_h_list[i] == h;
    if (!known) h = 480;
    *race_w = race_width(a, h); *race_h = h;
}

void wide_camera(float a, float *fov, float *aspect) {
    if (!(a > 1.34f && *aspect > 1.33f && *aspect < 1.34f && *fov > 1 && *fov < 170)) return;
    *fov = 2 * atanf(tanf(*fov * (float)M_PI / 360) * a / *aspect) * 180 / (float)M_PI;
    *aspect = a;
}

WideView wide_view(int pw, int ph, unsigned vx, unsigned vy, unsigned vw, unsigned vh) {
    WideView v;
    v.W = pw; v.H = ph;
    v.k = v.W * 3 > v.H * 4 ? (4.0f / 3.0f) / (v.W / v.H) : 1.0f;
    v.sub = vw && (vw != (unsigned)pw || vh != (unsigned)ph || vx || vy);
    v.x = vx; v.y = vy; v.w = vw ? vw : v.W; v.h = vh ? vh : v.H;
    if (v.k != 1 && v.sub) { v.x = v.W / 2 + (v.x - v.W / 2) * v.k; v.w *= v.k; }
    return v;
}
int wide_projection(const WideView *v, float *m) {
    if (!(m[11] != 0 && m[0] != m[5])) return 1;   /* not a perspective */
    if (v->W * 3 != v->H * 4) {
        if (v->sub) m[0] = m[5] * 0.75f;
        else if (fabsf(m[0] * 4 - m[5] * 3) < 1e-3f * fabsf(m[5])) m[0] = m[5] * v->H / v->W;
    }
    return 0;
}
void wide_flat(const WideView *v, float *p, int stride, int n) {
    if (v->k == 1 || v->sub) return;   /* inside a sub-viewport the viewport itself is corrected */
    int step = n % 4 == 0 ? 4 : n;
    for (int q = 0; q < n; q += step) {
        float a = 1e9f, b = -1e9f, *f = p + (long)q * stride;
        for (int i = 0; i < step; i++) { float *o = f + (long)i * stride, x = o[3] != 0 ? o[0] / o[3] : 0; if (x < a) a = x; if (x > b) b = x; }
        if (b - a > 1.9f) continue;        /* (nearly) the whole width: fades, backdrops */
        for (int i = 0; i < step; i++) f[(long)i * stride] *= v->k;
    }
}
void wide_scissor(const WideView *v, int scale, int sc[4]) {
    sc[0] = (int)(v->x * scale); sc[1] = (int)((v->H - v->y - v->h) * scale);
    sc[2] = (int)(v->w * scale + 0.5f); sc[3] = (int)(v->h * scale + 0.5f);
}

void wide_fit(int pw, int ph, int sw, int sh, int r[4]) {
    float pa = (float)pw / ph, sa = (float)sw / sh;
    r[2] = sw; r[3] = sh;
    if (sa > pa) r[2] = (int)(sh * pa + 0.5f); else r[3] = (int)(sw / pa + 0.5f);
    r[0] = (sw - r[2]) / 2; r[1] = (sh - r[3]) / 2;
}
void wide_unfit(int pw, int ph, int sw, int sh, float fx, float fy, int *px, int *py) {
    float pa = (float)pw / ph, sa = (float)sw / sh, vw = 1, vh = 1;
    if (sa > pa) vw = pa / sa; else vh = sa / pa;
    float x = (fx - (1 - vw) / 2) / vw, y = (fy - (1 - vh) / 2) / vh;
    if (x < 0) x = 0;
    if (x > 1) x = 1;
    if (y < 0) y = 0;
    if (y > 1) y = 1;
    *px = (int)(x * pw); *py = (int)(y * ph);
    if (*px >= pw) *px = pw - 1;
    if (*py >= ph) *py = ph - 1;
}
