#include "draw_internal.h"

#include <math.h>
#include <stdlib.h>

#define FC_FLOOR_PX 24.0f
#define FC_MAX_ITEMS 768
#define FC_TILE_RANGE 15

enum {
    ITEM_LOT = 0,
    ITEM_TREE,
    ITEM_WALL,
    ITEM_NPC,
    ITEM_VEHICLE,
    ITEM_PLAYER
};

typedef struct Item {
    float depth;
    int kind;
    int a;
    int b;
} Item;

static const unsigned int kWallColors[6] = {
    FC_RGB(176, 92, 76), FC_RGB(206, 178, 130), FC_RGB(124, 142, 166),
    FC_RGB(226, 214, 186), FC_RGB(142, 166, 138), FC_RGB(204, 166, 76)
};

static const unsigned int kRoofColors[4] = {
    FC_RGB(86, 90, 104), FC_RGB(174, 86, 58), FC_RGB(98, 70, 58),
    FC_RGB(70, 110, 86)
};

static const unsigned int kDoorColors[4] = {
    FC_RGB(92, 58, 40), FC_RGB(40, 70, 110), FC_RGB(120, 36, 36),
    FC_RGB(44, 84, 64)
};

static int clamp_int(int v, int lo, int hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static unsigned int rgb_shift(int r, int g, int b, int v)
{
    return FC_RGB((unsigned int)clamp_int(r + v, 0, 255),
                  (unsigned int)clamp_int(g + v, 0, 255),
                  (unsigned int)clamp_int(b + v, 0, 255));
}

/* ---- ground ----------------------------------------------------------- */

static void draw_tile(FcDrawList *list, const FcView *view, const FcGame *game,
                      int tx, int ty)
{
    const int tile = fc_world_tile_at(game, tx, ty);
    const float x0 = (float)(tx * FC_TILE_SIZE);
    const float y0 = (float)(ty * FC_TILE_SIZE);
    const float x1 = x0 + (float)FC_TILE_SIZE;
    const float y1 = y0 + (float)FC_TILE_SIZE;
    const int v = (int)(fc_hash2(tx, ty) & 7u) - 3;
    unsigned int color;

    switch (tile) {
    case FC_TILE_ROAD:     color = rgb_shift(54, 57, 64, v); break;
    case FC_TILE_SIDEWALK: color = rgb_shift(160, 158, 150, v); break;
    case FC_TILE_BUILDING: color = rgb_shift(112, 110, 106, v); break;
    case FC_TILE_PLAZA:    color = rgb_shift(194, 172, 136, v); break;
    default:               color = rgb_shift(74, 130, 68, v * 2); break;
    }

    fc_draw_ground_quad(list, view, x0, y0, x1, y0, x1, y1, x0, y1, 0.0f,
                        color);

    if (tile == FC_TILE_ROAD) {
        const int lx = tx & 15;
        const int ly = ty & 15;
        const int vertical = (lx == 7 || lx == 8);
        const int horizontal = (ly == 7 || ly == 8);
        const unsigned int paint = FC_RGB(228, 198, 72);

        if (lx == 7 && !horizontal && (ty & 1) == 0) {
            fc_draw_ground_quad(list, view, x1 - 1.3f, y0 + 4.0f,
                                x1 + 1.3f, y0 + 4.0f, x1 + 1.3f, y1 - 4.0f,
                                x1 - 1.3f, y1 - 4.0f, 0.0f, paint);
        }
        if (ly == 7 && !vertical && (tx & 1) == 0) {
            fc_draw_ground_quad(list, view, x0 + 4.0f, y1 - 1.3f,
                                x1 - 4.0f, y1 - 1.3f, x1 - 4.0f, y1 + 1.3f,
                                x0 + 4.0f, y1 + 1.3f, 0.0f, paint);
        }
    } else if (tile == FC_TILE_SIDEWALK) {
        const unsigned int curb = FC_RGB(112, 110, 104);

        if (fc_world_tile_at(game, tx + 1, ty) == FC_TILE_ROAD) {
            fc_draw_ground_quad(list, view, x1 - 3.0f, y0, x1, y0, x1, y1,
                                x1 - 3.0f, y1, 0.0f, curb);
        }
        if (fc_world_tile_at(game, tx - 1, ty) == FC_TILE_ROAD) {
            fc_draw_ground_quad(list, view, x0, y0, x0 + 3.0f, y0, x0 + 3.0f,
                                y1, x0, y1, 0.0f, curb);
        }
        if (fc_world_tile_at(game, tx, ty + 1) == FC_TILE_ROAD) {
            fc_draw_ground_quad(list, view, x0, y1 - 3.0f, x1, y1 - 3.0f, x1,
                                y1, x0, y1, 0.0f, curb);
        }
        if (fc_world_tile_at(game, tx, ty - 1) == FC_TILE_ROAD) {
            fc_draw_ground_quad(list, view, x0, y0, x1, y0, x1, y0 + 3.0f, x0,
                                y0 + 3.0f, 0.0f, curb);
        }
    }
}

/* ---- boxes ------------------------------------------------------------ */

/* Faces visible from the camera are +y (screen-left) and +x (screen-right). */
static void draw_box(FcDrawList *list, const FcView *view,
                     float x0, float y0, float x1, float y1, float z0, float z1,
                     unsigned int c_left, unsigned int c_right,
                     unsigned int c_top)
{
    fc_draw_face_rect(list, view, x0, y1, x1, y1, 0.0f, 1.0f, z0, z1, c_left);
    fc_draw_face_rect(list, view, x1, y1, x1, y0, 0.0f, 1.0f, z0, z1, c_right);
    if (c_top != 0u) {
        fc_draw_ground_quad(list, view, x0, y0, x1, y0, x1, y1, x0, y1, z1,
                            c_top);
    }
}

static void draw_prop(FcDrawList *list, const FcView *view,
                      float x0, float y0, float x1, float y1, float z0,
                      float z1, unsigned int base)
{
    draw_box(list, view, x0, y0, x1, y1, z0, z1, fc_color_scale(base, 0.86f),
             fc_color_scale(base, 0.64f), fc_color_scale(base, 1.08f));
}

/* ---- windows and doors ------------------------------------------------ */

static void draw_windows(FcDrawList *list, const FcView *view,
                         float ax, float ay, float bx, float by,
                         int floors, unsigned int seed, int with_door,
                         unsigned int door_color, unsigned int face_shade)
{
    const float length = fabsf(bx - ax) + fabsf(by - ay);
    int slots = (int)(length / 32.0f);
    float slot_s;
    float half_w;
    int f;
    int j;

    if (slots < 2) slots = 2;
    if (slots > 5) slots = 5;
    slot_s = 1.0f / (float)slots;
    half_w = 8.0f / length;

    for (f = 0; f < floors; ++f) {
        for (j = 0; j < slots; ++j) {
            const float sc = ((float)j + 0.5f) * slot_s;
            const float t0 = (float)f * FC_FLOOR_PX + 8.0f;
            const unsigned int bits = fc_hash2((int)seed + f * 7, j * 13 + 3);
            unsigned int glass;

            if (f == 0 && with_door && j == slots / 2) continue;

            glass = (bits & 3u) == 0u ? FC_RGB(244, 212, 124)
                                      : FC_RGB(98, 142, 188);
            glass = fc_color_scale(glass, 0.6f + 0.4f * ((float)face_shade / 255.0f));
            fc_draw_face_rect(list, view, ax, ay, bx, by, sc - half_w - 0.012f,
                              sc + half_w + 0.012f, t0 - 1.2f, t0 + 12.2f,
                              FC_RGB(46, 40, 44));
            fc_draw_face_rect(list, view, ax, ay, bx, by, sc - half_w,
                              sc + half_w, t0, t0 + 11.0f, glass);
            if ((bits & 3u) != 0u) {
                fc_draw_face_rect(list, view, ax, ay, bx, by, sc - half_w,
                                  sc - half_w * 0.2f, t0 + 6.5f, t0 + 11.0f,
                                  fc_color_mix(glass, FC_RGB(255, 255, 255),
                                               0.30f));
            }
        }
    }

    if (with_door) {
        const float sc = ((float)(slots / 2) + 0.5f) * slot_s;
        const float dw = half_w * 1.05f;

        fc_draw_face_rect(list, view, ax, ay, bx, by, sc - dw - 0.015f,
                          sc + dw + 0.015f, 0.0f, 20.5f, FC_RGB(40, 32, 32));
        fc_draw_face_rect(list, view, ax, ay, bx, by, sc - dw, sc + dw, 0.0f,
                          19.0f, door_color);
        fc_draw_face_rect(list, view, ax, ay, bx, by, sc + dw * 0.45f,
                          sc + dw * 0.75f, 8.0f, 10.0f, FC_RGB(232, 202, 84));
        fc_draw_face_rect(list, view, ax, ay, bx, by, sc - dw - 0.04f,
                          sc + dw + 0.04f, 20.5f, 23.5f,
                          fc_color_scale(door_color, 1.25f));
    }
}

/* ---- buildings -------------------------------------------------------- */

static void draw_apartment(FcDrawList *list, const FcView *view,
                           float x0, float y0, float x1, float y1,
                           unsigned int hash, unsigned int wall,
                           int floors, int door_left)
{
    const float height = (float)floors * FC_FLOOR_PX;
    const unsigned int c_left = fc_color_scale(wall, 0.88f);
    const unsigned int c_right = fc_color_scale(wall, 0.66f);
    const unsigned int roof = FC_RGB(116, 118, 124);
    const unsigned int door = kDoorColors[(hash >> 18) & 3u];
    const float xm = (x0 + x1) * 0.5f;
    const float ym = (y0 + y1) * 0.5f;

    draw_box(list, view, x0, y0, x1, y1, 0.0f, height, c_left, c_right, 0u);

    /* dark base band and light cornice on both faces */
    fc_draw_face_rect(list, view, x0, y1, x1, y1, 0.0f, 1.0f, 0.0f, 4.0f,
                      fc_color_scale(c_left, 0.62f));
    fc_draw_face_rect(list, view, x1, y1, x1, y0, 0.0f, 1.0f, 0.0f, 4.0f,
                      fc_color_scale(c_right, 0.62f));
    fc_draw_face_rect(list, view, x0, y1, x1, y1, 0.0f, 1.0f, height - 4.0f,
                      height, fc_color_scale(c_left, 1.18f));
    fc_draw_face_rect(list, view, x1, y1, x1, y0, 0.0f, 1.0f, height - 4.0f,
                      height, fc_color_scale(c_right, 1.18f));

    draw_windows(list, view, x0, y1, x1, y1, floors, hash, door_left, door, 220u);
    draw_windows(list, view, x1, y1, x1, y0, floors, hash + 101u, !door_left,
                 door, 150u);

    /* roof with parapet and props */
    fc_draw_ground_quad(list, view, x0, y0, x1, y0, x1, y1, x0, y1, height,
                        fc_color_scale(roof, 0.78f));
    fc_draw_ground_quad(list, view, x0 + 5.0f, y0 + 5.0f, x1 - 5.0f,
                        y0 + 5.0f, x1 - 5.0f, y1 - 5.0f, x0 + 5.0f, y1 - 5.0f,
                        height, roof);
    draw_prop(list, view, x0 + 14.0f, ym - 26.0f, x0 + 34.0f, ym - 10.0f,
              height, height + 7.0f, FC_RGB(150, 152, 158));
    if ((hash & 1u) != 0u) {
        draw_prop(list, view, xm + 6.0f, ym + 4.0f, xm + 34.0f, ym + 28.0f,
                  height, height + 13.0f, fc_color_scale(wall, 1.05f));
    } else {
        draw_prop(list, view, xm + 8.0f, ym - 4.0f, xm + 24.0f, ym + 8.0f,
                  height, height + 7.0f, FC_RGB(150, 152, 158));
        draw_prop(list, view, xm - 4.0f, ym + 14.0f, xm + 10.0f, ym + 24.0f,
                  height, height + 10.0f, FC_RGB(112, 90, 74));
    }
}

static void draw_gable_roof(FcDrawList *list, const FcView *view,
                            float x0, float y0, float x1, float y1,
                            float height, int ridge_along_x,
                            unsigned int roof, unsigned int gable)
{
    const float rise = 26.0f;
    const float top = height + rise;
    const float xm = (x0 + x1) * 0.5f;
    const float ym = (y0 + y1) * 0.5f;
    float p0x, p0y, p1x, p1y, p2x, p2y, p3x, p3y;

    if (ridge_along_x) {
        /* back slope (mostly hidden), gable at +x, front slope facing +y */
        fc_view_project_h(view, x0, y0, height, &p0x, &p0y);
        fc_view_project_h(view, x1, y0, height, &p1x, &p1y);
        fc_view_project_h(view, x1, ym, top, &p2x, &p2y);
        fc_view_project_h(view, x0, ym, top, &p3x, &p3y);
        fc_draw_quad(list, p0x, p0y, p1x, p1y, p2x, p2y, p3x, p3y,
                     fc_color_scale(roof, 0.62f));

        fc_view_project_h(view, x1, y0, height, &p0x, &p0y);
        fc_view_project_h(view, x1, y1, height, &p1x, &p1y);
        fc_view_project_h(view, x1, ym, top, &p2x, &p2y);
        fc_draw_tri(list, p0x, p0y, p1x, p1y, p2x, p2y, gable);

        fc_view_project_h(view, x0, y1, height, &p0x, &p0y);
        fc_view_project_h(view, x1, y1, height, &p1x, &p1y);
        fc_view_project_h(view, x1, ym, top, &p2x, &p2y);
        fc_view_project_h(view, x0, ym, top, &p3x, &p3y);
        fc_draw_quad(list, p0x, p0y, p1x, p1y, p2x, p2y, p3x, p3y,
                     fc_color_scale(roof, 1.05f));
        /* ridge highlight */
        fc_draw_line(list, p3x, p3y, p2x, p2y, 1.6f,
                     fc_color_scale(roof, 1.3f));
    } else {
        /* back slope, gable at +y, front slope facing +x */
        fc_view_project_h(view, x0, y0, height, &p0x, &p0y);
        fc_view_project_h(view, x0, y1, height, &p1x, &p1y);
        fc_view_project_h(view, xm, y1, top, &p2x, &p2y);
        fc_view_project_h(view, xm, y0, top, &p3x, &p3y);
        fc_draw_quad(list, p0x, p0y, p1x, p1y, p2x, p2y, p3x, p3y,
                     fc_color_scale(roof, 0.62f));

        fc_view_project_h(view, x0, y1, height, &p0x, &p0y);
        fc_view_project_h(view, x1, y1, height, &p1x, &p1y);
        fc_view_project_h(view, xm, y1, top, &p2x, &p2y);
        fc_draw_tri(list, p0x, p0y, p1x, p1y, p2x, p2y, gable);

        fc_view_project_h(view, x1, y0, height, &p0x, &p0y);
        fc_view_project_h(view, x1, y1, height, &p1x, &p1y);
        fc_view_project_h(view, xm, y1, top, &p2x, &p2y);
        fc_view_project_h(view, xm, y0, top, &p3x, &p3y);
        fc_draw_quad(list, p0x, p0y, p1x, p1y, p2x, p2y, p3x, p3y,
                     fc_color_scale(roof, 0.80f));
        fc_draw_line(list, p3x, p3y, p2x, p2y, 1.6f,
                     fc_color_scale(roof, 1.2f));
    }
}

static void draw_house(FcDrawList *list, const FcView *view,
                       float x0, float y0, float x1, float y1,
                       unsigned int hash, unsigned int wall,
                       int floors, int door_left)
{
    const float height = (float)floors * FC_FLOOR_PX;
    const unsigned int c_left = fc_color_scale(wall, 0.90f);
    const unsigned int c_right = fc_color_scale(wall, 0.68f);
    const unsigned int roof = kRoofColors[(hash >> 12) & 3u];
    const unsigned int door = kDoorColors[(hash >> 18) & 3u];
    const int ridge_x = ((hash >> 24) & 1u) != 0u;
    const float xm = (x0 + x1) * 0.5f;
    const float ym = (y0 + y1) * 0.5f;

    draw_box(list, view, x0, y0, x1, y1, 0.0f, height, c_left, c_right, 0u);
    fc_draw_face_rect(list, view, x0, y1, x1, y1, 0.0f, 1.0f, 0.0f, 3.5f,
                      fc_color_scale(c_left, 0.66f));
    fc_draw_face_rect(list, view, x1, y1, x1, y0, 0.0f, 1.0f, 0.0f, 3.5f,
                      fc_color_scale(c_right, 0.66f));

    draw_windows(list, view, x0, y1, x1, y1, floors, hash, door_left, door, 220u);
    draw_windows(list, view, x1, y1, x1, y0, floors, hash + 101u, !door_left,
                 door, 150u);

    draw_gable_roof(list, view, x0, y0, x1, y1, height, ridge_x, roof,
                    ridge_x ? c_right : c_left);

    /* brick chimney */
    if (ridge_x) {
        draw_prop(list, view, x0 + 18.0f, ym - 6.0f, x0 + 30.0f, ym + 6.0f,
                  height + 8.0f, height + 38.0f, FC_RGB(150, 78, 62));
    } else {
        draw_prop(list, view, xm - 6.0f, y0 + 18.0f, xm + 6.0f, y0 + 30.0f,
                  height + 8.0f, height + 38.0f, FC_RGB(150, 78, 62));
    }
}

static void draw_lot(FcDrawList *list, const FcView *view, int lotx, int loty)
{
    const unsigned int hash = fc_hash2(lotx, loty);
    const float x0 = (float)(lotx * FC_TILE_SIZE) + 3.0f;
    const float y0 = (float)(loty * FC_TILE_SIZE) + 3.0f;
    const float x1 = (float)((lotx + 4) * FC_TILE_SIZE) - 3.0f;
    const float y1 = (float)((loty + 4) * FC_TILE_SIZE) - 3.0f;
    const int house = ((hash >> 4) % 100u) < 45u;
    const unsigned int wall = kWallColors[(hash >> 8) % 6u];
    const int floors = house ? 1 + (int)((hash >> 16) % 2u)
                             : 3 + (int)((hash >> 16) % 3u);
    const int door_left = ((hash >> 20) & 1u) != 0u;

    /* contact shadow, longer towards the viewer */
    fc_draw_ground_quad(list, view, x0 + 6.0f, y0 + 6.0f, x1 + 14.0f,
                        y0 + 6.0f, x1 + 14.0f, y1 + 14.0f, x0 + 6.0f,
                        y1 + 14.0f, 0.0f, FC_RGBA(0, 0, 0, 70));

    if (house) {
        draw_house(list, view, x0, y0, x1, y1, hash, wall, floors, door_left);
    } else {
        draw_apartment(list, view, x0, y0, x1, y1, hash, wall, floors,
                       door_left);
    }
}

static void draw_border_wall(FcDrawList *list, const FcView *view, int tx,
                             int ty)
{
    const float x0 = (float)(tx * FC_TILE_SIZE);
    const float y0 = (float)(ty * FC_TILE_SIZE);
    const unsigned int base = FC_RGB(128, 126, 130);

    draw_box(list, view, x0, y0, x0 + (float)FC_TILE_SIZE,
             y0 + (float)FC_TILE_SIZE, 0.0f, 26.0f,
             fc_color_scale(base, 0.86f), fc_color_scale(base, 0.62f),
             fc_color_scale(base, 1.1f));
}

/* ---- trees ------------------------------------------------------------ */

static void draw_tree(FcDrawList *list, const FcView *view, int tx, int ty)
{
    const unsigned int hash = fc_hash2(tx, ty);
    const float wx = ((float)tx + 0.5f) * (float)FC_TILE_SIZE;
    const float wy = ((float)ty + 0.5f) * (float)FC_TILE_SIZE;
    const float k = 0.9f + 0.2f * (float)(hash & 7u) / 7.0f;
    float sx;
    float sy;

    fc_view_project(view, wx, wy, &sx, &sy);

    fc_draw_ellipse(list, sx + 5.0f, sy + 2.0f, 15.0f, 6.5f,
                    FC_RGBA(0, 0, 0, 70), 8);
    fc_draw_quad(list, sx - 2.6f, sy - 15.0f, sx + 2.6f, sy - 15.0f,
                 sx + 3.0f, sy + 0.5f, sx - 3.0f, sy + 0.5f,
                 FC_RGB(98, 68, 46));
    fc_draw_rect(list, sx + 0.6f, sy - 15.0f, 2.0f, 15.0f,
                 FC_RGB(74, 50, 34));
    fc_draw_ellipse(list, sx - 6.0f, sy - 20.0f, 11.0f, 9.0f,
                    fc_color_scale(FC_RGB(40, 108, 56), k), 8);
    fc_draw_ellipse(list, sx + 6.5f, sy - 22.0f, 11.0f, 9.0f,
                    fc_color_scale(FC_RGB(50, 124, 64), k), 8);
    fc_draw_ellipse(list, sx, sy - 29.0f, 12.5f, 10.5f,
                    fc_color_scale(FC_RGB(64, 146, 76), k), 8);
    fc_draw_ellipse(list, sx - 3.5f, sy - 32.0f, 5.5f, 3.8f,
                    fc_color_scale(FC_RGB(104, 176, 100), k), 8);
}

/* ---- queue ------------------------------------------------------------ */

static void push_item(Item *items, int *count, float depth, int kind, int a,
                      int b)
{
    if (*count >= FC_MAX_ITEMS) return;
    items[*count].depth = depth;
    items[*count].kind = kind;
    items[*count].a = a;
    items[*count].b = b;
    ++*count;
}

static int compare_items(const void *left, const void *right)
{
    const Item *a = (const Item *)left;
    const Item *b = (const Item *)right;

    if (a->depth < b->depth) return -1;
    if (a->depth > b->depth) return 1;
    if (a->kind != b->kind) return a->kind < b->kind ? -1 : 1;
    return a->a < b->a ? -1 : (a->a > b->a ? 1 : 0);
}

static int lot_visible(const FcView *view, int lotx, int loty)
{
    float sx;
    float sy;

    fc_view_project(view, (float)((lotx + 2) * FC_TILE_SIZE),
                    (float)((loty + 2) * FC_TILE_SIZE), &sx, &sy);
    if (sx < -110.0f || sx > 590.0f) return 0;
    if (sy + 50.0f < 0.0f || sy - 50.0f - 5.0f * FC_FLOOR_PX > 272.0f) return 0;
    return 1;
}

/* Visual height of a lot (walls plus roof). Mirrors draw_lot. */
static float lot_height(int lotx, int loty)
{
    const unsigned int hash = fc_hash2(lotx, loty);
    const int house = ((hash >> 4) % 100u) < 45u;
    const int floors = house ? 1 + (int)((hash >> 16) % 2u)
                             : 3 + (int)((hash >> 16) % 3u);
    return (float)floors * FC_FLOOR_PX + (house ? 20.0f : 8.0f);
}

/* Is the screen point (sx,sy) covered by the lot's silhouette? The silhouette
 * is the lot footprint swept upwards to the lot height. */
static int silhouette_covers(const FcView *view, int lotx, int loty,
                             float height, float sx, float sy)
{
    const float x0 = (float)(lotx * FC_TILE_SIZE) + 3.0f;
    const float y0 = (float)(loty * FC_TILE_SIZE) + 3.0f;
    const float x1 = (float)((lotx + 4) * FC_TILE_SIZE) - 3.0f;
    const float y1 = (float)((loty + 4) * FC_TILE_SIZE) - 3.0f;
    const float u = (sx - 240.0f) / FC_ISO_X;
    float h;

    for (h = 0.0f; h <= height + 4.0f; h += 6.0f) {
        const float v = (sy + (h > height ? height : h) - 136.0f) / FC_ISO_Y;
        const float wx = view->cx + (u + v) * 0.5f;
        const float wy = view->cy + (v - u) * 0.5f;
        if (wx >= x0 && wx <= x1 && wy >= y0 && wy <= y1) return 1;
    }
    return 0;
}

/* A building standing between the camera and the player is drawn translucent
 * only when its silhouette really covers the player's sprite. */
static int lot_hides_player(const FcView *view, const FcGame *game, int lotx,
                            int loty)
{
    const float lot_depth = (float)((lotx + 2) * FC_TILE_SIZE) +
                            (float)((loty + 2) * FC_TILE_SIZE);
    const float height = lot_height(lotx, loty);
    static const float kBody[3] = { 2.0f, 14.0f, 28.0f };
    int i;

    if (game->player.x + game->player.y >= lot_depth) return 0;
    for (i = 0; i < 3; ++i) {
        float psx;
        float psy;
        fc_view_project_h(view, game->player.x, game->player.y, kBody[i], &psx,
                          &psy);
        if (silhouette_covers(view, lotx, loty, height, psx, psy)) return 1;
    }
    return 0;
}

void fc_draw_scene(FcDrawList *list, const FcGame *game, const FcView *view)
{
    Item items[FC_MAX_ITEMS];
    int count = 0;
    const int tcx = (int)floorf(view->cx / (float)FC_TILE_SIZE);
    const int tcy = (int)floorf(view->cy / (float)FC_TILE_SIZE);
    int tx;
    int ty;
    int bx;
    int by;
    int i;

    /* ground pass, collecting trees and border walls on the way */
    for (ty = tcy - FC_TILE_RANGE; ty <= tcy + FC_TILE_RANGE; ++ty) {
        for (tx = tcx - FC_TILE_RANGE; tx <= tcx + FC_TILE_RANGE; ++tx) {
            float sx;
            float sy;
            int tile;

            if (tx < 0 || ty < 0 || tx >= FC_WORLD_WIDTH ||
                ty >= FC_WORLD_HEIGHT) {
                continue;
            }

            fc_view_project(view, ((float)tx + 0.5f) * (float)FC_TILE_SIZE,
                            ((float)ty + 0.5f) * (float)FC_TILE_SIZE, &sx, &sy);
            if (sx < -30.0f || sx > 510.0f) continue;

            tile = fc_world_tile_at(game, tx, ty);
            if (sy > -14.0f && sy < 286.0f) {
                draw_tile(list, view, game, tx, ty);
            }

            if (tile == FC_TILE_TREE) {
                if (sy > -20.0f && sy < 330.0f) {
                    push_item(items, &count,
                              (float)((tx + ty) * FC_TILE_SIZE) +
                                  (float)FC_TILE_SIZE,
                              ITEM_TREE, tx, ty);
                }
            } else if (tile == FC_TILE_BUILDING &&
                       (tx == 0 || ty == 0 || tx == FC_WORLD_WIDTH - 1 ||
                        ty == FC_WORLD_HEIGHT - 1)) {
                if (sy > -40.0f && sy < 330.0f) {
                    push_item(items, &count,
                              (float)((tx + ty) * FC_TILE_SIZE) +
                                  (float)FC_TILE_SIZE,
                              ITEM_WALL, tx, ty);
                }
            }
        }
    }

    /* defeated gang members lie on the ground, under everything else */
    for (i = 0; i < FC_MAX_CORPSES; ++i) {
        if (game->corpses[i].active) fc_draw_corpse(list, view, game, i);
    }

    /* building lots */
    for (by = (tcy - 20) / 16; by <= (tcy + 20) / 16; ++by) {
        for (bx = (tcx - 20) / 16; bx <= (tcx + 20) / 16; ++bx) {
            int k;
            for (k = 0; k < 4; ++k) {
                const int lotx = bx * 16 + ((k & 1) ? 10 : 2);
                const int loty = by * 16 + ((k & 2) ? 10 : 2);

                if (lotx < 0 || loty < 0 || lotx + 3 >= FC_WORLD_WIDTH ||
                    loty + 3 >= FC_WORLD_HEIGHT) {
                    continue;
                }
                if (fc_world_tile_at(game, lotx, loty) != FC_TILE_BUILDING) {
                    continue;
                }
                if (!lot_visible(view, lotx, loty)) continue;
                push_item(items, &count,
                          (float)((lotx + 2) * FC_TILE_SIZE) +
                              (float)((loty + 2) * FC_TILE_SIZE),
                          ITEM_LOT, lotx, loty);
            }
        }
    }

    /* actors */
    for (i = 0; i < FC_MAX_VEHICLES; ++i) {
        if (game->vehicles[i].active) {
            push_item(items, &count, game->vehicles[i].x + game->vehicles[i].y,
                      ITEM_VEHICLE, i, 0);
        }
    }
    for (i = 0; i < FC_MAX_NPCS; ++i) {
        if (game->npcs[i].active && game->npcs[i].health > 0) {
            push_item(items, &count, game->npcs[i].x + game->npcs[i].y,
                      ITEM_NPC, i, 0);
        }
    }
    if (game->active_vehicle < 0) {
        push_item(items, &count, game->player.x + game->player.y, ITEM_PLAYER,
                  0, 0);
    }

    qsort(items, (size_t)count, sizeof(items[0]), compare_items);

    for (i = 0; i < count; ++i) {
        switch (items[i].kind) {
        case ITEM_LOT: {
            const int ghost = lot_hides_player(view, game, items[i].a,
                                               items[i].b);
            if (ghost) fc_draw_set_alpha(list, 100u);
            draw_lot(list, view, items[i].a, items[i].b);
            if (ghost) fc_draw_set_alpha(list, 255u);
            break;
        }
        case ITEM_TREE:
            draw_tree(list, view, items[i].a, items[i].b);
            break;
        case ITEM_WALL:
            draw_border_wall(list, view, items[i].a, items[i].b);
            break;
        case ITEM_NPC:
            fc_draw_person_npc(list, view, game, items[i].a);
            break;
        case ITEM_VEHICLE:
            fc_draw_vehicle(list, view, game, items[i].a);
            break;
        default:
            fc_draw_person_player(list, view, game);
            break;
        }
    }

    for (i = 0; i < FC_MAX_PROJECTILES; ++i) {
        if (game->projectiles[i].active) {
            fc_draw_projectile(list, view, &game->projectiles[i]);
        }
    }
}
