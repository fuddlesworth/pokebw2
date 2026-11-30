// The ROM names this file btlv_core.c.
#include "types.h"
#include "app/bag/bag.h"
#include "battle/ai/ai_trainer_ai.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"
#include "battle/battle_string.h"
#include "battle/battle_tables.h"
#include "battle/client/client.h"
#include "battle/select/select_bag_main.h"
#include "battle/select/select_choice_main.h"
#include "battle/select/select_party_list_main.h"
#include "battle/select/select_pokemon_select.h"
#include "battle/select/select_position_pokemon.h"
#include "battle/select/select_scenario_main.h"
#include "battle/view/view_cell_actor.h"
#include "battle/view/view_core.h"
#include "battle/view/view_input.h"
#include "battle/view/view_lower_screen.h"
#include "constants/arc.h"
#include "constants/battle.h"
#include "constants/battle_view_effects.h"
#include "constants/text_banks.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_trainer_tool.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_gf_font.h"
#include "text/system/battle_view_core.h"

// The procedure each display command starts
typedef struct BattleViewCommandEntry {
    u32 cmd;
    BattleViewMainProc proc;
} BattleViewCommandEntry;

struct BattleViewCore {
    BattleMainModule *mainModule;
    BattleClient *client;
    BattlePokemonCon *pokemonCon;
    u8 clientId;
    u32 cmd;
    BattleViewMainProc mainProc;
    s32 seq;
    BattleViewSubProc subProc;
    u8 work[0x80];
    StringBuf *stringBuffer;
    Font *font;
    Font *font2;
    // The action being chosen
    BattleAction *action;
    BattleMon *mon;
    u32 monId;
    u32 result;
    BattleBagParam ov286;
    BattlePartyListParam ov287;
    BattleScenarioParam ov288;
    BattleChoiceParam ov289;
    BattleViewPokemonSelectParam *selectParam;
    BattleViewInputRecorderParam recorderParam;
    BattleViewSelectTargetParam *rotationParam;
    u8 subSequence;
    // Set for a mon that chooses after the first one this turn (BattleViewLowerScreen's slot)
    u8 laterMon;
    u8 padding1B6[6]; // Never read or written; six bytes before tcbManager
    TCBExManager *tcbManager;
    BattleViewUpperScreen *upperScreen;
    BattleViewLowerScreen *lowerScreen;
    HeapID heapId;
};

// The work of the capture demo's procedure
typedef struct BattleViewCaptureDemoWork {
    MessageData *messageData;
    s32 wait;
    u8 savedKeys;
} BattleViewCaptureDemoWork;

typedef struct BattleViewPositionEffectWork {
    u16 move;
    u32 type;
    u16 unk08; // Cleared by both starters, never read
    u8 pos;
} BattleViewPositionEffectWork;

typedef struct BattleViewMultiEffectWork {
    u8 pos[6];
    u8 count;
    u16 seq;
    u32 type;
    u16 move;
} BattleViewMultiEffectWork;

typedef struct BattleViewMonEffectWork {
    u8 pos;
    u8 clientId;
    u8 slot;
    u8 monId;
} BattleViewMonEffectWork;

typedef struct BattleViewSwapWork {
    u8 clientId;
    u8 viewPosition1;
    u8 viewPosition2;
    u8 slot1;
    u8 slot2;
    u8 position1;
    u8 pos2;
} BattleViewSwapWork;

typedef struct BattleViewRotateWork {
    u8 clientId;
    u8 dir;
    u8 viewPosition[3];
    u8 pos[3];
} BattleViewRotateWork;

// The display commands that run a procedure of their own
const BattleViewCommandEntry BATTLE_VIEW_COMMAND_PROCS[2] = {
    { BATTLE_VIEW_COMMAND_BATTLE_START, BattleViewCore_CommandBattleStart },
    { BATTLE_VIEW_COMMAND_CAPTURE_DEMO, BattleViewCore_CommandCaptureDemo },
};

const BGSystemLCDConfig BATTLE_VIEW_LCD_CONFIG = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_3, GX_BG0_AS_3D };

const CellActorSystemSetup BATTLE_VIEW_CELL_ACTOR_SETUP = { 0, 0, 0, 512, 4, 124, 4, 124, 0, 56, 48, 48, 48, 16, 16 };

const BGSystemVRAMConfig BATTLE_VIEW_VRAM_CONFIG = {
    GX_VRAM_BG_128_D,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_64_E,  GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_01_AB, GX_VRAM_TEXPLTT_01_FG,   GX_OBJVRAMMODE_CHAR_1D_64K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static inline void BattleViewCore_SetSubProc(BattleViewCore *core, BattleViewSubProcFn main) {
    core->subProc.init = NULL;
    core->subProc.main = main;
    core->subProc.arg = core;
    core->subProc.seq = 0;
}

static inline BOOL BattleViewCore_RunSubProc(BattleViewCore *core) {
    if (core->subProc.init != NULL) {
        if (core->subProc.init(&core->subProc.seq, core->subProc.arg)) {
            core->subProc.init = NULL;
            core->subProc.seq = 0;
        }
        return FALSE;
    }
    if (core->subProc.main != NULL) {
        if (core->subProc.main(&core->subProc.seq, core->subProc.arg)) {
            core->subProc.main = NULL;
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

void BattleViewCore_InitSystem(HeapID heapId) {
    BattleViewCore_InitGraphics(heapId);
    GFL_OvlLoad(OVERLAY_ID(168));
    GX_SetBankForLCDC(0x80);
    GFL_OvlLoad(OVERLAY_ID(169));
    if (!GFL_NetIsWifi()) {
        GFL_OvlLoad(OVERLAY_TRAINER_AI);
    }
}

void BattleViewCore_ExitSystem(void) {
    BattleViewCore_ExitGraphics();
    GFL_OvlUnload(OVERLAY_ID(168));
    GFL_OvlUnload(OVERLAY_ID(169));
    if (!GFL_NetIsWifi()) {
        GFL_OvlUnload(OVERLAY_TRAINER_AI);
    }
}

void BattleViewCore_ResetGraphics(HeapID heapId) {
    BattleViewCore_ExitGraphics();
    BattleViewCore_InitGraphics(heapId);
}

void BattleViewCore_InitGraphics(HeapID heapId) {
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_TextRndInitColorIndexLUT();
    GFL_BGSystemSetVRAMBanks(&BATTLE_VIEW_VRAM_CONFIG);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GFL_BGSystemSetLCDConfig(&BATTLE_VIEW_LCD_CONFIG);
    GFL_G3DSystemCreate(FALSE, 2, 0, 1, 0, heapId, NULL);
    GFL_G3DSystemSetSwapBufferParams(1, 0);
    G3X_AlphaBlend(TRUE);
    G3X_EdgeMarking(FALSE);
    G3X_AntiAlias(TRUE);
    G3X_SetFog(FALSE, 0, 0, 0);
    G2_SetBG0Priority(1);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1,
                       GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 |
                           GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD,
                       0x1f, 3);
    CellActorSystem_Create(&BATTLE_VIEW_CELL_ACTOR_SETUP, &BATTLE_VIEW_VRAM_CONFIG, heapId);
}

void BattleViewCore_ExitGraphics(void) {
    BattleViewEffect_Exit();
    CellActorSystem_Delete();
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    GFL_G3DSystemFree();
}

BattleViewCore *BattleViewCore_Create(BattleMainModule *mainModule, BattleClient *client, BattlePokemonCon *pokemonCon,
                                      u32 commCompetitor, HeapID heapId) {
    BattleViewCore *core;

    core = GFL_HeapAllocate(heapId, sizeof(BattleViewCore), FALSE, "btlv_core.c", 307);
    core->mainModule = mainModule;
    core->client = client;
    core->pokemonCon = pokemonCon;
    core->clientId = BattleClient_GetClientId(client);
    core->cmd = BATTLE_VIEW_COMMAND_IDLE;
    core->heapId = heapId;
    core->stringBuffer = GFL_StringBufCreate(0x300, heapId);
    core->font = GFL_FontCreate(0x17, 0, 0, 0, heapId);
    core->font2 = GFL_FontCreate(0x17, 2, 0, 0, heapId);
    core->tcbManager = GFL_TCBExManagerCreate(heapId, heapId, 0x40, 0x80);
    core->upperScreen = BattleViewUpperScreen_Create(core, core->mainModule, pokemonCon, core->tcbManager, core->font,
                                                     core->font2, core->clientId, heapId);
    core->lowerScreen = BattleViewLowerScreen_Create(core, core->mainModule, pokemonCon, core->tcbManager, core->font,
                                                     core->client, commCompetitor, heapId);
    core->mainProc = NULL;
    core->seq = 0;
    core->subSequence = 0;
    BattleString_Init(mainModule, core->clientId, pokemonCon, heapId);
    return core;
}

void BattleViewCore_Delete(BattleViewCore *core) {
    BattleString_Exit();
    BattleViewLowerScreen_Delete(core->lowerScreen);
    BattleViewUpperScreen_Delete(core->upperScreen);
    GFL_TCBExManagerFree(core->tcbManager);
    GFL_StringBufFree(core->stringBuffer);
    GFL_FontFree(core->font);
    GFL_FontFree(core->font2);
    GFL_HeapFree(core);
}

void BattleViewCore_Update(BattleViewCore *core) {
    GFL_TCBExManagerUpdate(core->tcbManager);
    BattleViewEffect_Main();
}

void BattleViewCore_StartCommand(BattleViewCore *core, u32 cmd) {
    u32 i;

    for (i = 0; i < 2; i++) {
        if (cmd == BATTLE_VIEW_COMMAND_PROCS[i].cmd) {
            core->cmd = cmd;
            core->mainProc = BATTLE_VIEW_COMMAND_PROCS[i].proc;
            core->seq = 0;
            return;
        }
    }
}

BOOL BattleViewCore_WaitCommand(BattleViewCore *core) {
    if (core->cmd != BATTLE_VIEW_COMMAND_IDLE) {
        if (core->mainProc(core, &core->seq, core->work)) {
            core->cmd = BATTLE_VIEW_COMMAND_IDLE;
            core->mainProc = NULL;
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

void *BattleViewCore_GetWork(BattleViewCore *core, u32 size) {
    return core->work;
}

// The steps of the battle's start: set the effect up, send the mons out, then wait for the send-out and show the
// recorder's screen in a recording
enum {
    BATTLE_VIEW_CORE_BATTLE_START_SEQUENCE_SETUP,
    BATTLE_VIEW_CORE_BATTLE_START_SEQUENCE_START_ENCOUNTER,
    BATTLE_VIEW_CORE_BATTLE_START_SEQUENCE_WAIT_ENCOUNTER,
};

BOOL BattleViewCore_CommandBattleStart(BattleViewCore *core, s32 *seq, void *arg) {
    void *data;

    switch (*seq) {
    case BATTLE_VIEW_CORE_BATTLE_START_SEQUENCE_SETUP:
        data = BattleViewEffect_CreateSetup(core->mainModule, core->upperScreen, core->heapId);
        BattleViewEffect_Init(data, core->font2, core->heapId);
        GFL_HeapFree(data);
        BattleViewUpperScreen_Setup(core->upperScreen);
        BattleViewLowerScreen_CreateInput(core->lowerScreen);
        (*seq)++;
        break;
    case BATTLE_VIEW_CORE_BATTLE_START_SEQUENCE_START_ENCOUNTER:
        BattleViewUpperScreen_StartEncounter(core->upperScreen, BattleClient_IsChapterSkipping(core->client));
        (*seq)++;
        break;
    case BATTLE_VIEW_CORE_BATTLE_START_SEQUENCE_WAIT_ENCOUNTER:
        if (BattleViewUpperScreen_WaitEncounter(core->upperScreen)) {
            if (BattleClient_IsRecordPlay(core->client)) {
                core->recorderParam.chapter = 1;
                core->recorderParam.targetChapter = 1;
                core->recorderParam.maxChapter = BattleClient_GetRecordMaxChapter(core->client);
                core->recorderParam.mode = BATTLE_VIEW_RECORDER_MESSAGE_NONE;
                if (!BattleClient_IsChapterSkipping(core->client)) {
                    BattleViewLowerScreen_ShowRecorderScreen(core->lowerScreen, &core->recorderParam);
                }
            }
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of the capture demo: the encounter, Tackle and Growl with the message of each, the hint to use a ball,
// the command menu and the bag, the throw and the caught message, then the key cursor it saved is put back
enum {
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_SETUP,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_START_ENCOUNTER,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_ENCOUNTER_MESSAGE,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_START_COMMAND_DEMO,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_WAIT_COMMAND,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_MESSAGE_TACKLE,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_EFFECT_TACKLE,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_DAMAGE_TACKLE,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_MESSAGE_GROWL,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_EFFECT_GROWL,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_RANK_DOWN,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_MESSAGE_RANK_DOWN,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_MESSAGE_BALL_HINT,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_START_COMMAND_DEMO_AGAIN,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_START_ITEM_SELECT,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_MESSAGE_BIANCA_BALL,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_THROW_BALL,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_MESSAGE_CAUGHT,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_PLAY_CAUGHT_BGM,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_WAIT_BGM_END,
    BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_RESTORE_KEY_CURSOR,
};

BOOL BattleViewCore_CommandCaptureDemo(BattleViewCore *core, s32 *seq, void *arg) {
    BattleViewCaptureDemoWork *work = arg;
    void *data;
    u8 *keys;
    BattleMon *mon;

    switch (*seq) {
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_SETUP:
        data = BattleViewEffect_CreateSetup(core->mainModule, core->upperScreen, core->heapId);
        BattleViewEffect_Init(data, core->font2, core->heapId);
        GFL_HeapFree(data);
        keys = BattleViewLowerScreen_GetKeyCursorFlag(core->lowerScreen);
        work->savedKeys = *keys;
        *keys = 0;
        BattleViewUpperScreen_Setup(core->upperScreen);
        BattleViewLowerScreen_CreateInput(core->lowerScreen);
        work->messageData =
            GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BATTLE_VIEW_CORE, core->heapId);
        work->wait = 0;
        (*seq)++;
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_START_ENCOUNTER:
        BattleViewUpperScreen_StartEncounter(core->upperScreen, 0);
        (*seq)++;
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_ENCOUNTER_MESSAGE:
        if (BattleViewUpperScreen_WaitEncounter(core->upperScreen)) {
            BattleViewStringParam param;

            mon = BattleViewCore_GetMonAtViewPosition(core, 0);
            BattleView_StringParam_Setup(&param, BATTLE_VIEW_STRING_STD, 0x45);
            BattleView_StringParam_AddArg(&param, GetMonID(mon));
            BattleView_StringParam_SetWait(&param, 0);
            BattleViewCore_PrintMessage(core, &param);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_START_COMMAND_DEMO:
        core->mon = BattleViewCore_GetMonAtViewPosition(core, 0);
        core->monId = GetMonID(core->mon);
        core->action = 0;
        core->result = 0;
        core->laterMon = 0;
        BattleViewLowerScreen_StartCommandDemo(core->lowerScreen, core->mon, core->laterMon, 0);
        (*seq)++;
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_WAIT_COMMAND:
        if (BattleViewLowerScreen_GetCommandResult(core->lowerScreen)) {
            BattleViewLowerScreen_StartMoveDemo(core->lowerScreen, core->mon, core->action);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_MESSAGE_TACKLE:
        if (BattleViewLowerScreen_GetCommandResult(core->lowerScreen)) {
            BattleViewCore_StartMessageMove(core, GetMonID(BattleViewCore_GetMonAtViewPosition(core, 0)), 0x21);
            BattleViewLowerScreen_ResetScreen(core->lowerScreen);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_EFFECT_TACKLE:
        if (BattleViewCore_WaitMessage(core) && BattleViewLowerScreen_IsIdle(core->lowerScreen)) {
            BattleViewUpperScreen_StartMoveEffect(core->upperScreen, 0, 1, 0x21,
                                                  PML_MoveGetParam(0x21, MOVE_PARAM_TARGET), 0, 0);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_DAMAGE_TACKLE:
        if (BattleViewUpperScreen_WaitMoveEffect(core->upperScreen)) {
            mon = BattleViewCore_GetMonAtViewPosition(core, 1);
            BattleViewEffect_CalculationGaugeHP(1, (s32)GetBattleMonStat(mon, BATTLEMON_MAX_HP) / 6);
            BattleViewEffect_StartDamage(1, 0x21);
            BattleViewCore_PlaySE(core, 0x564);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_MESSAGE_GROWL:
        if (BattleViewUpperScreen_WaitDamage(core->upperScreen)) {
            BattleViewCore_StartMessageMove(core, GetMonID(BattleViewCore_GetMonAtViewPosition(core, 1)), 0x2d);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_EFFECT_GROWL:
        if (BattleViewCore_WaitMessage(core)) {
            BattleViewUpperScreen_StartMoveEffect(core->upperScreen, 1, 0, 0x2d,
                                                  PML_MoveGetParam(0x2d, MOVE_PARAM_TARGET), 0, 0);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_RANK_DOWN:
        if (BattleViewUpperScreen_WaitMoveEffect(core->upperScreen)) {
            BattleViewCore_StartRankDownEffect(core, 0);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_MESSAGE_RANK_DOWN:
        if (BattleViewCore_WaitRankEffect(core, 0)) {
            BattleViewStringParam param;

            mon = BattleViewCore_GetMonAtViewPosition(core, 0);
            BattleView_StringParam_Setup(&param, BATTLE_VIEW_STRING_SET, 0x5a);
            BattleView_StringParam_AddArg(&param, GetMonID(mon));
            BattleView_StringParam_AddArg(&param, 1);
            BattleView_StringParam_AddArg(&param, 0);
            BattleView_StringParam_SetWait(&param, 0);
            BattleViewCore_StartMessage(core, &param);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_MESSAGE_BALL_HINT:
        if (BattleViewCore_WaitMessage(core)) {
            GFL_MessageDataLoadStringBuffer(work->messageData, BattleViewCore_Text_JustHaveUsePoke, core->stringBuffer);
            BattleViewCore_StartMessageString(core, core->stringBuffer, 0, NULL);
            work->wait = 60;
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_START_COMMAND_DEMO_AGAIN:
        if (BattleViewCore_WaitMessage(core) && --work->wait == 0) {
            BattleViewLowerScreen_StartCommandDemo(core->lowerScreen, core->mon, core->laterMon, core->action);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_START_ITEM_SELECT:
        if (BattleViewLowerScreen_GetCommandResult(core->lowerScreen)) {
            BattleClientCommand_StartItemSelect(core, BATTLE_BAG_MODE_CAPTURE_DEMO, 0, 0, 1, 0);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_MESSAGE_BIANCA_BALL:
        if (BattleViewCore_WaitItemSelect(core)) {
            GFL_MessageDataLoadStringBuffer(work->messageData, BattleViewCore_Text_BiancaUsedPokeBall,
                                            core->stringBuffer);
            BattleViewCore_StartMessageString(core, core->stringBuffer, 0, NULL);
            BattleViewLowerScreen_ResetScreen(core->lowerScreen);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_THROW_BALL:
        if (BattleViewCore_WaitMessage(core) && !BattleViewEffect_IsBusy()) {
            BattleViewEffect_StartBallThrow(1, 4, 3, 1, 0);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_MESSAGE_CAUGHT:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewStringParam param;

            mon = BattleViewCore_GetMonAtViewPosition(core, 1);
            BattleView_StringParam_Setup(&param, BATTLE_VIEW_STRING_STD, 0x41);
            BattleView_StringParam_AddArg(&param, GetMonID(mon));
            BattleViewCore_StartMessage(core, &param);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_PLAY_CAUGHT_BGM:
        if (BattleViewCore_IsMessageJustDone(core)) {
            GFL_SoundBGMPlay(0x518, 0xffff);
        }
        if (BattleViewCore_WaitMessage(core)) {
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_WAIT_BGM_END:
        if (!GFL_SoundBGMIsPlaying()) {
            BattleViewEffect_Resume();
            GFL_MessageDataFree(work->messageData);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_CAPTURE_DEMO_SEQUENCE_RESTORE_KEY_CURSOR:
        *BattleViewLowerScreen_GetKeyCursorFlag(core->lowerScreen) = work->savedKeys;
        return TRUE;
    }
    return FALSE;
}

BattleMon *BattleViewCore_GetMonAtViewPosition(BattleViewCore *core, u32 index) {
    return PokemonCon_GetPositionMonInner(core->pokemonCon, ViewPositionToBattlePosition(core->mainModule, index));
}

// The steps of the command's selection: start it, then wait for its result
enum {
    BATTLE_VIEW_CORE_COMMAND_SELECT_SEQUENCE_START,
    BATTLE_VIEW_CORE_COMMAND_SELECT_SEQUENCE_WAIT,
};

BOOL BattleViewCore_ProcCommandSelect(BattleViewCore *core, s32 *seq, void *data) {
    switch (*seq) {
    case BATTLE_VIEW_CORE_COMMAND_SELECT_SEQUENCE_START:
        BattleViewLowerScreen_StartCommandSelect(core->lowerScreen, core->mon, core->laterMon,
                                                 BattleClient_GetShooterEnergy(core->client), core->action);
        (*seq)++;
    case BATTLE_VIEW_CORE_COMMAND_SELECT_SEQUENCE_WAIT:
        core->result = BattleViewLowerScreen_GetCommandResult(core->lowerScreen);
        if (core->result != 0) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of the target's selection: start it, then wait for it to be done
enum {
    BATTLE_VIEW_CORE_TARGET_SELECT_SEQUENCE_START,
    BATTLE_VIEW_CORE_TARGET_SELECT_SEQUENCE_WAIT,
};

BOOL BattleViewCore_ProcTargetSelect(BattleViewCore *core, s32 *seq, void *data) {
    switch (*seq) {
    case BATTLE_VIEW_CORE_TARGET_SELECT_SEQUENCE_START:
        BattleViewLowerScreen_StartTargetSelect(core->lowerScreen, core->mon, core->action);
        (*seq)++;
        break;
    case BATTLE_VIEW_CORE_TARGET_SELECT_SEQUENCE_WAIT:
        if (BattleViewLowerScreen_IsTargetSelectDone(core->lowerScreen)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void BattleViewCore_SetMainProc(BattleViewCore *core, BattleViewMainProc proc) {
    core->mainProc = proc;
    core->seq = 0;
}

void BattleViewCore_ClearMainProc(BattleViewCore *core) {
    core->mainProc = NULL;
    core->seq = 0;
}

BOOL BattleViewCore_RunMainProc(BattleViewCore *core) {
    if (core->mainProc != NULL) {
        if (core->mainProc(core, &core->seq, core->work)) {
            core->mainProc = NULL;
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

void BattleViewCore_StartCommandSelect(BattleViewCore *core, BattleMon *mon, u32 laterMon, BattleAction *action) {
    core->mon = mon;
    core->monId = GetMonID(mon);
    core->action = action;
    core->result = 0;
    core->laterMon = laterMon;
    BattleViewCore_SetMainProc(core, BattleViewCore_ProcCommandSelect);
}

void BattleViewCore_StopCommandSelect(BattleViewCore *core) {
    BattleViewCore_CancelSelect(core);
}

u32 BattleViewCore_WaitCommandSelect(BattleViewCore *core) {
    if (BattleViewCore_RunMainProc(core)) {
        return core->result;
    }
    return 0;
}

void BattleViewCore_StartMoveSelect(BattleViewCore *core, BattleMon *mon, BattleAction *action) {
    core->mon = mon;
    core->monId = GetMonID(mon);
    core->action = action;
    BattleViewLowerScreen_StartMoveSelect(core->lowerScreen, core->mon, action);
    BattleViewCore_SetMainProc(core, BattleViewCore_ProcWaitSelect);
}

void BattleViewCore_StartRotationSelect(BattleViewCore *core, BattleViewSelectTargetParam *param,
                                        BattleAction *action) {
    BattleMon *mon;

    mon = param->mons[0].mon;
    core->mon = mon;
    core->monId = GetMonID(mon);
    core->rotationParam = param;
    core->action = action;
    BattleViewLowerScreen_StartRotationSelect(core->lowerScreen, param, action);
    BattleViewCore_SetMainProc(core, BattleViewCore_ProcWaitSelect);
}

void BattleViewCore_ResumeMoveSelect(BattleViewCore *core) {
    BattleViewLowerScreen_ResumeMoveSelect(core->lowerScreen);
    BattleViewCore_SetMainProc(core, BattleViewCore_ProcWaitSelect);
}

BOOL BattleViewCore_ProcWaitSelect(BattleViewCore *core, s32 *seq, void *data) {
    if (BattleViewLowerScreen_IsDone(core->lowerScreen)) {
        return TRUE;
    }
    return FALSE;
}

void BattleViewCore_StopMoveSelect(BattleViewCore *core) {
    BattleViewCore_CancelSelect(core);
}

BOOL BattleViewCore_WaitMoveSelect(BattleViewCore *core) {
    return BattleViewCore_RunMainProc(core);
}

void BattleViewCore_StartTargetSelect(BattleViewCore *core, BattleMon *mon, BattleAction *action) {
    core->mon = mon;
    core->monId = GetMonID(mon);
    core->action = action;
    BattleViewCore_SetMainProc(core, BattleViewCore_ProcTargetSelect);
}

u32 BattleViewCore_WaitTargetSelect(BattleViewCore *core) {
    if (BattleViewCore_RunMainProc(core)) {
        if (BattleViewLowerScreen_IsTargetChosen(core->lowerScreen)) {
            return BATTLE_VIEW_TARGET_SELECT_CHOSEN;
        }
        return BATTLE_VIEW_TARGET_SELECT_BACK;
    }
    return BATTLE_VIEW_TARGET_SELECT_NONE;
}

void BattleViewCore_StopTargetSelect(BattleViewCore *core) {
    BattleViewCore_CancelSelect(core);
}

void BattleViewCore_CancelSelect(BattleViewCore *core) {
    BattleViewEffect_StopIdleEffect();
    BattleViewLowerScreen_CancelProcs(core->lowerScreen);
    BattleViewCore_ClearMainProc(core);
}

void BattleViewCore_ResetScreenIfShown(BattleViewCore *core) {
    BattleViewLowerScreen_ResetScreenIfShown(core->lowerScreen);
}

void BattleViewCore_ResetScreen(BattleViewCore *core) {
    BattleViewLowerScreen_ResetScreen(core->lowerScreen);
}

BOOL BattleViewCore_IsScreenIdle(BattleViewCore *core) {
    return BattleViewLowerScreen_IsIdle(core->lowerScreen);
}

// Whether the party list plays its sound effects: in a communication battle, only in a net battle against two
// trainers
BOOL BattleViewCore_CanPlayListSE(BattleViewCore *core) {
    if (BattleSetup_GetBattleType(core->mainModule) == BTL_TYPE_COMM) {
        if (GetMultiMode(core->mainModule) == BATTLE_MULTI_MODE_NET_VS_AI) {
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

void BattleViewCore_SetupPokemonListParam(BattleViewCore *core, BattlePartyListParam *param, u8 mode, u8 partyIndex,
                                          u32 move) {
    u8 clientId;
    u8 trainerIndex;
    u8 index;

    clientId = BattleClient_GetClientId(core->client);
    param->party = GetClientPokemonParty(core->mainModule, clientId);
    param->isMulti = mode != BATTLE_PARTY_LIST_MODE_ITEM ? BattleMain_IsCommMulti(core->mainModule) : 0;
    if (param->isMulti) {
        param->allyParty = GetAllyPokemonParty(core->mainModule, clientId);
        trainerIndex = GetMultiTrainerIndex(core->mainModule, clientId);
    } else {
        param->allyParty = NULL;
        trainerIndex = 0;
    }
    param->mode = mode;
    param->multiTrainerIndex = trainerIndex;
    if (BattleSetup_GetBattleStyle(core->mainModule) != BTL_STYLE_ROTATION) {
        param->battlePositionCount = GetClientBattlerCount(core->mainModule, clientId);
    } else {
        param->battlePositionCount = 3;
    }
    switch (mode) {
    case BATTLE_PARTY_LIST_MODE_FORGET_MOVE:
    case BATTLE_PARTY_LIST_MODE_MOVE_INFO:
        index = partyIndex;
        break;
    default:
        index = 0;
        break;
    }
    param->partyIndex = index;
    param->switchOutPosition = partyIndex;
    param->move = move;
    param->slot = 0;
    param->heapId = core->heapId;
    param->font = core->font;
    param->battleStyle = BattleSetup_GetBattleStyle(core->mainModule);
    param->usingKeys = BattleViewLowerScreen_GetKeyCursorFlag(core->lowerScreen);
    param->tcbManager = BattleViewEffect_GetTCBManager();
    param->paletteFade = BattleViewEffect_GetPaletteFade();
    param->gameData = GetGameData(core->mainModule);
    param->quit = 0;
    param->playSound = BattleViewCore_CanPlayListSE(core);
    param->abort = 0;
    param->done = FALSE;
}

// The steps of the party list: fade out, start the list, take its choice and start the fade in, then wait for it; the
// default ends it
enum {
    BATTLE_VIEW_CORE_POKEMON_SELECT_SEQUENCE_FADE_OUT,
    BATTLE_VIEW_CORE_POKEMON_SELECT_SEQUENCE_START_LIST,
    BATTLE_VIEW_CORE_POKEMON_SELECT_SEQUENCE_LIST_DONE,
    BATTLE_VIEW_CORE_POKEMON_SELECT_SEQUENCE_FADE_IN_DONE,
};

void BattleClientCommand_StartPokemonList(BattleViewCore *core, const BattleViewPokemonListCommand *cmd, s32 partyIndex,
                                          u16 move, BattleViewPokemonSelectParam *select) {
    u32 count;
    u32 i;

    if (partyIndex < 0) {
        partyIndex = 0;
    }
    BattleViewCore_SetupPokemonListParam(core, &core->ov287, cmd->mode, partyIndex, move);
    count = PokemonSelect_GetCount(select);
    for (i = 0; i < count; i++) {
        if (i >= 2) {
            break;
        }
        core->ov287.alreadyChosen[i] = PokemonSelect_Get(select, i);
    }
    for (; i < 2; i++) {
        core->ov287.alreadyChosen[i] = 6;
    }
    select->selecting = TRUE;
    core->selectParam = select;
    core->subSequence = BATTLE_VIEW_CORE_POKEMON_SELECT_SEQUENCE_FADE_OUT;
}

void BattleClientCommand_QuitPokemonSelect(BattleViewCore *core) {
    core->ov287.quit = 1;
}

BOOL BattleClientCommand_WaitPokemonSelect(BattleViewCore *core) {
    u32 i;

    switch (core->subSequence) {
    case BATTLE_VIEW_CORE_POKEMON_SELECT_SEQUENCE_FADE_OUT:
        if (core->ov287.mode == BATTLE_PARTY_LIST_MODE_MID_TURN || core->ov287.mode == BATTLE_PARTY_LIST_MODE_FAINTED) {
            BattleViewLowerScreen_StartFadeOut(core->lowerScreen, 0);
        } else {
            BattleViewLowerScreen_StartFadeOut(core->lowerScreen, 1);
        }
        GFL_OvlLoad(OVERLAY_ID(285));
        core->subSequence++;
        break;
    case BATTLE_VIEW_CORE_POKEMON_SELECT_SEQUENCE_START_LIST:
        if (BattleViewLowerScreen_IsFadeDone(core->lowerScreen)) {
            BattleViewLowerScreen_OnFadeOutDone(core->lowerScreen);
            GFL_OvlLoad(OVERLAY_ID(287));
            BattlePartyListMain_Start(&core->ov287);
            core->subSequence++;
        }
        break;
    case BATTLE_VIEW_CORE_POKEMON_SELECT_SEQUENCE_LIST_DONE:
        if (core->ov287.done) {
            if (core->ov287.mode != BATTLE_PARTY_LIST_MODE_MOVE_INFO && core->ov287.quit == 0) {
                for (i = 0; i < 3; i++) {
                    if (core->ov287.chosen[i] != BATTLE_PARTY_LIST_NONE) {
                        PokemonSelect_Push(core->selectParam, i, core->ov287.chosen[i]);
                        PokemonSelect_GetCount(core->selectParam);
                        core->selectParam->selecting = FALSE;
                    }
                }
            }
            GFL_OvlUnload(OVERLAY_ID(287));
            BattleViewLowerScreen_StartFadeIn(core->lowerScreen);
            BattleViewLowerScreen_OnFadeInStart(core->lowerScreen);
            core->subSequence++;
        }
        break;
    case BATTLE_VIEW_CORE_POKEMON_SELECT_SEQUENCE_FADE_IN_DONE:
        if (BattleViewLowerScreen_IsFadeDone(core->lowerScreen)) {
            core->subSequence++;
        }
        break;
    default:
        GFL_OvlUnload(OVERLAY_ID(285));
        core->subSequence = BATTLE_VIEW_CORE_POKEMON_SELECT_SEQUENCE_FADE_OUT;
        return TRUE;
    }
    return FALSE;
}

void BattleClientCommand_StartMoveInfoView(BattleViewCore *core, u8 partyIndex, u8 slot) {
    BattleViewCore_SetupPokemonListParam(core, &core->ov287, BATTLE_PARTY_LIST_MODE_MOVE_INFO, partyIndex, 0);
    core->ov287.slot = slot;
    core->subSequence = BATTLE_VIEW_CORE_POKEMON_SELECT_SEQUENCE_FADE_OUT;
}

// The steps of the bag: fade out, the bag, the item it returned and the party list when the item is used on a mon,
// then the fade in; 0 is before the bag has been set up
enum {
    BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_IDLE,
    BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_FADE_OUT,
    BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_START_BAG,
    BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_BAG_DONE,
    BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_ITEM_CHOSEN,
    BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_PARTY_LIST_DONE,
    BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_FADE_IN,
    BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_FADE_IN_DONE,
};

void BattleClientCommand_StartItemSelect(BattleViewCore *core, u32 mode, u8 shooterEnergy, u8 shooterSpent,
                                         u8 canUseItems, u8 targetHiding) {
    u32 kind;
    BattleParty *party;
    u32 count;
    u32 i;

    if (core->subSequence == 0) {
        core->ov286.bag = GetBagSave(core->mainModule);
        core->ov286.bagCursor = GetBagCursor(core->mainModule);
        core->ov286.mode = mode;
        core->ov286.font = core->font;
        core->ov286.heapId = core->heapId;
        core->ov286.shooterEnergy = shooterEnergy;
        core->ov286.shooterSpent = shooterSpent;
        core->ov286.item = 0;
        core->ov286.usingKeys = BattleViewLowerScreen_GetKeyCursorFlag(core->lowerScreen);
        core->ov286.quit = 0;
        core->ov286.shooterDisabled = GetShooterSettings(core->mainModule);
        kind = 0;
        if (BattleSetup_GetBattleType(core->mainModule) != BTL_TYPE_COMM) {
            kind = 1;
        }
        core->ov286.playSound = kind;
        kind = 0;
        core->ov286.abort = 0;
        if (BattleSetup_GetBattleType(core->mainModule) == BTL_TYPE_WILD) {
            kind = 1;
        }
        core->ov286.isWild = kind;
        kind = BATTLE_BAG_BALL_OK;
        core->ov286.done = FALSE;
        if (!canUseItems) {
            kind = BATTLE_BAG_BALL_NOT_FOCUSED;
        } else if (BattleSetup_IsBattleType(core->mainModule, BATTLE_SETUP_FLAG_BOXES_FULL)) {
            kind = BATTLE_BAG_BALL_BOXES_FULL;
        } else {
            switch (BattleSetup_GetBattleType(core->mainModule)) {
            case BTL_TYPE_WILD:
                if (PokemonCon_GetClientAliveCount(core->pokemonCon, 1) > 1) {
                    kind = BATTLE_BAG_BALL_TWO_TARGETS;
                    break;
                }
                if (targetHiding) {
                    kind = BATTLE_BAG_BALL_HIDDEN;
                    break;
                }
                // fallthrough
            default:
                if (BattleSetup_IsBattleType(core->mainModule, BATTLE_SETUP_FLAG_NO_BALLS)) {
                    kind = BATTLE_BAG_BALL_BLOCKED;
                }
                break;
            }
        }
        core->ov286.ballError = kind;
        BattleViewCore_SetupPokemonListParam(core, &core->ov287, BATTLE_PARTY_LIST_MODE_ITEM, 0, 0);
        party = BattleClient_GetParty(core->client);
        count = GetNumberMonsInParty(party);
        for (i = 0; i < count; i++) {
            core->ov287.embargo[i] = CheckCondition(GetBattleMonFromParty(party, i), CONDITION_EMBARGO);
        }
        for (; i < 6; i++) {
            core->ov287.embargo[i] = 0;
        }
        core->subSequence = BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_FADE_OUT;
    }
}

void BattleViewCore_QuitItemSelect(BattleViewCore *core) {
    core->ov286.quit = 1;
    core->ov287.quit = 1;
}

BOOL BattleViewCore_WaitItemSelect(BattleViewCore *core) {
    switch (core->subSequence) {
    case BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_IDLE:
        break;
    case BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_FADE_OUT:
        BattleViewLowerScreen_StartFadeOut(core->lowerScreen, 1);
        GFL_OvlLoad(OVERLAY_ID(285));
        core->subSequence = BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_START_BAG;
        break;
    case BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_START_BAG:
        if (BattleViewLowerScreen_IsFadeDone(core->lowerScreen)) {
            BattleViewLowerScreen_OnFadeOutDone(core->lowerScreen);
            GFL_OvlLoad(OVERLAY_ID(286));
            BattleBagMain_Start(&core->ov286);
            core->subSequence = BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_BAG_DONE;
        }
        break;
    case BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_BAG_DONE:
        if (core->ov286.done) {
            GFL_OvlUnload(OVERLAY_ID(286));
            if (core->ov286.quit == 0) {
                core->subSequence = BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_ITEM_CHOSEN;
            } else {
                core->subSequence = BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_FADE_IN;
            }
        }
        break;
    case BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_ITEM_CHOSEN:
        if (core->ov286.item != 0 && core->ov286.pocket != BATTLE_BAG_POCKET_BALLS && !IsEscapeItem(core->ov286.item)) {
            core->ov287.item = core->ov286.item;
            GFL_OvlLoad(OVERLAY_ID(287));
            BattlePartyListMain_Start(&core->ov287);
            core->subSequence = BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_PARTY_LIST_DONE;
        } else {
            core->subSequence = BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_FADE_IN;
        }
        break;
    case BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_PARTY_LIST_DONE:
        if (core->ov287.done) {
            GFL_OvlUnload(OVERLAY_ID(287));
            core->subSequence = BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_FADE_IN;
        }
        break;
    case BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_FADE_IN:
        BattleViewLowerScreen_StartFadeIn(core->lowerScreen);
        BattleViewLowerScreen_OnFadeInStart(core->lowerScreen);
        core->subSequence = BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_FADE_IN_DONE;
        break;
    case BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_FADE_IN_DONE:
        if (BattleViewLowerScreen_IsFadeDone(core->lowerScreen)) {
            GFL_OvlUnload(OVERLAY_ID(285));
            core->subSequence = BATTLE_VIEW_CORE_ITEM_SELECT_SEQUENCE_IDLE;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

u16 BattleViewCore_GetSelectedItem(BattleViewCore *core) {
    if (core->ov286.done) {
        return core->ov286.item;
    }
    return 0;
}

u8 BattleViewCore_GetItemCost(BattleViewCore *core) {
    if (core->ov286.done) {
        return core->ov286.cost;
    }
    return 0;
}

u8 BattleViewCore_GetSelectedPartyIndex(BattleViewCore *core) {
    return core->ov287.partyIndex;
}

u8 BattleViewCore_GetSelectedMoveSlot(BattleViewCore *core) {
    return core->ov287.slot;
}

void BattleViewCore_SaveBagCursor(BattleViewCore *core) {
    if (core->ov286.item != 0 && core->ov287.partyIndex != BATTLE_PARTY_LIST_PARTY_CANCEL &&
        core->ov286.mode != BATTLE_BAG_MODE_SHOOTER) {
        BagCursor_SetBattlePositions(core->ov286.bagCursor, core->ov286.rows, core->ov286.pages);
        BagCursor_SetBattleLastItem(core->ov286.bagCursor, core->ov286.item, core->ov286.pocket);
    }
}

// The steps of the studio's scenario: fade out, run it, then fade in; 0 is before it has been set up
enum {
    BATTLE_VIEW_CORE_SCENARIO_SEQUENCE_IDLE,
    BATTLE_VIEW_CORE_SCENARIO_SEQUENCE_FADE_OUT,
    BATTLE_VIEW_CORE_SCENARIO_SEQUENCE_START_SCENARIO,
    BATTLE_VIEW_CORE_SCENARIO_SEQUENCE_SCENARIO_DONE,
    BATTLE_VIEW_CORE_SCENARIO_SEQUENCE_FADE_IN,
    BATTLE_VIEW_CORE_SCENARIO_SEQUENCE_FADE_IN_DONE,
};

void BattleViewCore_StartScenario(BattleViewCore *core, u32 scene) {
    if (core->subSequence == 0) {
        core->ov288.done = FALSE;
        core->ov288.heapId = core->heapId;
        core->ov288.font = core->font;
        core->ov288.abort = 0;
        core->ov288.close = 0;
        core->ov288.party = GetClientPokemonParty(core->mainModule, 1);
        core->ov288.scenario = GetStudioMovieId(core->mainModule);
        core->ov288.scene = scene;
        core->subSequence = BATTLE_VIEW_CORE_SCENARIO_SEQUENCE_FADE_OUT;
    }
}

void BattleViewCore_QuitScenario(BattleViewCore *core) {
    core->ov288.close = 1;
}

BOOL BattleViewCore_WaitScenario(BattleViewCore *core) {
    switch (core->subSequence) {
    case BATTLE_VIEW_CORE_SCENARIO_SEQUENCE_IDLE:
        break;
    case BATTLE_VIEW_CORE_SCENARIO_SEQUENCE_FADE_OUT:
        BattleViewLowerScreen_StartFadeOut(core->lowerScreen, 1);
        GFL_OvlLoad(OVERLAY_ID(285));
        core->subSequence = BATTLE_VIEW_CORE_SCENARIO_SEQUENCE_START_SCENARIO;
        break;
    case BATTLE_VIEW_CORE_SCENARIO_SEQUENCE_START_SCENARIO:
        if (BattleViewLowerScreen_IsFadeDone(core->lowerScreen)) {
            BattleViewLowerScreen_OnFadeOutDone(core->lowerScreen);
            GFL_OvlLoad(OVERLAY_ID(288));
            BattleScenarioMain_Start(&core->ov288);
            core->subSequence = BATTLE_VIEW_CORE_SCENARIO_SEQUENCE_SCENARIO_DONE;
        }
        break;
    case BATTLE_VIEW_CORE_SCENARIO_SEQUENCE_SCENARIO_DONE:
        if (core->ov288.done) {
            GFL_OvlUnload(OVERLAY_ID(288));
            core->subSequence = BATTLE_VIEW_CORE_SCENARIO_SEQUENCE_FADE_IN;
        }
        break;
    case BATTLE_VIEW_CORE_SCENARIO_SEQUENCE_FADE_IN:
        BattleViewLowerScreen_StartFadeIn(core->lowerScreen);
        BattleViewLowerScreen_OnFadeInStart(core->lowerScreen);
        core->subSequence = BATTLE_VIEW_CORE_SCENARIO_SEQUENCE_FADE_IN_DONE;
        break;
    case BATTLE_VIEW_CORE_SCENARIO_SEQUENCE_FADE_IN_DONE:
        if (BattleViewLowerScreen_IsFadeDone(core->lowerScreen)) {
            GFL_OvlUnload(OVERLAY_ID(285));
            core->subSequence = BATTLE_VIEW_CORE_SCENARIO_SEQUENCE_IDLE;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of the choice: fade out, run it, then fade in; 0 is before it has been set up
enum {
    BATTLE_VIEW_CORE_CHOICE_SEQUENCE_IDLE,
    BATTLE_VIEW_CORE_CHOICE_SEQUENCE_FADE_OUT,
    BATTLE_VIEW_CORE_CHOICE_SEQUENCE_START_CHOICE,
    BATTLE_VIEW_CORE_CHOICE_SEQUENCE_CHOICE_DONE,
    BATTLE_VIEW_CORE_CHOICE_SEQUENCE_FADE_IN,
    BATTLE_VIEW_CORE_CHOICE_SEQUENCE_FADE_IN_DONE,
};

void BattleViewCore_StartChoice(BattleViewCore *core) {
    if (core->subSequence == 0) {
        core->ov289.done = FALSE;
        core->ov289.heapId = core->heapId;
        core->ov289.font = core->font;
        core->ov289.skip = 0;
        core->subSequence = BATTLE_VIEW_CORE_CHOICE_SEQUENCE_FADE_OUT;
    }
}

void BattleViewCore_SetupChoice(BattleViewCore *core, u32 count, u32 *result) {
    core->ov289.count = count;
    core->ov289.result = result;
}

void BattleViewCore_SetChoiceString(BattleViewCore *core, u32 index, StringBuf *value) {
    core->ov289.strs[index] = value;
}

BOOL BattleViewCore_WaitChoice(BattleViewCore *core) {
    switch (core->subSequence) {
    case BATTLE_VIEW_CORE_CHOICE_SEQUENCE_IDLE:
        break;
    case BATTLE_VIEW_CORE_CHOICE_SEQUENCE_FADE_OUT:
        BattleViewLowerScreen_StartFadeOut(core->lowerScreen, 0);
        GFL_OvlLoad(OVERLAY_ID(285));
        core->subSequence = BATTLE_VIEW_CORE_CHOICE_SEQUENCE_START_CHOICE;
        break;
    case BATTLE_VIEW_CORE_CHOICE_SEQUENCE_START_CHOICE:
        if (BattleViewLowerScreen_IsFadeDone(core->lowerScreen)) {
            BattleViewLowerScreen_OnFadeOutDone(core->lowerScreen);
            GFL_OvlLoad(OVERLAY_ID(289));
            BattleChoiceMain_Start(&core->ov289);
            core->subSequence = BATTLE_VIEW_CORE_CHOICE_SEQUENCE_CHOICE_DONE;
        }
        break;
    case BATTLE_VIEW_CORE_CHOICE_SEQUENCE_CHOICE_DONE:
        if (core->ov289.done) {
            GFL_OvlUnload(OVERLAY_ID(289));
            core->subSequence = BATTLE_VIEW_CORE_CHOICE_SEQUENCE_FADE_IN;
        }
        break;
    case BATTLE_VIEW_CORE_CHOICE_SEQUENCE_FADE_IN:
        BattleViewLowerScreen_StartFadeIn(core->lowerScreen);
        BattleViewLowerScreen_OnFadeInStart(core->lowerScreen);
        core->subSequence = BATTLE_VIEW_CORE_CHOICE_SEQUENCE_FADE_IN_DONE;
        break;
    case BATTLE_VIEW_CORE_CHOICE_SEQUENCE_FADE_IN_DONE:
        if (BattleViewLowerScreen_IsFadeDone(core->lowerScreen)) {
            GFL_OvlUnload(OVERLAY_ID(285));
            core->subSequence = BATTLE_VIEW_CORE_CHOICE_SEQUENCE_IDLE;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void BattleViewCore_StartMoveEffect(BattleViewCore *core, u8 attackerPosition, u8 targetPosition, u16 move,
                                    s32 moveTarget, u32 variant, u8 effectParam2) {
    u8 attacker;
    u8 target;

    attacker = BattlePositionToViewPosition(core->mainModule, attackerPosition);
    if (targetPosition != BATTLE_POSITION_NONE) {
        target = BattlePositionToViewPosition(core->mainModule, targetPosition);
    } else {
        target = 0xff;
    }
    BattleViewUpperScreen_StartMoveEffect(core->upperScreen, attacker, target, move, moveTarget, variant, effectParam2);
}

BOOL BattleViewCore_WaitMoveEffect(BattleViewCore *core) {
    return BattleViewUpperScreen_WaitMoveEffect(core->upperScreen);
}

void BattleViewCore_StartDamage(BattleViewCore *core, u16 move, u8 pos, u8 type) {
    BattleViewPositionEffectWork *data;

    data = BattleViewCore_GetWork(core, sizeof(BattleViewPositionEffectWork));
    data->type = type;
    data->pos = pos;
    data->unk08 = 0;
    data->move = move;
    BattleViewCore_SetSubProc(core, BattleViewCore_ProcDamage);
}

BOOL BattleViewCore_WaitDamage(BattleViewCore *core) {
    return BattleViewCore_RunSubProc(core);
}

// The steps of the damage: start it, then wait for it
enum {
    BATTLE_VIEW_CORE_DAMAGE_SEQUENCE_START,
    BATTLE_VIEW_CORE_DAMAGE_SEQUENCE_WAIT,
};

BOOL BattleViewCore_ProcDamage(s32 *seq, void *arg) {
    BattleViewCore *core = arg;
    BattleViewPositionEffectWork *data;

    data = BattleViewCore_GetWork(core, sizeof(BattleViewPositionEffectWork));
    switch (*seq) {
    case BATTLE_VIEW_CORE_DAMAGE_SEQUENCE_START:
        BattleViewUpperScreen_StartDamage(core->upperScreen, data->pos, data->move,
                                          BattleClient_IsChapterSkipping(core->client));
        BattleViewCore_PlayDamageSE(core, data->type);
        (*seq)++;
        break;
    case BATTLE_VIEW_CORE_DAMAGE_SEQUENCE_WAIT:
        if (BattleViewUpperScreen_WaitDamage(core->upperScreen)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void BattleViewCore_StartDamageEffect(BattleViewCore *core, u16 move, u8 pos, u32 type) {
    BattleViewPositionEffectWork *data;

    if (!BattleClient_IsChapterSkipping(core->client)) {
        data = BattleViewCore_GetWork(core, sizeof(BattleViewPositionEffectWork));
        data->type = type;
        data->pos = pos;
        data->unk08 = 0;
        data->move = move;
        BattleViewCore_SetSubProc(core, BattleViewCore_ProcDamageEffect);
    }
}

BOOL BattleViewCore_WaitDamageEffect(BattleViewCore *core) {
    return BattleViewCore_RunSubProc(core);
}

// The steps of the damage's effect: start it, then wait for it
enum {
    BATTLE_VIEW_CORE_DAMAGE_EFFECT_SEQUENCE_START,
    BATTLE_VIEW_CORE_DAMAGE_EFFECT_SEQUENCE_WAIT,
};

BOOL BattleViewCore_ProcDamageEffect(s32 *seq, void *arg) {
    BattleViewCore *core = arg;
    BattleViewPositionEffectWork *data;

    data = BattleViewCore_GetWork(core, sizeof(BattleViewPositionEffectWork));
    switch (*seq) {
    case BATTLE_VIEW_CORE_DAMAGE_EFFECT_SEQUENCE_START:
        BattleViewUpperScreen_StartDamageEffect(core->upperScreen, data->pos, data->move);
        BattleViewCore_PlayDamageSE(core, data->type);
        (*seq)++;
        break;
    case BATTLE_VIEW_CORE_DAMAGE_EFFECT_SEQUENCE_WAIT:
        if (BattleViewUpperScreen_WaitDamageEffect(core->upperScreen)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void BattleViewCore_StartMultiDamage(BattleViewCore *core, u16 count, u32 type, const u8 *monIds, u16 move) {
    BattleViewMultiEffectWork *data;
    u32 i;

    data = BattleViewCore_GetWork(core, sizeof(BattleViewMultiEffectWork));
    data->type = type;
    data->count = count;
    data->move = move;
    data->seq = 0;
    for (i = 0; i < count; i++) {
        data->pos[i] = MonIDToBattlePosition(core->mainModule, core->pokemonCon, monIds[i]);
    }
}

// The steps of the damage to several mons: start each one's, then wait for them and their message
enum {
    BATTLE_VIEW_CORE_MULTI_DAMAGE_SEQUENCE_START,
    BATTLE_VIEW_CORE_MULTI_DAMAGE_SEQUENCE_WAIT,
};

BOOL BattleViewCore_WaitMultiDamage(BattleViewCore *core) {
    BattleViewMultiEffectWork *data;
    BOOL flag;
    u32 i;

    data = BattleViewCore_GetWork(core, sizeof(BattleViewMultiEffectWork));
    switch (data->seq) {
    case BATTLE_VIEW_CORE_MULTI_DAMAGE_SEQUENCE_START:
        flag = BattleClient_IsChapterSkipping(core->client);
        for (i = 0; i < data->count; i++) {
            BattleViewUpperScreen_StartDamage(core->upperScreen, data->pos[i], data->move, flag);
        }
        BattleViewCore_PlayDamageSE(core, data->type);
        data->seq++;
        break;
    case BATTLE_VIEW_CORE_MULTI_DAMAGE_SEQUENCE_WAIT:
        if (BattleViewUpperScreen_WaitDamage(core->upperScreen) &&
            BattleViewUpperScreen_WaitMessage(core->upperScreen)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The damage's sound: the super-effective and not-very-effective ones, and the normal one for everything else. type
// is BattleCalculation_GetEffectivenessCategory's result, whose set has no name yet
void BattleViewCore_PlayDamageSE(BattleViewCore *core, u32 type) {
    u32 se;

    switch (type) {
    case 2:
        se = 0x563;
        break;
    case 3:
        se = 0x565;
        break;
    default:
        se = 0x564;
        break;
    }
    BattleViewCore_PlaySE(core, se);
}

void BattleViewCore_SetMonVisible(BattleViewCore *core, u8 pos, u32 visible) {
    if (BattleViewEffect_CheckExist(pos) && visible != BattleViewEffect_CheckExistPokemon(pos)) {
        if (visible == 1) {
            BattleViewEffect_StartEffect285(pos);
        } else {
            BattleViewEffect_StartEffect286(pos);
        }
    }
}

void BattleViewCore_StartGaugeHP(BattleViewCore *core, u8 pos) {
    BattleViewUpperScreen_StartGaugeHP(core->upperScreen, pos, BattleClient_IsChapterSkipping(core->client));
}

BOOL BattleViewCore_WaitGaugeHP(BattleViewCore *core) {
    if (BattleViewUpperScreen_WaitGaugeHP(core->upperScreen)) {
        return TRUE;
    }
    return FALSE;
}

void BattleViewCore_StartPositionEffect(BattleViewCore *core, u32 pos, u16 effect) {
    if (!BattleClient_IsChapterSkipping(core->client)) {
        BattleViewEffect_StartPosition(pos, effect);
    }
}

BOOL BattleViewCore_WaitPositionEffect(BattleViewCore *core) {
    if (!BattleViewEffect_IsBusy()) {
        return TRUE;
    }
    return FALSE;
}

void BattleViewCore_StartAtkDefEffect(BattleViewCore *core, u32 atkPosition, u32 defPosition, u16 effect) {
    BattleViewEffect_StartAtkDef(atkPosition, defPosition, effect);
}

BOOL BattleViewCore_WaitAtkDefEffect(BattleViewCore *core) {
    if (!BattleViewEffect_IsBusy()) {
        return TRUE;
    }
    return FALSE;
}

void BattleViewCore_StartFaint(BattleViewCore *core, u8 pos) {
    BattleViewUpperScreen_StartFaint(core->upperScreen, pos, BattleClient_IsChapterSkipping(core->client));
}

BOOL BattleViewCore_WaitFaint(BattleViewCore *core) {
    return BattleViewUpperScreen_WaitFaint(core->upperScreen);
}

void BattleViewCore_StartShowMon(BattleViewCore *core, u8 pos) {
    BattleViewUpperScreen_ShowMon(core->upperScreen, pos);
}

BOOL BattleViewCore_WaitShowMon(BattleViewCore *core) {
    return BattleViewUpperScreen_WaitShowMon(core->upperScreen);
}

void BattleViewCore_StartSwitchOut(BattleViewCore *core, u8 pos, u16 effect) {
    BattleViewUpperScreen_StartMemberOut(core->upperScreen, pos, effect, BattleClient_IsChapterSkipping(core->client));
}

BOOL BattleViewCore_WaitSwitchOut(BattleViewCore *core) {
    return BattleViewUpperScreen_WaitMemberOut(core->upperScreen);
}

void BattleViewCore_StartSwitchIn(BattleViewCore *core, u8 pos, u8 clientId, u8 slot) {
    BattleViewMonEffectWork *data;
    BattleMon *mon;

    data = BattleViewCore_GetWork(core, sizeof(BattleViewMonEffectWork));
    mon = PokemonCon_GetPositionMonInner(core->pokemonCon, pos);
    data->clientId = clientId;
    data->slot = slot;
    data->pos = pos;
    data->monId = GetMonID(mon);
    BattleViewCore_SetSubProc(core, BattleViewCore_ProcSwitchIn);
}

BOOL BattleViewCore_WaitSwitchIn(BattleViewCore *core) {
    return BattleViewCore_RunSubProc(core);
}

// The steps of a mon's switch-in: start it, then wait for it
enum {
    BATTLE_VIEW_CORE_SWITCH_IN_SEQUENCE_START,
    BATTLE_VIEW_CORE_SWITCH_IN_SEQUENCE_WAIT,
};

BOOL BattleViewCore_ProcSwitchIn(s32 *seq, void *arg) {
    BattleViewCore *core = arg;
    BattleViewMonEffectWork *data;

    data = BattleViewCore_GetWork(core, sizeof(BattleViewMonEffectWork));
    switch (*seq) {
    case BATTLE_VIEW_CORE_SWITCH_IN_SEQUENCE_START:
        BattleViewUpperScreen_StartMemberIn(core->upperScreen, data->pos, data->clientId, data->slot,
                                            BattleClient_IsChapterSkipping(core->client));
        (*seq)++;
        break;
    case BATTLE_VIEW_CORE_SWITCH_IN_SEQUENCE_WAIT:
        if (BattleViewUpperScreen_WaitMemberIn(core->upperScreen)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void BattleViewCore_MakeString(const BattleViewStringParam *param, StringBuf *stringBuffer) {
    switch (param->type) {
    case BATTLE_VIEW_STRING_STD:
        BattleString_FormatStdMessageArgs(stringBuffer, param->message, param->args);
        break;
    case BATTLE_VIEW_STRING_SET:
        BattleString_FormatSetMessage(stringBuffer, param->message, param->args);
        break;
    case BATTLE_VIEW_STRING_UI:
        BattleString_LoadUIMessage(stringBuffer, param->message);
        break;
    case BATTLE_VIEW_STRING_LEARN:
        BattleString_FormatLearnMessage(stringBuffer, param->message, param->args);
        break;
    case BATTLE_VIEW_STRING_YES_NUMBER:
        BattleString_FormatYesNoMessage(stringBuffer, param->message, param->args);
        break;
    case BATTLE_VIEW_STRING_MOVE:
        BattleString_FormatMoveMessage(stringBuffer, param->args[0], param->args[1]);
        break;
    case BATTLE_VIEW_STRING_TRAINER_WIN_LOSE:
        BattleString_LoadTrainerWinLoseMessage(stringBuffer, param->args[0], param->args[1]);
        break;
    case BATTLE_VIEW_STRING_MOVIE_SCRIPT:
        BattleString_FormatMovieScriptMessage(stringBuffer, param->message);
        break;
    case BATTLE_VIEW_STRING_MOVIE:
        BattleString_FormatMovieMessage(stringBuffer, param->message);
        break;
    }
}

void BattleViewCore_CopyMessageString(BattleViewCore *core, const StringBuf *src) {
    GFL_StringBufCopy(core->stringBuffer, src);
}

void BattleViewCore_MakeMessage(BattleViewCore *core, const BattleViewStringParam *param) {
    BattleViewCore_MakeString(param, core->stringBuffer);
}

void BattleViewCore_StartMadeMessage(BattleViewCore *core) {
    BattleViewCore_StartMessageString(core, core->stringBuffer, 0x50, NULL);
}

void BattleViewCore_StartMessage(BattleViewCore *core, const BattleViewStringParam *param) {
    BattleViewCore_MakeString(param, core->stringBuffer);
    BattleViewCore_StartMessageString(core, core->stringBuffer, param->mode, 0);
}

void BattleViewCore_StartMessageCallback(BattleViewCore *core, const BattleViewStringParam *param,
                                         BattleViewMessageCallback callback) {
    BattleViewCore_MakeString(param, core->stringBuffer);
    BattleViewCore_StartMessageString(core, core->stringBuffer, param->mode, callback);
}

void BattleViewCore_PrintMessage(BattleViewCore *core, const BattleViewStringParam *param) {
    BattleViewCore_MakeString(param, core->stringBuffer);
    BattleViewCore_PrintMessageString(core, core->stringBuffer);
}

void BattleViewCore_StartMessageStd(BattleViewCore *core, u16 message, const u32 *args) {
    BattleString_FormatStdMessageArgs(core->stringBuffer, message, args);
    BattleViewCore_StartMessageString(core, core->stringBuffer, 0x50, NULL);
}

void BattleViewCore_StartMessageSet(BattleViewCore *core, u16 message, const u32 *args) {
    BattleString_FormatSetMessage(core->stringBuffer, message, args);
    BattleViewCore_StartMessageString(core, core->stringBuffer, 0x50, NULL);
}

BOOL BattleViewCore_StartMessageTrainer(BattleViewCore *core, u32 trainerId, u32 messageId) {
    if (TrainerMessage_CheckExists(trainerId, messageId, core->heapId)) {
        TrainerMessage_Load(trainerId, messageId, core->stringBuffer, core->heapId);
        BattleViewCore_StartMessageString(core, core->stringBuffer, 0x50, NULL);
    } else {
        return FALSE;
    }
    return TRUE;
}

void BattleViewCore_StartMessageMove(BattleViewCore *core, u8 monId, u16 move) {
    BattleString_FormatMoveMessage(core->stringBuffer, monId, move);
    BattleViewCore_StartMessageString(core, core->stringBuffer, 0x50, NULL);
}

BOOL BattleViewCore_WaitMessage(BattleViewCore *core) {
    return BattleViewUpperScreen_WaitMessage(core->upperScreen);
}

BOOL BattleViewCore_IsMessageJustDone(BattleViewCore *core) {
    return BattleViewUpperScreen_IsMessageFinished(core->upperScreen);
}

void BattleViewCore_StartMessageString(BattleViewCore *core, const StringBuf *stringBuffer, u16 wait,
                                       BattleViewMessageCallback callback) {
    if (!BattleClient_IsChapterSkipping(core->client)) {
        BattleViewUpperScreen_StartMessage(core->upperScreen, stringBuffer, wait, callback);
    }
}

void BattleViewCore_PrintMessageString(BattleViewCore *core, const StringBuf *stringBuffer) {
    BattleViewUpperScreen_PrintMessageAtOnce(core->upperScreen, stringBuffer);
}

void BattleViewCore_ShowAbilityWindow(BattleViewCore *core, u8 pos, BOOL flash) {
    BattleViewUpperScreen_StartAbilityWindowShow(core->upperScreen, pos, flash);
}

BOOL BattleViewCore_WaitShowAbilityWindow(BattleViewCore *core, u8 pos) {
    return BattleViewUpperScreen_WaitAbilityWindowShow(core->upperScreen, pos);
}

void BattleViewCore_HideAbilityWindow(BattleViewCore *core, u8 pos) {
    BattleViewUpperScreen_StartAbilityWindowHide(core->upperScreen, pos);
}

BOOL BattleViewCore_WaitHideAbilityWindow(BattleViewCore *core, u8 pos) {
    return BattleViewUpperScreen_WaitAbilityWindowHide(core->upperScreen, pos);
}

void BattleViewCore_UpdateAbilityWindow(BattleViewCore *core, u8 pos) {
    BattleViewUpperScreen_StartAbilityWindowChange(core->upperScreen, pos);
}

BOOL BattleViewCore_WaitUpdateAbilityWindow(BattleViewCore *core, u8 pos) {
    return BattleViewUpperScreen_WaitAbilityWindowChange(core->upperScreen, pos);
}

void BattleViewCore_StartRankDownEffect(BattleViewCore *core, u32 pos) {
    BattleViewEffect_StartPosition(pos, BATTLE_VIEW_EFFECT_STAT_LOWER);
}

void BattleViewCore_StartRankUpEffect(BattleViewCore *core, u32 pos) {
    BattleViewEffect_StartPosition(pos, BATTLE_VIEW_EFFECT_STAT_RAISE);
}

BOOL BattleViewCore_WaitRankEffect(BattleViewCore *core, u32 pos) {
    if (!BattleViewEffect_IsBusy()) {
        return TRUE;
    }
    return FALSE;
}

void BattleViewCore_StartWaitMessage(BattleViewCore *core) {
    BattleViewEffect_SetIdleEffectMode(BATTLE_VIEW_IDLE_EFFECT_WAIT_MESSAGE);
    BattleViewUpperScreen_StartWaitMessage(core->upperScreen);
}

BOOL BattleViewCore_IsWaitMessageDone(BattleViewCore *core) {
    return BattleViewUpperScreen_WaitWaitMessage(core->upperScreen);
}

void BattleViewCore_EndWaitMessage(BattleViewCore *core) {
    BattleViewEffect_StopIdleEffect();
    BattleViewUpperScreen_HideWaitMessage(core->upperScreen);
}

void BattleViewCore_StartUseItemEffect(BattleViewCore *core, u8 pos) {
    BattleViewUpperScreen_StartPositionCueEffect(core->upperScreen,
                                                 BattlePositionToViewPosition(core->mainModule, pos));
}

BOOL BattleViewCore_WaitUseItemEffect(BattleViewCore *core, u8 pos) {
    return BattleViewUpperScreen_IsPositionCueEffectDone(core->upperScreen,
                                                         BattlePositionToViewPosition(core->mainModule, pos));
}

void BattleViewCore_StartIllusionBreak(BattleViewCore *core, u8 pos, u32 skip) {
    BattleViewUpperScreen_StartChangeMon(core->upperScreen, pos, skip);
}

BOOL BattleViewCore_WaitIllusionBreak(BattleViewCore *core) {
    return BattleViewUpperScreen_WaitChangeMon(core->upperScreen);
}

void BattleViewCore_StartFormChange(BattleViewCore *core, u32 pos) {
    BattleViewUpperScreen_StartChangeForm(core->upperScreen, pos, BattleClient_IsChapterSkipping(core->client));
}

BOOL BattleViewCore_WaitFormChange(BattleViewCore *core) {
    return BattleViewUpperScreen_WaitChangeSprite(core->upperScreen);
}

void BattleViewCore_StartTransform(BattleViewCore *core, u32 pos, u32 targetPosition) {
    BattleViewUpperScreen_StartTransform(core->upperScreen, pos, targetPosition,
                                         BattleClient_IsChapterSkipping(core->client));
}

BOOL BattleViewCore_WaitTransform(BattleViewCore *core) {
    return BattleViewUpperScreen_WaitChangeSprite(core->upperScreen);
}

void BattleViewCore_StartHideMessageWindow(BattleViewCore *core) {
    BattleViewUpperScreen_StartMessageWindowHide(core->upperScreen);
}

BOOL BattleViewCore_WaitHideMessageWindow(BattleViewCore *core) {
    return BattleViewUpperScreen_WaitMessageWindowHide(core->upperScreen);
}

void BattleViewCore_StartSwapPokemon(BattleViewCore *core, u8 clientId, u8 viewPosition1, u8 viewPosition2, u8 slot1,
                                     u8 slot2) {
    BattleViewSwapWork *data;

    data = BattleViewCore_GetWork(core, sizeof(BattleViewSwapWork));
    data->clientId = clientId;
    data->viewPosition1 = viewPosition1;
    data->viewPosition2 = viewPosition2;
    data->slot1 = slot1;
    data->slot2 = slot2;
    data->position1 = GetClientBattlePosition(core->mainModule, clientId, slot1);
    data->pos2 = GetClientBattlePosition(core->mainModule, clientId, slot2);
    BattleViewCore_SetSubProc(core, BattleViewCore_ProcSwapPokemon);
}

BOOL BattleViewCore_WaitSwapPokemon(BattleViewCore *core) {
    return BattleViewCore_RunSubProc(core);
}

// The steps of the swap of two mons: the effect and its sound, hiding the two gauges, then showing them
enum {
    BATTLE_VIEW_CORE_SWAP_POKEMON_SEQUENCE_START,
    BATTLE_VIEW_CORE_SWAP_POKEMON_SEQUENCE_HIDE_GAUGE,
    BATTLE_VIEW_CORE_SWAP_POKEMON_SEQUENCE_SHOW_GAUGE,
};

BOOL BattleViewCore_ProcSwapPokemon(s32 *seq, void *arg) {
    BattleViewCore *core = arg;
    BattleViewSwapWork *data;

    data = BattleViewCore_GetWork(core, sizeof(BattleViewSwapWork));
    switch (*seq) {
    case BATTLE_VIEW_CORE_SWAP_POKEMON_SEQUENCE_START:
        BattleViewEffect_SwapPokemon(data->viewPosition1, data->viewPosition2);
        BattleViewCore_PlaySE(core, 0x57b);
        (*seq)++;
        break;
    case BATTLE_VIEW_CORE_SWAP_POKEMON_SEQUENCE_HIDE_GAUGE:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewUpperScreen_HideGaugePair(core->upperScreen, data->position1, data->pos2);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_SWAP_POKEMON_SEQUENCE_SHOW_GAUGE:
        if (BattleViewUpperScreen_ShowGaugePair(core->upperScreen, data->position1, data->pos2)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void BattleViewCore_ShowRotationScreen(BattleViewCore *core, u8 dir) {
    void *data;

    data = BattleViewCore_GetWork(core, 0x3c);
    GetClientParty(core->pokemonCon, core->clientId);
    BattleViewLowerScreen_ShowRotationScreen(core->lowerScreen, data);
}

BOOL BattleViewCore_PollRotationInput(BattleViewCore *core, u8 *out) {
    if (BattleViewLowerScreen_PollRotationInput(core->lowerScreen, out)) {
        return TRUE;
    }
    return FALSE;
}

void BattleViewCore_HideRotationScreen(BattleViewCore *core) {
    BattleViewLowerScreen_HideRotationScreen(core->lowerScreen);
}

void BattleViewCore_StartRotation(BattleViewCore *core, u8 clientId, u8 dir) {
    BattleViewRotateWork *data;

    if (dir != BATTLE_VIEW_EFFECT_ROTATE_NONE) {
        data = BattleViewCore_GetWork(core, sizeof(BattleViewRotateWork));
        data->clientId = clientId;
        data->dir = dir;
        data->pos[0] = GetClientBattlePosition(core->mainModule, clientId, 0);
        data->pos[1] = GetClientBattlePosition(core->mainModule, clientId, 1);
        data->pos[2] = GetClientBattlePosition(core->mainModule, clientId, 2);
        data->viewPosition[0] = BattlePositionToViewPosition(core->mainModule, data->pos[0]);
        data->viewPosition[1] = BattlePositionToViewPosition(core->mainModule, data->pos[1]);
        data->viewPosition[2] = BattlePositionToViewPosition(core->mainModule, data->pos[2]);
        BattleViewCore_SetSubProc(core, BattleViewCore_ProcRotation);
    }
}

BOOL BattleViewCore_WaitRotation(BattleViewCore *core) {
    return BattleViewCore_RunSubProc(core);
}

// The steps of the rotation: the effect, hiding the three gauges, then showing them
enum {
    BATTLE_VIEW_CORE_ROTATION_SEQUENCE_START,
    BATTLE_VIEW_CORE_ROTATION_SEQUENCE_HIDE_GAUGE,
    BATTLE_VIEW_CORE_ROTATION_SEQUENCE_SHOW_GAUGE,
};

BOOL BattleViewCore_ProcRotation(s32 *seq, void *arg) {
    BattleViewCore *core = arg;
    BattleViewRotateWork *data;
    BOOL done;

    data = BattleViewCore_GetWork(core, sizeof(BattleViewRotateWork));
    switch (*seq) {
    case BATTLE_VIEW_CORE_ROTATION_SEQUENCE_START:
        BattleViewEffect_StartRotation(data->dir, data->viewPosition[0] & 1,
                                       !BattleClient_IsChapterSkipping(core->client));
        (*seq)++;
        break;
    case BATTLE_VIEW_CORE_ROTATION_SEQUENCE_HIDE_GAUGE:
        if (!BattleViewEffect_IsBusy()) {
            BattleViewUpperScreen_HideGauge(core->upperScreen, data->pos[0]);
            BattleViewUpperScreen_HideGauge(core->upperScreen, data->pos[1]);
            BattleViewUpperScreen_HideGauge(core->upperScreen, data->pos[2]);
            (*seq)++;
        }
        break;
    case BATTLE_VIEW_CORE_ROTATION_SEQUENCE_SHOW_GAUGE:
        done = TRUE;
        if (!BattleViewUpperScreen_ShowGauge(core->upperScreen, data->pos[0])) {
            done = FALSE;
        }
        if (!BattleViewUpperScreen_ShowGauge(core->upperScreen, data->pos[1])) {
            done = FALSE;
        }
        if (!BattleViewUpperScreen_ShowGauge(core->upperScreen, data->pos[2])) {
            done = FALSE;
        }
        if (done) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void BattleViewCore_ShowYesNumber(BattleViewCore *core, const BattleViewStringParam *yes,
                                  const BattleViewStringParam *no, u32 canCancel) {
    BattleViewInputYesNoParam *data;

    data = BattleViewCore_GetWork(core, sizeof(BattleViewInputYesNoParam));
    data->strs[0] = GFL_StringBufCreate(0x20, HEAPID_TAIL(core->heapId));
    data->strs[1] = GFL_StringBufCreate(0x20, HEAPID_TAIL(core->heapId));
    data->canCancel = canCancel;
    BattleViewCore_MakeString(yes, data->strs[0]);
    BattleViewCore_MakeString(no, data->strs[1]);
    BattleViewLowerScreen_ShowYesNumber(core->lowerScreen, data);
    GFL_HeapFree(data->strs[0]);
    GFL_HeapFree(data->strs[1]);
}

BOOL BattleViewCore_PollYesNumber(BattleViewCore *core, u32 *answer) {
    return BattleViewLowerScreen_PollYesNumber(core->lowerScreen, answer);
}

// The steps of the move to forget's selection: fade out, the party list, then wait for the fade in; the default takes
// the slot and ends it
enum {
    BATTLE_VIEW_CORE_FORGET_MOVE_SEQUENCE_FADE_OUT,
    BATTLE_VIEW_CORE_FORGET_MOVE_SEQUENCE_START_LIST,
    BATTLE_VIEW_CORE_FORGET_MOVE_SEQUENCE_LIST_DONE,
    BATTLE_VIEW_CORE_FORGET_MOVE_SEQUENCE_FADE_IN_DONE,
};

void BattleViewCore_StartForgetMoveSelect(BattleViewCore *core, u8 partyIndex, u16 move) {
    BattleViewCore_SetupPokemonListParam(core, &core->ov287, BATTLE_PARTY_LIST_MODE_FORGET_MOVE, partyIndex, move);
    core->subSequence = BATTLE_VIEW_CORE_FORGET_MOVE_SEQUENCE_FADE_OUT;
}

BOOL BattleViewCore_WaitForgetMoveSelect(BattleViewCore *core, u8 *slot) {
    switch (core->subSequence) {
    case BATTLE_VIEW_CORE_FORGET_MOVE_SEQUENCE_FADE_OUT:
        BattleViewLowerScreen_StartFadeOut(core->lowerScreen, 0);
        GFL_OvlLoad(OVERLAY_ID(285));
        core->subSequence++;
        break;
    case BATTLE_VIEW_CORE_FORGET_MOVE_SEQUENCE_START_LIST:
        if (BattleViewLowerScreen_IsFadeDone(core->lowerScreen)) {
            BattleViewLowerScreen_OnFadeOutDone(core->lowerScreen);
            GFL_OvlLoad(OVERLAY_ID(287));
            BattlePartyListMain_Start(&core->ov287);
            core->subSequence++;
        }
        break;
    case BATTLE_VIEW_CORE_FORGET_MOVE_SEQUENCE_LIST_DONE:
        if (core->ov287.done) {
            GFL_OvlUnload(OVERLAY_ID(287));
            BattleViewLowerScreen_StartFadeIn(core->lowerScreen);
            BattleViewLowerScreen_OnFadeInStart(core->lowerScreen);
            core->subSequence++;
        }
        break;
    case BATTLE_VIEW_CORE_FORGET_MOVE_SEQUENCE_FADE_IN_DONE:
        if (BattleViewLowerScreen_IsFadeDone(core->lowerScreen)) {
            core->subSequence++;
        }
        break;
    default:
        *slot = core->ov287.slot;
        GFL_OvlUnload(OVERLAY_ID(285));
        core->subSequence = BATTLE_VIEW_CORE_FORGET_MOVE_SEQUENCE_FADE_OUT;
        return TRUE;
    }
    return FALSE;
}

void BattleViewCore_StartLevelUpWindow(BattleViewCore *core, BattleMon *mon, const BattleMonLevelUp *levelUp) {
    BattleViewUpperScreen_StartLevelUpWindowOpen(core->upperScreen, mon, levelUp);
}

BOOL BattleViewCore_WaitLevelUpWindow(BattleViewCore *core) {
    return BattleViewUpperScreen_WaitLevelUpWindowOpen(core->upperScreen);
}

void BattleViewCore_StartLevelUpStats(BattleViewCore *core) {
    BattleViewUpperScreen_StartLevelUpWindowStats(core->upperScreen);
}

BOOL BattleViewCore_WaitLevelUpStats(BattleViewCore *core) {
    return BattleViewUpperScreen_WaitLevelUpWindowStats(core->upperScreen);
}

void BattleViewCore_StartCloseLevelUpWindow(BattleViewCore *core) {
    BattleViewUpperScreen_StartLevelUpWindowClose(core->upperScreen);
}

BOOL BattleViewCore_WaitCloseLevelUpWindow(BattleViewCore *core) {
    return BattleViewUpperScreen_WaitLevelUpWindowClose(core->upperScreen);
}

void BattleViewCore_StartFadeOut(BattleViewCore *core) {
    BattleViewUpperScreen_StartFadeOut(core->upperScreen);
}

BOOL BattleViewCore_WaitFadeOut(BattleViewCore *core) {
    return BattleViewUpperScreen_IsFadeDone(core->upperScreen);
}

void BattleViewCore_StartFadeIn(BattleViewCore *core) {
    BattleViewUpperScreen_StartFadeIn(core->upperScreen);
}

BOOL BattleViewCore_WaitFadeIn(BattleViewCore *core) {
    return BattleViewUpperScreen_IsFadeDone(core->upperScreen);
}

void BattleClientCommand_ForceQuitInputNotify(BattleViewCore *core) {
    BattleViewLowerScreen_ForceQuitInput(core->lowerScreen);
}

BOOL BattleClientCommand_ForceQuitInputWait(BattleViewCore *core) {
    return BattleViewLowerScreen_IsForceQuitInputDone(core->lowerScreen);
}

u32 BattleViewCore_CheckRecorderInput(BattleViewCore *core) {
    return BattleViewLowerScreen_CheckRecorderInput(core->lowerScreen);
}

void BattleViewCore_ShowRecorderChapter(BattleViewCore *core, u16 chapter, u16 targetChapter) {
    core->recorderParam.chapter = chapter;
    core->recorderParam.targetChapter = targetChapter;
    core->recorderParam.mode = BATTLE_VIEW_RECORDER_MESSAGE_NONE;
    BattleViewLowerScreen_ShowRecorderScreen(core->lowerScreen, &core->recorderParam);
}

// Shows the recorder screen at the chapter skipped to, with the message that the video is being skipped
void BattleViewCore_ShowRecorderSkipping(BattleViewCore *core, u16 chapter) {
    core->recorderParam.chapter = chapter;
    core->recorderParam.targetChapter = chapter;
    core->recorderParam.mode = BATTLE_VIEW_RECORDER_MESSAGE_SKIPPING;
    BattleViewLowerScreen_ShowRecorderScreen(core->lowerScreen, &core->recorderParam);
}

void BattleViewCore_ShowRecorderMessage(BattleViewCore *core, u32 chapter, u32 mode) {
    core->recorderParam.chapter = chapter;
    core->recorderParam.targetChapter = chapter;
    core->recorderParam.mode = mode;
    BattleViewLowerScreen_ShowRecorderScreen(core->lowerScreen, &core->recorderParam);
}

void BattleViewCore_PlaySE(BattleViewCore *core, u32 se) {
    if (!BattleClient_IsChapterSkipping(core->client)) {
        GFL_SoundSEPlay(se);
    }
}

// Function names from swan.
void BattleView_StringParam_Setup(BattleViewStringParam *param, u32 type, u16 message) {
    u32 i;

    for (i = 0; i < 9; i++) {
        param->args[i] = 0;
    }
    param->count = 0;
    param->message = message;
    param->type = type;
    param->mode = 0x50;
}

void BattleView_StringParam_AddArg(BattleViewStringParam *param, u32 arg) {
    u8 count;

    count = param->count;
    if (count < 9) {
        param->count = count + 1;
        param->args[count] = arg;
    }
}

void BattleView_StringParam_SetWait(BattleViewStringParam *param, u8 mode) {
    param->mode = mode;
}

void BattleViewCore_SetCellActorGauge(BattleViewCore *core, u32 count, u32 pos) {
    if (GetStudioMode(core->mainModule) == BTL_STUDIO_MODE_FILM) {
        BattleViewCellActor_SetGauge(BattleViewEffect_GetCellActor(), count, pos);
    }
}

void BattleViewCore_ShowCellActorPopup(BattleViewCore *core, u32 number) {
    if (GetStudioMode(core->mainModule) == BTL_STUDIO_MODE_FILM) {
        BattleViewCellActor_ShowPopup(BattleViewEffect_GetCellActor(), number, core->font);
    }
}

BOOL BattleViewCore_IsCellActorPopupShowing(BattleViewCore *core) {
    if (GetStudioMode(core->mainModule) == BTL_STUDIO_MODE_FILM) {
        return BattleViewCellActor_IsPopupShowing(BattleViewEffect_GetCellActor());
    }
    return FALSE;
}

void BattleViewCore_SetTypeIconVisible(BattleViewCore *core, u32 visible, u32 index, u32 sequence) {
    if (GetStudioMode(core->mainModule) == BTL_STUDIO_MODE_PLAYBACK) {
        BattleViewLowerScreen_SetTypeIconVisible(core->lowerScreen, visible, index, sequence);
    }
}

u32 BattleViewCore_GetTypeMask(BattleViewCore *core) {
    return BattleViewLowerScreen_GetTypeMask(core->lowerScreen);
}

void BattleViewCore_StartTypeIconAnim(BattleViewCore *core, u32 index) {
    if (GetStudioMode(core->mainModule) == BTL_STUDIO_MODE_PLAYBACK) {
        BattleViewLowerScreen_StartTypeIconAnim(core->lowerScreen, index);
    }
}
