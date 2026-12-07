/* draws in, runs of indices out */
#include "test.h"
#include "../win32/drawqueue.h"

static DrawQueue q;
static DrawState A, B;
static int is(int from, int n, const uint32_t *want) { return q.ni == from + n && !memcmp(q.i + from, want, n * 4); }
#define IS(from, ...) is(from, sizeof (uint32_t[]){__VA_ARGS__} / 4, (uint32_t[]){__VA_ARGS__})

int main(void) {
    B.zon = 1;
    /* each primitive type */
    dq_draw(&q, &A, 4, 7, NULL, 0, 0); CHECK(IS(0, 0,1,2, 3,4,5), "an incomplete triangle is dropped"); CHECK(q.nv == 7);
    dq_draw(&q, &A, 5, 5, NULL, 0, 0); CHECK(IS(6, 7,8,9, 9,8,10, 9,10,11), "strip");
    dq_draw(&q, &A, 6, 4, NULL, 0, 0); CHECK(IS(15, 12,13,14, 12,14,15), "fan");
    CHECK(q.nrun == 1 && q.run[0].first == 0 && q.run[0].count == 21, "same state: one run");
    dq_draw(&q, &A, 3, 3, NULL, 0, 0); CHECK(IS(21, 16,17, 17,18)); dq_draw(&q, &A, 2, 3, NULL, 0, 0); CHECK(IS(25, 19,20));
    dq_draw(&q, &A, 1, 2, NULL, 0, 0); CHECK(IS(27, 22,23));
    CHECK(q.nrun == 4 && q.run[1].prim == RUN_LINES && q.run[3].prim == RUN_POINTS && q.run[3].first == 27 && q.run[3].count == 2);
    dq_clear(&q); CHECK(!q.nv && !q.ni && !q.nrun);

    /* indices, also at an odd address, counted from the lowest one used */
    uint8_t raw[13]; uint16_t ix[6] = { 100, 102, 101, 101, 102, 103 }; memcpy(raw + 1, ix, 12);
    dq_draw(&q, &A, 4, 3, NULL, 0, 0); dq_draw(&q, &A, 4, 4, raw + 1, 6, 100); CHECK(IS(3, 3,5,4, 4,5,6)); CHECK(q.nv == 7);
    /* another state, and back: three runs */
    dq_draw(&q, &B, 4, 3, NULL, 0, 0); dq_draw(&q, &A, 4, 3, NULL, 0, 0);
    CHECK(q.nrun == 3 && q.run[0].count == 9 && q.run[1].first == 9 && q.run[1].st.zon == 1 && q.run[2].first == 12);
    /* nothing to draw: no run */
    dq_draw(&q, &B, 4, 2, NULL, 0, 0); CHECK(q.nrun == 3 && q.ni == 15);
    dq_clear(&q);

    /* vertices stay where they belong while the arrays grow */
    for (int d = 0; d < 5000; d++) { GVert *v = dq_draw(&q, d & 1 ? &A : &B, 5, 4, NULL, 0, 0); for (int i = 0; i < 4; i++) v[i].x = d * 4 + i; }
    int ok = q.nv == 20000 && q.nrun == 5000 && q.ni == 30000;
    for (int i = 0; i < q.nv; i++) ok &= q.v[i].x == i;
    for (int r = 0; r < q.nrun; r++) for (int i = 0; i < 6; i++) ok &= q.i[q.run[r].first + i] / 4 == (uint32_t)r;
    CHECK(ok);
    free(q.v); free(q.i); free(q.run);
    return test_done("drawqueue");
}
