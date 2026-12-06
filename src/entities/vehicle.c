#include "fc_game.h"

#include <math.h>

#define FC_VEHICLE_ACCELERATION  190.0f
#define FC_VEHICLE_MAX_SPEED     250.0f
#define FC_VEHICLE_REVERSE_SPEED 105.0f
#define FC_VEHICLE_COLLIDER      13.0f
#define FC_VEHICLE_ROADKILL_SPEED 70.0f

static float clampf(float value, float minimum, float maximum)
{
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

static float approach_zero(float value, float amount)
{
    if (value > amount) return value - amount;
    if (value < -amount) return value + amount;
    return 0.0f;
}

void fc_vehicle_update(FcGame *game, const FcInput *input, float dt)
{
    FcVehicle *car;
    float throttle;
    float steering;
    float next_x;
    float next_y;
    float turn_scale;

    if (game == NULL || input == NULL || game->active_vehicle < 0 ||
        game->active_vehicle >= FC_MAX_VEHICLES||dt <= 0.0f) {
        return;
    }

    car = &game->vehicles[game->active_vehicle];
    if (!car->active) {
        game->active_vehicle = -1;
        return;
    }

    throttle = clampf(input->move_y, -1.0f, 1.0f);
    steering = clampf(input->move_x, -1.0f, 1.0f);

    car->speed += throttle * FC_VEHICLE_ACCELERATION * dt;
    if (input->brake) {
        if (car->speed > 4.0f) {
            car->speed = approach_zero(car->speed, 420.0f * dt);
        } else {
            /* Brake held at a standstill: reverse. */
            car->speed -= FC_VEHICLE_ACCELERATION * 0.7f * dt;
        }
    } else if (fabs(throttle) < 0.05f) {
        car->speed = approach_zero(car->speed, 24.0f * dt);
    }

    car->speed = clampf(car->speed, -FC_VEHICLE_REVERSE_SPEED,
                        FC_VEHICLE_MAX_SPEED);

    turn_scale = 0.22f + (fabs(car->speed) / FC_VEHICLE_MAX_SPEED) * 1.65f;
    if (car->speed < -1.0f) turn_scale = -turn_scale;
    car->steering = steering;
    car->angle += steering * turn_scale * dt;

    next_x = car->x + cosf(car->angle) * car->speed * dt;
    next_y = car->y + sinf(car->angle) * car->speed * dt;

    if (!fc_world_is_solid(game, next_x, car->y, FC_VEHICLE_COLLIDER)) {
        car->x = next_x;
    } else {
        car->speed *= -0.22f;
    }
    if (!fc_world_is_solid(game, car->x, next_y, FC_VEHICLE_COLLIDER)) {
        car->y = next_y;
    } else {
        car->speed *= -0.22f;
    }

    /* Running over hostile gang members at speed takes them out. */
    if (fabsf(car->speed) > FC_VEHICLE_ROADKILL_SPEED) {
        int i;
        for (i = 0; i < FC_MAX_NPCS; ++i) {
            FcNpc *npc = &game->npcs[i];
            const float dx = npc->x - car->x;
            const float dy = npc->y - car->y;

            if (!npc->active || !npc->hostile || npc->health <= 0) continue;
            if (dx * dx + dy * dy <= 24.0f * 24.0f) {
                npc->health = 0;
                npc->active = 0;
                ++game->defeated_npcs;
                car->speed *= 0.9f;
            }
        }
    }

    game->player.x = car->x;
    game->player.y = car->y;
    game->player.facing = car->angle;
    game->player.vx = cosf(car->angle) * car->speed;
    game->player.vy = sinf(car->angle) * car->speed;
}
