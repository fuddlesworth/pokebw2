// The Union Room's steps on the field for this machine (its situ, UnionSelf): what it asks, answers and joins. Every
// step is a row of begin, run and end functions. The file's name is from its heap allocations; the actors of the
// players heard are union_actor.c's. Names are not swan's
#include "communication/union/union_oneself.h"
#include "types.h"
#include "app/easy_chat/easy_chat_select.h"
#include "app/party_list/party_list.h"
#include "app/trainer_card/trainer_card_system.h"
#include "communication/communication_comm_entry_menu.h"
#include "communication/communication_comm_player.h"
#include "communication/pokemon_trade/pokemon_trade.h"
#include "communication/union/union_actor.h"
#include "communication/union/union_colosseum.h"
#include "communication/union/union_comm.h"
#include "communication/union/union_effect.h"
#include "communication/union/union_main.h"
#include "communication/union/union_message.h"
#include "constants/regulations.h"
#include "constants/sound.h"
#include "constants/version.h"
#include "constants/zones.h"
#include "demo/evolution/evolution_demo.h"
#include "field/actor/actor.h"
#include "field/map/map.h"
#include "field/map/map_controller.h"
#include "field/player/player.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_system.h"
#include "nitro/math.h"
#include "nitro/os.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_regulation.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/net/net_game_comm.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_word_set.h"

// The keys that end a message: A, B and the Control Pad
#define UNION_PAD_ANY (PAD_BUTTON_A | PAD_BUTTON_B | PAD_PLUS_KEY_MASK)

// What overlay 34 allocates for the commands it starts, for the draw and the battle
typedef struct {
    u32 unk00;
    GameData *gameData;
} UnionDrawParam;

typedef struct {
    u32 unk00;
    GameData *gameData;
    PokemonParty *party;
    SaveControl *save;
    GameRecords *records;
    u32 spinTradeStarted;
} UnionBattleParam;

// A step of the machine
typedef struct {
    UnionSituFunction begin;
    UnionSituFunction run;
    UnionSituFunction end;
} UnionSituStep;

static void UnionOneself_CheckParentEntry(UnionSystem *unisys, UnionBeaconEntry *entry);
static BOOL UnionOneself_SetNextStep(UnionSystem *unisys, u32 step);
static BOOL UnionOneself_SetNextStepIfRunning(UnionSystem *unisys, u32 step);
static u32 UnionOneself_GetRegulationFile(u32 activity);
static BOOL UnionOneself_HasWonderLauncher(u32 activity);
static BOOL UnionOneself_IsBattleActivity(u32 activity);
static PokemonParty *UnionOneself_CreateBoxParty(UnionSystem *unisys);
static void UnionOneself_FreeBoxParty(PokemonParty *party);
static void UnionOneself_SetRegulation(UnionSystem *unisys, u32 activity);
static u32 UnionOneself_CheckPartyRegulation(UnionSystem *unisys, u32 *result);
static u32 UnionOneself_CheckBoxRegulation(UnionSystem *unisys, u32 *result);
static BOOL UnionOneself_CheckRegulation(UnionSystem *unisys, u32 activity, u32 *partyResult, u32 *boxResult);
static BOOL UnionOneself_CheckNetError(UnionSystem *unisys);
static BOOL UnionOneself_CheckNetErrorEnd(UnionSystem *unisys);
static BOOL UnionOneself_StepIdleBegin(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepIdleRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepNetErrorRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepNone(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepWaitCounter(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepGreeting(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepAskBegin(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepAskRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepAskEnd(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepAskedBegin(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepAskedRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepAskedEnd(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepParentBegin(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepParentRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepParentEnd(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepOfferRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepOfferBegin(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepOfferParty(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepOfferPartyEnd(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepRuleSelectRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepAnswerRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepAnswerMember(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static u32 UnionOneself_GetCardVersion(UnionSystem *unisys, BOOL remote);
static BOOL UnionOneself_StepCardRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepTradeRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepRecruitRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepLeaveRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepJoinRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepColosseumChildRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepColosseumParentRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepColosseumRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static void UnionOneself_AddColosseumMember(void *work, const PlayerInfo *info, const u8 *mac);
static void UnionOneself_RemoveColosseumMember(void *work, const PlayerInfo *info, const u8 *mac);
static BOOL UnionOneself_StepColosseumSendRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepIdleColosseumBegin(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepIdleColosseumRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepColosseumSeatRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepColosseumLeaveRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepPartySelectRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepPartyWaitRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepPartySendRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepBattleListRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepQuitRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepColosseumEndRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);
static BOOL UnionOneself_StepColosseumCardRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq);

// clang-format off
static const UnionSituStep sUnionSituSteps[] = {
    { UnionOneself_StepIdleBegin, UnionOneself_StepIdleRun, NULL }, // UNION_STEP_IDLE
    { NULL, UnionOneself_StepNetErrorRun, NULL }, // UNION_STEP_RESET
    { NULL, UnionOneself_StepNone, NULL }, // UNION_STEP_NONE
    { NULL, UnionOneself_StepWaitCounter, NULL }, // UNION_STEP_COUNTER
    { NULL, UnionOneself_StepGreeting, NULL }, // UNION_STEP_GREETING
    { UnionOneself_StepAskBegin, UnionOneself_StepAskRun, UnionOneself_StepAskEnd }, // UNION_STEP_ASK
    { UnionOneself_StepAskedBegin, UnionOneself_StepAskedRun, UnionOneself_StepAskedEnd }, // UNION_STEP_ASKED
    { UnionOneself_StepParentBegin, UnionOneself_StepParentRun, UnionOneself_StepParentEnd }, // UNION_STEP_PARENT
    { NULL, UnionOneself_StepOfferRun, NULL }, // UNION_STEP_OFFER
    { UnionOneself_StepOfferBegin, UnionOneself_StepOfferParty, UnionOneself_StepOfferPartyEnd }, // UNION_STEP_OFFER_PARTY
    { NULL, UnionOneself_StepRuleSelectRun, NULL }, // UNION_STEP_RULE_SELECT
    { NULL, UnionOneself_StepAnswerRun, NULL }, // UNION_STEP_ANSWER
    { NULL, UnionOneself_StepAnswerMember, NULL }, // UNION_STEP_ANSWER_MEMBER
    { NULL, UnionOneself_StepCardRun, NULL }, // UNION_STEP_CARD
    { NULL, UnionOneself_StepJoinRun, NULL }, // UNION_STEP_JOIN_DRAW
    { NULL, UnionOneself_StepColosseumChildRun, NULL }, // UNION_STEP_JOIN_SINGLE
    { NULL, UnionOneself_StepColosseumChildRun, NULL }, // UNION_STEP_JOIN_SINGLE_NO_LAUNCHER
    { NULL, UnionOneself_StepColosseumChildRun, NULL }, // UNION_STEP_JOIN_SINGLE_FLAT
    { NULL, UnionOneself_StepColosseumChildRun, NULL }, // UNION_STEP_JOIN_SINGLE_FLAT_NO_LAUNCHER
    { NULL, UnionOneself_StepColosseumChildRun, NULL }, // UNION_STEP_JOIN_DOUBLE
    { NULL, UnionOneself_StepColosseumChildRun, NULL }, // UNION_STEP_JOIN_DOUBLE_NO_LAUNCHER
    { NULL, UnionOneself_StepColosseumChildRun, NULL }, // UNION_STEP_JOIN_DOUBLE_FLAT
    { NULL, UnionOneself_StepColosseumChildRun, NULL }, // UNION_STEP_JOIN_DOUBLE_FLAT_NO_LAUNCHER
    { NULL, UnionOneself_StepColosseumChildRun, NULL }, // UNION_STEP_JOIN_TRIPLE
    { NULL, UnionOneself_StepColosseumChildRun, NULL }, // UNION_STEP_JOIN_TRIPLE_NO_LAUNCHER
    { NULL, UnionOneself_StepColosseumChildRun, NULL }, // UNION_STEP_JOIN_TRIPLE_FLAT
    { NULL, UnionOneself_StepColosseumChildRun, NULL }, // UNION_STEP_JOIN_TRIPLE_FLAT_NO_LAUNCHER
    { NULL, UnionOneself_StepColosseumChildRun, NULL }, // UNION_STEP_JOIN_ROTATION
    { NULL, UnionOneself_StepColosseumChildRun, NULL }, // UNION_STEP_JOIN_ROTATION_NO_LAUNCHER
    { NULL, UnionOneself_StepColosseumChildRun, NULL }, // UNION_STEP_JOIN_ROTATION_FLAT
    { NULL, UnionOneself_StepColosseumChildRun, NULL }, // UNION_STEP_JOIN_ROTATION_FLAT_NO_LAUNCHER
    { NULL, UnionOneself_StepColosseumParentRun, NULL }, // UNION_STEP_JOIN_MULTI
    { NULL, UnionOneself_StepColosseumParentRun, NULL }, // UNION_STEP_JOIN_MULTI_NO_LAUNCHER
    { NULL, UnionOneself_StepColosseumParentRun, NULL }, // UNION_STEP_JOIN_MULTI_FLAT
    { NULL, UnionOneself_StepColosseumParentRun, NULL }, // UNION_STEP_JOIN_MULTI_FLAT_NO_LAUNCHER
    { NULL, UnionOneself_StepTradeRun, NULL }, // UNION_STEP_TRADE
    { NULL, UnionOneself_StepJoinRun, NULL }, // UNION_STEP_JOIN_SPIN_TRADE
    { NULL, UnionOneself_StepLeaveRun, NULL }, // UNION_STEP_LEAVE_2
    { NULL, UnionOneself_StepRecruitRun, NULL }, // UNION_STEP_RECRUIT
    { NULL, UnionOneself_StepLeaveRun, NULL }, // UNION_STEP_LEAVE
    { NULL, UnionOneself_StepColosseumRun, NULL }, // UNION_STEP_COLOSSEUM
    { NULL, UnionOneself_StepColosseumSendRun, NULL }, // UNION_STEP_COLOSSEUM_SEND
    { UnionOneself_StepIdleColosseumBegin, UnionOneself_StepIdleColosseumRun, NULL }, // UNION_STEP_COLOSSEUM_IDLE
    { NULL, UnionOneself_StepColosseumSeatRun, NULL }, // UNION_STEP_COLOSSEUM_SIT
    { NULL, UnionOneself_StepColosseumLeaveRun, NULL }, // UNION_STEP_COLOSSEUM_STAND
    { NULL, UnionOneself_StepPartySelectRun, NULL }, // UNION_STEP_PARTY_SELECT
    { NULL, UnionOneself_StepPartyWaitRun, NULL }, // UNION_STEP_PARTY_WAIT
    { NULL, UnionOneself_StepPartySendRun, NULL }, // UNION_STEP_PARTY_SEND
    { NULL, UnionOneself_StepBattleListRun, NULL }, // UNION_STEP_BATTLE_LIST
    { NULL, UnionOneself_StepQuitRun, NULL }, // UNION_STEP_QUIT
    { NULL, UnionOneself_StepColosseumEndRun, NULL }, // UNION_STEP_COLOSSEUM_END
    { NULL, UnionOneself_StepColosseumCardRun, NULL }, // UNION_STEP_COLOSSEUM_CARD
    { NULL, NULL, NULL }, // UNION_STEP_END
};

// clang-format on

void UnionOneself_CheckEntries(UnionSystem *unisys) {
    int i;
    UnionBeaconEntry *entry = unisys->found;

    for (i = 0; i < UNION_BEACON_ENTRY_MAX; i++, entry++) {
        if (entry->beacon.valid == 1 && entry->status != 0) {
            UnionOneself_CheckParentEntry(unisys, entry);
            entry->status = 0;
        }
    }
}

static void UnionOneself_CheckParentEntry(UnionSystem *unisys, UnionBeaconEntry *entry) {
    UnionSelf *situ = &unisys->situ;
    u8 ownMac[6];

    UnionChat_AppendLine(unisys, entry, NULL, 0);
    if (situ->step == 0 && situ->nextStep == 0 && entry->beacon.step == UNION_STEP_ASK && entry->timeout != 0) {
        OS_GetMacAddress(ownMac);
        if (GFL_STD_MemCmp(entry, ownMac, 6) == 0 &&
            UnionOneself_SetNextStepIfRunning(unisys, UNION_STEP_ASKED) == TRUE) {
            UnionComm_SetSelf(unisys, UNION_SELF_ANSWER, (u32)entry);
            UnionComm_SetSelf(unisys, UNION_SELF_TARGET, (u32)entry);
        }
    }
}

GameEvent *UnionOneself_CreateCommandEvent(GameSystem *gsys, Field *field) {
    UnionSystem *unisys = GameCommSystem_GetWork(GSYS_GetGameCommSystem(gsys));
    GameEvent *event = NULL;
    UnionSubproc *subproc;

    subproc = &unisys->subproc;
    if (subproc->id != UNION_SUBPROC_ID_NULL && subproc->active == FALSE) {
        event = UnionCommand_CreateEvent(gsys, field, unisys);
    }
    return event;
}

GameEvent *UnionOneself_ReturnFalse(GameSystem *gsys, Field *field) {
    return NULL;
}

u8 UnionOneself_RunStep(UnionSystem *unisys, Field *field) {
    UnionSelf *situ = &unisys->situ;
    UnionSituFunction func;
    BOOL done = TRUE;

    switch (situ->phase) {
    case UNION_PHASE_BEGIN:
        func = sUnionSituSteps[situ->step].begin;
        break;
    case UNION_PHASE_RUN:
        func = sUnionSituSteps[situ->step].run;
        break;
    case UNION_PHASE_END:
        func = sUnionSituSteps[situ->step].end;
        break;
    }
    if (func != NULL) {
        done = func(unisys, situ, field, &situ->seq);
    }
    if (done == TRUE) {
        situ->seq = 0;
        situ->phase++;
        if (situ->phase > UNION_PHASE_END) {
            situ->phase = UNION_PHASE_BEGIN;
            situ->previousStep = situ->step;
            situ->step = situ->nextStep;
            situ->nextStep = 0;
        }
    }
    return situ->step;
}

static BOOL UnionOneself_SetNextStep(UnionSystem *unisys, u32 step) {
    unisys->situ.nextStep = step;
    return TRUE;
}

static BOOL UnionOneself_SetNextStepIfRunning(UnionSystem *unisys, u32 step) {
    if (unisys->situ.phase == UNION_PHASE_RUN) {
        return UnionOneself_SetNextStep(unisys, step);
    }
    return FALSE;
}

// The regulation of an activity, by its file
static u32 UnionOneself_GetRegulationFile(u32 activity) {
    switch (activity) {
    case UNION_ACTIVITY_SINGLE:
    case UNION_ACTIVITY_SINGLE_NO_LAUNCHER:
        return REGULATION_SINGLE;
    case UNION_ACTIVITY_SINGLE_FLAT:
    case UNION_ACTIVITY_SINGLE_FLAT_NO_LAUNCHER:
        return REGULATION_SINGLE_FLAT;
    case UNION_ACTIVITY_DOUBLE:
    case UNION_ACTIVITY_DOUBLE_NO_LAUNCHER:
        return REGULATION_DOUBLE;
    case UNION_ACTIVITY_DOUBLE_FLAT:
    case UNION_ACTIVITY_DOUBLE_FLAT_NO_LAUNCHER:
        return REGULATION_DOUBLE_FLAT;
    case UNION_ACTIVITY_TRIPLE:
    case UNION_ACTIVITY_TRIPLE_NO_LAUNCHER:
        return REGULATION_TRIPLE;
    case UNION_ACTIVITY_TRIPLE_FLAT:
    case UNION_ACTIVITY_TRIPLE_FLAT_NO_LAUNCHER:
        return REGULATION_TRIPLE_FLAT;
    case UNION_ACTIVITY_ROTATION:
    case UNION_ACTIVITY_ROTATION_NO_LAUNCHER:
        return REGULATION_ROTATION;
    case UNION_ACTIVITY_ROTATION_FLAT:
    case UNION_ACTIVITY_ROTATION_FLAT_NO_LAUNCHER:
        return REGULATION_ROTATION_FLAT;
    case UNION_ACTIVITY_MULTI:
    case UNION_ACTIVITY_MULTI_NO_LAUNCHER:
        return REGULATION_MULTI;
    case UNION_ACTIVITY_MULTI_FLAT:
    case UNION_ACTIVITY_MULTI_FLAT_NO_LAUNCHER:
        return REGULATION_MULTI_FLAT;
    default:
        return REGULATION_SINGLE;
    }
}

static BOOL UnionOneself_HasWonderLauncher(u32 activity) {
    switch (activity) {
    case UNION_ACTIVITY_SINGLE:
    case UNION_ACTIVITY_SINGLE_FLAT:
    case UNION_ACTIVITY_DOUBLE:
    case UNION_ACTIVITY_DOUBLE_FLAT:
    case UNION_ACTIVITY_TRIPLE:
    case UNION_ACTIVITY_TRIPLE_FLAT:
    case UNION_ACTIVITY_ROTATION:
    case UNION_ACTIVITY_ROTATION_FLAT:
    case UNION_ACTIVITY_MULTI:
    case UNION_ACTIVITY_MULTI_FLAT:
        return TRUE;
    default:
        return FALSE;
    }
}

static BOOL UnionOneself_IsBattleActivity(u32 activity) {
    if (activity < UNION_ACTIVITY_SINGLE || activity > UNION_ACTIVITY_MULTI_FLAT_NO_LAUNCHER) {
        return FALSE;
    }
    return TRUE;
}

static PokemonParty *UnionOneself_CreateBoxParty(UnionSystem *unisys) {
    BattleBoxSave *battleBox = getBattleBox(GameData_GetSaveControl(unisys->param->gameData));

    if (BattleBoxSave_HasPkm(battleBox) == FALSE) {
        return NULL;
    }
    return convertBoxedPokemonSetToParty(battleBox, HEAPID_UNION);
}

static void UnionOneself_FreeBoxParty(PokemonParty *party) {
    GFL_ASSERT(party != NULL);
    GFL_HeapFree(party);
}

static void UnionOneself_SetRegulation(UnionSystem *unisys, u32 activity) {
    PokemonRegulation_Load(UnionOneself_GetRegulationFile(activity), unisys->alloc.regulation);
    if (UnionOneself_HasWonderLauncher(activity) == TRUE) {
        Regulation_SetParam(unisys->alloc.regulation, REGULATION_PARAM_LAUNCHER, 1);
    } else {
        Regulation_SetParam(unisys->alloc.regulation, REGULATION_PARAM_LAUNCHER, 0);
    }
}

static u32 UnionOneself_CheckPartyRegulation(UnionSystem *unisys, u32 *result) {
    *result = 0;
    return PokemonRegulation_CheckParty(unisys->alloc.regulation, GameData_GetParty(unisys->param->gameData), result);
}

static u32 UnionOneself_CheckBoxRegulation(UnionSystem *unisys, u32 *result) {
    PokemonParty *party = UnionOneself_CreateBoxParty(unisys);
    u32 ret;

    *result = 0;
    if (party != NULL) {
        ret = PokemonRegulation_CheckParty(unisys->alloc.regulation, party, result);
        UnionOneself_FreeBoxParty(party);
    } else {
        *result = -1;
        ret = 5;
    }
    return ret;
}

static BOOL UnionOneself_CheckRegulation(UnionSystem *unisys, u32 activity, u32 *partyResult, u32 *boxResult) {
    u32 partyRet;
    u32 boxRet;

    *partyResult = 0;
    *boxResult = 0;
    if (!UnionOneself_IsBattleActivity(activity)) {
        return TRUE;
    }
    UnionOneself_SetRegulation(unisys, activity);
    partyRet = UnionOneself_CheckPartyRegulation(unisys, partyResult);
    boxRet = UnionOneself_CheckBoxRegulation(unisys, boxResult);
    if (partyRet == 0 || boxRet == 0) {
        return TRUE;
    }
    return FALSE;
}

void UnionOneself_SetUpdateDisabled(UnionSystem *unisys, Field *field, u8 disable) {
    unisys->updateDisabled = disable;
    FieldMapControlGrid_SetUpdateDisable(field, disable);
}

static BOOL UnionOneself_CheckNetError(UnionSystem *unisys) {
    if (GFL_NetErrorCheck()) {
        UnionOneself_SetNextStep(unisys, UNION_STEP_RESET);
        return TRUE;
    }
    return FALSE;
}

static BOOL UnionOneself_CheckNetErrorEnd(UnionSystem *unisys) {
    if (UnionOneself_CheckNetError(unisys) == TRUE) {
        UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM_END);
        return TRUE;
    }
    return FALSE;
}

static BOOL UnionOneself_StepIdleBegin(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    UnionGroup_Init(unisys, &situ->mycomm);
    UnionComm_SetSelf(unisys, UNION_SELF_ACTIVITY, 0);
    UnionMessage_FreeAll(unisys);
    UnionOneself_SetUpdateDisabled(unisys, field, FALSE);
    unisys->greetingRequested = 0;
    return TRUE;
}

static BOOL UnionOneself_StepIdleRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    FieldPlayer *player = Field_GetPlayer(field);
    MMSystem *actorSystem = Field_GetActorSystem(field);
    s16 x, y, z;

    if (UnionOneself_CheckNetError(unisys) == TRUE) {
        return TRUE;
    }
    if (UnionComm_IsLinkRequested(unisys) == TRUE) {
        return FALSE;
    }
    if (situ->nextStep != 0) {
        return TRUE;
    }
    if (GFL_NetGetNegotiatedCount() > 1) {
        UnionComm_RequestLink0(unisys);
        return FALSE;
    }
    if (GCTX_HIDGetPressedKeys() & 1) {
        FieldActor *actor;
        u16 id;
        u16 entryIndex;

        FieldPlayer_GetGPositionInFront(player, &x, &y, &z);
        actor = GetFirstActorOnGPosition(actorSystem, x, z, FALSE);
        if (actor == NULL) {
            return FALSE;
        }
        id = GetActorUID(actor);
        if (UnionActor_IsId(id) == FALSE || UnionOneself_CanTalkTo(unisys, id) == FALSE) {
            return FALSE;
        }
        situ->mycomm.targetActorId = id;
        entryIndex = UnionOneself_GetEntryIndex(id);
        UnionComm_SetSelf(unisys, UNION_SELF_TARGET, (u32)&unisys->found[entryIndex]);
        if (UnionOneself_IsMemberId(id) == UNION_ACTOR_PARENT) {
            if (unisys->found[entryIndex].beacon.activity == 0) {
                UnionComm_SetSelf(unisys, UNION_SELF_ASKED, (u32)&unisys->found[entryIndex]);
                UnionOneself_SetNextStep(unisys, UNION_STEP_ASK);
            } else {
                UnionOneself_SetNextStep(unisys, UNION_STEP_ANSWER);
            }
        } else {
            UnionOneself_SetNextStep(unisys, UNION_STEP_ANSWER_MEMBER);
        }
        UnionOneself_SetUpdateDisabled(unisys, field, TRUE);
        return TRUE;
    }
    if (unisys->greetingRequested == 1) {
        UnionOneself_SetNextStep(unisys, UNION_STEP_GREETING);
        return TRUE;
    }
    if (UnionEffect_IsPlayerOnSpot(field) == TRUE) {
        if (unisys->counterArmed == 1) {
            UnionOneself_SetUpdateDisabled(unisys, field, TRUE);
            UnionOneself_SetNextStep(unisys, UNION_STEP_COUNTER);
        }
    } else {
        unisys->counterArmed = 1;
    }
    return FALSE;
}

// The net error step's restart of the link, UnionSelf.seq: stop the field, let the message finish, then take the
// link down and up again
enum {
    UNION_ONESELF_NET_ERROR_SEQUENCE_STOP_FIELD,
    UNION_ONESELF_NET_ERROR_SEQUENCE_WAIT_MESSAGE,
    UNION_ONESELF_NET_ERROR_SEQUENCE_RESET_LINK1,
    UNION_ONESELF_NET_ERROR_SEQUENCE_WAIT_LINK1,
    UNION_ONESELF_NET_ERROR_SEQUENCE_RESET_LINK2,
    UNION_ONESELF_NET_ERROR_SEQUENCE_WAIT_LINK2,
};

static BOOL UnionOneself_StepNetErrorRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    switch (*seq) {
    case UNION_ONESELF_NET_ERROR_SEQUENCE_STOP_FIELD:
        UnionOneself_SetUpdateDisabled(unisys, field, TRUE);
        (*seq)++;
        break;
    case UNION_ONESELF_NET_ERROR_SEQUENCE_WAIT_MESSAGE:
        if (UnionMessage_IsPrintDone(unisys) == TRUE) {
            UnionMessage_FreeAll(unisys);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_NET_ERROR_SEQUENCE_RESET_LINK1:
        if (GFL_NetErrorCheck()) {
            GSYS_SetNetErrorPending(unisys->param->gsys, 1);
            return FALSE;
        }
        UnionComm_RequestLink1(unisys);
        (*seq)++;
        break;
    case UNION_ONESELF_NET_ERROR_SEQUENCE_WAIT_LINK1:
        if (!UnionComm_IsLinkRequested(unisys)) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_NET_ERROR_SEQUENCE_RESET_LINK2:
        UnionComm_FreeResources(unisys);
        UnionGroup_Init(unisys, &situ->mycomm);
        UnionComm_RequestLink2(unisys);
        (*seq)++;
        break;
    case UNION_ONESELF_NET_ERROR_SEQUENCE_WAIT_LINK2:
        if (!UnionComm_IsLinkRequested(unisys)) {
            (*seq)++;
        }
        break;
    default:
        UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
        return TRUE;
    }
    return FALSE;
}

static BOOL UnionOneself_StepNone(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    return TRUE;
}

static BOOL UnionOneself_StepWaitCounter(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    if (*seq == 0) {
        unisys->atCounter = 1;
        (*seq)++;
    }
    return FALSE;
}

// The greeting step's look select, UnionSelf.seq: open the player select, wait for it to close and put the look on
enum {
    UNION_ONESELF_GREETING_SEQUENCE_START_SELECT,
    UNION_ONESELF_GREETING_SEQUENCE_WAIT_SELECT,
    UNION_ONESELF_GREETING_SEQUENCE_SET_LOOK,
};

static BOOL UnionOneself_StepGreeting(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    EasyChatSelectParam *param;
    EasyChatData *result;

    switch (*seq) {
    case UNION_ONESELF_GREETING_SEQUENCE_START_SELECT:
        if (unisys->greetingRequested == 0) {
            return TRUE;
        }
        unisys->greetingRequested = 0;
        GFL_SoundSEPlay(SEQ_SE_SELECT4);
        param = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(EasyChatSelectParam), TRUE, "union_oneself.c", 1050);
        param->save = GameData_GetSaveControl(unisys->param->gameData);
        unisys->commandArg = param;
        UnionCommand_Set(unisys, 29, param);
        (*seq)++;
        break;
    case UNION_ONESELF_GREETING_SEQUENCE_WAIT_SELECT:
        if (!UnionCommand_IsActive(unisys)) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_GREETING_SEQUENCE_SET_LOOK:
        param = unisys->commandArg;
        result = param->result;
        if (param->cancel == 0) {
            UnionComm_SetLook(unisys, (const u16 *)result);
        }
        GFL_HeapFree(unisys->commandArg);
        unisys->commandArg = NULL;
        return TRUE;
    }
    return FALSE;
}

static BOOL UnionOneself_StepAskBegin(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    GFL_SoundSEPlay(SEQ_SE_MESSAGE);
    UnionMessage_CreateAndPrint(unisys, field, 0xe2);
    return TRUE;
}

// Asking another machine to connect, UnionSelf.seq: change the link over, wait for the answer, accept or refuse
// the connection and sync the Join Avenue
enum {
    UNION_ONESELF_ASK_SEQUENCE_CHANGEOVER,
    UNION_ONESELF_ASK_SEQUENCE_WAIT_ANSWER,
    UNION_ONESELF_ASK_SEQUENCE_CHECK_CONNECTION,
    UNION_ONESELF_ASK_SEQUENCE_CHECK_VERSION,
    UNION_ONESELF_ASK_SEQUENCE_WAIT_END,
    UNION_ONESELF_ASK_SEQUENCE_WAIT_LINK,
    UNION_ONESELF_ASK_SEQUENCE_WAIT_DISCONNECT,
    UNION_ONESELF_ASK_SEQUENCE_WAIT_RESET,
    UNION_ONESELF_ASK_SEQUENCE_SEND_JOIN_AVENUE,
    UNION_ONESELF_ASK_SEQUENCE_WAIT_JOIN_AVENUE,
};

static BOOL UnionOneself_StepAskRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    int i;

    if (UnionOneself_CheckNetError(unisys) == TRUE) {
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_ASK_SEQUENCE_CHANGEOVER:
        GFL_NetSetChangeoverMode(1, 1, NULL);
        situ->wait = 0;
        (*seq)++;
        break;
    case UNION_ONESELF_ASK_SEQUENCE_WAIT_ANSWER:
        if (UnionMessage_IsPrintDone(unisys)) {
            if (GFL_NetGetNegotiatedCount() > 1) {
                for (i = 2; i < 5; i++) {
                    if (GFL_NetIsNegotiated((u8)i) == TRUE) {
                        break;
                    }
                }
                if (i < 5 || NetSystem_CountConnected() > 2) {
                    UnionMessage_CreateAndPrint(unisys, field, UnionMessage_GetNoReplyMessage(unisys));
                    UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
                    UnionComm_RequestLink0(unisys);
                    *seq = UNION_ONESELF_ASK_SEQUENCE_WAIT_END;
                } else {
                    GFL_NetSetDisconnectError(TRUE);
                    GFL_NetSetAcceptConnect(NetHandle_GetOwn(), 0);
                    *seq = UNION_ONESELF_ASK_SEQUENCE_CHECK_CONNECTION;
                }
            } else {
                situ->wait++;
                if (situ->wait > 600 || (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B)) {
                    UnionComm_RequestLink0(unisys);
                    UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
                    UnionComm_SetSelf(unisys, UNION_SELF_ASKED, 0);
                    if (situ->wait > 600) {
                        UnionMessage_CreateAndPrint(unisys, field, UnionMessage_GetNoReplyMessage(unisys));
                    } else {
                        UnionMessage_CreateAndPrint(unisys, field, 0xa);
                    }
                    *seq = UNION_ONESELF_ASK_SEQUENCE_WAIT_LINK;
                }
            }
        }
        break;
    case UNION_ONESELF_ASK_SEQUENCE_CHECK_CONNECTION:
        if (situ->mycomm.connectedMac[6] == 1) {
            if (GFL_STD_MemCmp(situ->mycomm.connectedMac, situ->mycomm.asked->mac, 6) != 0) {
                if (UnionMain_SendConnectReply(2) == TRUE) {
                    GFL_NetSetDisconnectError(FALSE);
                    *seq = UNION_ONESELF_ASK_SEQUENCE_WAIT_DISCONNECT;
                }
            } else if (UnionMain_SendConnectReply(1) == TRUE) {
                GFL_SoundSEPlay(SEQ_SE_SYS_101);
                UnionOneself_SetNextStep(unisys, UNION_STEP_PARENT);
                UnionComm_SetSelf(unisys, UNION_SELF_PARENT, (u32)situ->mycomm.asked);
                UnionComm_SetSelf(unisys, UNION_SELF_ASKED, 0);
                *seq = UNION_ONESELF_ASK_SEQUENCE_CHECK_VERSION;
            }
        }
        break;
    case UNION_ONESELF_ASK_SEQUENCE_CHECK_VERSION:
        if (UnionMessage_IsPrintDone(unisys) == TRUE) {
            if (situ->mycomm.parent->beacon.version == VERSION_WHITE2 ||
                situ->mycomm.parent->beacon.version == VERSION_BLACK2) {
                *seq = UNION_ONESELF_ASK_SEQUENCE_SEND_JOIN_AVENUE;
            } else {
                return TRUE;
            }
        }
        break;
    case UNION_ONESELF_ASK_SEQUENCE_WAIT_END:
        if (UnionMessage_IsPrintDone(unisys) == TRUE && (GCTX_HIDGetPressedKeys() & UNION_PAD_ANY)) {
            return TRUE;
        }
        break;
    case UNION_ONESELF_ASK_SEQUENCE_WAIT_LINK:
        if (!UnionComm_IsLinkRequested(unisys)) {
            *seq = UNION_ONESELF_ASK_SEQUENCE_WAIT_END;
        }
        break;
    case UNION_ONESELF_ASK_SEQUENCE_WAIT_DISCONNECT:
        if (NetSystem_CountConnected() <= 1) {
            UnionComm_RequestLink0(unisys);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_ASK_SEQUENCE_WAIT_RESET:
        if (!UnionComm_IsLinkRequested(unisys)) {
            situ->mycomm.connectedMac[6] = 0;
            *seq = UNION_ONESELF_ASK_SEQUENCE_CHANGEOVER;
        }
        break;
    case UNION_ONESELF_ASK_SEQUENCE_SEND_JOIN_AVENUE:
        if (UnionMain_SendJoinAvenue(unisys)) {
            *seq = UNION_ONESELF_ASK_SEQUENCE_WAIT_JOIN_AVENUE;
        }
        break;
    case UNION_ONESELF_ASK_SEQUENCE_WAIT_JOIN_AVENUE:
        if (situ->mycomm.joinAvenueReceived != 0) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL UnionOneself_StepAskEnd(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    UnionComm_SetSelf(unisys, UNION_SELF_ASKED, 0);
    return TRUE;
}

static BOOL UnionOneself_StepAskedBegin(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    GFL_SoundSEPlay(SEQ_SE_SYS_101);
    UnionMessage_CreateAndPrint(unisys, field, 7);
    UnionOneself_SetUpdateDisabled(unisys, field, TRUE);
    return TRUE;
}

// Answering the machine that asks to connect, UnionSelf.seq: change over, send our MAC, then accept or refuse the
// connection and sync the Join Avenue
enum {
    UNION_ONESELF_ASKED_SEQUENCE_CHANGEOVER,
    UNION_ONESELF_ASKED_SEQUENCE_WAIT_CONNECT,
    UNION_ONESELF_ASKED_SEQUENCE_WAIT_END,
    UNION_ONESELF_ASKED_SEQUENCE_SEND_MAC,
    UNION_ONESELF_ASKED_SEQUENCE_CHECK_REPLY,
    UNION_ONESELF_ASKED_SEQUENCE_WAIT_REFUSED,
    UNION_ONESELF_ASKED_SEQUENCE_SEND_JOIN_AVENUE,
    UNION_ONESELF_ASKED_SEQUENCE_WAIT_JOIN_AVENUE,
};

static BOOL UnionOneself_StepAskedRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    if (UnionOneself_CheckNetError(unisys) == TRUE) {
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_ASKED_SEQUENCE_CHANGEOVER:
        GFL_ASSERT(situ->mycomm.answer_pc != NULL);
        GFL_NetSetChangeoverMode(2, 1, situ->mycomm.answer_pc->mac);
        situ->wait = 0;
        *seq = UNION_ONESELF_ASKED_SEQUENCE_WAIT_CONNECT;
        break;
    case UNION_ONESELF_ASKED_SEQUENCE_WAIT_CONNECT:
        if (GFL_NetGetNegotiatedCount() > 1) {
            GFL_NetSetDisconnectError(TRUE);
            *seq = UNION_ONESELF_ASKED_SEQUENCE_SEND_MAC;
        } else {
            situ->wait++;
            if (situ->wait > 600 || (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B)) {
                UnionComm_RequestLink0(unisys);
                UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
                UnionComm_SetSelf(unisys, UNION_SELF_ANSWER, 0);
                if (situ->wait > 600) {
                    UnionMessage_CreateAndPrint(unisys, field, 8);
                } else {
                    UnionMessage_CreateAndPrint(unisys, field, 0xa);
                }
                *seq = UNION_ONESELF_ASKED_SEQUENCE_WAIT_END;
            }
        }
        break;
    case UNION_ONESELF_ASKED_SEQUENCE_WAIT_END:
        if (!UnionComm_IsLinkRequested(unisys) && UnionMessage_IsPrintDone(unisys) == TRUE &&
            (GCTX_HIDGetPressedKeys() & UNION_PAD_ANY)) {
            return TRUE;
        }
        break;
    case UNION_ONESELF_ASKED_SEQUENCE_SEND_MAC:
        if (UnionMain_SendMac() == TRUE) {
            if (situ->mycomm.answer_pc->beacon.version == VERSION_WHITE2 ||
                situ->mycomm.answer_pc->beacon.version == VERSION_BLACK2) {
                *seq = UNION_ONESELF_ASKED_SEQUENCE_SEND_JOIN_AVENUE;
            } else {
                *seq = UNION_ONESELF_ASKED_SEQUENCE_CHECK_REPLY;
            }
        }
        break;
    case UNION_ONESELF_ASKED_SEQUENCE_CHECK_REPLY:
        switch (situ->mycomm.connectReply) {
        case 1:
            UnionComm_SetSelf(unisys, UNION_SELF_PARENT, (u32)situ->mycomm.answer_pc);
            UnionComm_SetSelf(unisys, UNION_SELF_ANSWER, 0);
            UnionOneself_SetNextStep(unisys, UNION_STEP_OFFER_PARTY);
            return TRUE;
        case 2:
            UnionComm_SetSelf(unisys, UNION_SELF_ANSWER, 0);
            UnionMessage_CreateAndPrint(unisys, field, 8);
            UnionComm_RequestLink0(unisys);
            *seq = UNION_ONESELF_ASKED_SEQUENCE_WAIT_REFUSED;
            break;
        }
        break;
    case UNION_ONESELF_ASKED_SEQUENCE_WAIT_REFUSED:
        if (!UnionComm_IsLinkRequested(unisys) && UnionMessage_IsPrintDone(unisys) == TRUE &&
            (GCTX_HIDGetPressedKeys() & UNION_PAD_ANY)) {
            UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
            return TRUE;
        }
        break;
    case UNION_ONESELF_ASKED_SEQUENCE_SEND_JOIN_AVENUE:
        if (UnionMain_SendJoinAvenue(unisys)) {
            *seq = UNION_ONESELF_ASKED_SEQUENCE_WAIT_JOIN_AVENUE;
        }
        break;
    case UNION_ONESELF_ASKED_SEQUENCE_WAIT_JOIN_AVENUE:
        if (situ->mycomm.joinAvenueReceived != 0) {
            *seq = UNION_ONESELF_ASKED_SEQUENCE_CHECK_REPLY;
        }
        break;
    }
    return FALSE;
}

static BOOL UnionOneself_StepAskedEnd(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    UnionComm_SetSelf(unisys, UNION_SELF_ANSWER, 0);
    return TRUE;
}

// The handshake UnionOneself_StepParentBegin and UnionOneself_StepOfferBegin share, UnionSelf.seq: the beacon's
// timing pair, the player info, and the others' answers
enum {
    UNION_ONESELF_GROUP_SYNC_SEQUENCE_START,
    UNION_ONESELF_GROUP_SYNC_SEQUENCE_WAIT_PAIR,
    UNION_ONESELF_GROUP_SYNC_SEQUENCE_SEND_PLAYER_INFO,
    UNION_ONESELF_GROUP_SYNC_SEQUENCE_WAIT_PLAYER_INFO,
};

static BOOL UnionOneself_StepParentBegin(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    if (UnionOneself_CheckNetError(unisys) == TRUE) {
        return TRUE;
    }
    if (situ->previousStep == UNION_STEP_RULE_SELECT) {
        situ->result = 1;
        return TRUE;
    }
    situ->result = 0;
    switch (*seq) {
    case UNION_ONESELF_GROUP_SYNC_SEQUENCE_START:
        UnionGroup_ResetTargets(&situ->mycomm);
        UnionComm_SetSelf(unisys, UNION_SELF_ACTIVITY, 1);
        UnionGroup_AddBeaconMember(&situ->mycomm, situ->mycomm.parent);
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 2, 0x14);
        (*seq)++;
        break;
    case UNION_ONESELF_GROUP_SYNC_SEQUENCE_WAIT_PAIR:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 2, 0x14) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_GROUP_SYNC_SEQUENCE_SEND_PLAYER_INFO:
        if (UnionMain_SendPlayerInfo(unisys) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_GROUP_SYNC_SEQUENCE_WAIT_PLAYER_INFO:
        if (MATH_CountPopulation(situ->mycomm.infoReceivedMask) > 1) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The parent's main menu, UnionSelf.seq: greet the player spoken to, then ask what to do until they pick
enum {
    UNION_ONESELF_PARENT_SEQUENCE_GREET,
    UNION_ONESELF_PARENT_SEQUENCE_WAIT_GREET,
    UNION_ONESELF_PARENT_SEQUENCE_OPEN_MENU,
    UNION_ONESELF_PARENT_SEQUENCE_UPDATE_MENU,
    UNION_ONESELF_PARENT_SEQUENCE_WAIT_REFUSAL,
};

static BOOL UnionOneself_StepParentRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    PokemonParty *party;
    int choice;

    if (UnionOneself_CheckNetError(unisys) == TRUE) {
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_PARENT_SEQUENCE_GREET:
        if (situ->result == 1) {
            situ->result = 0;
        } else if (situ->mycomm.talkCount == 0) {
            UnionMessage_CreateAndPrint(unisys, field,
                                        UnionMessage_GetContactGreetingMessage(situ->mycomm.target->beacon.gender));
            situ->mycomm.talkCount++;
        } else {
            UnionMessage_CreateAndPrint(unisys, field,
                                        UnionMessage_GetWhatToDoMessage(situ->mycomm.target->beacon.gender));
        }
        (*seq)++;
        break;
    case UNION_ONESELF_PARENT_SEQUENCE_WAIT_GREET:
        if (UnionMessage_IsPrintDone(unisys) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_PARENT_SEQUENCE_OPEN_MENU:
        UnionMessage_CreateMainMenu(unisys, field);
        (*seq)++;
        break;
    case UNION_ONESELF_PARENT_SEQUENCE_UPDATE_MENU:
        party = GameData_GetParty(unisys->param->gameData);
        choice = UnionMessage_UpdateMainMenu(unisys, field);
        if (choice == -1) {
            break;
        }
        UnionMessage_FreeMainMenu(unisys);
        if (choice == -2 || choice == 0) {
            UnionMessage_CreateAndPrint(unisys, field,
                                        UnionMessage_GetJustAskMessage(situ->mycomm.target->beacon.gender));
            situ->mycomm.chosenActivity = 0;
            UnionOneself_SetNextStep(unisys, UNION_STEP_OFFER);
            return TRUE;
        }
        if (choice == UNION_ACTIVITY_TRADE) {
            GSYS_GetGameData(unisys->param->gsys);
            if (howManyPartyPokesAreNotEggs(party) < 2) {
                UnionMessage_CreateAndPrint(
                    unisys, field, UnionMessage_GetOnePokemonCannotTradeMessage(situ->mycomm.target->beacon.gender));
                *seq = UNION_ONESELF_PARENT_SEQUENCE_WAIT_REFUSAL;
                break;
            }
        } else if (choice == UNION_ACTIVITY_SPIN_TRADE) {
            if (countSanityEggsInParty(party) > 0) {
                UnionMessage_CreateAndPrint(unisys, field, UnionMessage_GetEggCannotTradeMessage(unisys));
                *seq = UNION_ONESELF_PARENT_SEQUENCE_WAIT_REFUSAL;
                break;
            } else if (countAllEggsInParty(party) == 0) {
                UnionMessage_CreateAndPrint(unisys, field,
                                            UnionMessage_GetNeedEggMessage(situ->mycomm.target->beacon.gender));
                *seq = UNION_ONESELF_PARENT_SEQUENCE_WAIT_REFUSAL;
                break;
            }
        }
        if (choice == UNION_ACTIVITY_NONE) {
            UnionOneself_SetNextStep(unisys, UNION_STEP_RULE_SELECT);
            return TRUE;
        }
        situ->mycomm.chosenActivity = choice;
        UnionOneself_SetNextStep(unisys, UNION_STEP_OFFER);
        return TRUE;
    case UNION_ONESELF_PARENT_SEQUENCE_WAIT_REFUSAL:
        if (UnionMessage_IsPrintDone(unisys) == TRUE) {
            *seq = UNION_ONESELF_PARENT_SEQUENCE_GREET;
        }
        break;
    }
    return FALSE;
}

static BOOL UnionOneself_StepParentEnd(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    UnionMessage_FreeMainMenu(unisys);
    return TRUE;
}

// Offering the chosen activity, UnionSelf.seq: send it and wait for the other machine's answer
enum {
    UNION_ONESELF_OFFER_SEQUENCE_SEND_ACTIVITY,
    UNION_ONESELF_OFFER_SEQUENCE_WAIT_REPLY,
    UNION_ONESELF_OFFER_SEQUENCE_WAIT_END,
};

static BOOL UnionOneself_StepOfferRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    if (UnionOneself_CheckNetError(unisys) == TRUE) {
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_OFFER_SEQUENCE_SEND_ACTIVITY:
        if (UnionMain_SendActivity(situ->mycomm.chosenActivity) == TRUE) {
            if (situ->mycomm.chosenActivity == 0) {
                UnionOneself_SetNextStep(unisys, UNION_STEP_LEAVE);
                return TRUE;
            }
            UnionMessage_CreateAndPrint(
                unisys, field,
                UnionMessage_GetShowCardMessage(situ->mycomm.chosenActivity, situ->mycomm.target->beacon.gender));
            (*seq)++;
        }
        break;
    case UNION_ONESELF_OFFER_SEQUENCE_WAIT_REPLY:
        if (UnionMessage_IsPrintDone(unisys)) {
            if (situ->mycomm.activityReply == 1) {
                UnionOneself_SetNextStep(unisys, UNION_STEP_FOR_ACTIVITY(situ->mycomm.chosenActivity));
                (*seq)++;
            } else if (situ->mycomm.activityReply == 0) {
                UnionOneself_SetNextStep(unisys, UNION_STEP_LEAVE);
                UnionMessage_CreateAndPrint(unisys, field,
                                            UnionMessage_GetCardMissingMessage(situ->mycomm.chosenActivity,
                                                                               situ->mycomm.target->beacon.gender));
                return TRUE;
            }
        }
        break;
    case UNION_ONESELF_OFFER_SEQUENCE_WAIT_END:
        if (UnionMessage_IsPrintDone(unisys) == TRUE) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL UnionOneself_StepOfferBegin(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    if (UnionOneself_CheckNetError(unisys) == TRUE) {
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_GROUP_SYNC_SEQUENCE_START:
        UnionGroup_ResetTargets(&situ->mycomm);
        UnionComm_SetSelf(unisys, UNION_SELF_ACTIVITY, 1);
        UnionGroup_AddBeaconMember(&situ->mycomm, situ->mycomm.parent);
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 2, 0x14);
        (*seq)++;
        break;
    case UNION_ONESELF_GROUP_SYNC_SEQUENCE_WAIT_PAIR:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 2, 0x14) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_GROUP_SYNC_SEQUENCE_SEND_PLAYER_INFO:
        if (UnionMain_SendPlayerInfo(unisys) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_GROUP_SYNC_SEQUENCE_WAIT_PLAYER_INFO:
        if (MATH_CountPopulation(situ->mycomm.infoReceivedMask) > 1) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The party's answer to the activity offered, UnionSelf.seq: show the offer, its rules and the two rules windows,
// ask yes/no and send the answer
enum {
    UNION_ONESELF_OFFER_PARTY_SEQUENCE_PRINT_INTRO,
    UNION_ONESELF_OFFER_PARTY_SEQUENCE_SHOW_OFFER,
    UNION_ONESELF_OFFER_PARTY_SEQUENCE_WAIT_RULES,
    UNION_ONESELF_OFFER_PARTY_SEQUENCE_ASK_ACCEPT,
    UNION_ONESELF_OFFER_PARTY_SEQUENCE_CHECK_ACCEPT,
    UNION_ONESELF_OFFER_PARTY_SEQUENCE_SEND_REPLY,
    UNION_ONESELF_OFFER_PARTY_SEQUENCE_SHOW_PARTY_RULES,
    UNION_ONESELF_OFFER_PARTY_SEQUENCE_WAIT_PARTY_RULES,
    UNION_ONESELF_OFFER_PARTY_SEQUENCE_SHOW_BOX_RULES,
    UNION_ONESELF_OFFER_PARTY_SEQUENCE_WAIT_BOX_RULES,
    UNION_ONESELF_OFFER_PARTY_SEQUENCE_PRINT_RESULT,
    UNION_ONESELF_OFFER_PARTY_SEQUENCE_DONE,
};

static BOOL UnionOneself_StepOfferParty(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    BOOL yes;
    PokemonParty *party;

    if (UnionOneself_CheckNetError(unisys) == TRUE) {
        return TRUE;
    }
    if (!UnionMessage_IsPrintDone(unisys)) {
        return FALSE;
    }
    switch (*seq) {
    case UNION_ONESELF_OFFER_PARTY_SEQUENCE_PRINT_INTRO:
        UnionMessage_CreateAndPrint(unisys, field, 9);
        (*seq)++;
        break;
    case UNION_ONESELF_OFFER_PARTY_SEQUENCE_SHOW_OFFER:
        if (situ->mycomm.chosenActivity == 0xff) {
            break;
        }
        if (situ->mycomm.chosenActivity == 0) {
            UnionMessage_CreateAndPrint(unisys, field, UnionMessage_GetBusyMessage(situ->mycomm.target->beacon.gender));
            UnionOneself_SetNextStep(unisys, UNION_STEP_LEAVE);
            return TRUE;
        }
        if (situ->mycomm.chosenActivity < UNION_ACTIVITY_NONE) {
            UnionMessage_CreateAndPrint(unisys, field, UnionMessage_GetOfferMessage(situ->mycomm.chosenActivity));
            if (UnionOneself_IsBattleActivity(situ->mycomm.chosenActivity) == TRUE) {
                UnionOneself_SetRegulation(unisys, situ->mycomm.chosenActivity);
                UnionMessage_CreateRulesWindow(unisys, field, 0,
                                               UnionOneself_HasWonderLauncher(situ->mycomm.chosenActivity), 0);
                *seq = UNION_ONESELF_OFFER_PARTY_SEQUENCE_WAIT_RULES;
            } else {
                *seq = UNION_ONESELF_OFFER_PARTY_SEQUENCE_ASK_ACCEPT;
            }
        } else if (UnionMain_SendActivityReply(0) == TRUE) {
            UnionMessage_CreateAndPrint(unisys, field, 0x13d);
            UnionOneself_SetNextStep(unisys, UNION_STEP_LEAVE);
            return TRUE;
        }
        break;
    case UNION_ONESELF_OFFER_PARTY_SEQUENCE_WAIT_RULES:
        if (UnionMessage_IsRulesPrinted(unisys, field) == TRUE) {
            *seq = UNION_ONESELF_OFFER_PARTY_SEQUENCE_ASK_ACCEPT;
        }
        break;
    case UNION_ONESELF_OFFER_PARTY_SEQUENCE_ASK_ACCEPT:
        UnionMessage_FreeRulesWindow(unisys);
        UnionMessage_CreateYesNumber(unisys, field);
        (*seq)++;
        break;
    case UNION_ONESELF_OFFER_PARTY_SEQUENCE_CHECK_ACCEPT:
        situ->result = 0;
        if (UnionMessage_UpdateYesNumber(unisys, &yes) == TRUE) {
            party = GameData_GetParty(unisys->param->gameData);
            UnionMessage_FreeYesNumber(unisys);
            if (yes == 1) {
                if (!UnionOneself_CheckRegulation(unisys, situ->mycomm.chosenActivity, &situ->partyCheck,
                                                  &situ->boxCheck)) {
                    UnionMessage_CreateAndPrint(unisys, field, 0x13e);
                    yes = 0;
                } else if (situ->mycomm.chosenActivity == UNION_ACTIVITY_TRADE && yes == 1) {
                    GSYS_GetGameData(unisys->param->gsys);
                    if (howManyPartyPokesAreNotEggs(party) < 2) {
                        yes = 0;
                        situ->result = 1;
                    }
                } else if (situ->mycomm.chosenActivity == UNION_ACTIVITY_SPIN_TRADE && yes == 1) {
                    if (countSanityEggsInParty(party) > 0) {
                        yes = 0;
                        situ->result = 3;
                    } else if (countAllEggsInParty(party) == 0) {
                        yes = 0;
                        situ->result = 2;
                    }
                }
            } else {
                situ->partyCheck = 0;
                situ->boxCheck = 0;
            }
            situ->mycomm.activityReply = yes;
            (*seq)++;
        }
        break;
    case UNION_ONESELF_OFFER_PARTY_SEQUENCE_SEND_REPLY:
        if (UnionMain_SendActivityReply(situ->mycomm.activityReply) == TRUE) {
            if (situ->partyCheck != 0 && situ->boxCheck != 0) {
                *seq = UNION_ONESELF_OFFER_PARTY_SEQUENCE_SHOW_PARTY_RULES;
            } else {
                *seq = UNION_ONESELF_OFFER_PARTY_SEQUENCE_PRINT_RESULT;
            }
        }
        break;
    case UNION_ONESELF_OFFER_PARTY_SEQUENCE_SHOW_PARTY_RULES:
        UnionMessage_CreateRulesWindow(unisys, field, situ->partyCheck,
                                       UnionOneself_HasWonderLauncher(situ->mycomm.chosenActivity), 1);
        (*seq)++;
        break;
    case UNION_ONESELF_OFFER_PARTY_SEQUENCE_WAIT_PARTY_RULES:
        if (UnionMessage_IsRulesPrinted(unisys, field) == TRUE &&
            (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            UnionMessage_FreeRulesWindow(unisys);
            if (situ->boxCheck == -1) {
                *seq = UNION_ONESELF_OFFER_PARTY_SEQUENCE_PRINT_RESULT;
            } else {
                (*seq)++;
            }
        }
        break;
    case UNION_ONESELF_OFFER_PARTY_SEQUENCE_SHOW_BOX_RULES:
        UnionMessage_CreateRulesWindow(unisys, field, situ->boxCheck,
                                       UnionOneself_HasWonderLauncher(situ->mycomm.chosenActivity), 2);
        (*seq)++;
        break;
    case UNION_ONESELF_OFFER_PARTY_SEQUENCE_WAIT_BOX_RULES:
        if (UnionMessage_IsRulesPrinted(unisys, field) == TRUE &&
            (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            UnionMessage_FreeRulesWindow(unisys);
            *seq = UNION_ONESELF_OFFER_PARTY_SEQUENCE_PRINT_RESULT;
        }
        break;
    case UNION_ONESELF_OFFER_PARTY_SEQUENCE_PRINT_RESULT:
        if (situ->mycomm.activityReply == 0) {
            if (situ->result == 1) {
                UnionMessage_CreateAndPrint(unisys, field, 0x28);
            } else if (situ->result == 2) {
                UnionMessage_CreateAndPrint(unisys, field, 0x2f);
            } else if (situ->result == 3) {
                UnionMessage_CreateAndPrint(unisys, field, UnionMessage_GetEggCannotTradeResultMessage(unisys));
            } else {
                UnionMessage_CreateAndPrint(unisys, field,
                                            UnionMessage_GetDeclinedMessage(situ->mycomm.chosenActivity));
            }
            UnionOneself_SetNextStep(unisys, UNION_STEP_LEAVE);
            return TRUE;
        }
        UnionOneself_SetNextStep(unisys, UNION_STEP_FOR_ACTIVITY(situ->mycomm.chosenActivity));
        *seq = UNION_ONESELF_OFFER_PARTY_SEQUENCE_DONE;
        break;
    case UNION_ONESELF_OFFER_PARTY_SEQUENCE_DONE:
        return TRUE;
    }
    return FALSE;
}

static BOOL UnionOneself_StepOfferPartyEnd(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    return TRUE;
}

// The rules menu, UnionSelf.seq: open the kind and format menus, show the rules, and pick the activity
enum {
    UNION_ONESELF_RULE_SELECT_SEQUENCE_INIT,
    UNION_ONESELF_RULE_SELECT_SEQUENCE_OPEN_MENU,
    UNION_ONESELF_RULE_SELECT_SEQUENCE_UPDATE_MENU,
    UNION_ONESELF_RULE_SELECT_SEQUENCE_SHOW_RULES,
    UNION_ONESELF_RULE_SELECT_SEQUENCE_WAIT_RULES,
    UNION_ONESELF_RULE_SELECT_SEQUENCE_SHOW_PARTY_RULES,
    UNION_ONESELF_RULE_SELECT_SEQUENCE_WAIT_PARTY_RULES,
    UNION_ONESELF_RULE_SELECT_SEQUENCE_SHOW_BOX_RULES,
    UNION_ONESELF_RULE_SELECT_SEQUENCE_WAIT_BOX_RULES,
    UNION_ONESELF_RULE_SELECT_SEQUENCE_RETRY,
};

static BOOL UnionOneself_StepRuleSelectRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    BOOL enter;
    BOOL fixed;
    int choice;

    if (UnionOneself_CheckNetError(unisys) == TRUE) {
        return TRUE;
    }
    if (!UnionMessage_IsPrintDone(unisys)) {
        return FALSE;
    }
    switch (*seq) {
    case UNION_ONESELF_RULE_SELECT_SEQUENCE_INIT:
        situ->result = 0;
        (*seq)++;
        break;
    case UNION_ONESELF_RULE_SELECT_SEQUENCE_OPEN_MENU:
        if (situ->result == UNION_RULE_MENU_FOUR) {
            UnionMessage_CreateInfoWindow(unisys, field);
        } else if (situ->result == UNION_RULE_MENU_PLAYERS) {
            UnionMessage_FreeInfoWindow(unisys);
        }
        UnionMessage_CreateRuleMenu(unisys, field, situ->result, situ->ruleSelect);
        (*seq)++;
        break;
    case UNION_ONESELF_RULE_SELECT_SEQUENCE_UPDATE_MENU:
        choice = UnionMessage_UpdateRuleMenu(unisys, &enter, situ->ruleSelect, &fixed, field);
        if (enter == 1) {
            situ->result = choice;
            UnionMessage_FreeRuleMenu(unisys);
            (*seq)--;
        } else if (choice == -2 || choice == 0) {
            UnionMessage_FreeRuleMenu(unisys);
            if (situ->result > UNION_RULE_MENU_PLAYERS) {
                situ->result = UNION_RULE_MENU_PLAYERS;
                (*seq)--;
            } else {
                UnionMessage_FreeInfoWindow(unisys);
                UnionOneself_SetNextStep(unisys, UNION_STEP_PARENT);
                return TRUE;
            }
        } else if (fixed == 1) {
            UnionMessage_FreeInfoWindow(unisys);
            UnionMessage_FreeRuleMenu(unisys);
            UnionOneself_SetRegulation(unisys, choice);
            situ->mycomm.chosenActivity = choice;
            *seq = UNION_ONESELF_RULE_SELECT_SEQUENCE_SHOW_RULES;
        } else if (choice != -1) {
            UnionMessage_FreeInfoWindow(unisys);
            UnionMessage_FreeRuleMenu(unisys);
            if (!UnionOneself_CheckRegulation(unisys, choice, &situ->partyCheck, &situ->boxCheck)) {
                UnionMessage_CreateAndPrint(unisys, field, 0x13e);
                *seq = UNION_ONESELF_RULE_SELECT_SEQUENCE_SHOW_PARTY_RULES;
            } else {
                situ->mycomm.chosenActivity = choice;
                UnionOneself_SetNextStep(unisys, UNION_STEP_OFFER);
                return TRUE;
            }
        }
        break;
    case UNION_ONESELF_RULE_SELECT_SEQUENCE_SHOW_RULES:
        UnionMessage_CreateRulesWindow(unisys, field, 0, UnionOneself_HasWonderLauncher(situ->mycomm.chosenActivity),
                                       0);
        (*seq)++;
        break;
    case UNION_ONESELF_RULE_SELECT_SEQUENCE_WAIT_RULES:
        if (UnionMessage_IsRulesPrinted(unisys, field) == TRUE &&
            (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            UnionMessage_FreeRulesWindow(unisys);
            *seq = UNION_ONESELF_RULE_SELECT_SEQUENCE_OPEN_MENU;
        }
        break;
    case UNION_ONESELF_RULE_SELECT_SEQUENCE_SHOW_PARTY_RULES:
        UnionMessage_CreateRulesWindow(unisys, field, situ->partyCheck,
                                       UnionOneself_HasWonderLauncher(situ->mycomm.chosenActivity), 1);
        (*seq)++;
        break;
    case UNION_ONESELF_RULE_SELECT_SEQUENCE_WAIT_PARTY_RULES:
        if (UnionMessage_IsRulesPrinted(unisys, field) == TRUE &&
            (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            UnionMessage_FreeRulesWindow(unisys);
            if (situ->boxCheck == -1) {
                *seq = UNION_ONESELF_RULE_SELECT_SEQUENCE_RETRY;
            } else {
                (*seq)++;
            }
        }
        break;
    case UNION_ONESELF_RULE_SELECT_SEQUENCE_SHOW_BOX_RULES:
        UnionMessage_CreateRulesWindow(unisys, field, situ->boxCheck,
                                       UnionOneself_HasWonderLauncher(situ->mycomm.chosenActivity), 2);
        (*seq)++;
        break;
    case UNION_ONESELF_RULE_SELECT_SEQUENCE_WAIT_BOX_RULES:
        if (UnionMessage_IsRulesPrinted(unisys, field) == TRUE &&
            (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            UnionMessage_FreeRulesWindow(unisys);
            *seq = UNION_ONESELF_RULE_SELECT_SEQUENCE_RETRY;
        }
        break;
    case UNION_ONESELF_RULE_SELECT_SEQUENCE_RETRY:
        UnionMessage_CreateAndPrint(unisys, field, UnionMessage_GetWhatToDoMessage(situ->mycomm.target->beacon.gender));
        *seq = UNION_ONESELF_RULE_SELECT_SEQUENCE_INIT;
        break;
    }
    return FALSE;
}

// Answering the player who spoke, UnionSelf.seq: show the activity's message, the rules of a battle, ask to join
// and start the activity
enum {
    UNION_ONESELF_ANSWER_SEQUENCE_SHOW_ACTIVITY,
    UNION_ONESELF_ANSWER_SEQUENCE_WAIT_MESSAGE,
    UNION_ONESELF_ANSWER_SEQUENCE_WAIT_END,
    UNION_ONESELF_ANSWER_SEQUENCE_WAIT_RULES,
    UNION_ONESELF_ANSWER_SEQUENCE_ASK_ACCEPT,
    UNION_ONESELF_ANSWER_SEQUENCE_CHECK_ACCEPT,
    UNION_ONESELF_ANSWER_SEQUENCE_SHOW_PARTY_RULES,
    UNION_ONESELF_ANSWER_SEQUENCE_WAIT_PARTY_RULES,
    UNION_ONESELF_ANSWER_SEQUENCE_SHOW_BOX_RULES,
    UNION_ONESELF_ANSWER_SEQUENCE_WAIT_BOX_RULES,
    UNION_ONESELF_ANSWER_SEQUENCE_ASK_JOIN,
    UNION_ONESELF_ANSWER_SEQUENCE_CHECK_JOIN,
};

static BOOL UnionOneself_StepAnswerRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    u16 index = UnionOneself_GetEntryIndex(situ->mycomm.targetActorId);
    u32 activity = unisys->found[index].beacon.activity;

    switch (*seq) {
    case UNION_ONESELF_ANSWER_SEQUENCE_SHOW_ACTIVITY:
        situ->mycomm.chosenActivity = activity;
        switch (activity) {
        case UNION_ACTIVITY_TALKING:
            UnionMessage_CreateAndPrint(unisys, field,
                                        UnionMessage_GetBusyTrainerMessage(situ->mycomm.target->beacon.gender));
            UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
            *seq = UNION_ONESELF_ANSWER_SEQUENCE_WAIT_END;
            break;
        case UNION_ACTIVITY_CARD:
            UnionMessage_CreateAndPrint(unisys, field,
                                        UnionMessage_GetCardChatMessage(situ->mycomm.target->beacon.gender));
            UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
            *seq = UNION_ONESELF_ANSWER_SEQUENCE_WAIT_END;
            break;
        case UNION_ACTIVITY_SINGLE:
        case UNION_ACTIVITY_SINGLE_NO_LAUNCHER:
        case UNION_ACTIVITY_SINGLE_FLAT:
        case UNION_ACTIVITY_SINGLE_FLAT_NO_LAUNCHER:
        case UNION_ACTIVITY_DOUBLE:
        case UNION_ACTIVITY_DOUBLE_NO_LAUNCHER:
        case UNION_ACTIVITY_DOUBLE_FLAT:
        case UNION_ACTIVITY_DOUBLE_FLAT_NO_LAUNCHER:
        case UNION_ACTIVITY_TRIPLE:
        case UNION_ACTIVITY_TRIPLE_NO_LAUNCHER:
        case UNION_ACTIVITY_TRIPLE_FLAT:
        case UNION_ACTIVITY_TRIPLE_FLAT_NO_LAUNCHER:
        case UNION_ACTIVITY_ROTATION:
        case UNION_ACTIVITY_ROTATION_NO_LAUNCHER:
        case UNION_ACTIVITY_ROTATION_FLAT:
        case UNION_ACTIVITY_ROTATION_FLAT_NO_LAUNCHER:
            UnionMessage_CreateAndPrint(unisys, field,
                                        UnionMessage_GetBattleChatMessage(situ->mycomm.target->beacon.gender));
            UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
            *seq = UNION_ONESELF_ANSWER_SEQUENCE_WAIT_END;
            break;
        case UNION_ACTIVITY_MULTI:
        case UNION_ACTIVITY_MULTI_NO_LAUNCHER:
        case UNION_ACTIVITY_MULTI_FLAT:
        case UNION_ACTIVITY_MULTI_FLAT_NO_LAUNCHER:
            if (unisys->found[index].beacon.memberCount < UnionMessage_GetActivityPlayerCount(activity)) {
                UnionMessage_CreateAndPrint(unisys, field,
                                            UnionMessage_GetJoinMultiBattleMessage(situ->mycomm.target->beacon.gender));
                UnionOneself_SetRegulation(unisys, activity);
                UnionMessage_CreateRulesWindow(unisys, field, 0, UnionOneself_HasWonderLauncher(activity), 0);
                *seq = UNION_ONESELF_ANSWER_SEQUENCE_WAIT_RULES;
            } else {
                UnionMessage_CreateAndPrint(unisys, field,
                                            UnionMessage_GetBattleChatMessage(situ->mycomm.target->beacon.gender));
                UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
                *seq = UNION_ONESELF_ANSWER_SEQUENCE_WAIT_END;
            }
            break;
        case UNION_ACTIVITY_SPIN_TRADE:
            if (unisys->found[index].beacon.memberCount < UnionMessage_GetActivityPlayerCount(activity) &&
                !unisys->found[index].beacon.entryClosed) {
                UnionMessage_CreateAndPrint(unisys, field,
                                            UnionMessage_GetJoinSpinTradeMessage(situ->mycomm.target->beacon.gender));
                *seq = UNION_ONESELF_ANSWER_SEQUENCE_ASK_JOIN;
            } else {
                UnionMessage_CreateAndPrint(unisys, field,
                                            UnionMessage_GetSpinTradeChatMessage(situ->mycomm.target->beacon.gender));
                UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
                *seq = UNION_ONESELF_ANSWER_SEQUENCE_WAIT_END;
            }
            break;
        case UNION_ACTIVITY_DRAW:
            if (unisys->found[index].beacon.memberCount < UnionMessage_GetActivityPlayerCount(activity)) {
                UnionMessage_CreateAndPrint(unisys, field,
                                            UnionMessage_GetJoinDrawMessage(situ->mycomm.target->beacon.gender));
                *seq = UNION_ONESELF_ANSWER_SEQUENCE_ASK_JOIN;
            } else {
                UnionMessage_CreateAndPrint(unisys, field,
                                            UnionMessage_GetDrawChatMessage(situ->mycomm.target->beacon.gender));
                UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
                *seq = UNION_ONESELF_ANSWER_SEQUENCE_WAIT_END;
            }
            break;
        case UNION_ACTIVITY_TRADE:
            UnionMessage_CreateAndPrint(unisys, field,
                                        UnionMessage_GetTradeChatMessage(situ->mycomm.target->beacon.gender));
            UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
            *seq = UNION_ONESELF_ANSWER_SEQUENCE_WAIT_END;
            break;
        default:
            UnionMessage_CreateAndPrint(unisys, field, 0x151);
            UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
            *seq = UNION_ONESELF_ANSWER_SEQUENCE_WAIT_END;
            break;
        }
        break;
    case UNION_ONESELF_ANSWER_SEQUENCE_WAIT_END:
        if (UnionMessage_IsPrintDone(unisys) == TRUE && (GCTX_HIDGetPressedKeys() & UNION_PAD_ANY)) {
            return TRUE;
        }
        break;
    case UNION_ONESELF_ANSWER_SEQUENCE_WAIT_MESSAGE:
        if (UnionMessage_IsPrintDone(unisys) == TRUE) {
            return TRUE;
        }
        break;
    case UNION_ONESELF_ANSWER_SEQUENCE_WAIT_RULES:
        if (UnionMessage_IsRulesPrinted(unisys, field) == TRUE) {
            *seq = UNION_ONESELF_ANSWER_SEQUENCE_ASK_ACCEPT;
        }
        break;
    case UNION_ONESELF_ANSWER_SEQUENCE_ASK_ACCEPT:
        if (UnionMessage_IsPrintDone(unisys) == TRUE) {
            UnionMessage_FreeRulesWindow(unisys);
            UnionMessage_CreateYesNumber(unisys, field);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_ANSWER_SEQUENCE_CHECK_ACCEPT: {
        BOOL yes;

        if (UnionMessage_UpdateYesNumber(unisys, &yes) == TRUE) {
            UnionMessage_FreeYesNumber(unisys);
            if (yes == 0) {
                UnionMessage_CreateAndPrint(unisys, field,
                                            UnionMessage_GetBattleDeclineMessage(situ->mycomm.target->beacon.gender));
                UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
                *seq = UNION_ONESELF_ANSWER_SEQUENCE_WAIT_END;
            } else if (!UnionOneself_CheckRegulation(unisys, situ->mycomm.chosenActivity, &situ->partyCheck,
                                                     &situ->boxCheck)) {
                UnionMessage_CreateAndPrint(unisys, field, 0x13e);
                UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
                *seq = UNION_ONESELF_ANSWER_SEQUENCE_SHOW_PARTY_RULES;
            } else {
                situ->mycomm.activityReply = yes;
                UnionOneself_SetNextStep(unisys, UNION_STEP_RECRUIT);
                UnionMessage_CreateAndPrint(unisys, field,
                                            UnionMessage_GetBattleAcceptMessage(situ->mycomm.target->beacon.gender));
                *seq = UNION_ONESELF_ANSWER_SEQUENCE_WAIT_MESSAGE;
            }
        }
        break;
    }
    case UNION_ONESELF_ANSWER_SEQUENCE_SHOW_PARTY_RULES:
        if (UnionMessage_IsPrintDone(unisys) == TRUE) {
            return TRUE;
        }
        UnionMessage_CreateRulesWindow(unisys, field, situ->partyCheck,
                                       UnionOneself_HasWonderLauncher(situ->mycomm.chosenActivity), 1);
        (*seq)++;
        break;
    case UNION_ONESELF_ANSWER_SEQUENCE_WAIT_PARTY_RULES:
        if (UnionMessage_IsRulesPrinted(unisys, field) == TRUE &&
            (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            UnionMessage_FreeRulesWindow(unisys);
            if (situ->boxCheck == -1) {
                *seq = UNION_ONESELF_ANSWER_SEQUENCE_WAIT_MESSAGE;
            } else {
                (*seq)++;
            }
        }
        break;
    case UNION_ONESELF_ANSWER_SEQUENCE_SHOW_BOX_RULES:
        UnionMessage_CreateRulesWindow(unisys, field, situ->boxCheck,
                                       UnionOneself_HasWonderLauncher(situ->mycomm.chosenActivity), 2);
        (*seq)++;
        break;
    case UNION_ONESELF_ANSWER_SEQUENCE_WAIT_BOX_RULES:
        if (UnionMessage_IsRulesPrinted(unisys, field) == TRUE &&
            (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            UnionMessage_FreeRulesWindow(unisys);
            *seq = UNION_ONESELF_ANSWER_SEQUENCE_WAIT_MESSAGE;
        }
        break;
    case UNION_ONESELF_ANSWER_SEQUENCE_ASK_JOIN:
        if (UnionMessage_IsPrintDone(unisys) == TRUE) {
            UnionMessage_CreateYesNumber(unisys, field);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_ANSWER_SEQUENCE_CHECK_JOIN: {
        BOOL yes;

        if (UnionMessage_UpdateYesNumber(unisys, &yes) == TRUE) {
            UnionMessage_FreeYesNumber(unisys);
            if (yes == 0) {
                switch (situ->mycomm.chosenActivity) {
                case UNION_ACTIVITY_DRAW:
                    UnionMessage_CreateAndPrint(unisys, field,
                                                UnionMessage_GetDrawDeclineMessage(situ->mycomm.target->beacon.gender));
                    break;
                case UNION_ACTIVITY_SPIN_TRADE:
                    UnionMessage_CreateAndPrint(
                        unisys, field, UnionMessage_GetEggTradeDeclineMessage(situ->mycomm.target->beacon.gender));
                    break;
                }
                UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
                *seq = UNION_ONESELF_ANSWER_SEQUENCE_WAIT_END;
            } else {
                situ->mycomm.activityReply = yes;
                UnionOneself_SetNextStep(unisys, UNION_STEP_RECRUIT);
                *seq = UNION_ONESELF_ANSWER_SEQUENCE_WAIT_MESSAGE;
                switch (situ->mycomm.chosenActivity) {
                case UNION_ACTIVITY_DRAW:
                    UnionMessage_CreateAndPrint(unisys, field,
                                                UnionMessage_GetDrawAcceptMessage(situ->mycomm.target->beacon.gender));
                    break;
                case UNION_ACTIVITY_SPIN_TRADE: {
                    PokemonParty *party = GameData_GetParty(unisys->param->gameData);

                    if (countSanityEggsInParty(party) > 0) {
                        UnionMessage_CreateAndPrint(
                            unisys, field,
                            UnionMessage_GetTargetEggCannotTradeMessage(situ->mycomm.target->beacon.gender));
                        UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
                        *seq = UNION_ONESELF_ANSWER_SEQUENCE_WAIT_END;
                    } else if (countAllEggsInParty(party) == 0) {
                        UnionMessage_CreateAndPrint(unisys, field,
                                                    UnionMessage_GetNoEggMessage(situ->mycomm.target->beacon.gender));
                        UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
                        *seq = UNION_ONESELF_ANSWER_SEQUENCE_WAIT_END;
                    } else {
                        UnionMessage_CreateAndPrint(
                            unisys, field, UnionMessage_GetEggTradeAcceptMessage(situ->mycomm.target->beacon.gender));
                    }
                    break;
                }
                }
            }
        }
        break;
    }
    }
    return FALSE;
}

// Answering a member's actor, UnionSelf.seq: show the activity's message and wait for a key
enum {
    UNION_ONESELF_ANSWER_MEMBER_SEQUENCE_SHOW_ACTIVITY,
    UNION_ONESELF_ANSWER_MEMBER_SEQUENCE_WAIT_END,
};

static BOOL UnionOneself_StepAnswerMember(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    u8 gender;
    u8 activity;

    switch (*seq) {
    case UNION_ONESELF_ANSWER_MEMBER_SEQUENCE_SHOW_ACTIVITY:
        gender = UnionOneself_GetActorGender(unisys, situ->mycomm.targetActorId);
        activity = unisys->found[UnionOneself_GetEntryIndex(situ->mycomm.targetActorId)].beacon.activity;
        switch (activity) {
        case UNION_ACTIVITY_TALKING:
            UnionMessage_CreateAndPrint(unisys, field, UnionMessage_GetBusyTrainerMessage(gender));
            break;
        case UNION_ACTIVITY_CARD:
            UnionMessage_CreateAndPrint(unisys, field, UnionMessage_GetCardChatMessage(gender));
            break;
        case UNION_ACTIVITY_SINGLE:
        case UNION_ACTIVITY_SINGLE_NO_LAUNCHER:
        case UNION_ACTIVITY_SINGLE_FLAT:
        case UNION_ACTIVITY_SINGLE_FLAT_NO_LAUNCHER:
        case UNION_ACTIVITY_DOUBLE:
        case UNION_ACTIVITY_DOUBLE_NO_LAUNCHER:
        case UNION_ACTIVITY_DOUBLE_FLAT:
        case UNION_ACTIVITY_DOUBLE_FLAT_NO_LAUNCHER:
        case UNION_ACTIVITY_TRIPLE:
        case UNION_ACTIVITY_TRIPLE_NO_LAUNCHER:
        case UNION_ACTIVITY_TRIPLE_FLAT:
        case UNION_ACTIVITY_TRIPLE_FLAT_NO_LAUNCHER:
        case UNION_ACTIVITY_ROTATION:
        case UNION_ACTIVITY_ROTATION_NO_LAUNCHER:
        case UNION_ACTIVITY_ROTATION_FLAT:
        case UNION_ACTIVITY_ROTATION_FLAT_NO_LAUNCHER:
        case UNION_ACTIVITY_MULTI:
        case UNION_ACTIVITY_MULTI_NO_LAUNCHER:
        case UNION_ACTIVITY_MULTI_FLAT:
        case UNION_ACTIVITY_MULTI_FLAT_NO_LAUNCHER:
            UnionMessage_CreateAndPrint(unisys, field, UnionMessage_GetBattleChatMessage(gender));
            break;
        case UNION_ACTIVITY_SPIN_TRADE:
            UnionMessage_CreateAndPrint(unisys, field, UnionMessage_GetSpinTradeChatMessage(gender));
            break;
        case UNION_ACTIVITY_DRAW:
            UnionMessage_CreateAndPrint(unisys, field, UnionMessage_GetDrawChatMessage(gender));
            break;
        case UNION_ACTIVITY_TRADE:
            UnionMessage_CreateAndPrint(unisys, field, UnionMessage_GetTradeChatMessage(gender));
            break;
        default:
            UnionMessage_CreateAndPrint(unisys, field, 0x151);
            break;
        }
        UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
        (*seq)++;
        break;
    case UNION_ONESELF_ANSWER_MEMBER_SEQUENCE_WAIT_END:
        if (UnionMessage_IsPrintDone(unisys) == TRUE && (GCTX_HIDGetPressedKeys() & UNION_PAD_ANY)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The game version the trainer card shows, UnionOneself_GetCardVersion's result: 21 for the first pair, 22
// otherwise
enum {
    UNION_ONESELF_CARD_VERSION_BW = 0x15,
    UNION_ONESELF_CARD_VERSION_B2W2 = 0x16,
};

// The version of the game of the players in the communication, for the card to show: 21 when a player has the first
// pair's
static u32 UnionOneself_GetCardVersion(UnionSystem *unisys, BOOL remote) {
    GameData *gameData = GSYS_GetGameData(unisys->param->gsys);
    int i;

    for (i = 0; i < GFL_NetGetNegotiatedCount(); i++) {
        PlayerInfo *info;

        if (remote) {
            info = &unisys->colosseumSystem->members[i].info;
        } else {
            info = GameData_GetPlayerInfoByNetID(gameData, i);
        }
        u32 version = PlayerInfo_GetVersion(info);

        if (version == VERSION_WHITE || version == VERSION_BLACK) {
            return UNION_ONESELF_CARD_VERSION_BW;
        }
    }
    return UNION_ONESELF_CARD_VERSION_B2W2;
}

// The trainer cards, UnionSelf.seq: make and send the cards, show the other player's, then wait for the end message
enum {
    UNION_ONESELF_CARD_SEQUENCE_CREATE_CARDS,
    UNION_ONESELF_CARD_SEQUENCE_WAIT_PAIR,
    UNION_ONESELF_CARD_SEQUENCE_SEND_CARD,
    UNION_ONESELF_CARD_SEQUENCE_SEND_CARD_HEAD,
    UNION_ONESELF_CARD_SEQUENCE_WAIT_CARD,
    UNION_ONESELF_CARD_SEQUENCE_SYNC_VIEW,
    UNION_ONESELF_CARD_SEQUENCE_WAIT_SYNC_VIEW,
    UNION_ONESELF_CARD_SEQUENCE_SHOW_CARD,
    UNION_ONESELF_CARD_SEQUENCE_WAIT_CARD_VIEW,
    UNION_ONESELF_CARD_SEQUENCE_PRINT_END,
    UNION_ONESELF_CARD_SEQUENCE_WAIT_END,
};

static BOOL UnionOneself_StepCardRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    if (UnionOneself_CheckNetError(unisys) == TRUE) {
        if (*seq >= 5 && *seq <= 7 && unisys->alloc.cardParam != NULL) {
            GFL_HeapFree(unisys->alloc.cardParam);
            unisys->alloc.cardParam = NULL;
        }
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_CARD_SEQUENCE_CREATE_CARDS:
        GFL_ASSERT(unisys->alloc.my_card == NULL && unisys->alloc.target_card == NULL);
        unisys->alloc.my_card = GFL_HeapAllocate(HEAPID_UNION, sizeof(TrainerCardData), TRUE, "union_oneself.c", 2594);
        unisys->alloc.target_card =
            GFL_HeapAllocate(HEAPID_UNION, sizeof(TrainerCardData), TRUE, "union_oneself.c", 2596);
        TrainerCardData_Fill(unisys->alloc.my_card, unisys->param->gameData, TRUE, FALSE, HEAPID_UNION);
        TrainerCardData_FillExtras(unisys->alloc.my_card, unisys->param->gameData, HEAPID_UNION);
        MI_CpuCopy8(unisys->alloc.my_card, unisys->alloc.target_card, 0x678);
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 3, 0x14);
        UnionMessage_CreateAndPrint(unisys, field,
                                    UnionMessage_GetOriginMessage(unisys, situ->mycomm.target->beacon.country,
                                                                  situ->mycomm.target->beacon.province));
        (*seq)++;
        break;
    case UNION_ONESELF_CARD_SEQUENCE_WAIT_PAIR:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 3, 0x14) == TRUE) {
            if (UnionOneself_GetCardVersion(unisys, FALSE) == UNION_ONESELF_CARD_VERSION_B2W2) {
                *seq = UNION_ONESELF_CARD_SEQUENCE_SEND_CARD;
            } else {
                *seq = UNION_ONESELF_CARD_SEQUENCE_SEND_CARD_HEAD;
            }
        }
        break;
    case UNION_ONESELF_CARD_SEQUENCE_SEND_CARD:
        if (UnionMain_SendCard(unisys) == TRUE) {
            *seq = UNION_ONESELF_CARD_SEQUENCE_WAIT_CARD;
        }
        break;
    case UNION_ONESELF_CARD_SEQUENCE_SEND_CARD_HEAD:
        if (UnionMain_SendCardHead(unisys) == TRUE) {
            *seq = UNION_ONESELF_CARD_SEQUENCE_WAIT_CARD;
        }
        break;
    case UNION_ONESELF_CARD_SEQUENCE_WAIT_CARD:
        if (situ->mycomm.recvFlag == 1 && UnionMessage_IsPrintDone(unisys) == TRUE) {
            unisys->alloc.target_card->isLocked = 1;
            unisys->alloc.cardParam =
                TrainerCardParam_CreateView(unisys->param->gameData, unisys->alloc.target_card, HEAPID_UNION);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_CARD_SEQUENCE_SYNC_VIEW:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 4, 0x14);
        (*seq)++;
        break;
    case UNION_ONESELF_CARD_SEQUENCE_WAIT_SYNC_VIEW:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 4, 0x14) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_CARD_SEQUENCE_SHOW_CARD:
        UnionCommand_Set(unisys, 1, unisys->alloc.cardParam);
        (*seq)++;
        break;
    case UNION_ONESELF_CARD_SEQUENCE_WAIT_CARD_VIEW:
        if (!UnionCommand_IsActive(unisys)) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_CARD_SEQUENCE_PRINT_END:
        UnionMessage_CreateAndPrint(unisys, field, 0x10);
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 5, 0x14);
        (*seq)++;
        break;
    case UNION_ONESELF_CARD_SEQUENCE_WAIT_END:
        if (UnionMessage_IsPrintDone(unisys) && NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 5, 0x14) == TRUE) {
            GFL_HeapFree(unisys->alloc.my_card);
            GFL_HeapFree(unisys->alloc.target_card);
            unisys->alloc.cardParam = NULL;
            unisys->alloc.my_card = NULL;
            unisys->alloc.target_card = NULL;
            if (GFL_NetIsParent() == TRUE) {
                UnionOneself_SetNextStep(unisys, UNION_STEP_PARENT);
            } else {
                UnionOneself_SetNextStep(unisys, UNION_STEP_OFFER_PARTY);
            }
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The trade, UnionSelf.seq: print the intro, wait for the other machine, run the trade command and print the end
enum {
    UNION_ONESELF_TRADE_SEQUENCE_PRINT_INTRO,
    UNION_ONESELF_TRADE_SEQUENCE_WAIT_INTRO,
    UNION_ONESELF_TRADE_SEQUENCE_WAIT_PAIR,
    UNION_ONESELF_TRADE_SEQUENCE_START_TRADE,
    UNION_ONESELF_TRADE_SEQUENCE_WAIT_TRADE,
    UNION_ONESELF_TRADE_SEQUENCE_PRINT_END,
    UNION_ONESELF_TRADE_SEQUENCE_WAIT_END,
};

static BOOL UnionOneself_StepTradeRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    if (*seq != UNION_ONESELF_TRADE_SEQUENCE_WAIT_TRADE && UnionOneself_CheckNetError(unisys) == TRUE) {
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_TRADE_SEQUENCE_PRINT_INTRO:
        UnionMessage_CreateAndPrint(unisys, field, 0x26);
        (*seq)++;
        break;
    case UNION_ONESELF_TRADE_SEQUENCE_WAIT_INTRO:
        if (UnionMessage_IsPrintDone(unisys) == TRUE) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 6, 0x14);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_TRADE_SEQUENCE_WAIT_PAIR:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 6, 0x14) == TRUE) {
            GameData *gameData = GSYS_GetGameData(unisys->param->gsys);
            RivalDataSave *rival = getHollow_RivalData(GameData_GetSaveControl(gameData));

            Misc_AddMetTrainer(rival, getIDAsUInt(GameData_GetPlayerInfoByNetID(
                                          gameData, GFL_NetGetHandleNetId(NetHandle_GetOwn()) ^ 1)));
            (*seq)++;
        }
        break;
    case UNION_ONESELF_TRADE_SEQUENCE_START_TRADE: {
        PokemonTradeParam *param =
            GFL_HeapAllocate(HEAPID_UNION, sizeof(PokemonTradeParam), TRUE, "union_oneself.c", 2766);
        EvolutionDemoParam *evolution;

        param->gameData = GSYS_GetGameData(unisys->param->gsys);
        param->party = PokemonParty_Create(HEAPID_UNION);
        evolution = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(EvolutionDemoParam), FALSE, "union_oneself.c", 2773);
        evolution->gameData = param->gameData;
        evolution->party = param->party;
        evolution->species = 0;
        evolution->partyIndex = 0;
        evolution->method = 0;
        evolution->fromField = 1;
        evolution->canCancel = FALSE;
        param->evolution = evolution;
        param->next = 0;
        unisys->commandArg = param;
        UnionCommand_Set(unisys, 2, param);
        (*seq)++;
        break;
    }
    case UNION_ONESELF_TRADE_SEQUENCE_WAIT_TRADE:
        if (!UnionCommand_IsActive(unisys)) {
            PokemonTradeParam *param = unisys->commandArg;

            GFL_HeapFree(param->evolution);
            GFL_HeapFree(param->party);
            GFL_HeapFree(unisys->commandArg);
            unisys->commandArg = NULL;
            (*seq)++;
        }
        break;
    case UNION_ONESELF_TRADE_SEQUENCE_PRINT_END:
        UnionMessage_CreateAndPrint(unisys, field, 0x10);
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 7, 0x14);
        (*seq)++;
        break;
    case UNION_ONESELF_TRADE_SEQUENCE_WAIT_END:
        if (UnionMessage_IsPrintDone(unisys) && NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 7, 0x14) == TRUE) {
            if (GFL_NetIsParent() == TRUE) {
                UnionOneself_SetNextStep(unisys, UNION_STEP_PARENT);
            } else {
                UnionOneself_SetNextStep(unisys, UNION_STEP_OFFER_PARTY);
            }
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// Joining a recruit, UnionSelf.seq: change over, wait for the other machine, choose the join step, then wait for
// the busy message
enum {
    UNION_ONESELF_RECRUIT_SEQUENCE_CHANGEOVER,
    UNION_ONESELF_RECRUIT_SEQUENCE_WAIT_CONNECT,
    UNION_ONESELF_RECRUIT_SEQUENCE_SHOW_BUSY,
    UNION_ONESELF_RECRUIT_SEQUENCE_WAIT_END,
    UNION_ONESELF_RECRUIT_SEQUENCE_REQUEST_LINK,
    UNION_ONESELF_RECRUIT_SEQUENCE_WAIT_LINK,
};

static BOOL UnionOneself_StepRecruitRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    u16 entryIndex = UnionOneself_GetEntryIndex(situ->mycomm.targetActorId);
    int needed;

    if (UnionOneself_CheckNetError(unisys) == TRUE) {
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_RECRUIT_SEQUENCE_CHANGEOVER:
        situ->mycomm.sameActivityOnly = 1;
        UnionComm_SetCommandBase(situ->mycomm.chosenActivity);
        GFL_NetSetChangeoverMode(2, 1, unisys->found[entryIndex].mac);
        situ->wait = 0;
        (*seq)++;
        break;
    case UNION_ONESELF_RECRUIT_SEQUENCE_WAIT_CONNECT:
        if (UnionMessage_IsPrintDone(unisys)) {
            if (GFL_NetGetNegotiatedCount() > 1) {
                GFL_NetSetDisconnectError(TRUE);
                needed = UnionMessage_GetActivityPlayerCount(situ->mycomm.chosenActivity);
                if (needed <= GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
                    *seq = UNION_ONESELF_RECRUIT_SEQUENCE_REQUEST_LINK;
                } else {
                    UnionComm_SetSelf(unisys, UNION_SELF_PARENT, (u32)&unisys->found[entryIndex]);
                    situ->mycomm.joinedRecruit = 1;
                    switch (situ->mycomm.chosenActivity) {
                    case UNION_ACTIVITY_MULTI:
                        UnionOneself_SetNextStep(unisys, UNION_STEP_JOIN_MULTI);
                        break;
                    case UNION_ACTIVITY_MULTI_NO_LAUNCHER:
                        UnionOneself_SetNextStep(unisys, UNION_STEP_JOIN_MULTI_NO_LAUNCHER);
                        break;
                    case UNION_ACTIVITY_MULTI_FLAT:
                        UnionOneself_SetNextStep(unisys, UNION_STEP_JOIN_MULTI_FLAT);
                        break;
                    case UNION_ACTIVITY_MULTI_FLAT_NO_LAUNCHER:
                        UnionOneself_SetNextStep(unisys, UNION_STEP_JOIN_MULTI_FLAT_NO_LAUNCHER);
                        break;
                    case UNION_ACTIVITY_DRAW:
                        UnionOneself_SetNextStep(unisys, UNION_STEP_JOIN_DRAW);
                        break;
                    case UNION_ACTIVITY_SPIN_TRADE:
                        UnionOneself_SetNextStep(unisys, UNION_STEP_JOIN_SPIN_TRADE);
                        break;
                    default:
                        GFL_ASSERT(0);
                        break;
                    }
                    *seq = UNION_ONESELF_RECRUIT_SEQUENCE_WAIT_END;
                }
            } else {
                situ->wait++;
                if (situ->wait > 600 || (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B)) {
                    situ->mycomm.sameActivityOnly = 0;
                    UnionOneself_SetNextStep(unisys, UNION_STEP_IDLE);
                    *seq = UNION_ONESELF_RECRUIT_SEQUENCE_REQUEST_LINK;
                }
            }
        }
        break;
    case UNION_ONESELF_RECRUIT_SEQUENCE_SHOW_BUSY:
        switch (situ->mycomm.chosenActivity) {
        case UNION_ACTIVITY_MULTI:
        case UNION_ACTIVITY_MULTI_NO_LAUNCHER:
        case UNION_ACTIVITY_MULTI_FLAT:
        case UNION_ACTIVITY_MULTI_FLAT_NO_LAUNCHER:
            UnionMessage_CreateAndPrint(unisys, field,
                                        UnionMessage_GetBattleBusyMessage(situ->mycomm.target->beacon.gender));
            break;
        case UNION_ACTIVITY_DRAW:
            UnionMessage_CreateAndPrint(unisys, field,
                                        UnionMessage_GetDrawBusyMessage(situ->mycomm.target->beacon.gender));
            break;
        case UNION_ACTIVITY_SPIN_TRADE:
            UnionMessage_CreateAndPrint(unisys, field,
                                        UnionMessage_GetEggTradeBusyMessage(situ->mycomm.target->beacon.gender));
            break;
        }
        *seq = UNION_ONESELF_RECRUIT_SEQUENCE_WAIT_END;
        break;
    case UNION_ONESELF_RECRUIT_SEQUENCE_WAIT_END:
        if (UnionMessage_IsPrintDone(unisys) == TRUE) {
            return TRUE;
        }
        break;
    case UNION_ONESELF_RECRUIT_SEQUENCE_REQUEST_LINK:
        UnionComm_RequestLink0(unisys);
        (*seq)++;
        break;
    case UNION_ONESELF_RECRUIT_SEQUENCE_WAIT_LINK:
        if (!UnionComm_IsLinkRequested(unisys)) {
            *seq = UNION_ONESELF_RECRUIT_SEQUENCE_SHOW_BUSY;
        }
        break;
    }
    return FALSE;
}

// Leaving the group, UnionSelf.seq: stop the group, take the parent out, and wait for the end message
enum {
    UNION_ONESELF_LEAVE_SEQUENCE_ACTIVATE_GROUP,
    UNION_ONESELF_LEAVE_SEQUENCE_LEAVE_GROUP,
    UNION_ONESELF_LEAVE_SEQUENCE_WAIT_LINK,
    UNION_ONESELF_LEAVE_SEQUENCE_WAIT_END,
};

static BOOL UnionOneself_StepLeaveRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    if (*seq < 3 && UnionOneself_CheckNetError(unisys) == TRUE) {
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_LEAVE_SEQUENCE_ACTIVATE_GROUP:
        UnionComm_ActivateGroup(unisys);
        (*seq)++;
        break;
    case UNION_ONESELF_LEAVE_SEQUENCE_LEAVE_GROUP:
        if (!UnionComm_IsLinkRequested(unisys) && GFL_NetIsEnded() == TRUE) {
            if (situ->mycomm.parent != NULL) {
                UnionGroup_RemoveBeaconMember(&situ->mycomm, situ->mycomm.parent);
                UnionComm_SetSelf(unisys, UNION_SELF_PARENT, 0);
            }
            UnionComm_RequestLink2(unisys);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_LEAVE_SEQUENCE_WAIT_LINK:
        if (!UnionComm_IsLinkRequested(unisys)) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_LEAVE_SEQUENCE_WAIT_END:
        if (UnionMessage_IsPrintDone(unisys) == TRUE && (GCTX_HIDGetPressedKeys() & UNION_PAD_ANY)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// Joining an activity's step, UnionSelf.seq: send the entry request, wait for its answer, start the activity and
// wait for it to end
enum {
    UNION_ONESELF_JOIN_SEQUENCE_CHECK_RECRUIT,
    UNION_ONESELF_JOIN_SEQUENCE_SEND_PAIR,
    UNION_ONESELF_JOIN_SEQUENCE_WAIT_PAIR,
    UNION_ONESELF_JOIN_SEQUENCE_START_ACTIVITY,
    UNION_ONESELF_JOIN_SEQUENCE_WAIT_ACTIVITY,
    UNION_ONESELF_JOIN_SEQUENCE_WAIT_LINK,
    UNION_ONESELF_JOIN_SEQUENCE_SEND_ENTRY_REQUEST,
    UNION_ONESELF_JOIN_SEQUENCE_CHECK_REPLY,
    UNION_ONESELF_JOIN_SEQUENCE_WAIT_END,
};

static BOOL UnionOneself_StepJoinRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    if (*seq != UNION_ONESELF_JOIN_SEQUENCE_WAIT_ACTIVITY && *seq != UNION_ONESELF_JOIN_SEQUENCE_WAIT_LINK &&
        *seq != UNION_ONESELF_JOIN_SEQUENCE_WAIT_END && UnionOneself_CheckNetError(unisys) == TRUE) {
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_JOIN_SEQUENCE_CHECK_RECRUIT:
        if (situ->mycomm.joinedRecruit == 1) {
            *seq = UNION_ONESELF_JOIN_SEQUENCE_SEND_ENTRY_REQUEST;
            break;
        }
        (*seq)++;
        break;
    case UNION_ONESELF_JOIN_SEQUENCE_SEND_PAIR:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 8, 0x14);
        (*seq)++;
        break;
    case UNION_ONESELF_JOIN_SEQUENCE_WAIT_PAIR:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 8, 0x14) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_JOIN_SEQUENCE_START_ACTIVITY:
        if (UnionMessage_IsPrintDone(unisys) == TRUE) {
            if (situ->step == UNION_STEP_JOIN_DRAW) {
                UnionDrawParam *param =
                    GFL_HeapAllocate(HEAPID_UNION, sizeof(UnionDrawParam), TRUE, "union_oneself.c", 3092);

                param->gameData = unisys->param->gameData;
                unisys->commandArg = param;
                UnionCommand_Set(unisys, 3, param);
            } else {
                UnionBattleParam *param =
                    GFL_HeapAllocate(HEAPID_UNION, sizeof(UnionBattleParam), TRUE, "union_oneself.c", 3100);

                param->gameData = unisys->param->gameData;
                param->party = GameData_GetParty(unisys->param->gameData);
                param->save = GameData_GetSaveControl(unisys->param->gameData);
                param->records = GameData_GetRecords(unisys->param->gameData);
                unisys->commandArg = param;
                UnionCommand_Set(unisys, 4, param);
            }
            (*seq)++;
        }
        break;
    case UNION_ONESELF_JOIN_SEQUENCE_WAIT_ACTIVITY:
        if (!UnionCommand_IsActive(unisys)) {
            GFL_HeapFree(unisys->commandArg);
            unisys->commandArg = NULL;
            if (GFL_NetErrorCheck()) {
                UnionOneself_SetNextStep(unisys, UNION_STEP_RESET);
                return TRUE;
            }
            UnionComm_RequestLink2(unisys);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_JOIN_SEQUENCE_WAIT_LINK:
        if (!UnionComm_IsLinkRequested(unisys)) {
            return TRUE;
        }
        break;
    case UNION_ONESELF_JOIN_SEQUENCE_SEND_ENTRY_REQUEST:
        if (UnionMain_SendEntryRequest(unisys) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_JOIN_SEQUENCE_CHECK_REPLY:
        switch (unisys->entryReply) {
        case 1:
            if (situ->step == UNION_STEP_JOIN_DRAW) {
                UnionMessage_CreateAndPrint(unisys, field,
                                            UnionMessage_GetDrawStartMessage(situ->mycomm.target->beacon.gender));
            } else {
                UnionMessage_CreateAndPrint(unisys, field,
                                            UnionMessage_GetSpinTradeStartMessage(situ->mycomm.target->beacon.gender));
            }
            *seq = UNION_ONESELF_JOIN_SEQUENCE_START_ACTIVITY;
            break;
        case 2:
            if (situ->step == UNION_STEP_JOIN_DRAW) {
                UnionMessage_CreateAndPrint(unisys, field,
                                            UnionMessage_GetDrawBusyMessage(situ->mycomm.target->beacon.gender));
            } else {
                UnionMessage_CreateAndPrint(unisys, field,
                                            UnionMessage_GetEggTradeBusyMessage(situ->mycomm.target->beacon.gender));
            }
            UnionComm_RequestLink0(unisys);
            *seq = UNION_ONESELF_JOIN_SEQUENCE_WAIT_END;
            break;
        }
        break;
    case UNION_ONESELF_JOIN_SEQUENCE_WAIT_END:
        if (UnionMessage_IsPrintDone(unisys) == TRUE && !UnionComm_IsLinkRequested(unisys)) {
            UnionComm_SetSelf(unisys, UNION_SELF_PARENT, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The child's start of a colosseum battle, UnionSelf.seq: make the colosseum, print its start, sync the players and
// start the battle command
enum {
    UNION_ONESELF_COLOSSEUM_CHILD_SEQUENCE_CREATE,
    UNION_ONESELF_COLOSSEUM_CHILD_SEQUENCE_WAIT_PRINT,
    UNION_ONESELF_COLOSSEUM_CHILD_SEQUENCE_SEND_PAIR,
    UNION_ONESELF_COLOSSEUM_CHILD_SEQUENCE_WAIT_PAIR,
    UNION_ONESELF_COLOSSEUM_CHILD_SEQUENCE_START_BATTLE,
    UNION_ONESELF_COLOSSEUM_CHILD_SEQUENCE_WAIT_BATTLE,
};

static BOOL UnionOneself_StepColosseumChildRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    if (*seq < 4 && UnionOneself_CheckNetError(unisys) == TRUE) {
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_COLOSSEUM_CHILD_SEQUENCE_CREATE:
        // GFL_ASSERT written out: the game prints the names this code had before, for colosseum_system (colosseum_sys)
        if (!(unisys->colosseumSystem == NULL)) {
            GFL_DebugAssertFail("", 0, "unisys->colosseum_sys == NULL");
        }
        unisys->colosseumSystem = Colosseum_Create(unisys->param->gameData, unisys->param->gsys,
                                                   unisys->param->playerInfo, situ->mycomm.joinedRecruit);
        UnionMessage_CreateAndPrint(unisys, field,
                                    UnionMessage_GetBattleStartMessage(situ->mycomm.target->beacon.gender));
        (*seq)++;
        break;
    case UNION_ONESELF_COLOSSEUM_CHILD_SEQUENCE_WAIT_PRINT:
        if (UnionMessage_IsPrintDone(unisys) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_CHILD_SEQUENCE_SEND_PAIR:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0xb, 0x14);
        (*seq)++;
        break;
    case UNION_ONESELF_COLOSSEUM_CHILD_SEQUENCE_WAIT_PAIR:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0xb, 0x14) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_CHILD_SEQUENCE_START_BATTLE:
        UnionCommand_Set(unisys, situ->mycomm.chosenActivity + 1, NULL);
        (*seq)++;
        break;
    case UNION_ONESELF_COLOSSEUM_CHILD_SEQUENCE_WAIT_BATTLE:
        if (!UnionCommand_IsActive(unisys)) {
            UnionOneself_SetUpdateDisabled(unisys, field, TRUE);
            UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The parent's start of a colosseum battle, UnionSelf.seq: print its start, sync the players, start the battle
// command, then make the colosseum
enum {
    UNION_ONESELF_COLOSSEUM_PARENT_SEQUENCE_PRINT_START,
    UNION_ONESELF_COLOSSEUM_PARENT_SEQUENCE_WAIT_PRINT,
    UNION_ONESELF_COLOSSEUM_PARENT_SEQUENCE_SEND_PAIR,
    UNION_ONESELF_COLOSSEUM_PARENT_SEQUENCE_WAIT_PAIR,
    UNION_ONESELF_COLOSSEUM_PARENT_SEQUENCE_START_BATTLE,
    UNION_ONESELF_COLOSSEUM_PARENT_SEQUENCE_WAIT_BATTLE,
};

static BOOL UnionOneself_StepColosseumParentRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    if (*seq < 4 && UnionOneself_CheckNetError(unisys) == TRUE) {
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_COLOSSEUM_PARENT_SEQUENCE_PRINT_START:
        if (situ->mycomm.joinedRecruit == 0) {
            UnionMessage_CreateAndPrint(unisys, field,
                                        UnionMessage_GetBattleStartMessage(situ->mycomm.target->beacon.gender));
        } else {
            UnionMessage_CreateAndPrint(unisys, field,
                                        UnionMessage_GetMultiBattleStartMessage(situ->mycomm.target->beacon.gender));
        }
        (*seq)++;
        break;
    case UNION_ONESELF_COLOSSEUM_PARENT_SEQUENCE_WAIT_PRINT:
        if (UnionMessage_IsPrintDone(unisys) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_PARENT_SEQUENCE_SEND_PAIR:
        if (situ->mycomm.joinedRecruit == 0) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0xb, 0x14);
        }
        (*seq)++;
        break;
    case UNION_ONESELF_COLOSSEUM_PARENT_SEQUENCE_WAIT_PAIR:
        if (situ->mycomm.joinedRecruit == 0) {
            if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0xb, 0x14) == TRUE) {
                (*seq)++;
            }
        } else {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_PARENT_SEQUENCE_START_BATTLE:
        UnionCommand_Set(unisys, situ->mycomm.chosenActivity + 1, NULL);
        (*seq)++;
        break;
    case UNION_ONESELF_COLOSSEUM_PARENT_SEQUENCE_WAIT_BATTLE:
        if (!UnionCommand_IsActive(unisys)) {
            // GFL_ASSERT written out: the game prints the names this code had before, for colosseum_system
            // (colosseum_sys)
            if (!(unisys->colosseumSystem == NULL)) {
                GFL_DebugAssertFail("", 0, "unisys->colosseum_sys == NULL");
            }
            unisys->colosseumSystem = Colosseum_Create(unisys->param->gameData, unisys->param->gsys,
                                                       unisys->param->playerInfo, situ->mycomm.joinedRecruit);
            UnionOneself_SetUpdateDisabled(unisys, field, TRUE);
            UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The colosseum's entry menu, UnionSelf.seq: make the menu, wait for the players, then go on once it is done or
// cancelled
enum {
    UNION_ONESELF_COLOSSEUM_SEQUENCE_OPEN_ENTRY,
    UNION_ONESELF_COLOSSEUM_SEQUENCE_WAIT_PAIR,
    UNION_ONESELF_COLOSSEUM_SEQUENCE_PROCEED,
    UNION_ONESELF_COLOSSEUM_SEQUENCE_UPDATE_ENTRY,
    UNION_ONESELF_COLOSSEUM_SEQUENCE_UNUSED, // 4: empty, and nothing moves the sequence to it
    UNION_ONESELF_COLOSSEUM_SEQUENCE_ENTRY_DONE = 0x64,
    UNION_ONESELF_COLOSSEUM_SEQUENCE_PRINT_CANCELLED = 0xc8,
    UNION_ONESELF_COLOSSEUM_SEQUENCE_WAIT_CANCELLED = 0xc9,
    UNION_ONESELF_COLOSSEUM_SEQUENCE_ENTRY_CANCELLED_SILENT = 0x12c, // 300: cancels without a message
};

static BOOL UnionOneself_StepColosseumRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    UnionColosseum *clsys = unisys->colosseumSystem;
    PlayerInfo *info;

    GFL_NetGetHandleNetId(NetHandle_GetOwn());
    GFL_ASSERT(clsys != NULL);
    if (UnionOneself_CheckNetErrorEnd(unisys) == TRUE) {
        if (clsys->entryMenu != NULL) {
            CommEntryMenu_Free(clsys->entryMenu);
        }
        UnionMessage_FreeAll(unisys);
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_COLOSSEUM_SEQUENCE_OPEN_ENTRY:
        if (UnionMessage_GetActivityPlayerCount(situ->mycomm.chosenActivity) == 2) {
            clsys->entryResult = COLOSSEUM_ENTRY_DONE;
            if (GFL_NetIsParent() == TRUE) {
                if (UnionMain_SendColosseumEntryCancel() == TRUE) {
                    *seq = UNION_ONESELF_COLOSSEUM_SEQUENCE_ENTRY_DONE;
                }
            } else {
                *seq = UNION_ONESELF_COLOSSEUM_SEQUENCE_ENTRY_DONE;
            }
            break;
        }
        GFL_NetSetDisconnectError(FALSE);
        if (GFL_NetIsParent() == TRUE) {
            info = GetGameDataPlayerInfo(unisys->param->gameData);
            clsys->entryMenu =
                CommEntryMenu_Create(info, field, UnionMessage_GetActivityPlayerCount(situ->mycomm.chosenActivity),
                                     UnionMessage_GetActivityPlayerCount(situ->mycomm.chosenActivity), HEAPID_UNION,
                                     COMM_ENTRY_MENU_LEADER, COMM_ENTRY_MENU_MULTI_BATTLE, NULL);
            CommEntryMenu_SetCallbacks(clsys->entryMenu, unisys, UnionOneself_AddColosseumMember,
                                       UnionOneself_RemoveColosseumMember);
        } else if (situ->mycomm.joinedRecruit == 0) {
            info = GetGameDataPlayerInfo(unisys->param->gameData);
            clsys->entryMenu =
                CommEntryMenu_Create(info, field, UnionMessage_GetActivityPlayerCount(situ->mycomm.chosenActivity),
                                     UnionMessage_GetActivityPlayerCount(situ->mycomm.chosenActivity), HEAPID_UNION,
                                     COMM_ENTRY_MENU_JOIN, COMM_ENTRY_MENU_MULTI_BATTLE, NULL);
        } else {
            info = GetGameDataPlayerInfo(unisys->param->gameData);
            clsys->entryMenu =
                CommEntryMenu_Create(info, field, UnionMessage_GetActivityPlayerCount(situ->mycomm.chosenActivity),
                                     UnionMessage_GetActivityPlayerCount(situ->mycomm.chosenActivity), HEAPID_UNION,
                                     COMM_ENTRY_MENU_ASK_TO_JOIN, COMM_ENTRY_MENU_MULTI_BATTLE, NULL);
        }
        if (situ->mycomm.joinedRecruit == 0) {
            UnionComm_SetCommandBase(situ->activity);
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0xc, 0x14);
        }
        (*seq)++;
        break;
    case UNION_ONESELF_COLOSSEUM_SEQUENCE_WAIT_PAIR:
        if (situ->mycomm.joinedRecruit == 0) {
            if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0xc, 0x14) == TRUE) {
                GFL_NetSetAcceptConnect(NetHandle_GetOwn(), 1);
                (*seq)++;
            }
        } else {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_SEQUENCE_PROCEED:
        (*seq)++;
        break;
    case UNION_ONESELF_COLOSSEUM_SEQUENCE_UNUSED:
        break;
    case UNION_ONESELF_COLOSSEUM_SEQUENCE_UPDATE_ENTRY: {
        u32 result = CommEntryMenu_Update(clsys->entryMenu);

        if (result != COMM_ENTRY_MENU_RUNNING) {
            clsys->entryMask = CommEntryMenu_Free(clsys->entryMenu);
            clsys->entryMenu = NULL;
            switch (result) {
            case COMM_ENTRY_MENU_DONE:
                *seq = UNION_ONESELF_COLOSSEUM_SEQUENCE_ENTRY_DONE;
                GFL_NetSetDisconnectError(TRUE);
                break;
            case COMM_ENTRY_MENU_CANCELLED:
                *seq = UNION_ONESELF_COLOSSEUM_SEQUENCE_PRINT_CANCELLED;
                break;
            case COMM_ENTRY_MENU_REFUSED:
                *seq = UNION_ONESELF_COLOSSEUM_SEQUENCE_PRINT_CANCELLED;
                break;
            case COMM_ENTRY_MENU_ERROR:
                *seq = UNION_ONESELF_COLOSSEUM_SEQUENCE_PRINT_CANCELLED;
                break;
            default:
                GFL_ASSERT(0);
                break;
            }
        }
        break;
    }
    case UNION_ONESELF_COLOSSEUM_SEQUENCE_ENTRY_DONE:
        clsys->entryResult = COLOSSEUM_ENTRY_DONE;
        UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM_SEND);
        return TRUE;
    case UNION_ONESELF_COLOSSEUM_SEQUENCE_PRINT_CANCELLED:
        UnionMessage_CreateAndPrint(unisys, field, 0x14c);
        clsys->entryResult = COLOSSEUM_ENTRY_CANCELLED;
        (*seq)++;
        break;
    case UNION_ONESELF_COLOSSEUM_SEQUENCE_WAIT_CANCELLED:
        if (UnionMessage_IsPrintDone(unisys) == TRUE) {
            UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM_END);
            UnionOneself_SetUpdateDisabled(unisys, field, TRUE);
            return TRUE;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_SEQUENCE_ENTRY_CANCELLED_SILENT:
        clsys->entryResult = COLOSSEUM_ENTRY_CANCELLED;
        UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM_END);
        UnionOneself_SetUpdateDisabled(unisys, field, TRUE);
        return TRUE;
    }
    return FALSE;
}

static void UnionOneself_AddColosseumMember(void *work, const PlayerInfo *info, const u8 *mac) {
    UnionSystem *unisys = work;

    UnionGroup_AddMember(&unisys->situ.mycomm, mac, PlayerInfo_GetUnionView(info), getTrainerGender(info));
}

static void UnionOneself_RemoveColosseumMember(void *work, const PlayerInfo *info, const u8 *mac) {
    UnionSystem *unisys = work;

    UnionGroup_RemoveMember(&unisys->situ.mycomm, mac);
}

// Sending the colosseum's members, cards and start, UnionSelf.seq: the timing pairs, the member and card packets,
// then the start
// 11 to 17 are unused
enum {
    UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_SEND_START,
    UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_WAIT_START,
    UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_REGISTER_COMMANDS,
    UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_WAIT_COMMANDS,
    UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_SEND_MEMBER,
    UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_WAIT_MEMBERS,
    UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_SYNC_CARDS,
    UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_WAIT_SYNC_CARDS,
    UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_SEND_CARD,
    UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_WAIT_CARDS,
    UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_START,
    UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_SEND_CARD_HEAD = 0x12, // 18, when the other machine has the first pair
};

static BOOL UnionOneself_StepColosseumSendRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    UnionColosseum *clsys = unisys->colosseumSystem;
    u8 netId = GFL_NetGetHandleNetId(NetHandle_GetOwn());

    GFL_ASSERT(clsys != NULL);
    if (UnionOneself_CheckNetErrorEnd(unisys) == TRUE) {
        UnionMessage_FreeAll(unisys);
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_SEND_START:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0xd, 0x14);
        (*seq)++;
        break;
    case UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_WAIT_START:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0xd, 0x14) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_REGISTER_COMMANDS:
        Colosseum_RegisterCommands(unisys);
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0xe, 0x14);
        (*seq)++;
        break;
    case UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_WAIT_COMMANDS:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0xe, 0x14) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_SEND_MEMBER:
        if (Colosseum_SendMember(&clsys->members[netId], FALSE) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_WAIT_MEMBERS:
        if (UnionEffect_AllColosseumMembersHere(clsys) == TRUE) {
            int count = GFL_NetGetNegotiatedCount();
            int i;

            for (i = 0; i < count; i++) {
                if (clsys->members[i].present == 1) {
                    UnionGroup_AddMember(&situ->mycomm, clsys->members[i].mac,
                                         PlayerInfo_GetUnionView(&clsys->members[i].info),
                                         getTrainerGender(&clsys->members[i].info));
                }
            }
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_SYNC_CARDS:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0xf, 0x14);
        (*seq)++;
        break;
    case UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_WAIT_SYNC_CARDS:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0xf, 0x14) == TRUE) {
            if (UnionOneself_GetCardVersion(unisys, TRUE) == UNION_ONESELF_CARD_VERSION_B2W2) {
                *seq = UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_SEND_CARD;
            } else {
                *seq = UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_SEND_CARD_HEAD;
            }
        }
        break;
    case UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_SEND_CARD:
        if (Colosseum_SendCard(clsys->card[netId]) == TRUE) {
            *seq = UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_WAIT_CARDS;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_SEND_CARD_HEAD:
        if (Colosseum_SendCardHead(clsys->cardCheck[netId]) == TRUE) {
            *seq = UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_WAIT_CARDS;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_WAIT_CARDS:
        if (UnionEffect_AllColosseumCardsIn(clsys) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_SEND_SEQUENCE_START: {
        RivalDataSave *rival = getHollow_RivalData(GameData_GetSaveControl(GSYS_GetGameData(unisys->param->gsys)));
        int count = GFL_NetGetNegotiatedCount();
        int i;

        for (i = 0; i < count; i++) {
            if (clsys->members[i].present == 1 && i != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
                Misc_AddMetTrainer(rival, getIDAsUInt(&clsys->members[i].info));
            }
        }
        Colosseum_SetStarted(clsys, TRUE);
        UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM_IDLE);
        return TRUE;
    }
    }
    return FALSE;
}

static BOOL UnionOneself_StepIdleColosseumBegin(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    UnionMessage_FreeAll(unisys);
    UnionOneself_SetUpdateDisabled(unisys, field, FALSE);
    return TRUE;
}

static BOOL UnionOneself_StepIdleColosseumRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    UnionColosseum *clsys = unisys->colosseumSystem;
    FieldPlayer *player = Field_GetPlayer(field);
    s16 z, y, x;
    u32 dir = 0;
    u32 out;
    u32 pos;

    if (UnionOneself_CheckNetErrorEnd(unisys) == TRUE) {
        UnionMessage_FreeAll(unisys);
        return TRUE;
    }
    if (*seq == 0) {
        if (UnionEffect_GetEntrySpot(field, UnionMessage_GetActivityPlayerCount(situ->mycomm.chosenActivity), &pos) ==
            TRUE) {
            Colosseum_SetMyVote(clsys, pos);
            UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM_SIT);
            UnionOneself_SetUpdateDisabled(unisys, field, TRUE);
            return TRUE;
        }
        if (UnionEffect_IsAnyColosseumMemberLeaving(clsys) == TRUE) {
            UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM_END);
            UnionOneself_SetUpdateDisabled(unisys, field, TRUE);
            return TRUE;
        }
        if (UnionEffect_IsOnSeatSpot(field) == TRUE) {
            UnionOneself_SetNextStep(unisys, UNION_STEP_QUIT);
            UnionOneself_SetUpdateDisabled(unisys, field, TRUE);
            return TRUE;
        }
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            u32 dir = 0;
            s16 x, y, z;

            FieldPlayer_GetGPositionInFront(player, &x, &y, &z);
            if (CommPlayer_FindActor(clsys->commPlayer, x, y, z, &out, &dir) == TRUE) {
                clsys->talkTarget = out;
                UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM_CARD);
                UnionOneself_SetUpdateDisabled(unisys, field, TRUE);
                return TRUE;
            }
        }
    }
    return FALSE;
}

// Sending the vote and sitting down, UnionSelf.seq: send the vote, wait for its reply and face the seat
enum {
    UNION_ONESELF_COLOSSEUM_SIT_SEQUENCE_START,
    UNION_ONESELF_COLOSSEUM_SIT_SEQUENCE_SEND_VOTE,
    UNION_ONESELF_COLOSSEUM_SIT_SEQUENCE_WAIT_REPLY,
    UNION_ONESELF_COLOSSEUM_SIT_SEQUENCE_SIT,
    UNION_ONESELF_COLOSSEUM_SIT_SEQUENCE_WAIT_SIT,
};

static BOOL UnionOneself_StepColosseumSeatRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    UnionColosseum *clsys = unisys->colosseumSystem;
    FieldActor *actor;
    u32 pos;

    if (UnionOneself_CheckNetErrorEnd(unisys) == TRUE) {
        UnionMessage_FreeAll(unisys);
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_COLOSSEUM_SIT_SEQUENCE_START:
        (*seq)++;
        break;
    case UNION_ONESELF_COLOSSEUM_SIT_SEQUENCE_SEND_VOTE:
        if (Colosseum_SendVote(clsys) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_SIT_SEQUENCE_WAIT_REPLY:
        if (UnionMessage_IsPrintDone(unisys)) {
            u8 result = Colosseum_GetMyVoteReply(clsys);

            if (result == 1) {
                (*seq)++;
            } else if (result == 0) {
                UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM_STAND);
                return TRUE;
            }
        }
        break;
    case UNION_ONESELF_COLOSSEUM_SIT_SEQUENCE_SIT:
        actor = FieldPlayer_GetActor(Field_GetPlayer(field));
        if (IsAllActorActionCommandFinished(actor) == TRUE) {
            UnionEffect_GetEntrySpot(field, UnionMessage_GetActivityPlayerCount(situ->mycomm.chosenActivity), &pos);
            FieldActor_SetActionCommand(actor, (pos & 1) ? 2 : 3);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_SIT_SEQUENCE_WAIT_SIT:
        actor = FieldPlayer_GetActor(Field_GetPlayer(field));
        if (FieldActor_CheckActionCommandEnd(actor) == TRUE) {
            FieldActor_EndActionCommand(actor);
            UnionOneself_SetNextStep(unisys, UNION_STEP_PARTY_SELECT);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// Standing up, UnionSelf.seq: clear the vote, send it, wait for the reply, then play the stand command
enum {
    UNION_ONESELF_COLOSSEUM_STAND_SEQUENCE_CLEAR_VOTE,
    UNION_ONESELF_COLOSSEUM_STAND_SEQUENCE_SEND_VOTE,
    UNION_ONESELF_COLOSSEUM_STAND_SEQUENCE_WAIT_REPLY,
    UNION_ONESELF_COLOSSEUM_STAND_SEQUENCE_CLEAR_MESSAGES,
    UNION_ONESELF_COLOSSEUM_STAND_SEQUENCE_STAND,
    UNION_ONESELF_COLOSSEUM_STAND_SEQUENCE_WAIT_STAND,
};

static BOOL UnionOneself_StepColosseumLeaveRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    UnionColosseum *clsys = unisys->colosseumSystem;
    FieldActor *actor = FieldPlayer_GetActor(Field_GetPlayer(field));
    u32 pos;

    if (UnionOneself_CheckNetErrorEnd(unisys) == TRUE) {
        UnionMessage_FreeAll(unisys);
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_COLOSSEUM_STAND_SEQUENCE_CLEAR_VOTE:
        Colosseum_SetMyVote(clsys, COLOSSEUM_VOTE_NONE);
        (*seq)++;
        break;
    case UNION_ONESELF_COLOSSEUM_STAND_SEQUENCE_SEND_VOTE:
        if (Colosseum_SendVote(clsys) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_STAND_SEQUENCE_WAIT_REPLY:
        if (Colosseum_GetMyVoteReply(clsys) != COLOSSEUM_VOTE_REPLY_NONE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_STAND_SEQUENCE_CLEAR_MESSAGES:
        UnionMessage_FreeAll(unisys);
        (*seq)++;
        break;
    case UNION_ONESELF_COLOSSEUM_STAND_SEQUENCE_STAND:
        if (IsAllActorActionCommandFinished(actor) == TRUE) {
            UnionEffect_GetEntrySpot(field, UnionMessage_GetActivityPlayerCount(situ->mycomm.chosenActivity), &pos);
            FieldActor_SetActionCommand(actor, (pos & 1) ? 0xb : 0xa);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_STAND_SEQUENCE_WAIT_STAND:
        if (FieldActor_CheckActionCommandEnd(actor) == TRUE) {
            FieldActor_EndActionCommand(actor);
            UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM_IDLE);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The party select, UnionSelf.seq: pick the party or the Battle Box, check it against the rules and show the rules
// window
enum {
    UNION_ONESELF_PARTY_SELECT_SEQUENCE_INIT,
    UNION_ONESELF_PARTY_SELECT_SEQUENCE_CHECK_BOX,
    UNION_ONESELF_PARTY_SELECT_SEQUENCE_CREATE_LIST,
    UNION_ONESELF_PARTY_SELECT_SEQUENCE_UPDATE_LIST,
    UNION_ONESELF_PARTY_SELECT_SEQUENCE_CHECK_REGULATION,
    UNION_ONESELF_PARTY_SELECT_SEQUENCE_WAIT_RULES,
    UNION_ONESELF_PARTY_SELECT_SEQUENCE_WAIT_KEY,
};

static BOOL UnionOneself_StepPartySelectRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    UnionColosseum *clsys = unisys->colosseumSystem;
    u32 partyResult;
    u32 boxResult;
    u32 ineligible;
    u32 result;
    u32 kind;
    u8 partyIneligible;
    u8 boxIneligible;

    if (!UnionMessage_IsPrintDone(unisys)) {
        return FALSE;
    }
    switch (*seq) {
    case UNION_ONESELF_PARTY_SELECT_SEQUENCE_INIT:
        situ->result = 0;
        (*seq)++;
        // fallthrough
    case UNION_ONESELF_PARTY_SELECT_SEQUENCE_CHECK_BOX:
        if (BattleBoxSave_HasPkm(getBattleBox(GameData_GetSaveControl(unisys->param->gameData))) == TRUE) {
            (*seq)++;
        } else {
            clsys->partySource = 0;
            situ->result++;
            *seq = UNION_ONESELF_PARTY_SELECT_SEQUENCE_CHECK_REGULATION;
        }
        break;
    case UNION_ONESELF_PARTY_SELECT_SEQUENCE_CREATE_LIST:
        UnionMessage_FreeAll(unisys);
        UnionOneself_CheckPartyRegulation(unisys, &partyResult);
        UnionOneself_CheckBoxRegulation(unisys, &boxResult);
        partyIneligible = TRUE;
        if (partyResult == 0) {
            partyIneligible = FALSE;
        }
        boxIneligible = TRUE;
        if (boxResult == 0) {
            boxIneligible = FALSE;
        }
        unisys->alloc.boxParty = UnionOneself_CreateBoxParty(unisys);
        unisys->alloc.partySelect =
            PartySelectList_Create(field, GameData_GetParty(unisys->param->gameData), unisys->alloc.boxParty,
                                   partyIneligible, boxIneligible, 0x15);
        (*seq)++;
        break;
    case UNION_ONESELF_PARTY_SELECT_SEQUENCE_UPDATE_LIST:
        if (PartySelectList_Main(unisys->alloc.partySelect) == TRUE) {
            result = PartySelectList_Delete(unisys->alloc.partySelect, &ineligible);
            unisys->alloc.partySelect = NULL;
            if (result == PARTY_SELECT_CANCEL) {
                UnionOneself_FreeBoxParty(unisys->alloc.boxParty);
                unisys->alloc.boxParty = NULL;
                UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM_STAND);
                return TRUE;
            }
            switch (result) {
            case PARTY_SELECT_PARTY:
                clsys->partySource = 0;
                break;
            case PARTY_SELECT_BATTLE_BOX:
                clsys->partySource = 1;
                break;
            }
            UnionOneself_FreeBoxParty(unisys->alloc.boxParty);
            unisys->alloc.boxParty = NULL;
            (*seq)++;
        }
        break;
    case UNION_ONESELF_PARTY_SELECT_SEQUENCE_CHECK_REGULATION: {
        u32 count = 0;

        if (clsys->partySource == 0) {
            UnionOneself_CheckPartyRegulation(unisys, &count);
            kind = 1;
        } else {
            UnionOneself_CheckBoxRegulation(unisys, &count);
            kind = 2;
        }
        if (count != 0) {
            UnionMessage_CreateMessageSystem(unisys, field);
            UnionMessage_CreateRulesWindow(unisys, field, count, UnionOneself_HasWonderLauncher(situ->activity), kind);
            *seq = UNION_ONESELF_PARTY_SELECT_SEQUENCE_WAIT_RULES;
        } else {
            UnionOneself_SetNextStep(unisys, UNION_STEP_PARTY_WAIT);
            return TRUE;
        }
        break;
    }
    case UNION_ONESELF_PARTY_SELECT_SEQUENCE_WAIT_RULES:
        if (UnionMessage_IsRulesPrinted(unisys, field) == TRUE) {
            UnionMessage_CreateAndPrint(unisys, field, 0x115);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_PARTY_SELECT_SEQUENCE_WAIT_KEY:
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            UnionMessage_FreeRulesWindow(unisys);
            if (situ->result == 0) {
                *seq = UNION_ONESELF_PARTY_SELECT_SEQUENCE_INIT;
            } else {
                UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM_STAND);
                return TRUE;
            }
        }
        break;
    }
    return FALSE;
}

// Waiting for the other players' parties, UnionSelf.seq: send ready and wait, or cancel it
enum {
    UNION_ONESELF_PARTY_WAIT_SEQUENCE_PRINT_WAITING,
    UNION_ONESELF_PARTY_WAIT_SEQUENCE_SEND_READY,
    UNION_ONESELF_PARTY_WAIT_SEQUENCE_WAIT_CANCEL,
    UNION_ONESELF_PARTY_WAIT_SEQUENCE_SEND_CANCEL = 0x64,
    UNION_ONESELF_PARTY_WAIT_SEQUENCE_WAIT_CANCEL_DONE = 0x65,
};

static BOOL UnionOneself_StepPartyWaitRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    UnionColosseum *clsys = unisys->colosseumSystem;

    if (UnionOneself_CheckNetErrorEnd(unisys) == TRUE) {
        UnionMessage_FreeAll(unisys);
        return TRUE;
    }
    if (clsys->allReady == 1) {
        UnionOneself_SetNextStep(unisys, UNION_STEP_PARTY_SEND);
        clsys->allReady = 0;
        clsys->readySent = 0;
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_PARTY_WAIT_SEQUENCE_PRINT_WAITING:
        UnionMessage_CreateAndPrint(unisys, field, 0x116);
        (*seq)++;
        break;
    case UNION_ONESELF_PARTY_WAIT_SEQUENCE_SEND_READY:
        if (Colosseum_SendReady() == TRUE) {
            clsys->readySent = 1;
            (*seq)++;
        }
        break;
    case UNION_ONESELF_PARTY_WAIT_SEQUENCE_WAIT_CANCEL:
        if (UnionMessage_IsPrintDone(unisys) == TRUE && (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B)) {
            *seq = UNION_ONESELF_PARTY_WAIT_SEQUENCE_SEND_CANCEL;
        }
        break;
    case UNION_ONESELF_PARTY_WAIT_SEQUENCE_SEND_CANCEL:
        if (Colosseum_SendReadyCancel() == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_PARTY_WAIT_SEQUENCE_WAIT_CANCEL_DONE:
        if (clsys->readySent == 0) {
            UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM_STAND);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// Sending the party and the players' positions, UnionSelf.seq: copy the party, sync the players, send it and wait
// for the others, then send the positions
enum {
    UNION_ONESELF_PARTY_SEND_SEQUENCE_COPY_PARTY,
    UNION_ONESELF_PARTY_SEND_SEQUENCE_RESET,
    UNION_ONESELF_PARTY_SEND_SEQUENCE_WAIT_RESET,
    UNION_ONESELF_PARTY_SEND_SEQUENCE_SEND_PARTY,
    UNION_ONESELF_PARTY_SEND_SEQUENCE_WAIT_PARTIES,
    UNION_ONESELF_PARTY_SEND_SEQUENCE_SYNC_POSITIONS,
    UNION_ONESELF_PARTY_SEND_SEQUENCE_WAIT_SYNC_POSITIONS,
    UNION_ONESELF_PARTY_SEND_SEQUENCE_SEND_POSITIONS,
    UNION_ONESELF_PARTY_SEND_SEQUENCE_WAIT_POSITIONS,
};

static BOOL UnionOneself_StepPartySendRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    UnionColosseum *clsys = unisys->colosseumSystem;
    u8 netId = GFL_NetGetHandleNetId(NetHandle_GetOwn());

    if (UnionOneself_CheckNetErrorEnd(unisys) == TRUE) {
        UnionMessage_FreeAll(unisys);
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_PARTY_SEND_SEQUENCE_COPY_PARTY:
        switch (clsys->partySource) {
        case 0:
        default:
            PokemonParty_Copy(GameData_GetParty(unisys->param->gameData), clsys->party[netId]);
            break;
        case 1: {
            PokemonParty *boxParty = UnionOneself_CreateBoxParty(unisys);

            PokemonParty_Copy(boxParty, clsys->party[netId]);
            UnionOneself_FreeBoxParty(boxParty);
            break;
        }
        }
        PokemonRegulation_ApplyLevelToParty(unisys->alloc.regulation, clsys->party[netId]);
        (*seq)++;
        break;
    case UNION_ONESELF_PARTY_SEND_SEQUENCE_RESET:
        Colosseum_ClearParties(clsys, TRUE);
        UnionEffect_ClearColosseumPositionsReceived(clsys);
        Colosseum_ResetConfirmCount(clsys);
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x14, 0x14);
        (*seq)++;
        break;
    case UNION_ONESELF_PARTY_SEND_SEQUENCE_WAIT_RESET:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x14, 0x14) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_PARTY_SEND_SEQUENCE_SEND_PARTY:
        if (Colosseum_SendParty(clsys->party[netId]) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_PARTY_SEND_SEQUENCE_WAIT_PARTIES:
        if (Colosseum_AreAllPartiesReceived(clsys) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_PARTY_SEND_SEQUENCE_SYNC_POSITIONS:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x10, 0x14);
        (*seq)++;
        break;
    case UNION_ONESELF_PARTY_SEND_SEQUENCE_WAIT_SYNC_POSITIONS:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x10, 0x14) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_PARTY_SEND_SEQUENCE_SEND_POSITIONS:
        if (GFL_NetIsParent() == TRUE) {
            if (Colosseum_SendPositions(clsys->vote) == TRUE) {
                (*seq)++;
            }
        } else {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_PARTY_SEND_SEQUENCE_WAIT_POSITIONS:
        if (UnionEffect_AreColosseumPositionsReceived(clsys) == TRUE) {
            UnionOneself_SetNextStep(unisys, UNION_STEP_BATTLE_LIST);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The battle list, UnionSelf.seq: print the battle's message, sync, then show the list and wait for it to close
enum {
    UNION_ONESELF_BATTLE_LIST_SEQUENCE_PRINT_MESSAGE,
    UNION_ONESELF_BATTLE_LIST_SEQUENCE_SEND_PAIR,
    UNION_ONESELF_BATTLE_LIST_SEQUENCE_WAIT_PAIR,
    UNION_ONESELF_BATTLE_LIST_SEQUENCE_CREATE_LIST,
    UNION_ONESELF_BATTLE_LIST_SEQUENCE_WAIT_LIST,
};

static BOOL UnionOneself_StepBattleListRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    UnionColosseum *clsys = unisys->colosseumSystem;
    UnionColosseumParam *param;
    int netId = GFL_NetGetHandleNetId(NetHandle_GetOwn());

    if (*seq < 3 && UnionOneself_CheckNetErrorEnd(unisys) == TRUE) {
        UnionMessage_FreeAll(unisys);
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_BATTLE_LIST_SEQUENCE_PRINT_MESSAGE:
        if (UnionMessage_IsPrintDone(unisys) == TRUE) {
            u32 msg;

            switch (situ->mycomm.chosenActivity) {
            default:
                msg = 0x117;
                break;
            case UNION_ACTIVITY_SINGLE_FLAT:
            case UNION_ACTIVITY_SINGLE_FLAT_NO_LAUNCHER:
            case UNION_ACTIVITY_MULTI_FLAT:
            case UNION_ACTIVITY_MULTI_FLAT_NO_LAUNCHER:
                msg = 0x118;
                break;
            case UNION_ACTIVITY_MULTI:
            case UNION_ACTIVITY_MULTI_NO_LAUNCHER:
                msg = 0x11b;
                break;
            case UNION_ACTIVITY_DOUBLE_FLAT:
            case UNION_ACTIVITY_DOUBLE_FLAT_NO_LAUNCHER:
            case UNION_ACTIVITY_ROTATION_FLAT:
            case UNION_ACTIVITY_ROTATION_FLAT_NO_LAUNCHER:
                msg = 0x119;
                break;
            case UNION_ACTIVITY_TRIPLE_FLAT:
            case UNION_ACTIVITY_TRIPLE_FLAT_NO_LAUNCHER:
                msg = 0x11a;
                break;
            }
            UnionMessage_CreateAndPrint(unisys, field, msg);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_BATTLE_LIST_SEQUENCE_SEND_PAIR:
        if (UnionMessage_IsPrintDone(unisys) == TRUE) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x11, 0x14);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_BATTLE_LIST_SEQUENCE_WAIT_PAIR:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x11, 0x14) == TRUE) {
            UnionMessage_FreeAll(unisys);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_BATTLE_LIST_SEQUENCE_CREATE_LIST: {
        int i;
        int count;

        param = GFL_HeapAllocate(HEAPID_UNION, sizeof(UnionColosseumParam), TRUE, "union_oneself.c", 4426);

        PokemonListParam_Setup(&param->list, unisys->param->gameData, PARTY_LIST_MODE_NETWORK_TEAM,
                               clsys->party[netId]);
        param->list.regulation = unisys->alloc.regulation;
        param->battle = GFL_HeapAllocate(HEAPID_UNION, sizeof(ColosseumBattleParam), TRUE, "union_oneself.c", 4433);
        count = 0;
        for (i = 0; i < GFL_NetGetNegotiatedCount(); i++) {
            if (i != netId) {
                int slot;

                if ((clsys->positions[netId] & 1) == (clsys->positions[i] & 1)) {
                    slot = 0;
                } else {
                    slot = ++count;
                }
                param->list.partners[slot].party = clsys->party[i];
                param->list.partners[slot].name = GetPlayerName(&clsys->members[i].info);
                param->list.partners[slot].gender = getTrainerGender(&clsys->members[i].info);
            }
        }
        switch (situ->mycomm.chosenActivity) {
        case UNION_ACTIVITY_MULTI:
        case UNION_ACTIVITY_MULTI_NO_LAUNCHER:
        case UNION_ACTIVITY_MULTI_FLAT:
        case UNION_ACTIVITY_MULTI_FLAT_NO_LAUNCHER:
            param->list.partnerLayout = PARTY_LIST_PARTNER_LAYOUT_THREE_TEAMS;
            break;
        default:
            param->list.partnerLayout = PARTY_LIST_PARTNER_LAYOUT_ONE_TEAM;
            break;
        }
        param->list.showPartners = TRUE;
        param->list.timerEnabled = FALSE;
        param->list.timeLeft = 0;
        unisys->commandArg = param;
        UnionCommand_Set(unisys, 0x1a, param);
        (*seq)++;
        break;
    }
    case UNION_ONESELF_BATTLE_LIST_SEQUENCE_WAIT_LIST:
        if (UnionCommand_IsActive(unisys) != TRUE) {
            param = unisys->commandArg;
            GFL_HeapFree(param->battle);
            GFL_HeapFree(unisys->commandArg);
            unisys->commandArg = NULL;
            UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM_STAND);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// Quitting the colosseum seat, UnionSelf.seq: ask, wait for the answer and play the leave command
enum {
    UNION_ONESELF_QUIT_SEQUENCE_ASK,
    UNION_ONESELF_QUIT_SEQUENCE_WAIT_ASK,
    UNION_ONESELF_QUIT_SEQUENCE_CHECK_ANSWER,
    UNION_ONESELF_QUIT_SEQUENCE_LEAVE_SEAT,
    UNION_ONESELF_QUIT_SEQUENCE_WAIT_LEAVE,
};

static BOOL UnionOneself_StepQuitRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    FieldActor *actor = FieldPlayer_GetActor(Field_GetPlayer(field));
    BOOL yes;

    if (UnionOneself_CheckNetErrorEnd(unisys) == TRUE) {
        UnionMessage_FreeAll(unisys);
        return TRUE;
    }
    switch (*seq) {
    case UNION_ONESELF_QUIT_SEQUENCE_ASK:
        UnionMessage_CreateAndPrint(unisys, field, 0x14e);
        (*seq)++;
        break;
    case UNION_ONESELF_QUIT_SEQUENCE_WAIT_ASK:
        if (UnionMessage_IsPrintDone(unisys)) {
            UnionMessage_CreateYesNumber(unisys, field);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_QUIT_SEQUENCE_CHECK_ANSWER:
        if (UnionMessage_UpdateYesNumber(unisys, &yes) == TRUE) {
            UnionMessage_FreeYesNumber(unisys);
            if (yes == 0) {
                *seq = UNION_ONESELF_QUIT_SEQUENCE_LEAVE_SEAT;
            } else {
                UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM_END);
                return TRUE;
            }
        }
        break;
    case UNION_ONESELF_QUIT_SEQUENCE_LEAVE_SEAT:
        if (IsAllActorActionCommandFinished(actor) == TRUE) {
            FieldActor_SetActionCommand(actor, 8);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_QUIT_SEQUENCE_WAIT_LEAVE:
        if (FieldActor_CheckActionCommandEnd(actor) == TRUE) {
            FieldActor_EndActionCommand(actor);
            UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM_IDLE);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The end of the colosseum, UnionSelf.seq: say goodbye, wait for the others to leave and disconnect, then relink
enum {
    UNION_ONESELF_COLOSSEUM_END_SEQUENCE_PRINT_MESSAGE,
    UNION_ONESELF_COLOSSEUM_END_SEQUENCE_SEND_LEAVE,
    UNION_ONESELF_COLOSSEUM_END_SEQUENCE_WAIT_LEAVE,
    UNION_ONESELF_COLOSSEUM_END_SEQUENCE_WAIT_MESSAGE,
    UNION_ONESELF_COLOSSEUM_END_SEQUENCE_SEND_PAIR,
    UNION_ONESELF_COLOSSEUM_END_SEQUENCE_WAIT_PAIR,
    UNION_ONESELF_COLOSSEUM_END_SEQUENCE_WAIT_DISCONNECT,
    UNION_ONESELF_COLOSSEUM_END_SEQUENCE_REQUEST_LINK1,
    UNION_ONESELF_COLOSSEUM_END_SEQUENCE_WAIT_LINK1,
    UNION_ONESELF_COLOSSEUM_END_SEQUENCE_CLEANUP,
    UNION_ONESELF_COLOSSEUM_END_SEQUENCE_FREE_COLOSSEUM,
    UNION_ONESELF_COLOSSEUM_END_SEQUENCE_WAIT_LINK2,
};

static BOOL UnionOneself_StepColosseumEndRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    UnionColosseum *clsys = unisys->colosseumSystem;
    int i;

    if (*seq < 7 && GFL_NetErrorCheck() && UnionMessage_IsPrintDone(unisys) == TRUE) {
        UnionOneself_SetUpdateDisabled(unisys, field, TRUE);
        *seq = UNION_ONESELF_COLOSSEUM_END_SEQUENCE_REQUEST_LINK1;
    }
    switch (*seq) {
    case UNION_ONESELF_COLOSSEUM_END_SEQUENCE_PRINT_MESSAGE:
        UnionOneself_SetUpdateDisabled(unisys, field, TRUE);
        if (clsys->entryResult == COLOSSEUM_ENTRY_CANCELLED) {
            if (UnionMessage_IsPrintDone(unisys) == TRUE) {
                *seq = UNION_ONESELF_COLOSSEUM_END_SEQUENCE_WAIT_DISCONNECT;
            }
        } else {
            UnionMessage_CreateAndPrint(unisys, field, 0x14c);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_END_SEQUENCE_SEND_LEAVE:
        if (Colosseum_SendLeave() == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_END_SEQUENCE_WAIT_LEAVE:
        if (UnionEffect_AreAllColosseumMembersLeaving(clsys) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_END_SEQUENCE_WAIT_MESSAGE:
        if (UnionMessage_IsPrintDone(unisys) == TRUE) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_END_SEQUENCE_SEND_PAIR:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x13, 0x14);
        (*seq)++;
        break;
    case UNION_ONESELF_COLOSSEUM_END_SEQUENCE_WAIT_PAIR:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x13, 0x14) == TRUE) {
            GFL_NetSetDisconnectError(FALSE);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_END_SEQUENCE_WAIT_DISCONNECT:
        if (GFL_NetIsParent() == TRUE) {
            u8 mask = clsys->entryMask;

            if (NetSystem_CountConnected() <= 1) {
                (*seq)++;
            } else {
                for (i = 0; i < 5; i++) {
                    if (i != NetSystem_GetNetId() && (mask & (1 << i)) && GFL_NetIsNegotiated((u8)i) == TRUE) {
                        break;
                    }
                }
                if (i == 5) {
                    (*seq)++;
                }
            }
        } else {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_END_SEQUENCE_REQUEST_LINK1:
        if (clsys->relinkRequested == 1 && UnionComm_IsLinkRequested(unisys) == TRUE) {
            return FALSE;
        }
        if (GFL_NetErrorCheck()) {
            UnionMessage_FreeAll(unisys);
            GSYS_SetNetErrorPending(unisys->param->gsys, 1);
            return FALSE;
        }
        UnionComm_RequestLink1(unisys);
        (*seq)++;
        break;
    case UNION_ONESELF_COLOSSEUM_END_SEQUENCE_WAIT_LINK1:
        if (!UnionComm_IsLinkRequested(unisys)) {
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_END_SEQUENCE_CLEANUP:
        clsys->exiting = 1;
        UnionComm_ClearBeacons(unisys);
        UnionOneself_ClearActors(unisys);
        UnionGroup_Init(unisys, &situ->mycomm);
        UnionCommand_Set(unisys, 0x19, NULL);
        (*seq)++;
        break;
    case UNION_ONESELF_COLOSSEUM_END_SEQUENCE_FREE_COLOSSEUM:
        if (!UnionCommand_IsActive(unisys)) {
            if (unisys->colosseumSystem != NULL) {
                Colosseum_Free(unisys->colosseumSystem, unisys->param->gsys);
                unisys->colosseumSystem = NULL;
            }
            UnionComm_RequestLink2(unisys);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_END_SEQUENCE_WAIT_LINK2:
        if (!UnionComm_IsLinkRequested(unisys)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// The colosseum's trainer card, UnionSelf.seq: print the card's message, show the card and wait for it
enum {
    UNION_ONESELF_COLOSSEUM_CARD_SEQUENCE_PRINT_CARD,
    UNION_ONESELF_COLOSSEUM_CARD_SEQUENCE_SHOW_CARD,
    UNION_ONESELF_COLOSSEUM_CARD_SEQUENCE_WAIT_CARD,
    UNION_ONESELF_COLOSSEUM_CARD_SEQUENCE_DONE,
};

static BOOL UnionOneself_StepColosseumCardRun(UnionSystem *unisys, UnionSelf *situ, Field *field, u8 *seq) {
    UnionColosseum *clsys = unisys->colosseumSystem;

    switch (*seq) {
    case UNION_ONESELF_COLOSSEUM_CARD_SEQUENCE_PRINT_CARD: {
        u32 msg;
        u32 version;

        UnionOneself_SetUpdateDisabled(unisys, field, TRUE);
        version = PlayerInfo_GetVersion(&clsys->members[clsys->talkTarget].info);
        if (version - VERSION_WHITE <= 3) {
            int stars = clsys->cardCheck[clsys->talkTarget]->stars;

            if (stars < 5) {
                msg = 0x156 + stars;
            } else if (stars == 5) {
                switch (version) {
                case VERSION_BLACK:
                case VERSION_BLACK2:
                    msg = 0x15c;
                    break;
                case VERSION_WHITE:
                case VERSION_WHITE2:
                    msg = 0x15b;
                    break;
                default:
                    msg = 0x15d;
                    break;
                }
            } else {
                msg = 0x15d;
            }
        } else {
            msg = 0x15d;
        }
        UnionMessage_CreateMessageSystem(unisys, field);
        copyVarForText(unisys->wordset, 0, &clsys->members[clsys->talkTarget].info);
        UnionMessage_PrintMessage(unisys, msg);
        (*seq)++;
        break;
    }
    case UNION_ONESELF_COLOSSEUM_CARD_SEQUENCE_SHOW_CARD:
        if (UnionMessage_IsPrintDone(unisys) == TRUE && (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            UnionMessage_FreeAll(unisys);
            clsys->cardCheck[clsys->talkTarget]->isLocked = 1;
            unisys->commandArg =
                TrainerCardParam_CreateView(unisys->param->gameData, clsys->cardCheck[clsys->talkTarget], HEAPID_UNION);
            UnionCommand_Set(unisys, 0x1c, unisys->commandArg);
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_CARD_SEQUENCE_WAIT_CARD:
        if (!UnionCommand_IsActive(unisys)) {
            unisys->commandArg = NULL;
            (*seq)++;
        }
        break;
    case UNION_ONESELF_COLOSSEUM_CARD_SEQUENCE_DONE:
        UnionOneself_SetNextStep(unisys, UNION_STEP_COLOSSEUM_IDLE);
        return TRUE;
    }
    return FALSE;
}
