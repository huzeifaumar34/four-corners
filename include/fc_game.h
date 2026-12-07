#ifndef FC_GAME_H
#define FC_GAME_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FC_SCREEN_WIDTH 480
#define FC_SCREEN_HEIGHT 272
#define FC_TILE_SIZE 32
#define FC_WORLD_WIDTH 128
#define FC_WORLD_HEIGHT 128
#define FC_MAX_NPCS 24
#define FC_MAX_VEHICLES 12
#define FC_MAX_PROJECTILES 48
#define FC_FIXED_DT (1.0f / 60.0f)
#define FC_PLAYER_MAX_HEALTH 100
#define FC_NPC_MAX_HEALTH 3
#define FC_MAX_CORPSES 16
#define FC_WEAPON_COUNT 3
#define FC_CORPSE_LIFE 14.0f

typedef enum FcTileType {
    FC_TILE_GRASS = 0, FC_TILE_ROAD, FC_TILE_SIDEWALK,
    FC_TILE_BUILDING, FC_TILE_PLAZA, FC_TILE_TREE
} FcTileType;

typedef enum FcNpcState {
    FC_NPC_INACTIVE = 0, FC_NPC_PATROL, FC_NPC_CHASE, FC_NPC_FLEE
} FcNpcState;

typedef enum FcFaction {
    FC_FACTION_STRAYS = 0, FC_FACTION_VIPERS, FC_FACTION_HARBOR,
    FC_FACTION_WHITE_SHADOW, FC_FACTION_PLAYER
} FcFaction;

typedef struct FcInput {
    float move_x, move_y;
    int fire;
    int interact;
    int brake;
    int pause;          /* edge: toggle pause */
    int switch_weapon;  /* edge: -1 previous, +1 next */
} FcInput;

typedef struct FcPlayer {
    float x, y, vx, vy, facing, hit_timer;
    int health, active;
} FcPlayer;

typedef struct FcVehicle {
    float x, y, angle, speed, steering;
    int active, occupied;
} FcVehicle;

typedef struct FcNpc {
    float x, y, vx, vy, facing;
    float attack_timer, patrol_timer, hit_timer;
    float detour_timer, detour_angle, flee_timer;
    int health, faction, state, hostile, active;
    int variant;
} FcNpc;

typedef struct FcProjectile {
    float x, y, vx, vy, lifetime;
    int owner, active;
} FcProjectile;

typedef struct FcCamera { float x, y; } FcCamera;

typedef struct FcCorpse {
    float x, y, facing, age;
    int faction, variant, active;
} FcCorpse;

typedef struct FcGame {
    unsigned char tiles[FC_WORLD_HEIGHT][FC_WORLD_WIDTH];
    FcPlayer player;
    FcVehicle vehicles[FC_MAX_VEHICLES];
    FcNpc npcs[FC_MAX_NPCS];
    FcProjectile projectiles[FC_MAX_PROJECTILES];
    FcCorpse corpses[FC_MAX_CORPSES];
    FcCamera camera;
    float shot_x, shot_y, shot_time;
    int weapon, paused, corpse_next;
    float fire_cooldown, player_damage_cooldown, elapsed_time;
    int active_vehicle, defeated_npcs, tick_count;
} FcGame;

void fc_game_init(FcGame *game);
void fc_game_update(FcGame *game, const FcInput *input, float dt);
void fc_world_init(FcGame *game);
int fc_world_tile_at(const FcGame *game, int tile_x, int tile_y);
int fc_world_is_solid(const FcGame *game, float x, float y, float radius);
int fc_world_find_free(const FcGame *game, float *x, float *y, float radius);
unsigned int fc_hash2(int x, int y);
void fc_player_update(FcGame *game, const FcInput *input, float dt);
int fc_player_try_enter_vehicle(FcGame *game);
int fc_player_exit_vehicle(FcGame *game);
void fc_vehicle_update(FcGame *game, const FcInput *input, float dt);
void fc_npc_update(FcGame *game, float dt);
void fc_combat_update(FcGame *game, float dt);
void fc_combat_try_fire(FcGame *game);
void fc_combat_kill_npc(FcGame *game, FcNpc *npc);
const char *fc_weapon_name(int weapon);
void fc_projectile_spawn(FcGame *game, int owner, float x, float y,
                         float vx, float vy, float lifetime);
void fc_camera_update(FcGame *game, float dt);

#ifdef __cplusplus
}
#endif
#endif
