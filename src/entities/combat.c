#include "fc_game.h"

#include <math.h>

#define FC_PROJECTILE_RADIUS       8.0f
#define FC_ENTITY_HIT_RADIUS       17.0f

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

typedef struct WeaponDef {
    const char *name;
    float interval, speed, life, spread;
    int pellets;
} WeaponDef;

static const WeaponDef kWeapons[FC_WEAPON_COUNT] = {
    { "PISTOL",  0.24f, 365.0f, 1.25f, 0.00f, 1 },
    { "SMG",     0.09f, 400.0f, 1.00f, 0.07f, 1 },
    { "SHOTGUN", 0.72f, 330.0f, 0.42f, 0.30f, 5 }
};

const char *fc_weapon_name(int weapon)
{
    if (weapon < 0 || weapon >= FC_WEAPON_COUNT) weapon = 0;
    return kWeapons[weapon].name;
}

/* Deterministic pseudo-random in [-1, 1]. */
static float jitter(const FcGame *game, int salt)
{
    const unsigned int h = fc_hash2(game->tick_count, salt * 131 + 7);
    return ((float)(h & 0xFFFFu) / 32767.5f) - 1.0f;
}

void fc_combat_kill_npc(FcGame *game, FcNpc *npc)
{
    FcCorpse *corpse;

    if (game == NULL || npc == NULL || !npc->active) return;
    corpse = &game->corpses[game->corpse_next];
    game->corpse_next = (game->corpse_next + 1) % FC_MAX_CORPSES;
    corpse->x = npc->x;
    corpse->y = npc->y;
    corpse->facing = npc->facing;
    corpse->age = 0.0f;
    corpse->faction = npc->faction;
    corpse->variant = npc->variant;
    corpse->active = 1;
    npc->health = 0;
    npc->active = 0;
    ++game->defeated_npcs;
}

void fc_combat_try_fire(FcGame *game)
{
    const WeaponDef *weapon;
    int i;

    if (game == NULL || game->active_vehicle >= 0 || game->fire_cooldown > 0.0f) {
        return;
    }

    weapon = &kWeapons[game->weapon < 0 || game->weapon >= FC_WEAPON_COUNT
                           ? 0 : game->weapon];
    for (i = 0; i < weapon->pellets; ++i) {
        const float angle = game->player.facing +
                            jitter(game, i + 1) * weapon->spread;
        const float dx = cosf(angle);
        const float dy = sinf(angle);

        fc_projectile_spawn(game, 0, game->player.x + dx * 16.0f,
                            game->player.y + dy * 16.0f,
                            dx * weapon->speed, dy * weapon->speed,
                            weapon->life);
    }
    game->fire_cooldown = weapon->interval;
    game->shot_x = game->player.x;
    game->shot_y = game->player.y;
    game->shot_time = 0.0f;
}

void fc_combat_update(FcGame *game, float dt)
{
    int i;

    if (game == NULL || dt <= 0.0f) return;

    if (game->shot_time < 100.0f) game->shot_time += dt;
    for (i = 0; i < FC_MAX_CORPSES; ++i) {
        if (game->corpses[i].active) {
            game->corpses[i].age += dt;
            if (game->corpses[i].age > FC_CORPSE_LIFE) {
                game->corpses[i].active = 0;
            }
        }
    }
    if (game->fire_cooldown > 0.0f) {
        game->fire_cooldown -= dt;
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
                    if (npc->health <= 0) fc_combat_kill_npc(game, npc);
                    break;
                }
            }
        } else if (projectile->owner == 1 &&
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
