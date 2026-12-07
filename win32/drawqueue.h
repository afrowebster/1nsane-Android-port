#pragma once
#include <stdint.h>
#include "vertex.h"
/* The draw queue: draws recorded as one vertex array, one index array and a list of runs, each run drawn with
 * one call. Strips and fans become triangle lists, and consecutive triangle draws with the same state one run.
 * Knows no GL: the owner submits the arrays and clears the queue. */

/* everything a draw needs from GL. Compared byte by byte: start from zeroed memory */
typedef struct {
    struct Surf *rt;
    int var;                  /* shader variant */
    uint32_t tex[4], samp[4];
    uint8_t zon, zwrite, blend, cull, scis, pad[3];
    uint32_t zfunc, bs, bd;
    int32_t zbias;
    int sc[4];
    float dmn, dmx;
    uint32_t tfactor, fogcol;
    float aref;
} DrawState;

enum { RUN_TRIANGLES, RUN_LINES, RUN_POINTS };
typedef struct { DrawState st; int prim; uint32_t first, count; } DrawRun;   /* indices first .. first + count - 1 */
typedef struct {
    GVert *v; uint32_t *i; DrawRun *run;
    int nv, ni, nrun;
    int vcap, icap, rcap;
} DrawQueue;

/* record a draw of nv vertices. type: D3DPRIMITIVETYPE (1..6); idx: ni 16-bit indices, of which lo means the first
   vertex, or NULL for the vertices in order. Returns where the vertices go: fill them in before the next dq_ call */
GVert *dq_draw(DrawQueue *q, const DrawState *st, int type, int nv, const void *idx, int ni, int lo);
void dq_clear(DrawQueue *q);
