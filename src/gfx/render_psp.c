#include "fc_renderer.h"

#include "fc_draw.h"

#include <pspdisplay.h>
#include <pspgu.h>
#include <pspkernel.h>
#include <psputils.h>

#define FC_GU_LIST_BYTES (64 * 1024)

static unsigned int __attribute__((aligned(16))) g_list[FC_GU_LIST_BYTES / 4];
static FcVertex __attribute__((aligned(16))) g_vertices[FC_DRAW_MAX_VERTICES];

int fc_renderer_init(void)
{
    sceGuInit();
    sceGuStart(GU_DIRECT, g_list);
    sceGuDrawBuffer(GU_PSM_8888, (void *)0, 512);
    sceGuDispBuffer(FC_SCREEN_WIDTH, FC_SCREEN_HEIGHT, (void *)0x88000, 512);
    sceGuDepthBuffer((void *)0x110000, 512);
    sceGuOffset(2048 - (FC_SCREEN_WIDTH / 2), 2048 - (FC_SCREEN_HEIGHT / 2));
    sceGuViewport(2048, 2048, FC_SCREEN_WIDTH, FC_SCREEN_HEIGHT);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, FC_SCREEN_WIDTH, FC_SCREEN_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_CULL_FACE);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuShadeModel(GU_SMOOTH);
    sceGuClearColor(FC_DRAW_CLEAR_COLOR);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
    return 0;
}

void fc_renderer_draw(const FcGame *game)
{
    FcDrawList list;

    if (game == NULL) return;

    list.vertices = g_vertices;
    list.count = 0;
    list.capacity = FC_DRAW_MAX_VERTICES;
    list.overflow = 0;

    /* The whole frame is one triangle list in painter's order. */
    fc_draw_build(game, &list);
    sceKernelDcacheWritebackRange(g_vertices,
                                  (unsigned int)list.count * sizeof(FcVertex));

    sceGuStart(GU_DIRECT, g_list);
    sceGuClearColor(FC_DRAW_CLEAR_COLOR);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
    if (list.count > 0) {
        sceGuDrawArray(GU_TRIANGLES,
                       GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
                       list.count, NULL, g_vertices);
    }
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

void fc_renderer_shutdown(void)
{
    sceGuDisplay(GU_FALSE);
    sceGuTerm();
}
