/* see drawqueue.h */
#include <stdlib.h>
#include <string.h>
#include "drawqueue.h"

typedef struct { uint16_t v; } __attribute__((packed)) Index16;   /* may be unaligned */

GVert *dq_draw(DrawQueue *q, const DrawState *st, int type, int nv, const void *idx, int ni, int lo) {
    if (q->nv + nv > q->vcap) { q->vcap = (q->nv + nv) * 2 + 4096; q->v = realloc(q->v, (size_t)q->vcap * sizeof *q->v); }
    uint32_t base = q->nv, first = q->ni;
    q->nv += nv;

    int m = idx ? ni : nv;   /* at most 3 indices come from each */
    if (q->ni + m * 3 > q->icap) { q->icap = (q->ni + m * 3) * 2 + 8192; q->i = realloc(q->i, (size_t)q->icap * sizeof *q->i); }
    const Index16 *ix = idx;
    uint32_t *o = q->i + first;
    int prim = RUN_TRIANGLES;
#define SRC(i) (base + (ix ? (uint32_t)(ix[i].v - lo) : (uint32_t)(i)))
    switch (type) {
    case 1: prim = RUN_POINTS; for (int i = 0; i < m; i++) *o++ = SRC(i); break;
    case 2: prim = RUN_LINES; for (int i = 0; i + 1 < m; i += 2) { *o++ = SRC(i); *o++ = SRC(i + 1); } break;
    case 3: prim = RUN_LINES; for (int i = 0; i + 1 < m; i++) { *o++ = SRC(i); *o++ = SRC(i + 1); } break;
    case 4: for (int i = 0; i + 2 < m; i += 3) { *o++ = SRC(i); *o++ = SRC(i + 1); *o++ = SRC(i + 2); } break;
    case 5: for (int i = 0; i + 2 < m; i++) {   /* strip: odd triangles swap their first two (GL's order) */
                *o++ = SRC(i + (i & 1)); *o++ = SRC(i + !(i & 1)); *o++ = SRC(i + 2); } break;
    case 6: for (int i = 1; i + 1 < m; i++) { *o++ = SRC(0); *o++ = SRC(i); *o++ = SRC(i + 1); } break;
    }
#undef SRC
    uint32_t count = (uint32_t)(o - q->i) - first;
    q->ni += count;
    DrawRun *l = q->nrun ? &q->run[q->nrun - 1] : NULL;
    if (!count) ;
    else if (l && prim == RUN_TRIANGLES && l->prim == prim && !memcmp(&l->st, st, sizeof *st)) l->count += count;
    else {
        if (q->nrun >= q->rcap) { q->rcap = q->rcap * 2 + 256; q->run = realloc(q->run, (size_t)q->rcap * sizeof *q->run); }
        q->run[q->nrun++] = (DrawRun){ *st, prim, first, count };
    }
    return q->v + base;
}
void dq_clear(DrawQueue *q) { q->nv = q->ni = q->nrun = 0; }
