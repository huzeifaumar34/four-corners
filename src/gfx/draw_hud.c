#include "draw_internal.h"

#include <math.h>

static void number_to_text(int value, char *buffer, int size)
{
    char digits[12];
    int count = 0;
    int i;

    if (value < 0) value = 0;
    do {
        digits[count++] = (char)('0' + (value % 10));
        value /= 10;
    } while (value > 0 && count < 11);

    for (i = 0; i < count && i < size - 1; ++i) {
        buffer[i] = digits[count - 1 - i];
    }
    buffer[i] = '\0';
}

static void draw_labelled_number(FcDrawList *list, float right, float y,
                                 float scale, const char *label, int value)
{
    char number[16];
    char text[32];
    int i = 0;
    int j = 0;

    number_to_text(value, number, (int)sizeof(number));
    while (label[i] != '\0' && i < 12) {
        text[i] = label[i];
        ++i;
    }
    text[i++] = ' ';
    while (number[j] != '\0' && i < 30) {
        text[i++] = number[j++];
    }
    text[i] = '\0';

    fc_draw_text(list, right - fc_draw_text_width(scale, text) + scale, y + scale,
                 scale, FC_RGBA(0, 0, 0, 160), text);
    fc_draw_text(list, right - fc_draw_text_width(scale, text), y, scale,
                 FC_RGB(250, 244, 230), text);
}

/* Whole-world minimap, north-up in world axes: 0.625 px per tile. */
static void draw_minimap(FcDrawList *list, const FcGame *game)
{
    const float ox = 392.0f;
    const float oy = 28.0f;
    const float k = 0.625f * (float)FC_TILE_SIZE;
    const float size = 0.625f * (float)FC_WORLD_WIDTH;
    const float inv = 1.0f / (float)FC_TILE_SIZE * 0.625f;
    int bx;
    int by;
    int i;

    fc_draw_rect(list, ox - 2.0f, oy - 2.0f, size + 4.0f, size + 4.0f,
                 FC_RGBA(0, 0, 0, 170));
    fc_draw_rect(list, ox, oy, size, size, FC_RGB(70, 72, 80));
    (void)k;
    for (by = 0; by < FC_WORLD_HEIGHT / 16; ++by) {
        for (bx = 0; bx < FC_WORLD_WIDTH / 16; ++bx) {
            int q;
            for (q = 0; q < 4; ++q) {
                const int tx = bx * 16 + ((q & 1) ? 10 : 2);
                const int ty = by * 16 + ((q & 2) ? 10 : 2);
                if (fc_world_tile_at(game, tx, ty) != FC_TILE_BUILDING) continue;
                fc_draw_rect(list, ox + (float)tx * 0.625f,
                             oy + (float)ty * 0.625f, 2.5f, 2.5f,
                             FC_RGB(132, 98, 84));
            }
        }
    }
    for (i = 0; i < FC_MAX_VEHICLES; ++i) {
        if (game->vehicles[i].active) {
            fc_draw_rect(list, ox + game->vehicles[i].x * inv - 1.0f,
                         oy + game->vehicles[i].y * inv - 1.0f, 2.0f, 2.0f,
                         FC_RGB(90, 160, 240));
        }
    }
    for (i = 0; i < FC_MAX_NPCS; ++i) {
        const FcNpc *n = &game->npcs[i];
        if (n->active && n->hostile) {
            fc_draw_rect(list, ox + n->x * inv - 1.0f, oy + n->y * inv - 1.0f,
                         2.0f, 2.0f, FC_RGB(230, 64, 56));
        }
    }
    if (((int)(game->elapsed_time * 4.0f) & 1) == 0 || game->paused) {
        fc_draw_rect(list, ox + game->player.x * inv - 1.5f,
                     oy + game->player.y * inv - 1.5f, 3.0f, 3.0f,
                     FC_RGB(255, 244, 120));
    }
}

static void draw_pause(FcDrawList *list)
{
    static const char *kLines[] = {
        "CIRCLE  FIRE", "L R  WEAPON", "TRIANGLE  CAR IN OUT",
        "X  GAS   SQUARE  BRAKE"
    };
    int i;

    fc_draw_rect(list, 0.0f, 0.0f, 480.0f, 272.0f, FC_RGBA(8, 6, 10, 170));
    fc_draw_text(list, (480.0f - fc_draw_text_width(6.0f, "PAUSED")) * 0.5f,
                 58.0f, 6.0f, FC_RGB(250, 244, 230), "PAUSED");
    for (i = 0; i < 4; ++i) {
        fc_draw_text(list, (480.0f - fc_draw_text_width(2.0f, kLines[i])) * 0.5f,
                     130.0f + (float)i * 16.0f, 2.0f, FC_RGB(200, 196, 190),
                     kLines[i]);
    }
    fc_draw_text(list, (480.0f - fc_draw_text_width(3.0f, "START RESUME")) * 0.5f,
                 214.0f, 3.0f, FC_RGB(246, 154, 50), "START RESUME");
}

void fc_draw_hud(FcDrawList *list, const FcGame *game)
{
    const float ratio = (float)game->player.health / (float)FC_PLAYER_MAX_HEALTH;
    const float fill = ratio < 0.0f ? 0.0f : (ratio > 1.0f ? 1.0f : ratio);
    unsigned int bar;

    /* damage flash */
    if (game->player.hit_timer > 0.0f) {
        const float k = game->player.hit_timer / 0.24f;
        fc_draw_rect(list, 0.0f, 0.0f, 480.0f, 272.0f,
                     FC_RGBA(220, 30, 30, (unsigned int)(64.0f * (k > 1.0f ? 1.0f : k))));
    }

    /* health */
    bar = fill > 0.5f ? FC_RGB(84, 204, 96)
                      : (fill > 0.25f ? FC_RGB(238, 198, 62)
                                      : FC_RGB(226, 66, 58));
    fc_draw_rect(list, 6.0f, 6.0f, 112.0f, 16.0f, FC_RGBA(0, 0, 0, 150));
    fc_draw_text(list, 10.0f, 9.0f, 2.0f, FC_RGB(250, 244, 230), "HP");
    fc_draw_rect(list, 32.0f, 9.0f, 82.0f, 10.0f, FC_RGB(52, 26, 28));
    fc_draw_rect(list, 33.0f, 10.0f, 80.0f * fill, 8.0f, bar);
    fc_draw_rect(list, 33.0f, 10.0f, 80.0f * fill, 2.0f,
                 FC_RGBA(255, 255, 255, 80));

    /* speed while driving */
    if (game->active_vehicle >= 0) {
        const FcVehicle *car = &game->vehicles[game->active_vehicle];
        float speed = fabsf(car->speed) / 250.0f;
        if (speed > 1.0f) speed = 1.0f;
        fc_draw_rect(list, 6.0f, 26.0f, 112.0f, 14.0f, FC_RGBA(0, 0, 0, 150));
        fc_draw_text(list, 10.0f, 28.0f, 2.0f, FC_RGB(250, 244, 230), "SPD");
        fc_draw_rect(list, 42.0f, 29.0f, 72.0f, 8.0f, FC_RGB(40, 36, 32));
        fc_draw_rect(list, 43.0f, 30.0f, 70.0f * speed, 6.0f,
                     FC_RGB(246, 154, 50));
    }

    draw_labelled_number(list, 474.0f, 8.0f, 2.0f, "KO", game->defeated_npcs);
    draw_minimap(list, game);

    /* current weapon */
    if (game->active_vehicle < 0) {
        const char *name = fc_weapon_name(game->weapon);
        fc_draw_rect(list, 6.0f, 258.0f - 2.0f, fc_draw_text_width(2.0f, name) + 8.0f,
                     14.0f, FC_RGBA(0, 0, 0, 150));
        fc_draw_text(list, 10.0f, 258.0f, 2.0f, FC_RGB(250, 244, 230), name);
    }

    if (game->paused && game->player.health > 0) draw_pause(list);

    /* defeated */
    if (game->player.health <= 0) {
        fc_draw_rect(list, 0.0f, 0.0f, 480.0f, 272.0f, FC_RGBA(8, 6, 10, 176));
        fc_draw_text(list, (480.0f - fc_draw_text_width(7.0f, "DEFEATED")) * 0.5f,
                     84.0f, 7.0f, FC_RGB(226, 66, 58), "DEFEATED");
        draw_labelled_number(list, 240.0f + fc_draw_text_width(3.0f, "KO 00") * 0.5f,
                             150.0f, 3.0f, "KO", game->defeated_npcs);
        if (((int)(game->elapsed_time * 2.0f) & 1) == 0) {
            fc_draw_text(list,
                         (480.0f - fc_draw_text_width(3.0f, "PRESS START")) * 0.5f,
                         200.0f, 3.0f, FC_RGB(250, 244, 230), "PRESS START");
        }
    }
}
