// The ROM names this file intro_cmd.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/narc_intro.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "demo/intro/intro.h"
#include "demo/intro/intro_script.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nnsys/g2d.h"
#include "pml/pml_multi_cell_sprite.h"
#include "system/player/player_my_status.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_brightness.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/game_start.h"

// Runs the intro's scripts (intro_script.c)

// Up to this many commands run at once
#define RUNNING_MAX 8

enum {
    INTRO_YES_NO_YES = 0,
    INTRO_YES_NO_NUMBER,
};

typedef struct {
    u32 state;
    s32 counter;
    u32 unk8;
} IntroCommandWork;

struct IntroCommand {
    HeapID heapId;
    IntroParam *param;
    IntroMultiCellSprite *multiCellSprite;
    IntroG3d *g3d;
    IntroParticle *particle;
    IntroGraphic *graphic;
    IntroMessage *msg;
    u32 script;
    const IntroCommandEntry *running[RUNNING_MAX];
    IntroCommandWork work[RUNNING_MAX];
    // The next command of the script
    u32 pc;
    SaveControlInterrupt *saveTask;
    // The screen of the band, which INTRO_COMMAND_OPEN_BAND copies to BG 2 a few rows at a time
    u16 bandScreen[64 * 32];
    CellActor *obj;
    u32 objChars;
    u32 objPalette;
    u32 objCellAnims;
};

// Returns TRUE once the command has ended. The arguments are not const: loads through a const pointer are scheduled
// differently, so the scripts' entries are cast when passed
typedef BOOL (*IntroCommandFunction)(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
typedef BOOL (*IntroCondFunction)(IntroCommand *cmd);
typedef void (*IntroWordFunction)(IntroCommand *cmd, u32 slot);

// Each version has its own palette for the BGs
#ifdef BLACK2
#define BG_PALETTE_FILE 2
#else
#define BG_PALETTE_FILE 1
#endif

// The planes that INTRO_COMMAND_SET_BRIGHTNESS and the transition darken: all but BG 1, which has the messages
#define BRIGHTNESS_PLANES (GX_PLANEMASK_BG0 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ)

static BOOL IntroCommand_Nop(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_GoTo(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_GoToModeScript(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_YesNumber(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_If(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_LoadGraphics(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_SetResult(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_Wait(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_Fade(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_SetBrightness(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_StartBrightnessTransition(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_CheckBrightness(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_BGMPlay(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_WaitBGMPlaying(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_BGMFadeOut(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_BGMFadeIn(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_SEPlay(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_SEStop(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_WaitInput(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_LoadMessages(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_SetWord(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_Message(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_ClearMessage(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_AddSprite(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_SetSpriteVisible(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_SetSpriteAnimation(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_WaitSpriteAnimation(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_ClearSpriteAnimationEnded(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_MoveSpriteX(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_FadeSprite(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_Talk(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_SaveStart(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_SavePause(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_SaveResume(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_SaveNop(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_SaveWait(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_SetMessageLanguage(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_SetGender(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_PokemonAppear(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_Particles(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_SetModelVisible(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_SetModelFrame(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_OpenModel(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_ChooseGender(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_ModelBack(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_OpenBand(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_CloseBand(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_CreateObj(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_FreeObj(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_ObjFadeIn(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCommand_ObjFadeOut(IntroCommand *cmd, IntroCommandWork *work, s32 *args);
static BOOL IntroCond_PlayerIsMale(IntroCommand *cmd);
static void IntroWord_PlayerName(IntroCommand *cmd, u32 slot);
static void IntroWord_RivalName(IntroCommand *cmd, u32 slot);
static BOOL IntroCommand_Start(IntroCommand *cmd, const IntroCommandEntry *entry);
static BOOL IntroCommand_RunCommands(IntroCommand *cmd);
static void IntroCommand_End(IntroCommand *cmd, u8 slot);

static const CellActorSetup sObjSetup = { 128, 72, 0, 0, 1 };

// Professor Juniper's sprite
static const MultiCellSpriteLoadInfo sProfessorLoadInfo = { ARCID_INTRO,
                                                            NARC_INTRO_PROFESSOR_NCGR,
                                                            NARC_INTRO_PROFESSOR_NCLR,
                                                            NARC_INTRO_PROFESSOR_NCER,
                                                            NARC_INTRO_PROFESSOR_NANR,
                                                            NARC_INTRO_PROFESSOR_NMCR,
                                                            NARC_INTRO_PROFESSOR_NMAR,
                                                            NARC_INTRO_PROFESSOR_BIN,
                                                            0 };

// INTRO_COND_*
static IntroCondFunction sConditions[] = {
    IntroCond_PlayerIsMale,
};

// INTRO_WORD_*
static IntroWordFunction sWordFuncs[] = {
    IntroWord_PlayerName,
    IntroWord_RivalName,
};

static IntroCommandFunction sCommands[] = {
    [INTRO_COMMAND_NONE] = NULL,
    [INTRO_COMMAND_GOTO] = IntroCommand_GoTo,
    [INTRO_COMMAND_GOTO_MODE_SCRIPT] = IntroCommand_GoToModeScript,
    [INTRO_COMMAND_YES_NUMBER] = IntroCommand_YesNumber,
    [INTRO_COMMAND_IF] = IntroCommand_If,
    [INTRO_COMMAND_LOAD_GRAPHICS] = IntroCommand_LoadGraphics,
    [INTRO_COMMAND_SET_RESULT] = IntroCommand_SetResult,
    [INTRO_COMMAND_WAIT] = IntroCommand_Wait,
    [INTRO_COMMAND_FADE] = IntroCommand_Fade,
    [INTRO_COMMAND_SET_BRIGHTNESS] = IntroCommand_SetBrightness,
    [INTRO_COMMAND_START_BRIGHTNESS_TRANSITION] = IntroCommand_StartBrightnessTransition,
    [INTRO_COMMAND_CHECK_BRIGHTNESS] = IntroCommand_CheckBrightness,
    [INTRO_COMMAND_BGM_PLAY] = IntroCommand_BGMPlay,
    [INTRO_COMMAND_BGM_FADE_OUT] = IntroCommand_BGMFadeOut,
    [INTRO_COMMAND_BGM_FADE_IN] = IntroCommand_BGMFadeIn,
    [INTRO_COMMAND_WAIT_BGM_PLAYING] = IntroCommand_WaitBGMPlaying,
    [INTRO_COMMAND_SE_PLAY] = IntroCommand_SEPlay,
    [INTRO_COMMAND_SE_STOP] = IntroCommand_SEStop,
    [INTRO_COMMAND_WAIT_INPUT] = IntroCommand_WaitInput,
    [INTRO_COMMAND_LOAD_MESSAGES] = IntroCommand_LoadMessages,
    [INTRO_COMMAND_SET_WORD] = IntroCommand_SetWord,
    [INTRO_COMMAND_MESSAGE] = IntroCommand_Message,
    [INTRO_COMMAND_CLEAR_MESSAGE] = IntroCommand_ClearMessage,
    [INTRO_COMMAND_ADD_SPRITE] = IntroCommand_AddSprite,
    [INTRO_COMMAND_SET_SPRITE_VISIBLE] = IntroCommand_SetSpriteVisible,
    [INTRO_COMMAND_SET_SPRITE_ANIMATION] = IntroCommand_SetSpriteAnimation,
    [INTRO_COMMAND_WAIT_SPRITE_ANIMATION] = IntroCommand_WaitSpriteAnimation,
    [INTRO_COMMAND_CLEAR_SPRITE_ANIMATION_ENDED] = IntroCommand_ClearSpriteAnimationEnded,
    [INTRO_COMMAND_MOVE_SPRITE_X] = IntroCommand_MoveSpriteX,
    [INTRO_COMMAND_FADE_SPRITE] = IntroCommand_FadeSprite,
    [INTRO_COMMAND_TALK] = IntroCommand_Talk,
    [INTRO_COMMAND_SET_MESSAGE_LANGUAGE] = IntroCommand_SetMessageLanguage,
    [INTRO_COMMAND_SET_GENDER] = IntroCommand_SetGender,
    [INTRO_COMMAND_POKEMON_APPEAR] = IntroCommand_PokemonAppear,
    [INTRO_COMMAND_PARTICLES] = IntroCommand_Particles,
    [INTRO_COMMAND_SET_MODEL_VISIBLE] = IntroCommand_SetModelVisible,
    [INTRO_COMMAND_SET_MODEL_FRAME] = IntroCommand_SetModelFrame,
    [INTRO_COMMAND_OPEN_MODEL] = IntroCommand_OpenModel,
    [INTRO_COMMAND_CHOOSE_GENDER] = IntroCommand_ChooseGender,
    [INTRO_COMMAND_MODEL_BACK] = IntroCommand_ModelBack,
    [INTRO_COMMAND_SAVE_START] = IntroCommand_SaveStart,
    [INTRO_COMMAND_SAVE_PAUSE] = IntroCommand_SavePause,
    [INTRO_COMMAND_SAVE_RESUME] = IntroCommand_SaveResume,
    [INTRO_COMMAND_SAVE_NOP] = IntroCommand_SaveNop,
    [INTRO_COMMAND_SAVE_WAIT] = IntroCommand_SaveWait,
    [INTRO_COMMAND_OPEN_BAND] = IntroCommand_OpenBand,
    [INTRO_COMMAND_CLOSE_BAND] = IntroCommand_CloseBand,
    [INTRO_COMMAND_CREATE_OBJ] = IntroCommand_CreateObj,
    [INTRO_COMMAND_FREE_OBJ] = IntroCommand_FreeObj,
    [INTRO_COMMAND_OBJ_FADE_IN] = IntroCommand_ObjFadeIn,
    [INTRO_COMMAND_OBJ_FADE_OUT] = IntroCommand_ObjFadeOut,
    [INTRO_COMMAND_NOP] = IntroCommand_Nop,
    [INTRO_COMMAND_END] = NULL,
};

static BOOL IntroCommand_Nop(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    return TRUE;
}

static BOOL IntroCommand_GoTo(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    cmd->script = args[0];
    cmd->pc = 0;
    return TRUE;
}

// Mode 0 starts from the beginning too
static BOOL IntroCommand_GoToModeScript(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    s32 script = cmd->param->mode;

    if (script == 0) {
        script++;
    }
    IntroCommand_GoTo(cmd, NULL, &script);
    return TRUE;
}

// Starts the command after the question for yes, or the one after that for no, and goes on past both
static void IntroCommand_FinishYesNumber(IntroCommand *cmd, s32 choice) {
    const IntroCommandEntry *entry = &IntroScript_Get(cmd->script)[cmd->pc];

    IntroMessage_CloseMenu(cmd->msg);
    if (choice == INTRO_YES_NO_YES) {
        if (entry != NULL) {
            IntroCommand_Start(cmd, entry);
        }
    } else if (++entry != NULL) {
        IntroCommand_Start(cmd, entry);
    }
    cmd->pc += 2;
}

enum {
    STEP_YESNO_SETUP,
    STEP_YESNO_WAIT,
};

static BOOL IntroCommand_YesNumber(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    IntroMenuItem items[2];
    s32 choice;
    u32 result;

    switch (work->state) {
    case STEP_YESNO_SETUP:
        items[0].message = args[0];
        items[0].value = INTRO_YES_NO_YES;
        items[1].message = args[1];
        items[1].value = INTRO_YES_NO_NUMBER;
        IntroMessage_OpenMenu(cmd->msg, items, 2, args[2]);
        work->state++;
        break;
    case STEP_YESNO_WAIT:
        IntroMessage_UpdateMenu(cmd->msg);
        result = IntroMessage_GetMenuResult(cmd->msg, &choice);
        if (result == INTRO_MENU_CHOSEN) {
            IntroCommand_FinishYesNumber(cmd, choice);
            return TRUE;
        } else if (result == INTRO_MENU_CANCELLED) {
            IntroCommand_FinishYesNumber(cmd, INTRO_YES_NO_NUMBER);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// Starts the next command if the condition holds, or the one after it if not, and goes on past both
static BOOL IntroCommand_If(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    const IntroCommandEntry *entry = &IntroScript_Get(cmd->script)[cmd->pc];

    if (!sConditions[args[0]](cmd)) {
        entry++;
    }
    if (entry != NULL) {
        IntroCommand_Start(cmd, entry);
    }
    cmd->pc += 2;
    return TRUE;
}

static BOOL IntroCommand_LoadGraphics(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    HeapID heapId = cmd->heapId;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_INTRO, heapId);
    NNSG2dScreenData *screen;
    void *file;

    GFL_G2DIOLoadArcNCLRDefault(arc, BG_PALETTE_FILE, 0, 0, 0x40, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, BG_PALETTE_FILE, 4, 0, 0x20, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0, 6, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 3, 6, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0, 3, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 4, 3, 0, 0, FALSE, heapId);
    if (args[0] == TRUE) {
        GFL_BGSystemLoadArcNCGRStatic(arc, 5, 2, 0, 0, FALSE, heapId);
        file = GFL_G2DIOReadNSCRArc(arc, 7, FALSE, &screen, heapId);
        MIi_CpuCopy16(screen->rawData, cmd->bandScreen, sizeof(cmd->bandScreen));
        GFL_HeapFree(file);
    }
    GFL_ArcToolFree(arc);
    return TRUE;
}

static BOOL IntroCommand_SetResult(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    cmd->param->result = args[0];
    return TRUE;
}

static BOOL IntroCommand_Wait(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    if (work->counter > args[0]) {
        return TRUE;
    }
    work->counter++;
    return FALSE;
}

enum {
    STEP_FADE_START,
    STEP_FADE_WAIT,
};

static BOOL IntroCommand_Fade(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    switch (work->state) {
    case STEP_FADE_START:
        GFL_FadeSet(args[0], args[1], args[2], args[3]);
        work->state++;
        break;
    case STEP_FADE_WAIT:
        if (!GFL_FadeIsRunning()) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL IntroCommand_SetBrightness(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    BrightnessController_SetScreenBrightness(args[0], BRIGHTNESS_PLANES, BRIGHTNESS_MAIN_SCREEN);
    return TRUE;
}

static BOOL IntroCommand_StartBrightnessTransition(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    BrightnessController_StartTransition(args[0], args[1], args[2], BRIGHTNESS_PLANES, BRIGHTNESS_MAIN_SCREEN);
    return TRUE;
}

static BOOL IntroCommand_CheckBrightness(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    BrightnessController_IsTransitionComplete(BRIGHTNESS_MAIN_SCREEN);
    return TRUE;
}

static BOOL IntroCommand_BGMPlay(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    GFL_SoundBGMPlay(args[0], SND_CHANNEL_MASK_ALL);
    return TRUE;
}

static BOOL IntroCommand_WaitBGMPlaying(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    if (GFL_SoundBGMIsPlaying()) {
        return TRUE;
    }
    return FALSE;
}

static BOOL IntroCommand_BGMFadeOut(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    GFL_SoundBGMFadeOut(args[0]);
    return TRUE;
}

static BOOL IntroCommand_BGMFadeIn(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    GFL_SoundBGMFadeIn(args[0]);
    return TRUE;
}

static BOOL IntroCommand_SEPlay(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    s32 player;

    GFL_SoundSEPlay(args[0]);
    player = GFL_SoundSequenceGetPlayerIndex(args[0]);
    if (args[1] != 0) {
        GFL_SoundPlayerSetVolume(player, args[1]);
    }
    if (args[2] != 0) {
        GFL_SoundPlayerSetParams(player, -1, -1, args[2]);
    }
    return TRUE;
}

static BOOL IntroCommand_SEStop(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    GFL_SoundPlayerStop(GFL_SoundSequenceGetPlayerIndex(args[0]));
    return TRUE;
}

static BOOL IntroCommand_WaitInput(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    if (GFL_HIDIsTouchPressed() || GCTX_HIDGetPressedKeys()) {
        return TRUE;
    }
    return FALSE;
}

static BOOL IntroCommand_LoadMessages(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    IntroMessage_LoadMessages(cmd->msg, args[0], args[1]);
    return TRUE;
}

static BOOL IntroCommand_SetWord(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    sWordFuncs[args[0]](cmd, args[1]);
    return TRUE;
}

enum {
    STEP_MESSAGE_PRINT,
    STEP_MESSAGE_WAIT,
};

static BOOL IntroCommand_Message(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    switch (work->state) {
    case STEP_MESSAGE_PRINT:
        IntroMessage_Print(cmd->msg, args[0], args[1]);
        work->state++;
        break;
    case STEP_MESSAGE_WAIT:
        if (IntroMessage_UpdatePrint(cmd->msg)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL IntroCommand_ClearMessage(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    IntroMessage_Clear(cmd->msg);
    return TRUE;
}

static BOOL IntroCommand_AddSprite(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    if (args[1] == SPECIES_NONE) {
        IntroMultiCellSprite_Add(cmd->multiCellSprite, args[2], args[3], 0, &sProfessorLoadInfo, args[0]);
    } else {
        IntroMultiCellSprite_AddPokemon(cmd->multiCellSprite, args[2], args[3], FX32_ONE, args[1], args[0]);
    }
    return TRUE;
}

static BOOL IntroCommand_SetSpriteVisible(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    IntroMultiCellSprite_SetVisible(cmd->multiCellSprite, args[1], args[0]);
    return TRUE;
}

static BOOL IntroCommand_SetSpriteAnimation(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    IntroMultiCellSprite_SetAnimation(cmd->multiCellSprite, args[0], args[1], args[2]);
    return TRUE;
}

static BOOL IntroCommand_WaitSpriteAnimation(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    return IntroMultiCellSprite_IsAnimationEnded(cmd->multiCellSprite, args[0]);
}

static BOOL IntroCommand_ClearSpriteAnimationEnded(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    IntroMultiCellSprite_ClearAnimationEnded(cmd->multiCellSprite, args[0]);
    return TRUE;
}

static BOOL IntroCommand_MoveSpriteX(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    return IntroMultiCellSprite_MoveX(cmd->multiCellSprite, args[0], args[1], args[2]);
}

enum {
    STEP_SPRITE_SET_ALPHA,
    STEP_SPRITE_FADE,
};

static BOOL IntroCommand_FadeSprite(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    switch (work->state) {
    case STEP_SPRITE_SET_ALPHA:
        if (args[1]) {
            IntroMultiCellSprite_SetAlpha(cmd->multiCellSprite, args[0], 1);
        } else {
            IntroMultiCellSprite_SetAlpha(cmd->multiCellSprite, args[0], 31);
        }
        IntroMultiCellSprite_SetVisible(cmd->multiCellSprite, TRUE, args[0]);
        work->counter = 31;
        work->state++;
        break;
    case STEP_SPRITE_FADE:
        work->counter -= 2;
        if (work->counter <= 0) {
            IntroMultiCellSprite_SetAlpha(cmd->multiCellSprite, args[0], 31);
            IntroMultiCellSprite_SetVisible(cmd->multiCellSprite, args[1], args[0]);
            return TRUE;
        }
        if (args[1] == TRUE) {
            IntroMultiCellSprite_SetAlpha(cmd->multiCellSprite, args[0], (u8)(31 - work->counter));
        } else if (args[1] == FALSE) {
            IntroMultiCellSprite_SetAlpha(cmd->multiCellSprite, args[0], (u8)work->counter);
        }
        break;
    }
    return FALSE;
}

enum {
    STEP_TALK_PRINT,
    STEP_TALK_WAIT,
};

static BOOL IntroCommand_Talk(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    s32 message = args[0];
    s32 sprite = args[1];

    switch (work->state) {
    case STEP_TALK_PRINT:
        IntroMessage_Print(cmd->msg, message, args[2]);
        work->state++;
        break;
    case STEP_TALK_WAIT:
        if (IntroMessage_UpdatePrint(cmd->msg)) {
            IntroMultiCellSprite_SetFlipV(cmd->multiCellSprite, sprite, TRUE);
            return TRUE;
        }
        switch (IntroMessage_GetPrintState(cmd->msg)) {
        case PRINT_STREAM_PAUSED:
            IntroMultiCellSprite_SetFlipV(cmd->multiCellSprite, sprite, TRUE);
            work->counter = 0;
            break;
        case PRINT_STREAM_RUNNING:
            IntroMultiCellSprite_SetFlipV(cmd->multiCellSprite, sprite, work->counter % 12 < 6 ? TRUE : FALSE);
            work->counter++;
            break;
        case PRINT_STREAM_DONE:
            break;
        }
        break;
    }
    return FALSE;
}

static BOOL IntroCommand_SaveStart(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    SaveControlInterrupt_Start(cmd->saveTask);
    return TRUE;
}

enum {
    STEP_PAUSE_SAVE,
    STEP_WAIT_SAVE_PAUSE,
};

static BOOL IntroCommand_SavePause(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    switch (work->state) {
    case STEP_PAUSE_SAVE:
        SaveControlInterrupt_Pause(cmd->saveTask);
        work->state++;
        break;
    case STEP_WAIT_SAVE_PAUSE:
        if (SaveControlInterrupt_IsPausedOrDone(cmd->saveTask) == TRUE) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL IntroCommand_SaveResume(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    SaveControlInterrupt_Resume(cmd->saveTask);
    return TRUE;
}

static BOOL IntroCommand_SaveNop(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    SaveControlInterrupt_Nop(cmd->saveTask);
    return TRUE;
}

enum {
    STEP_SAVE_WAIT_DONE,
    STEP_SAVE_SHOW_ICON,
    STEP_SAVE_HIDE_ICON,
};

static BOOL IntroCommand_SaveWait(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    switch (work->state) {
    case STEP_SAVE_WAIT_DONE:
        if (SaveControlInterrupt_IsDone(cmd->saveTask) == TRUE) {
            return TRUE;
        }
        // Creating save data. Please wait...
        IntroMessage_Print(cmd->msg, GameStart_Text_CreatingSaveDataPlease, FALSE);
        work->state++;
        break;
    case STEP_SAVE_SHOW_ICON:
        if (IntroMessage_UpdatePrint(cmd->msg) == TRUE) {
            IntroMessage_ShowWaitIcon(cmd->msg);
            work->state++;
        }
        break;
    case STEP_SAVE_HIDE_ICON:
        if (SaveControlInterrupt_IsDone(cmd->saveTask) == TRUE) {
            IntroMessage_HideWaitIcon(cmd->msg);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL IntroCommand_SetMessageLanguage(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    Config *config = cmd->param->config;

    if (args[0] == FALSE) {
        Config_SetKanji(config, FALSE);
    } else {
        Config_SetKanji(config, TRUE);
    }
    return TRUE;
}

static BOOL IntroCommand_SetGender(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    PlayerInfo *info = cmd->param->playerInfo;

    if (args[0] == GENDER_MALE) {
        setTrainerGender(info, GENDER_MALE);
    } else {
        setTrainerGender(info, GENDER_FEMALE);
    }
    return TRUE;
}

// The Pokémon drops to its place, then plays its animation and cries
enum {
    STEP_POKEMON_WAIT_COUNT,
    STEP_POKEMON_DROP,
    STEP_POKEMON_ANIMATE,
    STEP_POKEMON_WAIT_VOICE,
};

static BOOL IntroCommand_PokemonAppear(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    switch (work->state) {
    case STEP_POKEMON_WAIT_COUNT:
        if (work->counter == 3) {
            work->counter = 0;
            work->state++;
        } else {
            work->counter++;
        }
        break;
    case STEP_POKEMON_DROP:
        if (IntroMultiCellSprite_DecreaseY(cmd->multiCellSprite, FX32_ONE, FX32_CONST(-11.5)) == TRUE) {
            GFL_SoundSEPlay(SEQ_SE_TOUJOU_INTRO);
            work->state++;
        }
        break;
    case STEP_POKEMON_ANIMATE:
        if (!GFL_SoundPlayerIsActiveAny()) {
            IntroMultiCellSprite_SetAnimation(cmd->multiCellSprite, INTRO_SPRITE_POKEMON, 0, TRUE);
            PokemonVoice_StartPlayback(cmd->param->pokemonVoice);
            work->state++;
        }
        break;
    case STEP_POKEMON_WAIT_VOICE:
        if (!PokemonVoice_IsPlaying(cmd->param->pokemonVoice)) {
            work->state = STEP_POKEMON_WAIT_COUNT;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL IntroCommand_Particles(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0, (GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG3), 0,
                       0);
    IntroParticle_SetPosition(cmd->particle, args[0], args[1], 0);
    return TRUE;
}

static BOOL IntroCommand_SetModelVisible(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    IntroG3d_SetVisible(cmd->g3d, args[0]);
    return TRUE;
}

static BOOL IntroCommand_SetModelFrame(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    IntroG3d_SetFrame(cmd->g3d, args[0]);
    return TRUE;
}

static BOOL IntroCommand_OpenModel(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    if (IntroG3d_Open(cmd->g3d)) {
        return TRUE;
    }
    return FALSE;
}

// The model turns left for the boy and right for the girl. work->counter is the choice, 0 for the boy
enum {
    STEP_GENDER_SETUP,
    STEP_GENDER_WAIT_KEY,
    STEP_GENDER_SET,
    STEP_GENDER_ANIM,
    STEP_GENDER_ANIM_BACK,
};

static BOOL IntroCommand_ChooseGender(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    switch (work->state) {
    case STEP_GENDER_SETUP:
        IntroG3d_SetMode(cmd->g3d, INTRO_G3D_MODE_INITIAL);
        work->state = STEP_GENDER_ANIM_BACK;
        break;
    case STEP_GENDER_WAIT_KEY:
        if (GCTX_HIDGetPressedKeys() & PAD_KEY_RIGHT) {
            if (work->counter == GENDER_FEMALE) {
                break;
            }
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            IntroG3d_SetMode(cmd->g3d, INTRO_G3D_MODE_PREVIEW_FEMALE);
            work->counter = GENDER_FEMALE;
            work->state = STEP_GENDER_ANIM_BACK;
        } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_LEFT) {
            if (work->counter == GENDER_MALE) {
                break;
            }
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            IntroG3d_SetMode(cmd->g3d, INTRO_G3D_MODE_PREVIEW_MALE);
            work->counter = GENDER_MALE;
            work->state = STEP_GENDER_ANIM_BACK;
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE2);
            work->state++;
        }
        break;
    case STEP_GENDER_SET: {
        PlayerInfo *info = cmd->param->playerInfo;

        if (work->counter == GENDER_MALE) {
            setTrainerGender(info, GENDER_MALE);
            IntroG3d_SetMode(cmd->g3d, INTRO_G3D_MODE_CONFIRM_MALE);
        } else {
            setTrainerGender(info, GENDER_FEMALE);
            IntroG3d_SetMode(cmd->g3d, INTRO_G3D_MODE_CONFIRM_FEMALE);
        }
        work->state++;
        break;
    }
    case STEP_GENDER_ANIM:
        if (IntroG3d_Animate(cmd->g3d)) {
            return TRUE;
        }
        break;
    case STEP_GENDER_ANIM_BACK:
        if (IntroG3d_Animate(cmd->g3d)) {
            work->state = STEP_GENDER_WAIT_KEY;
        }
        break;
    }
    return FALSE;
}

static BOOL IntroCommand_ModelBack(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    if (IntroG3d_AnimateBack(cmd->g3d)) {
        return TRUE;
    }
    return FALSE;
}

// Copies the band to BG 2 from its middle rows outwards, two rows a frame
static BOOL IntroCommand_OpenBand(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    switch (work->state) {
    case 0:
        GFL_BGSystemSetBGEnabled(2, TRUE);
        GFL_BGSystemLoadScriptAreaLarge(2, 0, 8, 64, 2, cmd->bandScreen, 0, 8, 64, 32);
        GFL_BGSystemQueueScriptLoad(2);
        work->state++;
        break;
    case 1:
        GFL_BGSystemLoadScriptAreaLarge(2, 0, 7, 64, 1, cmd->bandScreen, 0, 7, 64, 32);
        GFL_BGSystemLoadScriptAreaLarge(2, 0, 10, 64, 1, cmd->bandScreen, 0, 10, 64, 32);
        GFL_BGSystemQueueScriptLoad(2);
        work->state++;
        break;
    case 2:
        GFL_BGSystemLoadScriptAreaLarge(2, 0, 6, 64, 1, cmd->bandScreen, 0, 6, 64, 32);
        GFL_BGSystemLoadScriptAreaLarge(2, 0, 11, 64, 1, cmd->bandScreen, 0, 11, 64, 32);
        GFL_BGSystemQueueScriptLoad(2);
        work->state++;
        break;
    case 3:
        GFL_BGSystemLoadScriptAreaLarge(2, 0, 5, 64, 1, cmd->bandScreen, 0, 5, 64, 32);
        GFL_BGSystemLoadScriptAreaLarge(2, 0, 12, 64, 1, cmd->bandScreen, 0, 12, 64, 32);
        GFL_BGSystemQueueScriptLoad(2);
        work->state++;
        break;
    case 4:
        GFL_BGSystemLoadScriptAreaLarge(2, 0, 4, 64, 1, cmd->bandScreen, 0, 4, 64, 32);
        GFL_BGSystemLoadScriptAreaLarge(2, 0, 13, 64, 1, cmd->bandScreen, 0, 13, 64, 32);
        GFL_BGSystemQueueScriptLoad(2);
        work->state = 0;
        return TRUE;
    }
    return FALSE;
}

// Clears BG 2 two rows a frame, then hides it. The rows do not all match the ones that INTRO_COMMAND_OPEN_BAND fills
static BOOL IntroCommand_CloseBand(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    switch (work->state) {
    case 0:
        GFL_BGSystemFillScriptArea(2, 0, 0, 7, 64, 1, 0);
        GFL_BGSystemFillScriptArea(2, 0, 0, 16, 64, 1, 0);
        GFL_BGSystemQueueScriptLoad(2);
        work->state++;
        break;
    case 1:
        GFL_BGSystemFillScriptArea(2, 0, 0, 8, 64, 1, 0);
        GFL_BGSystemFillScriptArea(2, 0, 0, 15, 64, 1, 0);
        GFL_BGSystemQueueScriptLoad(2);
        work->state++;
        break;
    case 2:
        GFL_BGSystemFillScriptArea(2, 0, 0, 6, 64, 1, 0);
        GFL_BGSystemFillScriptArea(2, 0, 0, 14, 64, 1, 0);
        GFL_BGSystemQueueScriptLoad(2);
        work->state++;
        break;
    case 3:
        GFL_BGSystemFillScriptArea(2, 0, 0, 5, 64, 1, 0);
        GFL_BGSystemFillScriptArea(2, 0, 0, 13, 64, 1, 0);
        GFL_BGSystemQueueScriptLoad(2);
        work->state++;
        break;
    case 4:
        GFL_BGSystemSetBGEnabled(2, FALSE);
        work->state = 0;
        return TRUE;
    }
    return FALSE;
}

static BOOL IntroCommand_CreateObj(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_INTRO, cmd->heapId);
    CellActorSetup setup;

    cmd->objChars = CellActorSystem_LoadChars(arc, 10, 0, 0, cmd->heapId);
    cmd->objPalette = CellActorSystem_LoadPltt(arc, 11, 0, 0x20, cmd->heapId);
    cmd->objCellAnims = CellActorSystem_LoadCellAnims(arc, 9, 8, cmd->heapId);
    GFL_ArcToolFree(arc);
    setup = sObjSetup;
    cmd->obj = CellActor_Create(IntroGraphic_GetCellActorUnit(cmd->graphic), cmd->objChars, cmd->objPalette,
                                cmd->objCellAnims, &setup, 0, cmd->heapId);
    CellActor_SetVisible(cmd->obj, FALSE);
    return TRUE;
}

static BOOL IntroCommand_FreeObj(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    CellActorSystem_FreeChars(cmd->objChars);
    CellActorSystem_FreePltt(cmd->objPalette);
    CellActorSystem_FreeCellAnims(cmd->objCellAnims);
    CellActor_Delete(cmd->obj);
    return TRUE;
}

// Fades the actor in over 16 frames with the blend registers
enum {
    STEP_OBJ_IN_START = 0,
    STEP_OBJ_IN_DONE = 16,
};

static BOOL IntroCommand_ObjFadeIn(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    u32 i;

    switch (work->state) {
    case STEP_OBJ_IN_START:
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_NONE, (GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3),
                           0, 16);
        CellActor_SetObjMode(cmd->obj, GX_OAM_MODE_XLU);
        CellActor_SetVisible(cmd->obj, TRUE);
        work->state++;
        break;
    case STEP_OBJ_IN_DONE:
        for (i = 0; i < 3; i++) {
            if (CellActor_GetObjMode(cmd->obj) == GX_OAM_MODE_XLU) {
                CellActor_SetObjMode(cmd->obj, GX_OAM_MODE_NORMAL);
            }
        }
        work->state = STEP_OBJ_IN_START;
        return TRUE;
    default:
        work->state++;
        reg_G2_BLDALPHA = work->state | ((16 - work->state) << 8);
        break;
    }
    return FALSE;
}

enum {
    STEP_OBJ_OUT_START = 0,
    STEP_OBJ_OUT_DONE = 16,
};

static BOOL IntroCommand_ObjFadeOut(IntroCommand *cmd, IntroCommandWork *work, s32 *args) {
    u32 i;

    switch (work->state) {
    case STEP_OBJ_OUT_START:
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_NONE, (GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3),
                           16, 0);
        for (i = 0; i < 3; i++) {
            CellActor_SetObjMode(cmd->obj, GX_OAM_MODE_XLU);
        }
        work->state++;
        break;
    case STEP_OBJ_OUT_DONE:
        for (i = 0; i < 3; i++) {
            CellActor_SetObjMode(cmd->obj, GX_OAM_MODE_NORMAL);
            CellActor_SetVisible(cmd->obj, FALSE);
        }
        work->state = STEP_OBJ_OUT_START;
        return TRUE;
    default:
        work->state++;
        reg_G2_BLDALPHA = (16 - work->state) | (work->state << 8);
        break;
    }
    return FALSE;
}

static BOOL IntroCond_PlayerIsMale(IntroCommand *cmd) {
    if (getTrainerGender(cmd->param->playerInfo) == GENDER_MALE) {
        return TRUE;
    }
    return FALSE;
}

static void IntroWord_PlayerName(IntroCommand *cmd, u32 slot) {
    copyVarForText(IntroMessage_GetWordSet(cmd->msg), slot, cmd->param->playerInfo);
}

static void IntroWord_RivalName(IntroCommand *cmd, u32 slot) {
    GFL_WordSetLoadString(IntroMessage_GetWordSet(cmd->msg), slot, cmd->param->rivalName);
}

IntroCommand *IntroCommand_Create(IntroG3d *g3d, IntroParticle *particle, IntroMultiCellSprite *multiCellSprite,
                                  IntroParam *param, IntroGraphic *graphic, HeapID heapId) {
    IntroCommand *cmd = GFL_HeapAllocate(heapId, sizeof(IntroCommand), TRUE, "intro_cmd.c", 1804);

    cmd->heapId = heapId;
    cmd->param = param;
    cmd->multiCellSprite = multiCellSprite;
    cmd->g3d = g3d;
    cmd->particle = particle;
    cmd->graphic = graphic;
    cmd->saveTask = param->saveTask;
    cmd->msg = IntroMessage_Create(heapId);
    return cmd;
}

void IntroCommand_Free(IntroCommand *cmd) {
    IntroMessage_Free(cmd->msg);
    GFL_HeapFree(cmd);
}

// Runs the commands, and when they have all ended, starts the next one, and the ones that run with it. A jump to
// another script happens at once
BOOL IntroCommand_Update(IntroCommand *cmd) {
    int i;
    const IntroCommandEntry *entry;

    IntroMessage_Update(cmd->msg);
    if (IntroCommand_RunCommands(cmd) == FALSE) {
        for (i = 0; i < RUNNING_MAX + 1; i++) {
            entry = &IntroScript_Get(cmd->script)[cmd->pc];
            if (entry->cmd == INTRO_COMMAND_GOTO) {
                sCommands[entry->cmd](cmd, &cmd->work[i], (s32 *)entry->args);
                entry = IntroScript_Get(cmd->script);
            }
            if (entry->cmd == INTRO_COMMAND_END) {
                return FALSE;
            }
            cmd->pc++;
            if (!IntroCommand_Start(cmd, entry)) {
                break;
            }
        }
    }
    return TRUE;
}

// Puts a command in a free slot, and returns whether the next one starts with it
static BOOL IntroCommand_Start(IntroCommand *cmd, const IntroCommandEntry *entry) {
    int i;

    for (i = 0; i < RUNNING_MAX; i++) {
        if (cmd->running[i] == NULL) {
            cmd->running[i] = entry;
            break;
        }
    }
    return entry->runNext;
}

// Returns TRUE while a command is still running
static BOOL IntroCommand_RunCommands(IntroCommand *cmd) {
    BOOL running = FALSE;
    int i;
    const IntroCommandEntry *entry;

    for (i = 0; i < RUNNING_MAX; i++) {
        entry = cmd->running[i];
        if (entry != NULL) {
            if (sCommands[entry->cmd](cmd, &cmd->work[i], (s32 *)entry->args) == FALSE) {
                running = TRUE;
            } else {
                IntroCommand_End(cmd, i);
            }
        }
    }
    return running;
}

static void IntroCommand_End(IntroCommand *cmd, u8 slot) {
    cmd->running[slot] = NULL;
    cmd->work[slot].state = 0;
    cmd->work[slot].counter = 0;
}
