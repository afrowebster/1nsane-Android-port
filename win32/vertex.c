/* see vertex.h */
#include <math.h>
#include <string.h>
#include "vertex.h"
#include "widescreen.h"

void mat_identity(float *m) { memset(m, 0, 64); m[0] = m[5] = m[10] = m[15] = 1; }
void mat_mul(const float *a, const float *b, float *o) {   /* row-vector convention: o = a * b */
    float r[16];
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++)
        r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j] + a[i * 4 + 3] * b[12 + j];
    memcpy(o, r, 64);
}

void d3d_defaults(D3DState *s) {
    memset(s, 0, sizeof *s);
    uint32_t *rs = s->rs;
    rs[4] = 1; rs[7] = 1; rs[8] = 3; rs[9] = 2; rs[14] = 1; rs[16] = 1; rs[19] = 2; rs[20] = 1; rs[22] = 3; rs[23] = 4;
    rs[25] = 8; rs[29] = 0; rs[34] = 0; rs[38] = 0x3f800000u; rs[37] = 0x3f800000u; rs[60] = 0xffffffffu;
    rs[136] = 1; rs[137] = 1; rs[141] = 1; rs[145] = 1; rs[146] = 2;
    for (int i = 0; i < 8; i++) {
        uint32_t *t = s->tss[i];
        t[1] = i == 0 ? 4 : 1; t[2] = 2; t[3] = 1; t[4] = i == 0 ? 2 : 1; t[5] = 2; t[6] = 1; t[11] = i;
        t[12] = t[13] = t[14] = 1; t[16] = 1; t[17] = 1; t[18] = 1;
    }
    mat_identity(s->world); mat_identity(s->view); mat_identity(s->proj);
}

int fvf_stride(uint32_t fvf) {
    int n = 0;
    switch (fvf & 0xe) { case 2: n = 12; break; case 4: n = 16; break; case 6: n = 16; break; case 8: n = 20; break; case 0xa: n = 24; break; case 0xc: n = 28; break; case 0xe: n = 32; break; }
    if (fvf & 0x10) n += 12;
    if (fvf & 0x20) n += 4;   /* D3DFVF_RESERVED1 */
    if (fvf & 0x40) n += 4;
    if (fvf & 0x80) n += 4;
    int nt = (fvf >> 8) & 0xf;
    for (int i = 0; i < nt; i++) { int f = (fvf >> (16 + 2 * i)) & 3; n += f == 0 ? 8 : f == 1 ? 12 : f == 2 ? 16 : 4; }
    return n;
}
static inline void col_unpack(uint32_t v, uint8_t *o) { o[0] = v >> 16; o[1] = v >> 8; o[2] = v; o[3] = v >> 24; }
static float rsf(const D3DState *s, int i) { float f; memcpy(&f, &s->rs[i], 4); return f; }

static float fog_factor(const D3DState *s, float d) {
    uint32_t mode = s->rs[35] ? s->rs[35] : s->rs[140];
    float st = rsf(s, 36), en = rsf(s, 37), de = rsf(s, 38);
    switch (mode) {
    case 3: return en != st ? (en - d) / (en - st) : 1;   /* linear */
    case 1: return expf(-d * de);
    case 2: return expf(-(d * de) * (d * de));
    }
    return 1;
}

static void light_vertex(const D3DState *D, const float *p, const float *n, uint32_t vdiff, uint32_t vspec, int hasd, int hass, uint8_t *outd, uint8_t *outs) {
    /* D3D7 fixed-function lighting, in world space (view-independent parts approximated) */
    float wp[3], wn[3];
    const float *W = D->world;
    for (int i = 0; i < 3; i++) wp[i] = p[0] * W[i] + p[1] * W[4 + i] + p[2] * W[8 + i] + W[12 + i];
    for (int i = 0; i < 3; i++) wn[i] = n ? n[0] * W[i] + n[1] * W[4 + i] + n[2] * W[8 + i] : 0;
    float l = sqrtf(wn[0] * wn[0] + wn[1] * wn[1] + wn[2] * wn[2]); if (l > 0) for (int i = 0; i < 3; i++) wn[i] /= l;
    float md[4], ma[4], me[4], ms[4];
    float vd[4] = { (vdiff >> 16 & 255) / 255.f, (vdiff >> 8 & 255) / 255.f, (vdiff & 255) / 255.f, (vdiff >> 24) / 255.f };
    float vs[4] = { (vspec >> 16 & 255) / 255.f, (vspec >> 8 & 255) / 255.f, (vspec & 255) / 255.f, (vspec >> 24) / 255.f };
    int cv = D->rs[141];
#define SRC(dst, rsidx, mo) { uint32_t src_ = cv ? D->rs[rsidx] : 0; const float *f_ = src_ == 1 && hasd ? vd : src_ == 2 && hass ? vs : D->mat + mo; memcpy(dst, f_, 16); }
    SRC(md, 145, 0) SRC(ma, 147, 4) SRC(ms, 146, 8) SRC(me, 148, 12)
    uint32_t amb = D->rs[139];
    float A[3] = { (amb >> 16 & 255) / 255.f, (amb >> 8 & 255) / 255.f, (amb & 255) / 255.f };
    float r[3], s[3] = { 0, 0, 0 };
    for (int i = 0; i < 3; i++) r[i] = me[i] + ma[i] * A[i];
    for (int k = 0; k < 16; k++) {
        if (!D->light[k].on) continue;
        const typeof(D->light[0]) *L = &D->light[k];
        float ld[3], att = 1;
        if (L->type == 3) { for (int i = 0; i < 3; i++) ld[i] = -L->dir[i]; }
        else {
            for (int i = 0; i < 3; i++) ld[i] = L->pos[i] - wp[i];
            float dist = sqrtf(ld[0] * ld[0] + ld[1] * ld[1] + ld[2] * ld[2]);
            if (L->range > 0 && dist > L->range) continue;
            if (dist > 0) for (int i = 0; i < 3; i++) ld[i] /= dist;
            float q = L->att0 + L->att1 * dist + L->att2 * dist * dist;
            att = q > 0 ? 1 / q : 1;
            if (L->type == 2) {
                float sd = -(ld[0] * L->dir[0] + ld[1] * L->dir[1] + ld[2] * L->dir[2]);
                float ct = cosf(L->theta / 2), cp = cosf(L->phi / 2);
                if (sd <= cp) att = 0; else if (sd < ct) att *= powf((sd - cp) / (ct - cp), L->falloff > 0 ? L->falloff : 1);
            }
        }
        float ll = sqrtf(ld[0] * ld[0] + ld[1] * ld[1] + ld[2] * ld[2]); if (ll > 0) for (int i = 0; i < 3; i++) ld[i] /= ll;
        float nd = wn[0] * ld[0] + wn[1] * ld[1] + wn[2] * ld[2];
        for (int i = 0; i < 3; i++) r[i] += att * (ma[i] * L->a[i] + (nd > 0 ? nd : 0) * md[i] * L->d[i]);
        if (nd > 0 && D->rs[29] && D->mat[16] > 0) {
            float h[3] = { ld[0], ld[1] + 1, ld[2] };   /* non-local viewer approximation */
            float hl = sqrtf(h[0] * h[0] + h[1] * h[1] + h[2] * h[2]);
            float hd = hl > 0 ? (wn[0] * h[0] + wn[1] * h[1] + wn[2] * h[2]) / hl : 0;
            if (hd > 0) { float p_ = powf(hd, D->mat[16]); for (int i = 0; i < 3; i++) s[i] += att * p_ * ms[i] * L->s[i]; }
        }
    }
    for (int i = 0; i < 3; i++) { float v = r[i]; outd[i] = v <= 0 ? 0 : v >= 1 ? 255 : (uint8_t)(v * 255); }
    outd[3] = md[3] <= 0 ? 0 : md[3] >= 1 ? 255 : (uint8_t)(md[3] * 255);
    for (int i = 0; i < 3; i++) { float v = s[i]; outs[i] = v <= 0 ? 0 : v >= 1 ? 255 : (uint8_t)(v * 255); }
    outs[3] = hass ? vspec >> 24 : 255;
}

/* D3D clips z to [0, w], GL to [-w, w] (z' = 2z - w). Geometry exactly on D3D's near or far plane (2D
   overlays at z = 0) would sit on GL's clip boundary and be dropped, so pull z very slightly inside. */
#define ZIN 0.99999f
int vertex_process(const D3DState *s, int pic_w, int pic_h, uint32_t fvf, const void *src, int stride, int n, GVert *out) {
    int rhw = (fvf & 0xe) == 4;
    int pos_n = (fvf & 0xe) == 2 ? 3 : rhw ? 4 : 3 + (((fvf & 0xe) - 4) / 2);
    int off_n = pos_n * 4, off = off_n;
    int hasn = fvf & 0x10; if (hasn) off += 12;
    if (fvf & 0x20) off += 4;
    int offd = -1, offs = -1;
    if (fvf & 0x40) { offd = off; off += 4; }
    if (fvf & 0x80) { offs = off; off += 4; }
    int nt = (fvf >> 8) & 0xf, offt[8];
    for (int i = 0; i < nt && i < 8; i++) { offt[i] = off; int f = (fvf >> (16 + 2 * i)) & 3; off += f == 0 ? 8 : f == 1 ? 12 : f == 2 ? 16 : 4; }
    int tci0 = s->tss[0][11] & 7, tci1 = s->tss[1][11] & 7;
    float W = pic_w, H = pic_h;
    int lighting = !rhw && s->rs[137];
    float wv[16], wvp[16];
    WideView vw = wide_view(pic_w, pic_h, s->vp.x, s->vp.y, s->vp.w, s->vp.h);
    int flat = rhw;
    if (!rhw) {
        float pr[16]; memcpy(pr, s->proj, 64);
        flat = wide_projection(&vw, pr);
        mat_mul(s->world, s->view, wv); mat_mul(wv, pr, wvp);
    }
    /* viewport: D3D maps clip x/y to the viewport rectangle */
    float sx = vw.w / W, sy = vw.h / H, ox = (vw.x + vw.w / 2) / W * 2 - 1, oy = 1 - (vw.y + vw.h / 2) / H * 2;
    int fogon = s->rs[28];
    int tablefog = fogon && s->rs[35];
    int vertfog = fogon && !s->rs[35] && s->rs[140];
    for (int i = 0; i < n; i++) {
        const uint8_t *v = (const uint8_t *)src + (size_t)i * stride;
        const float *p = (const float *)v;
        GVert *o = &out[i];
        float eyez = 0;
        if (rhw) {
            float rw = p[3]; float w = rw != 0 ? 1.0f / rw : 1.0f;
            if (!(w > 0) || w > 1e30f) w = 1.0f;
            float x = (p[0] / W) * 2 - 1, y = 1 - (p[1] / H) * 2, z = (p[2] * 2 - 1) * ZIN;
            o->x = x * w; o->y = y * w; o->z = z * w; o->w = w;
            eyez = w;
        } else {
            float x = p[0], y = p[1], z = p[2];
            float cx = x * wvp[0] + y * wvp[4] + z * wvp[8] + wvp[12];
            float cy = x * wvp[1] + y * wvp[5] + z * wvp[9] + wvp[13];
            float cz = x * wvp[2] + y * wvp[6] + z * wvp[10] + wvp[14];
            float cw = x * wvp[3] + y * wvp[7] + z * wvp[11] + wvp[15];
            o->x = cx * sx + ox * cw; o->y = cy * sy + oy * cw; o->z = (cz * 2 - cw) * ZIN; o->w = cw;
            eyez = x * wv[2] + y * wv[6] + z * wv[10] + wv[14];
        }
        uint32_t dc = offd >= 0 ? *(const uint32_t *)(v + offd) : 0xffffffffu;
        uint32_t sc = offs >= 0 ? *(const uint32_t *)(v + offs) : 0xff000000u;
        if (lighting) light_vertex(s, p, hasn ? (const float *)(v + off_n) : NULL, dc, sc, offd >= 0, offs >= 0, o->c, o->s);
        else { col_unpack(dc, o->c); col_unpack(sc, o->s); }
        if (tablefog || vertfog) {
            float d = eyez; if (d < 0) d = -d;
            if (rhw && tablefog) d = s->rs[35] == 3 ? (rsf(s, 36) <= 1.0f && rsf(s, 37) <= 1.0f ? p[2] : d) : d;
            o->fog = fog_factor(s, d);
        } else o->fog = fogon ? o->s[3] / 255.f : 1;
        if (tci0 < nt) { const float *t = (const float *)(v + offt[tci0]); o->u0 = t[0]; o->v0 = t[1]; } else o->u0 = o->v0 = 0;
        if (tci1 < nt) { const float *t = (const float *)(v + offt[tci1]); o->u1 = t[0]; o->v1 = t[1]; } else o->u1 = o->v1 = 0;
    }
    if (flat) wide_flat(&vw, &out->x, sizeof(GVert) / sizeof(float), n);
    return flat;
}
