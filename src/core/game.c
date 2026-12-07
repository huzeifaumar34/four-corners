#include "fc_game.h"

#include <string.h>

typedef struct SpawnDef {
    float dx, dy;
    int faction;
    int hostile;
    float facing;
} SpawnDef;

static const SpawnDef kSpawns[] = {
    {  175.0f,   14.0f, FC_FACTION_STRAYS,        1, 3.14159265f },
    {  220.0f,  -45.0f, FC_FACTION_STRAYS,        1, 2.4f },
    { -185.0f,   35.0f, FC_FACTION_STRAYS,        1, 0.0f },
    {   42.0f, -190.0f, FC_FACTION_STRAYS,        1, 0.8f },
    {   84.0f, -144.0f, FC_FACTION_STRAYS,        1, 0.8f },
    {  126.0f,  -98.0f, FC_FACTION_STRAYS,        1, 0.8f },
    {  -65.0f, -160.0f, FC_FACTION_VIPERS,        0, 1.2f },
    {   75.0f,  190.0f, FC_FACTION_HARBOR,        0, 2.0f },
    { -120.0f,  -90.0f, FC_FACTION_WHITE_SHADOW,  0, 0.5f },
    {  140.0f,  120.0f, FC_FACTION_VIPERS,        0, 3.5f },
    {  -60.0f,  150.0f, FC_FACTION_HARBOR,        0, 5.0f },
    { -200.0f,  -30.0f, FC_FACTION_VIPERS,        0, 2.8f }
};

typedef struct CarDef {
    float x, y, angle;
} CarDef;

static const CarDef kCars[] = {
    { 2156.0f, 2064.0f, 0.0f },
    { 2304.0f, 1900.0f, 1.57079633f },
    { 2090.0f, 2304.0f, 0.0f },
    { 2304.0f, 2560.0f, -1.57079633f }
};

static void spawn_npc(FcGame *game, int index, const SpawnDef *def,
                      float base_x, float base_y)
{
    FcNpc *npc = &game->npcs[index];
    float x = base_x + def->dx;
    float y = base_y + def->dy;

    (void)fc_world_find_free(game, &x, &y, 10.0f);

    memset(npc, 0, sizeof(*npc));
    npc->x = x;
    npc->y = y;
    npc->facing = def->facing;
    npc->health = FC_NPC_MAX_HEALTH;
    npc->faction = def->faction;
    npc->state = FC_NPC_PATROL;
    npc->hostile = def->hostile;
    npc->active = 1;
    npc->variant = (int)(fc_hash2(index, 17) & 0xFFu);
    npc->patrol_timer = 1.5f;
    npc->attack_timer = 0.4f;
}

void fc_game_init(FcGame *game)
{
    size_t i;
    const float base_x = (64.0f * FC_TILE_SIZE) + 16.0f;
    const float base_y = (64.0f * FC_TILE_SIZE) + 16.0f;

    if (game == NULL) return;

    memset(game, 0, sizeof(*game));
    game->active_vehicle = -1;
    game->shot_time = 999.0f;
    fc_world_init(game);

    game->player.x = base_x;
    game->player.y = base_y;
    game->player.health = FC_PLAYER_MAX_HEALTH;
    game->player.active = 1;
    game->camera.x = base_x;
    game->camera.y = base_y;

    for (i = 0; i < sizeof(kCars) / sizeof(kCars[0]); ++i) {
        FcVehicle *car = &game->vehicles[i];
        float x = kCars[i].x;
        float y = kCars[i].y;

        (void)fc_world_find_free(game, &x, &y, 14.0f);
        car->x = x;
        car->y = y;
        car->angle = kCars[i].angle;
        car->active = 1;
    }

    for (i = 0; i < sizeof(kSpawns) / sizeof(kSpawns[0]); ++i) {
        spawn_npc(game, (int)i, &kSpawns[i], base_x, base_y);
    }
}

void fc_game_update(FcGame *game, const FcInput *input, float dt)
{
    if (game == NULL || input == NULL || dt <= 0.0f) return;

    if (dt > 0.1f) dt = 0.1f;

    if (input->pause && game->player.health > 0) game->paused = !game->paused;
    if (game->paused && game->player.health > 0) return;

    game->elapsed_time += dt;
    ++game->tick_count;

    /* Defeated: the world freezes until the platform layer restarts it. */
    if (game->player.health <= 0) return;

    if (input->switch_weapon != 0 && game->active_vehicle < 0) {
        game->weapon = (game->weapon + (input->switch_weapon > 0 ? 1 : -1) +
                        FC_WEAPON_COUNT) % FC_WEAPON_COUNT;
        game->fire_cooldown = 0.0f;
    }

    if (input->interact) {
        if (game->active_vehicle >= 0) {
            (void)fc_player_exit_vehicle(game);
        } else {
            (void)fc_player_try_enter_vehicle(game);
        }
    }

    if (game->active_vehicle >= 0) {
        fc_vehicle_update(game, input, dt);
    } else {
        fc_player_update(game, input, dt);
        if (input->fire) fc_combat_try_fire(game);
    }

    fc_npc_update(game, dt);
    fc_combat_update(game, dt);
    fc_camera_update(game, dt);
}
