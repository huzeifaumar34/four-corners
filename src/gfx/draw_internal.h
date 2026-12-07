#ifndef FC_DRAW_INTERNAL_H
#define FC_DRAW_INTERNAL_H

#include "fc_draw.h"

#define FC_RGBA(r, g, b, a) \
    ((((unsigned int)(a)) << 24) | (((unsigned int)(b)) << 16) | \
     (((unsigned int)(g)) << 8) | ((unsigned int)(r)))
#define FC_RGB(r, g, b) FC_RGBA(r, g, b, 255)

#define FC_ISO_X 0.70710678f
#define FC_ISO_Y 0.35355339f

typedef struct FcView {
    float cx, cy;
} FcView;

/* Colours */
unsigned int fc_color_scale(unsigned int color, float k);
unsigned int fc_color_mix(unsigned int a, unsigned int b, float t);
unsigned int fc_color_alpha(unsigned int color, unsigned int alpha);

/* Projection: world (x, y) to screen, optionally raised by h pixels. */
void fc_view_project(const FcView *view, float wx, float wy,
                     float *sx, float *sy);
void fc_view_project_h(const FcView *view, float wx, float wy, float h,
                       float *sx, float *sy);

/* Scales the alpha of everything emitted until changed again (255 = opaque). */
void fc_draw_set_alpha(FcDrawList *list, unsigned int alpha);

/* Primitives (screen space, triangles only) */
void fc_draw_tri(FcDrawList *list, float x0, float y0, float x1, float y1,
                 float x2, float y2, unsigned int color);
void fc_draw_quad(FcDrawList *list, float x0, float y0, float x1, float y1,
                  float x2, float y2, float x3, float y3, unsigned int color);
void fc_draw_rect(FcDrawList *list, float x, float y, float w, float h,
                  unsigned int color);
void fc_draw_poly(FcDrawList *list, const float *xy, int count,
                  unsigned int color);
void fc_draw_ellipse(FcDrawList *list, float cx, float cy, float rx, float ry,
                     unsigned int color, int segments);
void fc_draw_line(FcDrawList *list, float x0, float y0, float x1, float y1,
                  float thickness, unsigned int color);
void fc_draw_text(FcDrawList *list, float x, float y, float scale,
                  unsigned int color, const char *text);
float fc_draw_text_width(float scale, const char *text);

/* A rectangle on a vertical wall. The wall runs along the ground segment
 * (ax,ay)-(bx,by); s is 0..1 along it and t is height in pixels. */
void fc_draw_face_rect(FcDrawList *list, const FcView *view,
                       float ax, float ay, float bx, float by,
                       float s0, float s1, float t0, float t1,
                       unsigned int color);
void fc_draw_wall_point(const FcView *view, float ax, float ay, float bx,
                        float by, float s, float t, float *sx, float *sy);

/* A flat quad lying on the ground, given four world corners. */
void fc_draw_ground_quad(FcDrawList *list, const FcView *view,
                         float x0, float y0, float x1, float y1,
                         float x2, float y2, float x3, float y3,
                         float z, unsigned int color);

/* Scene (draw_world.c), actors (draw_actors.c), HUD (draw_hud.c) */
void fc_draw_scene(FcDrawList *list, const FcGame *game, const FcView *view);
void fc_draw_corpse(FcDrawList *list, const FcView *view, const FcGame *game,
                    int index);
void fc_draw_person_npc(FcDrawList *list, const FcView *view,
                        const FcGame *game, int index);
void fc_draw_person_player(FcDrawList *list, const FcView *view,
                           const FcGame *game);
void fc_draw_vehicle(FcDrawList *list, const FcView *view,
                     const FcGame *game, int index);
void fc_draw_projectile(FcDrawList *list, const FcView *view,
                        const FcProjectile *projectile);
void fc_draw_hud(FcDrawList *list, const FcGame *game);

#endif
