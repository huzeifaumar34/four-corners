#include "fc_game.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void run_frames(FcGame *game, FcInput input, int frames)
{
    int i;
    for (i = 0; i < frames; ++i) {
        input.interact = (i == 0) ? input.interact : 0;
        fc_game_update(game, &input, FC_FIXED_DT);
    }
}

static void test_world_and_player(void)
{
    FcGame game;
    FcInput input;
    const float start_x = (64.0f * FC_TILE_SIZE) + 16.0f;

    fc_game_init(&game);
    assert(fc_world_tile_at(&game, 0, 0) == FC_TILE_BUILDING);
    assert(fc_world_tile_at(&game, FC_WORLD_WIDTH, 64) == FC_TILE_BUILDING);
    assert(fc_world_tile_at(&game, 67, 67) == FC_TILE_BUILDING);
    assert(fc_world_is_solid(&game, (67.5f * FC_TILE_SIZE),
                             (67.5f * FC_TILE_SIZE), 8.0f));
    assert(!fc_world_is_solid(&game, game.player.x, game.player.y, 8.0f));

    memset(&input, 0, sizeof(input));
    input.move_x = 1.0f;
    run_frames(&game, input, 60);
    assert(game.player.x > start_x + 80.0f);
    assert(fabsf(game.camera.x - game.player.x) < 35.0f);
}

static void test_vehicle_system(void)
{
    FcGame game;
    FcInput input;

    fc_game_init(&game);
    memset(&input, 0, sizeof(input));
    input.interact = 1;
    fc_game_update(&game, &input, FC_FIXED_DT);
    assert(game.active_vehicle == 0);
    assert(game.vehicles[0].occupied == 1);

    input.interact = 0;
    input.move_y = 1.0f;
    run_frames(&game, input, 45);
    assert(game.vehicles[0].speed > 80.0f);
    assert(fabsf(game.player.x - game.vehicles[0].x) < 0.01f);

    memset(&input, 0, sizeof(input));
    input.brake = 1;
    run_frames(&game, input, 12);
    assert(game.vehicles[0].speed < 100.0f);

    memset(&input, 0, sizeof(input));
    input.move_y = -1.0f;
    run_frames(&game, input, 30);
    assert(game.vehicles[0].speed < 0.0f);

    memset(&input, 0, sizeof(input));
    input.interact = 1;
    fc_game_update(&game, &input, FC_FIXED_DT);
    assert(game.active_vehicle == -1);
    assert(game.vehicles[0].occupied == 0);
}

static void test_npc_ai(void)
{
    FcGame game;
    FcNpc *npc;
    float initial_x;

    fc_game_init(&game);
    initial_x = game.player.x;
    npc = &game.npcs[0];
    npc->x = game.player.x + 100.0f;
    npc->y = game.player.y;
    npc->attack_timer = 10.0f;
    run_frames(&game, (FcInput){0}, 60);

    assert(npc->state == FC_NPC_CHASE);
    assert(npc->x < initial_x + 100.0f);
}

static void test_projectile_combat(void)
{
    FcGame game;
    FcInput input;
    int i;

    fc_game_init(&game);
    game.npcs[0].x = game.player.x + 72.0f;
    game.npcs[0].y = game.player.y;
    game.npcs[0].health = 1;
    game.npcs[0].attack_timer = 10.0f;
    game.player.facing = 0.0f;

    memset(&input, 0, sizeof(input));
    input.fire = 1;
    fc_game_update(&game, &input, FC_FIXED_DT);
    input.fire = 0;
    for (i = 0; i < 20; ++i) {
        fc_game_update(&game, &input, FC_FIXED_DT);
    }

    assert(game.defeated_npcs >= 1);
    assert(game.npcs[0].active == 0);
}

int main(void)
{
    test_world_and_player();
    test_vehicle_system();
    test_npc_ai();
    test_projectile_combat();
    puts("Four Corners host tests: 4/4 passed");
    return 0;
}
