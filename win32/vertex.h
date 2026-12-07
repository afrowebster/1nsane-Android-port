#pragma once
#include <stdint.h>
/* D3D7 vertex processing on the CPU: transform, light, fog. Plain arithmetic on the state below: no GL, no
 * guest memory, no surfaces. Includes the widescreen corrections (widescreen.h) and GL's clip space. */

/* the numbers of the D3D device state */
typedef struct {
    uint32_t rs[256];                 /* render states */
    uint32_t tss[8][32];              /* texture stage states */
    float world[16], view[16], proj[16];
    struct { uint32_t x, y, w, h; float mn, mx; } vp;
    float mat[17];                    /* diffuse 4, ambient 4, specular 4, emissive 4, power */
    struct { uint32_t type; float d[4], s[4], a[4], pos[3], dir[3], range, falloff, att0, att1, att2, theta, phi; int on; } light[16];
} D3DState;
void d3d_defaults(D3DState *s);

/* a finished vertex: clip space position, diffuse and specular colour (RGBA), two texture coordinates, fog (1: none) */
typedef struct { float x, y, z, w; uint8_t c[4], s[4]; float u0, v0, u1, v1, fog; } GVert;

int fvf_stride(uint32_t fvf);         /* bytes per vertex of a D3D vertex format */
/* n vertices at src -> out, for a picture of pic_w x pic_h; returns 1 when they were 2D drawing */
int vertex_process(const D3DState *s, int pic_w, int pic_h, uint32_t fvf, const void *src, int stride, int n, GVert *out);

void mat_identity(float *m);
void mat_mul(const float *a, const float *b, float *o);   /* o = a * b, row vectors; o may be a or b */
