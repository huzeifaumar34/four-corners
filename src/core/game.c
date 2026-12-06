#include "fc_game.h"

#include <string.h>

static void spawn_npc(FcNpc *npc, float x, float y, int faction, int hostile,
                      float facing)
{
    memset(npc, 0, sizeof(*npc));
    npc->x = x;
    npc->y = y;
    npc->facing = facing;
    npc->health = FC_NPC_MAX_HEALTH;
    npc->faction = faction;
    npc->state = FC_NPC_PATROL;
    npc->hostile = hostile;
    npc->active = 1;
    npc->patrol_timer = 1.5f;
    npc->attack_timer = 0.4f;
}

void fc_game_init(FcGame *game)
{
    int i;
    const float base_x = (64.0f * FC_TILE_SIZE) + 16.0f;
    const float base_y = (64.0f * FC_TILE_SIZE) + 16.0f;

    if (game == NULL) return;

    memset(game, 0, sizeof(*game));
    game->active_vehicle = -1;
    fc_world_init(game);

    game->player.x = base_x;
    game->player.y = base_y;
    game->player.health = FC_PLAYER_MAX_HEALTH;
    game->player.active = 1;
    game->camera.x = base_x;
    game->camera.y = base_y;

    game->vehicles[0].x = base_x + 92.0f;
    game->vehicles[0].y = base_y;
    game->vehicles[0].angle = 0.0f;
    game->vehicles[0].active = 1;

    spawn_npc(&game->npcs[0], base_x + 175.0f, base_y + 14.0f,
              FC_FACTION_STRAYS, 1, 3.14159265359f);
    spawn_npc(&game->npcs[1], base_x + 220.0f, base_y - 45.0f,
              FC_FACTION_STRAYS, 1, 2.4f);
    spawn_npc(&game->npcs[2], base_x - 185.0f, base_y + 35.0f,
              FC_FACTION_STRAYS, 1, 0.0f);
    spawn_npc(&game->npcs[3], base_x - 65.0f, base_y - 160.0f,
              FC_FACTION_VIPERS, 0, 1.2f);
    spawn_npc(&game->npcs[4], base_x + 75.0f, base_y + 190.0f,
              FC_FACTION_HARBOR, 0, 2.0f);

    for (i = 5; i < 8; ++i) {
        spawn_npc(&game->npcs[i],
                  base_x + (float)((i - 4) * 42),
                  base_y - 190.0f + (float)((i - 5) * 46),
                  FC_FACTION_STRAYS, 1, 0.8f);
    }
}

void fc_game_update(FcGame *game, const FcInput *input, float dt)
{
    if (game == NULL || input == NULL || dt <= 0.0f) return;

    if (dt > 0.1f) dt = 0.1f;

    game->elapsed_time += dt;
    ++game->tick_count;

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
