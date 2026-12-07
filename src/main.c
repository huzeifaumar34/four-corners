#include "fc_game.h"
#include "fc_renderer.h"

#include <pspctrl.h>
#include <pspkernel.h>
#include <psprtc.h>
#include <string.h>

PSP_MODULE_INFO("FourCorners", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

static volatile int g_running = 1;

static int exit_callback(int arg1, int arg2, void *common)
{
    (void)arg1; (void)arg2; (void)common;
    g_running = 0;
    return 0;
}

static int callback_thread(SceSize args, void *argp)
{
    int callback_id;
    (void)args; (void)argp;
    callback_id = sceKernelCreateCallback("fc_exit_callback", exit_callback, NULL);
    if (callback_id >= 0) sceKernelRegisterExitCallback(callback_id);
    sceKernelSleepThreadCB();
    return 0;
}

static void setup_callbacks(void)
{
    int thread_id = sceKernelCreateThread("fc_callback_thread",
        callback_thread, 0x11, 0xFA0, 0, NULL);
    if (thread_id >= 0) sceKernelStartThread(thread_id, 0, NULL);
}

static int g_start_pressed = 0;

static float clamp_axis(float value)
{
    if (value > 1.0f) return 1.0f;
    if (value < -1.0f) return -1.0f;
    if (value > -0.12f && value < 0.12f) return 0.0f; /* stick dead zone */
    return value;
}

/* On foot: stick/D-pad move, Circle fires. In a vehicle: stick/D-pad steer
 * (left/right only), Cross accelerates, Square brakes then reverses.
 * Triangle enters and exits in both modes. */
static FcInput read_input(unsigned int *previous_buttons, int in_vehicle)
{
    SceCtrlData pad;
    FcInput input;
    unsigned int pressed;
    memset(&input, 0, sizeof(input));
    sceCtrlReadBufferPositive(&pad, 1);
    pressed = pad.Buttons & ~(*previous_buttons);
    *previous_buttons = pad.Buttons;
    g_start_pressed = (pressed & PSP_CTRL_START) != 0;

    input.move_x = clamp_axis(((float)pad.Lx - 128.0f) / 127.0f);
    input.move_y = clamp_axis((128.0f - (float)pad.Ly) / 127.0f);
    if (pad.Buttons & PSP_CTRL_LEFT) input.move_x = -1.0f;
    if (pad.Buttons & PSP_CTRL_RIGHT) input.move_x = 1.0f;
    if (pad.Buttons & PSP_CTRL_UP) input.move_y = 1.0f;
    if (pad.Buttons & PSP_CTRL_DOWN) input.move_y = -1.0f;
    input.interact = (pressed & PSP_CTRL_TRIANGLE) != 0;
    input.pause = (pressed & PSP_CTRL_START) != 0;
    if (pressed & PSP_CTRL_LTRIGGER) input.switch_weapon = -1;
    if (pressed & PSP_CTRL_RTRIGGER) input.switch_weapon = 1;
    if (in_vehicle) {
        input.move_y = (pad.Buttons & PSP_CTRL_CROSS) ? 1.0f : 0.0f;
        input.brake = (pad.Buttons & PSP_CTRL_SQUARE) != 0;
    } else {
        input.fire = (pad.Buttons & PSP_CTRL_CIRCLE) != 0;
    }
    return input;
}

int main(void)
{
    FcGame game;
    FcInput input;
    unsigned int previous_buttons = 0;
    unsigned long long previous_tick, now_tick;
    unsigned int tick_resolution;
    float accumulator = 0.0f;

    setup_callbacks();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    fc_game_init(&game);
    if (fc_renderer_init() < 0) {
        sceKernelExitGame();
        return 1;
    }
    sceRtcGetCurrentTick(&previous_tick);
    tick_resolution = sceRtcGetTickResolution();

    while (g_running) {
        float frame_dt;
        int updates = 0;
        input = read_input(&previous_buttons, game.active_vehicle >= 0);
        if (game.player.health <= 0 && g_start_pressed) {
            fc_game_init(&game); /* restart after GAME OVER */
            accumulator = 0.0f;
        }
        sceRtcGetCurrentTick(&now_tick);
        frame_dt = (float)(now_tick - previous_tick) /
                   (float)(tick_resolution == 0 ? 1 : tick_resolution);
        previous_tick = now_tick;
        if (frame_dt < 0.0f) frame_dt = 0.0f;
        if (frame_dt > 0.25f) frame_dt = 0.25f;
        accumulator += frame_dt;

        while (accumulator >= FC_FIXED_DT && updates < 8) {
            fc_game_update(&game, &input, FC_FIXED_DT);
            input.interact = 0;
            input.pause = 0;
            input.switch_weapon = 0;
            accumulator -= FC_FIXED_DT;
            ++updates;
        }
        if (updates == 8 && accumulator >= FC_FIXED_DT) accumulator = 0.0f;
        fc_renderer_draw(&game);
    }

    fc_renderer_shutdown();
    sceKernelExitGame();
    return 0;
}
