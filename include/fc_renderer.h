#ifndef FC_RENDERER_H
#define FC_RENDERER_H

#include "fc_game.h"

int fc_renderer_init(void);
void fc_renderer_draw(const FcGame *game);
void fc_renderer_shutdown(void);

#endif
