#include "fc_game.h"

#include <math.h>
#include <string.h>

static int is_building_lot(int local_x, int local_y)
{
    const int x_lot = (local_x >= 2 && local_x <= 5) ||
                      (local_x >= 10 && local_x <= 13);
    const int y_lot = (local_y >= 2 && local_y <= 5) ||
                      (local_y >= 10 && local_y <= 13);
    return x_lot && y_lot;
}

void fc_world_init(FcGame *game)
{
    int x;
    int y;

    if (game == NULL) {
        return;
    }

    memset(game->tiles, FC_TILE_GRASS, sizeof(game->tiles));

    for (y = 0; y < FC_WORLD_HEIGHT; ++y) {
        for (x = 0; x < FC_WORLD_WIDTH; ++x) {
            const int lx = x & 15;
            const int ly = y & 15;
            unsigned char tile = FC_TILE_GRASS;

            if (x == 0 || y == 0 || x == FC_WORLD_WIDTH - 1 ||
                y == FC_WORLD_HEIGHT - 1) {
                tile = FC_TILE_BUILDING;
            } else if (lx == 7 || lx == 8 || ly == 7 || ly == 8) {
                tile = FC_TILE_ROAD;
            } else if (lx == 6 || lx == 9 || ly == 6 || ly == 9) {
                tile = FC_TILE_SIDEWALK;
            } else if (is_building_lot(lx, ly)) {
                tile = FC_TILE_BUILDING;
            } else if (((x / 16) + (y / 16)) % 5 == 0) {
                tile = FC_TILE_PLAZA;
            }

            game->tiles[y][x] = tile;
        }
    }
}

int fc_world_tile_at(const FcGame *game, int tile_x, int tile_y)
{
    if (game == NULL || tile_x < 0 || tile_y < 0 ||
        tile_x >= FC_WORLD_WIDTH || tile_y >= FC_WORLD_HEIGHT) {
        return FC_TILE_BUILDING;
    }

    return game->tiles[tile_y][tile_x];
}

int fc_world_is_solid(const FcGame *game, float x, float y, float radius)
{
    const float r = radius < 0.0f ? 0.0f : radius;
    const int left = (int)floorf((x - r) / (float)FC_TILE_SIZE);
    const int right = (int)floorf((x + r) / (float)FC_TILE_SIZE);
    const int top = (int)floorf((y - r) / (float)FC_TILE_SIZE);
    const int bottom = (int)floorf((y + r) / (float)FC_TILE_SIZE);
    int tx;
    int ty;

    for (ty = top; ty <= bottom; ++ty) {
        for (tx = left; tx <= right; ++tx) {
            if (fc_world_tile_at(game, tx, ty) == FC_TILE_BUILDING) {
                return 1;
            }
        }
    }

    return 0;
}
