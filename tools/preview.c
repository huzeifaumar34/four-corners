/* Host-side preview: software-rasterises the exact triangle list that the PSP
 * renderer submits and writes PPM images. Convert with tools/ppm2png.py.
 *
 *   make preview            -> build/preview_0.ppm ... preview_4.ppm
 */
#include "fc_draw.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCREEN_W 480
#define SCREEN_H 272

static FcVertex g_vertices[FC_DRAW_MAX_VERTICES];
static float *g_pixels;
static int g_scale = 2;

static void clear_pixels(unsigned int color)
{
    int i;
    const int count = SCREEN_W * g_scale * SCREEN_H * g_scale;
    for (i = 0; i < count; ++i) {
        g_pixels[i * 3 + 0] = (float)(color & 255u);
        g_pixels[i * 3 + 1] = (float)((color >> 8) & 255u);
        g_pixels[i * 3 + 2] = (float)((color >> 16) & 255u);
    }
}

static double edge(double ax, double ay, double bx, double by, double px,
                   double py)
{
    return (bx - ax) * (py - ay) - (by - ay) * (px - ax);
}

static void raster_triangle(const FcVertex *a, const FcVertex *b,
                            const FcVertex *c)
{
    const double s = (double)g_scale;
    const double ax = a->x * s, ay = a->y * s;
    const double bx = b->x * s, by = b->y * s;
    const double cx = c->x * s, cy = c->y * s;
    const double area = edge(ax, ay, bx, by, cx, cy);
    const int width = SCREEN_W * g_scale;
    const int height = SCREEN_H * g_scale;
    int min_x = (int)floor(fmin(ax, fmin(bx, cx)));
    int max_x = (int)ceil(fmax(ax, fmax(bx, cx)));
    int min_y = (int)floor(fmin(ay, fmin(by, cy)));
    int max_y = (int)ceil(fmax(ay, fmax(by, cy)));
    const float alpha = (float)(a->color >> 24) / 255.0f;
    const float r = (float)(a->color & 255u);
    const float g = (float)((a->color >> 8) & 255u);
    const float bl = (float)((a->color >> 16) & 255u);
    int x;
    int y;

    if (fabs(area) < 1e-9) return;
    if (min_x < 0) min_x = 0;
    if (min_y < 0) min_y = 0;
    if (max_x > width - 1) max_x = width - 1;
    if (max_y > height - 1) max_y = height - 1;

    for (y = min_y; y <= max_y; ++y) {
        for (x = min_x; x <= max_x; ++x) {
            const double px = (double)x + 0.5;
            const double py = (double)y + 0.5;
            double w0 = edge(bx, by, cx, cy, px, py) / area;
            double w1 = edge(cx, cy, ax, ay, px, py) / area;
            double w2 = edge(ax, ay, bx, by, px, py) / area;

            if (w0 >= 0.0 && w1 >= 0.0 && w2 >= 0.0) {
                float *dst = &g_pixels[((size_t)y * (size_t)width + (size_t)x) * 3u];
                dst[0] = dst[0] * (1.0f - alpha) + r * alpha;
                dst[1] = dst[1] * (1.0f - alpha) + g * alpha;
                dst[2] = dst[2] * (1.0f - alpha) + bl * alpha;
            }
        }
    }
}

static int write_ppm(const char *path)
{
    const int width = SCREEN_W * g_scale;
    const int height = SCREEN_H * g_scale;
    FILE *f = fopen(path, "wb");
    int i;

    if (f == NULL) return 0;
    fprintf(f, "P6\n%d %d\n255\n", width, height);
    for (i = 0; i < width * height * 3; ++i) {
        float v = g_pixels[i];
        if (v < 0.0f) v = 0.0f;
        if (v > 255.0f) v = 255.0f;
        fputc((int)(v + 0.5f), f);
    }
    fclose(f);
    return 1;
}

static int render(const FcGame *game, const char *path, int *vertex_count)
{
    FcDrawList list;
    int i;

    list.vertices = g_vertices;
    list.capacity = FC_DRAW_MAX_VERTICES;
    list.count = 0;
    list.overflow = 0;
    fc_draw_build(game, &list);
    *vertex_count = list.count;

    clear_pixels(FC_DRAW_CLEAR_COLOR);
    for (i = 0; i + 2 < list.count; i += 3) {
        raster_triangle(&g_vertices[i], &g_vertices[i + 1], &g_vertices[i + 2]);
    }
    return write_ppm(path);
}

static void step(FcGame *game, FcInput input, int frames)
{
    int i;
    for (i = 0; i < frames; ++i) {
        fc_game_update(game, &input, FC_FIXED_DT);
        input.interact = 0;
    }
}

int main(int argc, char **argv)
{
    const char *prefix = argc > 1 ? argv[1] : "preview";
    FcGame game;
    FcInput input;
    char path[256];
    int count;

    if (argc > 2) g_scale = atoi(argv[2]);
    if (g_scale < 1) g_scale = 1;
    g_pixels = (float *)malloc((size_t)SCREEN_W * (size_t)g_scale *
                               (size_t)SCREEN_H * (size_t)g_scale * 3u *
                               sizeof(float));
    if (g_pixels == NULL) return 1;

    /* 0: spawn, idle */
    fc_game_init(&game);
    memset(&input, 0, sizeof(input));
    step(&game, input, 10);
    snprintf(path, sizeof(path), "%s_0.ppm", prefix);
    render(&game, path, &count);
    printf("%s: %d vertices\n", path, count);

    /* 1: running up-right while firing */
    fc_game_init(&game);
    memset(&input, 0, sizeof(input));
    input.move_x = 1.0f;
    input.fire = 1;
    step(&game, input, 22);
    snprintf(path, sizeof(path), "%s_1.ppm", prefix);
    render(&game, path, &count);
    printf("%s: %d vertices\n", path, count);

    /* 2: driving */
    fc_game_init(&game);
    memset(&input, 0, sizeof(input));
    input.interact = 1;
    step(&game, input, 1);
    input.interact = 0;
    input.move_y = 1.0f;
    input.move_x = 0.25f;
    step(&game, input, 40);
    snprintf(path, sizeof(path), "%s_2.ppm", prefix);
    render(&game, path, &count);
    printf("%s: %d vertices\n", path, count);

    /* 3: gang fight at the intersection */
    fc_game_init(&game);
    game.player.x = 72.0f * FC_TILE_SIZE - 90.0f;
    game.player.y = 70.0f * FC_TILE_SIZE;
    game.camera.x = game.player.x;
    game.camera.y = game.player.y;
    game.npcs[0].x = game.player.x + 110.0f;
    game.npcs[0].y = game.player.y - 20.0f;
    game.npcs[1].x = game.player.x + 150.0f;
    game.npcs[1].y = game.player.y + 40.0f;
    game.npcs[2].x = game.player.x + 60.0f;
    game.npcs[2].y = game.player.y - 90.0f;
    game.npcs[0].health = 2;
    memset(&input, 0, sizeof(input));
    input.fire = 1;
    step(&game, input, 14);
    snprintf(path, sizeof(path), "%s_3.ppm", prefix);
    render(&game, path, &count);
    printf("%s: %d vertices\n", path, count);

    /* 5: paused with a fresh corpse and a fleeing civilian */
    fc_game_init(&game);
    game.player.x = 72.0f * FC_TILE_SIZE - 90.0f;
    game.player.y = 70.0f * FC_TILE_SIZE;
    game.camera.x = game.player.x;
    game.camera.y = game.player.y;
    game.weapon = 1;
    game.npcs[0].x = game.player.x + 80.0f;
    game.npcs[0].y = game.player.y - 10.0f;
    fc_combat_kill_npc(&game, &game.npcs[0]);
    game.npcs[7].x = game.player.x - 70.0f;
    game.npcs[7].y = game.player.y + 30.0f;
    game.shot_x = game.player.x;
    game.shot_y = game.player.y;
    game.shot_time = 0.1f;
    memset(&input, 0, sizeof(input));
    step(&game, input, 6);
    snprintf(path, sizeof(path), "%s_5.ppm", prefix);
    render(&game, path, &count);
    printf("%s: %d vertices\n", path, count);
    game.paused = 1;
    snprintf(path, sizeof(path), "%s_6.ppm", prefix);
    render(&game, path, &count);
    game.paused = 0;

    /* 4: game over */
    game.player.health = 0;
    step(&game, input, 2);
    snprintf(path, sizeof(path), "%s_4.ppm", prefix);
    render(&game, path, &count);
    printf("%s: %d vertices\n", path, count);

    free(g_pixels);
    return 0;
}
