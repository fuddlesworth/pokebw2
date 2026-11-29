// The Battle Recorder's menu screen: it runs one of br_btn.c's button menus until the player chooses a screen or goes
// back, and changes the Battle Recorder's color when the player touches a sidebar. The name is a guess: the ROM gives
// none, and br_core.c runs it as BATTLE_RECORDER_PROCID_MENU

#include "types.h"
#include "app/battle_recorder/battle_recorder_button.h"
#include "app/battle_recorder/battle_recorder_button_data.h"
#include "app/battle_recorder/battle_recorder_core.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "app/battle_recorder/battle_recorder_menu_proc.h"
#include "app/battle_recorder/battle_recorder_proc_system.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "constants/sound.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_tcb.h"
#include "system/sound/sound_system.h"

#define BATTLE_RECORDER_MENU_COLOR_NUMBER 7

typedef struct {
    BattleRecorderButtonSystem *buttonSystem;
    BattleRecorderBallEffect *ballEffect;
    TCB *vblankTcb;
    BattleRecorderMenuProcParam *param;
    // Set by the VBlank task when it has loaded the new color
    BOOL isColorLoaded;
    HeapID heapId;
} BattleRecorderMenuWork;

static BOOL BattleRecorderMenu_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderMenu_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderMenu_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static void BattleRecorderMenu_VBlankLoadColor(TCB *tcb, void *data);

const GameProcFunctions BATTLE_RECORDER_MENU_PROC_FUNCTIONS = {
    BattleRecorderMenu_ProcInit,
    BattleRecorderMenu_ProcMain,
    BattleRecorderMenu_ProcExit,
};

static BOOL BattleRecorderMenu_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderMenuProcParam *p = param;
    BattleRecorderMenuWork *work;

    work =
        GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderMenuWork), BattleRecorderProcSystem_GetHeapID(p->procSystem));
    MI_CpuFill8(work, 0, sizeof(BattleRecorderMenuWork));
    work->param = p;
    work->heapId = BattleRecorderProcSystem_GetHeapID(p->procSystem);

    BattleRecorderResource_UnloadCommonPltt(p->res, CELL_ACTOR_SURFACE_MAIN);
    BattleRecorderResource_UnloadCommonPltt(p->res, CELL_ACTOR_SURFACE_SUB);
    BattleRecorderResource_LoadCommonPltt(p->res, CELL_ACTOR_SURFACE_MAIN, work->heapId);
    BattleRecorderResource_LoadCommonPltt(p->res, CELL_ACTOR_SURFACE_SUB, work->heapId);
    if (p->menuID < BATTLE_RECORDER_MENUID_GBV_TOP) {
        BattleRecorderResource_LoadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_MENU_BROWSE, work->heapId);
    } else {
        BattleRecorderResource_LoadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_MENU_ONLINE, work->heapId);
    }

    work->ballEffect = BattleRecorderBallEffect_Init(p->unit, p->res, CELL_ACTOR_SURFACE_SUB, work->heapId);
    work->buttonSystem = BattleRecorderButtonSystem_Init(p->menuID, p->unit, p->res, p->recordInfo, p->buttonRecovery,
                                                         work->ballEffect, work->heapId);

    if (p->fadeType == BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_AND_ALPHA) {
        BattleRecorderFade_SetAlpha(p->fade, BATTLE_RECORDER_FADE_DISPLAY_SUB, 0);
    } else {
        BattleRecorderFade_SetAlpha(p->fade, BATTLE_RECORDER_FADE_DISPLAY_BOTH, 0);
    }
    return TRUE;
}

static BOOL BattleRecorderMenu_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderMenuProcParam *p = param;
    BattleRecorderMenuWork *work = data;

    if (p->menuID < BATTLE_RECORDER_MENUID_GBV_TOP) {
        BattleRecorderResource_UnloadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_MENU_BROWSE);
    } else {
        BattleRecorderResource_UnloadBG(p->res, BATTLE_RECORDER_RESOURCE_BG_MENU_ONLINE);
    }
    BattleRecorderButtonSystem_Exit(work->buttonSystem);
    BattleRecorderBallEffect_Exit(work->ballEffect);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static BOOL BattleRecorderMenu_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    enum {
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_MAIN,
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_END,
        SEQUENCE_COLOR_FADEOUT_START,
        SEQUENCE_COLOR_FADEOUT_WAIT,
        SEQUENCE_COLOR_LOAD_START,
        SEQUENCE_COLOR_LOAD_WAIT,
        SEQUENCE_COLOR_FADEIN_START,
        SEQUENCE_COLOR_FADEIN_WAIT,
    };
    // The colors, in the order that touching a sidebar goes through them
    static const u32 sBattleRecorderMenuColors[BATTLE_RECORDER_MENU_COLOR_NUMBER] = { 0, 2, 3, 4, 5, 6, 7 };
    BattleRecorderMenuProcParam *p = param;
    BattleRecorderMenuWork *work = data;

    switch (*state) {
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(p->fade, p->fadeType, BATTLE_RECORDER_FADE_DISPLAY_BOTH,
                                     BATTLE_RECORDER_FADE_DIRECTION_IN);
        *state = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p->fade)) {
            *state = SEQUENCE_MAIN;
        }
        break;
    case SEQUENCE_MAIN:
        // Only the top menus change the color, when a sidebar is touched
        if (p->menuID <= BATTLE_RECORDER_MENUID_BROWSE_DELETE_OTHER &&
            !BattleRecorderButtonSystem_IsBusy(work->buttonSystem)) {
            u32 x;
            u32 y;

            if (GFL_HIDGetTouchPressedPoint(&x, &y) && (x < 8 || x > 248)) {
                GFL_SoundSEPlay(SEQ_SE_BREC_06);
                *state = SEQUENCE_COLOR_FADEOUT_START;
                break;
            }
        }
        BattleRecorderButtonSystem_Main(work->buttonSystem);
        if (BattleRecorderButtonSystem_GetInput(work->buttonSystem, &p->nextProcID, &p->nextMode) !=
            BATTLE_RECORDER_BUTTON_INPUT_NONE) {
            *state = SEQUENCE_FADEOUT_START;
        }
        break;
    case SEQUENCE_FADEOUT_START:
        if (p->nextProcID == BATTLE_RECORDER_PROCID_MUSICAL_SEND) {
            BattleRecorderFade_StartFade(p->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_AND_ALPHA,
                                         BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        } else {
            BattleRecorderFade_StartFade(p->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                         BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        }
        *state = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p->fade)) {
            *state = SEQUENCE_END;
        }
        break;
    case SEQUENCE_END:
        switch (BattleRecorderButtonSystem_GetInput(work->buttonSystem, &p->nextProcID, &p->nextMode)) {
        case BATTLE_RECORDER_BUTTON_INPUT_SELECT:
            BattleRecorderProcSystem_Push(p->procSystem, p->nextProcID);
            return TRUE;
        case BATTLE_RECORDER_BUTTON_INPUT_EXIT:
            BattleRecorderProcSystem_Pop(p->procSystem);
            *p->result = BattleRecorderButtonSystem_GetExitResult(work->buttonSystem);
            return TRUE;
        }
        break;
    case SEQUENCE_COLOR_FADEOUT_START: {
        u32 color;
        u32 i;

        color = BattleRecorderResource_GetColor(p->res);
        for (i = 0; i < BATTLE_RECORDER_MENU_COLOR_NUMBER; i++) {
            if (color == sBattleRecorderMenuColors[i]) {
                color = sBattleRecorderMenuColors[(i + 1) % BATTLE_RECORDER_MENU_COLOR_NUMBER];
                break;
            }
        }
        BattleRecorderResource_SetColor(p->res, color);
        BattleRecorderFade_SetColor(p->fade, BattleRecorderResource_GetFadeColor(p->res));
        BattleRecorderFade_StartFade(p->fade, BATTLE_RECORDER_FADE_TYPE_PLTT, BATTLE_RECORDER_FADE_DISPLAY_BOTH,
                                     BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *state = SEQUENCE_COLOR_FADEOUT_WAIT;
        break;
    }
    case SEQUENCE_COLOR_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p->fade)) {
            *state = SEQUENCE_COLOR_LOAD_START;
        }
        break;
    case SEQUENCE_COLOR_LOAD_START:
        work->vblankTcb = GFL_VBlankTCBAdd(BattleRecorderMenu_VBlankLoadColor, work, 0);
        work->isColorLoaded = FALSE;
        *state = SEQUENCE_COLOR_LOAD_WAIT;
        break;
    case SEQUENCE_COLOR_LOAD_WAIT:
        if (work->isColorLoaded) {
            GFL_TCBRemove(work->vblankTcb);
            *state = SEQUENCE_COLOR_FADEIN_START;
        }
        break;
    case SEQUENCE_COLOR_FADEIN_START:
        BattleRecorderFade_StartFade(p->fade, BATTLE_RECORDER_FADE_TYPE_PLTT, BATTLE_RECORDER_FADE_DISPLAY_BOTH,
                                     BATTLE_RECORDER_FADE_DIRECTION_IN);
        *state = SEQUENCE_COLOR_FADEIN_WAIT;
        break;
    case SEQUENCE_COLOR_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p->fade)) {
            *state = SEQUENCE_MAIN;
        }
        break;
    }

    BattleRecorderBallEffect_Main(work->ballEffect);
    return FALSE;
}

// Loads the palettes of the new color, once
static void BattleRecorderMenu_VBlankLoadColor(TCB *tcb, void *data) {
    BattleRecorderMenuWork *work = data;
    BattleRecorderMenuProcParam *p = work->param;

    if (!work->isColorLoaded) {
        BattleRecorderResource_LoadColorPlttToFade(p->res, p->fade, work->heapId);
    }
    work->isColorLoaded = TRUE;
}
