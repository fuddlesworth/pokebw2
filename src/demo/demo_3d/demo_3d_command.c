#include "types.h"
#include "constants/arc.h"
#include "demo/demo_3d/demo_3d_capture.h"
#include "demo/demo_3d/demo_3d_command.h"
#include "demo/demo_3d/demo_3d_command_system.h"
#include "demo/demo_3d/demo_3d_data.h"
#include "demo/demo_3d/demo_3d_engine.h"
#include "demo/demo_3d/demo_3d_graphic.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "system/game/game_version.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_brightness.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"

// The 3D demos' commands: sound effects and BGM, the screens' brightness, the lights, a message window, a picture
// faded in over the 3D, the motion blur and the camera's projection. The ROM has no name for this file, which lies
// between demo3d_data.c and demo3d_cmdsys.c; demo3d_cmd.c is a guess. A command that takes time adds a task to the
// command system's task manager

// What a sound effect's fade changes
enum {
    SE_PARAM_VOLUME,
    SE_PARAM_PAN,
    SE_PARAM_PITCH,
};

// The steps of a BGM change
enum {
    BGM_STATE_WAIT_FADE,
    BGM_STATE_CHANGE,
};

// The steps of a flash: to the peak and back
enum {
    FLASH_STATE_START_IN,
    FLASH_STATE_WAIT_IN,
    FLASH_STATE_START_OUT,
    FLASH_STATE_WAIT_OUT,
};

// The steps of a message
enum {
    MESSAGE_STATE_PRINT,
    MESSAGE_STATE_WAIT,
};

// The steps of a picture, after which its task ends
enum {
    TELOP_STATE_LOAD,
    TELOP_STATE_START_FADE_IN,
    TELOP_STATE_FADE_IN,
    TELOP_STATE_WAIT,
    TELOP_STATE_FADE_OUT,
};

#define SE_PARAM_KEEP (-1)
#define BGM_CHANNELS_ALL 0xffff
#define BRIGHTNESS_PLANES_ALL 0x3f

typedef struct {
    Demo3DCommandSystem *sys;
    // Never read or written
    u8 state;
    u8 param;
    u8 player;
    s32 frames;
    s32 start;
    s32 end;
    fx32 value;
    fx32 step;
} Demo3DSeFade;

typedef struct {
    Demo3DCommandSystem *sys;
    // Never read or written
    u32 reserved;
    u8 state;
    u8 push;
    u8 pop;
    u8 type;
    u32 bgm;
    s32 fadeOutFrames;
    s32 fadeInFrames;
} Demo3DBgmChange;

typedef struct {
    Demo3DCommandSystem *sys;
    // Never read or written
    u32 state;
    u32 screens;
    u32 planes;
    s32 frames;
    s32 start;
    s32 end;
    fx32 value;
    fx32 step;
    // Counts the fades of a flash that are running
    int *counter;
} Demo3DBrightnessFade;

typedef struct {
    Demo3DCommandSystem *sys;
    // Never read or written
    u32 reserved;
    s8 state;
    s8 start;
    s8 peak;
    s8 end;
    s32 inFrames;
    s32 outFrames;
    int fades;
    u32 screens;
    u32 planes;
} Demo3DFlash;

typedef struct {
    Demo3DCommandSystem *sys;
    u32 state;
    s32 counter;
    s32 frames;
    u32 textBank;
    u32 message;
    u32 frameChars;
    BmpWindow *window;
    PrintStream *stream;
    StringBuf *stringBuffer;
} Demo3DMessage;

typedef struct {
    Demo3DCommandSystem *sys;
    u32 state;
    s32 counter;
    s32 frames;
    u32 paletteFile;
    u32 charFile;
    u32 screenFile;
    s32 fadeInFrames;
    s32 fadeOutFrames;
    fx32 alpha;
    fx32 step;
} Demo3DTelop;

static void Demo3DCommand_SePlay(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);
static void Demo3DCommand_SeStop(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);
static void Demo3DCommand_SeVolumeFade(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);
static void Demo3DCommand_SePanFade(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);
static void Demo3DCommand_SePitchFade(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);
static void Demo3DCommand_AddSeFade(Demo3DCommandSystem *sys, u8 param, u16 se, s32 start, s32 end, s32 frames,
                                    s32 player);
static void Demo3DCommand_SeFadeTask(TCBEx *task, void *data);
static void Demo3DCommand_SetSeParam(u8 param, u8 player, s32 value);
static void Demo3DCommand_BgmPlay(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);
static void Demo3DCommand_BgmStop(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);
static void Demo3DCommand_BgmFade(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);
static void Demo3DCommand_BgmChange(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);
static void Demo3DCommand_AddBgmChange(Demo3DCommandSystem *sys, u32 bgm, s32 fadeOutFrames, s32 fadeInFrames,
                                       s32 type);
static void Demo3DCommand_BgmChangeTask(TCBEx *task, void *data);
static void Demo3DCommand_BrightnessFade(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);
static void Demo3DCommand_AddBrightnessFade(Demo3DCommandSystem *sys, u32 screens, u32 planes, s32 start, s32 end,
                                            s32 frames, int *counter);
static void Demo3DCommand_BrightnessFadeTask(TCBEx *task, void *data);
static void Demo3DCommand_Flash(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);
static void Demo3DCommand_AddFlash(Demo3DCommandSystem *sys, u8 screens, s8 start, s8 peak, s8 end, s32 inFrames,
                                   s32 outFrames);
static void Demo3DCommand_FlashTask(TCBEx *task, void *data);
static void Demo3DCommand_LightColor(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);
static void Demo3DCommand_LightVector(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);
static void Demo3DCommand_Message(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);
static void Demo3DCommand_AddMessage(Demo3DCommandSystem *sys, u32 textBank, u32 message, s32 frames, u8 x, u8 y,
                                     u8 width, u8 height);
static void Demo3DCommand_MessageTask(TCBEx *task, void *data);
static void Demo3DCommand_InitMessage(Demo3DCommandSystem *sys, Demo3DMessage *work, u32 textBank, u32 message,
                                      s32 frames, u8 x, u8 y, u8 width, u8 height);
static void Demo3DCommand_FreeMessage(Demo3DMessage *work);
static void Demo3DCommand_Telop(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);
static void Demo3DCommand_AddTelop(Demo3DCommandSystem *sys, u32 paletteFile, u32 charFile, u32 screenFile, s32 frames,
                                   s32 fadeInFrames, s32 fadeOutFrames);
static void Demo3DCommand_TelopTask(TCBEx *task, void *data);
static void Demo3DCommand_InitTelop(Demo3DCommandSystem *sys, Demo3DTelop *work, u32 paletteFile, u32 charFile,
                                    u32 screenFile, s32 frames, s32 fadeInFrames, s32 fadeOutFrames);
static void Demo3DCommand_FreeTelop(Demo3DTelop *work);
static void Demo3DCommand_CaptureStart(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);
static void Demo3DCommand_CaptureEnd(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);
static void Demo3DCommand_Camera(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params);
static s32 Demo3DCommand_ConvFrames(Demo3DCommandSystem *sys, s32 frames);

Demo3DCommandFunction gDemo3DCommandFuncs[DEMO3D_COMMAND_COUNT + 1] = {
    NULL,
    Demo3DCommand_SePlay,
    Demo3DCommand_SeStop,
    Demo3DCommand_SeVolumeFade,
    Demo3DCommand_SePanFade,
    Demo3DCommand_SePitchFade,
    Demo3DCommand_BgmPlay,
    Demo3DCommand_BgmStop,
    Demo3DCommand_BgmFade,
    Demo3DCommand_BgmChange,
    Demo3DCommand_BrightnessFade,
    Demo3DCommand_Flash,
    Demo3DCommand_LightColor,
    Demo3DCommand_LightVector,
    Demo3DCommand_Message,
    Demo3DCommand_Telop,
    Demo3DCommand_CaptureStart,
    Demo3DCommand_CaptureEnd,
    Demo3DCommand_Camera,
    NULL,
};

// Plays a sound effect: the effect, its volume, pan and pitch, and the player to play it on. -1 leaves any of the last
// four as it is
static void Demo3DCommand_SePlay(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params) {
    s32 player;

    if (params[4] != SE_PARAM_KEEP) {
        GFL_SEPlayKeepVol(params[0], params[4]);
        player = params[4];
    } else {
        GFL_SoundSEPlay(params[0]);
        player = GFL_SoundSequenceGetPlayerIndex(params[0]);
    }
    if (params[1] != SE_PARAM_KEEP) {
        GFL_SoundPlayerSetVolume(player, params[1]);
    }
    if (params[2] != SE_PARAM_KEEP) {
        GFL_SoundPlayerSetParams(player, -1, -1, params[2]);
    }
    if (params[3] != SE_PARAM_KEEP) {
        GFL_SoundPlayerSetParams(player, -1, params[3], -1);
    }
}

// Stops a sound effect, or a player
static void Demo3DCommand_SeStop(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params) {
    s32 player = params[1];

    if (player == SE_PARAM_KEEP) {
        player = GFL_SoundSequenceGetPlayerIndex(params[0]);
    }
    GFL_SoundPlayerStop(player);
}

// The fades of a sound effect: the effect, the value at the start and at the end, the frames and the player
static void Demo3DCommand_SeVolumeFade(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params) {
    Demo3DCommand_AddSeFade(sys, SE_PARAM_VOLUME, params[0], params[1], params[2], params[3], params[4]);
}

static void Demo3DCommand_SePanFade(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params) {
    Demo3DCommand_AddSeFade(sys, SE_PARAM_PAN, params[0], params[1], params[2], params[3], params[4]);
}

static void Demo3DCommand_SePitchFade(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params) {
    Demo3DCommand_AddSeFade(sys, SE_PARAM_PITCH, params[0], params[1], params[2], params[3], params[4]);
}

static void Demo3DCommand_AddSeFade(Demo3DCommandSystem *sys, u8 param, u16 se, s32 start, s32 end, s32 frames,
                                    s32 player) {
    Demo3DSeFade *work =
        GFL_TCBExGetData(GFL_TCBExManagerAddTask(sys->tcbManager, Demo3DCommand_SeFadeTask, sizeof(Demo3DSeFade), 0));

    MI_CpuFill8(work, 0, sizeof(Demo3DSeFade));
    work->sys = sys;
    work->param = param;
    work->start = start;
    work->end = end;
    work->frames = Demo3DCommand_ConvFrames(sys, frames);
    if (player == SE_PARAM_KEEP) {
        work->player = GFL_SoundSequenceGetPlayerIndex(se);
    } else {
        work->player = player;
    }
    work->value = FX32_CONST(start);
    work->step = FX_Div(FX32_CONST(end) - work->value, FX32_CONST(work->frames));
}

static void Demo3DCommand_SeFadeTask(TCBEx *task, void *data) {
    Demo3DSeFade *work = data;

    if (work->frames-- > 0) {
        Demo3DCommand_SetSeParam(work->param, work->player, work->value >> FX32_SHIFT);
        work->value += work->step;
    } else {
        Demo3DCommand_SetSeParam(work->param, work->player, work->end);
        GFL_TCBExRequestEnd(task);
    }
}

static void Demo3DCommand_SetSeParam(u8 param, u8 player, s32 value) {
    switch (param) {
    case SE_PARAM_VOLUME:
        GFL_SoundPlayerSetVolume(player, value);
        break;
    case SE_PARAM_PAN:
        GFL_SoundPlayerSetParams(player, -1, -1, value);
        break;
    case SE_PARAM_PITCH:
        GFL_SoundPlayerSetParams(player, -1, value, -1);
        break;
    }
}

static void Demo3DCommand_BgmPlay(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params) {
    GFL_SoundBGMPlay(params[0], BGM_CHANNELS_ALL);
}

static void Demo3DCommand_BgmStop(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params) {
    GFL_SoundBGMStopImmediate();
}

// Fades the BGM in (0) or out, in a number of frames
static void Demo3DCommand_BgmFade(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params) {
    s32 frames = Demo3DCommand_ConvFrames(sys, params[1]);

    if (params[0] == 0) {
        GFL_SoundBGMFadeIn(frames);
    } else {
        GFL_SoundBGMFadeOut(frames);
    }
}

// Changes the BGM: the new one, the frames the old one fades out in and the new one fades in, and a
// DEMO3D_BGM_CHANGE_*
static void Demo3DCommand_BgmChange(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params) {
    u32 bgm = params[0];
    s32 fadeOutFrames = Demo3DCommand_ConvFrames(sys, params[1]);
    s32 fadeInFrames = Demo3DCommand_ConvFrames(sys, params[2]);

    if (params[3] == DEMO3D_BGM_CHANGE_NOW) {
        GFL_SoundBGMPlay(bgm, BGM_CHANNELS_ALL);
        GFL_SoundBGMFadeIn(fadeInFrames);
    } else {
        Demo3DCommand_AddBgmChange(sys, bgm, fadeOutFrames, fadeInFrames, params[3]);
    }
}

static void Demo3DCommand_AddBgmChange(Demo3DCommandSystem *sys, u32 bgm, s32 fadeOutFrames, s32 fadeInFrames,
                                       s32 type) {
    BOOL push = FALSE;
    Demo3DBgmChange *work = GFL_TCBExGetData(
        GFL_TCBExManagerAddTask(sys->tcbManager, Demo3DCommand_BgmChangeTask, sizeof(Demo3DBgmChange), 0));

    MI_CpuFill8(work, 0, sizeof(Demo3DBgmChange));
    work->sys = sys;
    work->type = type;
    if (type == DEMO3D_BGM_CHANGE_PUSH) {
        push = TRUE;
    }
    work->push = push;
    work->pop = type == DEMO3D_BGM_CHANGE_POP;
    work->bgm = bgm;
    work->fadeOutFrames = fadeOutFrames;
    work->fadeInFrames = fadeInFrames;
    if (fadeOutFrames != 0) {
        GFL_SoundBGMFadeOut(fadeOutFrames);
    } else {
        work->state = BGM_STATE_CHANGE;
    }
}

static void Demo3DCommand_BgmChangeTask(TCBEx *task, void *data) {
    Demo3DBgmChange *work = data;

    switch (work->state) {
    case BGM_STATE_WAIT_FADE:
        if (GFL_SoundBGMIsFading()) {
            return;
        }
        work->state++;
        // fallthrough
    case BGM_STATE_CHANGE:
        if (work->push) {
            if (!work->sys->bgmPushed) {
                GFL_SoundBGMSetPaused(TRUE);
                GFL_SoundBGMPush();
                work->sys->bgmPushed = TRUE;
            }
        } else {
            GFL_SoundBGMStopImmediate();
            if (work->type == DEMO3D_BGM_CHANGE_STOP) {
                break;
            }
        }
        if (work->pop) {
            if (work->sys->bgmPushed) {
                GFL_SoundBGMPop();
                GFL_SoundBGMSetPaused(FALSE);
                work->sys->bgmPushed = FALSE;
            }
        } else {
            GFL_SoundBGMPlay(work->bgm, BGM_CHANNELS_ALL);
        }
        if (work->fadeInFrames != 0) {
            GFL_SoundBGMFadeIn(work->fadeInFrames);
        }
        break;
    }
    GFL_TCBExRequestEnd(task);
}

// Fades the screens' brightness: the screens, the frames, and the brightness at the start and at the end. With no
// frames it sets the first brightness at once
static void Demo3DCommand_BrightnessFade(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params) {
    if (params[1] == 0) {
        BrightnessController_SetScreenBrightness(params[2], BRIGHTNESS_PLANES_ALL, params[0]);
    } else {
        Demo3DCommand_AddBrightnessFade(sys, params[0], BRIGHTNESS_PLANES_ALL, params[2], params[3],
                                        Demo3DCommand_ConvFrames(sys, params[1]), NULL);
    }
}

static void Demo3DCommand_AddBrightnessFade(Demo3DCommandSystem *sys, u32 screens, u32 planes, s32 start, s32 end,
                                            s32 frames, int *counter) {
    Demo3DBrightnessFade *work = GFL_TCBExGetData(
        GFL_TCBExManagerAddTask(sys->tcbManager, Demo3DCommand_BrightnessFadeTask, sizeof(Demo3DBrightnessFade), 0));

    MI_CpuFill8(work, 0, sizeof(Demo3DBrightnessFade));
    work->sys = sys;
    work->screens = screens;
    work->planes = planes;
    work->start = start;
    work->end = end;
    work->frames = frames;
    work->counter = counter;
    work->value = FX32_CONST(start);
    work->step = FX_Div(FX32_CONST(end) - work->value, FX32_CONST(frames));
    if (counter != NULL) {
        (*counter)++;
    }
    BrightnessController_SetScreenBrightness(work->start, work->planes, work->screens);
}

static void Demo3DCommand_BrightnessFadeTask(TCBEx *task, void *data) {
    Demo3DBrightnessFade *work = data;

    if (work->sys->ending) {
        BrightnessController_SetScreenBrightness(work->end, work->planes, work->screens);
        if (work->counter != NULL) {
            (*work->counter)--;
        }
        GFL_TCBExRequestEnd(task);
        return;
    }
    if (work->frames-- > 0) {
        BrightnessController_SetScreenBrightness(work->value >> FX32_SHIFT, work->planes, work->screens);
        work->value += work->step;
    } else {
        BrightnessController_SetScreenBrightness(work->end, work->planes, work->screens);
        if (work->counter != NULL) {
            (*work->counter)--;
        }
        GFL_TCBExRequestEnd(task);
    }
}

// Flashes the screens: the screens, the brightness at the start, at the peak and at the end, and the frames to the
// peak and from it
static void Demo3DCommand_Flash(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params) {
    s32 inFrames = Demo3DCommand_ConvFrames(sys, params[4]);
    s32 outFrames = Demo3DCommand_ConvFrames(sys, params[5]);

    Demo3DCommand_AddFlash(sys, params[0], params[1], params[2], params[3], inFrames, outFrames);
}

static void Demo3DCommand_AddFlash(Demo3DCommandSystem *sys, u8 screens, s8 start, s8 peak, s8 end, s32 inFrames,
                                   s32 outFrames) {
    Demo3DFlash *work =
        GFL_TCBExGetData(GFL_TCBExManagerAddTask(sys->tcbManager, Demo3DCommand_FlashTask, sizeof(Demo3DFlash), 1));

    MI_CpuFill8(work, 0, sizeof(Demo3DFlash));
    work->sys = sys;
    work->start = start;
    work->peak = peak;
    work->end = end;
    work->screens = screens;
    work->planes = BRIGHTNESS_PLANES_ALL;
    work->inFrames = inFrames;
    work->outFrames = outFrames;
    work->fades = 0;
}

static void Demo3DCommand_FlashTask(TCBEx *task, void *data) {
    Demo3DFlash *work = data;
    Demo3DCommandSystem *sys = work->sys;

    if (sys->ending) {
        BrightnessController_SetScreenBrightness(work->end, work->planes, work->screens);
        GFL_TCBExRequestEnd(task);
        return;
    }
    switch (work->state) {
    case FLASH_STATE_START_IN:
        Demo3DCommand_AddBrightnessFade(sys, work->screens, work->planes, work->start, work->peak, work->inFrames,
                                        &work->fades);
        work->state++;
        break;
    case FLASH_STATE_WAIT_IN:
        if (work->fades == 0) {
            work->state++;
        }
        break;
    case FLASH_STATE_START_OUT:
        Demo3DCommand_AddBrightnessFade(sys, work->screens, work->planes, work->peak, work->end, work->outFrames,
                                        &work->fades);
        work->state++;
        break;
    case FLASH_STATE_WAIT_OUT:
        if (work->fades == 0) {
            GFL_TCBExRequestEnd(task);
        }
        break;
    }
}

// Sets a light's color: the light and the color's red, green and blue
static void Demo3DCommand_LightColor(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params) {
    Demo3DGraphic_SetLightColor(engine->graphic, params[0], GX_RGB(params[1], params[2], params[3]));
}

// Sets a light's direction: the light and the vector
static void Demo3DCommand_LightVector(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params) {
    VecFx16 direction;

    direction.x = params[1];
    direction.y = params[2];
    direction.z = params[3];
    Demo3DGraphic_SetLightVector(engine->graphic, params[0], &direction);
}

// Shows a message in a window on the upper screen: the text bank, the first message and how many messages on the one
// for each value of the demo's parameter, the frames it stays, and the window's place and size
static void Demo3DCommand_Message(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params) {
    u32 message = params[1] + params[2] * engine->scene.param;

    Demo3DCommand_AddMessage(sys, params[0], message, Demo3DCommand_ConvFrames(sys, params[3]), params[4], params[5],
                             params[6], params[7]);
}

static void Demo3DCommand_AddMessage(Demo3DCommandSystem *sys, u32 textBank, u32 message, s32 frames, u8 x, u8 y,
                                     u8 width, u8 height) {
    Demo3DMessage *work =
        GFL_TCBExGetData(GFL_TCBExManagerAddTask(sys->tcbManager, Demo3DCommand_MessageTask, sizeof(Demo3DMessage), 1));

    Demo3DCommand_InitMessage(sys, work, textBank, message, frames, x, y, width, height);
}

static void Demo3DCommand_MessageTask(TCBEx *task, void *data) {
    Demo3DMessage *work = data;
    Demo3DCommandSystem *sys = work->sys;

    if (sys->ending) {
        Demo3DCommand_FreeMessage(work);
        GFL_TCBExRequestEnd(task);
        return;
    }
    switch (work->state) {
    case MESSAGE_STATE_PRINT: {
        MessageData *messageData =
            GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, work->textBank, sys->tailHeapId);
        BmpWindow *window;

        work->stringBuffer = GFL_MessageDataLoadStringBufferNew(messageData, work->message);
        GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
        work->stream = PrintStream_Create(work->window, 0, 0, work->stringBuffer, sys->font, sys->textSpeed,
                                          sys->tcbManager, 0, sys->heapId, 15);
        window = work->window;
        BmpWindow_FlushChar(window);
        BmpWindow_FlushMap(window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
        BmpWindow_DrawFrameEndOfHeap(work->window, 1, work->frameChars, 0);
        GFL_MessageDataFree(messageData);
        GFL_BGSystemSetBGPriority(1, 0);
        GFL_BGSystemSetBGPriority(0, 1);
        GFL_BGSystemSetBGEnabled(1, TRUE);
        work->state++;
        break;
    }
    case MESSAGE_STATE_WAIT:
        if (work->counter++ >= work->frames) {
            Demo3DCommand_FreeMessage(work);
            GFL_TCBExRequestEnd(task);
        }
        break;
    }
}

static void Demo3DCommand_InitMessage(Demo3DCommandSystem *sys, Demo3DMessage *work, u32 textBank, u32 message,
                                      s32 frames, u8 x, u8 y, u8 width, u8 height) {
    MI_CpuFill8(work, 0, sizeof(Demo3DMessage));
    work->textBank = textBank;
    work->frames = frames;
    work->sys = sys;
    work->message = message;
    work->frameChars = LoadCursorImageEndOfHeap(1, 0, 1, sys->tailHeapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x20, 0x20, sys->tailHeapId);
    work->window = BmpWindow_CreateDynamic(1, x, y, width, height, 1, 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->window), 15);
}

static void Demo3DCommand_FreeMessage(Demo3DMessage *work) {
    if (work->stream != NULL) {
        PrintStream_Delete(work->stream);
    }
    GFL_StringBufFree(work->stringBuffer);
    GFL_TextRndResetColorIndexLUT();
    BmpWindow_ClearFrame(work->window, 1);
    BmpWindow_Free(work->window);
    FreeCursorImageEndOfHeap(1, work->frameChars);
    MI_CpuFill8(work, 0, sizeof(Demo3DMessage));
    GFL_BGSystemSetBGPriority(1, 1);
    GFL_BGSystemSetBGPriority(0, 0);
    GFL_BGSystemSetBGEnabled(1, FALSE);
}

// Fades a picture of ARCID_DEMO3D_2D in over the 3D and out again: the game version it is for or
// DEMO3D_TELOP_ANY_VERSION, its palette, characters and screen, the frames it stays, and the frames it fades in and out
// in
static void Demo3DCommand_Telop(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params) {
    if (params[0] == DEMO3D_TELOP_ANY_VERSION || params[0] == game_version) {
        s32 frames = Demo3DCommand_ConvFrames(sys, params[4]);
        s32 fadeInFrames = Demo3DCommand_ConvFrames(sys, params[5]);
        s32 fadeOutFrames = Demo3DCommand_ConvFrames(sys, params[6]);

        Demo3DCommand_AddTelop(sys, params[1], params[2], params[3], frames, fadeInFrames, fadeOutFrames);
    }
}

static void Demo3DCommand_AddTelop(Demo3DCommandSystem *sys, u32 paletteFile, u32 charFile, u32 screenFile, s32 frames,
                                   s32 fadeInFrames, s32 fadeOutFrames) {
    Demo3DTelop *work =
        GFL_TCBExGetData(GFL_TCBExManagerAddTask(sys->tcbManager, Demo3DCommand_TelopTask, sizeof(Demo3DTelop), 1));

    Demo3DCommand_InitTelop(sys, work, paletteFile, charFile, screenFile, frames, fadeInFrames, fadeOutFrames);
}

static void Demo3DCommand_TelopTask(TCBEx *task, void *data) {
    Demo3DTelop *work = data;
    Demo3DCommandSystem *sys = work->sys;

    if (sys->ending) {
        Demo3DCommand_FreeTelop(work);
        GFL_TCBExRequestEnd(task);
        return;
    }
    switch (work->state) {
    case TELOP_STATE_LOAD:
        GFL_G2DIOLoadArcNCLRDefault(sys->arc, work->paletteFile, 0, 0, 0, sys->tailHeapId);
        GFL_G2DIOLoadNSCRSync(sys->arc, work->screenFile, 1, 0, 0, 0, TRUE, sys->tailHeapId);
        work->state++;
        break;
    case TELOP_STATE_START_FADE_IN:
        work->counter = 0;
        work->alpha = 0;
        work->step = FX_Div(FX32_CONST(16), FX32_CONST(work->fadeInFrames));
        GFL_BGSystemSetBGPriority(1, 0);
        GFL_BGSystemSetBGPriority(0, 1);
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1, GX_BLEND_PLANEMASK_BG0, 0, 16);
        GFL_BGSystemSetBGEnabled(1, TRUE);
        work->state++;
        break;
    case TELOP_STATE_FADE_IN:
        if (work->counter++ < work->fadeInFrames) {
            work->alpha += work->step;
            G2_ChangeBlendAlpha(work->alpha >> FX32_SHIFT, 16 - (work->alpha >> FX32_SHIFT));
        } else {
            G2_ChangeBlendAlpha(16, 0);
            work->counter = 0;
            work->state++;
        }
        break;
    case TELOP_STATE_WAIT:
        if (work->counter++ >= work->frames) {
            work->counter = 0;
            work->alpha = 0;
            work->step = FX_Div(FX32_CONST(16), FX32_CONST(work->fadeOutFrames));
            work->state++;
        }
        break;
    case TELOP_STATE_FADE_OUT:
        if (work->counter++ < work->fadeOutFrames) {
            work->alpha += work->step;
            G2_ChangeBlendAlpha(16 - (work->alpha >> FX32_SHIFT), work->alpha >> FX32_SHIFT);
        } else {
            G2_ChangeBlendAlpha(0, 16);
            work->counter = 0;
            work->state++;
        }
        break;
    default:
        Demo3DCommand_FreeTelop(work);
        GFL_TCBExRequestEnd(task);
        break;
    }
}

static void Demo3DCommand_InitTelop(Demo3DCommandSystem *sys, Demo3DTelop *work, u32 paletteFile, u32 charFile,
                                    u32 screenFile, s32 frames, s32 fadeInFrames, s32 fadeOutFrames) {
    MI_CpuFill8(work, 0, sizeof(Demo3DTelop));
    work->sys = sys;
    work->frames = frames;
    work->paletteFile = paletteFile;
    work->screenFile = screenFile;
    work->charFile = charFile;
    work->fadeInFrames = fadeInFrames;
    work->fadeOutFrames = fadeOutFrames;
    GFL_BGSystemLoadArcNCGRStatic(sys->arc, work->charFile, 1, 0, 0, TRUE, sys->tailHeapId);
}

static void Demo3DCommand_FreeTelop(Demo3DTelop *work) {
    MI_CpuFill8(work, 0, sizeof(Demo3DTelop));
    GFL_BGSystemSetBGEnabled(1, FALSE);
    GFL_BGSystemSetBGPriority(0, 0);
    GFL_BGSystemSetBGPriority(1, 1);
    G2_BlendNone();
    GFL_BGSystemClearBG(1);
}

// Starts the motion blur: the blend of the new frame and of the frames before it
static void Demo3DCommand_CaptureStart(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params) {
    sys->capture = Demo3DCapture_Start(sys->tcbManager, params[0], params[1]);
}

static void Demo3DCommand_CaptureEnd(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params) {
    Demo3DCapture_Stop(sys->capture);
    sys->capture = NULL;
}

// Changes the camera's projection: Demo3DEngine_SetCamera's parameters
static void Demo3DCommand_Camera(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *params) {
    Demo3DEngine_SetCamera(engine, params[0], params[1], params[2], params[3]);
}

// A number of frames of the screen as frames of a demo that plays every other frame
static s32 Demo3DCommand_ConvFrames(Demo3DCommandSystem *sys, s32 frames) {
    if (sys->engine->setup->halfRate == TRUE) {
        frames *= 2;
    }
    return frames;
}
