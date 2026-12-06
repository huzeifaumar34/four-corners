#include "fc_game.h"

#include <math.h>

#define FC_PLAYER_SPEED       118.0f
#define FC_PLAYER_COLLIDER    10.0f
#define FC_VEHICLE_USE_RANGE  132.0f

static float clamp_axis(float value)
{
    if (value > 1.0f) return 1.0f;
    if (value < -1.0f) return -1.0f;
    return value;
}

void fc_player_update(FcGame *game, const FcInput *input, float dt)
{
    float dx;
    float dy;
    float length;
    float next_x;
    float next_y;

    if (game == NULL || input == NULL || dt <= 0.0f) {
        return;
    }

    /* Stick directions are screen-aligned: the isometric view looks along
     * the world diagonal, so "up" is world (-x, -y) and "right" is (+x, -y). */
    {
        const float stick_x = clamp_axis(input->move_x);
        const float stick_y = clamp_axis(input->move_y);
        dx = (stick_x - stick_y) * 0.70710678f;
        dy = (-stick_x - stick_y) * 0.70710678f;
    }
    length = sqrtf(dx * dx + dy * dy);

    if (length > 1.0f) {
        dx /= length;
        dy /= length;
    }

    game->player.vx = dx * FC_PLAYER_SPEED;
    game->player.vy = dy * FC_PLAYER_SPEED;

    next_x = game->player.x + game->player.vx * dt;
    next_y = game->player.y + game->player.vy * dt;

    if (!fc_world_is_solid(game, next_x, game->player.y, FC_PLAYER_COLLIDER)) {
        game->player.x = next_x;
    } else {
        game->player.vx = 0.0f;
    }

    if (!fc_world_is_solid(game, game->player.x, next_y, FC_PLAYER_COLLIDER)) {
        game->player.y = next_y;
    } else {
        game->player.vy = 0.0f;
    }

    if (length > 0.05f) {
        game->player.facing = atan2f(game->player.vy, game->player.vx);
    }

    if (game->player.hit_timer > 0.0f) {
        game->player.hit_timer -= dt;
        if (game->player.hit_timer < 0.0f) game->player.hit_timer = 0.0f;
    }
}

int fc_player_try_enter_vehicle(FcGame *game)
{
    float best_distance_sq = FC_VEHICLE_USE_RANGE * FC_VEHICLE_USE_RANGE;
    int best_index = -1;
    int i;

    if (game == NULL || game->active_vehicle >= 0) {
        return 0;
    }

    for (i = 0; i < FC_MAX_VEHICLES; ++i) {
        const FcVehicle *car = &game->vehicles[i];
        float dx;
        float dy;
        float distance_sq;

        if (!car->active || car->occupied) continue;

        dx = car->x - game->player.x;
        dy = car->y - game->player.y;
        distance_sq = dx * dx + dy * dy;

        if (distance_sq <= best_distance_sq) {
            best_distance_sq = distance_sq;
            best_index = i;
        }
    }

    if (best_index < 0) {
        return 0;
    }

    game->active_vehicle = best_index;
    game->vehicles[best_index].occupied = 1;
    game->player.x = game->vehicles[best_index].x;
    game->player.y = game->vehicles[best_index].y;
    game->player.vx = 0.0f;
    game->player.vy = 0.0f;
    return 1;
}

int fc_player_exit_vehicle(FcGame *game)
{
    FcVehicle *car;
    float side_x;
    float side_y;
    float exit_x;
    float exit_y;

    if (game == NULL || game->active_vehicle < 0 ||
        game->active_vehicle >= FC_MAX_VEHICLES) {
        return 0;
    }

    car = &game->vehicles[game->active_vehicle];
    side_x = cosf(car->angle + 1.57079632679f);
    side_y = sinf(car->angle + 1.57079632679f);
    exit_x = car->x - cosf(car->angle) * 28.0f;
    exit_y = car->y - sinf(car->angle) * 28.0f;

    if (fc_world_is_solid(game, exit_x, exit_y, FC_PLAYER_COLLIDER)) {
        exit_x = car->x + side_x * 30.0f;
        exit_y = car->y + side_y * 30.0f;
    }
    if (fc_world_is_solid(game, exit_x, exit_y, FC_PLAYER_COLLIDER)) {
        exit_x = car->x - side_x * 30.0f;
        exit_y = car->y - side_y * 30.0f;
    }
    if (fc_world_is_solid(game, exit_x, exit_y, FC_PLAYER_COLLIDER)) {
        return 0;
    }

    game->player.x = exit_x;
    game->player.y = exit_y;
    game->player.facing = car->angle;
    car->occupied = 0;
    game->active_vehicle = -1;
    return 1;
}
