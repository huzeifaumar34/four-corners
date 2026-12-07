#include "fc_game.h"

#include <math.h>

#define FC_NPC_DETECTION_RANGE  210.0f
#define FC_NPC_LOSE_RANGE       285.0f
#define FC_NPC_WALK_SPEED       48.0f
#define FC_NPC_CHASE_SPEED      66.0f
#define FC_NPC_ATTACK_RANGE     112.0f
#define FC_NPC_PROJECTILE_SPEED 175.0f

/* Returns 1 when the NPC made well under the intended progress (blocked). */
static int move_npc(FcGame *game, FcNpc *npc, float dx, float dy,
                    float speed, float dt)
{
    const float length = sqrtf(dx * dx + dy * dy);
    const float start_x = npc->x;
    const float start_y = npc->y;
    float next_x;
    float next_y;
    float moved_x;
    float moved_y;
    float wanted;

    if (length < 0.001f) {
        npc->vx = 0.0f;
        npc->vy = 0.0f;
        return 0;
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

    moved_x = npc->x - start_x;
    moved_y = npc->y - start_y;
    wanted = speed * dt;
    return (moved_x * moved_x + moved_y * moved_y) < (wanted * wanted * 0.25f);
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
            /* gunfire nearby makes civilians run away from the shooter */
            const float sdx = npc->x - game->shot_x;
            const float sdy = npc->y - game->shot_y;
            const float sd2 = sdx * sdx + sdy * sdy;

            if (game->shot_time < 0.3f && sd2 < 300.0f * 300.0f) {
                npc->flee_timer = 4.0f;
            }
            if (npc->flee_timer > 0.0f) {
                float fx = sdx;
                float fy = sdy;
                npc->flee_timer -= dt;
                npc->state = FC_NPC_FLEE;
                if (sd2 < 1.0f) { fx = 1.0f; fy = 0.0f; }
                if (npc->detour_timer > 0.0f) {
                    npc->detour_timer -= dt;
                    fx = cosf(npc->detour_angle);
                    fy = sinf(npc->detour_angle);
                }
                if (move_npc(game, npc, fx, fy, FC_NPC_CHASE_SPEED * 1.5f, dt)) {
                    npc->detour_angle = atan2f(fy, fx) +
                        ((npc->variant & 1) ? 1.5708f : -1.5708f);
                    npc->detour_timer = 0.5f;
                }
                continue;
            }
            npc->state = FC_NPC_PATROL;
            if (npc->patrol_timer <= 0.0f) {
                npc->facing += 1.57079632679f;
                npc->patrol_timer = 2.0f;
            }
            if (move_npc(game, npc, cosf(npc->facing), sinf(npc->facing),
                         FC_NPC_WALK_SPEED * 0.35f, dt)) {
                npc->facing += 1.57079632679f;
                npc->patrol_timer = 2.0f;
            }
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
            if (npc->detour_timer > 0.0f) {
                npc->detour_timer -= dt;
                (void)move_npc(game, npc, cosf(npc->detour_angle),
                               sinf(npc->detour_angle), FC_NPC_CHASE_SPEED, dt);
            } else if (move_npc(game, npc, dx, dy, FC_NPC_CHASE_SPEED, dt) &&
                       distance > FC_NPC_ATTACK_RANGE * 0.5f) {
                /* Walls have no pathfinding yet: sidestep to slide around them. */
                npc->detour_timer = 0.7f;
                npc->detour_angle = atan2f(dy, dx) + ((i & 1) ? 1.35f : -1.35f);
            }
            if (distance <= FC_NPC_ATTACK_RANGE && npc->attack_timer <= 0.0f) {
                npc_try_attack(game, npc);
            }
        } else {
            if (npc->patrol_timer <= 0.0f) {
                npc->facing += 1.57079632679f;
                npc->patrol_timer = 2.25f;
            }
            if (move_npc(game, npc, cosf(npc->facing), sinf(npc->facing),
                         FC_NPC_WALK_SPEED, dt)) {
                npc->facing += 1.57079632679f;
                npc->patrol_timer = 2.25f;
            }
        }
    }
}
