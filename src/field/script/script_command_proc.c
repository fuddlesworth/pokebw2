// The ROM names this file scrcmd_proc.c.
#include "types.h"
#include "app/bag/bag.h"
#include "app/battle_recorder/battle_recorder.h"
#include "app/battle_recorder/battle_recorder_event_battle_video.h"
#include "app/mail/mail_mailbox.h"
#include "app/marine_tube/marine_tube_board.h"
#include "app/monolith/monolith.h"
#include "app/pokedex/pokedex_award.h"
#include "app/pokedex/pokedex_national_pokedex_award.h"
#include "app/pokedex/pokedex_regional_pokedex_award.h"
#include "app/pokemon_select/pokemon_select.h"
#include "entralink/entralink_intrude_work.h"
#include "entralink/entree_forest/entree_forest.h"
#include "field/beacon/beacon_game_beacon_set.h"
#include "field/event/event_3d_demo.h"
#include "field/gimmick/gimmick_state.h"
#include "field/script/script.h"
#include "field/script/script_command_proc.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "pml/pml_move_reminder.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/save_data/save_data_high_link.h"
#include "system/save_data/save_data_save_control.h"
#include "tournament/battle_subway/battle_subway_subway_map.h"
#include "wifi/battle_match/battle_match.h"
#include "wifi/battle_match/battle_match_event_wifi_battle_match.h"

struct BagScriptResult {
    u16 *hasSelection;
    u16 *item;
};

BOOL ScriptCommand_Proc_FieldOpen(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    ScriptWork_CallEvent(work, EventFieldOpen_CreateHeadless(gsys));
    return TRUE;
}

BOOL ScriptCommand_Proc_FieldClose(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);
    ScriptWork_CallEvent(work, CreateFieldCloseEvent(gsys, field));
    return TRUE;
}

void CreateScriptCommandOverlayProcess(VM *vm, FieldScriptEnv *env, s32 overlayId, const GameProcFunctions *functions,
                                       void *resource, void (*cleanup)(ScriptOverlayWork *), BagScriptResult *data) {
    GameSystem *gsys;
    ScriptWork *scriptWork;
    void **heapPtr;
    ScriptOverlayWork *work;

    gsys = FieldScriptEnv_GetGameSystem(env);
    scriptWork = FieldScriptEnv_GetScriptWork(env);
    heapPtr = ScriptWork_GetUserHeapPtr(scriptWork);
    work = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(ScriptOverlayWork), TRUE, "scrcmd_proc.c", 0x8b);
    work->resource = resource;
    work->data = data;
    work->cleanup = cleanup;
    GSYS_QueueProc(gsys, overlayId, functions, resource);
    *heapPtr = work;
    VM_SetNativeCallback(vm, WaitScriptCommandOverlayProcess);
}

BOOL WaitScriptCommandOverlayProcess(VM *vm, void *data) {
    FieldScriptEnv *env = data;
    GameSystem *gsys;
    ScriptWork *scriptWork;
    ScriptOverlayWork *work;

    gsys = FieldScriptEnv_GetGameSystem(env);
    scriptWork = FieldScriptEnv_GetScriptWork(env);
    work = ScriptWork_GetUserHeap(scriptWork);
    if (GSYS_GetProcManagerState(gsys) != 0) {
        return FALSE;
    }
    if (work->cleanup != NULL) {
        work->cleanup(work);
    } else {
        if (work->resource != NULL) {
            GFL_HeapFree(work->resource);
        }
        if (work->data != NULL) {
            GFL_HeapFree(work->data);
        }
    }
    ScriptWork_FreeUserHeap(scriptWork);
    return TRUE;
}

BOOL ScriptCommand_Proc_RTFreeUserHeap(VM *vm, FieldScriptEnv *env) {
    ScriptWork_FreeUserHeap(FieldScriptEnv_GetScriptWork(env));
    return TRUE;
}

void CallBag_ReadResult(ScriptOverlayWork *work) {
    BagProcessData *bag = work->resource;
    BagScriptResult *result = work->data;
    if (bag->result == 0) {
        *result->hasSelection = FALSE;
    } else {
        *result->hasSelection = TRUE;
    }
    *result->item = bag->item;
    GFL_HeapFree(work->data);
    GFL_HeapFree(work->resource);
}

BOOL ScriptCommand_Proc_CallBag(VM *vm, FieldScriptEnv *env) {
    u16 mode;
    u16 *hasSelection;
    u16 *item;
    BagProcessData *bag;
    BagScriptResult *result;

    FieldScriptEnv_GetGameSystem(env);
    FieldScriptEnv_GetScriptWork(env);
    mode = ScriptReadAny(vm, env);
    hasSelection = ScriptReadVar(vm, env);
    item = ScriptReadVar(vm, env);
    if (mode == 0) {
        mode = 4;
    } else if (mode == 1) {
        mode = 5;
    } else {
        mode = 0;
    }
    bag = BagParam_Create(FieldScriptEnv_GetGameData(env), NULL, mode, HEAPID_GAME_EVENT);
    result = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(BagScriptResult), TRUE, "scrcmd_proc.c", 280);
    result->hasSelection = hasSelection;
    result->item = item;
    CreateScriptCommandOverlayProcess(vm, env, OVERLAY_BAG, &BAG_PROC_FUNCTIONS, bag, CallBag_ReadResult, result);
    return TRUE;
}

void CallMailbox_ReadResult(void *arg) {
    ScriptProcCallbackWork *work = arg;
    MailboxProcessData *mailbox = work->resource;

    if (mailbox->result == MAILBOX_RESULT_CLOSE) {
        *work->data = TRUE;
    } else {
        *work->data = FALSE;
    }
    GFL_HeapFree(work->resource);
}

BOOL ScriptCommand_Proc_CallMailbox(VM *vm, FieldScriptEnv *env) {
    ScriptWork *scriptWork;
    GameSystem *gsys;
    GameData *gameData;
    Field *field;
    MailboxProcessData *mailbox;
    ScriptProcCallbackWork *work;

    scriptWork = FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    gameData = GSYS_GetGameData(gsys);
    field = GSYS_GetField(gsys);
    mailbox = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(MailboxProcessData), FALSE, "scrcmd_proc.c", 335);
    work = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(ScriptProcCallbackWork), FALSE, "scrcmd_proc.c", 336);
    mailbox->gameData = gameData;
    work->resource = mailbox;
    work->data = ScriptReadVar(vm, env);
    ScriptWork_CallEvent(scriptWork, EventFieldSubprocessCall_CreateWithCallback(gsys, field, OVERLAY_MAILBOX,
                                                                                 &MAILBOX_PROC_FUNCTIONS, mailbox,
                                                                                 CallMailbox_ReadResult, work));
    return TRUE;
}

void MoveReminder_ReadResult(void *arg) {
    ScriptProcCallbackWork *work = arg;
    MoveReminderProcessData *data;
    u16 result;

    data = work->resource;
    switch (data->status) {
    case MOVE_REMINDER_STATUS_LEARNED:
    default:
        result = FALSE;
        break;
    case MOVE_REMINDER_STATUS_CANCELLED:
        result = TRUE;
        break;
    }
    *work->data = result;
    GFL_HeapFree(((MoveReminderProcessData *)work->resource)->moves);
    MoveReminderProcessData_Free(work->resource);
}

BOOL ScriptCommand_Proc_MoveReminderCallMoveSelect(VM *vm, FieldScriptEnv *env) {
    ScriptWork *scriptWork;
    GameSystem *gsys;
    GameData *gameData;
    Field *field;
    u16 *result;
    u16 slot;
    PartyPkm *pkm;
    PlayerInfo *playerInfo;
    u16 *moves;
    MoveReminderProcessData *data;
    ScriptProcCallbackWork *work;
    // An enum variable, so that MWCC loads the 1 again for the return value
    MoveReminderMode mode = MOVE_REMINDER_MODE_REMEMBER;

    scriptWork = FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    gameData = GSYS_GetGameData(gsys);
    field = GSYS_GetField(gsys);
    result = ScriptReadVar(vm, env);
    slot = ScriptReadAny(vm, env);
    pkm = PokemonParty_GetPkm(GameData_GetParty(gameData), slot);
    playerInfo = GetGameDataPlayerInfo(gameData);
    moves = PokemonParty_GetRememberableMoves(pkm, HEAPID_GAME_EVENT);
    data = MoveReminderProcessData_Create(HEAPID_GAME_EVENT);
    data->pkm = pkm;
    data->playerInfo = playerInfo;
    data->trainerData = NULL;
    data->gsys = gsys;
    data->moves = moves;
    data->mode = mode;
    work = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(ScriptProcCallbackWork), FALSE, "scrcmd_proc.c", 411);
    work->resource = data;
    work->data = result;
    ScriptWork_CallEvent(scriptWork, EventFieldSubprocessTransition_CreateWithCallback(
                                         gsys, field, OVERLAY_MOVE_REMINDER, &MoveTutorProcFunctions, data,
                                         MoveReminder_ReadResult, work));
    return TRUE;
}

BOOL ScriptCommand_Proc_CallMonolith(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    GameCommSystem *commSystem;
    GameData *gameData;
    MonolithParam *param;
    u8 *saveBytes;
    HighLinkSave *highLink;

    gsys = FieldScriptEnv_GetGameSystem(env);
    commSystem = GSYS_GetGameCommSystem(gsys);
    gameData = GSYS_GetGameData(gsys);
    FieldScriptEnv_GetScriptWork(env);
    Intrude_GetCommWork(commSystem);
    param = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(MonolithParam), TRUE, "scrcmd_proc.c", 444);
    saveBytes = param->powerFlags;
    highLink = getHighLinkBlockAddress(GameData_GetSaveControl(gameData));
    MI_CpuFill8(saveBytes, 0, sizeof(param->powerFlags));
    HighLinkSave_GetSpecialFlags(highLink, saveBytes, 2);
    saveBytes[2] = 1;
    param->unk31 = 0;
    param->gsys = gsys;
    param->netId = 0;
    CreateScriptCommandOverlayProcess(vm, env, OVERLAY_MONOLITH, &MONOLITH_PROC_FUNCTIONS, param, NULL, NULL);
    return TRUE;
}

BOOL ScriptCommand_Proc_Call3DDemo(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work;
    GameSystem *gsys;
    u16 demoId;
    u16 param;
    GameEvent *parent;
    GameEvent *event;

    work = FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    demoId = ScriptReadAny(vm, env);
    param = ScriptReadAny(vm, env);
    parent = ScriptWork_GetEvent(work);
    event = Event3DDemo_Create(gsys, parent, demoId, param, 0);
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

BOOL ScriptCommand_Proc_CallPokedexDiploma(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    GameData *gameData;
    PlayerInfo *playerInfo;
    u16 mode;
    u16 value;
    PokedexAwardParam *award;
    SubwayMapParam *subwayMap;
    MarineTubeBoardParam *board;

    gsys = FieldScriptEnv_GetGameSystem(env);
    gameData = GSYS_GetGameData(gsys);
    playerInfo = GetGameDataPlayerInfo(gameData);
    mode = ScriptReadAny(vm, env);
    value = ScriptReadAny(vm, env);
    if (mode <= 1) {
        GameBeacon_BroadcastPokedexComplete();
    }
    switch (mode) {
    case POKEDEX_DIPLOMA_REGIONAL:
        award = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(PokedexAwardParam), TRUE, "scrcmd_proc.c", 546);
        award->gameData = gameData;
        award->skipIntro = value;
        CreateScriptCommandOverlayProcess(vm, env, OVERLAY_REGIONAL_POKEDEX_AWARD,
                                          &REGIONAL_POKEDEX_AWARD_PROC_FUNCTIONS, award, NULL, NULL);
        break;
    case POKEDEX_DIPLOMA_NATIONAL:
        award = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(PokedexAwardParam), TRUE, "scrcmd_proc.c", 554);
        award->gameData = gameData;
        award->skipIntro = value;
        CreateScriptCommandOverlayProcess(vm, env, OVERLAY_NATIONAL_POKEDEX_AWARD,
                                          &NATIONAL_POKEDEX_AWARD_PROC_FUNCTIONS, award, NULL, NULL);
        break;
    case POKEDEX_DIPLOMA_SUBWAY_MAP:
        subwayMap = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(SubwayMapParam), TRUE, "scrcmd_proc.c", 563);
        subwayMap->playerInfo = playerInfo;
        CreateScriptCommandOverlayProcess(vm, env, OVERLAY_SUBWAY_MAP, &SUBWAY_MAP_PROC_FUNCTIONS, subwayMap, NULL,
                                          NULL);
        break;
    case POKEDEX_DIPLOMA_MARINE_TUBE_BOARD:
        board = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(MarineTubeBoardParam), TRUE, "scrcmd_proc.c", 570);
        board->gsys = gsys;
        board->board = value;
        CreateScriptCommandOverlayProcess(vm, env, OVERLAY_MARINE_TUBE_BOARD, &MARINE_TUBE_BOARD_PROC_FUNCTIONS, board,
                                          NULL, NULL);
        break;
    }
    return TRUE;
}

BOOL ScriptCommand_Proc_callPokemon3Select(VM *vm, FieldScriptEnv *env) {
    u16 *result;
    PokemonSelectParam *param;

    result = ScriptReadVar(vm, env);
    param = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(PokemonSelectParam), TRUE, "scrcmd_proc.c", 597);
    param->result = result;
    CreateScriptCommandOverlayProcess(vm, env, OVERLAY_POKEMON_SELECT, &PokemonSelectProcFunctions, param, NULL, NULL);
    return TRUE;
}

BOOL ScriptCommand_Proc_Nop(VM *vm, FieldScriptEnv *env) {
    FieldScriptEnv_GetScriptWork(env);
    FieldScriptEnv_GetGameSystem(env);
    return TRUE;
}

BOOL ScriptCommand_Proc_NetConnectWiFiBattle(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work;
    GameSystem *gsys;
    u16 battleType;
    u16 mode;
    u32 type;
    u32 option;
    EventWifiBattleMatchArgs args;
    GameEvent *event;

    work = FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    battleType = ScriptReadAny(vm, env);
    mode = ScriptReadAny(vm, env);
    switch (battleType) {
    case WIFI_BATTLE_TYPE_SINGLE:
        type = WIFIBATTLEMATCH_TYPE_SINGLE;
        break;
    case WIFI_BATTLE_TYPE_DOUBLE:
        type = WIFIBATTLEMATCH_TYPE_DOUBLE;
        break;
    case WIFI_BATTLE_TYPE_TRIPLE:
        type = WIFIBATTLEMATCH_TYPE_TRIPLE;
        break;
    case WIFI_BATTLE_TYPE_ROTATION:
        type = WIFIBATTLEMATCH_TYPE_ROTATION;
        break;
    case WIFI_BATTLE_TYPE_TRIPLE_2:
        type = WIFIBATTLEMATCH_TYPE_TRIPLE_2;
        break;
    }
    switch (mode) {
    case WIFIBATTLEMATCH_TEAM_PARTY:
        option = WIFIBATTLEMATCH_TEAM_PARTY;
        break;
    case WIFIBATTLEMATCH_TEAM_BATTLE_BOX:
        option = WIFIBATTLEMATCH_TEAM_BATTLE_BOX;
        break;
    }
    args.field = GSYS_GetField(gsys);
    args.startFrom = 1;
    args.teamSource = option;
    args.battleType = type;
    event = GameEvent_CreateOverlayDelegate(gsys, OVERLAY_ID(2), EventWifiBattleMatch_CreateFromArgs, &args);
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

BOOL ScriptCommand_Proc_NetConnectBattleVideo(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work;
    GameSystem *gsys;
    u16 mode;
    EventBattleVideoArgs args;
    GameEvent *event;

    work = FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    mode = ScriptReadAny(vm, env);
    if (mode == BATTLE_VIDEO_MODE_GLOBAL_BATTLE_VIDEO) {
        mode = BATTLE_RECORDER_MODE_GLOBAL_BATTLE_VIDEO;
    } else {
        mode = BATTLE_RECORDER_MODE_GLOBAL_MUSICAL;
    }
    args.field = GSYS_GetField(gsys);
    args.mode = mode;
    event = GameEvent_CreateOverlayDelegate(gsys, OVERLAY_ID(3), EventBattleVideo_CreateFromArgs, &args);
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

BOOL ScriptCommand_Proc_GimmickSetNimbasaGym(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    u16 value;

    gsys = FieldScriptEnv_GetGameSystem(env);
    value = ScriptReadAny(vm, env);
    GFL_OvlLoad(OVERLAY_ID(90));
    GimmickState_SetNimbasaGym(gsys, value);
    GFL_OvlUnload(OVERLAY_ID(90));
    return FALSE;
}

BOOL ScriptCommand_Proc_GimmickResetOpelucid(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;

    gsys = FieldScriptEnv_GetGameSystem(env);
    GFL_OvlLoad(OVERLAY_ID(90));
    GimmickState_ResetOpelucid(gsys);
    GFL_OvlUnload(OVERLAY_ID(90));
    return FALSE;
}

BOOL ScriptCommand_Proc_GimmickSetNimbasaFlags(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    u16 *first;
    u16 *second;

    gsys = FieldScriptEnv_GetGameSystem(env);
    first = ScriptReadVar(vm, env);
    second = ScriptReadVar(vm, env);
    GFL_OvlLoad(OVERLAY_ID(90));
    GimmickState_SetNimbasaFlags(gsys, *first, *second);
    GFL_OvlUnload(OVERLAY_ID(90));
    return FALSE;
}
