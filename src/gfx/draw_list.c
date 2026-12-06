#include "draw_internal.h"

#include <math.h>
#include <string.h>

#define FC_TAU 6.28318530718f

static float g_circle_cos[16];
static float g_circle_sin[16];
static int g_circle_ready = 0;

static void circle_init(void)
{
    int i;
    for (i = 0; i < 16; ++i) {
        const float a = FC_TAU * (float)i / 16.0f;
        g_circle_cos[i] = cosf(a);
        g_circle_sin[i] = sinf(a);
    }
    g_circle_ready = 1;
}

/* ---- colours ---------------------------------------------------------- */

static unsigned int channel(float v)
{
    if (v < 0.0f) return 0u;
    if (v > 255.0f) return 255u;
    return (unsigned int)(v + 0.5f);
}

unsigned int fc_color_scale(unsigned int color, float k)
{
    const float r = (float)(color & 255u) * k;
    const float g = (float)((color >> 8) & 255u) * k;
    const float b = (float)((color >> 16) & 255u) * k;
    return FC_RGBA(channel(r), channel(g), channel(b), color >> 24);
}

unsigned int fc_color_mix(unsigned int a, unsigned int b, float t)
{
    const float u = 1.0f - t;
    const float r = (float)(a & 255u) * u + (float)(b & 255u) * t;
    const float g = (float)((a >> 8) & 255u) * u + (float)((b >> 8) & 255u) * t;
    const float bl = (float)((a >> 16) & 255u) * u +
                     (float)((b >> 16) & 255u) * t;
    const float al = (float)(a >> 24) * u + (float)(b >> 24) * t;
    return FC_RGBA(channel(r), channel(g), channel(bl), channel(al));
}

unsigned int fc_color_alpha(unsigned int color, unsigned int alpha)
{
    return (color & 0x00FFFFFFu) | ((alpha & 255u) << 24);
}

/* ---- projection ------------------------------------------------------- */

void fc_view_project(const FcView *view, float wx, float wy,
                     float *sx, float *sy)
{
    const float dx = wx - view->cx;
    const float dy = wy - view->cy;
    *sx = 240.0f + (dx - dy) * FC_ISO_X;
    *sy = 136.0f + (dx + dy) * FC_ISO_Y;
}

void fc_view_project_h(const FcView *view, float wx, float wy, float h,
                       float *sx, float *sy)
{
    fc_view_project(view, wx, wy, sx, sy);
    *sy -= h;
}

/* ---- list ------------------------------------------------------------- */

void fc_draw_list_reset(FcDrawList *list)
{
    if (list == NULL) return;
    list->count = 0;
    list->overflow = 0;
    list->alpha_scale = 255u;
}

void fc_draw_set_alpha(FcDrawList *list, unsigned int alpha)
{
    if (list == NULL) return;
    list->alpha_scale = alpha > 255u ? 255u : alpha;
}

static unsigned int apply_alpha(const FcDrawList *list, unsigned int color)
{
    if (list->alpha_scale >= 255u) return color;
    return (color & 0x00FFFFFFu) |
           ((((color >> 24) * list->alpha_scale) / 255u) << 24);
}

static FcVertex *reserve(FcDrawList *list, int count)
{
    FcVertex *v;

    if (list == NULL || list->vertices == NULL) return NULL;
    if (list->count + count > list->capacity) {
        list->overflow = 1;
        return NULL;
    }
    v = &list->vertices[list->count];
    list->count += count;
    return v;
}

static void put(FcVertex *v, float x, float y, unsigned int color)
{
    v->color = color;
    v->x = x;
    v->y = y;
    v->z = 0.0f;
}

void fc_draw_tri(FcDrawList *list, float x0, float y0, float x1, float y1,
                 float x2, float y2, unsigned int color)
{
    FcVertex *v = reserve(list, 3);
    if (v == NULL) return;
    color = apply_alpha(list, color);
    put(&v[0], x0, y0, color);
    put(&v[1], x1, y1, color);
    put(&v[2], x2, y2, color);
}

void fc_draw_quad(FcDrawList *list, float x0, float y0, float x1, float y1,
                  float x2, float y2, float x3, float y3, unsigned int color)
{
    FcVertex *v = reserve(list, 6);
    if (v == NULL) return;
    color = apply_alpha(list, color);
    put(&v[0], x0, y0, color);
    put(&v[1], x1, y1, color);
    put(&v[2], x2, y2, color);
    put(&v[3], x0, y0, color);
    put(&v[4], x2, y2, color);
    put(&v[5], x3, y3, color);
}

void fc_draw_rect(FcDrawList *list, float x, float y, float w, float h,
                  unsigned int color)
{
    fc_draw_quad(list, x, y, x + w, y, x + w, y + h, x, y + h, color);
}

void fc_draw_poly(FcDrawList *list, const float *xy, int count,
                  unsigned int color)
{
    int i;

    if (xy == NULL || count < 3) return;
    for (i = 1; i + 1 < count; ++i) {
        fc_draw_tri(list, xy[0], xy[1], xy[i * 2], xy[i * 2 + 1],
                    xy[i * 2 + 2], xy[i * 2 + 3], color);
    }
}

void fc_draw_ellipse(FcDrawList *list, float cx, float cy, float rx, float ry,
                     unsigned int color, int segments)
{
    int stride;
    int i;

    if (!g_circle_ready) circle_init();
    if (segments != 4 && segments != 8 && segments != 16) segments = 8;
    stride = 16 / segments;

    for (i = 0; i < segments; ++i) {
        const int a = i * stride;
        const int b = ((i + 1) * stride) & 15;
        fc_draw_tri(list, cx, cy,
                    cx + g_circle_cos[a] * rx, cy + g_circle_sin[a] * ry,
                    cx + g_circle_cos[b] * rx, cy + g_circle_sin[b] * ry,
                    color);
    }
}

void fc_draw_line(FcDrawList *list, float x0, float y0, float x1, float y1,
                  float thickness, unsigned int color)
{
    const float dx = x1 - x0;
    const float dy = y1 - y0;
    const float length = sqrtf(dx * dx + dy * dy);
    float nx;
    float ny;

    if (length < 0.0001f) return;
    nx = -dy / length * thickness * 0.5f;
    ny = dx / length * thickness * 0.5f;
    fc_draw_quad(list, x0 + nx, y0 + ny, x1 + nx, y1 + ny,
                 x1 - nx, y1 - ny, x0 - nx, y0 - ny, color);
}

/* ---- walls and ground ------------------------------------------------- */

void fc_draw_wall_point(const FcView *view, float ax, float ay, float bx,
                        float by, float s, float t, float *sx, float *sy)
{
    fc_view_project(view, ax + (bx - ax) * s, ay + (by - ay) * s, sx, sy);
    *sy -= t;
}

void fc_draw_face_rect(FcDrawList *list, const FcView *view,
                       float ax, float ay, float bx, float by,
                       float s0, float s1, float t0, float t1,
                       unsigned int color)
{
    float p0x, p0y, p1x, p1y, p2x, p2y, p3x, p3y;

    fc_draw_wall_point(view, ax, ay, bx, by, s0, t0, &p0x, &p0y);
    fc_draw_wall_point(view, ax, ay, bx, by, s1, t0, &p1x, &p1y);
    fc_draw_wall_point(view, ax, ay, bx, by, s1, t1, &p2x, &p2y);
    fc_draw_wall_point(view, ax, ay, bx, by, s0, t1, &p3x, &p3y);
    fc_draw_quad(list, p0x, p0y, p1x, p1y, p2x, p2y, p3x, p3y, color);
}

void fc_draw_ground_quad(FcDrawList *list, const FcView *view,
                         float x0, float y0, float x1, float y1,
                         float x2, float y2, float x3, float y3,
                         float z, unsigned int color)
{
    float p0x, p0y, p1x, p1y, p2x, p2y, p3x, p3y;

    fc_view_project_h(view, x0, y0, z, &p0x, &p0y);
    fc_view_project_h(view, x1, y1, z, &p1x, &p1y);
    fc_view_project_h(view, x2, y2, z, &p2x, &p2y);
    fc_view_project_h(view, x3, y3, z, &p3x, &p3y);
    fc_draw_quad(list, p0x, p0y, p1x, p1y, p2x, p2y, p3x, p3y, color);
}

/* ---- 3x5 pixel font (A-Z, 0-9) ----------------------------------------- */

static const unsigned char kFont[36][5] = {
    {7, 5, 5, 5, 7}, {2, 6, 2, 2, 7}, {7, 1, 7, 4, 7}, {7, 1, 7, 1, 7},
    {5, 5, 7, 1, 1}, {7, 4, 7, 1, 7}, {7, 4, 7, 5, 7}, {7, 1, 1, 1, 1},
    {7, 5, 7, 5, 7}, {7, 5, 7, 1, 7},
    {2, 5, 7, 5, 5}, {6, 5, 6, 5, 6}, {3, 4, 4, 4, 3}, {6, 5, 5, 5, 6},
    {7, 4, 6, 4, 7}, {7, 4, 6, 4, 4}, {3, 4, 5, 5, 3}, {5, 5, 7, 5, 5},
    {7, 2, 2, 2, 7}, {1, 1, 1, 5, 2}, {5, 6, 4, 6, 5}, {4, 4, 4, 4, 7},
    {5, 7, 7, 5, 5}, {7, 5, 5, 5, 5}, {2, 5, 5, 5, 2}, {6, 5, 6, 4, 4},
    {2, 5, 5, 7, 3}, {6, 5, 6, 5, 5}, {3, 4, 2, 1, 6}, {7, 2, 2, 2, 2},
    {5, 5, 5, 5, 7}, {5, 5, 5, 5, 2}, {5, 5, 7, 7, 5}, {5, 5, 2, 5, 5},
    {5, 5, 2, 2, 2}, {7, 1, 2, 4, 7}
};

static int glyph_index(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'Z') return 10 + (c - 'A');
    if (c >= 'a' && c <= 'z') return 10 + (c - 'a');
    return -1;
}

float fc_draw_text_width(float scale, const char *text)
{
    const size_t length = text == NULL ? 0u : strlen(text);
    if (length == 0u) return 0.0f;
    return (float)length * 4.0f * scale - scale;
}

void fc_draw_text(FcDrawList *list, float x, float y, float scale,
                  unsigned int color, const char *text)
{
    float pen = x;
    const char *p;

    if (text == NULL) return;

    for (p = text; *p != '\0'; ++p) {
        const int index = glyph_index(*p);
        if (index >= 0) {
            int row;
            for (row = 0; row < 5; ++row) {
                const unsigned int bits = kFont[index][row];
                int col = 0;
                while (col < 3) {
                    int end;
                    if (!(bits & (4u >> col))) {
                        ++col;
                        continue;
                    }
                    end = col;
                    while (end + 1 < 3 && (bits & (4u >> (end + 1)))) ++end;
                    fc_draw_rect(list, pen + (float)col * scale,
                                 y + (float)row * scale,
                                 (float)(end - col + 1) * scale, scale, color);
                    col = end + 1;
                }
            }
        }
        pen += 4.0f * scale;
    }
}

/* ---- entry point ------------------------------------------------------ */

void fc_draw_build(const FcGame *game, FcDrawList *list)
{
    FcView view;

    if (game == NULL || list == NULL) return;

    fc_draw_list_reset(list);
    view.cx = game->camera.x;
    view.cy = game->camera.y;

    fc_draw_scene(list, game, &view);
    fc_draw_hud(list, game);
}
