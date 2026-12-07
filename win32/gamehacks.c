/* game-specific hooks (addresses listed in tools/hooks.txt) */
#include "win32.h"
#include "widescreen.h"
float d3d_rt_aspect(void);

void rt_hook(CPU *c, uint32_t at) {
    switch (at) {
    case 0x44e7fa: {
        /* the race camera: 0x42a350(matrix, ..., near, far, horizontal fov (degrees), aspect = 4/3).
           On a wide screen pass a wider horizontal fov with the real aspect: same vertical view (Hor+),
           and the game's own culling and terrain detail cover the whole width */
        static int off = -1; if (off < 0) off = getenv("C2_NOWIDEFOV") != NULL;
        float fov = grf(c->esp + 0x1c), asp = grf(c->esp + 0x20);
        if (!off) { wide_camera(d3d_rt_aspect(), &fov, &asp); gwf(c->esp + 0x1c, fov); gwf(c->esp + 0x20, asp); }
        break;
    }
    default:
        LOG("unknown hook %x", at);
    }
}

void game_init(void) {}
