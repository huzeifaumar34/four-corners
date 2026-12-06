#ifndef FC_DRAW_H
#define FC_DRAW_H

#include "fc_game.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The whole frame is generated as one triangle list (portable C, testable on
 * the host) and submitted to the GPU with a single draw call. Colours are
 * 0xAABBGGRR, matching the PSP GU_COLOR_8888 format. */
#define FC_DRAW_MAX_VERTICES 36000

typedef struct FcVertex {
    unsigned int color;
    float x, y, z;
} FcVertex;

typedef struct FcDrawList {
    FcVertex *vertices;
    int count;
    int capacity;
    int overflow;
    unsigned int alpha_scale; /* 0..255, applied to every emitted colour */
} FcDrawList;

void fc_draw_list_reset(FcDrawList *list);

/* Builds the complete frame: ground, sorted buildings/trees/actors, shots
 * and HUD. The background clear colour is FC_DRAW_CLEAR_COLOR. */
void fc_draw_build(const FcGame *game, FcDrawList *list);

#define FC_DRAW_CLEAR_COLOR 0xFF2A1E17u

#ifdef __cplusplus
}
#endif
#endif
