#include "fc_game.h"

#include <math.h>

#define FC_PLAYER_PROJECTILE_SPEED 365.0f
#define FC_PLAYER_PROJECTILE_LIFE  1.25f
#define FC_PROJECTILE_RADIUS       8.0f
#define FC_ENTITY_HIT_RADIUS       17.0f
#define FC_PLAYER_FIRE_INTERVAL    0.24f

void fc_projectile_spawn(FcGame *game, int owner, float x, float y,
                         float vx, float vy, float lifetime)
{
    int i;

    if (game == NULL) return;

    for (i = 0; i < FC_MAX_PROJECTILES; ++i) {
        FcProjectile *projectile = &game->projectiles[i];
        if (!projectile->active) {
            projectile->x = x;
            projectile->y = y;
            projectile->vx = vx;
            projectile->vy = vy;
            projectile->lifetime = lifetime;
            projectile->owner = owner;
            projectile->active = 1;
            return;
        }
    }
}

void fc_combat_try_fire(FcGame *game)
{
    float direction_x;
    float direction_y;

    if (game == NULL || game->active_vehicle >= 0 || game->fire_cooldown > 0.0f) {
        return;
    }

    direction_x = cosf(game->player.facing);
    direction_y = sinf(game->player.facing);

    fc_projectile_spawn(game, 0,
                        game->player.x + direction_x * 16.0f,
                        game->player.y + direction_y * 16.0f,
                        direction_x * FC_PLAYER_PROJECTILE_SPEED,
                        direction_y * FC_PLAYER_PROJECTILE_SPEED,
                        FC_PLAYER_PROJECTILE_LIFE);
    game->fire_cooldown = FC_PLAYER_FIRE_INTERVAL;
}

void fc_combat_update(FcGame *game, float dt)
{
    int i;

    if (game == NULL || dt <= 0.0f) return;

    if (game->fire_cooldown > 0.0f) {
        game->fire_coolddown -= dt;
        if (game->fire_cooldown < 0.0f) game->fire_cooldown = 0.0f;
    }
    if (game->player_damage_cooldown > 0.0f) {
        game->player_damage_cooldown -= dt;
        if (game->player_damage_cooldown < 0.0f) {
            game->player_damage_cooldown = 0.0f;
        }
    }

    for (i = 0; i < FC_MAX_PROJECTILES; ++i) {
        FcProjectile *projectile = &game->projectiles[i];
        int j;

        if (!projectile->active) continue;

        projectile->lifetime -= dt;
        if (projectile->lifetime <= 0.0f) {
            projectile->active = 0;
            continue;
        }

        projectile->x += projectile->vx * dt;
        projectile->y += projectile->vy * dt;

        if (fc_world_is_solid(game, projectile->x, projectile->y,
                            FC_PROJECTILE_RADIUS) ) {
            projectile->active = 0;
            continue;
        }

        if (projectile->owner == 0) {
            for (j = 0; j < FC_MAX_NPCS; ++j) {
                FcNpc *npc = &game->npcs[j];
                const float dx = npc->x - projectile->x;
                const float dy = npc->y - projectile->y;
                const float hit_distance = FC_ENTITY_HIT_RADIUS;

                if (!npc->active || !npc->hostile || npc->health <= 0) continue;
                if (dx * dx + dy * dy <= hit_distance * hit_distance) {
                    --npc->health;
                    npc->hit_timer = 0.18f;
                    projectile->active = 0;
                    if (npc->health <= 0) {
                        npc->active = 0;
                        ++game->defeated_npcs;
                    }
                    break;
                }
            }
        } else if (projectile->owner == 1 && game->active_vehicle < 0 &&
                   game->player_damage_cooldown <= 0.0f) {
            const float dx = game->player.x - projectile->x;
            const float dy = game->player.y - projectile->y;
            const float hit_distance = FC_ENTITY_HIT_RADIUS;

            if (dx * dx + dy * dy <= hit_distance * hit_distance) {
                if (game->player.health > 0) --game->player.health;
                game->player.hit_timer = 0.24f;
                game->player_damage_cooldown = 0.55f;
                projectile->active = 0;
            }
        }
    }
}
