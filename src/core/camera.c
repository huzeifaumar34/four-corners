#include "fc_game.h"

#include <math.h>

void fc_camera_update(FcGame *game, float dt)
{
    const float smoothing = 1.0f - expf(-7.5f * dt);

    if (game == NULL || dt <= 0.0f) return;

    game->camera.x += (game->player.x - game->camera.x) * smoothing;
    game->camera.y += (game->player.y - game->camera.y) * smoothing;
}
