/* Touch controls (Android, or desktop with C2_TOUCH=1), mapped to 1nsane's default keys.
 *  races: steer left/right, rear view / map / DIFF LOCK (left), gas / brake / handbrake,
 *         rescue / repair / rollover, camera, pause (right); all clear of the HUD
 *  menus: left/right/up/down arrows, OK (Enter), back (Esc)
 *  anywhere else: Enter (the pre-race instructions and result screens wait for it)
 *  three fingers at once on empty screen: performance readout on/off; tap the readout: next frame rate cap
 * They hide while a game controller is in use and come back on the next touch. What fingers do is in fingers.c;
 * here: events, drawing and the readout. Artwork: platform/touch_atlas.h (tools/make_touch_atlas.py). */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "plat.h"
#include "../win32/win32.h"
#include "fingers.h"
#include "touch_atlas.h"

extern int d3d_racing(void);
extern int d3d_frame_count(void);
extern void d3d_perf(float *fps, float *game, float *gl, float *swap);

static int visible, pad_mode;
static GLuint prog, vbo, vao, tex;
static GLint u_sc;
/* performance readout: a three-finger tap toggles it, a tap on it steps the frame rate cap
   (30 / 60 / 120 / unlimited); C2_PERF=1 shows it on the desktop */
static int perf_on;
static GLuint prog_c, vbo_c, vao_c;
static GLint u_sc_c;

static TouchNow now(void) {
    int w, h; plat_drawable_size(&w, &h);
    return (TouchNow){ game_ms(), d3d_frame_count(), d3d_racing(), fingers_aspect(w, h) };
}
void touch_init(void) {
    perf_on = getenv("C2_PERF") != NULL;
#ifdef __ANDROID__
    visible = 1;
#else
    visible = getenv("C2_TOUCH") != NULL;
#endif
}
void touch_gamepad(int active) {
    if (active && !pad_mode) { TouchNow t = now(); fingers_let_go(&t); LOG("touch: hidden (game controller)"); }
    pad_mode = active;
}
void touch_tick(void) { TouchNow t = now(); fingers_tick(&t); }

void touch_event(SDL_Event *e) {
    if (!visible) return;
    TouchNow t = now();
    float x = e->tfinger.x * t.aspect, y = e->tfinger.y;
    int did = TOUCH_NONE;
    if (e->type == SDL_FINGERDOWN) did = fingers_down(&t, e->tfinger.fingerId, x, y, perf_on);
    else if (e->type == SDL_FINGERMOTION) fingers_move(&t, e->tfinger.fingerId, x, y);
    else fingers_up(&t, e->tfinger.fingerId);
    if (did == TOUCH_READOUT) { perf_on = !perf_on; LOG("performance readout %s", perf_on ? "on" : "off"); }
    else if (did == TOUCH_NEXT_CAP) plat_cycle_fps_cap();
    else if (pad_mode) { pad_mode = 0; LOG("touch: shown"); }
}

static const char *VS = "#version 300 es\nin vec2 p; in vec2 t; in float k; out vec2 v; out float kk; uniform vec2 sc;\n"
    "void main() { gl_Position = vec4(p.x * sc.x - 1.0, 1.0 - p.y * sc.y, 0.0, 1.0); v = t; kk = k; }\n";
static const char *FS = "#version 300 es\nprecision mediump float; in vec2 v; in float kk; uniform sampler2D tx; out vec4 o;\n"
    "void main() { vec4 c = texture(tx, v); o = vec4(c.rgb * (1.0 + 0.6 * kk), c.a * (0.55 + 0.4 * kk)); }\n";
static GLuint sh(GLenum t, const char *s) { GLuint x = glCreateShader(t); glShaderSource(x, 1, &s, NULL); glCompileShader(x); return x; }
static void gl_setup(void) {
    prog = glCreateProgram();
    glAttachShader(prog, sh(GL_VERTEX_SHADER, VS)); glAttachShader(prog, sh(GL_FRAGMENT_SHADER, FS));
    glBindAttribLocation(prog, 0, "p"); glBindAttribLocation(prog, 1, "t"); glBindAttribLocation(prog, 2, "k");
    glLinkProgram(prog);
    u_sc = glGetUniformLocation(prog, "sc");
    glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
    uLongf n = TOUCH_ATLAS_W * TOUCH_ATLAS_H * 4;
    unsigned char *px = malloc(n);
    uncompress(px, &n, touch_atlas_z, touch_atlas_zlen);
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, TOUCH_ATLAS_W, TOUCH_ATLAS_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    free(px);
}
/* readout: coloured quads, a 3x5 pixel font */
static float vb[8192]; static int nvb;
static void quad(float x0, float y0, float x1, float y1) {
    if (nvb + 12 > 8192) return;
    float q[12] = { x0, y0, x1, y0, x0, y1, x1, y0, x1, y1, x0, y1 };
    memcpy(vb + nvb, q, sizeof q); nvb += 12;
}
static const char *FONT_CH = "0123456789.FPSGAMEWLC:UNIT";
static const unsigned char FONT[][5] = {
    {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},{7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7},
    {0,0,0,0,2},{7,4,6,4,4},{7,5,7,4,4},{7,4,7,1,7},{7,4,5,5,7},{7,5,7,5,5},{5,7,7,5,5},{7,4,6,4,7},{5,5,7,7,5},{4,4,4,4,7},
    {7,4,4,4,7},{0,2,0,2,0},{5,5,5,5,7},{5,7,7,7,5},{7,2,2,2,7},{7,2,2,2,2},
};
static void text(float x, float y, float px, const char *str) {
    for (const char *c = str; *c; c++, x += px * 4) {
        const char *f = strchr(FONT_CH, *c);
        if (!f || !*c) continue;
        const unsigned char *g = FONT[f - FONT_CH];
        for (int r = 0; r < 5; r++) for (int b = 0; b < 3; b++)
            if (g[r] & (4 >> b)) quad(x + b * px, y + r * px, x + (b + 1) * px, y + (r + 1) * px);
    }
}
static const char *VSC = "#version 300 es\nin vec2 p; uniform vec2 sc; void main() { gl_Position = vec4(p.x * sc.x - 1.0, 1.0 - p.y * sc.y, 0.0, 1.0); }\n";
static const char *FSC = "#version 300 es\nprecision mediump float; uniform vec4 col; out vec4 o; void main() { o = col; }\n";
static void flush_col(float r, float g, float b, float a) {
    if (!nvb) return;
    glUniform4f(glGetUniformLocation(prog_c, "col"), r, g, b, a);
    glBufferData(GL_ARRAY_BUFFER, nvb * sizeof(float), vb, GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, nvb / 2);
    nvb = 0;
}
static void perf_draw(float aspect) {
    if (!prog_c) {
        prog_c = glCreateProgram();
        glAttachShader(prog_c, sh(GL_VERTEX_SHADER, VSC)); glAttachShader(prog_c, sh(GL_FRAGMENT_SHADER, FSC));
        glBindAttribLocation(prog_c, 0, "p");
        glLinkProgram(prog_c);
        u_sc_c = glGetUniformLocation(prog_c, "sc");
        glGenVertexArrays(1, &vao_c); glGenBuffers(1, &vbo_c);
    }
    float fps, game, gl, sw; d3d_perf(&fps, &game, &gl, &sw);
    char cap[16], line[96];
    if (plat_fps_cap()) snprintf(cap, sizeof cap, "%d", plat_fps_cap()); else snprintf(cap, sizeof cap, "UNLIMIT");
    snprintf(line, sizeof line, "FPS %.0f  CAP %s  GAME %.1f  GL %.1f  SWAP %.1f", fps, cap, game, gl, sw);
    glUseProgram(prog_c);
    glUniform2f(u_sc_c, 2.0f / aspect, 2.0f);
    glBindVertexArray(vao_c); glBindBuffer(GL_ARRAY_BUFFER, vbo_c);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, 0, 8, (void *)0);
    for (int i = 1; i < 6; i++) glDisableVertexAttribArray(i);
    quad(0.01f, 0.005f, 0.02f + strlen(line) * 0.032f, 0.06f); flush_col(0, 0, 0, 0.6f);
    text(0.02f, 0.015f, 0.008f, line); flush_col(1, 1, 0.3f, 1);
}
static void buttons_draw(const TouchNow *t) {
    if (!prog) gl_setup();
    TouchButton btns[TOUCH_MAX];
    float v[TOUCH_MAX * 6 * 5]; int n = 0;
    for (int i = 0, nb = fingers_buttons(t, btns); i < nb; i++) {
        TouchButton *b = &btns[i];
        float u0 = (float)(b->art % 8) * TOUCH_ATLAS_CELL / TOUCH_ATLAS_W, v0 = (float)(b->art / 8) * TOUCH_ATLAS_CELL / TOUCH_ATLAS_H;
        float u1 = u0 + (float)TOUCH_ATLAS_CELL / TOUCH_ATLAS_W, v1 = v0 + (float)TOUCH_ATLAS_CELL / TOUCH_ATLAS_H;
        float k = b->held ? 1.0f : 0.0f;
        float q[6][5] = { {b->x - b->r, b->y - b->r, u0, v0, k}, {b->x + b->r, b->y - b->r, u1, v0, k}, {b->x - b->r, b->y + b->r, u0, v1, k},
                          {b->x + b->r, b->y - b->r, u1, v0, k}, {b->x + b->r, b->y + b->r, u1, v1, k}, {b->x - b->r, b->y + b->r, u0, v1, k} };
        memcpy(v + n * 5, q, sizeof q); n += 6;
    }
    glUseProgram(prog);
    glUniform2f(u_sc, 2.0f / t->aspect, 2.0f);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, n * 5 * sizeof(float), v, GL_STREAM_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, 0, 20, (void *)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 2, GL_FLOAT, 0, 20, (void *)8);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 1, GL_FLOAT, 0, 20, (void *)16);
    for (int i = 3; i < 6; i++) glDisableVertexAttribArray(i);
    glDrawArrays(GL_TRIANGLES, 0, n);
}
void touch_draw(void) {
    int buttons = visible && !pad_mode;
    if (!perf_on && !buttons) return;
    TouchNow t = now();
    int w, h; plat_drawable_size(&w, &h);
    glBindFramebuffer(GL_FRAMEBUFFER, 0); glViewport(0, 0, w, h);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_SCISSOR_TEST);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    if (perf_on) perf_draw(t.aspect);
    if (buttons) buttons_draw(&t);
    glDisable(GL_BLEND);
}
