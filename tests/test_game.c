#include "fc_draw.h"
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
    run_frames(&game, input, 30);
    assert(game.player.x > start_x + 35.0f);
    assert(fabsf(game.camera.x - game.player.x) < 35.0f);
}

/* The camera looks along the world diagonal, so stick directions must be
 * screen-aligned: up moves the sprite up the screen, right moves it right. */
static void test_controls_are_screen_aligned(void)
{
    FcGame game;
    FcInput input;
    float x0;
    float y0;
    float screen_dx;
    float screen_dy;

    fc_game_init(&game);
    x0 = game.player.x;
    y0 = game.player.y;
    memset(&input, 0, sizeof(input));
    input.move_y = 1.0f; /* stick up */
    run_frames(&game, input, 30);
    screen_dx = (game.player.x - x0) - (game.player.y - y0);
    screen_dy = (game.player.x - x0) + (game.player.y - y0);
    assert(fabsf(screen_dx) < 1.0f);
    assert(screen_dy < -30.0f);

    fc_game_init(&game);
    x0 = game.player.x;
    y0 = game.player.y;
    memset(&input, 0, sizeof(input));
    input.move_x = 1.0f; /* stick right */
    run_frames(&game, input, 30);
    screen_dx = (game.player.x - x0) - (game.player.y - y0);
    screen_dy = (game.player.x - x0) + (game.player.y - y0);
    assert(screen_dx > 50.0f);
    assert(fabsf(screen_dy) < 1.0f);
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

    /* Holding brake (Square): stops first, then keeps going in reverse. */
    game.vehicles[0].speed = 60.0f;
    memset(&input, 0, sizeof(input));
    input.brake = 1;
    run_frames(&game, input, 10);
    assert(game.vehicles[0].speed < 60.0f);
    run_frames(&game, input, 60);
    assert(game.vehicles[0].speed < -20.0f);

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

/* Regression: some NPCs used to spawn inside buildings and stay stuck. */
static void test_spawns_are_free(void)
{
    FcGame game;
    int i;
    int tree_tiles = 0;
    int x;
    int y;

    fc_game_init(&game);
    for (i = 0; i < FC_MAX_NPCS; ++i) {
        if (game.npcs[i].active) {
            assert(!fc_world_is_solid(&game, game.npcs[i].x, game.npcs[i].y,
                                      9.0f));
        }
    }
    for (i = 0; i < FC_MAX_VEHICLES; ++i) {
        if (game.vehicles[i].active) {
            assert(!fc_world_is_solid(&game, game.vehicles[i].x,
                                      game.vehicles[i].y, 13.0f));
        }
    }

    for (y = 0; y < FC_WORLD_HEIGHT; ++y) {
        for (x = 0; x < FC_WORLD_WIDTH; ++x) {
            if (fc_world_tile_at(&game, x, y) == FC_TILE_TREE) {
                ++tree_tiles;
                assert(fc_world_is_solid(&game, ((float)x + 0.5f) * FC_TILE_SIZE,
                                         ((float)y + 0.5f) * FC_TILE_SIZE,
                                         4.0f));
                assert(x < 59 || x > 69 || y < 59 || y > 69);
            }
        }
    }
    assert(tree_tiles > 50);
}

static void test_hostile_npcs_hit_player_in_vehicle(void)
{
    FcGame game;
    FcInput input;
    const int before_health = FC_PLAYER_MAX_HEALTH;

    fc_game_init(&game);
    memset(&input, 0, sizeof(input));
    input.interact = 1;
    fc_game_update(&game, &input, FC_FIXED_DT);
    assert(game.active_vehicle == 0);

    game.projectiles[0].active = 1;
    game.projectiles[0].owner = 1;
    game.projectiles[0].x = game.player.x;
    game.projectiles[0].y = game.player.y;
    game.projectiles[0].vx = 10.0f;
    game.projectiles[0].vy = 0.0f;
    game.projectiles[0].lifetime = 1.0f;

    memset(&input, 0, sizeof(input));
    run_frames(&game, input, 3);
    assert(game.player.health < before_health);
}

static void test_roadkill(void)
{
    FcGame game;
    FcInput input;
    FcNpc *npc;

    fc_game_init(&game);
    memset(&input, 0, sizeof(input));
    input.interact = 1;
    fc_game_update(&game, &input, FC_FIXED_DT);
    assert(game.active_vehicle == 0);

    game.vehicles[0].angle = 0.0f;
    game.vehicles[0].speed = 170.0f;
    npc = &game.npcs[0];
    npc->x = game.vehicles[0].x + 40.0f;
    npc->y = game.vehicles[0].y;
    npc->attack_timer = 10.0f;

    memset(&input, 0, sizeof(input));
    input.move_y = 1.0f;
    run_frames(&game, input, 20);
    assert(npc->active == 0);
    assert(game.defeated_npcs >= 1);
}

static void test_game_over_freezes_world(void)
{
    FcGame game;
    float npc_x;
    float time_before;

    fc_game_init(&game);
    game.player.health = 0;
    npc_x = game.npcs[0].x;
    time_before = game.elapsed_time;
    run_frames(&game, (FcInput){0}, 30);
    assert(game.npcs[0].x == npc_x);
    assert(game.elapsed_time > time_before); /* HUD blink keeps running */
}

static void test_pause_weapons_corpses_flee(void)
{
    FcGame game;
    FcInput input;
    float x;
    int i;

    /* pause freezes the world and toggles back */
    fc_game_init(&game);
    memset(&input, 0, sizeof(input));
    input.pause = 1;
    fc_game_update(&game, &input, FC_FIXED_DT);
    assert(game.paused);
    input.pause = 0;
    input.move_x = 1.0f;
    x = game.player.x;
    run_frames(&game, input, 20);
    assert(game.player.x == x);
    input.pause = 1;
    fc_game_update(&game, &input, FC_FIXED_DT);
    assert(!game.paused);

    /* weapon switching cycles and shotgun fires several pellets */
    memset(&input, 0, sizeof(input));
    input.switch_weapon = 1;
    fc_game_update(&game, &input, FC_FIXED_DT);
    input.switch_weapon = 1;
    fc_game_update(&game, &input, FC_FIXED_DT);
    assert(game.weapon == 2);
    input.switch_weapon = 0;
    input.fire = 1;
    fc_game_update(&game, &input, FC_FIXED_DT);
    {
        int pellets = 0;
        for (i = 0; i < FC_MAX_PROJECTILES; ++i) pellets += game.projectiles[i].active;
        assert(pellets >= 5);
    }

    /* kills leave a corpse that eventually disappears */
    fc_game_init(&game);
    game.npcs[0].attack_timer = 10.0f;
    fc_combat_kill_npc(&game, &game.npcs[0]);
    assert(game.corpses[0].active && game.defeated_npcs == 1);
    memset(&input, 0, sizeof(input));
    run_frames(&game, input, (int)(FC_CORPSE_LIFE * 60.0f) + 30);
    assert(!game.corpses[0].active);

    /* civilians flee from gunfire */
    fc_game_init(&game);
    game.npcs[7].x = game.player.x + 60.0f;
    game.npcs[7].y = game.player.y;
    x = game.npcs[7].x;
    memset(&input, 0, sizeof(input));
    input.fire = 1;
    run_frames(&game, input, 30);
    assert(game.npcs[7].state == FC_NPC_FLEE);
    assert(game.npcs[7].x > x);
}

static FcVertex g_vertices[FC_DRAW_MAX_VERTICES];

static void check_draw_list(const FcDrawList *list, int min_vertices)
{
    int i;
    assert(!list->overflow);
    assert(list->count >= min_vertices);
    assert(list->count % 3 == 0);
    for (i = 0; i < list->count; ++i) {
        assert(isfinite(list->vertices[i].x));
        assert(isfinite(list->vertices[i].y));
    }
}

static void test_draw_list_budget(void)
{
    FcGame game;
    FcDrawList list;
    int max_count = 0;
    int tx;
    int ty;

    list.vertices = g_vertices;
    list.capacity = FC_DRAW_MAX_VERTICES;
    list.count = 0;
    list.overflow = 0;

    fc_game_init(&game);
    fc_draw_build(&game, &list);
    check_draw_list(&list, 3000);

    /* Sweep the camera over the whole map: the frame must always fit. */
    for (ty = 4; ty < FC_WORLD_HEIGHT; ty += 6) {
        for (tx = 4; tx < FC_WORLD_WIDTH; tx += 6) {
            game.camera.x = ((float)tx + 0.5f) * FC_TILE_SIZE;
            game.camera.y = ((float)ty + 0.5f) * FC_TILE_SIZE;
            game.player.x = game.camera.x;
            game.player.y = game.camera.y;
            fc_draw_build(&game, &list);
            check_draw_list(&list, 100);
            if (list.count > max_count) max_count = list.count;
        }
    }
    printf("  max vertices per frame: %d of %d\n", max_count,
           FC_DRAW_MAX_VERTICES);
    assert(max_count < (FC_DRAW_MAX_VERTICES * 3) / 4);

    fc_game_init(&game);
    game.paused = 1;
    game.corpses[0].active = 1;
    game.corpses[0].x = game.player.x + 40.0f;
    game.corpses[0].y = game.player.y;
    fc_draw_build(&game, &list);
    check_draw_list(&list, 3000);

    /* Game over screen and driving HUD also build cleanly. */
    fc_game_init(&game);
    game.player.health = 0;
    fc_draw_build(&game, &list);
    check_draw_list(&list, 3000);
    fc_game_init(&game);
    game.active_vehicle = 0;
    game.vehicles[0].occupied = 1;
    fc_draw_build(&game, &list);
    check_draw_list(&list, 3000);
}

int main(void)
{
    test_world_and_player();
    test_controls_are_screen_aligned();
    test_vehicle_system();
    test_npc_ai();
    test_projectile_combat();
    test_spawns_are_free();
    test_hostile_npcs_hit_player_in_vehicle();
    test_roadkill();
    test_pause_weapons_corpses_flee();
    test_game_over_freezes_world();
    test_draw_list_budget();
    puts("Four Corners host tests: 11/11 passed");
    return 0;
}
