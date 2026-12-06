#include "fc_game.h"

#include <math.h>

#define FC_NPC_DETECTION_RANGE  210.0f
#define FC_NPC_LOSE_RANGE       285.0f
#define FC_NPC_WALK_SPEED       48.0f
#define FC_NPC_CHASE_SPEED      66.0f
#define FC_NPC_ATTACK_RANGE     112.0f
#define FC_NPC_PROJECTILE_SPEED 175.0f

static void move_npc(FcGame *game, FcNpc *npc, float dx, float dy,
                     float speed, float dt)
{
    const float length = sqrtf(dx * dx + dy * dy);
    float next_x;
    float next_y;

    if (length < 0.001f) {
        npc->vx = 0.0f;
        npc->vy = 0.0f;
        return;
    }

    dx /= length;
    dy /= length;
    npc->vx = dx * speed;
    npc->vy = dy * speed;
    npc->facing = atan2f(dy, dx);

    next_x = npc->x + npc->vx * dt;
    next_y = npc->y + npc->vy * dt;

    if (!fc_world_is_solid(game, next_x, npc->y, 9.0f)) {
        npc->x = next_x;
    } else {
        npc->vx = 0.0f;
    }
    if (!fc_world_is_solid(game, npc->x, next_y, 9.0f)) {
        npc->y = next_y;
    } else {
        npc->vy = 0.0f;
    }
}

static void npc_try_attack(FcGame *game, FcNpc *npc)
{
    float dx = game->player.x - npc->x;
    float dy = game->player.y - npc->y;
    float length = sqrtf(dx * dx + dy * dy);

    if (length < 0.001f) return;
    dx /= length;
    dy /= length;

    fc_projectile_spawn(game, 1, npc->x, npc->y,
                        dx * FC_NPC_PROJECTILE_SPEED,
                        dy * FC_NPC_PROJECTILE_SPEED, 1.6f);
    npc->attack_timer = 1.45f;
}

void fc_npc_update(FcGame *game, float dt)
{
    int i;

    if (game == NULL || dt <= 0.0f) return;

    for (i = 0; i < FC_MAX_NPCS; ++i) {
        FcNpc *npc = &game->npcs[i];
        float dx;
        float dy;
        float distance;

        if (!npc->active || npc->health <= 0) continue;

        if (npc->attack_timer > 0.0f) npc->attack_timer -= dt;
        if (npc->patrol_timer > 0.0f) npc->patrol_timer -= dt;
        if (npc->hit_timer > 0.0f) npc->hit_timer -= dt;

        if (!npc->hostile) {
            if (npc->patrol_timer <= 0.0f) {
                npc->facing += 1.57079632679f;
                npc->patrol_timer = 2.0f;
            }
            move_npc(game, npc, cosf(npc->facing), sinf(npc->facing),
                    FC_NPC_WALK_SPEED * 0.35f, dt);
            continue;
        }

        dx = game->player.x - npc->x;
        dy = game->player.y - npc->y;
        distance = sqrtf(dx * dx + dy * dy);

        if (distance <= FC_NPC_DETECTION_RANGE) {
            npc->state = FC_NPC_CHASE;
        } else if (distance >= FC_NPC_LOSE_RANGE) {
            npc->state = FC_NPC_PATROL;
        }

        if (npc->state == FC_NPC_CHASE) {
            move_npc(game, npc, dx, dy, FC_NPC_CHASE_SPEED, dt);
            if (distance <= FC_NPC_ATTACK_RANGE && npc->attack_timer <= 0.0f &&
                game->active_vehicle < 0) {
                npc_try_attack(game, npc);
            }
        } else {
            if (npc->patrol_timer <= 0.0f) {
                npc->facing += 1.57079632679f;
                npc->patrol_timer = 2.25f;
            }
            move_npc(game, npc, cosf(npc->facing), sinf(npc->facing),
                     FC_NPC_WALK_SPEED, dt);
        }
    }
}
