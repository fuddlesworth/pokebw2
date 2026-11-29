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
typedef struct BtlvCmdEntry {
    u32 cmd;
    BtlvMainProc proc;
} BtlvCmdEntry;

struct BtlvCore {
    BtlMainModule *mainModule;
    BtlClient *client;
    BtlPokeCon *pokeCon;
    u8 clientId;
    u32 cmd;
    BtlvMainProc mainProc;
    s32 seq;
    BtlvSubProc subProc;
    u8 work[0x80];
    StrBuf *stringBuffer;
    Font *font;
    Font *font2;
    // The action being chosen
    BattleAction *action;
    BattleMon *mon;
    u32 monId;
    u32 result;
    BBagParam ov286;
    BPlistParam ov287;
    BScenarioParam ov288;
    BChoiceParam ov289;
    BtlvPokeSelectParam *selectParam;
    BtlvInputRecorderParam recorderParam;
    BtlvSelectTargetParam *rotationParam;
    u8 subSeq;
    // Set for a mon that chooses after the first one this turn (BtlvScd's slot)
    u8 laterMon;
    u8 padding1B6[6]; // Never read or written; six bytes before tcbManager
    TCBExManager *tcbManager;
    BtlvScu *scu;
    BtlvScd *scd;
    HeapID heapId;
};

// The work of the capture demo's procedure
typedef struct BtlvCaptureDemoWork {
    MsgData *msgData;
    s32 wait;
    u8 savedKeys;
} BtlvCaptureDemoWork;

typedef struct BtlvPosEffectWork {
    u16 move;
    u32 type;
    u16 unk08; // Cleared by both starters, never read
    u8 pos;
} BtlvPosEffectWork;

typedef struct BtlvMultiEffectWork {
    u8 pos[6];
    u8 count;
    u16 seq;
    u32 type;
    u16 move;
} BtlvMultiEffectWork;

typedef struct BtlvMonEffectWork {
    u8 pos;
    u8 clientId;
    u8 slot;
    u8 monId;
} BtlvMonEffectWork;

typedef struct BtlvSwapWork {
    u8 clientId;
    u8 viewPos1;
    u8 viewPos2;
    u8 slot1;
    u8 slot2;
    u8 pos1;
    u8 pos2;
} BtlvSwapWork;

typedef struct BtlvRotateWork {
    u8 clientId;
    u8 dir;
    u8 viewPosition[3];
    u8 pos[3];
} BtlvRotateWork;

// The display commands that run a procedure of their own
const BtlvCmdEntry BTLV_CMD_PROCS[2] = {
    { BTLV_CMD_BATTLE_START, BtlvCore_CmdBattleStart },
    { BTLV_CMD_CAPTURE_DEMO, BtlvCore_CmdCaptureDemo },
};

const BGSysLCDConfig BTLV_LCD_CONFIG = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_3, GX_BG0_AS_3D };

const ClActSysSetup BTLV_CLACT_SETUP = { 0, 0, 0, 512, 4, 124, 4, 124, 0, 56, 48, 48, 48, 16, 16 };

const BGSysVRAMConfig BTLV_VRAM_CONFIG = {
    GX_VRAM_BG_128_D,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_64_E,  GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_01_AB, GX_VRAM_TEXPLTT_01_FG,   GX_OBJVRAMMODE_CHAR_1D_64K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static inline void BtlvCore_SetSubProc(BtlvCore *core, BtlvSubProcFn main) {
    core->subProc.init = NULL;
    core->subProc.main = main;
    core->subProc.arg = core;
    core->subProc.seq = 0;
}

static inline BOOL BtlvCore_RunSubProc(BtlvCore *core) {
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

void BtlvCore_InitSystem(HeapID heapId) {
    BtlvCore_InitGraphics(heapId);
    GFL_OvlLoad(OVERLAY_ID(168));
    GX_SetBankForLCDC(0x80);
    GFL_OvlLoad(OVERLAY_ID(169));
    if (!GFL_NetIsWifi()) {
        GFL_OvlLoad(OVERLAY_TR_AI);
    }
}

void BtlvCore_ExitSystem(void) {
    BtlvCore_ExitGraphics();
    GFL_OvlUnload(OVERLAY_ID(168));
    GFL_OvlUnload(OVERLAY_ID(169));
    if (!GFL_NetIsWifi()) {
        GFL_OvlUnload(OVERLAY_TR_AI);
    }
}

void BtlvCore_ResetGraphics(HeapID heapId) {
    BtlvCore_ExitGraphics();
    BtlvCore_InitGraphics(heapId);
}

void BtlvCore_InitGraphics(HeapID heapId) {
    GFL_BGSysCreate(heapId);
    BmpWin_InitAllocator(heapId);
    GFL_TextRndInitColorIndexLUT();
    GFL_BGSysSetVRAMBanks(&BTLV_VRAM_CONFIG);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GFL_BGSysSetLCDConfig(&BTLV_LCD_CONFIG);
    GFL_G3DSysCreate(FALSE, 2, 0, 1, 0, heapId, NULL);
    GFL_G3DSysSetSwapBufferParams(1, 0);
    G3X_AlphaBlend(TRUE);
    G3X_EdgeMarking(FALSE);
    G3X_AntiAlias(TRUE);
    G3X_SetFog(FALSE, 0, 0, 0);
    G2_SetBG0Priority(1);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1,
                       GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 |
                           GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD,
                       0x1f, 3);
    ClActSys_Create(&BTLV_CLACT_SETUP, &BTLV_VRAM_CONFIG, heapId);
}

void BtlvCore_ExitGraphics(void) {
    BtlvEffect_Exit();
    ClActSys_Delete();
    BmpWin_FreeAllocator();
    GFL_BGSysFree();
    GFL_G3DSysFree();
}

BtlvCore *BtlvCore_Create(BtlMainModule *mainModule, BtlClient *client, BtlPokeCon *pokeCon, u32 commCompetitor,
                          HeapID heapId) {
    BtlvCore *core;

    core = GFL_HeapAllocate(heapId, sizeof(BtlvCore), FALSE, "btlv_core.c", 307);
    core->mainModule = mainModule;
    core->client = client;
    core->pokeCon = pokeCon;
    core->clientId = BattleClient_GetClientId(client);
    core->cmd = BTLV_CMD_NONE;
    core->heapId = heapId;
    core->stringBuffer = GFL_StrBufCreate(0x300, heapId);
    core->font = GFL_FontCreate(0x17, 0, 0, 0, heapId);
    core->font2 = GFL_FontCreate(0x17, 2, 0, 0, heapId);
    core->tcbManager = GFL_TCBExMgrCreate(heapId, heapId, 0x40, 0x80);
    core->scu = BtlvScu_Create(core, core->mainModule, pokeCon, core->tcbManager, core->font, core->font2,
                               core->clientId, heapId);
    core->scd = BtlvScd_Create(core, core->mainModule, pokeCon, core->tcbManager, core->font, core->client,
                               commCompetitor, heapId);
    core->mainProc = NULL;
    core->seq = 0;
    core->subSeq = 0;
    BtlString_Init(mainModule, core->clientId, pokeCon, heapId);
    return core;
}

void BtlvCore_Delete(BtlvCore *core) {
    BtlString_Exit();
    BtlvScd_Delete(core->scd);
    BtlvScu_Delete(core->scu);
    GFL_TCBExMgrFree(core->tcbManager);
    GFL_StrBufFree(core->stringBuffer);
    GFL_FontFree(core->font);
    GFL_FontFree(core->font2);
    GFL_HeapFree(core);
}

void BtlvCore_Update(BtlvCore *core) {
    GFL_TCBExMgrUpdate(core->tcbManager);
    BtlvEffect_Main();
}

void BtlvCore_StartCommand(BtlvCore *core, u32 cmd) {
    u32 i;

    for (i = 0; i < 2; i++) {
        if (cmd == BTLV_CMD_PROCS[i].cmd) {
            core->cmd = cmd;
            core->mainProc = BTLV_CMD_PROCS[i].proc;
            core->seq = 0;
            return;
        }
    }
}

BOOL BtlvCore_WaitCommand(BtlvCore *core) {
    if (core->cmd != BTLV_CMD_NONE) {
        if (core->mainProc(core, &core->seq, core->work)) {
            core->cmd = BTLV_CMD_NONE;
            core->mainProc = NULL;
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

void *BtlvCore_GetWork(BtlvCore *core, u32 size) {
    return core->work;
}

// The steps of the battle's start: set the effect up, send the mons out, then wait for the send-out and show the
// recorder's screen in a recording
enum {
    BTLV_CORE_BATTLE_START_SEQ_SETUP,
    BTLV_CORE_BATTLE_START_SEQ_START_ENCOUNT,
    BTLV_CORE_BATTLE_START_SEQ_WAIT_ENCOUNT,
};

BOOL BtlvCore_CmdBattleStart(BtlvCore *core, s32 *seq, void *work) {
    void *data;

    switch (*seq) {
    case BTLV_CORE_BATTLE_START_SEQ_SETUP:
        data = BtlvEffect_CreateSetup(core->mainModule, core->scu, core->heapId);
        BtlvEffect_Init(data, core->font2, core->heapId);
        GFL_HeapFree(data);
        BtlvScu_Setup(core->scu);
        BtlvScd_CreateInput(core->scd);
        (*seq)++;
        break;
    case BTLV_CORE_BATTLE_START_SEQ_START_ENCOUNT:
        BtlvScu_StartEncount(core->scu, BattleClient_IsChapterSkipping(core->client));
        (*seq)++;
        break;
    case BTLV_CORE_BATTLE_START_SEQ_WAIT_ENCOUNT:
        if (BtlvScu_WaitEncount(core->scu)) {
            if (BattleClient_IsRecPlay(core->client)) {
                core->recorderParam.chapter = 1;
                core->recorderParam.targetChapter = 1;
                core->recorderParam.maxChapter = BattleClient_GetRecMaxChapter(core->client);
                core->recorderParam.mode = BTLV_RECORDER_MSG_NONE;
                if (!BattleClient_IsChapterSkipping(core->client)) {
                    BtlvScd_ShowRecorderScreen(core->scd, &core->recorderParam);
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
    BTLV_CORE_CAPTURE_DEMO_SEQ_SETUP,
    BTLV_CORE_CAPTURE_DEMO_SEQ_START_ENCOUNT,
    BTLV_CORE_CAPTURE_DEMO_SEQ_ENCOUNT_MSG,
    BTLV_CORE_CAPTURE_DEMO_SEQ_START_COMMAND_DEMO,
    BTLV_CORE_CAPTURE_DEMO_SEQ_WAIT_COMMAND,
    BTLV_CORE_CAPTURE_DEMO_SEQ_MSG_TACKLE,
    BTLV_CORE_CAPTURE_DEMO_SEQ_EFFECT_TACKLE,
    BTLV_CORE_CAPTURE_DEMO_SEQ_DAMAGE_TACKLE,
    BTLV_CORE_CAPTURE_DEMO_SEQ_MSG_GROWL,
    BTLV_CORE_CAPTURE_DEMO_SEQ_EFFECT_GROWL,
    BTLV_CORE_CAPTURE_DEMO_SEQ_RANK_DOWN,
    BTLV_CORE_CAPTURE_DEMO_SEQ_MSG_RANK_DOWN,
    BTLV_CORE_CAPTURE_DEMO_SEQ_MSG_BALL_HINT,
    BTLV_CORE_CAPTURE_DEMO_SEQ_START_COMMAND_DEMO_AGAIN,
    BTLV_CORE_CAPTURE_DEMO_SEQ_START_ITEM_SELECT,
    BTLV_CORE_CAPTURE_DEMO_SEQ_MSG_BIANCA_BALL,
    BTLV_CORE_CAPTURE_DEMO_SEQ_THROW_BALL,
    BTLV_CORE_CAPTURE_DEMO_SEQ_MSG_CAUGHT,
    BTLV_CORE_CAPTURE_DEMO_SEQ_PLAY_CAUGHT_BGM,
    BTLV_CORE_CAPTURE_DEMO_SEQ_WAIT_BGM_END,
    BTLV_CORE_CAPTURE_DEMO_SEQ_RESTORE_KEY_CURSOR,
};

BOOL BtlvCore_CmdCaptureDemo(BtlvCore *core, s32 *seq, void *work) {
    BtlvCaptureDemoWork *wk = work;
    void *data;
    u8 *keys;
    BattleMon *mon;

    switch (*seq) {
    case BTLV_CORE_CAPTURE_DEMO_SEQ_SETUP:
        data = BtlvEffect_CreateSetup(core->mainModule, core->scu, core->heapId);
        BtlvEffect_Init(data, core->font2, core->heapId);
        GFL_HeapFree(data);
        keys = BtlvScd_GetKeyCursorFlag(core->scd);
        wk->savedKeys = *keys;
        *keys = 0;
        BtlvScu_Setup(core->scu);
        BtlvScd_CreateInput(core->scd);
        wk->msgData = GFL_MsgSysLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BATTLE_VIEW_CORE, core->heapId);
        wk->wait = 0;
        (*seq)++;
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_START_ENCOUNT:
        BtlvScu_StartEncount(core->scu, 0);
        (*seq)++;
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_ENCOUNT_MSG:
        if (BtlvScu_WaitEncount(core->scu)) {
            BtlvStringParam param;

            mon = BtlvCore_GetMonAtViewPos(core, 0);
            Btlv_StringParam_Setup(&param, BTLV_STR_STD, 0x45);
            Btlv_StringParam_AddArg(&param, GetMonID(mon));
            Btlv_StringParam_SetWait(&param, 0);
            BtlvCore_PrintMsg(core, &param);
            (*seq)++;
        }
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_START_COMMAND_DEMO:
        core->mon = BtlvCore_GetMonAtViewPos(core, 0);
        core->monId = GetMonID(core->mon);
        core->action = 0;
        core->result = 0;
        core->laterMon = 0;
        BtlvScd_StartCommandDemo(core->scd, core->mon, core->laterMon, 0);
        (*seq)++;
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_WAIT_COMMAND:
        if (BtlvScd_GetCommandResult(core->scd)) {
            BtlvScd_StartMoveDemo(core->scd, core->mon, core->action);
            (*seq)++;
        }
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_MSG_TACKLE:
        if (BtlvScd_GetCommandResult(core->scd)) {
            BtlvCore_StartMsgMove(core, GetMonID(BtlvCore_GetMonAtViewPos(core, 0)), 0x21);
            BtlvScd_ResetScreen(core->scd);
            (*seq)++;
        }
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_EFFECT_TACKLE:
        if (BtlvCore_WaitMsg(core) && BtlvScd_IsIdle(core->scd)) {
            BtlvScu_StartMoveEffect(core->scu, 0, 1, 0x21, PML_MoveGetParam(0x21, MOVE_PARAM_TARGET), 0, 0);
            (*seq)++;
        }
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_DAMAGE_TACKLE:
        if (BtlvScu_WaitMoveEffect(core->scu)) {
            mon = BtlvCore_GetMonAtViewPos(core, 1);
            BtlvEffect_CalcGaugeHP(1, (s32)GetBattleMonStat(mon, BATTLEMON_MAX_HP) / 6);
            BtlvEffect_StartDamage(1, 0x21);
            BtlvCore_PlaySE(core, 0x564);
            (*seq)++;
        }
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_MSG_GROWL:
        if (BtlvScu_WaitDamage(core->scu)) {
            BtlvCore_StartMsgMove(core, GetMonID(BtlvCore_GetMonAtViewPos(core, 1)), 0x2d);
            (*seq)++;
        }
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_EFFECT_GROWL:
        if (BtlvCore_WaitMsg(core)) {
            BtlvScu_StartMoveEffect(core->scu, 1, 0, 0x2d, PML_MoveGetParam(0x2d, MOVE_PARAM_TARGET), 0, 0);
            (*seq)++;
        }
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_RANK_DOWN:
        if (BtlvScu_WaitMoveEffect(core->scu)) {
            BtlvCore_StartRankDownEffect(core, 0);
            (*seq)++;
        }
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_MSG_RANK_DOWN:
        if (BtlvCore_WaitRankEffect(core, 0)) {
            BtlvStringParam param;

            mon = BtlvCore_GetMonAtViewPos(core, 0);
            Btlv_StringParam_Setup(&param, BTLV_STR_SET, 0x5a);
            Btlv_StringParam_AddArg(&param, GetMonID(mon));
            Btlv_StringParam_AddArg(&param, 1);
            Btlv_StringParam_AddArg(&param, 0);
            Btlv_StringParam_SetWait(&param, 0);
            BtlvCore_StartMsg(core, &param);
            (*seq)++;
        }
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_MSG_BALL_HINT:
        if (BtlvCore_WaitMsg(core)) {
            GFL_MsgDataLoadStrbuf(wk->msgData, BattleViewCore_Text_JustHaveUsePoke, core->stringBuffer);
            BtlvCore_StartMsgStr(core, core->stringBuffer, 0, NULL);
            wk->wait = 60;
            (*seq)++;
        }
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_START_COMMAND_DEMO_AGAIN:
        if (BtlvCore_WaitMsg(core) && --wk->wait == 0) {
            BtlvScd_StartCommandDemo(core->scd, core->mon, core->laterMon, core->action);
            (*seq)++;
        }
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_START_ITEM_SELECT:
        if (BtlvScd_GetCommandResult(core->scd)) {
            BattleClientCmd_StartItemSelect(core, BBAG_MODE_CAPTURE_DEMO, 0, 0, 1, 0);
            (*seq)++;
        }
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_MSG_BIANCA_BALL:
        if (BtlvCore_WaitItemSelect(core)) {
            GFL_MsgDataLoadStrbuf(wk->msgData, BattleViewCore_Text_BiancaUsedPokeBall, core->stringBuffer);
            BtlvCore_StartMsgStr(core, core->stringBuffer, 0, NULL);
            BtlvScd_ResetScreen(core->scd);
            (*seq)++;
        }
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_THROW_BALL:
        if (BtlvCore_WaitMsg(core) && !BtlvEffect_IsBusy()) {
            BtlvEffect_StartBallThrow(1, 4, 3, 1, 0);
            (*seq)++;
        }
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_MSG_CAUGHT:
        if (!BtlvEffect_IsBusy()) {
            BtlvStringParam param;

            mon = BtlvCore_GetMonAtViewPos(core, 1);
            Btlv_StringParam_Setup(&param, BTLV_STR_STD, 0x41);
            Btlv_StringParam_AddArg(&param, GetMonID(mon));
            BtlvCore_StartMsg(core, &param);
            (*seq)++;
        }
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_PLAY_CAUGHT_BGM:
        if (BtlvCore_IsMsgJustDone(core)) {
            GFL_SndBGMPlay(0x518, 0xffff);
        }
        if (BtlvCore_WaitMsg(core)) {
            (*seq)++;
        }
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_WAIT_BGM_END:
        if (!GFL_SndBGMIsPlaying()) {
            BtlvEffect_Resume();
            GFL_MsgDataFree(wk->msgData);
            (*seq)++;
        }
        break;
    case BTLV_CORE_CAPTURE_DEMO_SEQ_RESTORE_KEY_CURSOR:
        *BtlvScd_GetKeyCursorFlag(core->scd) = wk->savedKeys;
        return TRUE;
    }
    return FALSE;
}

BattleMon *BtlvCore_GetMonAtViewPos(BtlvCore *core, u32 index) {
    return PokeCon_GetPosMonInner(core->pokeCon, ViewPosToBattlePos(core->mainModule, index));
}

// The steps of the command's selection: start it, then wait for its result
enum {
    BTLV_CORE_COMMAND_SELECT_SEQ_START,
    BTLV_CORE_COMMAND_SELECT_SEQ_WAIT,
};

BOOL BtlvCore_ProcCommandSelect(BtlvCore *core, s32 *seq, void *work) {
    switch (*seq) {
    case BTLV_CORE_COMMAND_SELECT_SEQ_START:
        BtlvScd_StartCommandSelect(core->scd, core->mon, core->laterMon, BattleClient_GetShooterEnergy(core->client),
                                   core->action);
        (*seq)++;
    case BTLV_CORE_COMMAND_SELECT_SEQ_WAIT:
        core->result = BtlvScd_GetCommandResult(core->scd);
        if (core->result != 0) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of the target's selection: start it, then wait for it to be done
enum {
    BTLV_CORE_TARGET_SELECT_SEQ_START,
    BTLV_CORE_TARGET_SELECT_SEQ_WAIT,
};

BOOL BtlvCore_ProcTargetSelect(BtlvCore *core, s32 *seq, void *work) {
    switch (*seq) {
    case BTLV_CORE_TARGET_SELECT_SEQ_START:
        BtlvScd_StartTargetSelect(core->scd, core->mon, core->action);
        (*seq)++;
        break;
    case BTLV_CORE_TARGET_SELECT_SEQ_WAIT:
        if (BtlvScd_IsTargetSelectDone(core->scd)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void BtlvCore_SetMainProc(BtlvCore *core, BtlvMainProc proc) {
    core->mainProc = proc;
    core->seq = 0;
}

void BtlvCore_ClearMainProc(BtlvCore *core) {
    core->mainProc = NULL;
    core->seq = 0;
}

BOOL BtlvCore_RunMainProc(BtlvCore *core) {
    if (core->mainProc != NULL) {
        if (core->mainProc(core, &core->seq, core->work)) {
            core->mainProc = NULL;
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

void BtlvCore_StartCommandSelect(BtlvCore *core, BattleMon *mon, u32 laterMon, BattleAction *action) {
    core->mon = mon;
    core->monId = GetMonID(mon);
    core->action = action;
    core->result = 0;
    core->laterMon = laterMon;
    BtlvCore_SetMainProc(core, BtlvCore_ProcCommandSelect);
}

void BtlvCore_StopCommandSelect(BtlvCore *core) {
    BtlvCore_CancelSelect(core);
}

u32 BtlvCore_WaitCommandSelect(BtlvCore *core) {
    if (BtlvCore_RunMainProc(core)) {
        return core->result;
    }
    return 0;
}

void BtlvCore_StartMoveSelect(BtlvCore *core, BattleMon *mon, BattleAction *action) {
    core->mon = mon;
    core->monId = GetMonID(mon);
    core->action = action;
    BtlvScd_StartMoveSelect(core->scd, core->mon, action);
    BtlvCore_SetMainProc(core, BtlvCore_ProcWaitSelect);
}

void BtlvCore_StartRotationSelect(BtlvCore *core, BtlvSelectTargetParam *param, BattleAction *action) {
    BattleMon *mon;

    mon = param->mons[0].mon;
    core->mon = mon;
    core->monId = GetMonID(mon);
    core->rotationParam = param;
    core->action = action;
    BtlvScd_StartRotationSelect(core->scd, param, action);
    BtlvCore_SetMainProc(core, BtlvCore_ProcWaitSelect);
}

void BtlvCore_ResumeMoveSelect(BtlvCore *core) {
    BtlvScd_ResumeMoveSelect(core->scd);
    BtlvCore_SetMainProc(core, BtlvCore_ProcWaitSelect);
}

BOOL BtlvCore_ProcWaitSelect(BtlvCore *core, s32 *seq, void *work) {
    if (BtlvScd_IsDone(core->scd)) {
        return TRUE;
    }
    return FALSE;
}

void BtlvCore_StopMoveSelect(BtlvCore *core) {
    BtlvCore_CancelSelect(core);
}

BOOL BtlvCore_WaitMoveSelect(BtlvCore *core) {
    return BtlvCore_RunMainProc(core);
}

void BtlvCore_StartTargetSelect(BtlvCore *core, BattleMon *mon, BattleAction *action) {
    core->mon = mon;
    core->monId = GetMonID(mon);
    core->action = action;
    BtlvCore_SetMainProc(core, BtlvCore_ProcTargetSelect);
}

u32 BtlvCore_WaitTargetSelect(BtlvCore *core) {
    if (BtlvCore_RunMainProc(core)) {
        if (BtlvScd_IsTargetChosen(core->scd)) {
            return BTLV_TARGET_SELECT_CHOSEN;
        }
        return BTLV_TARGET_SELECT_BACK;
    }
    return BTLV_TARGET_SELECT_NONE;
}

void BtlvCore_StopTargetSelect(BtlvCore *core) {
    BtlvCore_CancelSelect(core);
}

void BtlvCore_CancelSelect(BtlvCore *core) {
    BtlvEffect_StopIdleEffect();
    BtlvScd_CancelProcs(core->scd);
    BtlvCore_ClearMainProc(core);
}

void BtlvCore_ResetScreenIfShown(BtlvCore *core) {
    BtlvScd_ResetScreenIfShown(core->scd);
}

void BtlvCore_ResetScreen(BtlvCore *core) {
    BtlvScd_ResetScreen(core->scd);
}

BOOL BtlvCore_IsScreenIdle(BtlvCore *core) {
    return BtlvScd_IsIdle(core->scd);
}

// Whether the party list plays its sound effects: in a communication battle, only in a net battle against two
// trainers
BOOL BtlvCore_CanPlayListSE(BtlvCore *core) {
    if (BtlSetup_GetBattleType(core->mainModule) == BTL_TYPE_COMM) {
        if (GetMultiMode(core->mainModule) == BTL_MULTI_MODE_NET_VS_AI) {
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

void BtlvCore_SetupPokeListParam(BtlvCore *core, BPlistParam *param, u8 mode, u8 partyIndex, u32 move) {
    u8 clientId;
    u8 trainerIndex;
    u8 index;

    clientId = BattleClient_GetClientId(core->client);
    param->party = GetClientPokeParty(core->mainModule, clientId);
    param->isMulti = mode != BPLIST_MODE_ITEM ? BtlMain_IsCommMulti(core->mainModule) : 0;
    if (param->isMulti) {
        param->allyParty = GetAllyPokeParty(core->mainModule, clientId);
        trainerIndex = GetMultiTrainerIndex(core->mainModule, clientId);
    } else {
        param->allyParty = NULL;
        trainerIndex = 0;
    }
    param->mode = mode;
    param->multiTrainerIndex = trainerIndex;
    if (BtlSetup_GetBattleStyle(core->mainModule) != BTL_STYLE_ROTATION) {
        param->battlePosCount = GetClientBattlerCount(core->mainModule, clientId);
    } else {
        param->battlePosCount = 3;
    }
    switch (mode) {
    case BPLIST_MODE_FORGET_MOVE:
    case BPLIST_MODE_MOVE_INFO:
        index = partyIndex;
        break;
    default:
        index = 0;
        break;
    }
    param->partyIndex = index;
    param->switchOutPos = partyIndex;
    param->move = move;
    param->slot = 0;
    param->heapId = core->heapId;
    param->font = core->font;
    param->battleStyle = BtlSetup_GetBattleStyle(core->mainModule);
    param->usingKeys = BtlvScd_GetKeyCursorFlag(core->scd);
    param->tcbManager = BtlvEffect_GetTCBManager();
    param->paletteFade = BtlvEffect_GetPaletteFade();
    param->gameData = GetGameData(core->mainModule);
    param->quit = 0;
    param->playSound = BtlvCore_CanPlayListSE(core);
    param->abort = 0;
    param->done = FALSE;
}

// The steps of the party list: fade out, start the list, take its choice and start the fade in, then wait for it; the
// default ends it
enum {
    BTLV_CORE_POKE_SELECT_SEQ_FADE_OUT,
    BTLV_CORE_POKE_SELECT_SEQ_START_LIST,
    BTLV_CORE_POKE_SELECT_SEQ_LIST_DONE,
    BTLV_CORE_POKE_SELECT_SEQ_FADE_IN_DONE,
};

void BattleClientCmd_StartPokeList(BtlvCore *core, const BtlvPokeListCmd *cmd, s32 partyIndex, u16 move,
                                   BtlvPokeSelectParam *select) {
    u32 count;
    u32 i;

    if (partyIndex < 0) {
        partyIndex = 0;
    }
    BtlvCore_SetupPokeListParam(core, &core->ov287, cmd->mode, partyIndex, move);
    count = PokeSelect_GetCount(select);
    for (i = 0; i < count; i++) {
        if (i >= 2) {
            break;
        }
        core->ov287.alreadyChosen[i] = PokeSelect_Get(select, i);
    }
    for (; i < 2; i++) {
        core->ov287.alreadyChosen[i] = 6;
    }
    select->selecting = TRUE;
    core->selectParam = select;
    core->subSeq = BTLV_CORE_POKE_SELECT_SEQ_FADE_OUT;
}

void BattleClientCmd_QuitPokeSelect(BtlvCore *core) {
    core->ov287.quit = 1;
}

BOOL BattleClientCmd_WaitPokeSelect(BtlvCore *core) {
    u32 i;

    switch (core->subSeq) {
    case BTLV_CORE_POKE_SELECT_SEQ_FADE_OUT:
        if (core->ov287.mode == BPLIST_MODE_MID_TURN || core->ov287.mode == BPLIST_MODE_FAINTED) {
            BtlvScd_StartFadeOut(core->scd, 0);
        } else {
            BtlvScd_StartFadeOut(core->scd, 1);
        }
        GFL_OvlLoad(OVERLAY_ID(285));
        core->subSeq++;
        break;
    case BTLV_CORE_POKE_SELECT_SEQ_START_LIST:
        if (BtlvScd_IsFadeDone(core->scd)) {
            BtlvScd_OnFadeOutDone(core->scd);
            GFL_OvlLoad(OVERLAY_ID(287));
            BPlistMain_Start(&core->ov287);
            core->subSeq++;
        }
        break;
    case BTLV_CORE_POKE_SELECT_SEQ_LIST_DONE:
        if (core->ov287.done) {
            if (core->ov287.mode != BPLIST_MODE_MOVE_INFO && core->ov287.quit == 0) {
                for (i = 0; i < 3; i++) {
                    if (core->ov287.chosen[i] != BPLIST_NONE) {
                        PokeSelect_Push(core->selectParam, i, core->ov287.chosen[i]);
                        PokeSelect_GetCount(core->selectParam);
                        core->selectParam->selecting = FALSE;
                    }
                }
            }
            GFL_OvlUnload(OVERLAY_ID(287));
            BtlvScd_StartFadeIn(core->scd);
            BtlvScd_OnFadeInStart(core->scd);
            core->subSeq++;
        }
        break;
    case BTLV_CORE_POKE_SELECT_SEQ_FADE_IN_DONE:
        if (BtlvScd_IsFadeDone(core->scd)) {
            core->subSeq++;
        }
        break;
    default:
        GFL_OvlUnload(OVERLAY_ID(285));
        core->subSeq = BTLV_CORE_POKE_SELECT_SEQ_FADE_OUT;
        return TRUE;
    }
    return FALSE;
}

void BattleClientCmd_StartMoveInfoView(BtlvCore *core, u8 partyIndex, u8 slot) {
    BtlvCore_SetupPokeListParam(core, &core->ov287, BPLIST_MODE_MOVE_INFO, partyIndex, 0);
    core->ov287.slot = slot;
    core->subSeq = BTLV_CORE_POKE_SELECT_SEQ_FADE_OUT;
}

// The steps of the bag: fade out, the bag, the item it returned and the party list when the item is used on a mon,
// then the fade in; 0 is before the bag has been set up
enum {
    BTLV_CORE_ITEM_SELECT_SEQ_IDLE,
    BTLV_CORE_ITEM_SELECT_SEQ_FADE_OUT,
    BTLV_CORE_ITEM_SELECT_SEQ_START_BAG,
    BTLV_CORE_ITEM_SELECT_SEQ_BAG_DONE,
    BTLV_CORE_ITEM_SELECT_SEQ_ITEM_CHOSEN,
    BTLV_CORE_ITEM_SELECT_SEQ_PARTY_LIST_DONE,
    BTLV_CORE_ITEM_SELECT_SEQ_FADE_IN,
    BTLV_CORE_ITEM_SELECT_SEQ_FADE_IN_DONE,
};

void BattleClientCmd_StartItemSelect(BtlvCore *core, u32 mode, u8 shooterEnergy, u8 shooterSpent, u8 canUseItems,
                                     u8 targetHiding) {
    u32 kind;
    BattleParty *party;
    u32 count;
    u32 i;

    if (core->subSeq == 0) {
        core->ov286.bag = GetBagSave(core->mainModule);
        core->ov286.bagCursor = GetBagCursor(core->mainModule);
        core->ov286.mode = mode;
        core->ov286.font = core->font;
        core->ov286.heapId = core->heapId;
        core->ov286.shooterEnergy = shooterEnergy;
        core->ov286.shooterSpent = shooterSpent;
        core->ov286.item = 0;
        core->ov286.usingKeys = BtlvScd_GetKeyCursorFlag(core->scd);
        core->ov286.quit = 0;
        core->ov286.shooterDisabled = GetShooterSettings(core->mainModule);
        kind = 0;
        if (BtlSetup_GetBattleType(core->mainModule) != BTL_TYPE_COMM) {
            kind = 1;
        }
        core->ov286.playSound = kind;
        kind = 0;
        core->ov286.abort = 0;
        if (BtlSetup_GetBattleType(core->mainModule) == BTL_TYPE_WILD) {
            kind = 1;
        }
        core->ov286.isWild = kind;
        kind = BBAG_BALL_OK;
        core->ov286.done = FALSE;
        if (!canUseItems) {
            kind = BBAG_BALL_NOT_FOCUSED;
        } else if (BtlSetup_IsBattleType(core->mainModule, BTL_SETUP_FLAG_BOXES_FULL)) {
            kind = BBAG_BALL_BOXES_FULL;
        } else {
            switch (BtlSetup_GetBattleType(core->mainModule)) {
            case BTL_TYPE_WILD:
                if (PokeCon_GetClientAliveCount(core->pokeCon, 1) > 1) {
                    kind = BBAG_BALL_TWO_TARGETS;
                    break;
                }
                if (targetHiding) {
                    kind = BBAG_BALL_HIDDEN;
                    break;
                }
                // fallthrough
            default:
                if (BtlSetup_IsBattleType(core->mainModule, BTL_SETUP_FLAG_NO_BALLS)) {
                    kind = BBAG_BALL_BLOCKED;
                }
                break;
            }
        }
        core->ov286.ballError = kind;
        BtlvCore_SetupPokeListParam(core, &core->ov287, BPLIST_MODE_ITEM, 0, 0);
        party = BattleClient_GetParty(core->client);
        count = GetNumMonsInParty(party);
        for (i = 0; i < count; i++) {
            core->ov287.embargo[i] = CheckCondition(GetBattleMonFromParty(party, i), CONDITION_EMBARGO);
        }
        for (; i < 6; i++) {
            core->ov287.embargo[i] = 0;
        }
        core->subSeq = BTLV_CORE_ITEM_SELECT_SEQ_FADE_OUT;
    }
}

void BtlvCore_QuitItemSelect(BtlvCore *core) {
    core->ov286.quit = 1;
    core->ov287.quit = 1;
}

BOOL BtlvCore_WaitItemSelect(BtlvCore *core) {
    switch (core->subSeq) {
    case BTLV_CORE_ITEM_SELECT_SEQ_IDLE:
        break;
    case BTLV_CORE_ITEM_SELECT_SEQ_FADE_OUT:
        BtlvScd_StartFadeOut(core->scd, 1);
        GFL_OvlLoad(OVERLAY_ID(285));
        core->subSeq = BTLV_CORE_ITEM_SELECT_SEQ_START_BAG;
        break;
    case BTLV_CORE_ITEM_SELECT_SEQ_START_BAG:
        if (BtlvScd_IsFadeDone(core->scd)) {
            BtlvScd_OnFadeOutDone(core->scd);
            GFL_OvlLoad(OVERLAY_ID(286));
            BBagMain_Start(&core->ov286);
            core->subSeq = BTLV_CORE_ITEM_SELECT_SEQ_BAG_DONE;
        }
        break;
    case BTLV_CORE_ITEM_SELECT_SEQ_BAG_DONE:
        if (core->ov286.done) {
            GFL_OvlUnload(OVERLAY_ID(286));
            if (core->ov286.quit == 0) {
                core->subSeq = BTLV_CORE_ITEM_SELECT_SEQ_ITEM_CHOSEN;
            } else {
                core->subSeq = BTLV_CORE_ITEM_SELECT_SEQ_FADE_IN;
            }
        }
        break;
    case BTLV_CORE_ITEM_SELECT_SEQ_ITEM_CHOSEN:
        if (core->ov286.item != 0 && core->ov286.pocket != BBAG_POCKET_BALLS && !IsEscapeItem(core->ov286.item)) {
            core->ov287.item = core->ov286.item;
            GFL_OvlLoad(OVERLAY_ID(287));
            BPlistMain_Start(&core->ov287);
            core->subSeq = BTLV_CORE_ITEM_SELECT_SEQ_PARTY_LIST_DONE;
        } else {
            core->subSeq = BTLV_CORE_ITEM_SELECT_SEQ_FADE_IN;
        }
        break;
    case BTLV_CORE_ITEM_SELECT_SEQ_PARTY_LIST_DONE:
        if (core->ov287.done) {
            GFL_OvlUnload(OVERLAY_ID(287));
            core->subSeq = BTLV_CORE_ITEM_SELECT_SEQ_FADE_IN;
        }
        break;
    case BTLV_CORE_ITEM_SELECT_SEQ_FADE_IN:
        BtlvScd_StartFadeIn(core->scd);
        BtlvScd_OnFadeInStart(core->scd);
        core->subSeq = BTLV_CORE_ITEM_SELECT_SEQ_FADE_IN_DONE;
        break;
    case BTLV_CORE_ITEM_SELECT_SEQ_FADE_IN_DONE:
        if (BtlvScd_IsFadeDone(core->scd)) {
            GFL_OvlUnload(OVERLAY_ID(285));
            core->subSeq = BTLV_CORE_ITEM_SELECT_SEQ_IDLE;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

u16 BtlvCore_GetSelectedItem(BtlvCore *core) {
    if (core->ov286.done) {
        return core->ov286.item;
    }
    return 0;
}

u8 BtlvCore_GetItemCost(BtlvCore *core) {
    if (core->ov286.done) {
        return core->ov286.cost;
    }
    return 0;
}

u8 BtlvCore_GetSelectedPartyIndex(BtlvCore *core) {
    return core->ov287.partyIndex;
}

u8 BtlvCore_GetSelectedMoveSlot(BtlvCore *core) {
    return core->ov287.slot;
}

void BtlvCore_SaveBagCursor(BtlvCore *core) {
    if (core->ov286.item != 0 && core->ov287.partyIndex != BPLIST_PARTY_CANCEL &&
        core->ov286.mode != BBAG_MODE_SHOOTER) {
        BagCursor_SetBattlePositions(core->ov286.bagCursor, core->ov286.rows, core->ov286.pages);
        BagCursor_SetBattleLastItem(core->ov286.bagCursor, core->ov286.item, core->ov286.pocket);
    }
}

// The steps of the studio's scenario: fade out, run it, then fade in; 0 is before it has been set up
enum {
    BTLV_CORE_SCENARIO_SEQ_IDLE,
    BTLV_CORE_SCENARIO_SEQ_FADE_OUT,
    BTLV_CORE_SCENARIO_SEQ_START_SCENARIO,
    BTLV_CORE_SCENARIO_SEQ_SCENARIO_DONE,
    BTLV_CORE_SCENARIO_SEQ_FADE_IN,
    BTLV_CORE_SCENARIO_SEQ_FADE_IN_DONE,
};

void BtlvCore_StartScenario(BtlvCore *core, u32 scene) {
    if (core->subSeq == 0) {
        core->ov288.done = FALSE;
        core->ov288.heapId = core->heapId;
        core->ov288.font = core->font;
        core->ov288.abort = 0;
        core->ov288.close = 0;
        core->ov288.party = GetClientPokeParty(core->mainModule, 1);
        core->ov288.scenario = GetStudioMovieId(core->mainModule);
        core->ov288.scene = scene;
        core->subSeq = BTLV_CORE_SCENARIO_SEQ_FADE_OUT;
    }
}

void BtlvCore_QuitScenario(BtlvCore *core) {
    core->ov288.close = 1;
}

BOOL BtlvCore_WaitScenario(BtlvCore *core) {
    switch (core->subSeq) {
    case BTLV_CORE_SCENARIO_SEQ_IDLE:
        break;
    case BTLV_CORE_SCENARIO_SEQ_FADE_OUT:
        BtlvScd_StartFadeOut(core->scd, 1);
        GFL_OvlLoad(OVERLAY_ID(285));
        core->subSeq = BTLV_CORE_SCENARIO_SEQ_START_SCENARIO;
        break;
    case BTLV_CORE_SCENARIO_SEQ_START_SCENARIO:
        if (BtlvScd_IsFadeDone(core->scd)) {
            BtlvScd_OnFadeOutDone(core->scd);
            GFL_OvlLoad(OVERLAY_ID(288));
            BScenarioMain_Start(&core->ov288);
            core->subSeq = BTLV_CORE_SCENARIO_SEQ_SCENARIO_DONE;
        }
        break;
    case BTLV_CORE_SCENARIO_SEQ_SCENARIO_DONE:
        if (core->ov288.done) {
            GFL_OvlUnload(OVERLAY_ID(288));
            core->subSeq = BTLV_CORE_SCENARIO_SEQ_FADE_IN;
        }
        break;
    case BTLV_CORE_SCENARIO_SEQ_FADE_IN:
        BtlvScd_StartFadeIn(core->scd);
        BtlvScd_OnFadeInStart(core->scd);
        core->subSeq = BTLV_CORE_SCENARIO_SEQ_FADE_IN_DONE;
        break;
    case BTLV_CORE_SCENARIO_SEQ_FADE_IN_DONE:
        if (BtlvScd_IsFadeDone(core->scd)) {
            GFL_OvlUnload(OVERLAY_ID(285));
            core->subSeq = BTLV_CORE_SCENARIO_SEQ_IDLE;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The steps of the choice: fade out, run it, then fade in; 0 is before it has been set up
enum {
    BTLV_CORE_CHOICE_SEQ_IDLE,
    BTLV_CORE_CHOICE_SEQ_FADE_OUT,
    BTLV_CORE_CHOICE_SEQ_START_CHOICE,
    BTLV_CORE_CHOICE_SEQ_CHOICE_DONE,
    BTLV_CORE_CHOICE_SEQ_FADE_IN,
    BTLV_CORE_CHOICE_SEQ_FADE_IN_DONE,
};

void BtlvCore_StartChoice(BtlvCore *core) {
    if (core->subSeq == 0) {
        core->ov289.done = FALSE;
        core->ov289.heapId = core->heapId;
        core->ov289.font = core->font;
        core->ov289.skip = 0;
        core->subSeq = BTLV_CORE_CHOICE_SEQ_FADE_OUT;
    }
}

void BtlvCore_SetupChoice(BtlvCore *core, u32 count, u32 *result) {
    core->ov289.count = count;
    core->ov289.result = result;
}

void BtlvCore_SetChoiceStr(BtlvCore *core, u32 index, StrBuf *value) {
    core->ov289.strs[index] = value;
}

BOOL BtlvCore_WaitChoice(BtlvCore *core) {
    switch (core->subSeq) {
    case BTLV_CORE_CHOICE_SEQ_IDLE:
        break;
    case BTLV_CORE_CHOICE_SEQ_FADE_OUT:
        BtlvScd_StartFadeOut(core->scd, 0);
        GFL_OvlLoad(OVERLAY_ID(285));
        core->subSeq = BTLV_CORE_CHOICE_SEQ_START_CHOICE;
        break;
    case BTLV_CORE_CHOICE_SEQ_START_CHOICE:
        if (BtlvScd_IsFadeDone(core->scd)) {
            BtlvScd_OnFadeOutDone(core->scd);
            GFL_OvlLoad(OVERLAY_ID(289));
            BChoiceMain_Start(&core->ov289);
            core->subSeq = BTLV_CORE_CHOICE_SEQ_CHOICE_DONE;
        }
        break;
    case BTLV_CORE_CHOICE_SEQ_CHOICE_DONE:
        if (core->ov289.done) {
            GFL_OvlUnload(OVERLAY_ID(289));
            core->subSeq = BTLV_CORE_CHOICE_SEQ_FADE_IN;
        }
        break;
    case BTLV_CORE_CHOICE_SEQ_FADE_IN:
        BtlvScd_StartFadeIn(core->scd);
        BtlvScd_OnFadeInStart(core->scd);
        core->subSeq = BTLV_CORE_CHOICE_SEQ_FADE_IN_DONE;
        break;
    case BTLV_CORE_CHOICE_SEQ_FADE_IN_DONE:
        if (BtlvScd_IsFadeDone(core->scd)) {
            GFL_OvlUnload(OVERLAY_ID(285));
            core->subSeq = BTLV_CORE_CHOICE_SEQ_IDLE;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void BtlvCore_StartMoveEffect(BtlvCore *core, u8 attackerPos, u8 targetPos, u16 move, s32 moveTarget, u32 variant,
                              u8 effectParam2) {
    u8 attacker;
    u8 target;

    attacker = BattlePosToViewPos(core->mainModule, attackerPos);
    if (targetPos != BTL_POS_NONE) {
        target = BattlePosToViewPos(core->mainModule, targetPos);
    } else {
        target = 0xff;
    }
    BtlvScu_StartMoveEffect(core->scu, attacker, target, move, moveTarget, variant, effectParam2);
}

BOOL BtlvCore_WaitMoveEffect(BtlvCore *core) {
    return BtlvScu_WaitMoveEffect(core->scu);
}

void BtlvCore_StartDamage(BtlvCore *core, u16 move, u8 pos, u8 type) {
    BtlvPosEffectWork *work;

    work = BtlvCore_GetWork(core, sizeof(BtlvPosEffectWork));
    work->type = type;
    work->pos = pos;
    work->unk08 = 0;
    work->move = move;
    BtlvCore_SetSubProc(core, BtlvCore_ProcDamage);
}

BOOL BtlvCore_WaitDamage(BtlvCore *core) {
    return BtlvCore_RunSubProc(core);
}

// The steps of the damage: start it, then wait for it
enum {
    BTLV_CORE_DAMAGE_SEQ_START,
    BTLV_CORE_DAMAGE_SEQ_WAIT,
};

BOOL BtlvCore_ProcDamage(s32 *seq, void *arg) {
    BtlvCore *core = arg;
    BtlvPosEffectWork *work;

    work = BtlvCore_GetWork(core, sizeof(BtlvPosEffectWork));
    switch (*seq) {
    case BTLV_CORE_DAMAGE_SEQ_START:
        BtlvScu_StartDamage(core->scu, work->pos, work->move, BattleClient_IsChapterSkipping(core->client));
        BtlvCore_PlayDamageSE(core, work->type);
        (*seq)++;
        break;
    case BTLV_CORE_DAMAGE_SEQ_WAIT:
        if (BtlvScu_WaitDamage(core->scu)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void BtlvCore_StartDamageEffect(BtlvCore *core, u16 move, u8 pos, u32 type) {
    BtlvPosEffectWork *work;

    if (!BattleClient_IsChapterSkipping(core->client)) {
        work = BtlvCore_GetWork(core, sizeof(BtlvPosEffectWork));
        work->type = type;
        work->pos = pos;
        work->unk08 = 0;
        work->move = move;
        BtlvCore_SetSubProc(core, BtlvCore_ProcDamageEffect);
    }
}

BOOL BtlvCore_WaitDamageEffect(BtlvCore *core) {
    return BtlvCore_RunSubProc(core);
}

// The steps of the damage's effect: start it, then wait for it
enum {
    BTLV_CORE_DAMAGE_EFFECT_SEQ_START,
    BTLV_CORE_DAMAGE_EFFECT_SEQ_WAIT,
};

BOOL BtlvCore_ProcDamageEffect(s32 *seq, void *arg) {
    BtlvCore *core = arg;
    BtlvPosEffectWork *work;

    work = BtlvCore_GetWork(core, sizeof(BtlvPosEffectWork));
    switch (*seq) {
    case BTLV_CORE_DAMAGE_EFFECT_SEQ_START:
        BtlvScu_StartDamageEffect(core->scu, work->pos, work->move);
        BtlvCore_PlayDamageSE(core, work->type);
        (*seq)++;
        break;
    case BTLV_CORE_DAMAGE_EFFECT_SEQ_WAIT:
        if (BtlvScu_WaitDamageEffect(core->scu)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void BtlvCore_StartMultiDamage(BtlvCore *core, u16 count, u32 type, const u8 *monIds, u16 move) {
    BtlvMultiEffectWork *work;
    u32 i;

    work = BtlvCore_GetWork(core, sizeof(BtlvMultiEffectWork));
    work->type = type;
    work->count = count;
    work->move = move;
    work->seq = 0;
    for (i = 0; i < count; i++) {
        work->pos[i] = MonIDToBattlePos(core->mainModule, core->pokeCon, monIds[i]);
    }
}

// The steps of the damage to several mons: start each one's, then wait for them and their message
enum {
    BTLV_CORE_MULTI_DAMAGE_SEQ_START,
    BTLV_CORE_MULTI_DAMAGE_SEQ_WAIT,
};

BOOL BtlvCore_WaitMultiDamage(BtlvCore *core) {
    BtlvMultiEffectWork *work;
    BOOL flag;
    u32 i;

    work = BtlvCore_GetWork(core, sizeof(BtlvMultiEffectWork));
    switch (work->seq) {
    case BTLV_CORE_MULTI_DAMAGE_SEQ_START:
        flag = BattleClient_IsChapterSkipping(core->client);
        for (i = 0; i < work->count; i++) {
            BtlvScu_StartDamage(core->scu, work->pos[i], work->move, flag);
        }
        BtlvCore_PlayDamageSE(core, work->type);
        work->seq++;
        break;
    case BTLV_CORE_MULTI_DAMAGE_SEQ_WAIT:
        if (BtlvScu_WaitDamage(core->scu) && BtlvScu_WaitMsg(core->scu)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The damage's sound: the super-effective and not-very-effective ones, and the normal one for everything else. type
// is BtlCalc_GetEffectivenessCategory's result, whose set has no name yet
void BtlvCore_PlayDamageSE(BtlvCore *core, u32 type) {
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
    BtlvCore_PlaySE(core, se);
}

void BtlvCore_SetMonVisible(BtlvCore *core, u8 pos, u32 visible) {
    if (BtlvEffect_CheckExist(pos) && visible != BtlvEffect_CheckExistPokemon(pos)) {
        if (visible == 1) {
            BtlvEffect_StartEffect285(pos);
        } else {
            BtlvEffect_StartEffect286(pos);
        }
    }
}

void BtlvCore_StartGaugeHP(BtlvCore *core, u8 pos) {
    BtlvScu_StartGaugeHP(core->scu, pos, BattleClient_IsChapterSkipping(core->client));
}

BOOL BtlvCore_WaitGaugeHP(BtlvCore *core) {
    if (BtlvScu_WaitGaugeHP(core->scu)) {
        return TRUE;
    }
    return FALSE;
}

void BtlvCore_StartPosEffect(BtlvCore *core, u32 pos, u16 effect) {
    if (!BattleClient_IsChapterSkipping(core->client)) {
        BtlvEffect_StartPos(pos, effect);
    }
}

BOOL BtlvCore_WaitPosEffect(BtlvCore *core) {
    if (!BtlvEffect_IsBusy()) {
        return TRUE;
    }
    return FALSE;
}

void BtlvCore_StartAtkDefEffect(BtlvCore *core, u32 atkPos, u32 defPos, u16 effect) {
    BtlvEffect_StartAtkDef(atkPos, defPos, effect);
}

BOOL BtlvCore_WaitAtkDefEffect(BtlvCore *core) {
    if (!BtlvEffect_IsBusy()) {
        return TRUE;
    }
    return FALSE;
}

void BtlvCore_StartFaint(BtlvCore *core, u8 pos) {
    BtlvScu_StartFaint(core->scu, pos, BattleClient_IsChapterSkipping(core->client));
}

BOOL BtlvCore_WaitFaint(BtlvCore *core) {
    return BtlvScu_WaitFaint(core->scu);
}

void BtlvCore_StartShowMon(BtlvCore *core, u8 pos) {
    BtlvScu_ShowMon(core->scu, pos);
}

BOOL BtlvCore_WaitShowMon(BtlvCore *core) {
    return BtlvScu_WaitShowMon(core->scu);
}

void BtlvCore_StartSwitchOut(BtlvCore *core, u8 pos, u16 effect) {
    BtlvScu_StartMemberOut(core->scu, pos, effect, BattleClient_IsChapterSkipping(core->client));
}

BOOL BtlvCore_WaitSwitchOut(BtlvCore *core) {
    return BtlvScu_WaitMemberOut(core->scu);
}

void BtlvCore_StartSwitchIn(BtlvCore *core, u8 pos, u8 clientId, u8 slot) {
    BtlvMonEffectWork *work;
    BattleMon *mon;

    work = BtlvCore_GetWork(core, sizeof(BtlvMonEffectWork));
    mon = PokeCon_GetPosMonInner(core->pokeCon, pos);
    work->clientId = clientId;
    work->slot = slot;
    work->pos = pos;
    work->monId = GetMonID(mon);
    BtlvCore_SetSubProc(core, BtlvCore_ProcSwitchIn);
}

BOOL BtlvCore_WaitSwitchIn(BtlvCore *core) {
    return BtlvCore_RunSubProc(core);
}

// The steps of a mon's switch-in: start it, then wait for it
enum {
    BTLV_CORE_SWITCH_IN_SEQ_START,
    BTLV_CORE_SWITCH_IN_SEQ_WAIT,
};

BOOL BtlvCore_ProcSwitchIn(s32 *seq, void *arg) {
    BtlvCore *core = arg;
    BtlvMonEffectWork *work;

    work = BtlvCore_GetWork(core, sizeof(BtlvMonEffectWork));
    switch (*seq) {
    case BTLV_CORE_SWITCH_IN_SEQ_START:
        BtlvScu_StartMemberIn(core->scu, work->pos, work->clientId, work->slot,
                              BattleClient_IsChapterSkipping(core->client));
        (*seq)++;
        break;
    case BTLV_CORE_SWITCH_IN_SEQ_WAIT:
        if (BtlvScu_WaitMemberIn(core->scu)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void BtlvCore_MakeString(const BtlvStringParam *param, StrBuf *stringBuffer) {
    switch (param->type) {
    case BTLV_STR_STD:
        BtlString_FormatStdMsgArgs(stringBuffer, param->message, param->args);
        break;
    case BTLV_STR_SET:
        BtlString_FormatSetMsg(stringBuffer, param->message, param->args);
        break;
    case BTLV_STR_UI:
        BtlString_LoadUIMsg(stringBuffer, param->message);
        break;
    case BTLV_STR_LEARN:
        BtlString_FormatLearnMsg(stringBuffer, param->message, param->args);
        break;
    case BTLV_STR_YES_NO:
        BtlString_FormatYesNoMsg(stringBuffer, param->message, param->args);
        break;
    case BTLV_STR_MOVE:
        BtlString_FormatMoveMsg(stringBuffer, param->args[0], param->args[1]);
        break;
    case BTLV_STR_TRAINER_WIN_LOSE:
        BtlString_LoadTrainerWinLoseMsg(stringBuffer, param->args[0], param->args[1]);
        break;
    case BTLV_STR_MOVIE_SCRIPT:
        BtlString_FormatMovieScriptMsg(stringBuffer, param->message);
        break;
    case BTLV_STR_MOVIE:
        BtlString_FormatMovieMsg(stringBuffer, param->message);
        break;
    }
}

void BtlvCore_CopyMsgStr(BtlvCore *core, const StrBuf *src) {
    GFL_StrBufCopy(core->stringBuffer, src);
}

void BtlvCore_MakeMsg(BtlvCore *core, const BtlvStringParam *param) {
    BtlvCore_MakeString(param, core->stringBuffer);
}

void BtlvCore_StartMadeMsg(BtlvCore *core) {
    BtlvCore_StartMsgStr(core, core->stringBuffer, 0x50, NULL);
}

void BtlvCore_StartMsg(BtlvCore *core, const BtlvStringParam *param) {
    BtlvCore_MakeString(param, core->stringBuffer);
    BtlvCore_StartMsgStr(core, core->stringBuffer, param->mode, 0);
}

void BtlvCore_StartMsgCallback(BtlvCore *core, const BtlvStringParam *param, BtlvMsgCallback callback) {
    BtlvCore_MakeString(param, core->stringBuffer);
    BtlvCore_StartMsgStr(core, core->stringBuffer, param->mode, callback);
}

void BtlvCore_PrintMsg(BtlvCore *core, const BtlvStringParam *param) {
    BtlvCore_MakeString(param, core->stringBuffer);
    BtlvCore_PrintMsgStr(core, core->stringBuffer);
}

void BtlvCore_StartMsgStd(BtlvCore *core, u16 message, const u32 *args) {
    BtlString_FormatStdMsgArgs(core->stringBuffer, message, args);
    BtlvCore_StartMsgStr(core, core->stringBuffer, 0x50, NULL);
}

void BtlvCore_StartMsgSet(BtlvCore *core, u16 message, const u32 *args) {
    BtlString_FormatSetMsg(core->stringBuffer, message, args);
    BtlvCore_StartMsgStr(core, core->stringBuffer, 0x50, NULL);
}

BOOL BtlvCore_StartMsgTrainer(BtlvCore *core, u32 trainerId, u32 msgId) {
    if (TrainerMsg_CheckExists(trainerId, msgId, core->heapId)) {
        TrainerMsg_Load(trainerId, msgId, core->stringBuffer, core->heapId);
        BtlvCore_StartMsgStr(core, core->stringBuffer, 0x50, NULL);
    } else {
        return FALSE;
    }
    return TRUE;
}

void BtlvCore_StartMsgMove(BtlvCore *core, u8 monId, u16 move) {
    BtlString_FormatMoveMsg(core->stringBuffer, monId, move);
    BtlvCore_StartMsgStr(core, core->stringBuffer, 0x50, NULL);
}

BOOL BtlvCore_WaitMsg(BtlvCore *core) {
    return BtlvScu_WaitMsg(core->scu);
}

BOOL BtlvCore_IsMsgJustDone(BtlvCore *core) {
    return BtlvScu_IsMsgFinished(core->scu);
}

void BtlvCore_StartMsgStr(BtlvCore *core, const StrBuf *stringBuffer, u16 wait, BtlvMsgCallback callback) {
    if (!BattleClient_IsChapterSkipping(core->client)) {
        BtlvScu_StartMsg(core->scu, stringBuffer, wait, callback);
    }
}

void BtlvCore_PrintMsgStr(BtlvCore *core, const StrBuf *stringBuffer) {
    BtlvScu_PrintMsgAtOnce(core->scu, stringBuffer);
}

void BtlvCore_ShowAbilityWin(BtlvCore *core, u8 pos, BOOL flash) {
    BtlvScu_StartAbilityWinShow(core->scu, pos, flash);
}

BOOL BtlvCore_WaitShowAbilityWin(BtlvCore *core, u8 pos) {
    return BtlvScu_WaitAbilityWinShow(core->scu, pos);
}

void BtlvCore_HideAbilityWin(BtlvCore *core, u8 pos) {
    BtlvScu_StartAbilityWinHide(core->scu, pos);
}

BOOL BtlvCore_WaitHideAbilityWin(BtlvCore *core, u8 pos) {
    return BtlvScu_WaitAbilityWinHide(core->scu, pos);
}

void BtlvCore_UpdateAbilityWin(BtlvCore *core, u8 pos) {
    BtlvScu_StartAbilityWinChange(core->scu, pos);
}

BOOL BtlvCore_WaitUpdateAbilityWin(BtlvCore *core, u8 pos) {
    return BtlvScu_WaitAbilityWinChange(core->scu, pos);
}

void BtlvCore_StartRankDownEffect(BtlvCore *core, u32 pos) {
    BtlvEffect_StartPos(pos, 0x262);
}

void BtlvCore_StartRankUpEffect(BtlvCore *core, u32 pos) {
    BtlvEffect_StartPos(pos, 0x261);
}

BOOL BtlvCore_WaitRankEffect(BtlvCore *core, u32 pos) {
    if (!BtlvEffect_IsBusy()) {
        return TRUE;
    }
    return FALSE;
}

void BtlvCore_StartWaitMsg(BtlvCore *core) {
    BtlvEffect_SetIdleEffectMode(BTLV_IDLE_EFFECT_WAIT_MSG);
    BtlvScu_StartWaitMsg(core->scu);
}

BOOL BtlvCore_IsWaitMsgDone(BtlvCore *core) {
    return BtlvScu_WaitWaitMsg(core->scu);
}

void BtlvCore_EndWaitMsg(BtlvCore *core) {
    BtlvEffect_StopIdleEffect();
    BtlvScu_HideWaitMsg(core->scu);
}

void BtlvCore_StartUseItemEffect(BtlvCore *core, u8 pos) {
    BtlvScu_StartPosCueEffect(core->scu, BattlePosToViewPos(core->mainModule, pos));
}

BOOL BtlvCore_WaitUseItemEffect(BtlvCore *core, u8 pos) {
    return BtlvScu_IsPosCueEffectDone(core->scu, BattlePosToViewPos(core->mainModule, pos));
}

void BtlvCore_StartIllusionBreak(BtlvCore *core, u8 pos, u32 skip) {
    BtlvScu_StartChangeMon(core->scu, pos, skip);
}

BOOL BtlvCore_WaitIllusionBreak(BtlvCore *core) {
    return BtlvScu_WaitChangeMon(core->scu);
}

void BtlvCore_StartFormChange(BtlvCore *core, u32 pos) {
    BtlvScu_StartChangeForm(core->scu, pos, BattleClient_IsChapterSkipping(core->client));
}

BOOL BtlvCore_WaitFormChange(BtlvCore *core) {
    return BtlvScu_WaitChangeSprite(core->scu);
}

void BtlvCore_StartTransform(BtlvCore *core, u32 pos, u32 targetPos) {
    BtlvScu_StartTransform(core->scu, pos, targetPos, BattleClient_IsChapterSkipping(core->client));
}

BOOL BtlvCore_WaitTransform(BtlvCore *core) {
    return BtlvScu_WaitChangeSprite(core->scu);
}

void BtlvCore_StartHideMsgWin(BtlvCore *core) {
    BtlvScu_StartMsgWinHide(core->scu);
}

BOOL BtlvCore_WaitHideMsgWin(BtlvCore *core) {
    return BtlvScu_WaitMsgWinHide(core->scu);
}

void BtlvCore_StartSwapPokemon(BtlvCore *core, u8 clientId, u8 viewPos1, u8 viewPos2, u8 slot1, u8 slot2) {
    BtlvSwapWork *work;

    work = BtlvCore_GetWork(core, sizeof(BtlvSwapWork));
    work->clientId = clientId;
    work->viewPos1 = viewPos1;
    work->viewPos2 = viewPos2;
    work->slot1 = slot1;
    work->slot2 = slot2;
    work->pos1 = GetClientBattlePos(core->mainModule, clientId, slot1);
    work->pos2 = GetClientBattlePos(core->mainModule, clientId, slot2);
    BtlvCore_SetSubProc(core, BtlvCore_ProcSwapPokemon);
}

BOOL BtlvCore_WaitSwapPokemon(BtlvCore *core) {
    return BtlvCore_RunSubProc(core);
}

// The steps of the swap of two mons: the effect and its sound, hiding the two gauges, then showing them
enum {
    BTLV_CORE_SWAP_POKEMON_SEQ_START,
    BTLV_CORE_SWAP_POKEMON_SEQ_HIDE_GAUGE,
    BTLV_CORE_SWAP_POKEMON_SEQ_SHOW_GAUGE,
};

BOOL BtlvCore_ProcSwapPokemon(s32 *seq, void *arg) {
    BtlvCore *core = arg;
    BtlvSwapWork *work;

    work = BtlvCore_GetWork(core, sizeof(BtlvSwapWork));
    switch (*seq) {
    case BTLV_CORE_SWAP_POKEMON_SEQ_START:
        BtlvEffect_SwapPokemon(work->viewPos1, work->viewPos2);
        BtlvCore_PlaySE(core, 0x57b);
        (*seq)++;
        break;
    case BTLV_CORE_SWAP_POKEMON_SEQ_HIDE_GAUGE:
        if (!BtlvEffect_IsBusy()) {
            BtlvScu_HideGaugePair(core->scu, work->pos1, work->pos2);
            (*seq)++;
        }
        break;
    case BTLV_CORE_SWAP_POKEMON_SEQ_SHOW_GAUGE:
        if (BtlvScu_ShowGaugePair(core->scu, work->pos1, work->pos2)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void BtlvCore_ShowRotationScreen(BtlvCore *core, u8 dir) {
    void *work;

    work = BtlvCore_GetWork(core, 0x3c);
    GetClientParty(core->pokeCon, core->clientId);
    BtlvScd_ShowRotationScreen(core->scd, work);
}

BOOL BtlvCore_PollRotationInput(BtlvCore *core, u8 *out) {
    if (BtlvScd_PollRotationInput(core->scd, out)) {
        return TRUE;
    }
    return FALSE;
}

void BtlvCore_HideRotationScreen(BtlvCore *core) {
    BtlvScd_HideRotationScreen(core->scd);
}

void BtlvCore_StartRotation(BtlvCore *core, u8 clientId, u8 dir) {
    BtlvRotateWork *work;

    if (dir != BTLV_EFFECT_ROTATE_NONE) {
        work = BtlvCore_GetWork(core, sizeof(BtlvRotateWork));
        work->clientId = clientId;
        work->dir = dir;
        work->pos[0] = GetClientBattlePos(core->mainModule, clientId, 0);
        work->pos[1] = GetClientBattlePos(core->mainModule, clientId, 1);
        work->pos[2] = GetClientBattlePos(core->mainModule, clientId, 2);
        work->viewPosition[0] = BattlePosToViewPos(core->mainModule, work->pos[0]);
        work->viewPosition[1] = BattlePosToViewPos(core->mainModule, work->pos[1]);
        work->viewPosition[2] = BattlePosToViewPos(core->mainModule, work->pos[2]);
        BtlvCore_SetSubProc(core, BtlvCore_ProcRotation);
    }
}

BOOL BtlvCore_WaitRotation(BtlvCore *core) {
    return BtlvCore_RunSubProc(core);
}

// The steps of the rotation: the effect, hiding the three gauges, then showing them
enum {
    BTLV_CORE_ROTATION_SEQ_START,
    BTLV_CORE_ROTATION_SEQ_HIDE_GAUGE,
    BTLV_CORE_ROTATION_SEQ_SHOW_GAUGE,
};

BOOL BtlvCore_ProcRotation(s32 *seq, void *arg) {
    BtlvCore *core = arg;
    BtlvRotateWork *work;
    BOOL done;

    work = BtlvCore_GetWork(core, sizeof(BtlvRotateWork));
    switch (*seq) {
    case BTLV_CORE_ROTATION_SEQ_START:
        BtlvEffect_StartRotation(work->dir, work->viewPosition[0] & 1, !BattleClient_IsChapterSkipping(core->client));
        (*seq)++;
        break;
    case BTLV_CORE_ROTATION_SEQ_HIDE_GAUGE:
        if (!BtlvEffect_IsBusy()) {
            BtlvScu_HideGauge(core->scu, work->pos[0]);
            BtlvScu_HideGauge(core->scu, work->pos[1]);
            BtlvScu_HideGauge(core->scu, work->pos[2]);
            (*seq)++;
        }
        break;
    case BTLV_CORE_ROTATION_SEQ_SHOW_GAUGE:
        done = TRUE;
        if (!BtlvScu_ShowGauge(core->scu, work->pos[0])) {
            done = FALSE;
        }
        if (!BtlvScu_ShowGauge(core->scu, work->pos[1])) {
            done = FALSE;
        }
        if (!BtlvScu_ShowGauge(core->scu, work->pos[2])) {
            done = FALSE;
        }
        if (done) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void BtlvCore_ShowYesNo(BtlvCore *core, const BtlvStringParam *yes, const BtlvStringParam *no, u32 canCancel) {
    BtlvInputYesNoParam *work;

    work = BtlvCore_GetWork(core, sizeof(BtlvInputYesNoParam));
    work->strs[0] = GFL_StrBufCreate(0x20, HEAPID_TAIL(core->heapId));
    work->strs[1] = GFL_StrBufCreate(0x20, HEAPID_TAIL(core->heapId));
    work->canCancel = canCancel;
    BtlvCore_MakeString(yes, work->strs[0]);
    BtlvCore_MakeString(no, work->strs[1]);
    BtlvScd_ShowYesNo(core->scd, work);
    GFL_HeapFree(work->strs[0]);
    GFL_HeapFree(work->strs[1]);
}

BOOL BtlvCore_PollYesNo(BtlvCore *core, u32 *answer) {
    return BtlvScd_PollYesNo(core->scd, answer);
}

// The steps of the move to forget's selection: fade out, the party list, then wait for the fade in; the default takes
// the slot and ends it
enum {
    BTLV_CORE_FORGET_MOVE_SEQ_FADE_OUT,
    BTLV_CORE_FORGET_MOVE_SEQ_START_LIST,
    BTLV_CORE_FORGET_MOVE_SEQ_LIST_DONE,
    BTLV_CORE_FORGET_MOVE_SEQ_FADE_IN_DONE,
};

void BtlvCore_StartForgetMoveSelect(BtlvCore *core, u8 partyIndex, u16 move) {
    BtlvCore_SetupPokeListParam(core, &core->ov287, BPLIST_MODE_FORGET_MOVE, partyIndex, move);
    core->subSeq = BTLV_CORE_FORGET_MOVE_SEQ_FADE_OUT;
}

BOOL BtlvCore_WaitForgetMoveSelect(BtlvCore *core, u8 *slot) {
    switch (core->subSeq) {
    case BTLV_CORE_FORGET_MOVE_SEQ_FADE_OUT:
        BtlvScd_StartFadeOut(core->scd, 0);
        GFL_OvlLoad(OVERLAY_ID(285));
        core->subSeq++;
        break;
    case BTLV_CORE_FORGET_MOVE_SEQ_START_LIST:
        if (BtlvScd_IsFadeDone(core->scd)) {
            BtlvScd_OnFadeOutDone(core->scd);
            GFL_OvlLoad(OVERLAY_ID(287));
            BPlistMain_Start(&core->ov287);
            core->subSeq++;
        }
        break;
    case BTLV_CORE_FORGET_MOVE_SEQ_LIST_DONE:
        if (core->ov287.done) {
            GFL_OvlUnload(OVERLAY_ID(287));
            BtlvScd_StartFadeIn(core->scd);
            BtlvScd_OnFadeInStart(core->scd);
            core->subSeq++;
        }
        break;
    case BTLV_CORE_FORGET_MOVE_SEQ_FADE_IN_DONE:
        if (BtlvScd_IsFadeDone(core->scd)) {
            core->subSeq++;
        }
        break;
    default:
        *slot = core->ov287.slot;
        GFL_OvlUnload(OVERLAY_ID(285));
        core->subSeq = BTLV_CORE_FORGET_MOVE_SEQ_FADE_OUT;
        return TRUE;
    }
    return FALSE;
}

void BtlvCore_StartLevelUpWin(BtlvCore *core, BattleMon *mon, const BattleMonLevelUp *levelUp) {
    BtlvScu_StartLevelUpWinOpen(core->scu, mon, levelUp);
}

BOOL BtlvCore_WaitLevelUpWin(BtlvCore *core) {
    return BtlvScu_WaitLevelUpWinOpen(core->scu);
}

void BtlvCore_StartLevelUpStats(BtlvCore *core) {
    BtlvScu_StartLevelUpWinStats(core->scu);
}

BOOL BtlvCore_WaitLevelUpStats(BtlvCore *core) {
    return BtlvScu_WaitLevelUpWinStats(core->scu);
}

void BtlvCore_StartCloseLevelUpWin(BtlvCore *core) {
    BtlvScu_StartLevelUpWinClose(core->scu);
}

BOOL BtlvCore_WaitCloseLevelUpWin(BtlvCore *core) {
    return BtlvScu_WaitLevelUpWinClose(core->scu);
}

void BtlvCore_StartFadeOut(BtlvCore *core) {
    BtlvScu_StartFadeOut(core->scu);
}

BOOL BtlvCore_WaitFadeOut(BtlvCore *core) {
    return BtlvScu_IsFadeDone(core->scu);
}

void BtlvCore_StartFadeIn(BtlvCore *core) {
    BtlvScu_StartFadeIn(core->scu);
}

BOOL BtlvCore_WaitFadeIn(BtlvCore *core) {
    return BtlvScu_IsFadeDone(core->scu);
}

void BattleClientCmd_ForceQuitInputNotify(BtlvCore *core) {
    BtlvScd_ForceQuitInput(core->scd);
}

BOOL BattleClientCmd_ForceQuitInputWait(BtlvCore *core) {
    return BtlvScd_IsForceQuitInputDone(core->scd);
}

u32 BtlvCore_CheckRecorderInput(BtlvCore *core) {
    return BtlvScd_CheckRecorderInput(core->scd);
}

void BtlvCore_ShowRecorderChapter(BtlvCore *core, u16 chapter, u16 targetChapter) {
    core->recorderParam.chapter = chapter;
    core->recorderParam.targetChapter = targetChapter;
    core->recorderParam.mode = BTLV_RECORDER_MSG_NONE;
    BtlvScd_ShowRecorderScreen(core->scd, &core->recorderParam);
}

// Shows the recorder screen at the chapter skipped to, with the message that the video is being skipped
void BtlvCore_ShowRecorderSkipping(BtlvCore *core, u16 chapter) {
    core->recorderParam.chapter = chapter;
    core->recorderParam.targetChapter = chapter;
    core->recorderParam.mode = BTLV_RECORDER_MSG_SKIPPING;
    BtlvScd_ShowRecorderScreen(core->scd, &core->recorderParam);
}

void BtlvCore_ShowRecorderMessage(BtlvCore *core, u32 chapter, u32 mode) {
    core->recorderParam.chapter = chapter;
    core->recorderParam.targetChapter = chapter;
    core->recorderParam.mode = mode;
    BtlvScd_ShowRecorderScreen(core->scd, &core->recorderParam);
}

void BtlvCore_PlaySE(BtlvCore *core, u32 se) {
    if (!BattleClient_IsChapterSkipping(core->client)) {
        GFL_SndSEPlay(se);
    }
}

// Function names from swan.
void Btlv_StringParam_Setup(BtlvStringParam *param, u32 type, u16 message) {
    u32 i;

    for (i = 0; i < 9; i++) {
        param->args[i] = 0;
    }
    param->count = 0;
    param->message = message;
    param->type = type;
    param->mode = 0x50;
}

void Btlv_StringParam_AddArg(BtlvStringParam *param, u32 arg) {
    u8 count;

    count = param->count;
    if (count < 9) {
        param->count = count + 1;
        param->args[count] = arg;
    }
}

void Btlv_StringParam_SetWait(BtlvStringParam *param, u8 mode) {
    param->mode = mode;
}

void BtlvCore_SetClactGauge(BtlvCore *core, u32 count, u32 pos) {
    if (GetStudioMode(core->mainModule) == BTL_STUDIO_MODE_FILM) {
        BtlvClact_SetGauge(BtlvEffect_GetClact(), count, pos);
    }
}

void BtlvCore_ShowClactPopup(BtlvCore *core, u32 number) {
    if (GetStudioMode(core->mainModule) == BTL_STUDIO_MODE_FILM) {
        BtlvClact_ShowPopup(BtlvEffect_GetClact(), number, core->font);
    }
}

BOOL BtlvCore_IsClactPopupShowing(BtlvCore *core) {
    if (GetStudioMode(core->mainModule) == BTL_STUDIO_MODE_FILM) {
        return BtlvClact_IsPopupShowing(BtlvEffect_GetClact());
    }
    return FALSE;
}

void BtlvCore_SetTypeIconVisible(BtlvCore *core, u32 visible, u32 index, u32 sequence) {
    if (GetStudioMode(core->mainModule) == BTL_STUDIO_MODE_PLAYBACK) {
        BtlvScd_SetTypeIconVisible(core->scd, visible, index, sequence);
    }
}

u32 BtlvCore_GetTypeMask(BtlvCore *core) {
    return BtlvScd_GetTypeMask(core->scd);
}

void BtlvCore_StartTypeIconAnim(BtlvCore *core, u32 index) {
    if (GetStudioMode(core->mainModule) == BTL_STUDIO_MODE_PLAYBACK) {
        BtlvScd_StartTypeIconAnim(core->scd, index);
    }
}
