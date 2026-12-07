#pragma once
/* Widescreen: everything that follows from "the game lays races out for 4:3 and stretches them to the
 * width of the screen" (see GLOSSARY.md). Pure arithmetic: no GL, no guest memory, no settings.
 *
 * The rules, for a race picture wider than 4:3:
 *  - world: the view is widened sideways, the vertical field of view stays (Hor+)
 *  - 2D drawing: un-stretched into the centre 4:3 area, except what covers (nearly) the whole width
 *  - sub-viewports (checkpoint arrow, menu car): un-stretched as a whole, their contents stay 4:3
 * so the HUD keeps its 4:3 layout and lines up with the 3D view. Menus are 640x480 and stay untouched. */

/* ---- race resolutions: the screen's aspect at the heights the game knows ---- */
enum { WIDE_MODES = 6 };
void wide_modes(float screen_aspect, int modes[WIDE_MODES][2]);   /* {w, h}; the first is the menus' 640x480 */
/* the resolution races run at; h: the height the player chose (an unknown one becomes 480) */
void wide_race_mode(float screen_aspect, int h, int *race_w, int *race_h);

/* ---- the race camera: 4:3 horizontal fov (degrees) and aspect -> the picture's; others are left alone ---- */
void wide_camera(float picture_aspect, float *fov, float *aspect);

/* ---- one draw or clear: the picture (render target) size and the D3D viewport in it ---- */
typedef struct {
    float W, H;           /* picture */
    float k;              /* un-stretch factor: 1 for pictures that are not wider than 4:3 */
    int sub;              /* the viewport is only a part of the picture */
    float x, y, w, h;     /* the corrected viewport */
} WideView;
WideView wide_view(int pic_w, int pic_h, unsigned vx, unsigned vy, unsigned vw, unsigned vh);   /* vw 0: not set */
/* correct a projection matrix (row vectors) in place; returns 1 when it draws 2D (see wide_flat) */
int wide_projection(const WideView *v, float *proj);
/* 2D vertices in clip space (x at p[0], w at p[3], 'stride' floats apart), quads or one primitive */
void wide_flat(const WideView *v, float *p, int stride, int n);
/* the viewport as a GL scissor rectangle (bottom-up) in a render target 'scale' times the picture's size */
void wide_scissor(const WideView *v, int scale, int sc[4]);

/* ---- the picture on the screen: as large as fits, centred ---- */
void wide_fit(int pic_w, int pic_h, int scr_w, int scr_h, int rect[4]);   /* x, y, w, h */
/* the way back: a point on the screen (0..1) -> picture pixel (clamped to the picture) */
void wide_unfit(int pic_w, int pic_h, int scr_w, int scr_h, float fx, float fy, int *px, int *py);
