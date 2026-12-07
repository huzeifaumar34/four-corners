#include "draw_internal.h"

#include <math.h>

#define FC_PI 3.14159265f

/* ---- people ----------------------------------------------------------- */

typedef struct PersonLook {
    unsigned int jacket, trim, pants, skin, hair, accent;
    int hat;   /* 0 none, 1 bandana, 2 cap */
    int scarf;
} PersonLook;

static const unsigned int kSkin[4] = {
    FC_RGB(238, 192, 152), FC_RGB(214, 162, 120), FC_RGB(168, 114, 82),
    FC_RGB(116, 76, 54)
};

static const unsigned int kHair[5] = {
    FC_RGB(36, 28, 26), FC_RGB(72, 48, 34), FC_RGB(124, 86, 48),
    FC_RGB(196, 164, 98), FC_RGB(74, 74, 80)
};

static float clampf(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static unsigned int tint(unsigned int color, float amount)
{
    if (amount <= 0.0f) return color;
    return fc_color_mix(color, FC_RGB(255, 255, 255), amount);
}

static PersonLook make_look(int faction, int variant, int is_player)
{
    PersonLook look;

    look.skin = kSkin[variant & 3];
    look.hair = kHair[((variant >> 2) & 7) % 5];
    look.hat = 0;
    look.scarf = 0;

    if (is_player) {
        look.skin = kSkin[1];
        look.hair = FC_RGB(34, 26, 24);
        look.jacket = FC_RGB(52, 54, 66);
        look.trim = FC_RGB(86, 88, 102);
        look.pants = FC_RGB(38, 40, 54);
        look.accent = FC_RGB(246, 124, 40);
        look.scarf = 1;
        return look;
    }

    switch (faction) {
    case FC_FACTION_STRAYS:
        look.jacket = FC_RGB(184, 54, 50);
        look.trim = FC_RGB(236, 220, 210);
        look.pants = FC_RGB(44, 40, 48);
        look.accent = FC_RGB(26, 24, 30);
        look.hat = 1;
        break;
    case FC_FACTION_VIPERS:
        look.jacket = FC_RGB(52, 152, 86);
        look.trim = FC_RGB(236, 214, 80);
        look.pants = FC_RGB(40, 52, 48);
        look.accent = FC_RGB(236, 214, 80);
        break;
    case FC_FACTION_HARBOR:
        look.jacket = FC_RGB(54, 90, 168);
        look.trim = FC_RGB(224, 228, 238);
        look.pants = FC_RGB(36, 44, 64);
        look.accent = FC_RGB(34, 52, 112);
        look.hat = 2;
        break;
    default:
        look.jacket = FC_RGB(234, 234, 238);
        look.trim = FC_RGB(150, 152, 162);
        look.pants = FC_RGB(196, 198, 206);
        look.accent = FC_RGB(40, 40, 46);
        look.hair = FC_RGB(200, 200, 206);
        break;
    }
    return look;
}

static void rel_quad(FcDrawList *l, float ox, float oy,
                     float x0, float y0, float x1, float y1,
                     float x2, float y2, float x3, float y3, unsigned int c)
{
    fc_draw_quad(l, ox + x0, oy + y0, ox + x1, oy + y1, ox + x2, oy + y2,
                 ox + x3, oy + y3, c);
}

static void rel_rect(FcDrawList *l, float ox, float oy, float x, float y,
                     float w, float h, unsigned int c)
{
    fc_draw_rect(l, ox + x, oy + y, w, h, c);
}

static void draw_leg(FcDrawList *l, float ox, float oy, float x, float w,
                     float top, float shift, float bottom, unsigned int pants,
                     unsigned int shoe, unsigned int dark)
{
    rel_quad(l, ox, oy, x - 0.8f, top - 0.4f, x + w + 0.8f, top - 0.4f,
             x + w + 0.8f + shift, bottom + 0.8f, x - 0.8f + shift,
             bottom + 0.8f, dark);
    rel_quad(l, ox, oy, x, top, x + w, top, x + w + shift, bottom,
             x + shift, bottom, pants);
    rel_rect(l, ox, oy, x - 0.3f + shift, bottom - 1.8f, w + 0.6f, 1.8f, shoe);
}

static void draw_arm(FcDrawList *l, float ox, float oy, float x, float top,
                     float shift, float length, unsigned int jacket,
                     unsigned int skin, unsigned int dark)
{
    const float w = 2.8f;

    rel_quad(l, ox, oy, x - 0.7f, top - 0.5f, x + w + 0.7f, top - 0.5f,
             x + w + 0.7f + shift, top + length + 0.9f,
             x - 0.7f + shift, top + length + 0.9f, dark);
    rel_quad(l, ox, oy, x, top, x + w, top, x + w + shift, top + length,
             x + shift, top + length, jacket);
    rel_rect(l, ox, oy, x + shift, top + length - 0.8f, w, 2.2f, skin);
}

static void draw_cap_poly(FcDrawList *l, float cx, float cy, float r,
                          float chord_y, unsigned int color)
{
    float pts[18];
    int k;

    for (k = 0; k < 9; ++k) {
        const float a = FC_PI + FC_PI * (float)k / 8.0f;
        float py = cy + sinf(a) * r;
        if (py > chord_y) py = chord_y;
        pts[k * 2] = cx + cosf(a) * r;
        pts[k * 2 + 1] = py;
    }
    fc_draw_poly(l, pts, 9, color);
}

static void draw_person(FcDrawList *l, const FcView *view, const FcGame *game,
                        float wx, float wy, float facing, float vx, float vy,
                        const PersonLook *look, float hit_timer, int aiming,
                        int flash, float seed, float health_ratio)
{
    const unsigned int dark = FC_RGB(24, 22, 28);
    const float flashing = hit_timer > 0.0f ? 0.7f : 0.0f;
    const float dwx = cosf(facing);
    const float dwy = sinf(facing);
    const float speed01 = clampf(sqrtf(vx * vx + vy * vy) / 118.0f, 0.0f, 1.0f);
    const float phase = game->elapsed_time * 11.0f + seed;
    const float swing = sinf(phase) * 2.8f * speed01;
    const float bob = fabsf(sinf(phase)) * 0.9f * speed01;
    float sx;
    float sy;
    float dx = (dwx - dwy) * FC_ISO_X;
    float dy = (dwx + dwy) * FC_ISO_Y;
    float dl = sqrtf(dx * dx + dy * dy);
    int front;
    float hip_y;
    float torso_top;
    float torso_bottom;
    float head_y;
    float lift_l;
    float lift_r;
    int aim_side;
    unsigned int jacket;
    unsigned int pants;
    unsigned int skin;
    unsigned int hair;
    unsigned int accent;

    fc_view_project(view, wx, wy, &sx, &sy);

    if (dl < 0.001f) {
        dx = 0.0f;
        dy = 1.0f;
    } else {
        dx /= dl;
        dy /= dl;
    }
    front = dy > -0.15f;

    jacket = tint(look->jacket, flashing);
    pants = tint(look->pants, flashing);
    skin = tint(look->skin, flashing);
    hair = tint(look->hair, flashing);
    accent = tint(look->accent, flashing);

    hip_y = -9.6f - bob;
    torso_top = -18.4f - bob;
    torso_bottom = -9.2f - bob;
    head_y = -23.4f - bob;
    lift_l = swing > 0.0f ? swing * 0.5f : 0.0f;
    lift_r = swing < 0.0f ? -swing * 0.5f : 0.0f;
    aim_side = dx >= 0.0f ? 1 : -1;

    /* ground shadow */
    fc_draw_ellipse(l, sx, sy + 0.5f, 8.0f, 3.2f, FC_RGBA(0, 0, 0, 84), 8);

    /* legs */
    draw_leg(l, sx, sy, -3.8f, 3.4f, hip_y, dx * swing,
             -lift_l + dy * swing * 0.4f, pants, FC_RGB(30, 28, 34), dark);
    draw_leg(l, sx, sy, 0.4f, 3.4f, hip_y, -dx * swing,
             -lift_r - dy * swing * 0.4f, pants, FC_RGB(30, 28, 34), dark);

    /* torso */
    rel_quad(l, sx, sy, -5.6f, torso_top - 0.9f, 5.6f, torso_top - 0.9f,
             4.8f, torso_bottom + 0.5f, -4.8f, torso_bottom + 0.5f, dark);
    rel_quad(l, sx, sy, -4.8f, torso_top, 4.8f, torso_top, 4.0f,
             torso_bottom, -4.0f, torso_bottom, jacket);
    rel_quad(l, sx, sy, -4.8f, torso_top, -3.3f, torso_top, -2.7f,
             torso_bottom, -4.0f, torso_bottom, fc_color_scale(jacket, 1.2f));
    rel_quad(l, sx, sy, 3.3f, torso_top, 4.8f, torso_top, 4.0f, torso_bottom,
             2.7f, torso_bottom, fc_color_scale(jacket, 0.76f));
    if (front) {
        rel_rect(l, sx, sy, -0.5f, torso_top + 0.8f,
                 1.0f, torso_bottom - torso_top - 0.8f,
                 tint(look->trim, flashing));
    }
    rel_rect(l, sx, sy, -4.0f, torso_bottom - 1.2f, 8.0f, 1.3f,
             fc_color_scale(pants, 0.7f));
    rel_rect(l, sx, sy, -1.3f, torso_top - 1.5f, 2.6f, 1.7f, skin);

    /* arms (the gun arm is drawn later when aiming) */
    if (!(aiming && aim_side < 0)) {
        draw_arm(l, sx, sy, -7.7f, torso_top + 0.9f, -dx * swing * 0.9f, 6.6f,
                 jacket, skin, dark);
    }
    if (!(aiming && aim_side > 0)) {
        draw_arm(l, sx, sy, 4.9f, torso_top + 0.9f, dx * swing * 0.9f, 6.6f,
                 jacket, skin, dark);
    }

    /* scarf (player) */
    if (look->scarf) {
        rel_rect(l, sx, sy, -4.4f, torso_top - 0.6f, 8.8f, 2.4f, accent);
        rel_quad(l, sx, sy, dx >= 0.0f ? -5.8f : 3.6f, torso_top + 0.6f,
                 dx >= 0.0f ? -3.6f : 5.8f, torso_top + 0.6f,
                 dx >= 0.0f ? -3.2f + swing * 0.3f : 6.0f + swing * 0.3f,
                 torso_top + 7.0f,
                 dx >= 0.0f ? -5.6f + swing * 0.3f : 3.4f + swing * 0.3f,
                 torso_top + 7.0f, fc_color_scale(accent, 0.82f));
    }

    /* head */
    fc_draw_ellipse(l, sx, sy + head_y, 5.6f, 5.6f, dark, 8);
    fc_draw_ellipse(l, sx, sy + head_y, 4.7f, 4.7f, skin, 8);
    if (front) {
        const float ex = dx * 1.3f;
        const float ey = head_y + 0.5f + dy * 0.6f;
        rel_rect(l, sx, sy, -2.5f + ex, ey - 0.8f, 1.3f, 1.7f, dark);
        rel_rect(l, sx, sy, 1.2f + ex, ey - 0.8f, 1.3f, 1.7f, dark);
        draw_cap_poly(l, sx, sy + head_y, 4.9f, sy + head_y - 0.9f, hair);
    } else {
        fc_draw_ellipse(l, sx, sy + head_y, 4.9f, 4.9f, hair, 8);
        fc_draw_ellipse(l, sx - 1.2f, sy + head_y - 1.4f, 2.2f, 1.5f,
                        fc_color_scale(hair, 1.25f), 4);
    }

    if (look->hat == 1) {
        /* bandana band */
        rel_quad(l, sx, sy, -4.8f, head_y - 2.6f, 4.8f, head_y - 2.6f, 4.6f,
                 head_y - 0.6f, -4.6f, head_y - 0.6f, accent);
        rel_rect(l, sx, sy, dx >= 0.0f ? -6.6f : 4.6f, head_y - 1.6f, 2.0f,
                 3.2f, accent);
    } else if (look->hat == 2) {
        draw_cap_poly(l, sx, sy + head_y, 5.5f, sy + head_y - 0.4f, accent);
        if (front) {
            rel_quad(l, sx, sy, -4.8f + dx * 2.0f, head_y - 0.8f,
                     4.8f + dx * 2.0f, head_y - 0.8f, 4.2f + dx * 2.6f,
                     head_y + 1.2f, -4.2f + dx * 2.6f, head_y + 1.2f,
                     fc_color_scale(accent, 0.7f));
        }
    }

    /* gun arm */
    if (aiming) {
        const float s_x = sx + (float)aim_side * 4.9f;
        const float s_y = sy + torso_top + 2.4f;
        const float e_x = s_x + dx * 7.0f;
        const float e_y = s_y + dy * 7.0f;
        const float t_x = e_x + dx * 6.5f;
        const float t_y = e_y + dy * 6.5f;

        fc_draw_line(l, s_x, s_y, e_x, e_y, 4.0f, dark);
        fc_draw_line(l, s_x, s_y, e_x, e_y, 2.8f, jacket);
        fc_draw_line(l, e_x, e_y, t_x, t_y, 3.8f, dark);
        fc_draw_line(l, e_x, e_y, t_x, t_y, 2.2f, FC_RGB(78, 80, 90));
        fc_draw_ellipse(l, e_x, e_y, 1.7f, 1.7f, skin, 4);
        if (flash) {
            fc_draw_ellipse(l, t_x + dx * 2.5f, t_y + dy * 2.5f, 4.2f, 4.2f,
                            FC_RGB(255, 170, 50), 8);
            fc_draw_ellipse(l, t_x + dx * 2.5f, t_y + dy * 2.5f, 2.4f, 2.4f,
                            FC_RGB(255, 246, 190), 8);
        }
    }

    /* health pips when damaged */
    if (health_ratio < 1.0f) {
        fc_draw_rect(l, sx - 7.5f, sy - 36.0f, 15.0f, 3.6f,
                     FC_RGBA(0, 0, 0, 170));
        fc_draw_rect(l, sx - 6.5f, sy - 35.2f,
                     13.0f * clampf(health_ratio, 0.0f, 1.0f), 2.0f,
                     FC_RGB(228, 64, 56));
    }
}

/* A defeated gang member lying on the ground, fading out at the end. */
void fc_draw_corpse(FcDrawList *list, const FcView *view, const FcGame *game,
                    int index)
{
    const FcCorpse *c = &game->corpses[index];
    const PersonLook look = make_look(c->faction, c->variant, 0);
    const float left = FC_CORPSE_LIFE - c->age;
    const float k = left < 3.0f ? left / 3.0f : 1.0f;
    const float dwx = cosf(c->facing);
    const float dwy = sinf(c->facing);
    float sx;
    float sy;
    float hx;
    float hy;
    float lx;
    float ly;

    if (k <= 0.0f) return;
    fc_draw_set_alpha(list, (unsigned int)(255.0f * k));
    fc_view_project(view, c->x, c->y, &sx, &sy);
    /* body axis on screen, lying along the facing direction */
    hx = (dwx - dwy) * FC_ISO_X * 9.0f;
    hy = (dwx + dwy) * FC_ISO_Y * 9.0f;
    lx = -hx;
    ly = -hy;
    fc_draw_ellipse(list, sx, sy + 1.0f, 14.0f, 6.0f, FC_RGBA(0, 0, 0, 90), 12);
    fc_draw_line(list, sx + lx * 1.1f, sy + ly * 1.1f, sx, sy, 3.0f, look.pants);
    fc_draw_line(list, sx, sy, sx + hx * 0.6f, sy + hy * 0.6f, 5.0f,
                 look.jacket);
    fc_draw_line(list, sx + hx * 0.1f, sy + hy * 0.1f - 1.0f, sx + hx * 0.5f + 2.0f,
                 sy + hy * 0.5f + 3.0f, 2.0f, look.skin);
    fc_draw_ellipse(list, sx + hx * 0.95f, sy + hy * 0.95f - 1.0f, 3.4f, 3.0f,
                    look.skin, 8);
    fc_draw_ellipse(list, sx + hx * 1.0f, sy + hy * 1.0f - 2.2f, 3.4f, 2.0f,
                    look.hair, 8);
    fc_draw_set_alpha(list, 255u);
}

void fc_draw_person_npc(FcDrawList *list, const FcView *view,
                        const FcGame *game, int index)
{
    const FcNpc *npc = &game->npcs[index];
    const PersonLook look = make_look(npc->faction, npc->variant, 0);

    draw_person(list, view, game, npc->x, npc->y, npc->facing, npc->vx,
                npc->vy, &look, npc->hit_timer,
                npc->hostile && npc->state == FC_NPC_CHASE, 0,
                (float)(index * 2) + 0.7f,
                (float)npc->health / (float)FC_NPC_MAX_HEALTH);

    if (npc->state == FC_NPC_FLEE) {
        float sx;
        float sy;
        const float bob = sinf(game->elapsed_time * 14.0f) * 1.5f;
        fc_view_project_h(view, npc->x, npc->y, 40.0f, &sx, &sy);
        fc_draw_rect(list, sx - 1.5f, sy - 9.0f + bob, 3.0f, 6.0f,
                     FC_RGB(255, 214, 64));
        fc_draw_rect(list, sx - 1.5f, sy - 1.5f + bob, 3.0f, 2.5f,
                     FC_RGB(255, 214, 64));
    }
}

void fc_draw_person_player(FcDrawList *list, const FcView *view,
                           const FcGame *game)
{
    const PersonLook look = make_look(FC_FACTION_PLAYER, 1, 1);
    const FcPlayer *p = &game->player;

    draw_person(list, view, game, p->x, p->y, p->facing, p->vx, p->vy, &look,
                p->hit_timer, 1, game->fire_cooldown > 0.17f, 0.0f, 1.0f);
}

/* ---- vehicles --------------------------------------------------------- */

typedef struct CarFrame {
    float x, y, fx, fy, rx, ry;
} CarFrame;

typedef struct Side {
    float nx, ny, ai, aj, bi, bj;
} Side;

static const Side kSides[4] = {
    {  1.0f,  0.0f,  1.0f, -1.0f,  1.0f,  1.0f },   /* front */
    { -1.0f,  0.0f, -1.0f,  1.0f, -1.0f, -1.0f },   /* back  */
    {  0.0f,  1.0f,  1.0f,  1.0f, -1.0f,  1.0f },   /* right */
    {  0.0f, -1.0f, -1.0f, -1.0f,  1.0f, -1.0f }    /* left  */
};

static const unsigned int kCarPaint[5] = {
    FC_RGB(204, 58, 54), FC_RGB(58, 112, 190), FC_RGB(228, 192, 62),
    FC_RGB(232, 232, 236), FC_RGB(70, 76, 86)
};

#define CAR_HALF_LENGTH 27.0f
#define CAR_HALF_WIDTH 12.5f

static void car_point(const CarFrame *c, float ci, float hl, float hw,
                      float i, float j, float *wx, float *wy)
{
    const float along = ci + hl * i;
    const float across = hw * j;
    *wx = c->x + c->fx * along + c->rx * across;
    *wy = c->y + c->fy * along + c->ry * across;
}

static int side_visible(const CarFrame *c, int s, float *brightness)
{
    const float wnx = c->fx * kSides[s].nx + c->rx * kSides[s].ny;
    const float wny = c->fy * kSides[s].nx + c->ry * kSides[s].ny;
    const float t = 0.5f + 0.45f * (wny - wnx);

    if (wnx + wny <= 0.02f) return 0;
    *brightness = 0.62f + 0.40f * t;
    return 1;
}

static void draw_car_box(FcDrawList *l, const FcView *view, const CarFrame *c,
                         float ci, float hl, float hw, float z0, float z1,
                         unsigned int side_color, unsigned int top_color)
{
    int s;

    for (s = 0; s < 4; ++s) {
        float brightness;
        float ax, ay, bx, by;

        if (!side_visible(c, s, &brightness)) continue;
        car_point(c, ci, hl, hw, kSides[s].ai, kSides[s].aj, &ax, &ay);
        car_point(c, ci, hl, hw, kSides[s].bi, kSides[s].bj, &bx, &by);
        fc_draw_face_rect(l, view, ax, ay, bx, by, 0.0f, 1.0f, z0, z1,
                          fc_color_scale(side_color, brightness));
    }

    if (top_color != 0u) {
        float p0x, p0y, p1x, p1y, p2x, p2y, p3x, p3y;

        car_point(c, ci, hl, hw, 1.0f, -1.0f, &p0x, &p0y);
        car_point(c, ci, hl, hw, 1.0f, 1.0f, &p1x, &p1y);
        car_point(c, ci, hl, hw, -1.0f, 1.0f, &p2x, &p2y);
        car_point(c, ci, hl, hw, -1.0f, -1.0f, &p3x, &p3y);
        fc_draw_ground_quad(l, view, p0x, p0y, p1x, p1y, p2x, p2y, p3x, p3y,
                            z1, top_color);
    }
}

void fc_draw_vehicle(FcDrawList *list, const FcView *view,
                     const FcGame *game, int index)
{
    const FcVehicle *car = &game->vehicles[index];
    const unsigned int paint = kCarPaint[index % 5];
    CarFrame c;
    float p0x, p0y, p1x, p1y, p2x, p2y, p3x, p3y;
    int s;

    c.x = car->x;
    c.y = car->y;
    c.fx = cosf(car->angle);
    c.fy = sinf(car->angle);
    c.rx = -c.fy;
    c.ry = c.fx;

    /* shadow */
    car_point(&c, 4.0f, CAR_HALF_LENGTH + 3.0f, CAR_HALF_WIDTH + 3.0f, 1.0f,
              -1.0f, &p0x, &p0y);
    car_point(&c, 4.0f, CAR_HALF_LENGTH + 3.0f, CAR_HALF_WIDTH + 3.0f, 1.0f,
              1.0f, &p1x, &p1y);
    car_point(&c, 4.0f, CAR_HALF_LENGTH + 3.0f, CAR_HALF_WIDTH + 3.0f, -1.0f,
              1.0f, &p2x, &p2y);
    car_point(&c, 4.0f, CAR_HALF_LENGTH + 3.0f, CAR_HALF_WIDTH + 3.0f, -1.0f,
              -1.0f, &p3x, &p3y);
    fc_draw_ground_quad(list, view, p0x + 4.0f, p0y + 4.0f, p1x + 4.0f,
                        p1y + 4.0f, p2x + 4.0f, p2y + 4.0f, p3x + 4.0f,
                        p3y + 4.0f, 0.0f, FC_RGBA(0, 0, 0, 92));

    /* underbody, body and hood */
    draw_car_box(list, view, &c, 0.0f, CAR_HALF_LENGTH - 1.5f,
                 CAR_HALF_WIDTH - 1.2f, 0.0f, 3.0f, FC_RGB(26, 26, 30), 0u);
    draw_car_box(list, view, &c, 0.0f, CAR_HALF_LENGTH, CAR_HALF_WIDTH, 3.0f,
                 11.0f, paint, fc_color_scale(paint, 1.1f));

    /* wheels, lights */
    for (s = 0; s < 4; ++s) {
        float brightness;
        float ax, ay, bx, by;

        if (!side_visible(&c, s, &brightness)) continue;
        car_point(&c, 0.0f, CAR_HALF_LENGTH, CAR_HALF_WIDTH, kSides[s].ai,
                  kSides[s].aj, &ax, &ay);
        car_point(&c, 0.0f, CAR_HALF_LENGTH, CAR_HALF_WIDTH, kSides[s].bi,
                  kSides[s].bj, &bx, &by);

        if (s >= 2) {
            int k;
            for (k = 0; k < 2; ++k) {
                float wx, wy;
                const float along = k == 0 ? 0.22f : 0.78f;
                fc_draw_wall_point(view, ax, ay, bx, by, along, 3.6f, &wx, &wy);
                fc_draw_ellipse(list, wx, wy, 4.8f, 4.0f, FC_RGB(22, 22, 26), 8);
                fc_draw_ellipse(list, wx, wy, 2.2f, 1.8f, FC_RGB(126, 126, 132),
                                8);
            }
        } else if (s == 0) {
            fc_draw_face_rect(list, view, ax, ay, bx, by, 0.08f, 0.28f, 5.0f,
                              8.5f, FC_RGB(255, 244, 176));
            fc_draw_face_rect(list, view, ax, ay, bx, by, 0.72f, 0.92f, 5.0f,
                              8.5f, FC_RGB(255, 244, 176));
        } else {
            fc_draw_face_rect(list, view, ax, ay, bx, by, 0.08f, 0.28f, 5.0f,
                              8.5f, FC_RGB(206, 40, 40));
            fc_draw_face_rect(list, view, ax, ay, bx, by, 0.72f, 0.92f, 5.0f,
                              8.5f, FC_RGB(206, 40, 40));
        }
    }

    /* cabin: glass sides, painted roof */
    draw_car_box(list, view, &c, -3.0f, 13.0f, CAR_HALF_WIDTH * 0.8f, 11.0f,
                 18.0f, FC_RGB(52, 80, 108), fc_color_scale(paint, 1.14f));
}

/* ---- projectiles ------------------------------------------------------ */

void fc_draw_projectile(FcDrawList *list, const FcView *view,
                        const FcProjectile *projectile)
{
    const unsigned int core = projectile->owner == 0 ? FC_RGB(255, 246, 170)
                                                     : FC_RGB(255, 190, 120);
    const unsigned int glow = projectile->owner == 0 ? FC_RGBA(255, 190, 60, 150)
                                                     : FC_RGBA(255, 90, 50, 150);
    float hx, hy, tx, ty, gx, gy;

    fc_view_project_h(view, projectile->x, projectile->y, 13.0f, &hx, &hy);
    fc_view_project_h(view, projectile->x - projectile->vx * 0.035f,
                      projectile->y - projectile->vy * 0.035f, 13.0f, &tx, &ty);
    fc_view_project(view, projectile->x, projectile->y, &gx, &gy);

    fc_draw_ellipse(list, gx, gy, 3.0f, 1.4f, FC_RGBA(0, 0, 0, 80), 8);
    fc_draw_line(list, tx, ty, hx, hy, 3.4f, glow);
    fc_draw_line(list, tx, ty, hx, hy, 1.5f, core);
    fc_draw_ellipse(list, hx, hy, 2.3f, 2.3f, core, 8);
}
