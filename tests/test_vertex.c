/* D3D7 vertex processing: known vertices in, clip space / colours / fog out */
#include "test.h"
#include "../win32/vertex.h"

static D3DState s;
static void setf(int rs, float f) { memcpy(&s.rs[rs], &f, 4); }
static void view(int w, int h) { s.vp.x = s.vp.y = 0; s.vp.w = w; s.vp.h = h; s.vp.mn = 0; s.vp.mx = 1; }
/* left-handed perspective, 90 degrees vertically, near 1, far 101 */
static void perspective(float aspect) { memset(s.proj, 0, 64); s.proj[0] = 1 / aspect; s.proj[5] = 1; s.proj[10] = 1.01f; s.proj[11] = 1; s.proj[14] = -1.01f; }
#define IS(v, X, Y) (NEAR((v).x / (v).w, X, 1e-4) && NEAR((v).y / (v).w, Y, 1e-4))

int main(void) {
    GVert o[4];
    CHECK(fvf_stride(0x1c4) == 32, "TL vertex"); CHECK(fvf_stride(0x112) == 32, "position, normal, uv"); CHECK(fvf_stride(0x252) == 44);

    /* already transformed: pixels -> clip space */
    d3d_defaults(&s); view(640, 480);
    struct { float x, y, z, rhw; uint32_t d, sp; float u, v; } tl[4] = {
        { 0, 0, 0, 1, 0x80ff4020, 0x40000000, .25f, .5f }, { 640, 0, 0, 1, ~0u, 0, 0, 0 }, { 320, 240, .5f, .5f, ~0u, 0, 0, 0 }, { 320, 480, 1, 0, ~0u, 0, 0, 0 } };
    CHECK(vertex_process(&s, 640, 480, 0x1c4, tl, 32, 4, o) == 1, "2D");
    CHECK(IS(o[0], -1, 1) && IS(o[1], 1, 1) && IS(o[2], 0, 0) && IS(o[3], 0, -1)); CHECK(o[2].w == 2 && o[3].w == 1, "1/rhw; 0 is no distance");
    CHECK(o[0].z > -1 && o[3].z < 1, "just inside GL's clip planes");
    CHECK(o[0].c[0] == 0xff && o[0].c[1] == 0x40 && o[0].c[2] == 0x20 && o[0].c[3] == 0x80 && o[0].u0 == .25f && o[0].v0 == .5f && o[0].fog == 1);
    s.rs[28] = 1; vertex_process(&s, 640, 480, 0x1c4, tl, 32, 1, o); CHECK(NEAR(o[0].fog, 64 / 255., 1e-5), "fog from specular alpha");

    /* 3D: transform, and the same height of view on a wide picture */
    d3d_defaults(&s); view(640, 480); perspective(4 / 3.f); s.rs[137] = 0; s.world[14] = 10;
    struct { float x, y, z; uint32_t d; } p[2] = { { 0, 0, 0, 0xff102030 }, { 10, 10, 10, ~0u } };
    CHECK(vertex_process(&s, 640, 480, 0x42, p, 16, 2, o) == 0);
    CHECK(IS(o[0], 0, 0) && o[0].w == 10); CHECK(IS(o[1], .375, .5) && o[1].w == 20); CHECK(o[0].c[0] == 0x10 && o[0].c[2] == 0x30);
    float y43 = o[1].y / o[1].w; view(856, 480); vertex_process(&s, 856, 480, 0x42, p, 16, 2, o); CHECK(NEAR(o[1].y / o[1].w, y43, 1e-5));
    /* a viewport in the right lower quarter */
    d3d_defaults(&s); perspective(1); s.rs[137] = 0; s.world[14] = 10; s.vp.x = 320; s.vp.y = 240; s.vp.w = 320; s.vp.h = 240;
    vertex_process(&s, 640, 480, 0x42, p, 16, 1, o); CHECK(IS(o[0], .5, -.5));

    /* fog by distance: linear 10..30, at 10 and 20 */
    view(640, 480); s.rs[28] = 1; s.rs[140] = 3; setf(36, 10); setf(37, 30);
    vertex_process(&s, 640, 480, 0x42, p, 16, 2, o); CHECK(NEAR(o[0].fog, 1, 1e-5) && NEAR(o[1].fog, .5, 1e-5));
    s.rs[140] = 1; setf(38, .1f); vertex_process(&s, 640, 480, 0x42, p, 16, 1, o); CHECK(NEAR(o[0].fog, exp(-1), 1e-5));

    /* a directional light from above: full on a floor, ambient only on a ceiling */
    d3d_defaults(&s); view(640, 480); perspective(1); s.rs[139] = 0xff333333;
    for (int i = 0; i < 8; i++) s.mat[i] = 1;
    s.light[0].type = 3; s.light[0].on = 1; s.light[0].dir[1] = -1; s.light[0].d[0] = .5f;
    float n[2][6] = { { 0, 0, 5, 0, 1, 0 }, { 0, 0, 5, 0, -1, 0 } };
    vertex_process(&s, 640, 480, 0x12, n, 24, 2, o);
    CHECK(abs(o[0].c[0] - 178) <= 1 && abs(o[0].c[1] - 51) <= 1 && o[0].c[3] == 255, "%d %d", o[0].c[0], o[0].c[1]); CHECK(abs(o[1].c[0] - 51) <= 1);

    /* matrices may be multiplied in place */
    float a[16], b[16]; mat_identity(a); mat_identity(b); a[12] = 3; b[0] = 2; mat_mul(a, b, a); CHECK(a[12] == 6 && a[0] == 2 && a[15] == 1);
    return test_done("vertex");
}
