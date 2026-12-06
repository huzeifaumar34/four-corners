#include "fc_renderer.h"

#include <pspdisplay.h>
#include <pspgu.h>
#include <pspkernel.h>

#include <math.h>

#define FC_GU_LIST_BYTES (256 * 1024)
#define FC_PI 3.14159265358979323846f

typedef struct FcVertex {
    unsigned int color;
    float x, y, z;
} FcVertex;

static unsigned int __attribute__((aligned(16))) g_list[FC_GU_LIST_BYTES / 4];

static float screen_x(const FcGame *game, float x, float y)
{
    return 240.0f + ((x - game->camera.x) - (y - game->camera.y)) * 0.70710678f;
}

static float screen_y(const FcGame *game, float x, float y)
{
    return 136.0f + ((x - game->camera.x) + (y - game->camera.y)) * 0.35355339f;
}

static void draw_polygon(const float *xs, const float *ys, int count,
                         unsigned int color)
{
    FcVertex *v = (FcVertex *)sceGuGetMemory((unsigned int)(sizeof(FcVertex) * count));
    int i;
    if (v == NULL) return;
    for (i = 0; i < count; ++i) {
        v[i].color = color;
        v[i].x = xs[i]; v[i].y = ys[i]; v[i].z = 0.0f;
    }
    sceGuDrawArray(GU_TRIANGLE_FAN,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
        count, NULL, v);
}

static void draw_diamond(float cx, float cy, float half_w, float half_h,
                         unsigned int color)
{
    const float xs[4] = {cx, cx + half_w, cx, cx - half_w};
    const float ys[4] = {cy - half_h, cy, cy + half_h, cy};
    draw_polygon(xs, ys, 4, color);
}

static unsigned int tile_color(int tile, int x, int y)
{
    unsigned int shade = (unsigned int)((x * 17 + y * 31) & 7);
    switch (tile) {
    case FC_TILE_ROAD: return 0xFF3A3630u + shade;
    case FC_TILE_SIDEWALK: return 0xFF77776Eu + shade;
    case FC_TILE_BUILDING: return 0xFF55515Bu + shade;
    case FC_TILE_PLAZA: return 0xFF5D7655u + shade;
    default: return 0xFF386B41u + shade;
    }
}

static void draw_world(const FcGame *game)
{
    int tx, ty;
    int cx = (int)(game->player.x / FC_TILE_SIZE);
    int cy = (int)(game->player.y / FC_TILE_SIZE);

    for (ty = cy - 19; ty <= cy + 19; ++ty) {
        for (tx = cx - 19; tx <= cx + 19; ++tx) {
            int tile = fc_world_tile_at(game, tx, ty);
            float wx = ((float)tx + 0.5f) * FC_TILE_SIZE;
            float wy = ((float)ty + 0.5f) * FC_TILE_SIZE;
            float sx = screen_x(game, wx, wy);
            float sy = screen_y(game, wx, wy);
            if (sx < -24.0f || sx > 504.0f || sy < -24.0f || sy > 296.0f)
                continue;
            if (tile == FC_TILE_BUILDING) {
                draw_diamond(sx, sy + 4.0f, 22.0f, 12.0f, 0xFF27242Au);
                draw_diamond(sx, sy - 3.0f, 20.0f, 11.0f,
                             tile_color(tile, tx, ty));
            } else {
                draw_diamond(sx, sy, 22.0f, 12.0f, tile_color(tile, tx, ty));
            }
        }
    }
}

static void draw_entities(const FcGame *game)
{
    int i;
    for (i = 0; i < FC_MAX_VEHICLES; ++i) {
        const FcVehicle *car = &game->vehicles[i];
        if (car->active) {
            float sx = screen_x(game, car->x, car->y);
            float sy = screen_y(game, car->x, car->y);
            draw_diamond(sx, sy, 17.0f, 9.0f, 0xFFD84038u);
        }
    }
    for (i = 0; i < FC_MAX_NPCS; ++i) {
        const FcNpc *npc = &game->npcs[i];
        unsigned int color;
        float sx, sy;
        if (!npc->active || npc->health <= 0) continue;
        color = npc->hit_timer > 0.0f ? 0xFFFFFFFFu :
                (npc->hostile ? 0xFF4B73D9u : 0xFF58A84Bu);
        sx = screen_x(game, npc->x, npc->y);
        sy = screen_y(game, npc->x, npc->y);
        draw_diamond(sx, sy, 6.0f, 9.0f, color);
    }
    if (game->active_vehicle < 0) {
        float sx = screen_x(game, game->player.x, game->player.y);
        float sy = screen_y(game, game->player.x, game->player.y);
        unsigned int color = game->player.hit_timer > 0.0f ?
                             0xFFFFFFFFu : 0xFF3CBCE6u;
        draw_diamond(sx, sy, 6.5f, 9.0f, color);
    }
    for (i = 0; i < FC_MAX_PROJECTILES; ++i) {
        const FcProjectile *p = &game->projectiles[i];
        if (p->active) {
            unsigned int color = p->owner == 0 ? 0xFF66E8F4u : 0xFFFF9C4Au;
            draw_diamond(screen_x(game, p->x, p->y),
                         screen_y(game, p->x, p->y), 4.5f, 3.0f, color);
        }
    }
}

int fc_renderer_init(void)
{
    sceGuInit();
    sceGuStart(GU_DIRECT, g_list);
    sceGuDrawBuffer(GU_PSM_8888, (void *)0, 512);
    sceGuDispBuffer(FC_SCREEN_WIDTH, FC_SCREEN_HEIGHT, (void *)0x88000, 512);
    sceGuDepthBuffer((void *)0x110000, 512);
    sceGuOffset(2048 - (FC_SCREEN_WIDTH / 2), 2048 - (FC_SCREEN_HEIGHT / 2));
    sceGuViewport(2048, 2048, FC_SCREEN_WIDTH, FC_SCREEN_HEIGHT);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, FC_SCREEN_WIDTH, FC_SCREEN_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_CULL_FACE);
    sceGuShadeModel(GU_SMOOTH);
    sceGuClearColor(0xFF17202Au);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
    return 0;
}

void fc_renderer_draw(const FcGame *game)
{
    if (game == NULL) return;
    sceGuStart(GU_DIRECT, g_list);
    sceGuClearColor(0xFF17202Au);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
    draw_world(game);
    draw_entities(game);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

void fc_renderer_shutdown(void)
{
    sceGuDisplay(GU_FALSE);
    sceGuTerm();
}
