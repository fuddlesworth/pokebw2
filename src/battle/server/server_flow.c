// The ROM names this file btl_server_flow.c.
#include "types.h"
#include "battle/battle_action.h"
#include "battle/battle_action_order.h"
#include "battle/battle_display.h"
#include "battle/battle_event.h"
#include "battle/battle_field.h"
#include "battle/battle_handler.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"
#include "battle/battle_tables.h"
#include "battle/handler/handler_ability_handlers.h"
#include "battle/handler/handler_condition_effects.h"
#include "battle/handler/handler_item_handlers.h"
#include "battle/handler/handler_move_handlers.h"
#include "battle/handler/handler_position_handlers.h"
#include "battle/handler/handler_side_handlers.h"
#include "battle/record/record_battle_pokemon_set.h"
#include "battle/record/record_faint_record.h"
#include "battle/record/record_move_record.h"
#include "battle/select/select_position_pokemon.h"
#include "battle/server/server.h"
#include "battle/server/server_command.h"
#include "battle/server/server_flow.h"
#include "battle/server/server_flow_sub.h"
#include "battle/server/server_handler_work.h"
#include "constants/abilities.h"
#include "constants/battle.h"
#include "constants/moves.h"
#include "constants/species.h"
#include "constants/tr_ai.h"
#include "constants/types.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "system/net/net_comm_player_support.h"
#include "system/net/net_game_beacon.h"

s32 ConvertConditionCode(BattleMon *mon, s32 *condition);

// The targets hit by one strike of a damaging move, as ServerControl_DamageListCore works through them
static u32 sHitEffectiveness[3];
static BattleMon *sHitMons[3];
static u16 sHitDamages[3];
static u8 sHitEndureCauses[3];
static u8 sHitCritical[3];

// BattleMon_GetSemiInvulnFlag's value when none of the states that keep a mon out of reach is set
#define BATTLE_SEMI_INVULN_NONE 0x10

// A weather's duration when it lasts until another move changes it, the field's own (btl_field.c's
// WEATHER_TURNS_PERMANENT)
#define WEATHER_TURNS_PERMANENT 0xff

// A move's MOVE_PARAM_CONDITION when its handler decides the condition (ServerEvent_DecideSpecialMoveCondition)
#define MOVE_CONDITION_SPECIAL 0xffff

// The steps of a turn's check, which fall through from one to the next until one ends the turn
enum {
    BATTLE_TURN_CHECK_SEQUENCE_START = 0,
    // The weather and the battle's first check of the turn
    BATTLE_TURN_CHECK_SEQUENCE_WEATHER = 1,
    // BATTLE_EVENT_TURN_CHECK_BEGIN
    BATTLE_TURN_CHECK_SEQUENCE_BEGIN = 2,
    // The mons' conditions
    BATTLE_TURN_CHECK_SEQUENCE_CONDITIONS = 3,
    // The sides' and the field's effects
    BATTLE_TURN_CHECK_SEQUENCE_SIDE_FIELD = 4,
    // BATTLE_EVENT_TURN_CHECK_END
    BATTLE_TURN_CHECK_SEQUENCE_END = 5,
    // BATTLE_EVENT_TURN_CHECK_DONE and each mon's end of turn
    BATTLE_TURN_CHECK_SEQUENCE_DONE = 6,
};

BattleServerFlow *BattleServerFlow_Create(BattleServer *server, BattleMainModule *mainModule,
                                          BattlePokemonCon *pokemonCon, BattleServerCommandQueue *queue,
                                          u32 commCompetitor, HeapID heapId) {
    BattleServerFlow *flow;

    flow = GFL_HeapAllocate(heapId, sizeof(BattleServerFlow), TRUE, "btl_server_flow.c", 583);
    flow->server = server;
    flow->pokemonCon = pokemonCon;
    flow->mainModule = mainModule;
    flow->actionOrderCount = 0;
    flow->turnCount = 0;
    flow->result = BATTLE_FLOW_RESULT_NONE;
    flow->queue = queue;
    flow->heapId = heapId;
    flow->commCompetitor = commCompetitor;
    flow->evolutionData = loadEvolutionFile(heapId);
    BattleServerFlow_InitWork(flow);
    return flow;
}

void BattleServerFlow_ResetSystem(BattleServerFlow *flow) {
    BattleServerFlow_InitWork(flow);
}

void BattleServerFlow_InitWork(BattleServerFlow *flow) {
    BattleEvent_Init();
    FieldStatusInit(0);
    BattleMoveRecord_Init(&flow->moveRecord);
    BattleFaintRecord_Init(&flow->faintRecord);
    BattlePositionPokemon_Init(&flow->positionPokemon, flow->mainModule, flow->pokemonCon,
                               BattleSetup_GetBattleStyle(flow->mainModule));
    MI_CpuFill8(flow->faintRecorded, 0, sizeof(flow->faintRecorded));
    MI_CpuFill8(flow->switchInPending, 0, sizeof(flow->switchInPending));
    MI_CpuFill8(flow->switchCounts, 0, sizeof(flow->switchCounts));
    MI_CpuFill8(flow->actionOrderScratch, 0, sizeof(flow->actionOrderScratch));
    BattleServerFlow_ClearEffectivenessCounts(flow->effectivenessCounts);
    BattleServerFlow_ResetFrames(flow);
    BattleClientIDList_Init(&flow->clientIdList);
    InitState(&flow->actionState);
    ServerControl_ClearPendingCounter(&flow->eventParamBuf);
    SideEffectsInit();
    flow->escapeAttempts = 0;
    flow->unusedByte = 0;
    flow->monSwitchingOut = 0;
    flow->windowBgmPlayed = 0;
    flow->escapeMessageShown = 0;
    flow->runStarted = 0;
    flow->multiHitTargetId = BATTLE_MONID_NONE;
    flow->lastUsedMove = 0;
    flow->capturePosition = BATTLE_POSITION_NONE;
    flow->simulationDepth = 0;
    flow->turnCheckSequence = BATTLE_TURN_CHECK_SEQUENCE_START;
    flow->serial = 0;
    flow->reservedFlag6 = 0;
}

void BattleServerFlow_Delete(BattleServerFlow *flow) {
    GFL_ArcToolFree(flow->evolutionData);
    GFL_HeapFree(flow);
}

BOOL BattleServerFlow_StartBattle(BattleServerFlow *flow) {
    BattleServerCommandQueue *queue;
    u8 weather;
    u32 clientId;
    BOOL result;
    BattleServerClient *client;
    u32 i;
    BattleMon *mon;

    queue = flow->queue;
    queue->writePtr = 0;
    result = FALSE;
    queue->readPtr = 0;
    weather = GetFieldEffectData(flow->mainModule)->env.weather;
    if (weather != 0 && ServerControl_ChangeWeather(flow, weather, 0xff)) {
        result = TRUE;
    }
    for (clientId = 0; clientId < 4; clientId++) {
        client = BattleServer_GetClientNoCheck(flow->server, clientId);
        if (client != NULL) {
            for (i = 0; i < client->numberCoverPosition; i++) {
                mon = BattleParty_GetMon(client->party, i);
                if (mon != NULL && !IsFainted(mon)) {
                    ServerControl_SwitchInCore(flow, clientId, i, i);
                }
            }
            if (BattleSetup_GetBattleStyle(flow->mainModule) == BTL_STYLE_ROTATION) {
                for (i = 0; i < 3; i++) {
                    mon = BattleParty_GetMon(client->party, i);
                    if (mon != NULL && !IsFainted(mon)) {
                        RegisterDexMon(flow->mainModule, clientId, mon);
                    }
                }
            }
        }
    }
    if (ServerControl_AfterSwitchIn(flow)) {
        result = TRUE;
    }
    return result;
}

void BattleServerFlow_PrepareTurn(BattleServerFlow *flow) {
    flow->runStarted = 0;
    flow->nextAction = 0;
}

u32 BattleServerFlow_RunTurn(BattleServerFlow *flow, BattleClientActions *clientActions) {
    u32 i;

    flow->result = BATTLE_FLOW_RESULT_NONE;
    BattleServerCommandQueue_Init(flow->queue);
    if (flow->runStarted == 0) {
        BattleServerFlow_ClearRevivedMons(flow);
        BattleFaintRecord_NextTurn(&flow->faintRecord);
        for (i = 0; i < 4; i++) {
            flow->turnOnceFlags[i] = 0;
        }
        BattleEvent_ClearTurnPause();
        BattleServer_ClearChangeRequests(flow->server);
        BattleEventVar_CheckReset();
        ServerControl_ClearRechargeFlags(flow);
        flow->actionOrderCount = ActionOrder_Build(flow, clientActions, flow->actionOrder, 6);
        flow->runStarted = 1;
    }
    flow->nextAction = ActionOrder_Run(flow, flow->nextAction);
    return flow->result;
}

void ServerControl_ClearRechargeFlags(BattleServerFlow *flow) {
    BattleFlowMonIter iter;
    BattleMon *mon;

    BattleFlowMonIter_Init(&iter, flow);
    while (BattleFlowMonIter_Next(&iter, flow, &mon)) {
        if (GetAdditionalConditionFlag(mon, 0xc)) {
            scPut_ResetContFlag(flow, mon, 0xc);
        }
    }
}

void BattleServerFlow_PrepareMidTurnSwitch(BattleServerFlow *flow) {
    flow->runStarted = 0;
}

u32 BattleServerFlow_RunMidTurnSwitch(BattleServerFlow *flow, BattleClientActions *clientActions) {
    flow->result = BATTLE_FLOW_RESULT_NONE;
    BattleServerCommandQueue_Init(flow->queue);
    if (flow->runStarted == 0) {
        BattleServer_ClearChangeRequests(flow->server);
        BattleEventVar_CheckReset();
        flow->unusedFlag = 0;
        flow->runStarted = 1;
        if (ServerControl_MidTurnSwitchIn(flow, clientActions)) {
            flow->result = BATTLE_FLOW_RESULT_CONTINUE;
            return flow->result;
        }
    }
    flow->nextAction = ActionOrder_Run(flow, flow->nextAction);
    return flow->result;
}

void BattleServerFlow_PrepareFaintSwitch(BattleServerFlow *flow) {
    flow->runStarted = 0;
}

u32 BattleServerFlow_RunFaintSwitch(BattleServerFlow *flow, BattleClientActions *clientActions) {
    u32 i;
    u32 sideEffects;

    flow->result = BATTLE_FLOW_RESULT_NONE;
    BattleServerCommandQueue_Init(flow->queue);
    if (flow->runStarted == 0) {
        BattleServer_ClearChangeRequests(flow->server);
        BattleEventVar_CheckReset();
        sideEffects = BattleFaintRecord_GetCount(&flow->faintRecord, 0);
        flow->actionOrderCount = ActionOrder_Build(flow, clientActions, flow->actionOrder, 6);
        flow->nextAction = 0;
        for (i = 0; i < flow->actionOrderCount; i++) {
            if (flow->actionOrder[i].action.change.action == BATTLE_ACTION_CHANGE &&
                !flow->actionOrder[i].action.change.deplete && !IsFainted(flow->actionOrder[i].mon)) {
                ServerControl_ChangePokemon(flow, flow->actionOrder[i].mon, flow->actionOrder[i].action.change.slot);
                flow->actionOrder[i].done = TRUE;
            }
        }
        for (i = 0; i < flow->actionOrderCount; i++) {
            if (flow->actionOrder[i].action.change.action == BATTLE_ACTION_CHANGE &&
                !flow->actionOrder[i].action.change.deplete && IsFainted(flow->actionOrder[i].mon)) {
                ServerControl_SwitchInFillSlot(flow, flow->actionOrder[i].clientId,
                                               flow->actionOrder[i].action.change.pos,
                                               flow->actionOrder[i].action.change.slot, TRUE);
                flow->actionOrder[i].done = TRUE;
            }
        }
        if (BattleSetup_GetBattleStyle(flow->mainModule) == BTL_STYLE_ROTATION) {
            for (i = 0; i < flow->actionOrderCount; i++) {
                if (flow->actionOrder[i].action.change.action == BATTLE_ACTION_ROTATION &&
                    !flow->actionOrder[i].action.change.deplete) {
                    ActionOrder_Proc(flow, &flow->actionOrder[i]);
                }
            }
        }
        flow->runStarted = 1;
    }
    ServerControl_AfterSwitchIn(flow);
    ServerControl_CheckExpGain(flow);
    ServerControl_RequestChangeForEmptyPosition(flow, &flow->switchInClients);
    if (sideEffects == BattleFaintRecord_GetCount(&flow->faintRecord, 0)) {
        ServerControl_TripleBattleShiftToCenter(flow);
        return BATTLE_FLOW_RESULT_NONE;
    }
    if (!ServerControl_CheckMatchup(flow)) {
        ServerControl_UpdateIllusion(flow, &flow->switchInClients);
        return BATTLE_FLOW_RESULT_FAINT_SWITCH;
    }
    return BATTLE_FLOW_RESULT_BATTLE_END;
}

u32 ActionOrder_Run(BattleServerFlow *flow, u32 i) {
    u8 fainted;
    u32 previousAction;
    u32 action;
    u8 matchup;
    u8 switched;
    u32 sideEffects;

    previousAction = 0;
    for (; i < flow->actionOrderCount; i++) {
        action = BattleAction_GetAction(&flow->actionOrder[i].action);
        if (previousAction == BATTLE_ACTION_ROTATION && action != BATTLE_ACTION_ROTATION) {
            ServerControl_RotationIn(flow);
            ActionOrder_RecalcAndSort(flow, &flow->actionOrder[i], flow->actionOrderCount - i);
        }
        previousAction = ActionOrder_Proc(flow, &flow->actionOrder[i]);
        fainted = ServerControl_CheckExpGain(flow);
        BattleMon_IsHp41(GetPokemonParam(flow->pokemonCon, 0));
        matchup = ServerControl_CheckMatchup(flow);
        BattleMon_IsHp41(GetPokemonParam(flow->pokemonCon, 0));
        if (matchup) {
            flow->result = BATTLE_FLOW_RESULT_BATTLE_END;
            return i + 1;
        }
        if (flow->result == BATTLE_FLOW_RESULT_CAPTURE) {
            return i + 1;
        }
        if (flow->result == BATTLE_FLOW_RESULT_MID_TURN_SWITCH) {
            return i + 1;
        }
        if (fainted) {
            BattleMon_IsHp41(GetPokemonParam(flow->pokemonCon, 0));
            flow->result = BATTLE_FLOW_RESULT_CONTINUE;
            return i + 1;
        }
    }
    if (flow->result == BATTLE_FLOW_RESULT_NONE) {
        switched = ServerControl_TurnCheck(flow);
        if ((u8)ServerControl_CheckMatchup(flow)) {
            flow->result = BATTLE_FLOW_RESULT_BATTLE_END;
            return flow->actionOrderCount;
        }
        if (switched) {
            flow->result = BATTLE_FLOW_RESULT_CONTINUE;
            return flow->actionOrderCount;
        }
        sideEffects = BattleFaintRecord_GetCount(&flow->faintRecord, 0);
        if (BattleServerFlow_CheckRevivedSwitchIn(flow) || sideEffects) {
            ServerControl_RequestChangeForEmptyPosition(flow, &flow->switchInClients);
            ServerControl_UpdateIllusion(flow, &flow->switchInClients);
            flow->result = BATTLE_FLOW_RESULT_FAINT_SWITCH;
            return flow->actionOrderCount;
        }
        flow->result = BATTLE_FLOW_RESULT_NONE;
    }
    return flow->actionOrderCount;
}

static inline u32 ActionOrder_MakeKey(u16 speed, u8 specialPriority, u8 priority, u8 kind) {
    return ((kind & 7) << 22) | ((priority & 0x3f) << 16) | ((specialPriority & 7) << 13) | (speed & 0x1fff);
}

// The move of an entry's fight action, 0 for any other action
static inline u16 ActionOrder_GetMove(const ActionOrderEntry *entry) {
    return BattleAction_GetMove(&entry->action);
}

void ActionOrder_RecalcAndSort(BattleServerFlow *flow, ActionOrderEntry *order, u32 count) {
    u32 i;
    u32 action;
    u16 move;
    u32 state;
    u32 priority;
    u16 speed;

    for (i = 0; i < count; i++) {
        speed = ServerEvent_CalculateSpeed(flow, order[i].mon, TRUE);
        order[i].key = (order[i].key & 0xffffe000) | (speed & 0x1fff);
        action = BattleAction_GetAction(&order[i].action);
        if (action == BATTLE_ACTION_FIGHT) {
            move = ActionOrder_GetMove(&order[i]);
            state = PushState(&flow->actionState, 0x436);
            priority = ServerEvent_GetMovePriority(flow, move, order[i].mon);
            order[i].key = ActionOrder_MakeKey(order[i].key & 0x1fff, (order[i].key >> 13) & 7, priority,
                                               (order[i].key >> 22) & 7);
            PopState(&flow->actionState, state, 0x439);
        }
        if (action == BATTLE_ACTION_FIGHT || action == BATTLE_ACTION_SHIFT) {
            state = PushState(&flow->actionState, 0x441);
            order[i].key =
                (order[i].key & 0xffff1fff) | ((ServerEvent_CheckSpecialPriority(flow, order[i].mon) & 7) << 13);
            PopState(&flow->actionState, state, 0x444);
        }
    }
    ActionOrder_Sort(order, count);
}

BOOL ServerControl_MidTurnSwitchIn(BattleServerFlow *flow, BattleClientActions *clientActions) {
    u32 clientId;
    u32 count;
    u32 i;
    BattleAction action;

    for (clientId = 0; clientId < 4; clientId++) {
        if (BattleServer_GetClient(flow->server, clientId)) {
            count = ClientActions_GetCount(clientActions, clientId);
            for (i = 0; i < count; i++) {
                action = ClientActions_GetAction(clientActions, clientId, i);
                if (action.change.action == BATTLE_ACTION_CHANGE && !action.change.deplete) {
                    ServerControl_SwitchInFillSlot(flow, clientId, action.change.pos, action.change.slot, TRUE);
                }
            }
        }
    }
    ServerControl_AfterSwitchIn(flow);
    return ServerControl_CheckExpGain(flow);
}

BOOL ServerControl_CheckMatchup(BattleServerFlow *flow) {
    u8 hasMons[2];
    u32 i;
    BattleParty *party;
    u8 side;
    u32 alive;

    hasMons[0] = hasMons[1] = 0;
    for (i = 0; i < 4; i++) {
        if (DoesClientExist(flow->mainModule, i)) {
            party = GetPartyData(flow->pokemonCon, i);
            side = GetClientSide(flow->mainModule, i);
            alive = GetAlivePartyCount(party);
            if (i == 0) {
                BattleMon_IsHp41(GetPokemonParam(flow->pokemonCon, 0));
            }
            if (alive != 0) {
                hasMons[side] = 1;
            }
        }
    }
    BattleMon_IsHp41(GetPokemonParam(flow->pokemonCon, 0));
    if ((GetStudioMode(flow->mainModule) == BTL_STUDIO_MODE_FILM ||
         GetStudioMode(flow->mainModule) == BTL_STUDIO_MODE_PLAYBACK) &&
        CheckScriptedBattleRules(flow->mainModule, flow->pokemonCon)) {
        return TRUE;
    }
    if (!hasMons[0] || !hasMons[1]) {
        return TRUE;
    }
    return FALSE;
}

BOOL ServerControl_PlayerSideHasMons(BattleServerFlow *flow) {
    u32 i;

    for (i = 0; i < 4; i++) {
        if (DoesClientExist(flow->mainModule, i) &&
            GetClientSide(flow->mainModule, i) ==
                GetClientSide(flow->mainModule, GetPlayerClientID(flow->mainModule)) &&
            GetAlivePartyCount(GetPartyData(flow->pokemonCon, i)) != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

u32 BattleServerFlow_TryEscape(BattleServerFlow *flow) {
    BattleMon *mon;
    u32 result;

    mon = PokemonCon_GetClientPartyMon(flow->pokemonCon, GetPlayerClientID(flow->mainModule), 0);
    result = 0;
    BattleServerCommandQueue_Init(flow->queue);
    if (ServerControl_Escape(flow, mon)) {
        result = 1;
    }
    return result;
}

BOOL ServerControl_RunBagModeSetup(BattleServerFlow *flow) {
    BOOL result;

    result = FALSE;
    BattleServerCommandQueue_Init(flow->queue);
    ServerControl_PushBagModePositions(flow);
    if (flow->queue->writePtr != 0) {
        result = TRUE;
    }
    return result;
}

void ServerControl_PushBagModePositions(BattleServerFlow *flow) {
    u32 i;
    u32 count;
    u8 clientIds[4];

    if (flow->commCompetitor == 1) {
        for (i = 0; i < 4; i++) {
            if (BattleServer_IsClientActive(flow->server, i)) {
                if (BattleSetup_GetBattleStyle(flow->mainModule) != BTL_STYLE_TRIPLE) {
                    count = 1;
                } else {
                    count = BattlePositionPokemon_GetEmptyPositions(&flow->positionPokemon, i, clientIds) + 1;
                }
                BattleServerCommandQueue_Put(flow->queue, SC_OP_ADD_SHOOTER_ENERGY, (u8)i, (u8)count);
            }
        }
    }
}

void ServerControl_Rotation(BattleServerFlow *flow, u8 clientId, u8 slot) {
    BattleParty *party;
    BattleMon *outMon;
    BattleMon *inMon;

    if (slot != 1 && slot != 0) {
        party = GetPartyData(flow->pokemonCon, clientId);
        BattleServerCommandQueue_Put(flow->queue, SC_ROTATION, clientId, slot);
        BattleParty_Rotate(party, slot, &outMon, &inMon);
        if (!IsFainted(outMon)) {
            ServerControl_ClearMonDependentEffects(flow, outMon, TRUE);
        }
        if (!IsFainted(inMon)) {
            if (IsFieldEffectActive(2)) {
                if (CheckCondition(inMon, CONDITION_TELEKINESIS)) {
                    ServerControl_CureCondition(flow, inMon, CONDITION_TELEKINESIS, 0);
                }
                if (CheckCondition(inMon, CONDITION_MAGNET_RISE)) {
                    ServerControl_CureCondition(flow, inMon, CONDITION_MAGNET_RISE, 0);
                }
            }
            AbilityEvent_ItemRotationWake(inMon);
            ItemEvent_ItemRotationWake(inMon);
        }
        BattlePositionPokemon_Rotate(&flow->positionPokemon, slot, clientId, inMon, flow->pokemonCon);
    }
}

BOOL ServerControl_RequestChangeForEmptyPosition(BattleServerFlow *flow, BattleFlowClientList *list) {
    BOOL result;
    u8 clientId;
    u8 count;
    u8 i;
    u8 positions[4];

    result = FALSE;
    list->count = 0;
    for (clientId = 0; clientId < 4; clientId++) {
        count = BattlePositionPokemon_GetEmptyPositions(&flow->positionPokemon, clientId, positions);
        if (count != 0) {
            for (i = 0; i < count; i++) {
                RequestChangePokemon(flow->server, positions[i]);
            }
            result = TRUE;
            list->clientIds[list->count++] = clientId;
        }
    }
    return result;
}

BattleClientIDList *BattleServerFlow_GetClientIDList(BattleServerFlow *flow) {
    return &flow->clientIdList;
}

u8 ServerControl_GetChosenSlot(BattleServerFlow *flow) {
    return flow->capturePosition;
}

void ServerControl_BeforeFirstFight(BattleServerFlow *flow) {
    u32 state;
    u32 i;
    u16 move;
    BattleMon *mon;

    state = PushState(&flow->actionState, 0x59b);
    for (i = 0; i < flow->actionOrderCount; i++) {
        move = ActionOrder_GetMove(&flow->actionOrder[i]);
        if (move != 0) {
            mon = flow->actionOrder[i].mon;
            if (MoveEvent_AddItem(mon, move, GetBattleMonStat(mon, BATTLEMON_SPEED))) {
                ServerEvent_BeforeFight(flow, mon, move);
                MoveEvent_RemoveItem(mon, move);
            }
        }
    }
    PopState(&flow->actionState, state, 0x5aa);
}

u8 ActionOrder_Build(BattleServerFlow *flow, BattleClientActions *clientActions, ActionOrderEntry *order, u8 max) {
    u16 speed;
    BattleMon *mon;
    u32 state;
    u8 clientId;
    u8 j;
    u8 numberActions;
    BOOL rotated;
    u8 i;
    u8 count;
    BattleServerClient *client;
    u8 slot;
    ActionOrderEntry *entry;
    u8 kind;
    u8 priority;

    rotated = FALSE;
    for (clientId = 0, count = 0; clientId < 4; clientId++) {
        client = BattleServer_GetClient(flow->server, clientId);
        if (client == NULL) {
            continue;
        }
        numberActions = ClientActions_GetCount(clientActions, clientId);
        slot = 0;
        for (j = 0; j < numberActions; j++) {
            entry = &order[count];
            entry->action = ClientActions_GetAction(clientActions, clientId, j);
            if (BattleAction_IsChangeDeplete(&entry->action)) {
                break;
            }
            switch ((u8)BattleAction_GetAction(&entry->action)) {
            case BATTLE_ACTION_ROTATION:
                slot = GetRotationInSlot((u8)entry->action.change.pos);
                entry->mon = BattleParty_GetMon(client->party, slot);
                rotated = TRUE;
                break;
            case BATTLE_ACTION_CHANGE:
                entry->mon = BattleParty_GetMon(client->party, entry->action.change.pos);
                slot++;
                break;
            default:
                entry->mon = BattleParty_GetMon(client->party, slot);
                slot++;
                break;
            }
            entry->clientId = clientId;
            entry->done = FALSE;
            entry->interrupting = FALSE;
            count++;
        }
    }
    for (i = 0; i < count; i++) {
        state = PushState(&flow->actionState, 0x64a);
        entry = &order[i];
        mon = order[i].mon;
        switch (entry->action.bits.action) {
        case BATTLE_ACTION_ESCAPE:
            if (BattleSetup_GetBattleType(flow->mainModule) == BTL_TYPE_WILD && entry->clientId == 1) {
                kind = 0;
            } else {
                kind = 4;
            }
            break;
        case BATTLE_ACTION_CHANGE:
            kind = 3;
            break;
        case BATTLE_ACTION_ITEM:
            kind = 2;
            break;
        case BATTLE_ACTION_ROTATION:
            kind = 1;
            break;
        case BATTLE_ACTION_SKIP:
            kind = 0;
            break;
        case BATTLE_ACTION_SHIFT:
            kind = 0;
            break;
        case BATTLE_ACTION_FIGHT:
            kind = 0;
            break;
        case BATTLE_ACTION_NULL:
            entry->key = ActionOrder_MakeKey(0, 1, 0, 4);
            continue;
        default:
            kind = 0;
            break;
        case BATTLE_ACTION_RECORD_TIMEOUT:
            continue;
        }
        if (entry->action.bits.action == BATTLE_ACTION_FIGHT) {
            priority = ServerEvent_GetMovePriority(flow, ActionOrder_GetMove(&order[i]), mon);
        } else if (entry->action.bits.action == BATTLE_ACTION_SHIFT ||
                   entry->action.bits.action == BATTLE_ACTION_SKIP) {
            priority = 7;
        } else {
            priority = 0;
        }
        speed = ServerEvent_CalculateSpeed(flow, mon, TRUE);
        PopState(&flow->actionState, state, 0x682);
        entry->key = ActionOrder_MakeKey(speed, 1, priority, kind);
    }
    ActionOrder_Sort(order, count);
    if (!rotated) {
        for (i = 0; i < count; i++) {
            entry = &order[i];
            if (entry->action.bits.action == BATTLE_ACTION_FIGHT || entry->action.bits.action == BATTLE_ACTION_SHIFT) {
                state = PushState(&flow->actionState, 0x694);
                entry->key =
                    (entry->key & 0xffff1fff) | ((ServerEvent_CheckSpecialPriority(flow, entry->mon) & 7) << 13);
                PopState(&flow->actionState, state, 0x697);
            }
        }
        ActionOrder_Sort(order, count);
    }
    return count;
}

void ActionOrder_Sort(ActionOrderEntry *order, u32 count) {
    u32 i;
    u32 j;
    ActionOrderEntry tmp;

    for (i = 0; i < count; i++) {
        for (j = i + 1; j < count; j++) {
            if (order[i].key <= order[j].key && (order[i].key != order[j].key || BattleRandom(2) != 0)) {
                tmp = order[i];
                order[i] = order[j];
                order[j] = tmp;
            }
        }
    }
}

u8 ServerEvent_GetMovePriority(BattleServerFlow *flow, u16 move, BattleMon *mon) {
    u8 priority;

    priority = PML_MoveGetParam(move, MOVE_PARAM_PRIORITY) + 7;
    BattleEventVar_Push(0x6d1);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, move);
    BattleEventVar_SetValue(BATTLE_EVAR_MOVE_PRIORITY, priority);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_GET_MOVE_PRIORITY);
    priority = BattleEventVar_GetValue(BATTLE_EVAR_MOVE_PRIORITY);
    BattleEventVar_Pop(0x6d7);
    return priority;
}

u16 ServerEvent_CalculateSpeed(BattleServerFlow *flow, BattleMon *mon, BOOL flag) {
    u32 speed;

    speed = GetBattleMonStat(mon, BATTLEMON_SPEED);
    BattleEventVar_Push(0x6ea);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_SPEED, speed);
    BattleEventVar_SetValue(BATTLE_EVAR_FLAG, 1);
    BattleEventVar_SetValue(BATTLE_EVAR_TRICK_ROOM_FLAG, 0);
    BattleEventVar_SetMulValue(BATTLE_EVAR_RATIO, 0x1000, 0x19a, 0x20000);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CALCULATION_SPEED);
    speed = fixed_round(BattleEventVar_GetValue(BATTLE_EVAR_SPEED), BattleEventVar_GetValue(BATTLE_EVAR_RATIO));
    if (GetBattleMonStatus(mon) == CONDITION_PARALYSIS && BattleEventVar_GetValue(BATTLE_EVAR_FLAG)) {
        speed = speed * 25 / 100;
    }
    if (speed > 10000) {
        speed = 10000;
    }
    if (flag && BattleEventVar_GetValue(BATTLE_EVAR_TRICK_ROOM_FLAG)) {
        speed = 10000 - speed;
    }
    BattleEventVar_Pop(0x70a);
    return speed;
}

// Function name from swan.
ActionOrderEntry *ActionOrder_SearchByMonID(BattleServerFlow *flow, u8 monId) {
    u32 i;

    for (i = 0; i < flow->actionOrderCount; i++) {
        if (GetMonID(flow->actionOrder[i].mon) == monId) {
            return &flow->actionOrder[i];
        }
    }
    return NULL;
}

ActionOrderEntry *ActionOrder_SearchNextByMonID(BattleServerFlow *flow, ActionOrderEntry *after, u8 monId) {
    u32 i;

    for (i = 0; i < flow->actionOrderCount; i++) {
        if (&flow->actionOrder[i] == after) {
            i++;
            break;
        }
    }
    for (; i < flow->actionOrderCount; i++) {
        if (monId == GetMonID(flow->actionOrder[i].mon)) {
            return &flow->actionOrder[i];
        }
    }
    return NULL;
}

ActionOrderEntry *ActionOrder_SearchByMoveID(BattleServerFlow *flow, u16 moveId, u8 start) {
    u32 i;

    for (i = start; i < flow->actionOrderCount; i++) {
        if (!flow->actionOrder[i].done && BattleAction_GetAction(&flow->actionOrder[i].action) == BATTLE_ACTION_FIGHT &&
            moveId == BattleAction_GetFightMove(&flow->actionOrder[i].action)) {
            return &flow->actionOrder[i];
        }
    }
    return NULL;
}

ActionOrderEntry *ActionOrder_SearchAllyByMove(BattleServerFlow *flow, u16 move, u8 monId, u8 target) {
    ActionOrderEntry *entry;

    entry = ActionOrder_SearchByMoveID(flow, move, 0);
    while (entry != NULL) {
        if (IsAllyMonID(monId, GetMonID(entry->mon)) && !IsFainted(entry->mon)) {
            return entry;
        }
        entry = ActionOrder_SearchByMoveID(flow, move, ActionOrder_GetIndex(flow, entry) + 1);
    }
    return NULL;
}

u8 ActionOrder_GetIndex(BattleServerFlow *flow, ActionOrderEntry *entry) {
    s32 i;

    for (i = 0; i < flow->actionOrderCount; i++) {
        if (&flow->actionOrder[i] == entry) {
            return i;
        }
    }
    return flow->actionOrderCount;
}

s32 ActionOrderTool_Interrupt(BattleServerFlow *flow, ActionOrderEntry *entry, s32 start) {
    s32 from;
    s32 to;
    s32 i;
    u8 count;

    from = -1;
    to = -1;
    count = flow->actionOrderCount;
    for (i = start; i < count; i++) {
        if (&flow->actionOrder[i] == entry) {
            from = i;
            break;
        }
    }
    for (; start < count; start++) {
        if (!flow->actionOrder[start].done) {
            to = start;
            break;
        }
    }
    if (from >= 0 && to >= 0 && from > to) {
        flow->tempEntry = *entry;
        for (; from > to; from--) {
            flow->actionOrder[from] = flow->actionOrder[from - 1];
        }
        flow->actionOrder[to] = flow->tempEntry;
        return to;
    }
    return -1;
}

void ActionOrderTool_SendToLast(BattleServerFlow *flow, ActionOrderEntry *entry) {
    s32 from;
    s32 i;

    from = -1;
    for (i = 0; i < flow->actionOrderCount; i++) {
        if (&flow->actionOrder[i] == entry) {
            from = i;
            break;
        }
    }
    if (from >= 0) {
        flow->tempEntry = *entry;
        for (; from < flow->actionOrderCount - 1; from++) {
            flow->actionOrder[from] = flow->actionOrder[from + 1];
        }
        flow->actionOrder[from] = flow->tempEntry;
    }
}

u32 ActionOrder_Proc(BattleServerFlow *flow, ActionOrderEntry *entry) {
    BattleMon *mon;
    BattleAction action;
    u32 state;

    if (!entry->done) {
        mon = entry->mon;
        action = entry->action;
        BattleServerFlow_PushFrame(flow);
        entry->done = TRUE;
        if ((flow->result != BATTLE_FLOW_RESULT_ESCAPE || action.bits.action == BATTLE_ACTION_ESCAPE) &&
            !IsFainted(mon) &&
            (action.bits.action == BATTLE_ACTION_ROTATION ||
             DoesBattleMonExist(&flow->positionPokemon, GetMonID(mon)))) {
            if (CheckCondition(mon, CONDITION_SKY_DROP) && (action.bits.action != BATTLE_ACTION_ESCAPE ||
                                                            GetRunMode(flow->mainModule) != BATTLE_RUN_MODE_FORFEIT)) {
                if (GetConditionCount(mon, 3)) {
                    ServerControl_SetMonCounter(flow, mon, 3, 0);
                }
            } else {
                ServerControl_ActionStart(flow, mon, entry->action.bits.action);
                BattleMon_SetTurnFlag(mon, 0);
                switch (action.bits.action) {
                case BATTLE_ACTION_ROTATION:
                    if (BattleSetup_GetBattleStyle(flow->mainModule) == BTL_STYLE_ROTATION) {
                        ServerControl_Rotation(flow, entry->clientId, action.change.pos);
                    }
                    break;
                case BATTLE_ACTION_FIGHT:
                    if (!flow->turnOnceFlags[0]) {
                        ServerControl_BeforeFirstFight(flow);
                        flow->turnOnceFlags[0] = TRUE;
                    }
                    flow->obedience = ServerControl_CheckObedience(flow, mon);
                    ServerControl_Fight(flow, mon, &action, entry->key & 0x3fffff);
                    break;
                case BATTLE_ACTION_ITEM:
                    if (UseBagItem(flow, mon, action.item.item, action.item.param, action.item.target) == 1 &&
                        ServerControl_EscapeCore(flow, mon, TRUE, TRUE)) {
                        flow->result = BATTLE_FLOW_RESULT_ESCAPE;
                    }
                    break;
                case BATTLE_ACTION_CHANGE:
                    ServerControl_ChangePokemon(flow, mon, action.change.slot);
                    ServerControl_AfterSwitchIn(flow);
                    break;
                case BATTLE_ACTION_ESCAPE:
                    if (ServerControl_Escape(flow, mon)) {
                        flow->result = BATTLE_FLOW_RESULT_ESCAPE;
                    }
                    break;
                case BATTLE_ACTION_RECORD_TIMEOUT:
                    flow->result = BATTLE_FLOW_RESULT_BATTLE_END;
                    break;
                case BATTLE_ACTION_SHIFT:
                    ServerControl_TripleShift(flow, mon);
                    break;
                case BATTLE_ACTION_SKIP:
                    ServerDisplay_MustRecharge(flow, mon);
                    break;
                }
                if (action.bits.action == BATTLE_ACTION_FIGHT || action.bits.action == BATTLE_ACTION_ITEM) {
                    BattleMon_SetTurnFlag(mon, 1);
                    scPut_SetContFlag(flow, mon, 0);
                }
                state = PushState(&flow->actionState, 0x845);
                ServerEvent_ActionEnd(flow, mon, action.bits.action);
                PopState(&flow->actionState, state, 0x847);
            }
        }
        BattleServerFlow_PopFrame(flow);
        return action.bits.action;
    }
    return 0;
}

void ServerControl_ActionStart(BattleServerFlow *flow, BattleMon *mon, u32 action) {
    u32 state;

    state = PushState(&flow->actionState, 0x85e);
    ServerEvent_ActionStart(flow, mon, action);
    PopState(&flow->actionState, state, 0x861);
}

void ServerEvent_ActionStart(BattleServerFlow *flow, BattleMon *mon, u32 action) {
    BattleEventVar_Push(0x86e);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_ACTION, action);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_ACTION_START);
    BattleEventVar_Pop(0x872);
}

void ServerEvent_ActionEnd(BattleServerFlow *flow, BattleMon *mon, u32 action) {
    BattleEventVar_Push(0x87e);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_ACTION, action);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_ACTION_END);
    BattleEventVar_Pop(0x882);
}

u32 ServerControl_CheckObedience(BattleServerFlow *flow, BattleMon *mon) {
    PartyPkm *src;
    PlayerInfo *player;
    u32 badges;
    u16 level;
    u16 maxLevel;
    u16 rand;

    if (BattleSetup_GetBattleType(flow->mainModule) <= BTL_TYPE_TRAINER &&
        GetClientIDFromMonID(GetMonID(mon)) == GetPlayerClientID(flow->mainModule)) {
        src = GetSrcData(mon);
        player = GetPlayerInfo(flow->mainModule);
        if (GetStudioMode(flow->mainModule) != 0) {
            return OBEDIENCE_OBEYS;
        }
        if (!IsTrainerOT(src, player)) {
            badges = GetBadgeCount(flow->mainModule);
            if (badges < 8) {
                level = GetBattleMonStat(mon, BATTLEMON_LEVEL);
                maxLevel = (badges + 1) * 10;
                if (level <= maxLevel) {
                    return OBEDIENCE_OBEYS;
                }
                if ((u16)BattleRandom(level + maxLevel + 1) < maxLevel) {
                    return OBEDIENCE_OBEYS;
                }
                if (CheckCondition(mon, CONDITION_SLEEP)) {
                    return OBEDIENCE_IGNORES;
                }
                rand = BattleRandom(256);
                if (rand < level - maxLevel && !ServerEvent_CheckSleepPrevented(flow, mon)) {
                    return OBEDIENCE_NAPS;
                }
                rand -= level - maxLevel;
                if (rand < level - maxLevel) {
                    return OBEDIENCE_HURTS_ITSELF;
                }
                return OBEDIENCE_IGNORES;
            }
        }
    }
    return OBEDIENCE_OBEYS;
}

BOOL ServerEvent_CheckSleepPrevented(BattleServerFlow *flow, BattleMon *mon) {
    BOOL result;

    BattleEventVar_Push(0x8e0);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, 0);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_SLEEP_PREVENTED);
    result = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    BattleEventVar_Pop(0x8e5);
    return result;
}

BOOL ActionOrder_InterruptProc(BattleServerFlow *flow, u8 monId, u8 targetId) {
    ActionOrderEntry *entry;

    entry = ActionOrder_SearchByMonID(flow, monId);
    if (entry != NULL) {
        if (entry->done && BattleAction_GetAction(&entry->action) == BATTLE_ACTION_ROTATION) {
            entry = ActionOrder_SearchNextByMonID(flow, entry, monId);
        }
        if (!entry->done) {
            if (GetEncoreReplacementMove(entry->mon, &entry->action)) {
                return FALSE;
            }
            if (BattleAction_GetAction(&entry->action) == BATTLE_ACTION_ROTATION) {
                return FALSE;
            }
            BattleAction_ChangeFightTargetPosition(&entry->action, GetBattlePosition(&flow->positionPokemon, targetId));
            ActionOrder_Proc(flow, entry);
            return TRUE;
        }
    }
    return FALSE;
}

// Function names from swan.
BOOL ActionOrder_InterruptReserve(BattleServerFlow *flow, u8 monId) {
    ActionOrderEntry *entry;

    entry = ActionOrder_SearchByMonID(flow, monId);
    if (entry && !entry->done && ActionOrderTool_Interrupt(flow, entry, 0) >= 0) {
        return TRUE;
    }
    return FALSE;
}

BOOL ActionOrder_InterruptReserveByMove(BattleServerFlow *flow, u16 moveId) {
    u32 start;
    BOOL didInterrupt;
    ActionOrderEntry *entry;
    s32 index;

    start = 0;
    entry = ActionOrder_SearchByMoveID(flow, moveId, 0);
    didInterrupt = FALSE;
    while (entry) {
        index = ActionOrderTool_Interrupt(flow, entry, start);
        if (index < 0) {
            break;
        }
        start = index + 1;
        entry = ActionOrder_SearchByMoveID(flow, moveId, (u8)start);
        didInterrupt = TRUE;
    }
    return didInterrupt;
}

BOOL ActionOrder_SendToLast(BattleServerFlow *flow, u8 monId) {
    ActionOrderEntry *entry;

    entry = ActionOrder_SearchByMonID(flow, monId);
    if (entry && !entry->done) {
        ActionOrderTool_SendToLast(flow, entry);
        return TRUE;
    }
    return FALSE;
}

void ActionOrder_ForceDone(BattleServerFlow *flow, u8 monId) {
    ActionOrderEntry *entry;

    entry = ActionOrder_SearchByMonID(flow, monId);
    if (entry) {
        entry->done = 1;
    }
}

void BattleMoveEffectState_Init(BattleMoveEffectState *targets) {
    targets->animMove = 0;
    targets->position1 = BATTLE_POSITION_NONE;
    targets->pos2 = BATTLE_POSITION_NONE;
    targets->index = 0;
    targets->enabled = FALSE;
    targets->animShown = 0;
}

void BattleMoveEffectState_SetTargets(BattleMoveEffectState *targets, BattleServerFlow *flow, BattleMon *mon,
                                      BattleMonSet *monSet) {
    u32 count;

    count = BattleMonSet_GetCountMax(monSet);
    targets->position1 = GetBattlePosition(&flow->positionPokemon, GetMonID(mon));
    targets->pos2 = BATTLE_POSITION_NONE;
    targets->enabled = FALSE;
    targets->animShown = 0;
    if (count == 1 && BattleMonSet_GetCount(monSet)) {
        targets->pos2 = GetBattlePosition(&flow->positionPokemon, GetMonID(BattleMonSet_Get(monSet, 0)));
    }
}

void BattleFlowMonIter_Init(BattleFlowMonIter *iter, BattleServerFlow *flow) {
    u8 clientId;
    BattleServerClient *client;
    u8 i;

    clientId = 0;
    iter->clientId = 0;
    iter->index = clientId;
    iter->done = TRUE;
    iter->rotation = clientId;
    for (; clientId < 4; clientId++) {
        client = BattleServer_GetClientNoCheck(flow->server, clientId);
        if (client != NULL) {
            for (i = 0; i < client->numberCoverPosition; i++) {
                if (BattleFlow_IsMonAlive(GetBattleMonFromParty(client->party, i))) {
                    iter->clientId = clientId;
                    iter->done = FALSE;
                    iter->index = i;
                    return;
                }
            }
        }
    }
}

void BattleFlowMonIter_SetRotation(BattleFlowMonIter *iter, BattleServerFlow *flow) {
    if (BattleSetup_GetBattleStyle(flow->mainModule) == BTL_STYLE_ROTATION) {
        iter->rotation = TRUE;
    }
}

BOOL BattleFlowMonIter_Next(BattleFlowMonIter *iter, BattleServerFlow *flow, BattleMon **mon) {
    BattleServerClient *client;
    u8 count;

    if (iter->done) {
        return FALSE;
    }
    *mon = BattleParty_GetMon(BattleServer_GetClient(flow->server, iter->clientId)->party, iter->index);
    iter->index++;
    while (iter->clientId < 4) {
        client = BattleServer_GetClientNoCheck(flow->server, iter->clientId);
        if (client != NULL) {
            count = !iter->rotation ? client->numberCoverPosition : 3;
            for (; iter->index < count; iter->index++) {
                if (BattleFlow_IsMonAlive(BattleParty_GetMon(client->party, iter->index))) {
                    return TRUE;
                }
            }
        }
        iter->clientId++;
        iter->index = 0;
    }
    iter->done = TRUE;
    return TRUE;
}

void ServerControl_TripleShift(BattleServerFlow *flow, BattleMon *mon) {
    u8 clientId;
    s32 slot;

    clientId = GetClientIDFromMonID(GetMonID(mon));
    slot = FindPartyMon(GetPartyData(flow->pokemonCon, clientId), mon);
    if (slot == 0 || slot == 2) {
        ServerControl_MoveCore(flow, clientId, slot, 1, 0);
        ServerDisplay_SkyDropTargetAppear(flow, mon, 0xe7);
        ServerControl_AfterMove(flow, clientId, slot, 1);
    }
}

void ServerControl_MoveCore(BattleServerFlow *handler, u8 clientId, u8 firstSlot, u8 secondSlot, u32 flag) {
    BattleParty *party;
    u8 firstPosition;
    u8 secondPosition;
    BattleMon *first;
    BattleMon *second;

    party = GetPartyData(handler->pokemonCon, clientId);
    firstPosition = GetClientBattlePosition(handler->mainModule, clientId, firstSlot);
    secondPosition = GetClientBattlePosition(handler->mainModule, clientId, secondSlot);
    BattlePositionPokemon_Swap(&handler->positionPokemon, firstPosition, secondPosition);
    BattleParty_Swap(party, firstSlot, secondSlot);
    if (!flag) {
        BattleServerCommandQueue_Put(handler->queue, SC_SWAP_POSITION, clientId, firstPosition, secondPosition);
        first = BattleParty_GetMon(party, firstSlot);
        second = BattleParty_GetMon(party, secondSlot);
        if (!IsFainted(first)) {
            BattleMon_SetTurnFlag(first, 0xc);
        }
        if (!IsFainted(second)) {
            BattleMon_SetTurnFlag(second, 0xc);
        }
    }
}

void ServerControl_AfterMove(BattleServerFlow *handler, u8 clientId, u8 firstSlot, u8 secondSlot) {
    BattleParty *party;
    BattleMon *first;
    BattleMon *second;

    party = GetPartyData(handler->pokemonCon, clientId);
    first = GetBattleMonFromParty(party, firstSlot);
    second = GetBattleMonFromParty(party, secondSlot);
    ServerControl_AfterMoveCore(handler, first);
    ServerControl_AfterMoveCore(handler, second);
}

void ServerControl_AfterMoveCore(BattleServerFlow *flow, BattleMon *mon) {
    u32 state;

    if (!IsFainted(mon)) {
        state = PushState(&flow->actionState, 0xa99);
        ServerEvent_AfterMove(flow, mon);
        PopState(&flow->actionState, state, 0xa9b);
    }
}

void ServerEvent_AfterMove(BattleServerFlow *flow, BattleMon *mon) {
    BattleEventVar_Push(0xaa8);
    BattleEventVar_SetValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_AFTER_MOVE);
    BattleEventVar_Pop(0xaab);
}

BOOL ServerControl_Escape(BattleServerFlow *flow, BattleMon *mon) {
    u8 clientId;
    u8 playerClientId;
    BOOL result;

    clientId = GetClientIDFromMonID(GetMonID(mon));
    playerClientId = GetPlayerClientID(flow->mainModule);
    result = ServerControl_EscapeSub(flow, mon, FALSE);
    if (result) {
        return TRUE;
    }
    if (clientId == playerClientId) {
        IncRecord(flow->mainModule, 0x4e);
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x49, SC_MESSAGE_ARG_END);
    } else {
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x36b, GetMonID(mon), SC_MESSAGE_ARG_END);
    }
    if (clientId == playerClientId) {
        flow->escapeAttempts++;
        if (flow->escapeAttempts > 30) {
            flow->escapeAttempts = 30;
        }
    }
    return result;
}

BOOL ServerControl_EscapeSub(BattleServerFlow *handler, BattleMon *mon, u32 flag) {
    BOOL result;
    BattleMon *enemy;
    u16 speed;
    u16 enemySpeed;
    u32 chance;

    result = FALSE;
    if (GetRunMode(handler->mainModule) == BATTLE_RUN_MODE_ESCAPE) {
        if (GetClientIDFromMonID(GetMonID(mon)) == GetPlayerClientID(handler->mainModule)) {
            result = ServerEvent_CheckSureEscape(handler, mon);
            if (result) {
                flag = TRUE;
            }
        } else {
            flag = TRUE;
        }
    } else {
        flag = TRUE;
        result = TRUE;
    }
    if (!flag) {
        enemy = GetClientMonData(handler->pokemonCon, 1, 0);
        if (enemy != NULL) {
            speed = RawBattleMonStat(mon, BATTLEMON_SPEED);
            enemySpeed = RawBattleMonStat(enemy, BATTLEMON_SPEED);
            if (speed <= enemySpeed) {
                chance = (speed << 12) / enemySpeed * 128 >> 12;
                chance += handler->escapeAttempts * 30;
                if (BattleRandom(256) >= chance) {
                    return FALSE;
                }
            }
        }
    }
    return ServerControl_EscapeCore(handler, mon, result, FALSE);
}

BOOL ServerEvent_CheckSureEscape(BattleServerFlow *flow, BattleMon *mon) {
    BOOL result;

    if (!IsFainted(mon)) {
        BattleEventVar_Push(0xb31);
        BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
        BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, 0);
        BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_SURE_ESCAPE);
        result = BattleEventVar_GetValue(BATTLE_EVAR_FLAG);
        BattleEventVar_Pop(0xb36);
        return result;
    }
    return FALSE;
}

BOOL ServerControl_EscapeCore(BattleServerFlow *flow, BattleMon *mon, BOOL sureEscape, BOOL noMessage) {
    u8 clientId;
    u8 isEnemy;
    BOOL result;
    u32 state;
    u32 state2;

    clientId = GetClientIDFromMonID(GetMonID(mon));
    if (GetRunMode(flow->mainModule) == BATTLE_RUN_MODE_ESCAPE) {
        isEnemy = !IsAllyClientID(clientId, GetPlayerClientID(flow->mainModule)) ? TRUE : FALSE;
        if (!sureEscape && !IsFainted(mon)) {
            state = PushState(&flow->actionState, 0xb58);
            result = ServerEvent_CheckEscapeBlocked(flow, mon);
            PopState(&flow->actionState, state, 0xb5a);
            if (result) {
                return FALSE;
            }
        }
        if (!flow->escapeMessageShown) {
            if (!noMessage) {
                state2 = PushState(&flow->actionState, 0xb68);
                result = ServerEvent_EscapeMessage(flow, mon);
                PopState(&flow->actionState, state2, 0xb6a);
            } else {
                result = FALSE;
            }
            if (!result) {
                if (isEnemy) {
                    if (BattleSetup_GetBattleType(flow->mainModule) == BTL_TYPE_WILD) {
                        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD_SE, 0x4b, 0x56a, GetMonID(mon),
                                                            SC_MESSAGE_ARG_END);
                    }
                } else {
                    BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD_SE, 0x48, 0x56a,
                                                        SC_MESSAGE_ARG_END);
                }
            }
            flow->escapeMessageShown = TRUE;
        }
    } else if (GetCommMode(flow->mainModule) && !flow->escapeMessageShown) {
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0xc6, SC_MESSAGE_ARG_END);
        flow->escapeMessageShown = TRUE;
    }
    BattleClientIDList_Add(&flow->clientIdList, clientId);
    return TRUE;
}

BOOL ServerEvent_CheckEscapeBlocked(BattleServerFlow *flow, BattleMon *mon) {
    BOOL result;

    BattleEventVar_Push(0xb9d);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, 0);
    Condition_CheckTrapped(flow, mon);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_ESCAPE_BLOCKED);
    result = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    BattleEventVar_Pop(0xba3);
    return result;
}

BOOL ServerEvent_EscapeMessage(BattleServerFlow *flow, BattleMon *mon) {
    BOOL result;

    BattleEventVar_Push(0xbb3);
    BattleEventVar_SetValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, 0);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_ESCAPE_MESSAGE);
    result = BattleEventVar_GetValue(BATTLE_EVAR_FLAG);
    BattleEventVar_Pop(0xbb8);
    return result;
}

void ServerControl_SwitchInCore(BattleServerFlow *flow, u8 clientId, u8 pos, u8 slot) {
    BattleParty *party;
    BattleMon *mon;
    u8 monId;

    party = GetPartyData(flow->pokemonCon, clientId);
    BattleServerCommandQueue_Put(flow->queue, SC_OP_SETUP_ILLUSION, clientId);
    UpdatePartyIllusionDisguises(flow->mainModule, party, clientId);
    if (pos != slot) {
        BattleParty_Swap(party, pos, slot);
    }
    mon = BattleParty_GetMon(party, pos);
    monId = GetMonID(mon);
    RegisterDexMon(flow->mainModule, clientId, mon);
    AbilityEvent_AddItem(mon);
    ItemEvent_AddItem(mon);
    BattleMon_SetAppearTurn(mon, flow->turnCount);
    BattleMon_ClearForSwitchIn(mon);
    flow->switchInPending[monId] = TRUE;
    if (BattleSetup_GetBattleStyle(flow->mainModule) == BTL_STYLE_ROTATION &&
        GetClientBattlerCount(flow->mainModule, clientId) <= pos) {
        flow->switchInPending[monId] = FALSE;
    }
    BattleServerCommandQueue_Put(flow->queue, SC_OP_SEND_IN, clientId, pos, slot, (u16)flow->turnCount);
    BattlePositionPokemon_SetMon(&flow->positionPokemon, GetClientBattlePosition(flow->mainModule, clientId, pos),
                                 monId, flow->pokemonCon);
}

void ServerControl_SwitchInFillSlot(BattleServerFlow *handler, u8 target, u8 slot, u8 slotAgain, BOOL flag) {
    ServerControl_SwitchInCore(handler, target, slot, slotAgain);
    BattleServerCommandQueue_Put(handler->queue, SC_SEND_OUT, target, slot, slotAgain, (u8)flag);
}

BOOL ServerControl_AfterSwitchIn(BattleServerFlow *handler) {
    BOOL result;
    BattleFlowMonIter iter;
    BattleMon *mon;
    u8 monId;
    BattleMonSet *monSet;
    u32 state;

    result = FALSE;
    monSet = &handler->switchedInMons;
    BattleMonSet_Clear(monSet);
    BattleFlowMonIter_Init(&iter, handler);
    while (BattleFlowMonIter_Next(&iter, handler, &mon)) {
        monId = GetMonID(mon);
        if (handler->switchInPending[monId]) {
            BattleMonSet_Add(monSet, mon);
            handler->switchInPending[monId] = FALSE;
        }
    }
    SortBySpeed(monSet, handler);
    state = PushState(&handler->actionState, 0xc28);
    ServerEvent_MemberInPrevious(handler);
    if (BattleHandler_Result(handler)) {
        result = TRUE;
    }
    PopState(&handler->actionState, state, 0xc2e);
    BattleMonSet_ResetIndex(monSet);
    while ((mon = BattleMonSet_GetNext(monSet)) != NULL) {
        state = PushState(&handler->actionState, 0xc34);
        ServerEvent_MemberIn(handler, mon);
        if (BattleHandler_Result(handler)) {
            result = TRUE;
        }
        PopState(&handler->actionState, state, 0xc3a);
    }
    state = PushState(&handler->actionState, 0xc3d);
    ServerEvent_MemberInComplete(handler);
    if (BattleHandler_Result(handler)) {
        result = TRUE;
    }
    PopState(&handler->actionState, state, 0xc43);
    return result;
}

void ServerEvent_MemberIn(BattleServerFlow *flow, BattleMon *mon) {
    BattleEventVar_Push(0xc53);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_MEMBER_IN);
    BattleEventVar_Pop(0xc56);
}

void ServerEvent_AbilityMemberIn(BattleServerFlow *flow, BattleMon *mon) {
    BattleEventVar_Push(0xc65);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEvent_CallFactorHandlers(flow, BATTLE_EVENT_MEMBER_IN, BATTLE_EVENT_FACTOR_ABILITY);
    BattleEventVar_Pop(0xc68);
}

void ServerEvent_MemberInPrevious(BattleServerFlow *flow) {
    BattleEventVar_Push(0xc75);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_MEMBER_IN_PREVIOUS);
    BattleEventVar_Pop(0xc77);
}

void ServerEvent_MemberInComplete(BattleServerFlow *flow) {
    BattleEventVar_Push(0xc83);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_MEMBER_IN_COMPLETE);
    BattleEventVar_Pop(0xc85);
}

void ServerControl_RotationIn(BattleServerFlow *flow) {
    u32 state;

    state = PushState(&flow->actionState, 0xc92);
    ServerEvent_RotationIn(flow);
    PopState(&flow->actionState, state, 0xc94);
}

void ServerEvent_RotationIn(BattleServerFlow *flow) {
    BattleEventVar_Push(0xca1);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_ROTATION_IN);
    BattleEventVar_Pop(0xca3);
}

void ServerDisplay_RecallMessage(BattleServerFlow *flow, BattleMon *mon) {
    u8 monId;

    monId = GetMonID(mon);
    BattleServerCommandQueue_Put(flow->queue, SC_RECALL_MESSAGE, GetClientIDFromMonID(monId), monId);
}

void ServerControl_ChangePokemon(BattleServerFlow *flow, BattleMon *mon, u8 slot) {
    u8 clientId;
    u8 index;

    ServerDisplay_RecallMessage(flow, mon);
    if (ServerControl_SwitchOut(flow, mon, FALSE)) {
        GetPositionClientAndIndex(flow->mainModule,
                                  MonIDToBattlePosition(flow->mainModule, flow->pokemonCon, GetMonID(mon)), &clientId,
                                  &index);
        if (flow->switchCounts[clientId] < 0xff) {
            flow->switchCounts[clientId]++;
        }
        ServerControl_SwitchInFillSlot(flow, clientId, index, slot, TRUE);
    }
}

BOOL ServerControl_SwitchOut(BattleServerFlow *handler, BattleMon *mon, u8 flag) {
    u32 count;
    u32 i;

    if (!flag) {
        count = ServerEvent_InterruptSwitch(handler, mon);
        if (count != 0) {
            handler->monSwitchingOut = TRUE;
            for (i = 0; i < count; i++) {
                ActionOrder_InterruptProc(handler, handler->interruptMonIds[i], GetMonID(mon));
                if (IsFainted(mon)) {
                    break;
                }
            }
            handler->monSwitchingOut = FALSE;
        }
    }
    if (!IsFainted(mon)) {
        ServerControl_SwitchOutCore(handler, mon, 0x26c);
        return TRUE;
    }
    return FALSE;
}

void ServerControl_SwitchOutCore(BattleServerFlow *flow, BattleMon *mon, u32 effect) {
    u8 monId;
    u8 pos;
    u32 state;

    monId = GetMonID(mon);
    pos = MonIDToBattlePosition(flow->mainModule, flow->pokemonCon, monId);
    if (pos != BATTLE_POSITION_NONE) {
        BattleServerCommandQueue_Put(flow->queue, SC_RECALL, pos, effect);
    }
    ActionOrder_ForceDone(flow, monId);
    state = PushState(&flow->actionState, 0xd0f);
    ServerControl_SwitchOutConfirm(flow, mon);
    PopState(&flow->actionState, state, 0xd11);
    ServerControl_ClearMonDependentEffects(flow, mon, FALSE);
    Clear_ForSwitch(mon);
    BattleServerCommandQueue_Put(flow->queue, SC_OP_CLEAR_FOR_SWITCH, GetMonID(mon));
    BattlePositionPokemon_RemoveMon(&flow->positionPokemon, monId);
}

void ServerControl_SwitchOutConfirm(BattleServerFlow *flow, BattleMon *mon) {
    BattleEventVar_Push(0xd24);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_SWITCH_OUT);
    BattleEventVar_Pop(0xd27);
}

u16 GetEncoreReplacementMove(BattleMon *mon, BattleAction *action) {
    u16 move;

    if (CheckCondition(mon, CONDITION_ENCORE) && action->bits.move != MOVE_STRUGGLE) {
        move = Condition_GetParam(GetConditionContinuationParam(mon, CONDITION_ENCORE));
        if (move != action->bits.move && BattleMon_GetPPOfMove(mon, move)) {
            return move;
        }
    }
    return 0;
}

void ServerControl_Fight(BattleServerFlow *flow, BattleMon *mon, BattleAction *action, u32 key) {
    BattleFlowFightWork work;
    u8 target;
    u32 previousStatus;
    u8 moveLocked;
    u8 charging;
    u8 hasDelegate;
    u8 usedMove;
    u8 moveSlot;
    u8 targetCount;
    u16 move;
    u16 actualMove;
    u16 encoreMove;

    previousStatus = BattleMon_GetSemiInvulnFlag(mon);
    BattleMoveEffectState_Init(flow->moveEffect);
    BattleFlowReactionList_Init(flow->reflectList);
    work.called.move = 0;
    work.called.target = BATTLE_POSITION_NONE;
    encoreMove = GetEncoreReplacementMove(mon, action);
    if (encoreMove) {
        BattleAction_SetFightParam(action, encoreMove,
                                   DecideMoveTargetAuto(flow->mainModule, flow->pokemonCon, mon, encoreMove));
    }
    move = action->bits.move;
    moveSlot = BattleMon_FindMoveSlot(mon, move);
    actualMove = move;
    target = action->bits.target;
    usedMove = FALSE;
    work.result = 0;
    moveLocked = CheckCondition(mon, CONDITION_MOVE_LOCK);
    charging = CheckCondition(mon, CONDITION_CHARGE);
    MoveEvent_AddItem(mon, move, key);
    ServerControl_MoveSequenceStart(flow, mon, move);
    do {
        if (ServerControl_CheckMoveFail(flow, mon, move, moveLocked || charging)) {
            break;
        }
        if (!ServerEvent_GetCalledMove(flow, mon, move, target, &work.called)) {
            ServerDisplay_MoveMessage(flow, mon, move);
            ServerEvent_GetMoveParam(flow, move, mon, flow->selectedMoveParam);
            CollectMoveTargets(flow, mon, target, flow->selectedMoveParam, flow->targets);
            ServerControl_ConsumePP(flow, mon, move, moveSlot, flow->targets);
            usedMove = TRUE;
            ServerControl_MoveFail(flow, mon, move, 0x1a);
            break;
        }
        hasDelegate = work.called.move != 0 ? TRUE : FALSE;
        if (hasDelegate) {
            ServerDisplay_MoveMessage(flow, mon, move);
            ServerDisplay_MoveAnimation(flow, mon, move, target);
            MoveEvent_AddItem(mon, work.called.move, key);
            actualMove = work.called.move;
            target = work.called.target;
        } else {
            actualMove = move;
        }
        ServerEvent_GetMoveParam(flow, move, mon, flow->selectedMoveParam);
        if (hasDelegate) {
            ServerEvent_GetMoveParam(flow, actualMove, mon, flow->moveParam);
            flow->moveParam->flags.raw |= 4;
            flow->moveParam->originalMove = move;
            if (ServerControl_CheckDelegateMoveFail(flow, mon, flow->moveParam)) {
                ServerControl_ConsumePP(flow, mon, move, moveSlot, flow->targets);
                usedMove = TRUE;
                break;
            }
        } else {
            *flow->moveParam = *flow->selectedMoveParam;
        }
        BattleMonSet_Clear(flow->targets);
        BattleMonSet_Clear(flow->liveTargets);
        CollectMoveTargets(flow, mon, target, flow->moveParam, flow->targets);
        targetCount = BattleMonSet_GetCountMax(flow->targets);
        BattleMonSet_RemoveFainted(flow->targets);
        BattleMonSet_CopyNotFainted(flow->targets, flow->liveTargets);
        BattleMonSet_SetNumberTargets(flow->liveTargets, targetCount);
        if (!moveLocked && !charging && moveSlot != 4) {
            ServerControl_ConsumePP(flow, mon, move, moveSlot, flow->targets);
            usedMove = TRUE;
        }
        ServerControl_CallMoveEvent(flow, mon, flow->selectedMoveParam, 0x22);
        ServerEvent_RewriteMoveType(flow, mon, flow->moveParam);
        if (ServerEvent_SetMoveMessage(flow, mon, move, actualMove, &flow->message)) {
            BattleHandler_SetString(flow, &flow->message);
            BattleHandler_StringClear(&flow->message);
        } else {
            ServerDisplay_MoveMessage(flow, mon, actualMove);
        }
        flow->lastUsedMove = actualMove;
        if (CheckCondition(mon, CONDITION_MICLE_BERRY)) {
            ServerControl_CureCondition(flow, mon, CONDITION_MICLE_BERRY, 0);
            BattleMon_SetTurnFlag(mon, 0xe);
        }
        if (ServerControl_CheckMoveFailLate(flow, mon, actualMove)) {
            break;
        }
        if (ServerControl_CheckDelayMove(flow, mon, actualMove, target, &work)) {
            break;
        }
        if (ServerControl_CheckPledgeCombo(flow, mon, actualMove, target)) {
            break;
        }
        BattleMoveRecord_Add(&flow->moveRecord, actualMove, flow->turnCount, GetMonID(mon));
        ServerControl_CallMoveEvent(flow, mon, flow->moveParam, 0x23);
        if (ServerControl_CheckMoveSteal(flow, mon, actualMove, flow->liveTargets, flow->stealList)) {
            ServerControl_StealMove(flow, mon, actualMove, flow->liveTargets);
        } else {
            work.result = ServerControl_ExecuteMove(flow, mon, actualMove, flow->liveTargets);
        }
    } while (0);
    BattleMon_SetTurnFlag(mon, 3);
    if (usedMove || moveLocked || actualMove == MOVE_STRUGGLE) {
        BattleMon_SetPreviousMove(mon, target, work.result, flow->moveParam->type, actualMove, move);
        BattleServerCommand_Put18(flow->queue, GetMonID(mon), target, work.result, flow->moveParam->type, actualMove,
                                  move);
    } else if (GetConditionCount(mon, 3)) {
        ServerControl_SetMonCounter(flow, mon, 3, 0);
    }
    if (previousStatus != BATTLE_SEMI_INVULN_NONE && BattleMon_GetSemiInvulnFlag(mon) != BATTLE_SEMI_INVULN_NONE) {
        ServerControl_ClearChargeState(flow, mon);
    }
    if (GetTurnFlag(mon, 0xb)) {
        BattleServerCommandQueue_Put(flow->queue, SC_SET_MON_VISIBLE, GetMonID(mon), 0);
        ServerControl_SkyDropCheckRelease(flow, mon, FALSE);
    }
    ServerControl_MoveSequenceEnd(flow, mon, actualMove, work.result);
    if (work.called.move) {
        MoveEvent_RemoveItem(mon, work.called.move);
    }
    MoveEvent_RemoveItem(mon, move);
    ServerControl_ReflectMoves(flow, actualMove);
}

BOOL ServerControl_CheckDelegateMoveFail(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param) {
    u16 move;
    u32 condition;

    move = param->move;
    condition = 0;
    if (CheckCondition(mon, CONDITION_HEAL_BLOCK) && getMoveFlag(move, 0xc)) {
        condition = 0xd;
    } else if (IsFieldEffectActive(2) && getMoveFlag(move, 9)) {
        condition = 0x14;
    }
    if (condition != 0) {
        ServerControl_MoveFail(flow, mon, move, condition);
        return TRUE;
    }
    return FALSE;
}

void ServerControl_ReflectMoves(BattleServerFlow *flow, u16 move) {
    u32 i;
    BattleMon *mon;
    BattleMon *target;
    u32 state;

    for (i = 0; i < flow->reflectList->count; i++) {
        mon = GetPokemonParam(flow->pokemonCon, flow->reflectList->monIds[i]);
        target = GetPokemonParam(flow->pokemonCon, flow->reflectList->targetIds[i]);
        if (CanPokemonBattle(mon)) {
            state = PushState(&flow->actionState, 0xe59);
            ServerEvent_ReflectMove(flow, mon, target, move);
            PopState(&flow->actionState, state, 0xe5b);
            ServerEvent_GetMoveParam(flow, move, mon, flow->moveParam);
            flow->moveParam->flags.reflected = TRUE;
            CollectMoveTargets(flow, mon, flow->reflectList->targets[i], flow->moveParam, flow->reactionTargets);
            BattleEvent_PausePersistentMoveItems(GetMonID(mon));
            MoveEvent_AddItem(mon, move, GetBattleMonStat(mon, BATTLEMON_SPEED));
            ServerControl_ExecuteMove(flow, mon, move, flow->reactionTargets);
            RemoveForce(mon, move);
            BattleEvent_ResumeMoveItems(GetMonID(mon));
        }
    }
}

void BattleFlowReactionList_Init(BattleFlowReactionList *list) {
    u32 i;

    list->count = 0;
    for (i = 0; i < 6; i++) {
        list->monIds[i] = BATTLE_MONID_NONE;
    }
}

void BattleFlowReactionList_Add(BattleFlowReactionList *list, u8 monId, u8 targetId, u8 target) {
    if (list->count < 6) {
        list->monIds[list->count] = monId;
        list->targetIds[list->count] = targetId;
        list->targets[list->count] = target;
        list->count++;
    }
}

void ServerControl_StealMove(BattleServerFlow *flow, BattleMon *attacker, u16 move, BattleMonSet *targets) {
    BattleMon *mon;
    u32 state;

    if (flow->stealList->count != 0) {
        mon = GetPokemonParam(flow->pokemonCon, flow->stealList->monIds[0]);
        state = PushState(&flow->actionState, 0xe98);
        ServerEvent_StealMove(flow, mon, attacker, move);
        PopState(&flow->actionState, state, 0xe9a);
        ServerEvent_GetMoveParam(flow, move, mon, flow->moveParam);
        CollectMoveTargets(flow, mon, flow->stealList->targets[0], flow->moveParam, flow->reactionTargets);
        if (CheckCondition(mon, CONDITION_HEAL_BLOCK) && getMoveFlag(move, 0xc)) {
            ServerDisplay_MoveFailMessage(flow, mon, move, 0xd);
            return;
        }
        MoveEvent_AddItem(mon, move, GetBattleMonStat(mon, BATTLEMON_SPEED));
        ServerControl_ExecuteMove(flow, mon, move, flow->reactionTargets);
        RemoveForce(mon, move);
    }
}

void ServerEvent_RewriteMoveType(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param) {
    BattleEventVar_Push(0xebb);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_MOVE_TYPE, param->type);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_REWRITE_MOVE_TYPE);
    param->type = BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE);
    BattleEventVar_Pop(0xec1);
}

void ServerControl_CallMoveEvent(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param, u32 event) {
    u32 state;

    state = PushState(&flow->actionState, 0xece);
    ServerEvent_CallMoveEvent(flow, mon, param, event);
    PopState(&flow->actionState, state, 0xed2);
}

void ServerEvent_CallMoveEvent(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param, u32 event) {
    BattleEventVar_Push(0xedf);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_TYPE, param->type);
    BattleEvent_CallHandlers(flow, event);
    BattleEventVar_Pop(0xee4);
}

// Moves that combine with each other when allies use them in the same turn
static const u16 sPledgeMoves[3] = { MOVE_FIRE_PLEDGE, MOVE_WATER_PLEDGE, MOVE_GRASS_PLEDGE };

BOOL ServerControl_CheckPledgeCombo(BattleServerFlow *flow, BattleMon *mon, u16 move, u8 target) {
    u32 i;
    u32 count;
    u8 monId;
    u8 partnerId;
    BattleMon *partner;
    u32 index;
    u32 minIndex;
    ActionOrderEntry *entry;
    ActionOrderEntry *found[2];

    for (i = 0; i < 3; i++) {
        if (move == sPledgeMoves[i]) {
            break;
        }
    }
    if (i != 3 && !GetTurnFlag(mon, 0xa) && !BattleMon_HasComboMove(mon)) {
        count = 0;
        monId = GetMonID(mon);
        for (i = 0; i < 3; i++) {
            if (move != sPledgeMoves[i]) {
                found[count] = ActionOrder_SearchAllyByMove(flow, sPledgeMoves[i], monId, target);
                if (found[count] != NULL) {
                    count++;
                    if (count >= 2) {
                        break;
                    }
                }
            }
        }
        if (count != 0) {
            minIndex = 6;
            partner = found[0]->mon;
            for (i = 0; i < count; i++) {
                entry = found[i];
                index = ActionOrder_GetIndex(flow, entry);
                if (index < minIndex) {
                    minIndex = index;
                    partner = entry->mon;
                }
            }
            partnerId = GetMonID(partner);
            BattleMon_SetTurnFlag(mon, 0xa);
            BattleMon_SetComboMove(partner, monId, move);
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x47a, monId, partnerId,
                                                SC_MESSAGE_ARG_END);
            ActionOrder_InterruptReserve(flow, partnerId);
            return TRUE;
        }
    }
    return FALSE;
}

// BattleHandler_Result: 0 when no handler ran, 1 when one ran and failed, 2 when one ran and succeeded
enum {
    BATTLE_HANDLER_RESULT_NONE = 0,
    BATTLE_HANDLER_RESULT_FAILED = 1,
    BATTLE_HANDLER_RESULT_SUCCEEDED = 2,
};

BOOL ServerControl_CheckDelayMove(BattleServerFlow *flow, BattleMon *mon, u16 move, u8 target,
                                  BattleFlowFightWork *work) {
    u32 state;
    BOOL result;
    u8 pos;

    state = PushState(&flow->actionState, 0xf46);
    result = ServerEvent_CheckDelayMove(flow, mon, target);
    work->result = 0;
    if (result) {
        pos = MonIDToBattlePosition(flow->mainModule, flow->pokemonCon, GetMonID(mon));
        if (BattleHandler_Result(flow) == BATTLE_HANDLER_RESULT_SUCCEEDED) {
            BattleServerCommandQueue_Put(flow->queue, SC_MOVE_ANIM, pos, target, move, 0);
            ServerControl_DelayMoveDecide(flow, mon);
            work->result = 1;
        } else {
            ServerDisplay_MoveFailed(flow, mon, move);
        }
    }
    PopState(&flow->actionState, state, 0xf59);
    return result;
}

BOOL ServerEvent_CheckDelayMove(BattleServerFlow *flow, BattleMon *mon, u8 target) {
    BOOL result;

    BattleEventVar_Push(0xf6b);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_TARGET_POSITION, target);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, 0);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_DELAY_MOVE);
    result = BattleEventVar_GetValue(BATTLE_EVAR_FLAG);
    BattleEventVar_Pop(0xf71);
    return result;
}

void ServerControl_DelayMoveDecide(BattleServerFlow *flow, BattleMon *mon) {
    u32 state;

    state = PushState(&flow->actionState, 0xf7f);
    ServerEvent_DelayMoveDecide(flow, mon);
    PopState(&flow->actionState, state, 0xf84);
}

void ServerEvent_DelayMoveDecide(BattleServerFlow *flow, BattleMon *mon) {
    BattleEventVar_Push(0xf90);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_DELAY_MOVE_DECIDE);
    BattleEventVar_Pop(0xf93);
}

void ServerControl_MoveSequenceStart(BattleServerFlow *flow, BattleMon *mon, u16 move) {
    u32 state;

    state = PushState(&flow->actionState, 0xfa1);
    ServerEvent_MoveSequenceStart(flow, mon, move);
    PopState(&flow->actionState, state, 0xfa3);
}

void ServerEvent_MoveSequenceStart(BattleServerFlow *flow, BattleMon *mon, u16 move) {
    BattleEventVar_Push(0xfb0);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, move);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_MOVE_SEQUENCE_START);
    BattleEventVar_Pop(0xfb4);
}

void ServerControl_MoveSequenceEnd(BattleServerFlow *flow, BattleMon *mon, u16 move, u8 result) {
    u32 state;

    state = PushState(&flow->actionState, 0xfc1);
    ServerEvent_MoveSequenceEnd(flow, mon, move, result);
    PopState(&flow->actionState, state, 0xfc3);
}

void ServerEvent_MoveSequenceEnd(BattleServerFlow *flow, BattleMon *mon, u16 move, u8 result) {
    BattleEventVar_Push(0xfd0);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_FLAG, result);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_MOVE_SEQUENCE_END);
    BattleEventVar_Pop(0xfd5);
}

void ServerEvent_StealMove(BattleServerFlow *flow, BattleMon *mon, BattleMon *attacker, u16 move) {
    BattleEventVar_Push(0xfe3);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, move);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_STEAL_MOVE);
    BattleEventVar_Pop(0xfe8);
}

void ServerEvent_ReflectMove(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, u16 move) {
    BattleEventVar_Push(0xff5);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(target));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, move);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, 0);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_REFLECT_MOVE);
    BattleEventVar_Pop(0xffb);
}

BOOL ServerControl_CheckMoveSteal(BattleServerFlow *flow, BattleMon *mon, u16 move, BattleMonSet *targets,
                                  BattleFlowReactionList *list) {
    u8 monId;
    u8 target;

    monId = BATTLE_MONID_NONE;
    target = BATTLE_MONID_NONE;
    ServerEvent_CheckMoveSteal(flow, mon, move, targets, &monId, &target);
    if (monId != BATTLE_MONID_NONE) {
        list->targets[0] = target != BATTLE_MONID_NONE ? GetBattlePosition(&flow->positionPokemon, target) : 6;
        list->monIds[0] = monId;
        list->count = 1;
        return TRUE;
    }
    return FALSE;
}

BOOL ServerEvent_CheckMoveSteal(BattleServerFlow *flow, BattleMon *mon, u16 move, BattleMonSet *targets, u8 *monId,
                                u8 *target) {
    u32 count;
    u32 i;

    count = BattleMonSet_GetCount(targets);
    BattleEventVar_Push(0x1038);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_TARGET_COUNT, count);
    for (i = 0; i < count; i++) {
        BattleEventVar_SetConstValue(i + BATTLE_EVAR_TARGET_1, GetMonID(BattleMonSet_Get(targets, i)));
    }
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_MON, BATTLE_MONID_NONE);
    BattleEventVar_SetValue(BATTLE_EVAR_DEFENDER, BATTLE_MONID_NONE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_MOVE_STEAL);
    *monId = BattleEventVar_GetValue(BATTLE_EVAR_MON);
    *target = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
    BattleEventVar_Pop(0x104b);
    if (*monId != BATTLE_MONID_NONE) {
        return TRUE;
    }
    return FALSE;
}

void ServerDisplay_MoveAnimation(BattleServerFlow *flow, BattleMon *mon, u16 move, u8 target) {
    BattleServerCommandQueue_Put(flow->queue, SC_MOVE_ANIM,
                                 MonIDToBattlePosition(flow->mainModule, flow->pokemonCon, GetMonID(mon)), target, move,
                                 0);
}

BOOL IsPlayerMon(BattleServerFlow *flow, BattleMon *mon) {
    if (GetClientIDFromMonID(GetMonID(mon)) == GetPlayerClientID(flow->mainModule)) {
        return TRUE;
    }
    return FALSE;
}

void ServerControl_RecordMoveUse(BattleServerFlow *flow, BattleMon *mon, u16 move) {
    if (IsPlayerMon(flow, mon)) {
        if (move == MOVE_SPLASH) {
            IncRecord(flow->mainModule, 0x49);
        } else if (move == MOVE_STRUGGLE) {
            IncRecord(flow->mainModule, 0x4a);
        }
    }
}

// What ServerControl_CheckChargeTurn tells ServerControl_ExecuteMove
enum {
    // Not returned; the switch keeps the case
    BATTLE_CHARGE_NONE = 0,
    // The charge's check or start failed, so the move doesn't run
    BATTLE_CHARGE_FAILED = 1,
    // The mon used up its charge turn, which ends without the move; the start may have failed, with the failure's
    // message shown
    BATTLE_CHARGE_TURN_USED = 2,
    // The charge's release event failed, so the move doesn't run
    BATTLE_CHARGE_RELEASE_FAILED = 3,
    // The charge was released, so the move runs
    BATTLE_CHARGE_RELEASED = 4,
};

BOOL ServerControl_ExecuteMove(BattleServerFlow *flow, BattleMon *mon, u16 move, BattleMonSet *targets) {
    s32 quality;
    u8 monId;
    BOOL success;
    BOOL isDamage;
    BOOL isDamage2;
    u32 reserved;
    u32 state;
    u32 result;

    quality = PML_MoveGetQuality(move);
    monId = GetMonID(mon);
    success = TRUE;
    isDamage = FALSE;
    isDamage2 = FALSE;
    ServerControl_RecordMoveUse(flow, mon, move);
    if (getMoveFlag(move, 1)) {
        switch (ServerControl_CheckChargeTurn(flow, mon, targets, move)) {
        case BATTLE_CHARGE_NONE:
            break;
        case BATTLE_CHARGE_FAILED:
            return isDamage;
        case BATTLE_CHARGE_TURN_USED:
            return success;
        case BATTLE_CHARGE_RELEASE_FAILED:
            return isDamage;
        case BATTLE_CHARGE_RELEASED:
            break;
        }
    }
    BattleMonSet_Clear(flow->damagedMons);
    reserved = SCQUE_RESERVE_Position(flow->queue, SC_MOVE_ANIM);
    BattleMoveEffectState_SetTargets(flow->moveEffect, flow, mon, targets);
    state = PushState(&flow->actionState, 0x10b8);
    result = ServerEvent_MoveExecuteStart(flow, mon, move, targets);
    PopState(&flow->actionState, state, 0x10ba);
    if (result) {
        if (!flow->moveEffect->enabled) {
            flow->moveEffect->enabled = TRUE;
        }
        if (result == 2) {
            ServerControl_PutMoveAnimation(flow, move, flow->moveEffect, reserved);
            return TRUE;
        }
    }
    switch (quality) {
    case MOVE_QUALITY_DAMAGE:
    case MOVE_QUALITY_DAMAGE_INFLICT:
    case MOVE_QUALITY_DAMAGE_LOWER_TARGET_STATS:
    case MOVE_QUALITY_DAMAGE_USER_STAT_CHANGE:
    case MOVE_QUALITY_DAMAGE_DRAIN:
        isDamage = TRUE;
        isDamage2 = TRUE;
        break;
    case MOVE_QUALITY_OHKO:
        isDamage2 = TRUE;
        break;
    }
    BattleMonSet_RemoveFainted(targets);
    ServerControl_RemoveOutOfRangeTargets(flow, flow->moveParam, mon, targets);
    ServerControl_RemoveSelfTarget(flow, mon, targets, flow->moveParam, isDamage);
    if (BattleMonSet_IsEmptyAfterTargeting(targets)) {
        if (!flow->failMessageShown) {
            ServerDisplay_MoveFailed(flow, mon, move);
        }
        success = FALSE;
    }
    if (success) {
        if (quality != MOVE_QUALITY_OHKO) {
            ServerControl_RemoveHiddenTargets(flow, flow->moveParam, mon, targets);
        }
        EffectivenessTable_Init(flow->effectivenessTable);
        if (isDamage2 || ServerEvent_CheckTypeImmunityEnabled(flow, flow->moveParam, mon)) {
            ServerControl_RemoveTypeImmuneTargets(flow, flow->moveParam, mon, targets, flow->effectivenessTable);
        }
        ServerControl_RemoveNoEffectTargets(flow, flow->moveParam, mon, targets, flow->effectivenessTable);
        if (quality != MOVE_QUALITY_OHKO) {
            ServerControl_RemoveMissedTargets(flow, flow->moveParam, mon, targets);
        }
        if (BattleMonSet_IsEmptyAfterTargeting(targets)) {
            ServerControl_MoveExecuteNoEffect(flow, monId, move);
            success = FALSE;
        } else {
            ServerControl_RemoveSubstituteTargets(flow, flow->moveParam, mon, targets, isDamage2);
            if (BattleMonSet_IsEmptyAfterTargeting(targets)) {
                ServerDisplay_MoveFailed(flow, mon, move);
                ServerControl_MoveExecuteNoEffect(flow, monId, move);
                success = FALSE;
            }
        }
    }
    if (success) {
        if (isDamage) {
            ServerControl_DamageMove(flow, flow->moveParam, mon, targets, flow->effectivenessTable, 0);
        } else {
            switch (quality) {
            case MOVE_QUALITY_STAT_CHANGE:
                ServerControl_SimpleEffect(flow, flow->moveParam, mon, targets);
                break;
            case MOVE_QUALITY_INFLICT:
                ServerControl_SimpleCondition(flow, move, mon, targets);
                break;
            case MOVE_QUALITY_INFLICT_STAT_CHANGE:
                ServerControl_StatChangeAndCondition(flow, flow->moveParam, mon, targets);
                break;
            case MOVE_QUALITY_OHKO:
                ServerControl_OHKO(flow, flow->moveParam, mon, targets);
                break;
            case MOVE_QUALITY_FORCE_SWITCH:
                ServerControl_ForceSwitch(flow, move, mon, targets);
                break;
            case MOVE_QUALITY_HEAL:
                ServerControl_SimpleRecover(flow, move, mon, targets);
                break;
            case MOVE_QUALITY_FIELD:
                ServerControl_FieldEffect(flow, flow->moveParam, mon);
                break;
            case MOVE_QUALITY_SIDE:
            case MOVE_QUALITY_SPECIAL:
                ServerControl_UncategorizedMove(flow, flow->moveParam, mon, targets);
                break;
            }
        }
        if (flow->moveEffect->enabled) {
            if (!flow->moveEffect->animShown) {
                ServerControl_PutMoveAnimation(flow, move, flow->moveEffect, reserved);
            }
            BattleMoveRecord_MarkLastSucceeded(&flow->moveRecord);
            if (!IsFainted(mon) && getMoveFlag(move, 2)) {
                scPut_SetContFlag(flow, mon, 0xc);
            }
            ServerControl_MoveExecuteEffective(flow, monId, move);
        } else {
            ServerControl_MoveExecuteNoEffect(flow, monId, move);
            success = FALSE;
        }
    } else if (flow->moveEffect->enabled) {
        ServerControl_PutMoveAnimation(flow, move, flow->moveEffect, reserved);
    }
    ServerControl_MoveExecuteEnd(flow, monId, move);
    ServerControl_CheckFainted(flow, mon);
    return success;
}

void ServerControl_RemoveOutOfRangeTargets(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                           BattleMonSet *targets) {
    BattleMon *target;

    BattleMonSet_ResetIndex(targets);
    while ((target = BattleMonSet_GetNext(targets)) != NULL) {
        if (IsTargetOutOfRange(flow, mon, target, param->move)) {
            BattleMonSet_Remove(targets, target);
            ServerDisplay_MoveAvoided(flow, target, param->move);
            flow->failMessageShown = TRUE;
        }
    }
}

void ServerControl_RemoveSelfTarget(BattleServerFlow *flow, BattleMon *mon, BattleMonSet *targets,
                                    BattleFlowMoveParam *param, BOOL flag) {
    BattleMon *target;

    if (BattleMonSet_GetCountMax(targets) == 1) {
        target = BattleMonSet_Get(targets, 0);
        if (target != NULL && GetMonID(target) == GetMonID(mon) && param->targetType != MOVE_TARGET_USER &&
            (GetTurnFlag(mon, 0xc) || flag)) {
            BattleMonSet_Remove(targets, target);
        }
    }
}

BOOL ServerEvent_CheckTypeImmunityEnabled(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon) {
    BOOL result;

    BattleEventVar_Push(0x11a4);
    BattleEventVar_SetValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetValue(BATTLE_EVAR_MOVE, param->move);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, 0);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_TYPE_IMMUNITY_ENABLED);
    result = BattleEventVar_GetValue(BATTLE_EVAR_FLAG);
    BattleEventVar_Pop(0x11aa);
    return result;
}

void ServerControl_RemoveSubstituteTargets(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                           BattleMonSet *targets, BOOL flag) {
    BattleMon *target;

    BattleMonSet_ResetIndex(targets);
    while ((target = BattleMonSet_GetNext(targets)) != NULL) {
        if (mon != target && IsSubstituteActive(target) && !flag && !getMoveFlag(param->move, 0xd)) {
            BattleMonSet_Remove(targets, target);
        }
    }
}

void ServerControl_MoveExecuteEffective(BattleServerFlow *flow, u8 monId, u16 move) {
    u32 state;

    state = PushState(&flow->actionState, 0x11f7);
    ServerEvent_MoveExecuteEvent(flow, monId, move, BATTLE_EVENT_MOVE_EXECUTE_EFFECTIVE);
    PopState(&flow->actionState, state, 0x11f9);
}

void ServerControl_MoveExecuteNoEffect(BattleServerFlow *flow, u8 monId, u16 move) {
    u32 state;

    state = PushState(&flow->actionState, 0x1206);
    ServerEvent_MoveExecuteEvent(flow, monId, move, BATTLE_EVENT_MOVE_EXECUTE_NO_EFFECT);
    PopState(&flow->actionState, state, 0x1208);
}

void ServerControl_MoveExecuteEnd(BattleServerFlow *flow, u8 monId, u16 move) {
    u32 state;

    state = PushState(&flow->actionState, 0x1215);
    ServerEvent_MoveExecuteEvent(flow, monId, move, BATTLE_EVENT_MOVE_EXECUTE_END);
    PopState(&flow->actionState, state, 0x1217);
}

void ServerEvent_MoveExecuteEvent(BattleServerFlow *flow, u8 monId, u16 move, u32 event) {
    BattleEventVar_Push(0x1224);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, monId);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, move);
    BattleEvent_CallHandlers(flow, event);
    BattleEventVar_Pop(0x1228);
}

BOOL IsGuaranteedHit(BattleServerFlow *flow, BattleMon *attacker, BattleMon *defender) {
    u8 lockedId;

    if (BattlePositionPokemon_IsMonAtActivePosition(&flow->positionPokemon, flow->mainModule, GetMonID(attacker)) &&
        GetBattleMonStat(attacker, BATTLEMON_EFFECTIVE_ABILITY) == ABILITY_NO_GUARD) {
        return TRUE;
    }
    if (BattlePositionPokemon_IsMonAtActivePosition(&flow->positionPokemon, flow->mainModule, GetMonID(defender)) &&
        GetBattleMonStat(defender, BATTLEMON_EFFECTIVE_ABILITY) == ABILITY_NO_GUARD) {
        return TRUE;
    }
    if (CheckCondition(attacker, CONDITION_ALWAYS_HIT)) {
        return TRUE;
    }
    if (CheckCondition(attacker, CONDITION_LOCK_ON)) {
        lockedId = GetDisabledMove(attacker, CONDITION_LOCK_ON);
        if (lockedId == GetMonID(defender)) {
            return TRUE;
        }
    }
    return FALSE;
}

void ServerControl_RemoveTypeImmuneTargets(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                           BattleMonSet *targets, u32 *data) {
    BattleMon *target;
    BOOL hit;

    EffectivenessTable_Init(data);
    BattleMonSet_ResetIndex(targets);
    while ((target = BattleMonSet_GetNext(targets)) != NULL) {
        hit = ServerControl_CheckMoveEffectiveness(flow, mon, target, param, TRUE);
        EffectivenessTable_Set(data, GetMonID(target), hit);
        if (!hit) {
            BattleMonSet_Remove(targets, target);
            BattleServerFlow_CountEffectiveness(flow->effectivenessCounts, flow, mon, target, 0);
            if (GetClientIDFromMonID(GetMonID(mon)) == GetPlayerClientID(flow->mainModule)) {
                IncRecord(flow->mainModule, 0x4b);
            }
        }
    }
}

void ServerControl_RemoveNoEffectTargets(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                         BattleMonSet *targets, u32 *data) {
    BattleMon *target;

    BattleMonSet_ResetIndex(targets);
    while ((target = BattleMonSet_GetNext(targets)) != NULL) {
        if (!IsGuaranteedHit(flow, mon, target) &&
            ServerControl_CheckNoEffect(flow, param, mon, target, data, BATTLE_EVENT_CHECK_NO_EFFECT_1)) {
            BattleMonSet_Remove(targets, target);
        }
    }
    BattleMonSet_ResetIndex(targets);
    while ((target = BattleMonSet_GetNext(targets)) != NULL) {
        if (ServerControl_CheckNoEffect(flow, param, mon, target, data, BATTLE_EVENT_CHECK_NO_EFFECT_2)) {
            BattleMonSet_Remove(targets, target);
        }
    }
    if (getMoveFlag(param->move, 3)) {
        BattleMonSet_ResetIndex(targets);
        while ((target = BattleMonSet_GetNext(targets)) != NULL) {
            if (GetTurnFlag(target, 7) && !ServerEvent_CheckProtectBreak(flow, mon, target, param->move)) {
                BattleMonSet_Remove(targets, target);
                BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x20b, GetMonID(target),
                                                    SC_MESSAGE_ARG_END);
            }
        }
    }
    BattleMonSet_ResetIndex(targets);
    while ((target = BattleMonSet_GetNext(targets)) != NULL) {
        if (ServerControl_CheckNoEffect(flow, param, mon, target, data, BATTLE_EVENT_CHECK_NO_EFFECT_3)) {
            BattleMonSet_Remove(targets, target);
        }
    }
}

BOOL ServerControl_CheckNoEffect(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon, BattleMon *target,
                                 u32 *data, u32 event) {
    u32 state;
    BOOL result;
    BOOL silent;

    state = PushState(&flow->actionState, 0x12c0);
    silent = FALSE;
    result = ServerEvent_CheckNoEffect(flow, param, event, mon, target, data, &flow->message, &silent);
    if (result) {
        if (BattleHandler_StringIsEnabled(&flow->message)) {
            BattleHandler_SetString(flow, &flow->message);
            BattleHandler_StringClear(&flow->message);
        } else if (BattleHandler_Result(flow) == BATTLE_HANDLER_RESULT_NONE && !silent) {
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0xd2, GetMonID(target),
                                                SC_MESSAGE_ARG_END);
        }
    }
    PopState(&flow->actionState, state, 0x12da);
    return result;
}

BOOL ServerEvent_CheckNoEffect(BattleServerFlow *flow, BattleFlowMoveParam *param, u32 event, BattleMon *mon,
                               BattleMon *target, u32 *data, BattleHandlerString *string, BOOL *silent) {
    u32 value;
    BOOL result;

    value = EffectivenessTable_GetValue(data, GetMonID(target));
    BattleHandler_StringClear(string);
    BattleEventVar_Push(0x12f2);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_TYPE, param->type);
    BattleEventVar_SetConstValue(BATTLE_EVAR_REFLECTED_FLAG, param->flags.reflected);
    BattleEventVar_SetConstValue(BATTLE_EVAR_STRING, (s32)string);
    BattleEventVar_SetConstValue(BATTLE_EVAR_EFFECTIVENESS, value);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_NO_EFFECT_FLAG, 0);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, 0);
    BattleEvent_CallHandlers(flow, event);
    result = BattleEventVar_GetValue(BATTLE_EVAR_NO_EFFECT_FLAG);
    *silent = BattleEventVar_GetValue(BATTLE_EVAR_FLAG);
    BattleEventVar_Pop(0x12ff);
    return result;
}

void ServerControl_RemoveHiddenTargets(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                       BattleMonSet *targets) {
    BattleMon *target;

    BattleMonSet_ResetIndex(targets);
    while ((target = BattleMonSet_GetNext(targets)) != NULL) {
        if (!IsGuaranteedHit(flow, mon, target) && ServerEvent_CheckSemiInvulnAvoid(flow, mon, target, param->move)) {
            BattleMonSet_Remove(targets, target);
            ServerDisplay_MoveAvoided(flow, target, param->move);
        }
    }
}

void ServerControl_RemoveMissedTargets(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                       BattleMonSet *targets) {
    BattleMon *target;

    if (BattleMonSet_GetCountMax(targets) != 1 || BattleMonSet_Get(targets, 0) != mon) {
        BattleMonSet_ResetIndex(targets);
        while ((target = BattleMonSet_GetNext(targets)) != NULL) {
            if (!ServerEvent_SkipAccuracyCheck(flow, mon, target, param) &&
                !ServerEvent_CheckHit(flow, mon, target, param)) {
                BattleMonSet_Remove(targets, target);
                ServerDisplay_MoveAvoided(flow, target, param->move);
            }
        }
    }
}

BOOL ServerEvent_SkipAccuracyCheck(BattleServerFlow *flow, BattleMon *mon, BattleMon *target,
                                   BattleFlowMoveParam *param) {
    BOOL result;

    BattleEventVar_Push(0x1351);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, 0);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_SKIP_ACCURACY_CHECK);
    result = BattleEventVar_GetValue(BATTLE_EVAR_FLAG);
    BattleEventVar_Pop(0x1358);
    return result;
}

BOOL IsTargetOutOfRange(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, u16 move) {
    if (BattleSetup_GetBattleStyle(flow->mainModule) == BTL_STYLE_TRIPLE) {
        u8 position1, pos2;
        if (move != 0 && getMoveFlag(move, 0xb)) {
            return FALSE;
        }
        position1 = MonIDToBattlePosition(flow->mainModule, flow->pokemonCon, GetMonID(mon));
        pos2 = MonIDToBattlePosition(flow->mainModule, flow->pokemonCon, GetMonID(target));
        if (!IsAdjacentOpponent(position1, pos2)) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL ServerEvent_CheckHit(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, BattleFlowMoveParam *param) {
    u8 ignore;
    s8 accuracy;
    u32 base;
    s8 evasion;
    u32 ratio;
    s32 stage;
    u32 chance;

    if (IsGuaranteedHit(flow, mon, target)) {
        return TRUE;
    }
    if (ServerEvent_CheckAlwaysHit(flow, mon, target, param->move)) {
        return TRUE;
    }
    if (CheckCondition(target, CONDITION_TELEKINESIS)) {
        return TRUE;
    }
    base = ServerEvent_GetMoveAccuracy(flow, mon, target, param);

    BattleEventVar_Push(0x13a6);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetRewriteOnceValue(0x4b, 0);
    BattleEventVar_SetValue(BATTLE_EVAR_ACCURACY_STAGE, GetBattleMonStat(mon, BATTLEMON_ACCURACY_STAGE));
    BattleEventVar_SetValue(BATTLE_EVAR_EVASION_STAGE, GetBattleMonStat(target, BATTLEMON_EVASION_STAGE));
    BattleEventVar_SetMulValue(BATTLE_EVAR_RATIO, 0x1000, 0x29, 0x20000);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_HIT);
    accuracy = BattleEventVar_GetValue(BATTLE_EVAR_ACCURACY_STAGE);
    evasion = BattleEventVar_GetValue(BATTLE_EVAR_EVASION_STAGE);
    ignore = BattleEventVar_GetValue(0x4b);
    if ((CheckCondition(target, CONDITION_FORESIGHT) && evasion > BATTLEMON_STAT_STAGE_NEUTRAL) || ignore) {
        evasion = BATTLEMON_STAT_STAGE_NEUTRAL;
    }
    if (GetTurnFlag(mon, 0xe)) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, 0x1333);
    }
    ratio = BattleEventVar_GetValue(BATTLE_EVAR_RATIO);
    BattleEventVar_Pop(0x13bf);

    stage = accuracy + 6 - evasion;
    if (stage < 0) {
        stage = 0;
    }
    if (stage > 12) {
        stage = 12;
    }
    chance = fixed_round(BattleCalculation_ApplyAccuracyStage((u8)base, (u8)(s8)stage), ratio);
    if (chance > 100) {
        chance = 100;
    }
    if (ReturnZero(flow->mainModule, 6)) {
        chance = 100;
    }
    return BattleRandom(100) < (u8)chance;
}

void ServerControl_PutMoveAnimation(BattleServerFlow *flow, u16 move, BattleMoveEffectState *effect, u32 reserved) {
    u32 shown = effect->animMove ? effect->animMove : move;
    BattleServerCommandQueue_PutReserved(flow->queue, (u16)reserved, SC_MOVE_ANIM, effect->position1, effect->pos2,
                                         shown, effect->index);
    effect->index = 0;
    effect->animShown = 1;
}

u32 ServerControl_CheckChargeTurn(BattleServerFlow *flow, BattleMon *mon, BattleMonSet *targets, u16 move) {
    u32 state;
    u32 result;

    if (!CheckCondition(mon, CONDITION_CHARGE)) {
        u8 pos = MonIDToBattlePosition(flow->mainModule, flow->pokemonCon, GetMonID(mon));
        if (ServerEvent_CheckChargeFail(flow, mon, targets)) {
            ServerDisplay_MoveFailed(flow, mon, move);
            return BATTLE_CHARGE_FAILED;
        }
        if (!ServerEvent_CheckChargeSkip(flow, mon, move)) {
            if (ServerControl_StartChargeTurn(flow, mon, pos, targets, move)) {
                BattleCondition cond = AddTurnCondition(2, move);
                ServerDisplay_AddCondition(flow, mon, 0x1a, cond);
            }
            return BATTLE_CHARGE_TURN_USED;
        }
        if (!ServerControl_StartChargeTurn(flow, mon, pos, targets, move)) {
            return BATTLE_CHARGE_FAILED;
        }
        state = PushState(&flow->actionState, 0x1414);
        ServerEvent_ChargeSkipFixed(flow, mon, move);
        PopState(&flow->actionState, state, 0x1416);
    }
    flow->moveEffect->index = 1;
    state = PushState(&flow->actionState, 0x141e);
    result = ServerEvent_ChargeRelease(flow, mon, targets, move);
    PopState(&flow->actionState, state, 0x1420);
    BattleMon_SetTurnFlag(mon, 0xb);
    ServerControl_ClearChargeState(flow, mon);
    return result ? BATTLE_CHARGE_RELEASED : BATTLE_CHARGE_RELEASE_FAILED;
}

BOOL ServerControl_StartChargeTurn(BattleServerFlow *flow, BattleMon *mon, u8 pos, BattleMonSet *targets, u16 move) {
    u32 state;
    BOOL result;
    BOOL failed = FALSE;
    u8 id = BATTLE_MONID_NONE;

    state = PushState(&flow->actionState, 0x1438);
    result = ServerEvent_ChargeStart(flow, mon, targets, move, &id, &failed);
    if (result) {
        u8 targetPosition = flow->targetPosition;
        if (BattleMonSet_GetCount(targets)) {
            targetPosition = GetBattlePosition(&flow->positionPokemon, GetMonID(BattleMonSet_Get(targets, 0)));
        }
        BattleServerCommandQueue_Put(flow->queue, SC_MOVE_ANIM, pos, targetPosition, move, 0);
    }
    PopState(&flow->actionState, state, 0x1445);
    if (result) {
        state = PushState(&flow->actionState, 0x1449);
        ServerEvent_ChargeStartFixed(flow, mon);
        PopState(&flow->actionState, state, 0x144b);
        if (IsSemiInvulnMove(mon)) {
            BattleServerCommandQueue_Put(flow->queue, SC_SET_MON_VISIBLE, GetMonID(mon), 1);
        }
        if (id != BATTLE_MONID_NONE) {
            BattleServerCommandQueue_Put(flow->queue, SC_SET_MON_VISIBLE, id, 1);
        }
    } else if (!failed) {
        ServerDisplay_MoveFailed(flow, mon, move);
    }
    return result;
}

void ServerControl_ClearChargeState(BattleServerFlow *flow, BattleMon *mon) {
    u32 flag;
    if (CheckCondition(mon, CONDITION_CHARGE)) {
        ServerControl_CureCondition(flow, mon, CONDITION_CHARGE, 0);
        BattleMon_SetTurnFlag(mon, 0xb);
    }
    while ((flag = BattleMon_GetSemiInvulnFlag(mon)) != BATTLE_SEMI_INVULN_NONE) {
        scPut_ResetContFlag(flow, mon, flag);
    }
}

BOOL ServerControl_SkyDropCatch(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, BOOL *failed) {
    *failed = FALSE;
    if (!IsFainted(target) && !IsSubstituteActive(target) && !IsSemiInvulnMove(target)) {
        if (!GetTurnFlag(target, 7)) {
            u8 targetId = GetMonID(target);
            BattleCondition cond;

            scPut_SetContFlag(flow, attacker, 3);
            scPut_SetContFlag(flow, target, 3);
            ServerControl_SetMonCounter(flow, attacker, 4, targetId + 1);
            cond = MakeConditionDependPokemon(GetMonID(attacker));
            ServerControl_AddCondition(flow, target, attacker, 0x21, cond, FALSE, FALSE, NULL);
            return TRUE;
        }
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x20b, GetMonID(target), SC_MESSAGE_ARG_END);
        *failed = TRUE;
    }
    return FALSE;
}

void ServerControl_SkyDropCheckRelease(BattleServerFlow *flow, BattleMon *mon, BOOL flag) {
    u8 targetId = BattleFlow_GetSkyDropTarget(mon);

    if (targetId != BATTLE_MONID_NONE) {
        BattleMon *target = GetPokemonParam(flow->pokemonCon, targetId);
        if (CheckCondition(target, CONDITION_SKY_DROP)) {
            ServerControl_CureCondition(flow, target, CONDITION_SKY_DROP, 0);
            scPut_ResetContFlag(flow, target, 3);
            if (DoesBattleMonExist(&flow->positionPokemon, targetId)) {
                BattleServerCommandQueue_Put(flow->queue, SC_SET_MON_VISIBLE, targetId, 0);
                ServerDisplay_SkyDropTargetAppear(flow, target, 0x465);
            }
        }
        ServerControl_SetMonCounter(flow, mon, 4, 0);
        if (!flag && !IsFainted(mon)) {
            BattleServerCommandQueue_Put(flow->queue, SC_SET_MON_VISIBLE, GetMonID(mon), 0);
        }
    }
}

BOOL ServerControl_CheckMoveFail(BattleServerFlow *flow, BattleMon *mon, u16 move, u8 flag) {
    u32 status;
    BOOL thawedByMove = FALSE;
    u32 cause = 0;

    ServerControl_CheckWakeUp(flow, mon, move);
    status = GetBattleMonStatus(mon);
    do {
        if (status == CONDITION_SLEEP && !ServerEvent_CanUseMoveAsleep(flow, mon, move, CONDITION_SLEEP)) {
            cause = 2;
            break;
        }
        thawedByMove = ServerControl_CheckThaw(flow, mon, move);
        status = GetBattleMonStatus(mon);
        if (status == CONDITION_FREEZE && !thawedByMove) {
            cause = 4;
            break;
        }
        if (flow->obedience == OBEDIENCE_IGNORES) {
            cause = 0x16;
            break;
        }
        if (flow->obedience == OBEDIENCE_NAPS) {
            cause = 0x17;
            break;
        }
        if (!flag) {
            u8 slot = BattleMon_FindMoveSlot(mon, move);
            if (slot != 4 && GetMovePP(mon, slot) == 0) {
                cause = 1;
                break;
            }
        }
        cause = ServerEvent_CheckMoveFail(flow, mon, move, BATTLE_EVENT_CHECK_MOVE_FAIL);
        if (cause != 0) {
            break;
        }
        if (GetTurnFlag(mon, 6)) {
            cause = 7;
            break;
        }
        if (GetTurnFlag(mon, 4)) {
            cause = 6;
            break;
        }
        if (CheckCondition(mon, CONDITION_DISABLE) && move != MOVE_STRUGGLE) {
            BattleConditionCont cont = GetConditionContinuationParam(mon, CONDITION_DISABLE);
            if (move == Condition_GetParam(cont)) {
                cause = 9;
                break;
            }
        }
        if (CheckCondition(mon, CONDITION_HEAL_BLOCK) && getMoveFlag(move, 0xc)) {
            cause = 0xd;
            break;
        }
        if (IsFieldEffectActive(2) && getMoveFlag(move, 9)) {
            cause = 0x14;
            break;
        }
        if (move != MOVE_STRUGGLE) {
            if (CheckCondition(mon, CONDITION_ENCORE)) {
                u16 prev = GetPreviousMoveUsed(mon);
                if (prev != MOVE_STRUGGLE && prev != move) {
                    cause = 0x11;
                    break;
                }
            }
            if (CheckCondition(mon, CONDITION_MOVE_LOCK) && move != GetPreviousMoveID(mon)) {
                cause = 0x11;
                break;
            }
            if (CheckCondition(mon, CONDITION_TAUNT) && !PML_MoveIsDamaging(move)) {
                cause = 0xa;
                break;
            }
            if (IsFieldEffectActive(3) && FieldStatusCheckImprison(flow->pokemonCon, mon, move)) {
                cause = 0xc;
                break;
            }
        }
        if (ServerControl_CheckConfusion(flow, mon)) {
            cause = 5;
            break;
        }
        if (status == CONDITION_PARALYSIS && RollEffectChance(0x19)) {
            cause = 3;
            break;
        }
        if (ServerControl_CheckAttract(flow, mon)) {
            cause = 8;
            break;
        }
    } while (0);

    if (cause != 0) {
        ServerControl_MoveFail(flow, mon, move, cause);
        return TRUE;
    }
    if (status == CONDITION_SLEEP) {
        ServerDisplay_MoveFailMessage(flow, mon, move, 2);
        ServerDisplay_AddEffectAtPosition(flow, mon, 0x256);
    } else if (thawedByMove && status == CONDITION_FREEZE) {
        ServerControl_CureStatus(flow, mon, status, FALSE);
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x12f, GetMonID(mon), move,
                                            SC_MESSAGE_ARG_END);
    }
    return FALSE;
}

BOOL ServerControl_CheckMoveFailLate(BattleServerFlow *flow, BattleMon *mon, u16 move) {
    u32 cause;
    if (move != MOVE_STRUGGLE) {
        cause = ServerEvent_CheckMoveFail(flow, mon, move, BATTLE_EVENT_CHECK_MOVE_FAIL_LATE);
        if (cause != 0) {
            ServerControl_MoveFail(flow, mon, move, cause);
            return TRUE;
        }
    }
    return FALSE;
}

BOOL ServerEvent_CanUseMoveAsleep(BattleServerFlow *flow, BattleMon *mon, u16 move, u32 status) {
    BOOL result;
    BattleEventVar_Push(0x15b1);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_FAIL_CAUSE, status);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, move);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, 0);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CAN_USE_MOVE_ASLEEP);
    result = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    BattleEventVar_Pop(0x15b8);
    return result;
}

u32 ServerEvent_CheckMoveFail(BattleServerFlow *flow, BattleMon *mon, u16 move, u32 event) {
    u32 cause;
    BattleEventVar_Push(0x15cb);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_CAUSE, 0);
    BattleEvent_CallHandlers(flow, event);
    cause = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_CAUSE);
    BattleEventVar_Pop(0x15d1);
    return cause;
}

BOOL ServerControl_CheckConfusion(BattleServerFlow *flow, BattleMon *mon) {
    if (flow->obedience == OBEDIENCE_HURTS_ITSELF) {
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0xbc, GetMonID(mon), SC_MESSAGE_ARG_END);
        return TRUE;
    }
    if (CheckCondition(mon, CONDITION_CONFUSION)) {
        if (BattleMon_TickConfusion(mon)) {
            ServerControl_CureCondition(flow, mon, CONDITION_CONFUSION, 0);
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x15f, GetMonID(mon), SC_MESSAGE_ARG_END);
            return FALSE;
        }
        ServerDisplay_Confused(flow, mon);
        return RollEffectChance(0x32);
    }
    return FALSE;
}

BOOL ServerControl_CheckAttract(BattleServerFlow *flow, BattleMon *mon) {
    if (CheckCondition(mon, CONDITION_ATTRACT)) {
        ServerDisplay_InLove(flow, mon);
        if (RollEffectChance(0x32)) {
            return TRUE;
        }
    }
    return FALSE;
}

void ServerControl_CheckWakeUp(BattleServerFlow *flow, BattleMon *mon, u16 move) {
    u32 status = GetBattleMonStatus(mon);
    if (status == CONDITION_SLEEP && BattleMon_TickSleep(mon)) {
        ServerControl_CureStatus(flow, mon, status, TRUE);
    }
}

BOOL ServerControl_CheckThaw(BattleServerFlow *flow, BattleMon *mon, u16 move) {
    u32 status = GetBattleMonStatus(mon);
    BOOL thawed = FALSE;
    BOOL thawedByMove = FALSE;
    if (status == CONDITION_FREEZE) {
        if (getMoveFlag(move, 0xa)) {
            thawedByMove = TRUE;
        } else if (RollEffectChance(0x14)) {
            thawed = TRUE;
        }
    }
    if (thawed) {
        ServerControl_CureStatus(flow, mon, status, TRUE);
    }
    return thawedByMove;
}

void ServerControl_MoveFail(BattleServerFlow *flow, BattleMon *mon, u16 move, s32 cause) {
    u32 state;

    if (cause == 5) {
        ServerControl_ConfusionDamage(flow, mon);
        if (ServerControl_CheckFainted(flow, mon) && ServerControl_CheckMatchup(flow)) {
            return;
        }
    } else {
        ServerDisplay_MoveFailMessage(flow, mon, move, cause);
        switch (cause) {
        case 2:
            ServerDisplay_AddEffectAtPosition(flow, mon, 0x256);
            break;
        case 3:
            ServerDisplay_AddEffectAtPosition(flow, mon, 0x25a);
            break;
        case 4:
            ServerDisplay_AddEffectAtPosition(flow, mon, 0x259);
            break;
        case 0x17: {
            BattleCondition cond = BattleCalculation_MakeStatusCondition(2);
            BattleServerCommandQueue_Put(flow->queue, SC_SET_MON_VISIBLE, GetMonID(mon), 0);
            ServerDisplay_AddCondition(flow, mon, 2, cond);
            ServerDisplay_AddEffectAtPosition(flow, mon, 0x256);
            break;
        }
        }
    }
    state = PushState(&flow->actionState, 0x1670);
    ServerEvent_MoveExecuteFail(flow, mon, move, cause);
    PopState(&flow->actionState, state, 0x1672);
}

void ServerDisplay_MoveFailMessage(BattleServerFlow *flow, BattleMon *mon, u16 move, u32 cause) {
    u8 monId = GetMonID(mon);

    // The move-fail causes, in the game's own numbering: this file's checks write most of the cases (1, 2, 3, 4, 6,
    // 7, 8, 9, 0xa, 0xc, 0xd, 0x14, 0x16 and 0x17), the handlers write 0xd, 0xe, 0xf, 0x13 and 0x19, and their
    // 0x1a takes the default; nothing in src writes 0xb or 0x12. The same variable carries both sets, so the
    // numbers stay as the game's until a shared header names the set
    switch (cause) {
    case 2:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x135, monId, SC_MESSAGE_ARG_END);
        break;
    case 3:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x114, monId, SC_MESSAGE_ARG_END);
        break;
    case 4:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x123, monId, SC_MESSAGE_ARG_END);
        break;
    case 6:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x16b, monId, SC_MESSAGE_ARG_END);
        break;
    case 7:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x16e, monId, SC_MESSAGE_ARG_END);
        break;
    case 8:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x150, monId, SC_MESSAGE_ARG_END);
        break;
    case 9:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x253, monId, move, SC_MESSAGE_ARG_END);
        break;
    case 0x12:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x1bd, monId, SC_MESSAGE_ARG_END);
        break;
    case 0xa:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x23b, monId, move, SC_MESSAGE_ARG_END);
        break;
    case 0xb:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x244, monId, move, SC_MESSAGE_ARG_END);
        break;
    case 0xc:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x24d, monId, move, SC_MESSAGE_ARG_END);
        break;
    case 0xd:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x37a, monId, move, SC_MESSAGE_ARG_END);
        break;
    case 0xe:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x37d, monId, SC_MESSAGE_ARG_END);
        break;
    case 0xf:
        BattleServerCommandQueue_Put(flow->queue, SC_ABILITY_POPUP_IN, monId);
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x1c3, monId, SC_MESSAGE_ARG_END);
        BattleServerCommandQueue_Put(flow->queue, SC_ABILITY_POPUP_OUT, monId);
        break;
    case 0x14:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x43e, monId, move, SC_MESSAGE_ARG_END);
        break;
    case 0x16:
        if (CheckCondition(mon, CONDITION_SLEEP)) {
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0xc2, monId, SC_MESSAGE_ARG_END);
        } else {
            u8 index = BattleRandom(4);
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0xbc + index, monId, SC_MESSAGE_ARG_END);
        }
        break;
    case 0x17:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0xc1, monId, SC_MESSAGE_ARG_END);
        break;
    case 1:
        ServerDisplay_MoveMessage(flow, mon, move);
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x52, monId, SC_MESSAGE_ARG_END);
        break;
    case 0x13:
    case 0x19:
        break;
    default:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x47, monId, SC_MESSAGE_ARG_END);
        break;
    }
}

void ServerControl_SetMonCounter(BattleServerFlow *flow, BattleMon *mon, u32 counter, u8 value) {
    BattleServerCommandQueue_Put(flow->queue, SC_OP_SET_COUNTER, GetMonID(mon), (u8)counter, value);
    COUNTER_Set(mon, counter, value);
}

void ServerControl_ConsumePP(BattleServerFlow *flow, BattleMon *mon, u16 move, u8 moveSlot, BattleMonSet *targets) {
    u8 amount = ServerEvent_CalculationPPDecrement(flow, mon, moveSlot, move, targets);
    ServerControl_DecrementPP(flow, mon, moveSlot, amount);
}

u32 ServerEvent_CalculationPPDecrement(BattleServerFlow *flow, BattleMon *mon, u8 moveSlot, u16 move,
                                       BattleMonSet *targets) {
    u32 amount;
    BattleMon *target;
    u32 i;

    BattleEventVar_Push(0x16ff);
    i = 0;
    BattleEventVar_SetConstValue(BATTLE_EVAR_TARGET_COUNT, BattleMonSet_GetCount(targets));
    while ((target = BattleMonSet_Get(targets, i)) != NULL) {
        BattleEventVar_SetConstValue(BATTLE_EVAR_TARGET_1 + i, GetMonID(target));
        i++;
    }
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_INDEX, moveSlot);
    BattleEventVar_SetValue(BATTLE_EVAR_AMOUNT, 1);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CALCULATION_PP_DECREMENT);
    amount = BattleEventVar_GetValue(BATTLE_EVAR_AMOUNT);
    BattleEventVar_Pop(0x1714);
    return amount;
}

BOOL ServerControl_DecrementPP(BattleServerFlow *flow, BattleMon *mon, u8 moveIndex, u8 amount) {
    u8 pp = GetMovePP(mon, moveIndex);
    if (amount >= pp) {
        amount = pp;
    }
    if (amount != 0) {
        ServerControl_DecrementPPCore(flow, mon, moveIndex, amount);
        return TRUE;
    }
    return FALSE;
}

void ServerControl_DecrementPPCore(BattleServerFlow *flow, BattleMon *mon, u8 moveIndex, u8 amount) {
    if (!ReturnZero(flow->mainModule, 5)) {
        u8 monId = GetMonID(mon);
        Move_DecrementPP(mon, moveIndex, amount);
        BattleServerCommandQueue_Put(flow->queue, SC_OP_SUBTRACT_PP, monId, moveIndex, amount);
        Move_SetUsed(mon, moveIndex);
        BattleServerCommandQueue_Put(flow->queue, SC_OP_SET_MOVE_USED, monId, moveIndex);
    }
}

void ServerControl_DamageMove(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon, BattleMonSet *targets,
                              u32 *data, u32 delayed) {
    u32 reserved;
    u32 damage = 0;
    BOOL showEffect = FALSE;

    flow->turnOnceFlags[1] = damage;
    ServerControl_DamageProcessStart(flow, mon, param);
    BattleMonSet_Clear(flow->damagedMons);
    ServerEvent_CheckMultihitHits(flow, mon, param->move, flow->hitWork);
    ServerControl_CheckDamageToRecover(flow, mon, param, targets);
    if (BattleMonSet_GetCount(targets)) {
        if (BattleFlowHitWork_IsMultiHit(flow->hitWork) && BattleMonSet_GetCountMax(targets) == 1) {
            damage = ServerControl_DamageMultiHit(flow, param, mon, targets, data);
        } else {
            damage = ServerControl_DamageAllTargets(flow, param, mon, targets, data, &reserved, delayed);
            showEffect = TRUE;
        }
        ServerControl_CalculationRecoil(flow, mon, param->move, damage);
    }
    ServerControl_DamageProcessEnd(flow, param, mon, flow->damagedMons, damage, delayed);
    if (showEffect) {
        BattleMoveEffectState *effect = flow->moveEffect;
        if (!effect->enabled) {
            effect->enabled = 1;
            effect->animShown = 1;
        }
        ServerControl_PutMoveAnimation(flow, param->move, flow->moveEffect, reserved);
    }
}

void ServerControl_CalculationDamageList(BattleServerFlow *flow, BattleMon *attacker, BattleMonSet *targets,
                                         const BattleFlowMoveParam *param, u32 *effectiveness, u32 ratio,
                                         BattleFlowDamageList *list) {
    u16 damage;
    u16 adjusted;
    u32 i;
    BattleMon *target;

    list->count = 0;
    i = 0;
    list->substituteCount = 0;
    BattleMonSet_ResetIndex(targets);
    while ((target = BattleMonSet_GetNext(targets)) != NULL) {
        list->entries[i].monId = GetMonID(target);
        list->entries[i].critical = ServerEvent_CheckCritical(flow, attacker, target, param->move);
        list->entries[i].effectiveness = EffectivenessTable_Get(effectiveness, list->entries[i].monId);
        list->entries[i].fixedDamage =
            ServerEvent_CalculationDamage(flow, attacker, target, param, list->entries[i].effectiveness, ratio,
                                          list->entries[i].critical, FALSE, &damage);
        list->entries[i].damage = damage;
        if (list->entries[i].fixedDamage) {
            list->entries[i].critical = FALSE;
            list->entries[i].effectiveness = 3;
        }
        list->entries[i].substitute = IsSubstituteActive(target);
        if (!list->entries[i].substitute) {
            adjusted = ClampDamageToHP(target, list->entries[i].damage);
            list->entries[i].endureCause = ServerEvent_CheckEndure(flow, attacker, target, 1, &adjusted);
            list->entries[i].damage = adjusted;
            list->count++;
        } else {
            list->entries[i].damage = damage;
            list->entries[i].endureCause = 0;
            list->substituteCount++;
        }
        BattleServerFlow_CountEffectiveness(flow->effectivenessCounts, flow, attacker, target,
                                            list->entries[i].effectiveness);
        i++;
    }
    list->total = i;
}

u32 BattleFlowDamageList_GetCount(const BattleFlowDamageList *list) {
    return list->total;
}

u32 BattleFlowDamageList_GetSubstituteHits(BattleServerFlow *flow, const BattleFlowDamageList *list, BattleMon **mons,
                                           u16 *damages, u32 *effectiveness, u8 *critical) {
    u32 i;
    u32 count;

    for (i = 0, count = 0; i < list->total; i++) {
        if (list->entries[i].substitute) {
            mons[count] = GetPokemonParam(flow->pokemonCon, list->entries[i].monId);
            damages[count] = list->entries[i].damage;
            effectiveness[count] = list->entries[i].effectiveness;
            critical[count] = list->entries[i].critical;
            count++;
        }
    }
    return count;
}

u32 BattleFlowDamageList_GetMons(BattleServerFlow *flow, const BattleFlowDamageList *list, BattleMon **mons) {
    u32 i;
    for (i = 0; i < list->total; i++) {
        mons[i] = GetPokemonParam(flow->pokemonCon, list->entries[i].monId);
    }
    return list->total;
}

u32 BattleFlowDamageList_GetDirectHits(BattleServerFlow *flow, const BattleFlowDamageList *list, BattleMon **mons,
                                       u16 *damages, u32 *effectiveness, u8 *critical, u8 *endureCauses) {
    u32 i;
    u32 count;

    for (i = 0, count = 0; i < list->total; i++) {
        if (!list->entries[i].substitute) {
            mons[count] = GetPokemonParam(flow->pokemonCon, list->entries[i].monId);
            damages[count] = list->entries[i].damage;
            effectiveness[count] = list->entries[i].effectiveness;
            critical[count] = list->entries[i].critical;
            endureCauses[count] = list->entries[i].endureCause;
            count++;
        }
    }
    return count;
}

u32 BattleFlowDamageList_GetTotalDamage(const BattleFlowDamageList *list) {
    u32 i;
    u32 total = 0;
    for (i = 0; i < list->total; i++) {
        total += list->entries[i].damage;
    }
    return total;
}

u32 ServerControl_DamageAllTargets(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *attacker,
                                   BattleMonSet *targets, u32 *data, u32 *reserved, u32 delayed) {
    BattleFlowDamageFlags flags;
    u32 ratio;
    u32 damage;

    if (BattleMonSet_GetCountMax(targets) == 1) {
        ratio = 0x1000;
    } else {
        ratio = 0xc00;
    }
    damage = 0;
    flags.multipleTargets = BattleMonSet_GetCount(targets) > 1;
    flags.delayed = delayed;
    BattleMonSet_CopyAllies(targets, attacker, flow->allyTargets);
    BattleMonSet_CopyOpponents(targets, attacker, flow->foeTargets);
    ServerControl_CalculationDamageList(flow, attacker, flow->allyTargets, param, data, ratio, flow->allyDamages);
    ServerControl_CalculationDamageList(flow, attacker, flow->foeTargets, param, data, ratio, flow->foeDamages);
    *reserved = SCQUE_RESERVE_Position(flow->queue, SC_MOVE_ANIM);
    if (BattleMonSet_GetCount(flow->allyTargets)) {
        damage += ServerControl_DamageList(flow, param, attacker, flow->allyTargets, flow->allyDamages, flow->hitWork,
                                           ratio, flags);
        if (damage != 0 && IsPlayerMon(flow, attacker)) {
            IncRecord(flow->mainModule, 0x4d);
        }
    }
    if (BattleMonSet_GetCount(flow->foeTargets)) {
        damage += ServerControl_DamageList(flow, param, attacker, flow->foeTargets, flow->foeDamages, flow->hitWork,
                                           ratio, flags);
    }
    return damage;
}

u32 ServerControl_DamageMultiHit(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *attacker,
                                 BattleMonSet *targets, u32 *data) {
    u32 hit;
    u32 hits;
    u32 damage = 0;
    u32 status;
    u8 targetPosition = BATTLE_POSITION_NONE;
    BattleMon *target = BattleMonSet_Get(targets, 0);

    flow->multiHitTargetId = GetMonID(target);
    if (IsBattleSceneOff(flow->mainModule)) {
        targetPosition = GetBattlePosition(&flow->positionPokemon, GetMonID(target));
        if (targetPosition != BATTLE_POSITION_NONE) {
            BattleServerCommandQueue_Put(flow->queue, SC_EFFECT_BETWEEN_POSITION,
                                         GetBattlePosition(&flow->positionPokemon, GetMonID(attacker)), targetPosition,
                                         0x27e);
        }
    }
    {
        BattleFlowDamageFlags flags = { 0 };
        for (hit = 0, hits = 0; hit < flow->hitWork->count; hit++) {
            BattleMoveEffectState *effect;

            status = GetBattleMonStatus(attacker);
            effect = flow->moveEffect;
            if (!effect->enabled) {
                effect->enabled = 1;
                effect->animShown = 1;
            }
            BattleServerCommandQueue_Put(flow->queue, SC_MOVE_ANIM, flow->moveEffect->position1, flow->moveEffect->pos2,
                                         param->move, 0);
            ServerControl_CalculationDamageList(flow, attacker, targets, param, data, FX32_ONE, flow->foeDamages);
            damage += ServerControl_DamageList(flow, param, attacker, targets, flow->foeDamages, flow->hitWork,
                                               FX32_ONE, flags);
            hits++;
            if (IsFainted(target) || IsFainted(attacker)) {
                break;
            }
            ServerControl_CheckItemReaction(flow, target, 1);
            if (GetBattleMonStatus(attacker) == CONDITION_SLEEP && status != CONDITION_SLEEP) {
                break;
            }
            if (flow->hitWork->checkEachHit && !ServerEvent_CheckHit(flow, attacker, target, param)) {
                break;
            }
        }
    }
    if (hits != 0) {
        ServerDisplay_EffectivenessMessage(flow, flow->hitWork->effectiveness);
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x20, hits, SC_MESSAGE_ARG_END);
    }
    if (IsFainted(target)) {
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0, GetMonID(target), SC_MESSAGE_ARG_END);
    }
    if (targetPosition != BATTLE_POSITION_NONE) {
        BattleServerCommandQueue_Put(flow->queue, SC_EFFECT_BY_POSITION,
                                     GetBattlePosition(&flow->positionPokemon, GetMonID(attacker)), 0x291);
    }
    flow->multiHitTargetId = BATTLE_MONID_NONE;
    return damage;
}

BOOL BattleFlowHitWork_IsFirstHit(BattleFlowHitWork *hitWork) {
    if (hitWork->hitsDone == 0) {
        return TRUE;
    }
    return FALSE;
}

u8 BattleFlowHitWork_IsMultiHit(BattleFlowHitWork *hitWork) {
    return hitWork->multiHit;
}

void BattleFlowHitWork_SetEffectiveness(BattleFlowHitWork *hitWork, u32 value) {
    if (hitWork->effectiveness == TYPE_EFFECTIVENESS_NORMAL) {
        hitWork->effectiveness = value;
    }
}

u32 ServerControl_DamageList(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *attacker,
                             BattleMonSet *monSet, BattleFlowDamageList *list, BattleFlowHitWork *hitWork, u32 ratio,
                             BattleFlowDamageFlags flags) {
    u8 total = BattleFlowDamageList_GetCount(list);
    if (total) {
        u32 damage = ServerControl_DamageListCore(flow, attacker, monSet, list, param, hitWork, ratio, flags);
        ServerControl_AfterDamage(flow, attacker, param, damage);
        return damage;
    }
    return 0;
}

u32 ServerControl_DamageListCore(BattleServerFlow *flow, BattleMon *attacker, BattleMonSet *monSet,
                                 BattleFlowDamageList *list, BattleFlowMoveParam *param, BattleFlowHitWork *hitWork,
                                 u32 ratio, BattleFlowDamageFlags flags) {
    int i;
    u8 hitCount;
    u32 total;
    u8 attackerPosition;

    attackerPosition = GetBattlePosition(&flow->positionPokemon, GetMonID(attacker));
    total = BattleFlowDamageList_GetTotalDamage(list);
    hitCount =
        BattleFlowDamageList_GetSubstituteHits(flow, list, sHitMons, sHitDamages, sHitEffectiveness, sHitCritical);
    for (i = 0; i < hitCount; i++) {
        if (IsSubstituteActive(sHitMons[i])) {
            u16 dealt = ServerControl_DamageSubstitute(flow, attacker, sHitMons[i], sHitDamages[i],
                                                       sHitEffectiveness[i], sHitCritical[i], param);
            BattleMonSet_AddDamage(flow->damagedMons, sHitMons[i], dealt, 1);
            total -= sHitDamages[i] - dealt;
        }
    }
    if (BattleFlowHitWork_IsFirstHit(hitWork)) {
        u8 count = BattleFlowDamageList_GetMons(flow, list, sHitMons);
        for (i = 0; i < count; i++) {
            ServerControl_DamageDetermine(flow, attacker, sHitMons[i], param);
        }
    }
    hitWork->hitsDone++;
    hitCount = BattleFlowDamageList_GetDirectHits(flow, list, sHitMons, sHitDamages, sHitEffectiveness, sHitCritical,
                                                  sHitEndureCauses);
    if (hitCount == 0) {
        return total;
    }
    ServerControl_BeforeDamageDisplay(flow, param, attacker, hitCount, sHitMons);
    ServerDisplay_Damage(flow, param, hitCount, sHitEffectiveness, sHitMons, sHitDamages, sHitCritical,
                         flags.multipleTargets);
    if (!BattleFlowHitWork_IsMultiHit(hitWork)) {
        ServerDisplay_EffectivenessMessageMulti(flow, hitCount, sHitEffectiveness, sHitMons, flags.multipleTargets);
    } else {
        BattleFlowHitWork_SetEffectiveness(hitWork, sHitEffectiveness[0]);
    }
    ServerDisplay_CriticalHitMessage(flow, hitCount, sHitMons, sHitCritical, flags.multipleTargets);
    for (i = 0; i < hitCount; i++) {
        BattleMonSet_AddDamage(flow->damagedMons, sHitMons[i], sHitDamages[i], 0);
        ServerControl_RecordDamage(flow, attackerPosition, attacker, sHitMons[i], param, sHitDamages[i]);
        BattleMon_SetTurnFlag(sHitMons[i], 2);
    }
    for (i = 0; i < hitCount; i++) {
        if (sHitEndureCauses[i]) {
            ServerControl_Endure(flow, sHitMons[i], sHitEndureCauses[i]);
        }
    }
    for (i = 0; i < hitCount; i++) {
        ServerControl_DamageFlinch(flow, param, attacker, sHitMons[i]);
        ServerControl_DamageDrain(flow, param, attacker, sHitMons[i], sHitDamages[i]);
        ServerControl_DamageAdditionalEffect(flow, param, attacker, sHitMons[i], sHitDamages[i], 0);
        ServerControl_DamageReaction(flow, attacker, sHitMons[i], param, sHitEffectiveness[i], sHitDamages[i],
                                     sHitCritical[i], 0);
    }
    for (i = 0; i < hitCount; i++) {
        ServerControl_CheckFainted(flow, sHitMons[i]);
    }
    ServerControl_CheckFainted(flow, attacker);
    return total;
}

void ServerControl_CheckDamageToRecover(BattleServerFlow *flow, BattleMon *attacker, BattleFlowMoveParam *param,
                                        BattleMonSet *targets) {
    BattleMon *target;

    BattleMonSet_ResetIndex(targets);
    while ((target = BattleMonSet_GetNext(targets)) != NULL) {
        if (ServerEvent_CheckDamageToRecover(flow, attacker, target, param)) {
            BattleMoveEffectState *effect;
            u32 state;

            effect = flow->moveEffect;
            if (!effect->enabled) {
                effect->enabled = 1;
            }
            state = PushState(&flow->actionState, 0x198b);
            ServerEvent_ApplyDamageToRecover(flow, attacker, target);
            PopState(&flow->actionState, state, 0x198f);
            BattleMonSet_Remove(targets, target);
        }
    }
}

void ServerDisplay_EffectivenessMessage(BattleServerFlow *flow, s32 effectiveness) {
    if (effectiveness < 3) {
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x4f, SC_MESSAGE_ARG_END);
    } else if (effectiveness > 3) {
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x4e, SC_MESSAGE_ARG_END);
    }
}

u32 ClampDamageToHP(BattleMon *mon, u32 damage) {
    u32 hp = GetBattleMonStat(mon, BATTLEMON_HP);
    if (damage > hp) {
        damage = hp;
    }
    return damage;
}

void ServerControl_DamageDetermine(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target,
                                   BattleFlowMoveParam *param) {
    u32 state = PushState(&flow->actionState, 0x19ba);
    ServerEvent_DamageDetermine(flow, attacker, target, param);
    PopState(&flow->actionState, state, 0x19be);
}

void ServerEvent_DamageDetermine(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target,
                                 BattleFlowMoveParam *param) {
    BattleEventVar_Push(0x19cd);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_TYPE, param->type);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_DAMAGE_DETERMINE);
    BattleEventVar_Pop(0x19d4);
}

u32 ServerEvent_CheckEndure(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, u32 byMove, u16 *damage) {
    u32 cause;
    int hp = GetBattleMonStat(target, BATTLEMON_HP);

    if (hp > *damage) {
        return 0;
    }
    BattleEventVar_Push(0x19ef);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetConstValue(BATTLE_EVAR_FLAG, byMove);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_ENDURE_CAUSE, 0);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_ENDURE);
    cause = BattleEventVar_GetValue(BATTLE_EVAR_ENDURE_CAUSE);
    BattleEventVar_Pop(0x19f6);
    if (cause != 0) {
        *damage = GetBattleMonStat(target, BATTLEMON_HP) - 1;
    }
    return cause;
}

// What makes a mon hang on, which the move, item and ability handlers write to BATTLE_EVAR_ENDURE_CAUSE
enum {
    BATTLE_ENDURE_CAUSE_MOVE = 1,
    BATTLE_ENDURE_CAUSE_FALSE_SWIPE = 2,
    // Focus Sash and Focus Band
    BATTLE_ENDURE_CAUSE_FOCUS_ITEM = 3,
    BATTLE_ENDURE_CAUSE_STURDY = 4,
};

void ServerControl_Endure(BattleServerFlow *flow, BattleMon *mon, u32 cause) {
    u32 state;
    u8 monId = GetMonID(mon);

    switch (cause) {
    case BATTLE_ENDURE_CAUSE_MOVE:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x202, monId, SC_MESSAGE_ARG_END);
        break;
    case BATTLE_ENDURE_CAUSE_FOCUS_ITEM:
    default:
        state = PushState(&flow->actionState, 0x1a14);
        ServerEvent_EndureUsed(flow, mon, cause);
        PopState(&flow->actionState, state, 0x1a17);
        break;
    }
}

void ServerEvent_EndureUsed(BattleServerFlow *flow, BattleMon *mon, u32 cause) {
    BattleEventVar_Push(0x1a27);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_ENDURE_USED);
    BattleEventVar_Pop(0x1a2a);
}

void ServerControl_BeforeDamageDisplay(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *attacker,
                                       u8 count, BattleMon **mons) {
    u32 state = PushState(&flow->actionState, 0x1a39);
    ServerEvent_BeforeDamageDisplay(flow, param, attacker, count, mons);
    PopState(&flow->actionState, state, 0x1a3e);
}

void ServerEvent_BeforeDamageDisplay(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *attacker, u8 count,
                                     BattleMon **mons) {
    u32 i;

    BattleEventVar_Push(0x1a4f);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_TARGET_COUNT, count);
    for (i = 0; i < count; i++) {
        BattleEventVar_SetConstValue(BATTLE_EVAR_TARGET_1 + i, GetMonID(mons[i]));
    }
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_BEFORE_DAMAGE_DISPLAY);
    BattleEventVar_Pop(0x1a57);
}

void ServerControl_RecordDamage(BattleServerFlow *flow, u8 attackerPosition, BattleMon *attacker, BattleMon *target,
                                BattleFlowMoveParam *param, u16 damage) {
    u8 attackerId = GetMonID(attacker);
    u8 targetId = GetMonID(target);
    BattleMonDamageRecord record;

    BattleMonDamageRecord_Init(&record, attackerId, attackerPosition, param->move, param->type, damage);
    BattleMon_AddDamageRecord(target, &record);
    BattleServerCommandQueue_Put(flow->queue, SC_OP_ADD_DAMAGE_RECORD, targetId, attackerId, attackerPosition,
                                 param->type, param->move, damage);
}

void ServerControl_DamageAdditionalEffect(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *attacker,
                                          BattleMon *target, u16 damage, BOOL flag) {
    switch (PML_MoveGetQuality(param->move)) {
    case MOVE_QUALITY_DAMAGE_USER_STAT_CHANGE:
        ServerEvent_DamageAddEffect(flow, param, attacker, attacker);
        break;
    case MOVE_QUALITY_DAMAGE_LOWER_TARGET_STATS:
        if (!flag) {
            ServerEvent_DamageAddEffect(flow, param, attacker, target);
        }
        break;
    case MOVE_QUALITY_DAMAGE_INFLICT:
        if (!flag) {
            ServerControl_DamageAddCondition(flow, param, attacker, target);
        }
        break;
    }
}

void ServerControl_AfterDamage(BattleServerFlow *flow, BattleMon *attacker, BattleFlowMoveParam *param, u32 damage) {
    u32 state = PushState(&flow->actionState, 0x1aa2);
    ServerEvent_AfterDamage(flow, attacker, param, damage);
    PopState(&flow->actionState, state, 0x1aa5);
}

void ServerEvent_AfterDamage(BattleServerFlow *flow, BattleMon *attacker, BattleFlowMoveParam *param, u32 damage) {
    BattleEventVar_Push(0x1ab7);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_TYPE, param->type);
    BattleEventVar_SetConstValue(BATTLE_EVAR_DAMAGE, damage);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_AFTER_DAMAGE);
    BattleEventVar_Pop(0x1abd);
}

void ServerControl_CheckItemReaction(BattleServerFlow *flow, BattleMon *mon, u32 reaction) {
    if (GetBattleMonHeldItem(mon) != 0) {
        u32 state = PushState(&flow->actionState, 0x1acc);
        ServerEvent_CheckItemReaction(flow, mon, reaction);
        PopState(&flow->actionState, state, 0x1ad2);
    }
}

void ServerEvent_CheckItemReaction(BattleServerFlow *flow, BattleMon *mon, u32 reaction) {
    BattleEventVar_Push(0x1adf);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_ITEM_REACTION, reaction);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_ITEM_REACTION);
    BattleEventVar_Pop(0x1ae3);
}

void ServerControl_DamageProcessStart(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param) {
    u32 state = PushState(&flow->actionState, 0x1aea);
    ServerEvent_DamageProcessStart(flow, mon, param);
    PopState(&flow->actionState, state, 0x1aec);
}

void ServerEvent_DamageProcessStart(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param) {
    BattleEventVar_Push(0x1afa);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_TYPE, param->type);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_DAMAGE_PROCESS_START);
    BattleEventVar_Pop(0x1b01);
}

void ServerControl_DamageProcessEnd(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                    BattleMonSet *monSet, u32 damage, u32 delayed) {
    u32 state;
    BattleMon *target;

    ServerControl_CheckFireThaw(flow, param, mon, monSet);
    state = PushState(&flow->actionState, 0x1b17);
    ServerEvent_DamageProcessEndSub(flow, mon, monSet, param, delayed, FALSE, 0x84);
    ServerEvent_DamageProcessEndSub(flow, mon, monSet, param, delayed, TRUE, 0x83);
    ServerEvent_DamageProcessEndSub(flow, mon, monSet, param, delayed, FALSE, 0x85);
    BattleMonSet_ResetIndex(monSet);
    while ((target = BattleMonSet_GetNext(monSet)) != NULL) {
        ServerControl_CheckItemReaction(flow, target, 1);
    }
    ServerEvent_DamageProcessEndSub(flow, mon, monSet, param, delayed, FALSE, 0x86);
    ServerEvent_DamageProcessEndSub(flow, mon, monSet, param, delayed, TRUE, 0x87);
    ServerEvent_DamageProcessEnd(flow, mon, monSet, param, delayed);
    PopState(&flow->actionState, state, 0x1b2b);
}

void ServerEvent_DamageProcessEndSub(BattleServerFlow *flow, BattleMon *mon, BattleMonSet *monSet,
                                     BattleFlowMoveParam *param, u32 delayed, BOOL flag, u32 event) {
    u32 value;
    u32 total;
    u32 count;
    u32 i;
    u32 hits;
    BattleMon *target;

    count = BattleMonSet_GetCount(monSet);
    total = 0;
    hits = 0;
    BattleEventVar_Push(0x1b3b);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DELAYED_FLAG, delayed);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_TYPE, param->type);
    for (i = 0; i < count; i++) {
        BOOL found;
        target = BattleMonSet_Get(monSet, i);
        if (flag) {
            found = BattleMonSet_GetHpDamage(monSet, target, &value);
        } else {
            found = BattleMonSet_GetTotalDamage(monSet, target, &value);
        }
        if (found) {
            total += value;
            BattleEventVar_SetConstValue(BATTLE_EVAR_TARGET_1 + hits, GetMonID(target));
            hits++;
        }
    }
    if (hits != 0) {
        BattleEventVar_SetConstValue(BATTLE_EVAR_TARGET_COUNT, hits);
        BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_EFFECT_BLOCKED_FLAG, 0);
        BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_SKIP_EVENT_FLAG, 0);
        BattleEventVar_SetConstValue(BATTLE_EVAR_DAMAGE, total);
        BattleEvent_CallHandlers(flow, 0x82);
        if (!BattleEventVar_GetValue(BATTLE_EVAR_SKIP_EVENT_FLAG)) {
            BattleEvent_CallHandlers(flow, event);
        }
    }
    BattleEventVar_Pop(0x1b62);
}

void ServerEvent_DamageProcessEnd(BattleServerFlow *flow, BattleMon *mon, BattleMonSet *monSet,
                                  BattleFlowMoveParam *param, u32 delayed) {
    BattleEventVar_Push(0x1b71);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DELAYED_FLAG, delayed);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_DAMAGE_PROCESS_END);
    BattleEventVar_Pop(0x1b76);
}

void ServerControl_DamageFlinch(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *attacker,
                                BattleMon *target) {
    ServerControl_FlinchCore(flow, target, ServerEvent_GetFlinchChance(flow, param->move, attacker));
}

void ServerControl_CheckFireThaw(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                 BattleMonSet *monSet) {
    BattleMon *target;

    if (param->type == TYPE_FIRE) {
        BattleMonSet_ResetIndex(monSet);
        while ((target = BattleMonSet_GetNext(monSet)) != NULL) {
            if (GetBattleMonStatus(target) == CONDITION_FREEZE && !IsSubstituteActive(target)) {
                ServerControl_CureStatus(flow, target, 3, TRUE);
            }
        }
    }
}

BOOL ServerControl_FlinchCore(BattleServerFlow *flow, BattleMon *mon, u32 chance) {
    if (GetTurnFlag(mon, 5)) {
        BattleMon_SetTurnFlag(mon, 6);
        return TRUE;
    }
    if (ServerEvent_CheckFlinch(flow, mon, chance)) {
        BattleMon_SetTurnFlag(mon, 4);
        return TRUE;
    }
    if (chance >= 100) {
        u32 state = PushState(&flow->actionState, 0x1bbd);
        ServerEvent_FlinchFail(flow, mon);
        PopState(&flow->actionState, state, 0x1bbf);
    }
    return FALSE;
}

void ServerControl_DamageDrain(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *attacker,
                               BattleMon *target, u32 damage) {
    if (PML_MoveGetQuality(param->move) == MOVE_QUALITY_DAMAGE_DRAIN) {
        if (ServerControl_DrainCore(flow, attacker, target,
                                    MultiplyValueByRatio(damage, PML_MoveGetParam(param->move, MOVE_PARAM_DRAIN)))) {
            ServerDisplay_SkyDropTargetAppear(flow, target, 0x383);
        }
    }
}

BOOL ServerControl_DrainCore(BattleServerFlow *flow, BattleMon *mon, BattleMon *source, u16 amount) {
    u32 state;
    BOOL result;

    state = PushState(&flow->actionState, 0x1c02);
    result = FALSE;
    amount = ServerEvent_CalculationDrainAmount(flow, mon, source, amount);
    if (amount != 0 && !ServerControl_RecoverHPCheckFail(flow, mon)) {
        result = ServerControl_RecoverHP(flow, mon, amount, TRUE);
    }
    PopState(&flow->actionState, state, 0x1c10);
    return result;
}

BOOL ServerEvent_CalculationDamage(BattleServerFlow *flow, BattleMon *attacker, BattleMon *defender,
                                   const BattleFlowMoveParam *param, u32 effectiveness, u32 ratio, BOOL critical,
                                   BOOL fixedRoll, u16 *damage) {
    u32 attack;
    u32 power;
    u32 category;
    BOOL fixed;
    u32 result;
    u32 value;
    u32 defense;

    category = PML_MoveGetCategory(param->move);
    fixed = FALSE;
    BattleEventVar_Push(0x1c31);
    BattleEventVar_SetConstValue(BATTLE_EVAR_EFFECTIVENESS, effectiveness);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(defender));
    BattleEventVar_SetConstValue(0x45, critical);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_TYPE, param->type);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_CATEGORY, category);
    BattleEventVar_SetValue(BATTLE_EVAR_FIXED_DAMAGE, 0);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_FIXED_DAMAGE);
    result = BattleEventVar_GetValue(BATTLE_EVAR_FIXED_DAMAGE);
    if (result != 0) {
        fixed = TRUE;
    } else {
        fx32 mod;
        u32 level;

        power = ServerEvent_GetMovePower(flow, attacker, defender, param);
        attack = ServerEvent_GetAttackPower(flow, attacker, defender, param, critical);
        defense = ServerEvent_GetTargetDefenses(flow, attacker, defender, param, critical);
        level = (u8)GetBattleMonStat(attacker, BATTLEMON_LEVEL);
        value = CalculationBaseDamage(power, attack, level, defense);
        if (ratio != FX32_ONE) {
            value = fixed_round(value, ratio);
        }
        mod = WeatherPowerMod(ServerEvent_GetWeather(flow), param->type);
        if (mod != FX32_ONE) {
            value = fixed_round(value, mod);
        }
        if (critical) {
            value *= 2;
        }
        if (!ReturnZero(flow->mainModule, 7) && BattleServerFlow_UsesDamageRoll(flow)) {
            u16 roll;
            if (fixedRoll) {
                roll = 0x55;
            } else {
                roll = 100 - BattleRandom(16);
            }
            value = value * roll / 100;
        }
        if (param->type != TYPE_NULL) {
            value = fixed_round(value, ServerEvent_SameTypeAttackBonus(flow, attacker, param->type));
        }
        value = TypeEffectivenessPowerMod(value, effectiveness);
        if (category == MOVE_CATEGORY_PHYSICAL && GetBattleMonStatus(attacker) == CONDITION_BURN &&
            GetBattleMonStat(attacker, BATTLEMON_EFFECTIVE_ABILITY) != ABILITY_GUTS) {
            value = value * 50 / 100;
        }
        if (value == 0) {
            value = 1;
        }
        BattleEventVar_SetMulValue(BATTLE_EVAR_RATIO, 0x1000, 0x29, 0x20000);
        BattleEventVar_SetValue(BATTLE_EVAR_DAMAGE, value);
        BattleEvent_CallHandlers(flow, BATTLE_EVENT_CALCULATION_DAMAGE);
        mod = BattleEventVar_GetValue(BATTLE_EVAR_RATIO);
        result = fixed_round(BattleEventVar_GetValue(BATTLE_EVAR_DAMAGE), mod);
    }
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CALCULATION_DAMAGE_END);
    BattleEventVar_Pop(0x1c9d);
    *damage = result;
    return fixed;
}

void ServerControl_CalculationRecoil(BattleServerFlow *flow, BattleMon *mon, u16 move, u32 damage) {
    BOOL forced;

    if (!IsFainted(mon)) {
        s32 recoil = ServerEvent_CalculationRecoil(flow, mon, move, damage, &forced);
        if (recoil != 0) {
            BattleHandler_StringSetup(&flow->message, 2, 0x17a);
            BattleHandler_AddArg(&flow->message, GetMonID(mon));
            if (forced || ServerControl_CheckSimpleDamageEnabled(flow, mon, recoil)) {
                ServerControl_SimpleDamageCore(flow, mon, recoil, &flow->message);
            }
        }
    }
}

BOOL ServerControl_CheckSimpleDamageEnabled(BattleServerFlow *flow, BattleMon *mon, u32 damage) {
    if (ServerEvent_CheckSimpleDamageEnabled(flow, mon, damage)) {
        return TRUE;
    }
    return FALSE;
}

BOOL ServerControl_SimpleDamageCore(BattleServerFlow *flow, BattleMon *mon, u32 damage, BattleHandlerString *string) {
    s32 change = -damage;
    if (change != 0) {
        ServerDisplay_SimpleHP(flow, mon, change, TRUE);
        BattleMon_SetTurnFlag(mon, 2);
        if (string != NULL) {
            BattleHandler_SetString(flow, string);
            BattleHandler_StringClear(string);
        }
        ServerControl_CheckItemReaction(flow, mon, 1);
        if (ServerControl_CheckFainted(flow, mon)) {
            ServerControl_CheckMatchup(flow);
            return TRUE;
        }
        return TRUE;
    }
    return FALSE;
}

BOOL ServerControl_UseHeldItem(BattleServerFlow *flow, BattleMon *mon) {
    u32 item = GetBattleMonHeldItem(mon);
    BOOL result = FALSE;

    if (DoesBattleMonExist(&flow->positionPokemon, GetMonID(mon))) {
        u32 state = PushState(&flow->actionState, 0x1cfa);
        if (!ServerEvent_CheckHeldItemFail(flow, mon, item)) {
            result = TRUE;
        }
        if (result) {
            u32 itemState;
            u32 reserved;

            reserved = SCQUE_RESERVE_Position(flow->queue, SC_USE_HELD_ITEM);
            itemState = PushStateUseItem(&flow->actionState, item, 0x1d04);
            ServerEvent_EquipItem(flow, mon);
            if (BattleHandler_Result(flow) != BATTLE_HANDLER_RESULT_SUCCEEDED) {
                result = FALSE;
            }
            PopState(&flow->actionState, itemState, 0x1d09);
            if (result) {
                BattleServerCommandQueue_PutReserved(flow->queue, reserved, SC_USE_HELD_ITEM, GetMonID(mon));
                if (ItemGetParam(item, 0x10)) {
                    ServerControl_ChangeHeldItem(flow, mon, 0, TRUE);
                }
            }
        }
        PopState(&flow->actionState, state, 0x1d16);
    }
    return result;
}

BOOL ServerEvent_CheckHeldItemFail(BattleServerFlow *flow, BattleMon *mon, u16 item) {
    BOOL failed;
    BattleEventVar_Push(0x1d29);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_ITEM, item);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, 0);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_HELD_ITEM_FAIL);
    failed = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    BattleEventVar_Pop(0x1d2f);
    return failed;
}

void ServerControl_ChangeHeldItem(BattleServerFlow *flow, BattleMon *mon, u16 item, BOOL consume) {
    u32 state;
    u16 oldItem;
    u8 monId;

    monId = GetMonID(mon);
    oldItem = GetBattleMonHeldItem(mon);

    state = PushState(&flow->actionState, 0x1d3d);
    ServerEvent_ItemSetDecide(flow, mon, item);
    PopState(&flow->actionState, state, 0x1d3f);
    if (item == 0) {
        scPut_SetContFlag(flow, mon, 0xf);
    }
    ItemEvent_RemoveItem(mon);
    BattleServerCommandQueue_Put(flow->queue, SC_OP_SET_ITEM, monId, item);
    SetItem(mon, item);
    if (item != 0) {
        ItemEvent_AddItem(mon);
    }
    state = PushState(&flow->actionState, 0x1d4d);
    ServerEvent_ItemSetFixed(flow, mon);
    PopState(&flow->actionState, state, 0x1d4f);
    if (consume) {
        ConsumeItem(mon, oldItem);
        BattleServerCommandQueue_Put(flow->queue, SC_OP_CONSUME_ITEM, monId, oldItem);
        ServerDisplay_SetTurnFlag(flow, mon, 8);
    }
}

void ServerControl_FaintPokemon(BattleServerFlow *flow, BattleMon *mon) {
    ServerDisplay_FaintPokemon(flow, mon, 0);
    ServerControl_CheckFainted(flow, mon);
}

void ServerControl_DamageAddCondition(BattleServerFlow *flow, const BattleFlowMoveParam *param, BattleMon *attacker,
                                      BattleMon *target) {
    BattleCondition value;
    u32 condition = ServerEvent_CheckMoveAddCondition(flow, param->move, attacker, target, &value);
    if (condition != 0 && !IsFainted(target)) {
        ServerControl_MoveConditionCore(flow, attacker, target, param->move, condition, value, FALSE);
    }
}

u32 ServerEvent_CheckMoveAddCondition(BattleServerFlow *flow, u16 move, BattleMon *attacker, BattleMon *target,
                                      BattleCondition *value) {
    u32 condition;
    MoveConditionParam param;
    BattleCondition result;
    u8 chance;
    u8 failed;

    condition = PML_MoveGetParam(move, MOVE_PARAM_CONDITION);
    param = PML_MoveGetConditionParam(move);
    chance = PML_MoveGetParam(move, MOVE_PARAM_CONDITION_CHANCE);
    BattleCalculation_MakeMoveCondition(param, attacker, &result);
    BattleEventVar_Push(0x1d8c);
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, move);
    BattleEventVar_SetValue(BATTLE_EVAR_CONDITION, condition);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, 0);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_CONDITION_PARAM, result.raw);
    BattleEventVar_SetValue(BATTLE_EVAR_CHANCE, chance);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_MOVE_ADD_CONDITION);
    condition = BattleEventVar_GetValue(BATTLE_EVAR_CONDITION);
    chance = BattleEventVar_GetValue(BATTLE_EVAR_CHANCE);
    failed = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    if (condition == MOVE_CONDITION_SPECIAL) {
        condition = 0;
    }
    result.raw = BattleEventVar_GetValue(BATTLE_EVAR_CONDITION_PARAM);
    BattleEventVar_Pop(0x1d9f);
    if (!failed && condition != 0) {
        BOOL hit = BattleRandom(100) < chance ? TRUE : FALSE;
        if (hit) {
            *value = result;
            return condition;
        }
        if (ReturnZero(flow->mainModule, 0)) {
            *value = result;
            return condition;
        }
    }
    return 0;
}

void ServerControl_SimpleCondition(BattleServerFlow *flow, u16 move, BattleMon *mon, BattleMonSet *targets) {
    u32 condition;
    MoveConditionParam param;
    BOOL success;
    BattleMon *target;

    condition = PML_MoveGetParam(move, MOVE_PARAM_CONDITION);
    param = PML_MoveGetConditionParam(move);
    success = FALSE;
    if (BattleMonSet_GetCount(targets)) {
        BattleMonSet_ResetIndex(targets);
        while ((target = BattleMonSet_GetNext(targets)) != NULL) {
            BattleCondition value;
            BattleCalculation_MakeMoveCondition(param, mon, &value);
            if (ServerControl_MoveConditionCore(flow, mon, target, move, condition, value, TRUE)) {
                BattleMoveEffectState *effect = flow->moveEffect;
                if (!effect->enabled) {
                    effect->enabled = 1;
                }
                success = TRUE;
            }
        }
        if (!success && !flow->failMessageShown) {
            ServerDisplay_MoveFailed(flow, mon, move);
        }
    } else {
        ServerDisplay_MoveFailed(flow, mon, move);
    }
}

BOOL ServerControl_MoveConditionCore(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, u16 move,
                                     u32 condition, BattleCondition value, BOOL flag) {
    BOOL defaultMessage;

    BattleHandler_StringClear(&flow->message);
    if (condition == MOVE_CONDITION_SPECIAL) {
        condition = ServerEvent_DecideSpecialMoveCondition(flow, attacker, target, &flow->message);
        if (condition == 0 || condition == MOVE_CONDITION_SPECIAL) {
            return FALSE;
        }
    } else {
        ServerEvent_AddMoveConditionString(flow, condition, attacker, target, &flow->message);
    }
    ServerEvent_MoveConditionContinue(flow, attacker, target, condition, &value);
    defaultMessage = BattleHandler_StringIsEnabled(&flow->message) ? FALSE : TRUE;
    if (ServerEvent_AddCondition(flow, target, attacker, condition, value, flag, defaultMessage)) {
        if (!defaultMessage) {
            BattleHandler_SetString(flow, &flow->message);
            BattleHandler_StringClear(&flow->message);
        }
        return TRUE;
    }
    return FALSE;
}

u32 ServerEvent_DecideSpecialMoveCondition(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target,
                                           BattleHandlerString *string) {
    u32 condition;
    BattleEventVar_Push(0x1e11);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetConstValue(BATTLE_EVAR_STRING, (s32)string);
    BattleEventVar_SetValue(BATTLE_EVAR_CONDITION, 0);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_DECIDE_SPECIAL_MOVE_CONDITION);
    condition = BattleEventVar_GetValue(BATTLE_EVAR_CONDITION);
    BattleEventVar_Pop(0x1e18);
    return condition;
}

void ServerEvent_AddMoveConditionString(BattleServerFlow *flow, u32 condition, BattleMon *attacker, BattleMon *target,
                                        BattleHandlerString *string) {
    BattleEventVar_Push(0x1e28);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetConstValue(BATTLE_EVAR_STRING, (s32)string);
    BattleEventVar_SetConstValue(BATTLE_EVAR_CONDITION, condition);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_ADD_MOVE_CONDITION_STRING);
    BattleEventVar_Pop(0x1e2e);
}

void ServerEvent_MoveConditionContinue(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, u32 condition,
                                       BattleCondition *value) {
    BattleEventVar_Push(0x1e3e);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetConstValue(BATTLE_EVAR_CONDITION, condition);
    BattleEventVar_SetValue(BATTLE_EVAR_CONDITION_PARAM, value->raw);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_MOVE_CONDITION_CONTINUE);
    value->raw = BattleEventVar_GetValue(BATTLE_EVAR_CONDITION_PARAM);
    BattleEventVar_Pop(0x1e45);
}

BOOL ServerEvent_AddCondition(BattleServerFlow *flow, BattleMon *target, BattleMon *attacker, u32 condition,
                              BattleCondition value, BOOL flag, BOOL defaultMessage) {
    if (!ServerControl_AddConditionCheckFail(flow, target, attacker, condition, value, 0, flag)) {
        ServerControl_AddCondition(flow, target, attacker, condition, value, defaultMessage, FALSE, NULL);
        return TRUE;
    }
    return FALSE;
}

BOOL ServerControl_AddConditionCheckFail(BattleServerFlow *flow, BattleMon *target, BattleMon *attacker, u32 condition,
                                         BattleCondition value, u8 overwrite, BOOL showFail) {
    u32 state;
    BOOL failed;
    u32 cause = AddConditionCheckFailOverwrite(flow, target, condition, value, overwrite);

    if (cause != 0) {
        if (showFail) {
            AddConditionCheckFailStandard(flow, target, cause, condition);
        }
        return TRUE;
    }
    state = PushState(&flow->actionState, 0x1e73);
    failed = ServerEvent_MoveConditionCheckFail(flow, attacker, target, condition);
    if (failed && showFail) {
        ServerEvent_AddConditionFailed(flow, target, attacker, condition);
        flow->failMessageShown = 1;
    }
    PopState(&flow->actionState, state, 0x1e80);
    return failed;
}

// What stops a condition from being added, which AddConditionCheckFailOverwrite returns and
// AddConditionCheckFailStandard shows a message for
enum {
    // The mon already has the condition
    BATTLE_ADD_CONDITION_FAIL_PRESENT = 1,
    // The mon's type is immune to it
    BATTLE_ADD_CONDITION_FAIL_IMMUNE = 2,
    // Another status or condition keeps it away, as a major status, the sun's freeze, Yawn or Multitype
    BATTLE_ADD_CONDITION_FAIL_BLOCKED = 3,
};

u32 AddConditionCheckFailOverwrite(BattleServerFlow *flow, BattleMon *mon, s32 condition, BattleCondition value,
                                   u8 overwrite) {
    if (CheckCondition(mon, condition) && overwrite != 2) {
        return BATTLE_ADD_CONDITION_FAIL_PRESENT;
    }
    if (condition < 6 && GetBattleMonStatus(mon) != 0 && overwrite == 0) {
        return BATTLE_ADD_CONDITION_FAIL_BLOCKED;
    }
    if (ServerEvent_GetWeather(flow) == BTL_WEATHER_SUN && condition == CONDITION_FREEZE) {
        return BATTLE_ADD_CONDITION_FAIL_BLOCKED;
    }
    if (condition == CONDITION_POISON) {
        PokemonTypePair type = GetPokemonType(mon);
        if (PokemonTypePair_IsMatch(type, 8) || PokemonTypePair_IsMatch(type, 3)) {
            return BATTLE_ADD_CONDITION_FAIL_IMMUNE;
        }
    }
    if (condition == CONDITION_BURN && PokemonTypePair_IsMatch(GetPokemonType(mon), TYPE_FIRE)) {
        return BATTLE_ADD_CONDITION_FAIL_IMMUNE;
    }
    if (condition == CONDITION_FREEZE && PokemonTypePair_IsMatch(GetPokemonType(mon), TYPE_ICE)) {
        return BATTLE_ADD_CONDITION_FAIL_IMMUNE;
    }
    if (condition == CONDITION_LEECH_SEED && PokemonTypePair_IsMatch(GetPokemonType(mon), TYPE_GRASS)) {
        return BATTLE_ADD_CONDITION_FAIL_IMMUNE;
    }
    if (condition == CONDITION_YAWN && GetBattleMonStatus(mon) != 0) {
        return BATTLE_ADD_CONDITION_FAIL_BLOCKED;
    }
    if (condition == CONDITION_GASTRO_ACID && GetBattleMonStat(mon, BATTLEMON_ABILITY) == ABILITY_MULTITYPE) {
        return BATTLE_ADD_CONDITION_FAIL_BLOCKED;
    }
    return 0;
}

void ServerControl_AddCondition(BattleServerFlow *flow, BattleMon *target, BattleMon *attacker, u32 condition,
                                BattleCondition value, BOOL showMessage, BOOL skipItemReaction,
                                const BattleHandlerString *string) {
    u32 state;

    ServerDisplay_AddCondition(flow, target, condition, value);
    switch (condition) {
    case CONDITION_POISON:
        ServerDisplay_AddEffectAtPosition(flow, target, 0x257);
        break;
    case CONDITION_BURN:
        ServerDisplay_AddEffectAtPosition(flow, target, 0x258);
        break;
    case CONDITION_PARALYSIS:
        ServerDisplay_AddEffectAtPosition(flow, target, 0x25a);
        break;
    case CONDITION_FREEZE:
        ServerDisplay_AddEffectAtPosition(flow, target, 0x259);
        break;
    case CONDITION_SLEEP:
        ServerDisplay_AddEffectAtPosition(flow, target, 0x256);
        break;
    case CONDITION_CONFUSION:
        ServerDisplay_AddEffectAtPosition(flow, target, 0x25b);
        break;
    case CONDITION_ATTRACT:
        ServerDisplay_AddEffectAtPosition(flow, target, 0x25c);
        break;
    }
    if (showMessage) {
        Condition_SetAddMessage(condition, value, target, &flow->message);
        BattleHandler_SetString(flow, &flow->message);
        BattleHandler_StringClear(&flow->message);
    } else if (string != NULL) {
        BattleHandler_SetString(flow, string);
    }
    if (condition == CONDITION_FREEZE && GetBattleMonSpecies(target) == SPECIES_SHAYMIN &&
        GetBattleMonStat(target, BATTLEMON_FORM) == 1) {
        AbilityEvent_RemoveItem(target);
        ChangeForm(target, 0);
        BattleServerCommandQueue_Put(flow->queue, SC_CHANGE_FORM, GetMonID(target), 0);
        AbilityEvent_AddItem(target);
        ServerDisplay_SkyDropTargetAppear(flow, target, 0xde);
    }
    state = PushState(&flow->actionState, 0x1f10);
    if (IsBasicStatus(condition)) {
        ServerEvent_ConditionConfirmed(flow, target, attacker, condition, value);
    } else if (condition == CONDITION_GASTRO_ACID) {
        ServerEvent_GastroAcidConfirmed(flow, target);
        if (GetBattleMonStat(target, BATTLEMON_EFFECTIVE_ABILITY) == ABILITY_UNNERVE) {
            ServerControl_UnnerveAction(flow, target);
        }
    } else {
        ServerEvent_MoveStatusConfirmed(flow, target, attacker, condition);
    }
    PopState(&flow->actionState, state, 0x1f1f);
    if (!skipItemReaction) {
        ServerControl_CheckItemReaction(flow, target, 3);
    }
}

u8 ServerEvent_GetWeather(BattleServerFlow *flow) {
    u8 weather;
    BOOL suppressed;

    BattleEventVar_Push(0x1f33);
    weather = 0;
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, 0);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_GET_WEATHER);
    suppressed = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    BattleEventVar_Pop(0x1f37);
    if (!suppressed) {
        weather = GetFieldWeather();
    }
    return weather;
}

fx32 ServerEvent_GetWeightRatio(BattleServerFlow *flow, BattleMon *mon) {
    fx32 ratio;
    BattleEventVar_Push(0x1f4d);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetMulValue(BATTLE_EVAR_RATIO, 0x1000, 0x19a, 0x20000);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_GET_WEIGHT_RATIO);
    ratio = BattleEventVar_GetValue(BATTLE_EVAR_RATIO);
    BattleEventVar_Pop(0x1f52);
    return ratio;
}

BOOL ServerEvent_MoveConditionCheckFail(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, u32 condition) {
    BOOL failed;
    BattleEventVar_Push(0x1f65);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, attacker != NULL ? GetMonID(attacker) : BATTLE_MONID_NONE);
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetConstValue(BATTLE_EVAR_CONDITION, condition);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, 0);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_MOVE_CONDITION_CHECK_FAIL);
    failed = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    BattleEventVar_Pop(0x1f6c);
    return failed;
}

void ServerEvent_AddConditionFailed(BattleServerFlow *flow, BattleMon *target, BattleMon *attacker, u32 condition) {
    BattleEventVar_Push(0x1f7a);
    BattleEventVar_SetValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetValue(BATTLE_EVAR_CONDITION, condition);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_ADD_CONDITION_FAILED);
    BattleEventVar_Pop(0x1f7f);
}

void ServerEvent_ConditionConfirmed(BattleServerFlow *flow, BattleMon *target, BattleMon *attacker, u32 condition,
                                    BattleCondition value) {
    BattleEventVar_Push(0x1f8e);
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, (u8)(attacker != NULL ? GetMonID(attacker) : BATTLE_MONID_NONE));
    BattleEventVar_SetConstValue(BATTLE_EVAR_CONDITION, condition);
    BattleEventVar_SetConstValue(BATTLE_EVAR_CONDITION_PARAM, value.raw);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CONDITION_CONFIRMED);
    BattleEventVar_Pop(0x1f97);
}

void ServerEvent_MoveStatusConfirmed(BattleServerFlow *flow, BattleMon *target, BattleMon *attacker, u32 condition) {
    BattleEventVar_Push(0x1fa5);
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, (u8)(attacker != NULL ? GetMonID(attacker) : BATTLE_MONID_NONE));
    BattleEventVar_SetConstValue(BATTLE_EVAR_CONDITION, condition);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_MOVE_STATUS_CONFIRMED);
    BattleEventVar_Pop(0x1fad);
}

void ServerEvent_GastroAcidConfirmed(BattleServerFlow *flow, BattleMon *mon) {
    BattleEventVar_Push(0x1fb9);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEvent_ForceCallHandlers(flow, BATTLE_EVENT_GASTRO_ACID_CONFIRMED);
    BattleEventVar_Pop(0x1fbc);
}

void ServerEvent_DamageAddEffect(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *attacker,
                                 BattleMon *target) {
    if (!IsFainted(target) && ServerEvent_RollStatDropEffectChance(flow, param, attacker, target)) {
        ServerControl_ApplyMoveStatChanges(flow, param, attacker, target, 0);
    }
}

BOOL ServerEvent_RollStatDropEffectChance(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *attacker,
                                          BattleMon *target) {
    BOOL hit;
    u8 failed;
    u8 chance = PML_MoveGetParam(param->move, MOVE_PARAM_STAT_CHANGE_CHANCE);

    BattleEventVar_Push(0x1fde);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, 0);
    hit = FALSE;
    BattleEventVar_SetValue(BATTLE_EVAR_CHANCE, chance);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_STAT_CHANGE_CHANCE);
    failed = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    chance = BattleEventVar_GetValue(BATTLE_EVAR_CHANCE);
    BattleEventVar_Pop(0x1fe8);
    if (!failed) {
        if (BattleRandom(100) < chance) {
            hit = TRUE;
        }
        if (hit) {
            return TRUE;
        }
        if (ReturnZero(flow->mainModule, 0)) {
            return TRUE;
        }
    }
    return FALSE;
}

void ServerControl_SimpleEffect(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                BattleMonSet *targets) {
    BattleMon *target;

    BattleMonSet_ResetIndex(targets);
    while ((target = BattleMonSet_GetNext(targets)) != NULL) {
        if (ServerControl_ApplyMoveStatChanges(flow, param, mon, target, TRUE)) {
            BattleMoveEffectState *effect = flow->moveEffect;
            if (!effect->enabled) {
                effect->enabled = 1;
            }
        }
    }
}

u32 ServerControl_NextSerial(BattleServerFlow *flow) {
    flow->serial++;
    if (flow->serial == 0) {
        flow->serial = 1;
    }
    return flow->serial;
}

BOOL ServerControl_ApplyMoveStatChanges(BattleServerFlow *flow, const BattleFlowMoveParam *param, BattleMon *attacker,
                                        BattleMon *target, BOOL showFail) {
    MoveStatChangeStat stat;
    s32 change;
    BOOL result;
    u32 count;
    u32 i;
    u32 serial;
    BOOL changed;
    u8 attackerId;

    result = FALSE;
    attackerId = GetMonID(attacker);
    serial = ServerControl_NextSerial(flow);
    count = PML_MoveGetStatChangeStat(param->move);
    for (i = 0; i < count; i++) {
        changed = FALSE;
        ServerEvent_GetMoveStatChangeValue(flow, param->move, i, attacker, target, &stat, &change);
        if (stat != MOVE_STAT_CHANGE_NONE) {
            if (stat != MOVE_STAT_CHANGE_ALL) {
                changed = ServerControl_StatChangeCore(flow, attackerId, target, stat, change, attackerId, changed,
                                                       serial, showFail, TRUE);
            } else {
                u8 s;
                for (s = 1; s < 6; s++) {
                    if (ServerControl_StatChangeCore(flow, attackerId, target, s, change, attackerId, 0, serial,
                                                     showFail, TRUE)) {
                        changed = TRUE;
                    }
                }
            }
            if (changed) {
                u32 state = PushState(&flow->actionState, 0x2047);
                ServerEvent_MoveStatChangeApplied(flow, target, param->move, stat, change);
                PopState(&flow->actionState, state, 0x2049);
                result = TRUE;
            }
        }
    }
    return result;
}

void ServerEvent_GetMoveStatChangeValue(BattleServerFlow *flow, u16 move, u32 index, BattleMon *attacker,
                                        BattleMon *target, MoveStatChangeStat *stat, s32 *change) {
    u8 multiplier;

    *stat = PML_MoveGetStatChangeStage(move, index, change);
    BattleEventVar_Push(0x2063);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetValue(BATTLE_EVAR_STAT, *stat);
    BattleEventVar_SetValue(BATTLE_EVAR_AMOUNT, *change);
    BattleEventVar_SetValue(BATTLE_EVAR_RATIO, 1);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_MOVE_STAT_CHANGE_VALUE);
    *stat = BattleEventVar_GetValue(BATTLE_EVAR_STAT);
    *change = BattleEventVar_GetValue(BATTLE_EVAR_AMOUNT);
    multiplier = BattleEventVar_GetValue(BATTLE_EVAR_RATIO);
    if (multiplier > 1) {
        *change *= multiplier;
    }
    BattleEventVar_Pop(0x2072);
    if (*stat == MOVE_STAT_CHANGE_MULTI) {
        *stat = MOVE_STAT_CHANGE_NONE;
    }
}

BOOL ServerControl_StatChangeCore(BattleServerFlow *flow, u8 monId, BattleMon *mon, MoveStatChangeStat stat, s32 change,
                                  u8 attackerId, u16 context, u32 serial, BOOL showFail, BOOL flag) {
    BOOL result;

    change = ServerEvent_CheckSubstituteInteraction(flow, mon, stat, attackerId, context, change);
    if (!IsStatChangeValid(mon, stat, change)) {
        if (showFail) {
            ServerDisplay_StatChangeLimit(flow, mon, stat, change);
            flow->failMessageShown = 1;
        }
        return FALSE;
    }
    if (IsSubstituteActive(mon)) {
        u8 targetId = GetMonID(mon);
        if (monId != targetId) {
            if (showFail) {
                BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0xd2, targetId, SC_MESSAGE_ARG_END);
            }
            return FALSE;
        }
    }
    result = TRUE;
    if (ServerEvent_CheckStatChange(flow, mon, stat, monId, change, serial)) {
        u32 state;
        ServerDisplay_StatChange(flow, mon, stat, change, context, flag);
        state = PushState(&flow->actionState, 0x20ad);
        ServerEvent_StatChangeApplied(flow, monId, mon, stat, change);
        PopState(&flow->actionState, state, 0x20af);
    } else {
        if (showFail) {
            u32 state = PushState(&flow->actionState, 0x20b6);
            ServerEvent_StatChangeFailed(flow, mon, serial);
            PopState(&flow->actionState, state, 0x20b8);
        }
        result = FALSE;
    }
    return result;
}

s32 ServerEvent_CheckSubstituteInteraction(BattleServerFlow *flow, BattleMon *mon, u32 stat, u8 attackerId, u16 context,
                                           s32 change) {
    BattleEventVar_Push(0x20d1);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, attackerId);
    BattleEventVar_SetConstValue(BATTLE_EVAR_STAT, stat);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_AMOUNT, change);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_STAT_CHANGE_VALUE);
    change = BattleEventVar_GetValue(BATTLE_EVAR_AMOUNT);
    BattleEventVar_Pop(0x20d8);
    return change;
}

void ServerControl_StatChangeAndCondition(BattleServerFlow *flow, const BattleFlowMoveParam *param, BattleMon *mon,
                                          BattleMonSet *targets) {
    u32 condition;
    MoveConditionParam conditionParam;
    BattleCondition value;
    BattleMon *target;

    condition = PML_MoveGetParam(param->move, MOVE_PARAM_CONDITION);
    conditionParam = PML_MoveGetConditionParam(param->move);
    BattleCalculation_MakeMoveCondition(conditionParam, mon, &value);
    BattleMonSet_ResetIndex(targets);
    while ((target = BattleMonSet_GetNext(targets)) != NULL) {
        BattleMoveEffectState *effect;

        if (ServerControl_ApplyMoveStatChanges(flow, param, mon, target, TRUE)) {
            effect = flow->moveEffect;
            if (!effect->enabled) {
                effect->enabled = 1;
            }
        }
        if (ServerControl_MoveConditionCore(flow, mon, target, param->move, condition, value, TRUE)) {
            effect = flow->moveEffect;
            if (!effect->enabled) {
                effect->enabled = 1;
            }
        }
    }
}

void ServerControl_SimpleRecover(BattleServerFlow *flow, u16 move, BattleMon *mon, BattleMonSet *targets) {
    BattleMon *target;

    BattleMonSet_ResetIndex(targets);
    while ((target = BattleMonSet_GetNext(targets)) != NULL) {
        u8 targetId = GetMonID(target);
        if (!ServerControl_RecoverHPCheckFail(flow, target)) {
            if (ServerControl_RecoverHP(flow, target, ServerEvent_CalculationMoveHealAmount(flow, move, target),
                                        TRUE)) {
                BattleMoveEffectState *effect = flow->moveEffect;
                if (!effect->enabled) {
                    effect->enabled = 1;
                }
                BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x183, targetId, SC_MESSAGE_ARG_END);
            }
        } else if (IsMonFullHP(target)) {
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x37d, targetId, SC_MESSAGE_ARG_END);
        }
    }
}

BOOL ServerControl_RecoverHP(BattleServerFlow *flow, BattleMon *mon, u16 amount, BOOL flag) {
    if (!ServerControl_RecoverHPCheckFailSpecial(flow, mon, flag)) {
        ServerControl_RecoverHPCore(flow, mon, amount);
        return TRUE;
    }
    return FALSE;
}

BOOL ServerControl_RecoverHPCheckFail(BattleServerFlow *flow, BattleMon *mon) {
    if (!CanPokemonBattle(mon)) {
        return TRUE;
    }
    if (IsMonFullHP(mon)) {
        return TRUE;
    }
    return FALSE;
}

BOOL ServerControl_RecoverHPCheckFailSpecial(BattleServerFlow *flow, BattleMon *mon, BOOL showMessage) {
    if (CheckCondition(mon, CONDITION_HEAL_BLOCK)) {
        if (showMessage) {
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x377, GetMonID(mon), SC_MESSAGE_ARG_END);
            flow->healBlockMessageShown = 1;
        }
        return TRUE;
    }
    return FALSE;
}

void ServerControl_RecoverHPCore(BattleServerFlow *flow, BattleMon *mon, u16 amount) {
    u8 pos = GetBattlePosition(&flow->positionPokemon, GetMonID(mon));
    if (pos != BATTLE_POSITION_NONE) {
        BattleServerCommandQueue_Put(flow->queue, SC_EFFECT_BY_POSITION, pos, 0x263);
    }
    ServerDisplay_SimpleHP(flow, mon, amount, TRUE);
}

void ServerControl_OHKO(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon, BattleMonSet *targets) {
    u32 i = 0;
    u8 attackerLevel = GetBattleMonStat(mon, BATTLEMON_LEVEL);
    BattleMon *target;

    while (TRUE) {
        u8 targetId;
        u32 effectiveness;
        u32 state;

        target = BattleMonSet_Get(targets, i++);
        if (target == NULL) {
            break;
        }
        if (IsFainted(target)) {
            continue;
        }
        targetId = GetMonID(target);
        if (!IsGuaranteedHit(flow, mon, target) && ServerEvent_CheckSemiInvulnAvoid(flow, mon, target, param->move)) {
            ServerDisplay_MoveAvoided(flow, target, param->move);
            continue;
        }
        if (IsTargetOutOfRange(flow, mon, target, param->move)) {
            ServerDisplay_MoveAvoided(flow, target, param->move);
            continue;
        }
        if (attackerLevel < (u8)GetBattleMonStat(target, BATTLEMON_LEVEL)) {
            ServerDisplay_Unaffected(flow, target);
            continue;
        }
        effectiveness = EffectivenessTable_Get(flow->effectivenessTable, targetId);
        if (effectiveness == 0) {
            ServerDisplay_Unaffected(flow, target);
            continue;
        }
        state = PushState(&flow->actionState, 0x217b);
        if (ServerEvent_CheckOHKOHit(flow, mon, target, param->move)) {
            u8 attackerPosition = GetBattlePosition(&flow->positionPokemon, GetMonID(mon));
            u16 damage = GetBattleMonStat(target, BATTLEMON_HP);
            u32 critical = BattleCalculation_GetEffectivenessCategory(effectiveness);
            BOOL substitute = FALSE;
            BOOL endured = FALSE;
            BattleMoveEffectState *effect = flow->moveEffect;

            if (!effect->enabled) {
                effect->enabled = 1;
            }
            if (IsSubstituteActive(target)) {
                damage = ServerControl_OHKOSubstitute(flow, target, param, critical);
                BattleMonSet_AddDamage(targets, target, damage, TRUE);
                substitute = TRUE;
            } else {
                u32 cause = ServerEvent_CheckEndure(flow, mon, target, 1, &damage);
                if (cause == 0) {
                    ServerControl_OHKOSuccess(flow, target, param, critical);
                } else {
                    ServerControl_OHKOSurvived(flow, target, param, critical, cause, damage);
                    BattleMonSet_AddDamage(targets, target, damage, FALSE);
                    endured = TRUE;
                }
            }
            if (!substitute) {
                ServerControl_RecordDamage(flow, attackerPosition, mon, target, param, damage);
            }
            ServerControl_DamageReaction(flow, mon, target, param, effectiveness, damage, 0, substitute);
            if (endured || substitute) {
                ServerEvent_DamageProcessEnd(flow, mon, targets, param, 0);
            }
            ServerControl_CheckFainted(flow, target);
        } else if (!BattleHandler_Result(flow)) {
            ServerDisplay_MoveAvoided(flow, target, param->move);
        }
        PopState(&flow->actionState, state, 0x21ac);
    }
}

void ServerControl_OHKOSuccess(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param, u32 critical) {
    u8 monId = GetMonID(mon);
    HPZero(mon);
    BattleServerCommandQueue_Put(flow->queue, SC_OP_ZERO_HP, monId);
    BattleServerCommandQueue_Put(flow->queue, SC_DAMAGE, monId, (u8)critical, param->move);
    BattleServerCommandQueue_Put(flow->queue, SC_ONE_HIT_KO, monId);
}

void ServerControl_OHKOSurvived(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param, u32 critical,
                                u32 cause, u16 damage) {
    u16 move;
    u8 monId;

    ServerDisplay_DecreaseHP(flow, mon, damage);
    move = param->move;
    monId = GetMonID(mon);
    BattleServerCommandQueue_Put(flow->queue, SC_DAMAGE, monId, (u8)critical, move);
    ServerControl_Endure(flow, mon, cause);
}

u16 ServerControl_OHKOSubstitute(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param, u32 critical) {
    u16 damage;
    u8 monId;

    monId = GetMonID(mon);
    damage = BattleMon_GetSubstituteHP(mon);
    BattleServerCommandQueue_Put(flow->queue, SC_ONE_HIT_KO, monId);
    BattleServerCommandQueue_Put(flow->queue, SC_DAMAGE, monId, (u8)critical, param->move);
    ServerControl_BreakSubstitute(flow, mon);
    return damage;
}

void ServerControl_ForceSwitch(BattleServerFlow *flow, u16 move, BattleMon *mon, BattleMonSet *targets) {
    BOOL failed = FALSE;
    BattleMon *target;

    BattleMonSet_ResetIndex(targets);
    while ((target = BattleMonSet_GetNext(targets)) != NULL) {
        if (ServerControl_ForceSwitchCore(flow, mon, target, 0, &failed, 0, 0, 0)) {
            BattleMoveEffectState *effect = flow->moveEffect;
            if (!effect->enabled) {
                effect->enabled = 1;
            }
        } else if (!failed) {
            ServerDisplay_MoveFailed(flow, mon, move);
        }
    }
}

BOOL ServerControl_ForceSwitchCore(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, BOOL forced,
                                   BOOL *failed, u16 effect, BOOL ignoreLevel, const BattleHandlerString *string) {
    u8 clientPosition[2];
    u8 pos;
    u32 state;
    u8 blocked;
    u32 mode;

    *failed = FALSE;
    if (forced) {
        mode = 1;
    } else {
        mode = ServerControl_GetForceSwitchMode(flow);
    }
    if (mode == 2) {
        return FALSE;
    }
    pos = MonIDToBattlePosition(flow->mainModule, flow->pokemonCon, GetMonID(target));
    if (pos == BATTLE_POSITION_NONE) {
        return FALSE;
    }
    if (IsFainted(target)) {
        return FALSE;
    }
    if (CheckCondition(target, CONDITION_SKY_DROP)) {
        return FALSE;
    }
    if (BattleFlow_GetSkyDropTarget(target) != BATTLE_MONID_NONE) {
        return FALSE;
    }
    state = PushState(&flow->actionState, 0x222c);
    blocked = ServerEvent_CheckForceSwitchBlocked(flow, attacker, target);
    if (blocked && BattleHandler_Result(flow)) {
        *failed = TRUE;
    }
    PopState(&flow->actionState, state, 0x2234);
    if (blocked) {
        return FALSE;
    }
    GetPositionClientAndIndex(flow->mainModule, pos, &clientPosition[1], &clientPosition[0]);
    if (mode == 1) {
        s32 slot = ServerControl_GetRandomSwitchSlot(flow, BattleServer_GetClient(flow->server, clientPosition[1]));
        if (slot >= 0) {
            u8 newMonId = GetMonID(PokemonCon_GetClientPartyMon(flow->pokemonCon, clientPosition[1], slot));
            ServerControl_SwitchOutCore(flow, target, effect);
            if (string != NULL) {
                BattleHandler_SetString(flow, string);
            }
            ServerControl_SwitchInFillSlot(flow, clientPosition[1], clientPosition[0], slot, FALSE);
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x34d, newMonId, SC_MESSAGE_ARG_END);
            ServerControl_AfterSwitchIn(flow);
        } else {
            return FALSE;
        }
    } else {
        u8 attackerClient = GetClientIDFromMonID(GetMonID(attacker));
        if (!ignoreLevel) {
            u8 attackerLevel = GetBattleMonStat(attacker, BATTLEMON_LEVEL);
            if ((u8)GetBattleMonStat(target, BATTLEMON_LEVEL) > attackerLevel) {
                return FALSE;
            }
        }
        BattleClientIDList_Add(&flow->clientIdList, attackerClient);
        ServerControl_SwitchOutCore(flow, target, effect);
        flow->result = BATTLE_FLOW_RESULT_ESCAPE;
    }
    return TRUE;
}

u32 ServerControl_GetForceSwitchMode(BattleServerFlow *flow) {
    u32 style = BattleSetup_GetBattleStyle(flow->mainModule);
    u32 type = BattleSetup_GetBattleType(flow->mainModule);
    if (style == BTL_STYLE_SINGLE) {
        switch (type) {
        case BTL_TYPE_WILD:
            return 0;
        default:
            return 1;
        }
    }
    return 1;
}

s32 ServerControl_GetRandomSwitchSlot(BattleServerFlow *flow, BattleServerClient *client) {
    u8 slots[6];
    u32 count = GetNumberMonsInParty(client->party);
    u32 i = GetClientBenchStart(flow->mainModule, client->clientId);
    u32 numberSlots = 0;

    for (; i < count; i++) {
        if (CanPokemonBattle(GetBattleMonFromParty(client->party, i))) {
            slots[numberSlots++] = i;
        }
    }
    if (numberSlots != 0) {
        return slots[BattleRandom(numberSlots)];
    }
    return -1;
}

BOOL ServerEvent_CheckForceSwitchBlocked(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target) {
    BOOL blocked;
    BattleEventVar_Push(0x22bd);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, 0);
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_FORCE_SWITCH_BLOCKED);
    Condition_CheckIngrainForceSwitch(flow, target);
    blocked = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    BattleEventVar_Pop(0x22c3);
    return blocked;
}

void ServerControl_FieldEffect(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon) {
    u8 weather = GetMoveWeather(param->move);

    if (weather != 0) {
        if (ServerControl_ChangeWeather(flow, weather, ServerEvent_IncreaseMoveWeatherTurns(flow, weather, mon) + 5)) {
            BattleMoveEffectState *effect = flow->moveEffect;
            if (!effect->enabled) {
                effect->enabled = 1;
            }
        } else {
            ServerDisplay_MoveFailed(flow, mon, param->move);
        }
    } else {
        BOOL success;
        u32 state = PushState(&flow->actionState, 0x22d8);
        ServerEvent_FieldEffectMove(flow, mon, param->move);
        success = BattleHandler_Result(flow) == BATTLE_HANDLER_RESULT_SUCCEEDED;
        PopState(&flow->actionState, state, 0x22dc);
        if (success) {
            BattleMoveEffectState *effect = flow->moveEffect;
            if (!effect->enabled) {
                effect->enabled = 1;
            }
        } else {
            ServerDisplay_MoveFailed(flow, mon, param->move);
        }
    }
}

BOOL ServerControl_ChangeWeather(BattleServerFlow *flow, u8 weather, u8 turns) {
    if (ServerControl_ChangeWeatherCheck(flow, weather, turns)) {
        ServerControl_ChangeWeatherCore(flow, weather, turns);
        return TRUE;
    }
    return FALSE;
}

BOOL ServerControl_ChangeWeatherCheck(BattleServerFlow *flow, u8 weather, u8 duration) {
    if (weather >= 5) {
        return FALSE;
    }
    if (weather == GetFieldWeather() &&
        (duration != WEATHER_TURNS_PERMANENT || FieldStatusGetWeatherTurns() == WEATHER_TURNS_PERMANENT)) {
        return FALSE;
    }
    return TRUE;
}

void ServerControl_ChangeWeatherCore(BattleServerFlow *flow, u8 weather, u8 duration) {
    FieldStatusSetWeather(weather, duration);
    BattleServerCommandQueue_Put(flow->queue, SC_WEATHER_START, weather, duration);
    ServerControl_ChangeWeatherAfter(flow, weather);
}

void ServerControl_ChangeWeatherAfter(BattleServerFlow *flow, u8 weather) {
    u32 state = PushState(&flow->actionState, 0x2313);
    ServerEvent_AfterWeatherChange(flow, weather);
    PopState(&flow->actionState, state, 0x2315);
}

u8 ServerEvent_IncreaseMoveWeatherTurns(BattleServerFlow *flow, u8 weather, BattleMon *mon) {
    u8 turns;
    BattleEventVar_Push(0x2327);
    BattleEventVar_SetConstValue(BATTLE_EVAR_WEATHER, weather);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetValue(BATTLE_EVAR_WEATHER_TURNS, 0);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_MOVE_WEATHER_TURNS);
    turns = BattleEventVar_GetValue(BATTLE_EVAR_WEATHER_TURNS);
    BattleEventVar_Pop(0x232d);
    return turns;
}

BOOL ServerControl_FieldEffectCore(BattleServerFlow *flow, u32 effect, BattleCondition value, u8 dependPokemon) {
    if (FieldStatusAddEffect(effect, value)) {
        BattleServerCommandQueue_Put(flow->queue, SC_OP_ADD_FIELD_EFFECT, (u8)effect, value.raw);
        return TRUE;
    }
    if (dependPokemon) {
        u8 monId = Condition_GetMonID(value);
        if (monId != BATTLE_MONID_NONE) {
            FieldStatusAddDependPokemon(effect, monId);
            BattleServerCommandQueue_Put(flow->queue, SC_OP_ADD_FIELD_EFFECT_DEPEND_MON, (u8)effect, monId);
            return TRUE;
        }
    }
    return FALSE;
}

void ServerEvent_FieldEffectMove(BattleServerFlow *flow, BattleMon *mon, u16 move) {
    BattleEventVar_Push(0x2370);
    BattleEventVar_SetValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetValue(BATTLE_EVAR_MOVE, move);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_FIELD_EFFECT_MOVE);
    BattleEventVar_Pop(0x2374);
}

void ServerControl_UncategorizedMove(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                     BattleMonSet *targets) {
    if (!BattleMonSet_IsEmptyAfterTargeting(targets)) {
        switch (param->move) {
        case MOVE_SKILL_SWAP:
            ServerControl_SkillSwap(flow, mon, targets);
            break;
        case MOVE_SUBSTITUTE:
            if (ServerControl_Substitute(flow, mon)) {
                BattleMoveEffectState *effect = flow->moveEffect;
                if (!effect->enabled) {
                    effect->enabled = 1;
                    effect->animShown = 1;
                }
            }
            break;
        default: {
            BOOL showFail;
            u32 result;
            u32 state = PushState(&flow->actionState, 0x238f);

            result = BattleHandler_Result(flow);
            if (ServerEvent_UncategorizedMove(flow, param, mon, targets, &showFail)) {
                result = BattleHandler_Result(flow);
                if (result == BATTLE_HANDLER_RESULT_SUCCEEDED) {
                    BattleMoveEffectState *effect = flow->moveEffect;
                    if (!effect->enabled) {
                        effect->enabled = 1;
                    }
                }
            }
            if (result <= 1 && showFail && !flow->failMessageShown) {
                BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x47, SC_MESSAGE_ARG_END);
            }
            PopState(&flow->actionState, state, 0x23a9);
            break;
        }
        }
    }
}

void ServerControl_SkillSwap(BattleServerFlow *flow, BattleMon *mon, BattleMonSet *targets) {
    u32 state2;
    u32 state;
    BattleMon *target;
    u8 monId;
    u8 targetId;
    u32 ability;
    u32 targetAbility;

    target = BattleMonSet_Get(targets, 0);
    ability = GetBattleMonStat(mon, BATTLEMON_ABILITY);
    targetAbility = GetBattleMonStat(target, BATTLEMON_ABILITY);
    if (ability != targetAbility && !IsSkillSwapExcludedAbility(ability) &&
        !IsSkillSwapExcludedAbility(targetAbility)) {
        BattleMoveEffectState *effect;

        monId = GetMonID(mon);
        targetId = GetMonID(target);
        effect = flow->moveEffect;
        if (!effect->enabled) {
            effect->enabled = 1;
        }
        BattleServerCommandQueue_Put(flow->queue, SC_SWAP_ABILITY, monId, targetId, (u16)targetAbility, (u16)ability);
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x1fc, monId, SC_MESSAGE_ARG_END);
        state = PushState(&flow->actionState, 0x23c4);
        ServerEvent_ChangeAbilityBefore(flow, monId, ability, targetAbility);
        ServerEvent_ChangeAbilityBefore(flow, targetId, targetAbility, ability);
        PopState(&flow->actionState, state, 0x23c7);
        ChangeAbility(mon, targetAbility);
        ChangeAbility(target, ability);
        AbilityEvent_Swap(mon, target);
        BattleServerCommandQueue_Put(flow->queue, SC_ABILITY_POPUP_OUT, monId);
        BattleServerCommandQueue_Put(flow->queue, SC_ABILITY_POPUP_OUT, targetId);
        if (ability != targetAbility) {
            state2 = PushState(&flow->actionState, 0x23d4);
            ServerEvent_ChangeAbilityAfter(flow, monId);
            ServerEvent_ChangeAbilityAfter(flow, targetId);
            PopState(&flow->actionState, state2, 0x23d7);
        }
        if (!CheckCondition(mon, CONDITION_GASTRO_ACID)) {
            if (ability == ABILITY_KLUTZ) {
                ServerControl_CheckItemReaction(flow, mon, 0);
            }
            if (ability == ABILITY_UNNERVE) {
                ServerControl_UnnerveAction(flow, mon);
            }
        }
        if (!CheckCondition(target, CONDITION_GASTRO_ACID)) {
            if (targetAbility == ABILITY_KLUTZ) {
                ServerControl_CheckItemReaction(flow, target, 0);
            }
            if (targetAbility == ABILITY_UNNERVE) {
                ServerControl_UnnerveAction(flow, target);
            }
        }
    } else {
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x47, SC_MESSAGE_ARG_END);
    }
}

void ServerControl_UnnerveAction(BattleServerFlow *flow, BattleMon *mon) {
    BattleFlowMonIter iter;
    BattleMon *target;
    u8 monId = GetMonID(mon);

    BattleFlowMonIter_Init(&iter, flow);
    while (BattleFlowMonIter_Next(&iter, flow, &target)) {
        if (!IsAllyMonID(monId, GetMonID(target))) {
            ServerControl_CheckItemReaction(flow, target, 0);
        }
    }
}

BOOL ServerControl_Substitute(BattleServerFlow *flow, BattleMon *mon) {
    if (!IsSubstituteActive(mon)) {
        s32 cost = DivideMaxHPZeroCheck(mon, 4);
        if ((s32)GetBattleMonStat(mon, BATTLEMON_HP) > cost) {
            u8 pos = GetBattlePosition(&flow->positionPokemon, GetMonID(mon));
            if (pos != BATTLE_POSITION_NONE) {
                ServerDisplay_SimpleHP(flow, mon, -cost, TRUE);
                ServerControl_CheckItemReaction(flow, mon, 1);
                BattleMon_SetSubstituteHP(mon, cost);
                BattleServerCommandQueue_Put(flow->queue, SC_OP_CREATE_SUBSTITUTE, GetMonID(mon), (u16)cost);
                BattleServerCommandQueue_Put(flow->queue, SC_SUBSTITUTE_CREATE, pos);
                BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x311, GetMonID(mon),
                                                    SC_MESSAGE_ARG_END);
                return TRUE;
            }
        }
        ServerDisplay_StandardMessage(flow, 0x7b, 0, NULL);
    } else {
        ServerDisplay_SkyDropTargetAppear(flow, mon, 0x314);
    }
    return FALSE;
}

u16 ServerControl_DamageSubstitute(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, u16 damage,
                                   u32 effectiveness, u8 critical, BattleFlowMoveParam *param) {
    BattleServerCommand_Put54(flow->queue, GetMonID(target), effectiveness, param->move);
    ServerDisplay_SkyDropTargetAppear(flow, target, 0x317);
    ServerDisplay_EffectivenessMessageMulti(flow, 1, &effectiveness, &target, FALSE);
    ServerDisplay_CriticalHitMessage(flow, 1, &target, &critical, FALSE);
    if (BattleMon_DamageSubstitute(target, &damage)) {
        ServerControl_BreakSubstitute(flow, target);
    }
    ServerControl_DamageDrain(flow, param, attacker, target, damage);
    ServerControl_DamageAdditionalEffect(flow, param, attacker, target, damage, TRUE);
    ServerControl_DamageReaction(flow, attacker, target, param, effectiveness, damage, critical, TRUE);
    return damage;
}

void ServerControl_BreakSubstitute(BattleServerFlow *flow, BattleMon *mon) {
    u8 monId = GetMonID(mon);
    u8 pos = GetBattlePosition(&flow->positionPokemon, monId);
    ServerDisplay_SkyDropTargetAppear(flow, mon, 0x31a);
    ResetSpecialActorPriority(mon);
    BattleServerCommandQueue_Put(flow->queue, SC_OP_DELETE_SUBSTITUTE, monId);
    BattleServerCommandQueue_Put(flow->queue, SC_SUBSTITUTE_DELETE, pos);
}

void ServerControl_DamageReaction(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target,
                                  BattleFlowMoveParam *param, u32 effectiveness, u32 damage, u32 critical,
                                  BOOL substitute) {
    u32 state = PushState(&flow->actionState, 0x246e);
    ServerEvent_DamageReaction(flow, attacker, target, param, effectiveness, damage, critical, substitute);
    PopState(&flow->actionState, state, 0x2471);
}

void ServerEvent_DamageReaction(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target,
                                BattleFlowMoveParam *param, u32 effectiveness, u32 damage, u32 critical,
                                BOOL substitute) {
    u8 targetId = GetMonID(target);

    BattleEventVar_Push(0x2487);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, targetId);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ORIGINAL_MOVE, param->originalMove);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_EFFECTIVENESS, effectiveness);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_TYPE, param->type);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_CATEGORY, param->category);
    BattleEventVar_SetConstValue(BATTLE_EVAR_DAMAGE, damage);
    BattleEventVar_SetConstValue(0x45, critical);
    BattleEventVar_SetConstValue(BATTLE_EVAR_SUBSTITUTE_FLAG, substitute);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_EFFECT_BLOCKED_FLAG, 0);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_DAMAGE_REACTION_PRE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_DAMAGE_REACTION);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_DAMAGE_REACTION_POST);
    BattleEventVar_Pop(0x2498);
}

BOOL ServerEvent_UncategorizedMove(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                   BattleMonSet *targets, BOOL *showFail) {
    u8 realCount;
    u8 count;
    u8 i;

    BattleEventVar_Push(0x24aa);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    realCount = BattleMonSet_GetCountMax(targets);
    count = BattleMonSet_GetCount(targets);
    BattleEventVar_SetConstValue(BATTLE_EVAR_TARGET_COUNT, count);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, 1);
    for (i = 0; i < count; i++) {
        BattleEventVar_SetConstValue(BATTLE_EVAR_TARGET_1 + i, GetMonID(BattleMonSet_Get(targets, i)));
    }
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    if (realCount) {
        if (count) {
            BattleEvent_CallHandlers(flow, BATTLE_EVENT_UNCATEGORIZED_MOVE);
        }
    } else {
        BattleEvent_CallHandlers(flow, BATTLE_EVENT_UNCATEGORIZED_MOVE_NO_TARGET);
    }
    *showFail = BattleEventVar_GetValue(BATTLE_EVAR_FLAG);
    BattleEventVar_Pop(0x24ca);
    if (BattleHandler_Result(flow)) {
        return TRUE;
    }
    return FALSE;
}

void StoreBattleMonsSpeedOrder(BattleServerFlow *flow, BattleMonSet *monSet) {
    BattleFlowMonIter iter;
    BattleMon *mon;

    BattleMonSet_Clear(monSet);
    BattleFlowMonIter_Init(&iter, flow);
    while (BattleFlowMonIter_Next(&iter, flow, &mon)) {
        BattleMonSet_Add(monSet, mon);
    }
    SortBySpeed(monSet, flow);
}

BOOL ServerControl_TurnCheck(BattleServerFlow *flow) {
    BattleMonSet *monSet = flow->liveTargets;
    BOOL result = FALSE;
    BattleMon *mon;

    if (flow->turnCheckSequence == BATTLE_TURN_CHECK_SEQUENCE_START) {
        StoreBattleMonsSpeedOrder(flow, monSet);
        flow->turnCheckSequence = BATTLE_TURN_CHECK_SEQUENCE_WEATHER;
        ServerControl_CommPlayerSupportHeal(flow);
    }
    switch (flow->turnCheckSequence) {
    case BATTLE_TURN_CHECK_SEQUENCE_WEATHER:
        flow->turnCheckSequence++;
        BattleServerCommandQueue_Put(flow->queue, SC_HIDE_MESSAGE_WINDOW, 0);
        result = FALSE;
        if (ServerControl_TurnCheckWeather(flow, monSet)) {
            result = TRUE;
            break;
        }
        if (ServerControl_CheckMatchup(flow)) {
            return result;
        }
    case BATTLE_TURN_CHECK_SEQUENCE_BEGIN:
        flow->turnCheckSequence++;
        if (ServerControl_TurnCheckEvent(flow, monSet, BATTLE_EVENT_TURN_CHECK_BEGIN)) {
            result = TRUE;
            break;
        }
        if (ServerControl_CheckMatchup(flow)) {
            return FALSE;
        }
    case BATTLE_TURN_CHECK_SEQUENCE_CONDITIONS:
        flow->turnCheckSequence++;
        if (ServerControl_TurnCheckConditions(flow, monSet)) {
            result = TRUE;
            break;
        }
        if (ServerControl_CheckMatchup(flow)) {
            return FALSE;
        }
    case BATTLE_TURN_CHECK_SEQUENCE_SIDE_FIELD:
        flow->turnCheckSequence++;
        ServerControl_TurnCheckSideEffects(flow);
        ServerControl_TurnCheckFieldEffects(flow);
    case BATTLE_TURN_CHECK_SEQUENCE_END:
        flow->turnCheckSequence++;
        if (ServerControl_TurnCheckEvent(flow, monSet, BATTLE_EVENT_TURN_CHECK_END)) {
            result = TRUE;
            break;
        }
        if (ServerControl_CheckMatchup(flow)) {
            return FALSE;
        }
    case BATTLE_TURN_CHECK_SEQUENCE_DONE:
        ServerControl_TurnCheckEvent(flow, monSet, BATTLE_EVENT_TURN_CHECK_DONE);
        flow->turnCheckSequence++;
        BattleMonSet_ResetIndex(monSet);
        while ((mon = BattleMonSet_GetNext(monSet)) != NULL) {
            BattleMon_EndTurn(mon);
            ComboMove_ClearParam(mon);
            BattleServerCommandQueue_Put(flow->queue, SC_OP_TURN_CHECK, GetMonID(mon));
        }
        ServerControl_TripleBattleShiftToCenter(flow);
        BattleEvent_RemoveIsolatedItems();
        if (flow->turnCount < 0x270f) {
            flow->turnCount++;
        }
        flow->turnCheckSequence = BATTLE_TURN_CHECK_SEQUENCE_START;
        flow->simulationDepth = 0;
        return FALSE;
    }
    return result;
}

void ServerControl_TripleBattleShiftToCenter(BattleServerFlow *flow) {
    if (BattleSetup_GetBattleStyle(flow->mainModule) == BTL_STYLE_TRIPLE) {
        u8 playerClient = GetPlayerClientID(flow->mainModule);
        u8 firstClient = playerClient;
        u8 secondClient = GetOpponentClientID(flow->mainModule, playerClient, 0);
        BattleParty *firstParty;
        BattleParty *secondParty;

        if (playerClient > secondClient) {
            firstClient = secondClient;
            secondClient = playerClient;
        }
        firstParty = GetPartyData(flow->pokemonCon, firstClient);
        secondParty = GetPartyData(flow->pokemonCon, secondClient);
        if (GetAlivePartyCount(firstParty) == 1 && GetAlivePartyCount(secondParty) == 1) {
            BattleMon *firstMon = BattleParty_GetFirstAlive(firstParty);
            BattleMon *secondMon = BattleParty_GetFirstAlive(secondParty);
            u8 firstId = GetMonID(firstMon);
            u8 secondId = GetMonID(secondMon);
            u8 firstPosition = GetBattlePosition(&flow->positionPokemon, firstId);
            u8 secondPosition = GetBattlePosition(&flow->positionPokemon, secondId);

            if (firstPosition != BATTLE_POSITION_NONE && secondPosition != BATTLE_POSITION_NONE) {
                u8 firstSlot = GetPositionIndexInClient(flow->mainModule, firstPosition);
                u8 secondSlot = GetPositionIndexInClient(flow->mainModule, secondPosition);
                if (firstSlot == secondSlot && !IsTripleCenterPosition(firstPosition)) {
                    BattleServerCommandQueue_Put(flow->queue, SC_MOVE_TO_CENTER, firstClient, firstSlot, secondClient,
                                                 secondSlot);
                    ServerControl_MoveCore(flow, firstClient, firstSlot, 1, TRUE);
                    ServerControl_MoveCore(flow, secondClient, secondSlot, 1, TRUE);
                    ServerControl_AfterMove(flow, firstClient, firstSlot, 1);
                    ServerControl_AfterMove(flow, secondClient, secondSlot, 1);
                }
            }
        }
    }
}

void ServerControl_CommPlayerSupportHeal(BattleServerFlow *flow) {
    CommPlayerSupport *passPower = GetCommPlayerSupport(flow->mainModule);

    if (passPower != NULL) {
        u32 type = CommPlayerSupport_GetType(passPower);
        if (type != COMM_PLAYER_SUPPORT_NONE && type != COMM_PLAYER_SUPPORT_USED) {
            u8 monIds[3];
            u8 count;
            u8 i;
            u8 clientId = GetPlayerClientID(flow->mainModule);
            BattleServerClient *client = BattleServer_GetClient(flow->server, clientId);

            for (i = 0, count = 0; i < client->numberCoverPosition; i++) {
                BattleMon *mon = PokemonCon_GetClientPartyMon(flow->pokemonCon, clientId, i);
                if (BattleFlow_IsMonAlive(mon) && !IsMonFullHP(mon)) {
                    monIds[count++] = GetMonID(mon);
                }
            }
            if (count != 0) {
                u8 monId = monIds[GFL_RandomMTRange(count)];
                BattleMon *mon = GetPokemonParam(flow->pokemonCon, monId);
                u32 amount = GetBattleMonStat(mon, BATTLEMON_MAX_HP);
                if (type == 1) {
                    amount >>= 1;
                }
                if (amount != 0 && ServerControl_RecoverHP(flow, mon, amount, FALSE)) {
                    BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x53, 4, monId,
                                                        SC_MESSAGE_ARG_END);
                    CommPlayerSupport_SetUsed(passPower);
                }
            }
        }
    }
}

BOOL ServerControl_TurnCheckEvent(BattleServerFlow *flow, BattleMonSet *monSet, u32 event) {
    u32 state;
    BattleMon *mon;

    BattleMonSet_ResetIndex(monSet);
    state = PushState(&flow->actionState, 0x25bc);
    ServerEvent_TurnCheck(flow, BATTLE_MONID_NONE, event);
    PopState(&flow->actionState, state, 0x25be);
    if (!ServerControl_CheckMatchup(flow)) {
        while ((mon = BattleMonSet_GetNext(monSet)) != NULL) {
            state = PushState(&flow->actionState, 0x25c4);
            ServerEvent_TurnCheck(flow, GetMonID(mon), event);
            PopState(&flow->actionState, state, 0x25c6);
            ServerControl_CheckFainted(flow, mon);
            if (ServerControl_CheckMatchup(flow)) {
                break;
            }
        }
    }
    return ServerControl_CheckExpGain(flow);
}

void ServerEvent_TurnCheck(BattleServerFlow *flow, u8 monId, u32 event) {
    BattleEventVar_Push(0x25d3);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, monId);
    BattleEvent_CallHandlers(flow, event);
    BattleEventVar_Pop(0x25d6);
}

BOOL ServerControl_TurnCheckConditions(BattleServerFlow *flow, BattleMonSet *monSet) {
    u8 monIds[6] = { 0, 0, 0, 0, 3, 0 };
    BattleCondition prev;
    BOOL cured;
    u32 state;
    u32 count;
    u32 index;
    u32 i;

    count = BattleMonSet_GetCount(monSet);
    for (i = 0; i < count; i++) {
        monIds[i] = GetMonID(BattleMonSet_Get(monSet, i));
    }
    index = 0;
    while (TRUE) {
        u32 condition = GetConditionByIndex(index++);
        if (condition == 0) {
            break;
        }
        for (i = 0; i < count; i++) {
            BattleMon *mon = GetPokemonParam(flow->pokemonCon, monIds[i]);
            if (!IsFainted(mon) && BattleMon_TickCondition(mon, condition, &prev, &cured)) {
                state = PushState(&flow->actionState, 0x2600);
                Condition_EndTurnEffect(mon, condition, prev, cured, flow);
                PopState(&flow->actionState, state, 0x2602);
            }
        }
        if (ServerControl_CheckMatchup(flow)) {
            break;
        }
    }
    BattleServerCommandQueue_Put(flow->queue, SC_OP_CONDITION_TURN_CHECK, (u8)count, (u8)index,
                                 BattleCalculation_PackMonIDs(monIds));
    return ServerControl_CheckExpGain(flow);
}

void ServerControl_ConditionDamage(BattleServerFlow *flow, BattleMon *mon, u32 condition, u32 damage) {
    u32 state = PushState(&flow->actionState, 0x2624);
    u32 amount = ServerEvent_ConditionDamage(flow, mon, condition, damage);

    if (amount != 0 && ServerControl_CheckSimpleDamageEnabled(flow, mon, amount)) {
        switch (condition) {
        case CONDITION_POISON:
            ServerDisplay_AddEffectAtPosition(flow, mon, 0x257);
            break;
        case CONDITION_BURN:
            ServerDisplay_AddEffectAtPosition(flow, mon, 0x258);
            break;
        case CONDITION_CURSE:
            ServerDisplay_AddEffectAtPosition(flow, mon, 0x273);
            break;
        case CONDITION_NIGHTMARE:
            ServerDisplay_AddEffectAtPosition(flow, mon, 0x274);
            break;
        }
        BattleHandler_StringClear(&flow->message);
        Condition_SetDamageMessage(&flow->message, mon, condition);
        ServerControl_SimpleDamageCore(flow, mon, amount, &flow->message);
    }
    PopState(&flow->actionState, state, 0x2644);
}

u32 ServerEvent_ConditionDamage(BattleServerFlow *flow, BattleMon *mon, u32 condition, u32 damage) {
    u32 result;
    BattleEventVar_Push(0x2652);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_CONDITION, condition);
    BattleEventVar_SetValue(BATTLE_EVAR_DAMAGE, damage);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CONDITION_DAMAGE);
    result = BattleEventVar_GetValue(BATTLE_EVAR_DAMAGE);
    BattleEventVar_Pop(0x2658);
    return result;
}

void ServerControl_TurnCheckSideEffects(BattleServerFlow *flow) {
    SideEffectsEndTurn(ServerControl_SideEffectEndMessage, flow);
}

void ServerControl_SideEffectEndMessage(u8 side, u32 effect, BattleServerFlow *flow) {
    ServerDisplay_SideEffectEnd(flow, effect, side);
}

void ServerDisplay_SideEffectEnd(BattleServerFlow *flow, u32 effect, u32 side) {
    s32 message = -1;

    switch (effect) {
    case SIDE_CONDITION_REFLECT:
        message = 0x7e;
        break;
    case SIDE_CONDITION_LIGHT_SCREEN:
        message = 0x82;
        break;
    case SIDE_CONDITION_SAFEGUARD:
        message = 0x86;
        break;
    case SIDE_CONDITION_MIST:
        message = 0x8a;
        break;
    case SIDE_CONDITION_TAILWIND:
        message = 0x8e;
        break;
    case SIDE_CONDITION_LUCKY_CHANT:
        message = 0x92;
        break;
    case SIDE_CONDITION_SPIKES:
        message = 0x96;
        break;
    case SIDE_CONDITION_TOXIC_SPIKES:
        message = 0x9a;
        break;
    case SIDE_CONDITION_STEALTH_ROCK:
        message = 0x9e;
        break;
    case SIDE_CONDITION_RAINBOW:
        message = 0xa6;
        break;
    case SIDE_CONDITION_SEA_OF_FIRE:
        message = 0xaa;
        break;
    case SIDE_CONDITION_SWAMP:
        message = 0xae;
        break;
    }
    if (message >= 0) {
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, message, side, SC_MESSAGE_ARG_END);
    }
}

void ServerControl_TurnCheckFieldEffects(BattleServerFlow *flow) {
    FieldStatusTurnCheck(ServerControl_FieldEffectEndCallback, flow);
    BattleServerCommandQueue_Put(flow->queue, SC_OP_FIELD_TURN_CHECK, 0);
}

void ServerControl_FieldEffectEndCallback(u32 effect, BattleServerFlow *flow) {
    ServerControl_FieldEffectEnd(flow, effect);
}

void ServerControl_FieldEffectEnd(BattleServerFlow *flow, u32 effect) {
    s32 message = -1;

    switch (effect) {
    case FIELD_CONDITION_TRICK_ROOM:
        message = 0x74;
        break;
    case FIELD_CONDITION_GRAVITY:
        message = 0x76;
        break;
    case FIELD_CONDITION_WONDER_ROOM:
        message = 0xb3;
        break;
    case FIELD_CONDITION_MAGIC_ROOM:
        message = 0xb5;
        break;
    }
    if (message >= 0) {
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, message, SC_MESSAGE_ARG_END);
    }
    BattleServerCommandQueue_Put(flow->queue, SC_OP_REMOVE_FIELD_EFFECT, (u8)effect);
    if (effect == FIELD_CONDITION_MAGIC_ROOM) {
        BattleMon *mon;

        StoreBattleMonsSpeedOrder(flow, flow->tempMons);
        BattleMonSet_ResetIndex(flow->tempMons);
        while ((mon = BattleMonSet_GetNext(flow->tempMons)) != NULL) {
            if (CanPokemonBattle(mon)) {
                ServerControl_CheckItemReaction(flow, mon, 0);
            }
        }
    }
}

BOOL ServerControl_TurnCheckWeather(BattleServerFlow *flow, BattleMonSet *monSet) {
    u8 ended = FieldStatusDecWeatherTurns();
    u32 weather;
    BOOL damaged;
    BattleMon *mon;

    if (ended != 0) {
        BattleServerCommandQueue_Put(flow->queue, SC_WEATHER_END, ended);
        ServerControl_ChangeWeatherAfter(flow, 0);
        return FALSE;
    }
    damaged = FALSE;
    weather = ServerEvent_GetWeather(flow);
    BattleMonSet_ResetIndex(monSet);
    while ((mon = BattleMonSet_GetNext(monSet)) != NULL) {
        if (!IsFainted(mon) && !GetAdditionalConditionFlag(mon, 5) && !GetAdditionalConditionFlag(mon, 4)) {
            s32 damage;
            u32 state = PushState(&flow->actionState, 0x26cf);
            damage =
                ServerEvent_CheckWeatherDamage(flow, mon, weather, BattleCalculation_GetWeatherDamage(mon, weather));
            if (damage != 0) {
                ServerControl_WeatherDamage(flow, mon, weather, damage);
                damaged = TRUE;
            }
            PopState(&flow->actionState, state, 0x26db);
            ServerControl_CheckFainted(flow, mon);
        }
    }
    if (damaged) {
        ServerControl_ViewEffect(flow, 0x255, 6, 6, 0, 0);
    }
    return ServerControl_CheckExpGain(flow);
}

s32 ServerEvent_CheckWeatherDamage(BattleServerFlow *flow, BattleMon *mon, u32 weather, s32 damage) {
    u8 cancel;
    s32 value;
    s32 result;

    BattleEventVar_Push(0x26f1);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_WEATHER, weather);
    result = 0;
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, 0);
    BattleEventVar_SetValue(BATTLE_EVAR_DAMAGE, damage);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_WEATHER_DAMAGE);
    value = BattleEventVar_GetValue(BATTLE_EVAR_DAMAGE);
    cancel = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    BattleEventVar_Pop(0x26fa);
    if (!cancel) {
        result = value;
    }
    return result;
}

void ServerControl_WeatherDamage(BattleServerFlow *flow, BattleMon *mon, u32 weather, s32 damage) {
    u8 monId = GetMonID(mon);

    switch (weather) {
    case BTL_WEATHER_SANDSTORM:
        BattleHandler_StringSetup(&flow->message, 2, 0x18c);
        BattleHandler_AddArg(&flow->message, monId);
        break;
    case BTL_WEATHER_HAIL:
        BattleHandler_StringSetup(&flow->message, 2, 0x18f);
        BattleHandler_AddArg(&flow->message, monId);
        break;
    default:
        BattleHandler_StringClear(&flow->message);
        break;
    }
    if (damage > 0 && ServerControl_CheckSimpleDamageEnabled(flow, mon, damage)) {
        BattleHandler_SetString(flow, &flow->message);
        BattleHandler_StringClear(&flow->message);
        ServerControl_ViewEffect(flow, 0x290, BattleServerFlow_MonIDToPosition(flow, monId), 6, 0, 0);
        if ((s32)GetBattleMonStat(mon, BATTLEMON_HP) <= damage) {
            ServerControl_ViewEffect(flow, 0x255, 6, 6, 0, 0);
        }
        ServerControl_SimpleDamageCore(flow, mon, damage, NULL);
    }
}

BOOL ServerControl_CheckFainted(BattleServerFlow *flow, BattleMon *mon) {
    u8 monId = GetMonID(mon);

    if (!flow->faintRecorded[monId] && IsFainted(mon)) {
        BOOL bigLevelGap;
        u8 clientId;
        u8 playerClient;

        flow->faintRecorded[monId] = TRUE;
        BattleFaintRecord_Add(&flow->faintRecord, monId);
        if (!BattleSetup_IsBattleType(flow->mainModule, BATTLE_SETUP_FLAG_200) || GetClientIDFromMonID(monId) == 0) {
            if (flow->multiHitTargetId != monId) {
                BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0, monId, SC_MESSAGE_ARG_END);
            }
        }
        BattleServerCommandQueue_Put(flow->queue, SC_FAINT, monId);
        ServerControl_ClearMonDependentEffects(flow, mon, FALSE);
        Clear_ForFainted(mon);
        if (GetClientIDFromMonID(monId) == GetPlayerClientID(flow->mainModule)) {
            bigLevelGap = FALSE;
            s32 level = GetBattleMonStat(mon, BATTLEMON_LEVEL);
            if (level + 30 <= (s32)GetEnemyMaxLevel(flow)) {
                bigLevelGap = TRUE;
            }
            ChangeFriendshipWhenFainted(flow->mainModule, mon, bigLevelGap);
        }
        BattlePositionPokemon_RemoveMon(&flow->positionPokemon, monId);
        clientId = GetClientIDFromMonID(monId);
        playerClient = GetPlayerClientID(flow->mainModule);
        if (clientId == playerClient) {
            IncRecord(flow->mainModule, 0x4c);
        } else if (!IsAllyClientID(clientId, playerClient)) {
            IncRecord(flow->mainModule, 0x19);
            IncRecord(flow->mainModule, 0x52);
        }
        return TRUE;
    }
    return FALSE;
}

u32 GetEnemyMaxLevel(BattleServerFlow *flow) {
    u32 maxLevel = 1;
    u32 positionMax = GetValidPositionMax(flow->mainModule);
    u8 playerClient = GetPlayerClientID(flow->mainModule);
    u32 pos;

    for (pos = 0; pos <= positionMax; pos++) {
        if (!IsAllyClientID(playerClient, GetClientIDFromPosition(flow->mainModule, pos))) {
            u8 monId = GetExistPokemonID(&flow->positionPokemon, pos);
            if (monId != BATTLE_MONID_NONE) {
                u32 level = GetBattleMonStat(GetPokemonParam(flow->pokemonCon, monId), BATTLEMON_LEVEL);
                if (level > maxLevel) {
                    maxLevel = level;
                }
            }
        }
    }
    return maxLevel;
}

void ServerControl_ClearMonDependentEffects(BattleServerFlow *flow, BattleMon *mon, BOOL rotation) {
    BattleFlowMonIter iter;
    BattleMon *other;
    u8 monId = GetMonID(mon);

    ServerEvent_BeforeFaint(flow, mon);
    ServerControl_SkyDropCheckRelease(flow, mon, FALSE);
    if (!rotation) {
        AbilityEvent_RemoveItem(mon);
        ItemEvent_RemoveItem(mon);
    } else {
        AbilityEvent_ItemRotationSleep(mon);
        ItemEvent_ItemRotationSleep(mon);
    }
    RemoveForceAll(mon);
    BattleFlowMonIter_Init(&iter, flow);
    BattleFlowMonIter_SetRotation(&iter, flow);
    while (BattleFlowMonIter_Next(&iter, flow, &other)) {
        BattleMon_CureConditionsFromMon(other, monId);
        BattleServerCommandQueue_Put(flow->queue, SC_OP_CURE_MON_DEPENDENT_CONDITIONS, GetMonID(other), monId);
    }
    FieldStatusRemoveDependPokemon(monId);
    BattleServerCommandQueue_Put(flow->queue, SC_OP_REMOVE_FIELD_EFFECT_DEPEND_MON, monId);
    if (!ServerControl_CheckMatchup(flow) &&
        (u16)GetBattleMonStat(mon, BATTLEMON_EFFECTIVE_ABILITY) == ABILITY_UNNERVE) {
        ServerControl_UnnerveAction(flow, mon);
    }
}

void ServerEvent_BeforeFaint(BattleServerFlow *flow, BattleMon *mon) {
    BattleEventVar_Push(0x27e8);
    BattleEventVar_SetValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_BEFORE_FAINT);
    BattleEventVar_Pop(0x27eb);
}

BOOL ServerControl_CheckExpGain(BattleServerFlow *flow) {
    BOOL result = FALSE;

    BattleMon_IsHp41(GetPokemonParam(flow->pokemonCon, 0));
    if (IsExpGainEnabled(flow->mainModule)) {
        u32 i;
        u32 count = BattleFaintRecord_GetCount(&flow->faintRecord, 0);

        BattleMon_IsHp41(GetPokemonParam(flow->pokemonCon, 0));
        for (i = 0; i < count; i++) {
            if (!BattleFaintRecord_IsHandled(&flow->faintRecord, 0, i)) {
                BattleMon *mon =
                    GetPokemonParam(flow->pokemonCon, BattleFaintRecord_GetMonId(&flow->faintRecord, 0, i));
                BattleMon_IsHp41(GetPokemonParam(flow->pokemonCon, 0));
                if (BattleSetup_GetBattleType(flow->mainModule) == BTL_TYPE_WILD && !flow->windowBgmPlayed &&
                    ServerControl_CheckMatchup(flow) && ServerControl_PlayerSideHasMons(flow)) {
                    BattleServerCommandQueue_Put(flow->queue, SC_PLAY_BGM, GetWindowBGM(flow->mainModule));
                    flow->windowBgmPlayed = 1;
                }
                if (ServerControl_GainExpFromFainted(flow, mon)) {
                    result = TRUE;
                }
                BattleFaintRecord_SetHandled(&flow->faintRecord, 0, i);
            }
        }
    }
    return result;
}

BOOL ServerControl_GainExpFromFainted(BattleServerFlow *flow, BattleMon *mon) {
    if (GetSideFromMonID(GetMonID(mon)) == 1) {
        BattleParty *party = GetPartyData(flow->pokemonCon, GetPlayerClientID(flow->mainModule));
        AddExpAndEVs(flow, party, mon, flow->expEntries);
        if (BattleSetup_GetBattleType(flow->mainModule) == BTL_TYPE_WILD) {
            u16 species = GetBattleMonSpecies(mon);
            GameBeaconSystem_SendDefeatMission(
                species, BattleSetup_IsBattleType(flow->mainModule, BATTLE_SETUP_FLAG_EFFECT_ENCOUNTER),
                BattleSetup_IsBattleType(flow->mainModule, BATTLE_SETUP_FLAG_DISGUISED));
        }
        return ServerControl_GiveExp(flow, party, flow->expEntries);
    }
    return FALSE;
}

BOOL ServerControl_GiveExp(BattleServerFlow *flow, BattleParty *party, const BattleFlowExpEntry *entries) {
    u32 remaining;
    u32 i;
    u8 monId;
    u32 message;
    BOOL result = FALSE;

    for (i = 0; i < 6; i++) {
        const BattleFlowExpEntry *entry = &entries[i];
        if (entries[i].exp != 0) {
            BattleMon *mon = BattleParty_GetMon(party, i);
            if ((s32)GetBattleMonStat(mon, BATTLEMON_LEVEL) < 100) {
                u32 exp = entry->exp;
                if (entry->boosted) {
                    message = 0x2b;
                } else {
                    message = 0x2a;
                }
                monId = GetMonID(mon);
                BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, (u16)message, monId, exp,
                                                    SC_MESSAGE_ARG_END);
                BattleServerCommandQueue_Put(flow->queue, SC_ADD_EVS, monId, entry->hp, entry->attack, entry->defense,
                                             entry->speed, entry->specialAttack, entry->specialDefense);
                remaining = exp;
                while (BattleMon_AddExp(mon, &remaining, &flow->levelUp)) {
                }
                BattleServerCommandQueue_Put(flow->queue, SC_EXP_GAIN, monId, exp);
                AddRecord(flow->mainModule, 0x1b, exp);
                result = TRUE;
            }
        }
    }
    return result;
}

BOOL ServerControl_HideTurnCancel(BattleServerFlow *flow, BattleMon *mon, u32 flag) {
    if (GetAdditionalConditionFlag(mon, flag)) {
        u8 monId = GetMonID(mon);
        scPut_ResetContFlag(flow, mon, flag);
        if (CheckCondition(mon, CONDITION_CHARGE)) {
            ServerControl_CureCondition(flow, mon, CONDITION_CHARGE, 0);
        }
        BattleServerCommandQueue_Put(flow->queue, SC_SET_MON_VISIBLE, monId, 0);
        ActionOrder_ForceDone(flow, monId);
        return TRUE;
    }
    return FALSE;
}

void ServerControl_ClearPendingCounter(BattleFlowEventParamBuf *work) {
    work->pendingCounter = 0;
}

void ServerDisplay_AddEffectAtPosition(BattleServerFlow *flow, BattleMon *mon, u32 effect) {
    u8 pos = GetBattlePosition(&flow->positionPokemon, GetMonID(mon));
    if (pos != BATTLE_POSITION_NONE) {
        BattleServerCommandQueue_Put(flow->queue, SC_EFFECT_BY_POSITION, pos, effect);
    }
}

void ServerDisplay_MustRecharge(BattleServerFlow *flow, BattleMon *mon) {
    ServerDisplay_SkyDropTargetAppear(flow, mon, 0x350);
}

void ServerDisplay_Confused(BattleServerFlow *flow, BattleMon *mon) {
    ServerDisplay_AddEffectAtPosition(flow, mon, 0x25b);
    BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x15c, GetMonID(mon), SC_MESSAGE_ARG_END);
}

void ServerDisplay_InLove(BattleServerFlow *flow, BattleMon *mon) {
    u8 move = GetDisabledMove(mon, CONDITION_ATTRACT);
    ServerDisplay_AddEffectAtPosition(flow, mon, 0x25c);
    BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x14d, GetMonID(mon), move, SC_MESSAGE_ARG_END);
}

void ServerDisplay_ConfusionDamage(BattleServerFlow *flow, BattleMon *mon, u32 damage) {
    u8 monId = GetMonID(mon);
    BattleServerCommandQueue_Put(flow->queue, SC_CONFUSION_DAMAGE, monId);
    ServerDisplay_SimpleHP(flow, mon, -damage, TRUE);
    BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x50, monId, SC_MESSAGE_ARG_END);
}

void ServerControl_CureStatus(BattleServerFlow *flow, BattleMon *mon, u32 status, BOOL flag) {
    u8 monId = GetMonID(mon);

    CureCondition(mon);
    BattleServerCommandQueue_Put(flow->queue, SC_OP_CURE_CONDITION, monId);
    BattleServerCommandQueue_Put(flow->queue, SC_SET_GAUGE_STATUS, monId, 0);
    if (flag) {
        switch (status) {
        case CONDITION_SLEEP:
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x138, monId, SC_MESSAGE_ARG_END);
            break;
        case CONDITION_FREEZE:
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x126, monId, SC_MESSAGE_ARG_END);
            break;
        default:
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x156, monId, SC_MESSAGE_ARG_END);
            break;
        }
    }
}

void ServerDisplay_MoveMessage(BattleServerFlow *flow, BattleMon *mon, u16 move) {
    BattleServerCommandQueue_Put(flow->queue, SC_MOVE_MESSAGE, GetMonID(mon), move);
}

void ServerControl_CureCondition(BattleServerFlow *flow, BattleMon *mon, s32 condition, BattleCondition *prev) {
    if (condition != 0) {
        u8 monId = GetMonID(mon);
        if (prev != NULL) {
            *prev = GetConditionContinuationParam(mon, condition);
        }
        if (condition < 6) {
            CureCondition(mon);
            BattleServerCommandQueue_Put(flow->queue, SC_OP_CURE_CONDITION, monId);
            if (GetBattlePosition(&flow->positionPokemon, monId) != BATTLE_POSITION_NONE) {
                BattleServerCommandQueue_Put(flow->queue, SC_SET_GAUGE_STATUS, monId, 0);
            }
        } else {
            CureMoveCondition(mon, condition);
            BattleServerCommandQueue_Put(flow->queue, SC_OP_CURE_MOVE_CONDITION, monId, (u16)condition);
        }
    }
}

s32 ConvertConditionCode(BattleMon *mon, s32 *condition) {
    s32 result = 0;
    u32 status = GetBattleMonStatus(mon);

    switch (*condition) {
    case CONDITION_NONE:
        break;
    case CONDITION_ANY_STATUS:
        if (status != 0) {
            result = status;
        }
        *condition = 0;
        break;
    case 0x25:
        if (status != 0) {
            result = status;
            *condition = CONDITION_CONFUSION;
        } else {
            if (CheckCondition(mon, CONDITION_CONFUSION)) {
                result = CONDITION_CONFUSION;
            }
            *condition = 0;
        }
        break;
    case 0x26: {
        s32 found = BattleCalculation_FindMentalHerbCondition(mon);
        if (found != 0) {
            return found;
        }
        *condition = result;
        return found;
    }
    default:
        if (CheckCondition(mon, *condition)) {
            result = *condition;
        }
        *condition = 0;
        break;
    }
    return result;
}

void ServerDisplay_MoveFailed(BattleServerFlow *flow, BattleMon *mon, u16 move) {
    BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x47, SC_MESSAGE_ARG_END);
}

void ServerDisplay_MoveAvoided(BattleServerFlow *flow, BattleMon *mon, u16 move) {
    BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0xd5, GetMonID(mon), SC_MESSAGE_ARG_END);
}

void ServerDisplay_DoesntAffect(BattleServerFlow *flow, BattleMon *mon) {
    BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0xd2, GetMonID(mon), SC_MESSAGE_ARG_END);
}

void ServerDisplay_Unaffected(BattleServerFlow *flow, BattleMon *mon) {
    BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0xd8, GetMonID(mon), SC_MESSAGE_ARG_END);
}

void ServerDisplay_Damage(BattleServerFlow *flow, BattleFlowMoveParam *param, u32 count, u32 *effectiveness,
                          BattleMon **mons, u16 *damages, u8 *critical, BOOL multipleTargets) {
    u8 superEffective;
    u8 notVeryEffective;
    u32 kind;
    u32 i;

    notVeryEffective = 0;
    superEffective = 0;
    for (i = 0; i < count; i++) {
        s32 value;
        ServerDisplay_DecreaseHP(flow, mons[i], damages[i]);
        value = effectiveness[i];
        if (value > 3) {
            superEffective++;
        }
        if (value < 3) {
            notVeryEffective++;
        }
    }
    if (superEffective) {
        kind = 2;
    } else if (notVeryEffective) {
        kind = 3;
    } else {
        kind = 1;
    }
    BattleServerCommandQueue_Put(flow->queue, SC_DAMAGE_PLURAL, (u8)count, (u8)kind, param->move);
    for (i = 0; i < count; i++) {
        BattleServerCommandQueue_PutByte(flow->queue, GetMonID(mons[i]));
    }
}

// How many mons an effectiveness message names
enum {
    BATTLE_EFFECTIVENESS_MON_COUNT_1 = 1,
    BATTLE_EFFECTIVENESS_MON_COUNT_2 = 2,
    BATTLE_EFFECTIVENESS_MON_COUNT_3 = 3,
};

void ServerDisplay_EffectivenessMessageMulti(BattleServerFlow *flow, u32 count, u32 *effectiveness, BattleMon **mons,
                                             BOOL multipleTargets) {
    u8 monIds[3];
    u8 notVeryEffective;
    u8 superEffective;
    u32 i;

    notVeryEffective = 0;
    superEffective = 0;
    for (i = 0; i < count; i++) {
        s32 value = effectiveness[i];
        if (value > 3) {
            superEffective++;
        }
        if (value < 3) {
            notVeryEffective++;
        }
    }
    if (multipleTargets) {
        if (superEffective) {
            u8 n = 0;
            for (i = 0; i < count; i++) {
                if ((s32)effectiveness[i] > 3) {
                    monIds[n++] = GetMonID(mons[i]);
                }
            }
            switch (superEffective) {
            case BATTLE_EFFECTIVENESS_MON_COUNT_1:
                BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 6, monIds[0], SC_MESSAGE_ARG_END);
                break;
            case BATTLE_EFFECTIVENESS_MON_COUNT_2:
                BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 9, monIds[0], monIds[1],
                                                    SC_MESSAGE_ARG_END);
                break;
            case BATTLE_EFFECTIVENESS_MON_COUNT_3:
                BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0xc, monIds[0], monIds[1], monIds[2],
                                                    SC_MESSAGE_ARG_END);
                break;
            }
        }
        if (notVeryEffective) {
            u8 n;
            for (i = 0, n = 0; i < count; i++) {
                if ((s32)effectiveness[i] < 3) {
                    monIds[n++] = GetMonID(mons[i]);
                }
            }
            switch (notVeryEffective) {
            case BATTLE_EFFECTIVENESS_MON_COUNT_1:
                BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0xf, monIds[0], SC_MESSAGE_ARG_END);
                break;
            case BATTLE_EFFECTIVENESS_MON_COUNT_2:
                BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x12, monIds[0], monIds[1],
                                                    SC_MESSAGE_ARG_END);
                break;
            case BATTLE_EFFECTIVENESS_MON_COUNT_3:
                BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x15, monIds[0], monIds[1], monIds[2],
                                                    SC_MESSAGE_ARG_END);
                break;
            }
        }
    } else if (superEffective) {
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x4e, SC_MESSAGE_ARG_END);
    } else if (notVeryEffective) {
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x4f, SC_MESSAGE_ARG_END);
    }
}

void ServerDisplay_CriticalHitMessage(BattleServerFlow *flow, u32 count, BattleMon **mons, u8 *critical,
                                      BOOL multipleTargets) {
    u32 i;

    for (i = 0; i < count; i++) {
        if (critical[i]) {
            if (multipleTargets) {
                BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x180, GetMonID(mons[i]),
                                                    SC_MESSAGE_ARG_END);
            } else {
                BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x51, SC_MESSAGE_ARG_END);
            }
        }
    }
}

// Function names from swan.
void ServerDisplay_AbilityPopupAdd(BattleServerFlow *handler, BattleMon *mon) {
    BattleServerCommandQueue_Put(handler->queue, SC_ABILITY_POPUP_IN, GetMonID(mon));
}

void ServerDisplay_AbilityPopupRemove(BattleServerFlow *handler, BattleMon *mon) {
    BattleServerCommandQueue_Put(handler->queue, SC_ABILITY_POPUP_OUT, GetMonID(mon));
}

void ServerDisplay_StatChangeLimit(BattleServerFlow *flow, BattleMon *mon, u32 stat, s32 change) {
    u8 monId = GetMonID(mon);
    if (change > 0) {
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x99, monId, stat, SC_MESSAGE_ARG_END);
    } else {
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0xae, monId, stat, SC_MESSAGE_ARG_END);
    }
}

void ServerDisplay_StatChange(BattleServerFlow *flow, BattleMon *mon, u32 stat, s32 change, u16 context, BOOL flag) {
    u8 monId = GetMonID(mon);

    if (change > 0) {
        u32 actual = BattleMon_RaiseStatStage(mon, stat, change);
        BattleServerCommandQueue_Put(flow->queue, SC_OP_RAISE_STAT_STAGE, monId, (u8)stat, (u8)actual);
        BattleServerCommandQueue_Put(flow->queue, SC_STAT_UP_EFFECT, monId, (u8)stat, (u8)actual);
        if (flag) {
            if (context == 0) {
                BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x1b, monId, stat, actual,
                                                    SC_MESSAGE_ARG_END);
            } else {
                BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x3aa, monId, context, stat, actual,
                                                    SC_MESSAGE_ARG_END);
            }
        }
    } else {
        u32 actual = BattleMon_LowerStatStage(mon, stat, -change);
        BattleServerCommandQueue_Put(flow->queue, SC_OP_LOWER_STAT_STAGE, monId, (u8)stat, (u8)actual);
        BattleServerCommandQueue_Put(flow->queue, SC_STAT_DOWN_EFFECT, monId, (u8)stat, (u8)actual);
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x5a, monId, stat, actual, SC_MESSAGE_ARG_END);
    }
}

void ServerDisplay_SimpleHP(BattleServerFlow *flow, BattleMon *mon, s32 amount, BOOL show) {
    u8 monId = GetMonID(mon);

    if (amount > 0) {
        HPAdd(mon, amount);
        BattleServerCommandQueue_Put(flow->queue, SC_OP_ADD_HP, monId, (u16)amount);
    } else if (amount < 0) {
        ServerDisplay_DecreaseHP(flow, mon, -amount);
    }
    if (show && GetBattlePosition(&flow->positionPokemon, monId) != BATTLE_POSITION_NONE) {
        BattleServerCommandQueue_Put(flow->queue, SC_UPDATE_HP_GAUGE, monId);
    }
}

void ServerDisplay_FaintPokemon(BattleServerFlow *flow, BattleMon *mon, u32 flag) {
    u32 hp = GetBattleMonStat(mon, BATTLEMON_HP);
    u8 monId = GetMonID(mon);

    HPZero(mon);
    BattleServerCommandQueue_Put(flow->queue, SC_OP_ZERO_HP, monId);
    BattleServerCommandQueue_Put(flow->queue, SC_FAINT_HP_GAUGE, monId, flag);
}

void ServerDisplay_AddCondition(BattleServerFlow *flow, BattleMon *mon, s32 condition, BattleCondition value) {
    u8 monId = GetMonID(mon);

    SetMoveCondition(mon, condition, value);
    BattleServerCommandQueue_Put(flow->queue, SC_OP_SET_CONDITION, monId, (u8)condition, value);
    // The major status conditions show an icon, and a bad poisoning has its own after the last of them
    if (condition < CONDITION_CONFUSION) {
        if (condition == CONDITION_POISON && Condition_IsBadlyPoisoned(value)) {
            condition = CONDITION_POISON + 1;
        }
        BattleServerCommandQueue_Put(flow->queue, SC_SET_GAUGE_STATUS, monId, condition);
    }
}

void AddConditionCheckFailStandard(BattleServerFlow *flow, BattleMon *mon, u32 cause, u32 condition) {
    u8 monId = GetMonID(mon);

    switch (cause) {
    case BATTLE_ADD_CONDITION_FAIL_PRESENT:
        switch (condition) {
        case CONDITION_POISON:
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0xf9, monId, SC_MESSAGE_ARG_END);
            break;
        case CONDITION_BURN:
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x10b, monId, SC_MESSAGE_ARG_END);
            break;
        case CONDITION_PARALYSIS:
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x11a, monId, SC_MESSAGE_ARG_END);
            break;
        case CONDITION_SLEEP:
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x13b, monId, SC_MESSAGE_ARG_END);
            break;
        case CONDITION_FREEZE:
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x129, monId, SC_MESSAGE_ARG_END);
            break;
        case CONDITION_CONFUSION:
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x162, monId, SC_MESSAGE_ARG_END);
            break;
        case CONDITION_HEAL_BLOCK:
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x18, monId, SC_MESSAGE_ARG_END);
            break;
        case CONDITION_PERISH_SONG:
            return;
        case CONDITION_NONE:
        default:
            BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x47, SC_MESSAGE_ARG_END);
            break;
        }
        flow->failMessageShown = 1;
        break;
    case BATTLE_ADD_CONDITION_FAIL_IMMUNE:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0xd2, monId, SC_MESSAGE_ARG_END);
        flow->failMessageShown = 1;
        break;
    default:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x47, SC_MESSAGE_ARG_END);
        flow->failMessageShown = 1;
        break;
    }
}

void ServerDisplay_SkyDropTargetAppear(BattleServerFlow *flow, BattleMon *mon, u16 message) {
    BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, message, GetMonID(mon), SC_MESSAGE_ARG_END);
}

// How many arguments a battle message carries, which the ServerDisplay_*Message functions write out
enum {
    BATTLE_MESSAGE_ARGS_1 = 1,
    BATTLE_MESSAGE_ARGS_2 = 2,
    BATTLE_MESSAGE_ARGS_3 = 3,
    BATTLE_MESSAGE_ARGS_4 = 4,
};

void ServerDisplay_StandardMessage(BattleServerFlow *flow, u16 message, u32 count, const u32 *args) {
    switch (count) {
    default:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, message, SC_MESSAGE_ARG_END);
        break;
    case BATTLE_MESSAGE_ARGS_1:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, message, args[0], SC_MESSAGE_ARG_END);
        break;
    case BATTLE_MESSAGE_ARGS_2:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, message, args[0], args[1], SC_MESSAGE_ARG_END);
        break;
    case BATTLE_MESSAGE_ARGS_3:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, message, args[0], args[1], args[2],
                                            SC_MESSAGE_ARG_END);
        break;
    case BATTLE_MESSAGE_ARGS_4:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, message, args[0], args[1], args[2], args[3],
                                            SC_MESSAGE_ARG_END);
        break;
    }
}

void ServerDisplay_StandardMessageEx(BattleServerFlow *flow, u16 message, u16 soundEffect, u32 count, const u32 *args) {
    switch (count) {
    default:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD_SE, message, soundEffect, SC_MESSAGE_ARG_END);
        break;
    case BATTLE_MESSAGE_ARGS_1:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD_SE, message, soundEffect, args[0],
                                            SC_MESSAGE_ARG_END);
        break;
    case BATTLE_MESSAGE_ARGS_2:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD_SE, message, soundEffect, args[0], args[1],
                                            SC_MESSAGE_ARG_END);
        break;
    case BATTLE_MESSAGE_ARGS_3:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD_SE, message, soundEffect, args[0], args[1],
                                            args[2], SC_MESSAGE_ARG_END);
        break;
    case BATTLE_MESSAGE_ARGS_4:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD_SE, message, soundEffect, args[0], args[1],
                                            args[2], args[3], SC_MESSAGE_ARG_END);
        break;
    }
}

void ServerDisplay_SetMessage(BattleServerFlow *flow, u16 message, u32 count, const u32 *args) {
    switch (count) {
    default:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, message, SC_MESSAGE_ARG_END);
        break;
    case BATTLE_MESSAGE_ARGS_1:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, message, args[0], SC_MESSAGE_ARG_END);
        break;
    case BATTLE_MESSAGE_ARGS_2:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, message, args[0], args[1], SC_MESSAGE_ARG_END);
        break;
    case BATTLE_MESSAGE_ARGS_3:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, message, args[0], args[1], args[2],
                                            SC_MESSAGE_ARG_END);
        break;
    case BATTLE_MESSAGE_ARGS_4:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, message, args[0], args[1], args[2], args[3],
                                            SC_MESSAGE_ARG_END);
        break;
    }
}

void ServerDisplay_SetMessageEx(BattleServerFlow *flow, u16 message, u16 soundEffect, u32 count, const u32 *args) {
    switch (count) {
    default:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET_SE, message, soundEffect, SC_MESSAGE_ARG_END);
        break;
    case BATTLE_MESSAGE_ARGS_1:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET_SE, message, soundEffect, args[0],
                                            SC_MESSAGE_ARG_END);
        break;
    case BATTLE_MESSAGE_ARGS_2:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET_SE, message, soundEffect, args[0], args[1],
                                            SC_MESSAGE_ARG_END);
        break;
    case BATTLE_MESSAGE_ARGS_3:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET_SE, message, soundEffect, args[0], args[1],
                                            args[2], SC_MESSAGE_ARG_END);
        break;
    case BATTLE_MESSAGE_ARGS_4:
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET_SE, message, soundEffect, args[0], args[1],
                                            args[2], args[3], SC_MESSAGE_ARG_END);
        break;
    }
}

void ServerDisplay_DecreaseHP(BattleServerFlow *flow, BattleMon *mon, u32 damage) {
    if (!ReturnZero(flow->mainModule, 4)) {
        HPSub(mon, damage);
        BattleServerCommandQueue_Put(flow->queue, SC_OP_SUBTRACT_HP, GetMonID(mon), (u16)damage);
    }
}

void ServerDisplay_RecoverPP(BattleServerFlow *flow, BattleMon *mon, u8 slot, u8 amount, BOOL original) {
    u8 monId = GetMonID(mon);

    if (original) {
        Move_IncrementPP_Org(mon, slot, amount);
        BattleServerCommandQueue_Put(flow->queue, SC_OP_ADD_ORIGINAL_PP, monId, slot, amount);
    } else {
        Move_IncrementPP(mon, slot, amount);
        BattleServerCommandQueue_Put(flow->queue, SC_OP_ADD_PP, monId, slot, amount);
    }
}

void ServerDisplay_UseHeldItem(BattleServerFlow *flow, BattleMon *mon) {
    BattleServerCommandQueue_Put(flow->queue, SC_USE_HELD_ITEM, GetMonID(mon));
}

// Function names from swan.
void scPut_SetContFlag(BattleServerFlow *handler, BattleMon *mon, u32 flag) {
    BattleMon_SetConditionFlag(mon, flag);
    BattleServerCommandQueue_Put(handler->queue, SC_OP_SET_CONDITION_FLAG, GetMonID(mon), flag);
}

void scPut_ResetContFlag(BattleServerFlow *handler, BattleMon *mon, u32 flag) {
    BattleMon_ClearConditionFlag(mon, flag);
    BattleServerCommandQueue_Put(handler->queue, SC_OP_CLEAR_CONDITION_FLAG, GetMonID(mon), flag);
}

void ServerDisplay_SetTurnFlag(BattleServerFlow *handler, BattleMon *mon, u32 flag) {
    BattleMon_SetTurnFlag(mon, flag);
    BattleServerCommandQueue_Put(handler->queue, SC_OP_SET_TURN_FLAG, GetMonID(mon), flag);
}

void ServerControl_UpdateIllusion(BattleServerFlow *flow, BattleFlowClientList *list) {
    u32 i;
    BattleParty *party;

    for (i = 0; i < list->count; i++) {
        party = GetPartyData(flow->pokemonCon, list->clientIds[i]);
        BattleServerCommandQueue_Put(flow->queue, SC_OP_SETUP_ILLUSION, list->clientIds[i]);
        UpdatePartyIllusionDisguises(flow->mainModule, party, list->clientIds[i]);
    }
}

u32 ServerEvent_InterruptSwitch(BattleServerFlow *flow, BattleMon *mon) {
    u32 i;
    u16 move;

    // Pursuit strikes a mon that is switching out before it leaves
    for (i = 0; i < flow->actionOrderCount; i++) {
        if (flow->actionOrder[i].mon != mon && !flow->actionOrder[i].done) {
            move = ActionOrder_GetMove(&flow->actionOrder[i]);
            if (move == MOVE_PURSUIT &&
                MoveEvent_AddItem(flow->actionOrder[i].mon, move,
                                  GetBattleMonStat(flow->actionOrder[i].mon, BATTLEMON_SPEED))) {
                flow->actionOrder[i].interrupting = TRUE;
            }
        }
    }
    flow->interruptCount = 0;
    BattleEventVar_Push(0x2c37);
    BattleEventVar_SetConstValue(BATTLE_EVAR_TARGET_1, GetMonID(mon));
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_INTERRUPT_SWITCH);
    BattleEventVar_Pop(0x2c3a);
    for (i = 0; i < flow->actionOrderCount; i++) {
        if (flow->actionOrder[i].interrupting) {
            move = ActionOrder_GetMove(&flow->actionOrder[i]);
            if (move == MOVE_PURSUIT) {
                RemoveForce(flow->actionOrder[i].mon, move);
            }
            flow->actionOrder[i].interrupting = FALSE;
        }
    }
    return flow->interruptCount;
}

BOOL ServerEvent_GetCalledMove(BattleServerFlow *flow, BattleMon *mon, u16 move, u8 target,
                               BattleFlowCalledMove *called) {
    BOOL failed;

    BattleEventVar_Push(0x2c5e);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_ORIGINAL_TARGET_POSITION, target);
    BattleEventVar_SetValue(BATTLE_EVAR_MOVE, 0);
    BattleEventVar_SetValue(BATTLE_EVAR_TARGET_POSITION, BATTLE_POSITION_NONE);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_GET_CALLED_MOVE);
    called->move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
    called->target = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_POSITION);
    failed = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    BattleEventVar_Pop(0x2c6b);
    return !failed;
}

u8 ServerEvent_CheckSpecialPriority(BattleServerFlow *flow, BattleMon *mon) {
    u8 result;

    BattleEventVar_Push(0x2c7c);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_SPECIAL_PRIORITY, 1);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_SPECIAL_PRIORITY);
    result = BattleEventVar_GetValue(BATTLE_EVAR_SPECIAL_PRIORITY);
    BattleEventVar_Pop(0x2c81);
    return result;
}

void ServerEvent_BeforeFight(BattleServerFlow *flow, BattleMon *mon, u16 move) {
    BattleEventVar_Push(0x2c91);
    BattleEventVar_SetValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetValue(BATTLE_EVAR_MOVE, move);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_BEFORE_FIGHT);
    BattleEventVar_Pop(0x2c95);
}

// A confused mon hurts itself, with a typeless 40 power physical attack on itself
u16 ServerControl_ConfusionDamage(BattleServerFlow *flow, BattleMon *mon) {
    u32 attack;
    u32 defense;
    u32 cause;
    u16 damage;

    attack = GetBattleMonStat(mon, BATTLEMON_ATTACK);
    defense = GetBattleMonStat(mon, BATTLEMON_DEFENSE);
    damage = CalculationBaseDamage(40, attack, GetBattleMonStat(mon, BATTLEMON_LEVEL), defense);
    damage = damage * (100 - BattleRandom(16)) / 100;
    if (damage == 0) {
        damage = 1;
    }
    cause = ServerEvent_CheckEndure(flow, mon, mon, 0, &damage);
    ServerDisplay_ConfusionDamage(flow, mon, damage);
    if (cause) {
        ServerControl_Endure(flow, mon, cause);
    }
    return damage;
}

BOOL ServerEvent_SetMoveMessage(BattleServerFlow *flow, BattleMon *mon, u16 move, u16 actualMove,
                                BattleHandlerString *string) {
    BOOL result;

    BattleHandler_StringClear(string);
    BattleEventVar_Push(0x2ccf);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, actualMove);
    BattleEventVar_SetConstValue(BATTLE_EVAR_STRING, (s32)string);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_SET_MOVE_MESSAGE);
    result = BattleEventVar_GetValue(BATTLE_EVAR_FLAG);
    BattleEventVar_Pop(0x2cd6);
    return result;
}

void ServerEvent_GetMoveParam(BattleServerFlow *flow, u16 move, BattleMon *mon, BattleFlowMoveParam *param) {
    BattleEventVar_Push(0x2ce7);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_MOVE_TYPE, PML_MoveGetType(move));
    BattleEventVar_SetValue(BATTLE_EVAR_USER_TYPE, GetPokemonType(mon));
    BattleEventVar_SetValue(BATTLE_EVAR_MOVE_CATEGORY, PML_MoveGetCategory(move));
    BattleEventVar_SetValue(BATTLE_EVAR_TARGET_TYPE, PML_MoveGetParam(move, MOVE_PARAM_TARGET));
    BattleEventVar_SetRewriteOnceValue(0x4b, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_GET_MOVE_PARAM);
    param->move = move;
    param->originalMove = move;
    param->type = BattleEventVar_GetValue(BATTLE_EVAR_MOVE_TYPE);
    param->userType = BattleEventVar_GetValue(BATTLE_EVAR_USER_TYPE);
    param->category = BattleEventVar_GetValue(BATTLE_EVAR_MOVE_CATEGORY);
    param->targetType = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_TYPE);
    param->flags.raw = 0;
    if (BattleEventVar_GetValue(0x4b)) {
        param->type = TYPE_NULL;
    }
    BattleEventVar_Pop(0x2d04);
}

void ServerEvent_MoveExecuteFail(BattleServerFlow *flow, BattleMon *mon, u16 move, u32 cause) {
    BattleEventVar_Push(0x2d13);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_FAIL_CAUSE, cause);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_MOVE_EXECUTE_FAIL);
    BattleEventVar_Pop(0x2d18);
}

u32 ServerEvent_MoveExecuteStart(BattleServerFlow *flow, BattleMon *mon, u16 move, BattleMonSet *targets) {
    u32 count;
    u32 i;
    u32 result;
    u16 newMove;

    count = BattleMonSet_GetCount(targets);
    BattleEventVar_Push(0x2d2c);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_TARGET_COUNT, count);
    for (i = 0; i < count; i++) {
        BattleEventVar_SetConstValue(BATTLE_EVAR_TARGET_1 + i, GetMonID(BattleMonSet_Get(targets, i)));
    }
    BattleEventVar_SetRewriteOnceValue(0x3e, 0);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_ANIM_MOVE, 0);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_MOVE_EXECUTE_START);
    result = BattleEventVar_GetValue(0x3e);
    newMove = BattleEventVar_GetValue(BATTLE_EVAR_ANIM_MOVE);
    BattleEventVar_Pop(0x2d3d);
    if (newMove) {
        flow->moveEffect->animMove = newMove;
    }
    return result;
}

BOOL ServerEvent_CheckProtectBreak(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, u16 move) {
    BOOL result;

    BattleEventVar_Push(0x2d55);
    BattleEventVar_SetValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetValue(BATTLE_EVAR_FLAG, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_PROTECT_BREAK);
    result = BattleEventVar_GetValue(BATTLE_EVAR_FLAG);
    BattleEventVar_Pop(0x2d5a);
    return result;
}

BOOL ServerEvent_CheckChargeFail(BattleServerFlow *flow, BattleMon *mon, BattleMonSet *targets) {
    BattleMon *target;
    BOOL result;

    target = BattleMonSet_Get(targets, 0);
    BattleEventVar_Push(0x2d6e);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, target != NULL ? GetMonID(target) : BATTLE_MONID_NONE);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_CHARGE_FAIL);
    result = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    BattleEventVar_Pop(0x2d74);
    return result;
}

BOOL ServerEvent_CheckChargeSkip(BattleServerFlow *flow, BattleMon *mon, u16 move) {
    BOOL result;

    BattleEventVar_Push(0x2d85);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, move);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_CHARGE_SKIP);
    result = BattleEventVar_GetValue(BATTLE_EVAR_FLAG);
    BattleEventVar_Pop(0x2d8b);
    return result;
}

BOOL ServerEvent_ChargeStart(BattleServerFlow *flow, BattleMon *mon, BattleMonSet *targets, u16 move, u8 *monId,
                             BOOL *failed) {
    u32 count;
    u32 i;
    BOOL stopped;

    count = BattleMonSet_GetCount(targets);
    BattleEventVar_Push(0x2d9f);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_TARGET_COUNT, count);
    if (count != 0) {
        for (i = 0; i < count; i++) {
            BattleEventVar_SetConstValue(BATTLE_EVAR_TARGET_1 + i, GetMonID(BattleMonSet_Get(targets, i)));
        }
    } else {
        BattleEventVar_SetConstValue(BATTLE_EVAR_TARGET_1, BATTLE_MONID_NONE);
    }
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, FALSE);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, FALSE);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_MESSAGE_FLAG, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHARGE_START);
    if (BattleEventVar_GetValue(BATTLE_EVAR_FLAG)) {
        *monId = BattleEventVar_GetValue(BATTLE_EVAR_TARGET_1);
    } else {
        *monId = BATTLE_MONID_NONE;
    }
    *failed = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_MESSAGE_FLAG);
    stopped = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    BattleEventVar_Pop(0x2dbc);
    return stopped ? FALSE : TRUE;
}

void ServerEvent_ChargeStartFixed(BattleServerFlow *flow, BattleMon *mon) {
    BattleEventVar_Push(0x2dcb);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHARGE_START_FIXED);
    BattleEventVar_Pop(0x2dce);
}

void ServerEvent_ChargeSkipFixed(BattleServerFlow *flow, BattleMon *mon, u16 move) {
    BattleEventVar_Push(0x2ddc);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHARGE_SKIP_FIXED);
    BattleEventVar_Pop(0x2ddf);
}

u32 ServerEvent_ChargeRelease(BattleServerFlow *flow, BattleMon *mon, BattleMonSet *targets, u16 move) {
    u32 count;
    u32 i;
    u8 failed;

    count = BattleMonSet_GetCount(targets);
    BattleEventVar_Push(0x2df2);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, FALSE);
    BattleEventVar_SetConstValue(BATTLE_EVAR_TARGET_COUNT, count);
    for (i = 0; i < count; i++) {
        BattleEventVar_SetConstValue(BATTLE_EVAR_TARGET_1 + i, GetMonID(BattleMonSet_Get(targets, i)));
    }
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHARGE_RELEASE);
    failed = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    BattleEventVar_Pop(0x2dfd);
    return failed ? FALSE : TRUE;
}

BOOL ServerEvent_CheckSemiInvulnAvoid(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, u16 move) {
    BOOL result = FALSE;
    u32 status;

    status = BattleMon_GetSemiInvulnFlag(target);
    if (status != BATTLE_SEMI_INVULN_NONE) {
        BattleEventVar_Push(0x2e14);
        BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
        BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
        BattleEventVar_SetConstValue(BATTLE_EVAR_SEMI_INVULN_STATE, status);
        BattleEventVar_SetRewriteOnceValue(0x42, TRUE);
        BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_SEMI_INVULN_AVOID);
        if (BattleEventVar_GetValue(0x42)) {
            result = TRUE;
        }
        BattleEventVar_Pop(0x2e1e);
    }
    return result;
}

BOOL ServerEvent_CheckAlwaysHit(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, u16 move) {
    BOOL result;

    result = PML_MoveIsAlwaysHit(move);
    if (!result) {
        BattleEventVar_Push(0x2e34);
        BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
        BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, FALSE);
        BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_ALWAYS_HIT);
        result = BattleEventVar_GetValue(BATTLE_EVAR_FLAG);
        BattleEventVar_Pop(0x2e39);
    }
    return result;
}

u32 ServerEvent_GetMoveAccuracy(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, BattleFlowMoveParam *param) {
    u32 accuracy;
    u32 ratio;

    accuracy = PML_MoveGetParam(param->move, MOVE_PARAM_ACCURACY);
    BattleEventVar_Push(0x2e4e);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_CATEGORY, param->category);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_ACCURACY, accuracy);
    BattleEventVar_SetMulValue(BATTLE_EVAR_RATIO, 0x1000, 0x19a, 0x20000);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_GET_MOVE_ACCURACY);
    accuracy = BattleEventVar_GetValue(BATTLE_EVAR_ACCURACY);
    ratio = BattleEventVar_GetValue(BATTLE_EVAR_RATIO);
    BattleEventVar_Pop(0x2e58);
    return fixed_round(accuracy, ratio);
}

// Whether a one-hit KO move hits: never a mon of a higher level, and more likely for each level the attacker has
// over the target
BOOL ServerEvent_CheckOHKOHit(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, u16 move) {
    u8 attackerLevel;
    u8 targetLevel;
    u8 accuracy;
    BOOL failed;
    BOOL result;

    attackerLevel = GetBattleMonStat(attacker, BATTLEMON_LEVEL);
    targetLevel = GetBattleMonStat(target, BATTLEMON_LEVEL);
    if (attackerLevel < targetLevel) {
        return FALSE;
    }
    BattleEventVar_Push(0x2e79);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    result = FALSE;
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_OHKO_HIT);
    failed = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    BattleEventVar_Pop(0x2e7f);
    if (failed) {
        return FALSE;
    }
    if (IsGuaranteedHit(flow, attacker, target)) {
        result = TRUE;
    } else {
        accuracy = PML_MoveGetParam(move, MOVE_PARAM_ACCURACY);
        accuracy += attackerLevel - targetLevel;
        if (BattleRandom(100) < accuracy) {
            result = TRUE;
        }
    }
    return result;
}

BOOL ServerEvent_CheckDamageToRecover(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target,
                                      BattleFlowMoveParam *param) {
    BOOL result;

    BattleEventVar_Push(0x2ea2);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_TYPE, param->type);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_DAMAGE_TO_RECOVER);
    result = BattleEventVar_GetValue(BATTLE_EVAR_FLAG);
    BattleEventVar_Pop(0x2ea9);
    return result;
}

void ServerEvent_ApplyDamageToRecover(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target) {
    BattleEventVar_Push(0x2eb7);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_APPLY_DAMAGE_TO_RECOVER);
    BattleEventVar_Pop(0x2ebb);
}

// Whether a move lands a critical hit
BOOL ServerEvent_CheckCritical(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, u16 move) {
    u16 stage;
    BOOL critical;
    s32 value;

    stage = PML_MoveGetParam(move, MOVE_PARAM_CRIT_STAGE);
    stage += BattleMon_GetCritStage(attacker);
    BattleEventVar_Push(0x2ecf);
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetValue(BATTLE_EVAR_CRITICAL_STAGE, stage);
    critical = FALSE;
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_CRITICAL);
    if (!BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG)) {
        if (PML_MoveIsAlwaysCrit(move)) {
            critical = TRUE;
        } else {
            value = BattleEventVar_GetValue(BATTLE_EVAR_CRITICAL_STAGE);
            if (value > 4) {
                value = 4;
            }
            stage = value;
            critical = BattleCalculation_RollCritical(stage);
        }
        if (ReturnZero(flow->mainModule, 3)) {
            critical = TRUE;
        }
    }
    BattleEventVar_Pop(0x2ee6);
    return critical;
}

// Which share of HP a move's recoil takes
enum {
    BATTLE_RECOIL_NONE = 0,
    // A share of the damage dealt
    BATTLE_RECOIL_DAMAGE = 1,
    // A share of the user's maximum HP
    BATTLE_RECOIL_MAX_HP = 2,
};

s32 ServerEvent_CalculationRecoil(BattleServerFlow *flow, BattleMon *mon, u16 move, s32 damage, BOOL *forced) {
    u8 monId;
    u8 ratio;
    u8 bonus;
    u8 failed;
    u8 force;
    u32 kind;

    monId = GetMonID(mon);
    // A share of the damage dealt, or of the user's max HP
    ratio = PML_MoveGetParam(move, MOVE_PARAM_RECOIL);
    kind = BATTLE_RECOIL_NONE;
    *forced = FALSE;
    if (ratio != 0) {
        kind = BATTLE_RECOIL_DAMAGE;
    } else {
        ratio = PML_MoveGetParam(move, MOVE_PARAM_HP_COST);
        if (ratio != 0) {
            kind = BATTLE_RECOIL_MAX_HP;
        }
    }
    if (PML_MoveGetQuality(move) == MOVE_QUALITY_DAMAGE_DRAIN) {
        return 0;
    }
    BattleEventVar_Push(0x2f12);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, monId);
    BattleEventVar_SetValue(BATTLE_EVAR_RATIO, ratio);
    BattleEventVar_SetValue(0x36, 0);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, FALSE);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CALCULATION_RECOIL);
    ratio = BattleEventVar_GetValue(BATTLE_EVAR_RATIO);
    failed = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    force = BattleEventVar_GetValue(BATTLE_EVAR_FLAG);
    bonus = BattleEventVar_GetValue(0x36);
    BattleEventVar_Pop(0x2f1f);
    if (!force && failed == TRUE) {
        return 0;
    }
    ratio += bonus;
    if (ratio != 0) {
        if (kind == BATTLE_RECOIL_MAX_HP) {
            damage = MultiplyValueByRatio(GetBattleMonStat(mon, BATTLEMON_MAX_HP), ratio);
            if (damage < 1) {
                damage = 1;
            }
        } else if (damage != 0) {
            damage = MultiplyValueByRatio(damage, ratio);
            if (damage < 1) {
                damage = 1;
            }
        }
        *forced = force;
        return damage;
    }
    return 0;
}

void ServerEvent_EquipItem(BattleServerFlow *flow, BattleMon *mon) {
    BattleEventVar_Push(0x2f4c);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_USE_ITEM);
    BattleEventVar_Pop(0x2f4f);
}

void ServerEvent_EquipTempItem(BattleServerFlow *flow, BattleMon *mon, u8 monIndex) {
    BattleEventVar_Push(0x2f5c);
    BattleEventVar_SetValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetValue(BATTLE_EVAR_ATTACKER, monIndex);
    BattleEvent_ForceCallHandlers(flow, BATTLE_EVENT_USE_TEMP_ITEM);
    BattleEventVar_Pop(0x2f60);
}

// The effectiveness of a move against a target's types, counting Ground moves against a floating target
u32 ServerControl_CheckMoveEffectiveness(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target,
                                         BattleFlowMoveParam *param, BOOL flag) {
    BOOL floating = FALSE;
    PokemonTypePair types;
    u32 effectiveness;

    if (param->type == TYPE_NULL) {
        return TYPE_EFFECTIVENESS_NORMAL;
    }
    types = GetPokemonType(target);
    effectiveness =
        ServerEvent_CheckTypeEffectiveness(flow, attacker, target, param->type, PokemonTypePair_GetType1(types));
    if (!PokemonTypePair_IsMonotype(types)) {
        effectiveness = GetTypeEffectivenessMultiplier(
            effectiveness,
            ServerEvent_CheckTypeEffectiveness(flow, attacker, target, param->type, PokemonTypePair_GetType2(types)));
    }
    if (effectiveness != TYPE_EFFECTIVENESS_IMMUNE) {
        if (param->type != TYPE_GROUND) {
            return effectiveness;
        }
        floating = ServerControl_CheckFloating(flow, target, FALSE);
        if (!floating) {
            return effectiveness;
        }
        effectiveness = TYPE_EFFECTIVENESS_IMMUNE;
    } else if (param->type == TYPE_GROUND && !ServerControl_CheckFloating(flow, target, TRUE)) {
        return TYPE_EFFECTIVENESS_NORMAL;
    }
    if (effectiveness == TYPE_EFFECTIVENESS_IMMUNE && flag) {
        if (!floating) {
            ServerDisplay_DoesntAffect(flow, target);
        } else {
            ServerControl_FloatingImmune(flow, target);
        }
    }
    return effectiveness;
}

BOOL ServerControl_CheckFloating(BattleServerFlow *flow, BattleMon *mon, BOOL flag) {
    if (!IsFieldEffectActive(FIELD_CONDITION_GRAVITY) && ServerEvent_CheckFloating(flow, mon, flag)) {
        return TRUE;
    }
    return FALSE;
}

BOOL ServerEvent_CheckFloating(BattleServerFlow *flow, BattleMon *mon, BOOL flag) {
    u8 floating;
    u8 failed;

    floating = flag ? DoesMonHaveType(mon, TYPE_FLYING) : FALSE;
    BattleEventVar_Push(0x2fdb);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, floating);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_FLOATING);
    Condition_CheckFloating(flow, mon);
    floating = BattleEventVar_GetValue(BATTLE_EVAR_FLAG);
    failed = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    BattleEventVar_Pop(0x2fe3);
    if (failed) {
        return FALSE;
    }
    return floating;
}

void ServerControl_FloatingImmune(BattleServerFlow *flow, BattleMon *mon) {
    u32 state;

    state = PushState(&flow->actionState, 0x2ff5);
    ServerEvent_FloatingImmune(flow, mon);
    if (BattleHandler_Result(flow) != BATTLE_HANDLER_RESULT_SUCCEEDED) {
        ServerDisplay_DoesntAffect(flow, mon);
    }
    PopState(&flow->actionState, state, 0x2ffc);
}

void ServerEvent_FloatingImmune(BattleServerFlow *flow, BattleMon *mon) {
    BattleEventVar_Push(0x3008);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_FLOATING_IMMUNE);
    BattleEventVar_Pop(0x300b);
}

u32 ServerEvent_CheckTypeEffectiveness(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, u8 moveType,
                                       u8 defenseType) {
    BOOL ignoreImmunity;
    BOOL forceNormal;
    u32 effectiveness;

    BattleEventVar_Push(0x3021);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(target));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER_TYPE, defenseType);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_TYPE, moveType);
    BattleEventVar_SetRewriteOnceValue(0x4b, FALSE);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FORCE_NORMAL_FLAG, FALSE);
    Condition_CheckTypeImmunity(flow, target);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_TYPE_EFFECTIVENESS);
    ignoreImmunity = BattleEventVar_GetValue(0x4b);
    forceNormal = BattleEventVar_GetValue(BATTLE_EVAR_FORCE_NORMAL_FLAG);
    BattleEventVar_Pop(0x302e);
    if (forceNormal) {
        return TYPE_EFFECTIVENESS_NORMAL;
    }
    effectiveness = GetTypeEffectiveness(moveType, defenseType);
    if (effectiveness == TYPE_EFFECTIVENESS_IMMUNE && ignoreImmunity) {
        return TYPE_EFFECTIVENESS_NORMAL;
    }
    return effectiveness;
}

// How many positions an effect is drawn at, which picks the server command it goes in
enum {
    // SC_EFFECT
    BATTLE_VIEW_EFFECT_POSITION_NONE = 0,
    // SC_EFFECT_BY_POSITION
    BATTLE_VIEW_EFFECT_POSITION_ONE = 1,
    // SC_EFFECT_BETWEEN_POSITION
    BATTLE_VIEW_EFFECT_POSITION_BETWEEN = 2,
};

void ServerControl_ViewEffect(BattleServerFlow *flow, u16 effect, u8 position1, u8 pos2, BOOL reserved, u32 reserve) {
    u32 positionCount;

    if (pos2 != BATTLE_POSITION_NONE) {
        positionCount = BATTLE_VIEW_EFFECT_POSITION_BETWEEN;
    } else {
        positionCount = BATTLE_VIEW_EFFECT_POSITION_ONE;
        if (position1 == BATTLE_POSITION_NONE) {
            positionCount = BATTLE_VIEW_EFFECT_POSITION_NONE;
        }
    }
    if (reserved) {
        switch (positionCount) {
        case BATTLE_VIEW_EFFECT_POSITION_NONE:
            BattleServerCommandQueue_PutReserved(flow->queue, (u16)reserve, SC_EFFECT, effect);
            break;
        case BATTLE_VIEW_EFFECT_POSITION_ONE:
            BattleServerCommandQueue_PutReserved(flow->queue, (u16)reserve, SC_EFFECT_BY_POSITION, position1, effect);
            break;
        case BATTLE_VIEW_EFFECT_POSITION_BETWEEN:
            BattleServerCommandQueue_PutReserved(flow->queue, (u16)reserve, SC_EFFECT_BETWEEN_POSITION, position1, pos2,
                                                 effect);
            break;
        }
    } else {
        switch (positionCount) {
        case BATTLE_VIEW_EFFECT_POSITION_NONE:
            BattleServerCommandQueue_Put(flow->queue, SC_EFFECT, effect);
            break;
        case BATTLE_VIEW_EFFECT_POSITION_ONE:
            BattleServerCommandQueue_Put(flow->queue, SC_EFFECT_BY_POSITION, position1, effect);
            break;
        case BATTLE_VIEW_EFFECT_POSITION_BETWEEN:
            BattleServerCommandQueue_Put(flow->queue, SC_EFFECT_BETWEEN_POSITION, position1, pos2, effect);
            break;
        }
    }
}

BOOL ServerEvent_DecrementPP(BattleServerFlow *flow, BattleMon *mon, u8 moveIndex) {
    BOOL result;

    BattleEventVar_Push(0x308e);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_INDEX, moveIndex);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_DECREMENT_PP);
    result = BattleEventVar_GetValue(BATTLE_EVAR_FLAG);
    BattleEventVar_Pop(0x3094);
    return result;
}

BOOL ServerEvent_CheckMultihitHits(BattleServerFlow *flow, BattleMon *mon, u16 move, BattleFlowHitWork *hitWork) {
    u8 maxHits;
    u32 hits;

    maxHits = PML_MoveGetParam(move, MOVE_PARAM_HIT_MAX);
    hitWork->hitsDone = 0;
    hitWork->effectiveness = TYPE_EFFECTIVENESS_NORMAL;
    if (maxHits > 1) {
        hits = BattleCalculation_RollHitCount(maxHits);
        BattleEventVar_Push(0x30af);
        BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
        BattleEventVar_SetConstValue(BATTLE_EVAR_MAX_HITS, maxHits);
        BattleEventVar_SetValue(BATTLE_EVAR_HIT_COUNT, hits);
        BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, FALSE);
        BattleEventVar_SetRewriteOnceValue(0x42, FALSE);
        BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_MULTIHIT_HITS);
        if (maxHits <= 5 && BattleEventVar_GetValue(BATTLE_EVAR_FLAG)) {
            hitWork->count = maxHits;
            hitWork->checkEachHit = FALSE;
        } else {
            hitWork->count = BattleEventVar_GetValue(BATTLE_EVAR_HIT_COUNT);
            hitWork->checkEachHit = BattleEventVar_GetValue(0x42);
        }
        hitWork->multiHit = TRUE;
        BattleEventVar_Pop(0x30c6);
        return TRUE;
    }
    hitWork->count = 1;
    hitWork->checkEachHit = FALSE;
    hitWork->multiHit = FALSE;
    return FALSE;
}

u16 ServerEvent_GetMovePower(BattleServerFlow *flow, BattleMon *attacker, BattleMon *defender,
                             const BattleFlowMoveParam *param) {
    u16 power;
    u32 ratio;

    power = PML_MoveGetBasePower(param->move);
    BattleEventVar_Push(0x30e6);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(defender));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_TYPE, param->type);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_CATEGORY, param->category);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_POWER, power);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_MOVE_BASE_POWER);
    BattleEventVar_SetMulValue(BATTLE_EVAR_POWER_RATIO, 0x1000, 0x29, 0x200000);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_MOVE_POWER);
    power = BattleEventVar_GetValue(BATTLE_EVAR_POWER);
    ratio = BattleEventVar_GetValue(BATTLE_EVAR_POWER_RATIO);
    BattleEventVar_Pop(0x30f3);
    return fixed_round(power, ratio);
}

BOOL ServerEvent_CheckSimpleDamageEnabled(BattleServerFlow *flow, BattleMon *mon, u32 damage) {
    BOOL result;

    BattleEventVar_Push(0x3108);
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(mon));
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, TRUE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_SIMPLE_DAMAGE_ENABLED);
    result = BattleEventVar_GetValue(BATTLE_EVAR_FLAG);
    BattleEventVar_Pop(0x310d);
    return result;
}

u16 ServerEvent_GetAttackPower(BattleServerFlow *flow, BattleMon *attacker, BattleMon *defender,
                               const BattleFlowMoveParam *param, BOOL critical) {
    u32 stat;
    u8 monId;
    u16 power;

    stat = PML_MoveGetCategory(param->move) == MOVE_CATEGORY_SPECIAL ? 10 : 8;
    BattleEventVar_Push(0x311d);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(defender));
    BattleEventVar_SetValue(BATTLE_EVAR_ATTACK_STAT_MON, BATTLE_MONID_NONE);
    BattleEventVar_SetValue(BATTLE_EVAR_FLAG, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_DECIDE_ATTACK_STAT);
    // Foul Play attacks with the target's stat
    monId = BattleEventVar_GetValue(BATTLE_EVAR_ATTACK_STAT_MON);
    if (monId != BATTLE_MONID_NONE) {
        attacker = GetPokemonParam(flow->pokemonCon, monId);
    }
    if (BattleEventVar_GetValue(BATTLE_EVAR_FLAG)) {
        power = RawBattleMonStat(attacker, stat);
    } else if (critical) {
        power = CritAtkDefLevel(attacker, stat);
    } else {
        power = GetBattleMonStat(attacker, stat);
    }
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_TYPE, param->type);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_CATEGORY, param->category);
    BattleEventVar_SetValue(BATTLE_EVAR_ATTACK_POWER, power);
    BattleEventVar_SetMulValue(BATTLE_EVAR_RATIO, 0x1000, 0x19a, 0x20000);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_ATTACK_POWER);
    power = BattleEventVar_GetValue(BATTLE_EVAR_ATTACK_POWER);
    power = fixed_round(power, BattleEventVar_GetValue(BATTLE_EVAR_RATIO));
    BattleEventVar_Pop(0x3144);
    return power;
}

u16 ServerEvent_GetTargetDefenses(BattleServerFlow *flow, BattleMon *attacker, BattleMon *defender,
                                  const BattleFlowMoveParam *param, BOOL critical) {
    u32 stat;
    u32 category;
    u8 raw;
    u16 defense;
    u32 ratio;

    stat = PML_MoveGetCategory(param->move) == MOVE_CATEGORY_SPECIAL ? BATTLEMON_SP_DEFENSE : BATTLEMON_DEFENSE;
    category = param->category;
    BattleEventVar_Push(0x3154);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(defender));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENSE_STAT, stat);
    BattleEventVar_SetValue(BATTLE_EVAR_DEFENSE_SWAP_COUNT, 0);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_DECIDE_DEFENSE_STAT);
    // Wonder Room swaps the two defenses
    if (BattleEventVar_GetValue(BATTLE_EVAR_DEFENSE_SWAP_COUNT) & 1) {
        if (stat == BATTLEMON_DEFENSE) {
            stat = BATTLEMON_SP_DEFENSE;
        } else {
            stat = BATTLEMON_DEFENSE;
        }
        if (stat == BATTLEMON_DEFENSE) {
            category = MOVE_CATEGORY_PHYSICAL;
        } else {
            category = MOVE_CATEGORY_SPECIAL;
        }
    }
    raw = BattleEventVar_GetValue(BATTLE_EVAR_FLAG);
    BattleEventVar_Pop(0x3163);
    if (raw) {
        defense = RawBattleMonStat(defender, stat);
    } else if (critical) {
        defense = CritAtkDefLevel(defender, stat);
    } else {
        defense = GetBattleMonStat(defender, stat);
    }
    // A sandstorm raises the Special Defense of Rock types by half
    if (ServerEvent_GetWeather(flow) == BTL_WEATHER_SANDSTORM && DoesMonHaveType(defender, TYPE_ROCK) &&
        stat == BATTLEMON_SP_DEFENSE) {
        defense = fixed_round(defense, 0x1800);
    }
    BattleEventVar_Push(0x3178);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(defender));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_TYPE, param->type);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_CATEGORY, category);
    BattleEventVar_SetValue(BATTLE_EVAR_DEFENSE, defense);
    BattleEventVar_SetMulValue(BATTLE_EVAR_RATIO, 0x1000, 0x19a, 0x20000);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_TARGET_DEFENSE);
    defense = BattleEventVar_GetValue(BATTLE_EVAR_DEFENSE);
    ratio = BattleEventVar_GetValue(BATTLE_EVAR_RATIO);
    BattleEventVar_Pop(0x3183);
    return fixed_round(defense, ratio);
}

fx32 ServerEvent_SameTypeAttackBonus(BattleServerFlow *flow, BattleMon *attacker, u8 type) {
    BOOL stab;
    fx32 ratio;

    stab = DoesMonHaveType(attacker, type);
    ratio = 0x1000;
    BattleEventVar_Push(0x3199);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(attacker));
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FLAG, stab);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_SAME_TYPE_BONUS);
    stab = BattleEventVar_GetValue(BATTLE_EVAR_FLAG);
    if (stab) {
        ratio = 0x1800;
    }
    BattleEventVar_SetConstValue(BATTLE_EVAR_SAME_TYPE_BONUS_FLAG, stab);
    BattleEventVar_SetValue(BATTLE_EVAR_RATIO, ratio);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_SAME_TYPE_BONUS);
    ratio = BattleEventVar_GetValue(BATTLE_EVAR_RATIO);
    BattleEventVar_Pop(0x31aa);
    return ratio;
}

// The chance that a move makes its target flinch
u32 ServerEvent_GetFlinchChance(BattleServerFlow *flow, u16 move, BattleMon *attacker) {
    BOOL failed;
    BOOL doubled;
    u32 bonus;
    u32 chance;

    chance = PML_MoveGetParam(move, MOVE_PARAM_FLINCH_CHANCE);
    BattleEventVar_Push(0x31be);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(attacker));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_FLINCH_CHANCE, chance);
    BattleEventVar_SetRewriteOnceValue(0x45, FALSE);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, FALSE);
    BattleEventVar_SetValue(BATTLE_EVAR_CHANCE, 0);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_GET_FLINCH_CHANCE);
    failed = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    doubled = BattleEventVar_GetValue(0x45);
    bonus = BattleEventVar_GetValue(BATTLE_EVAR_CHANCE);
    BattleEventVar_Pop(0x31c9);
    if (failed && chance != 0) {
        return 0;
    }
    if (chance == 0) {
        chance += bonus;
    }
    if (doubled) {
        chance *= 2;
    }
    return chance;
}

BOOL ServerEvent_CheckFlinch(BattleServerFlow *flow, BattleMon *mon, u32 chance) {
    BOOL failed;
    BOOL result;
    u32 rate;

    BattleEventVar_Push(0x31ea);
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, GetMonID(mon));
    BattleEventVar_SetValue(BATTLE_EVAR_CHANCE, chance);
    result = FALSE;
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_FLINCH);
    rate = BattleEventVar_GetValue(BATTLE_EVAR_CHANCE);
    failed = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    BattleEventVar_Pop(0x31f2);
    if (failed) {
        return result;
    }
    if (rate != 0) {
        if (BattleServerFlow_CheckDebugFlag(flow, FALSE)) {
            return TRUE;
        }
        if (BattleRandom(100) < (u8)rate) {
            result = TRUE;
        }
        return result;
    }
    return result;
}

void ServerEvent_FlinchFail(BattleServerFlow *flow, BattleMon *mon) {
    BattleEventVar_Push(0x320b);
    BattleEventVar_SetValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_FLINCH_FAIL);
    BattleEventVar_Pop(0x320e);
}

BOOL ServerEvent_CheckStatChange(BattleServerFlow *flow, BattleMon *mon, u32 stat, u8 monId, s32 change, u32 serial) {
    BOOL failed;

    BattleEventVar_Push(0x3222);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, monId);
    BattleEventVar_SetConstValue(BATTLE_EVAR_STAT, stat);
    BattleEventVar_SetConstValue(BATTLE_EVAR_AMOUNT, change);
    BattleEventVar_SetConstValue(BATTLE_EVAR_STAT_CHANGE_SERIAL, serial);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_STAT_CHANGE);
    failed = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    BattleEventVar_Pop(0x322b);
    return !failed;
}

void ServerEvent_StatChangeFailed(BattleServerFlow *flow, BattleMon *mon, u32 serial) {
    BattleEventVar_Push(0x323b);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_STAT_CHANGE_SERIAL, serial);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_STAT_CHANGE_FAILED);
    BattleEventVar_Pop(0x323f);
}

void ServerEvent_StatChangeApplied(BattleServerFlow *flow, u8 monId, BattleMon *mon, u32 stat, s32 change) {
    BattleEventVar_Push(0x324f);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, monId);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_STAT, stat);
    BattleEventVar_SetConstValue(BATTLE_EVAR_AMOUNT, change);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_STAT_CHANGE_APPLIED);
    BattleEventVar_Pop(0x3255);
}

void ServerEvent_MoveStatChangeApplied(BattleServerFlow *flow, BattleMon *mon, u16 move, u32 stat, s32 change) {
    BattleEventVar_Push(0x3265);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, move);
    BattleEventVar_SetConstValue(BATTLE_EVAR_STAT, stat);
    BattleEventVar_SetConstValue(BATTLE_EVAR_AMOUNT, change);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_MOVE_STAT_CHANGE_APPLIED);
    BattleEventVar_Pop(0x326b);
}

u16 ServerEvent_CalculationDrainAmount(BattleServerFlow *flow, BattleMon *mon, BattleMon *source, u16 amount) {
    u8 sourceId;
    u32 ratio;

    sourceId = source != NULL ? GetMonID(source) : BATTLE_MONID_NONE;
    BattleEventVar_Push(0x327f);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_DEFENDER, sourceId);
    BattleEventVar_SetMulValue(BATTLE_EVAR_RATIO, 0x1000, 0x19a, 0x20000);
    BattleEventVar_SetValue(BATTLE_EVAR_AMOUNT, amount);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CALCULATION_DRAIN);
    amount = BattleEventVar_GetValue(BATTLE_EVAR_AMOUNT);
    ratio = BattleEventVar_GetValue(BATTLE_EVAR_RATIO);
    if (amount != 0) {
        amount = GetRatioOverZero(amount, ratio);
    }
    BattleEventVar_RewriteValue(BATTLE_EVAR_AMOUNT, amount);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CALCULATION_DRAIN_END);
    amount = BattleEventVar_GetValue(BATTLE_EVAR_AMOUNT);
    BattleEventVar_Pop(0x3290);
    return amount;
}

void ServerEvent_AfterWeatherChange(BattleServerFlow *flow, u8 weather) {
    BattleEventVar_Push(0x32a3);
    BattleEventVar_SetConstValue(BATTLE_EVAR_WEATHER, weather);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, FALSE);
    BattleEvent_CallHandlers(flow, 0x7d);
    if (!BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG)) {
        BattleEvent_CallHandlers(flow, BATTLE_EVENT_AFTER_WEATHER_CHANGE);
    }
    BattleEventVar_Pop(0x32ab);
}

u32 ServerEvent_CalculationMoveHealAmount(BattleServerFlow *flow, u16 move, BattleMon *mon) {
    u32 ratio;
    fx32 multiplier;
    u32 maxHP;
    u32 amount;

    ratio = PML_MoveGetParam(move, MOVE_PARAM_HEAL);
    BattleEventVar_Push(0x32bd);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetValue(BATTLE_EVAR_RATIO, 0);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CALCULATION_MOVE_HEAL);
    multiplier = BattleEventVar_GetValue(BATTLE_EVAR_RATIO);
    BattleEventVar_Pop(0x32c2);
    maxHP = GetBattleMonStat(mon, BATTLEMON_MAX_HP);
    if (multiplier != 0) {
        amount = fixed_round(maxHP, multiplier);
    } else {
        amount = MultiplyValueByRatio(maxHP, ratio);
    }
    if (amount == 0) {
        return 1;
    }
    if (amount > maxHP) {
        amount = maxHP;
    }
    return amount;
}

u32 ServerEvent_CheckItemSet(BattleServerFlow *flow, BattleMon *mon, u16 item) {
    u32 failed;

    BattleEventVar_Push(0x32e5);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_ITEM, item);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_FAIL_FLAG, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_ITEM_SET);
    failed = BattleEventVar_GetValue(BATTLE_EVAR_FAIL_FLAG);
    BattleEventVar_Pop(0x32eb);
    return failed;
}

void ServerEvent_ItemSetFailed(BattleServerFlow *flow, BattleMon *mon) {
    BattleEventVar_Push(0x32fa);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_ITEM_SET_FAILED);
    BattleEventVar_Pop(0x32fd);
}

void ServerEvent_ItemSetDecide(BattleServerFlow *flow, BattleMon *mon, u16 item) {
    BattleEventVar_Push(0x330a);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_ITEM, item);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_ITEM_SET_DECIDE);
    BattleEventVar_Pop(0x330e);
}

void ServerEvent_ItemSetFixed(BattleServerFlow *flow, BattleMon *mon) {
    BattleEventVar_Push(0x331b);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, GetMonID(mon));
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_ITEM_SET_FIXED);
    BattleEventVar_Pop(0x331e);
}

void ServerEvent_ChangeAbilityBefore(BattleServerFlow *flow, u8 monIndex, u16 oldAbility, u16 newAbility) {
    BattleEventVar_Push(0x332d);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, monIndex);
    BattleEventVar_SetConstValue(BATTLE_EVAR_OLD_ABILITY, oldAbility);
    BattleEventVar_SetConstValue(BATTLE_EVAR_NEW_ABILITY, newAbility);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHANGE_ABILITY_BEFORE);
    BattleEventVar_Pop(0x3332);
}

void ServerEvent_ChangeAbilityAfter(BattleServerFlow *flow, u8 monIndex) {
    BattleEventVar_Push(0x333e);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, monIndex);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHANGE_ABILITY_AFTER);
    BattleEventVar_Pop(0x3341);
}

void ServerEvent_CheckSideEffectParam(BattleServerFlow *flow, u8 monId, u32 effect, u8 side, BattleCondition *cont) {
    BattleEventVar_Push(0x334f);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MON, monId);
    BattleEventVar_SetConstValue(BATTLE_EVAR_SIDE, side);
    BattleEventVar_SetConstValue(BATTLE_EVAR_SIDE_EFFECT, effect);
    BattleEventVar_SetValue(BATTLE_EVAR_CONDITION_PARAM, cont->raw);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_CHECK_SIDE_EFFECT_PARAM);
    cont->raw = BattleEventVar_GetValue(BATTLE_EVAR_CONDITION_PARAM);
    BattleEventVar_Pop(0x3356);
}

void ServerEvent_NotifyAirLock(BattleServerFlow *flow) {
    BattleEventVar_Push(0x3364);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_NOTIFY_AIR_LOCK);
    BattleEventVar_Pop(0x3366);
}

void BattleServerFlow_ClearEffectivenessCounts(u16 *counts) {
    MI_CpuFill8(counts, 0, 6 * sizeof(u16));
}

// Counts the effectiveness of the hits between the player's mons and their opponents', for the records
void BattleServerFlow_CountEffectiveness(u16 *counts, BattleServerFlow *flow, BattleMon *mon, BattleMon *target,
                                         s32 effectiveness) {
    u8 monId;
    u8 targetId;
    u8 clientId;
    u8 targetClientId;
    u8 opposing;
    u16 *count;

    monId = GetMonID(mon);
    targetId = GetMonID(target);
    clientId = GetClientIDFromMonID(monId);
    targetClientId = GetClientIDFromMonID(targetId);
    opposing = !IsAllyMonID(monId, targetId) ? TRUE : FALSE;
    count = NULL;
    if (IsPlayerMon(flow, mon) && opposing && effectiveness > TYPE_EFFECTIVENESS_NORMAL) {
        IncRecord(flow->mainModule, 0x2f);
    }
    if (clientId == 0) {
        if (opposing) {
            if (effectiveness == TYPE_EFFECTIVENESS_IMMUNE) {
                count = &counts[0];
            } else if (effectiveness > TYPE_EFFECTIVENESS_NORMAL) {
                count = &counts[1];
            } else if (effectiveness < TYPE_EFFECTIVENESS_NORMAL) {
                count = &counts[2];
            }
        }
    } else if (targetClientId == 0 && opposing) {
        if (effectiveness == TYPE_EFFECTIVENESS_IMMUNE) {
            count = &counts[3];
        } else if (effectiveness > TYPE_EFFECTIVENESS_NORMAL) {
            count = &counts[4];
        } else if (effectiveness < TYPE_EFFECTIVENESS_NORMAL) {
            count = &counts[5];
        }
    }
    if (count != NULL && *count < 9999) {
        (*count)++;
    }
}

u16 BattleServerFlow_GetPlayerImmuneHitCount(BattleServerFlow *flow) {
    return flow->effectivenessCounts[0];
}

u16 BattleServerFlow_GetPlayerSuperEffectiveHitCount(BattleServerFlow *flow) {
    return flow->effectivenessCounts[1];
}

u16 BattleServerFlow_GetPlayerNotVeryEffectiveHitCount(BattleServerFlow *flow) {
    return flow->effectivenessCounts[2];
}

u16 BattleServerFlow_GetFoeImmuneHitCount(BattleServerFlow *flow) {
    return flow->effectivenessCounts[3];
}

u16 BattleServerFlow_GetFoeNotVeryEffectiveHitCount(BattleServerFlow *flow) {
    return flow->effectivenessCounts[5];
}

BattleMon *GetBattleMon(BattleServerFlow *flow, u8 monId) {
    return GetPokemonParam(flow->pokemonCon, monId);
}

u8 BattleServerFlow_GetMonBattlePosition(BattleServerFlow *flow, u8 monId) {
    u8 pos;

    pos = GetBattlePosition(&flow->positionPokemon, monId);
    if (!IsActivePosition(flow->mainModule, pos)) {
        pos = BATTLE_POSITION_NONE;
    }
    return pos;
}

u8 BattleServerFlow_GetPositionOfMon(BattleServerFlow *flow, u8 monId) {
    return BattlePositionPokemon_GetPositionOfMon(&flow->positionPokemon, monId);
}

u8 BattleServerFlow_GetMonIDAtPosition(BattleServerFlow *flow, u8 pos) {
    return GetExistPokemonID(&flow->positionPokemon, pos);
}

// The IDs of the mons in battle that are on the other side from a mon
u8 BattleServerFlow_GetOpposingMonIDs(BattleServerFlow *flow, u8 monId, u8 *monIds) {
    BattleFlowMonIter iter;
    BattleMon *mon;
    u8 count = 0;

    BattleFlowMonIter_Init(&iter, flow);
    while (BattleFlowMonIter_Next(&iter, flow, &mon)) {
        if (!IsAllyMonID(monId, GetMonID(mon))) {
            monIds[count++] = GetMonID(mon);
        }
    }
    return count;
}

u32 CalculationMoveEffectiveness(BattleServerFlow *flow, u8 attackerId, u8 defenderId, u16 move) {
    BattleMon *attacker;
    BattleMon *defender;
    BattleFlowMoveParam param;
    u32 effectiveness;

    attacker = GetPokemonParam(flow->pokemonCon, attackerId);
    defender = GetPokemonParam(flow->pokemonCon, defenderId);
    flow->simulationDepth++;
    if (IsIllusionEnabled(defender)) {
        defender = GetIllusionDisguise(flow->mainModule, flow->pokemonCon, defender);
    }
    ServerEvent_GetMoveParam(flow, move, attacker, &param);
    effectiveness = ServerControl_CheckMoveEffectiveness(flow, attacker, defender, &param, FALSE);
    flow->simulationDepth--;
    return effectiveness;
}

u32 AICalculationDamage(BattleServerFlow *flow, u8 attackerId, u8 defenderId, u16 move, BOOL withEffectiveness,
                        u32 damageRoll) {
    BattleMon *attacker;
    BattleMon *defender;
    u32 effectiveness;
    BattleFlowMoveParam param;
    u16 damage;

    if (move != 0 && PML_MoveIsDamaging(move)) {
        attacker = GetPokemonParam(flow->pokemonCon, attackerId);
        defender = GetPokemonParam(flow->pokemonCon, defenderId);
        flow->simulationDepth++;
        if (IsIllusionEnabled(defender)) {
            defender = GetIllusionDisguise(flow->mainModule, flow->pokemonCon, defender);
        }
        if (withEffectiveness) {
            effectiveness = CalculationMoveEffectiveness(flow, attackerId, defenderId, move);
        } else {
            effectiveness = TYPE_EFFECTIVENESS_NORMAL;
        }
        ServerEvent_GetMoveParam(flow, move, attacker, &param);
        ServerEvent_CalculationDamage(flow, attacker, defender, &param, effectiveness, 0x1000, FALSE,
                                      damageRoll == USE_MIN_DAMAGE ? TRUE : FALSE, &damage);
        flow->simulationDepth--;
        return damage;
    }
    return 0;
}

// Whether the flow is only simulating a move, for the AI
BOOL BattleServerFlow_IsSimulating(BattleServerFlow *flow) {
    return flow->simulationDepth != 0 ? TRUE : FALSE;
}

u8 BattleServerFlow_GetChatterEffect(BattleServerFlow *flow, u8 monId) {
    return GetClientChatterEffect(flow->mainModule, GetClientIDFromMonID(monId));
}

u8 BattleServerFlow_GetClientCoverPositionCount(BattleServerFlow *flow, u8 monId) {
    return BattleServer_GetClient(flow->server, GetClientIDFromMonID(monId))->numberCoverPosition;
}

u8 BattleServerFlow_GetClientFrontSlotCount(BattleServerFlow *flow, u8 monId) {
    if (BattleSetup_GetBattleStyle(flow->mainModule) != BTL_STYLE_ROTATION) {
        return BattleServerFlow_GetClientCoverPositionCount(flow, monId);
    }
    return 3;
}

BOOL BattleServerFlow_HasReserveMon(BattleServerFlow *flow, u8 monId) {
    BattleParty *party;

    party = BattleServerFlow_GetMonParty(flow, monId);
    if (BattleParty_CountAliveFrom(party, BattleServerFlow_GetClientFrontSlotCount(flow, monId))) {
        return TRUE;
    }
    return FALSE;
}

// Sets a flag that can only be set once, and returns whether this call set it
BOOL ServerControl_TrySetOnceFlag(BattleServerFlow *flow) {
    if (flow->onceFlag) {
        return FALSE;
    }
    flow->onceFlag = 1;
    return TRUE;
}

u8 HandlerGetAlivePartyCount(BattleServerFlow *flow, u16 code, u8 *monIds) {
    u8 positions[6];
    u8 numberPositions;
    u8 count;
    u8 i;
    BattleMon *mon;

    numberPositions = ExpandPositionFlags(flow->mainModule, code, positions);
    for (i = 0, count = 0; i < numberPositions; i++) {
        mon = PokemonCon_GetPositionMon(flow->pokemonCon, positions[i]);
        if (BattleFlow_IsMonAlive(mon)) {
            monIds[count++] = GetMonID(mon);
        }
    }
    return count;
}

BattleParty *BattleServerFlow_GetMonParty(BattleServerFlow *flow, u8 monId) {
    return GetClientParty(flow->pokemonCon, GetClientIDFromMonID(monId));
}

BattleParty *BattleServerFlow_GetAllyParty(BattleServerFlow *flow, u8 monId) {
    u8 clientId;

    clientId = GetAllyClientID(flow->mainModule, GetClientIDFromMonID(monId));
    if (DoesClientExist(flow->mainModule, clientId)) {
        return GetClientParty(flow->pokemonCon, clientId);
    }
    return NULL;
}

u8 BattleServerFlow_MonIDToPosition(BattleServerFlow *flow, u8 monId) {
    return MonIDToBattlePosition(flow->mainModule, flow->pokemonCon, monId);
}

u8 BattleServerFlow_PositionToMonID(BattleServerFlow *flow, u8 pos) {
    return GetMonID(PokemonCon_GetPositionMonInner(flow->pokemonCon, pos));
}

u8 BattleServerFlow_GetMoveTargetPosition(BattleServerFlow *flow, u8 monId, u16 move) {
    return DecideMoveTargetAuto(flow->mainModule, flow->pokemonCon, GetPokemonParam(flow->pokemonCon, monId), move);
}

// The action a mon still has to take this turn
BOOL BattleServerFlow_GetPendingAction(BattleServerFlow *flow, u8 monId, BattleAction *action) {
    u32 i;

    for (i = 0; i < flow->actionOrderCount; i++) {
        if (monId == GetMonID(flow->actionOrder[i].mon) &&
            flow->actionOrder[i].action.bits.action != BATTLE_ACTION_ROTATION) {
            *action = flow->actionOrder[i].action;
            return TRUE;
        }
    }
    return FALSE;
}

// Whether every other mon has taken its action this turn
BOOL BattleServerFlow_IsLastToActor(BattleServerFlow *flow, u8 monId) {
    u32 i;
    u32 others;
    u32 done;

    done = 0;
    others = 0;
    for (i = 0; i < flow->actionOrderCount; i++) {
        if (monId != GetMonID(flow->actionOrder[i].mon)) {
            others++;
            if (flow->actionOrder[i].done) {
                done++;
            }
        }
    }
    return others == done ? TRUE : FALSE;
}

u16 BattleServerFlow_GetLastUsedMove(BattleServerFlow *flow) {
    return flow->lastUsedMove;
}

// A work buffer that the event handlers share, of at least size bytes
u8 *BattleServerFlow_GetHandlerWork(BattleServerFlow *flow, u32 size) {
    return flow->handlerWork;
}

BattleMoveRecord *BattleServerFlow_GetMoveRecord(BattleServerFlow *flow) {
    return &flow->moveRecord;
}

BattleFaintRecord *BattleServerFlow_GetFaintRecord(BattleServerFlow *flow) {
    return &flow->faintRecord;
}

u16 GetTurnCounter(BattleServerFlow *flow) {
    return flow->turnCount;
}

u8 BattleServerFlow_GetSwitchCount(BattleServerFlow *flow, u32 index) {
    return flow->switchCounts[index];
}

BOOL BattleServerFlow_IsMonInBattle(BattleServerFlow *flow, u8 monId) {
    return DoesBattleMonExist(&flow->positionPokemon, monId);
}

u32 BattleServerFlow_GetBattleStyle(BattleServerFlow *flow) {
    return BattleSetup_GetBattleStyle(flow->mainModule);
}

u32 BattleServerFlow_GetBattleType(BattleServerFlow *flow) {
    return BattleSetup_GetBattleType(flow->mainModule);
}

u32 GetBattleTerrain(BattleServerFlow *flow) {
    return GetFieldEffectData(flow->mainModule)->env.terrain;
}

u32 BattleServerFlow_GetFrontPositionCount(BattleServerFlow *flow) {
    return GetActivePositionCount(flow->mainModule);
}

// Whether a mon's species can evolve
BOOL CheckEvolution(BattleServerFlow *flow, u8 monId) {
    u16 species;
    u16 i;

    species = GetBattleMonSpecies(GetPokemonParam(flow->pokemonCon, monId));
    for (i = 0; i < 7; i++) {
        if (getEvolutionInfoParam(flow->evolutionData, species, 0, i)) {
            return TRUE;
        }
    }
    return FALSE;
}

u16 BattleServerFlow_CalculationSpeed(BattleServerFlow *flow, BattleMon *mon, BOOL flag) {
    return ServerEvent_CalculateSpeed(flow, mon, flag);
}

// How many mons in battle are faster than a mon
u32 BattleServerFlow_CountFasterMons(BattleServerFlow *flow, BattleMon *mon, BOOL flag) {
    u16 speed;
    u8 monId;
    BattleFlowMonIter iter;
    BattleMon *other;
    u16 count;

    speed = BattleServerFlow_CalculationSpeed(flow, mon, flag);
    monId = GetMonID(mon);
    count = 0;
    BattleFlowMonIter_Init(&iter, flow);
    while (BattleFlowMonIter_Next(&iter, flow, &other)) {
        if (monId != GetMonID(other) && BattleServerFlow_CalculationSpeed(flow, other, flag) > speed) {
            count++;
        }
    }
    return count;
}

BOOL BattleServerFlow_IsFloating(BattleServerFlow *flow, u8 monId) {
    return ServerControl_CheckFloating(flow, GetPokemonParam(flow->pokemonCon, monId), TRUE);
}

// Whether a mon can use its held item: not with Klutz, under Embargo or in Magic Room
BOOL BattleServerFlow_CanUseHeldItem(BattleServerFlow *flow, u8 monId) {
    BattleMon *mon;

    mon = GetPokemonParam(flow->pokemonCon, monId);
    if (GetBattleMonStat(mon, BATTLEMON_EFFECTIVE_ABILITY) == ABILITY_KLUTZ) {
        return FALSE;
    }
    if (CheckCondition(mon, CONDITION_EMBARGO)) {
        return FALSE;
    }
    if (IsFieldEffectActive(7)) {
        return FALSE;
    }
    return TRUE;
}

u8 GetWeather(BattleServerFlow *flow) {
    return ServerEvent_GetWeather(flow);
}

BOOL BattleServerFlow_IsTargetOutOfRange(BattleServerFlow *flow, u8 attackerId, u8 defenderId, u16 move) {
    BattleMon *attacker;

    attacker = GetPokemonParam(flow->pokemonCon, attackerId);
    return IsTargetOutOfRange(flow, attacker, GetPokemonParam(flow->pokemonCon, defenderId), move);
}

BOOL BattleServerFlow_CheckDebugFlag(BattleServerFlow *flow, u32 value) {
    return ReturnZero(flow->mainModule, value);
}

BOOL BattleServerFlow_IsSideEffectSet(BattleServerFlow *flow, u8 side, u32 sideEffect) {
    return IsSideEffectSet(side, sideEffect);
}

u32 BattleServerFlow_GetSideEffectLayers(BattleServerFlow *flow, u8 pos, u32 sideEffect) {
    return GetSideEffectLayers(GetPositionSide(pos), sideEffect);
}

BOOL BattleServerFlow_IsPositionEffectFree(BattleServerFlow *flow, u8 pos, u32 effect) {
    return IsPositionEffectFree(effect, pos);
}

u8 BattleServerFlow_GetAllyClientID(BattleServerFlow *flow, u8 clientId) {
    return GetAllyClientID(flow->mainModule, clientId);
}

BOOL IsMonSwitchingOut(BattleServerFlow *flow) {
    return flow->monSwitchingOut;
}

void AddSwitchOutInterrupt(BattleServerFlow *flow, u8 monId) {
    if (flow->interruptCount < 6) {
        flow->interruptMonIds[flow->interruptCount++] = monId;
    }
}

BOOL BattleServerFlow_IsSemiInvuln(BattleServerFlow *flow, u8 monId) {
    return IsSemiInvulnMove(GetPokemonParam(flow->pokemonCon, monId));
}

// Whether a mon is carrying another off with Sky Drop
BOOL BattleServerFlow_IsSkyDropAttacker(BattleServerFlow *flow, u8 monId) {
    if (BattleFlow_GetSkyDropTarget(GetPokemonParam(flow->pokemonCon, monId)) != BATTLE_MONID_NONE) {
        return TRUE;
    }
    return FALSE;
}

// Whether a mon is either side of a Sky Drop
BOOL BattleServerFlow_IsInSkyDrop(BattleServerFlow *flow, u8 monId) {
    if (BattleServerFlow_IsSkyDropAttacker(flow, monId)) {
        return TRUE;
    }
    if (CheckCondition(GetPokemonParam(flow->pokemonCon, monId), 0x21)) {
        return TRUE;
    }
    return FALSE;
}

s32 BattleServerFlow_GetMonWeight(BattleServerFlow *flow, u8 monId) {
    BattleMon *mon;
    fx32 ratio;
    u32 weight;

    mon = GetPokemonParam(flow->pokemonCon, monId);
    ratio = ServerEvent_GetWeightRatio(flow, mon);
    weight = fixed_round(GetBattleMonWeight(mon), ratio);
    if (weight < 1) {
        weight = 1;
    }
    return weight;
}

u32 BattleServerFlow_GetNextSerial(BattleServerFlow *flow) {
    return ServerControl_NextSerial(flow);
}

BOOL BattleServerFlow_CheckMatchup(BattleServerFlow *flow) {
    return ServerControl_CheckMatchup(flow);
}

void SetMoveEffectIndex(BattleServerFlow *flow, u8 index) {
    flow->moveEffect->index = index;
}

// Pay Day's money, in the battles that give it
BOOL BattleServerFlow_AddPayDayMoney(BattleServerFlow *flow, u32 money, u8 monId) {
    if (BattleSetup_GetBattleType(flow->mainModule) <= BTL_TYPE_TRAINER) {
        BattleServer_AddPayDayMoney(flow->server, money);
        return TRUE;
    }
    return FALSE;
}

void BattleServerFlow_DoublePrizeMoney(BattleServerFlow *flow, u8 monId) {
    u32 type;
    u8 clientId;

    type = BattleSetup_GetBattleType(flow->mainModule);
    clientId = GetClientIDFromMonID(monId);
    if (type <= BTL_TYPE_TRAINER && clientId == GetPlayerClientID(flow->mainModule)) {
        BattleServer_SetDoublePrizeMoney(flow->server);
    }
}

void BattleServerFlow_AddMagicCoatReflect(BattleServerFlow *flow, u8 monId, u8 targetId) {
    BattleFlowReactionList_Add(flow->reflectList, monId, targetId, GetBattlePosition(&flow->positionPokemon, targetId));
}

BOOL BattleServerFlow_StartSkyDrop(BattleServerFlow *flow, u8 attackerId, u8 targetId, BOOL *failed) {
    BattleMon *attacker;

    attacker = GetPokemonParam(flow->pokemonCon, attackerId);
    return ServerControl_SkyDropCatch(flow, attacker, GetPokemonParam(flow->pokemonCon, targetId), failed);
}

void BattleServerFlow_SkyDropRelease(BattleServerFlow *flow, u8 monId) {
    ServerControl_SkyDropCheckRelease(flow, GetPokemonParam(flow->pokemonCon, monId), TRUE);
}

BOOL BattleServerFlow_UseHeldItem(BattleServerFlow *flow, BattleMon *mon, u8 *flag) {
    BOOL result;

    flow->healBlockMessageShown = 0;
    result = ServerControl_UseHeldItem(flow, mon);
    *flag = flow->healBlockMessageShown;
    return result;
}

void BattleServerFlow_TriggerAbility(BattleServerFlow *flow, BattleMon *mon) {
    ServerEvent_AbilityMemberIn(flow, mon);
}

u32 BattleServerFlow_GetBattleResult(BattleServerFlow *flow) {
    return CalculationBattleResult(flow);
}

void BattleServerFlow_NotifyRevive(BattleServerFlow *flow, u8 monId) {
    BattleServerFlow_AddRevivedMon(flow, monId);
}

void BattleServerFlow_ClearRevivedMons(BattleServerFlow *flow) {
    flow->revivedCount = 0;
}

void BattleServerFlow_AddRevivedMon(BattleServerFlow *flow, u8 monId) {
    u32 i;

    for (i = 0; i < flow->revivedCount; i++) {
        if (monId == flow->revivedMonIds[i]) {
            return;
        }
    }
    if (i < 24) {
        flow->revivedMonIds[i] = monId;
        flow->revivedCount++;
    }
}

BOOL BattleServerFlow_CheckRevivedSwitchIn(BattleServerFlow *flow) {
    u32 i;
    u8 positions[3];

    for (i = 0; i < flow->revivedCount; i++) {
        if (BattlePositionPokemon_GetEmptyPositions(&flow->positionPokemon,
                                                    GetClientIDFromMonID(flow->revivedMonIds[i]), positions)) {
            return TRUE;
        }
    }
    return FALSE;
}

void BattleServerFlow_ResetFrames(BattleServerFlow *flow) {
    flow->frameDepth = 0;
    BattleServerFlow_SetFrame(flow, 0, TRUE);
}

void BattleServerFlow_PushFrame(BattleServerFlow *flow) {
    if (flow->frameDepth < 6) {
        flow->frameDepth++;
        BattleServerFlow_SetFrame(flow, flow->frameDepth, TRUE);
    }
}

void BattleServerFlow_PopFrame(BattleServerFlow *flow) {
    if (flow->frameDepth != 0) {
        flow->frameDepth--;
        BattleServerFlow_SetFrame(flow, flow->frameDepth, FALSE);
    }
}

// Points the flow at one level of its work, clearing it when the level is entered
void BattleServerFlow_SetFrame(BattleServerFlow *flow, u32 depth, BOOL clear) {
    BattleFlowWorkFrame *frame = &flow->frames[depth];

    flow->targets = &frame->monSets[0];
    flow->liveTargets = &frame->monSets[1];
    flow->allyTargets = &frame->monSets[2];
    flow->foeTargets = &frame->monSets[3];
    flow->damagedMons = &frame->monSets[4];
    flow->reactionTargets = &frame->monSets[5];
    flow->tempMons = &frame->monSets[6];
    flow->moveEffect = &frame->moveEffect;
    flow->moveParam = &frame->moveParams[0];
    flow->selectedMoveParam = &frame->moveParams[1];
    flow->hitWork = &frame->hitWork;
    flow->stealList = &frame->reactionLists[0];
    flow->reflectList = &frame->reactionLists[1];
    flow->allyDamages = &frame->damageLists[0];
    flow->foeDamages = &frame->damageLists[1];
    flow->targetPosition = frame->targetPosition;
    flow->onceFlag = frame->onceFlag;
    flow->failMessageShown = frame->failMessageShown;
    if (clear) {
        BattleMonSet_Clear(flow->targets);
        BattleMonSet_Clear(flow->liveTargets);
        BattleMonSet_Clear(flow->allyTargets);
        BattleMonSet_Clear(flow->foeTargets);
        BattleMonSet_Clear(flow->damagedMons);
        BattleMonSet_Clear(flow->reactionTargets);
        BattleMonSet_Clear(flow->tempMons);
        BattleMoveEffectState_Init(flow->moveEffect);
        MI_CpuFill8(flow->moveParam, 0, sizeof(BattleFlowMoveParam));
        MI_CpuFill8(flow->selectedMoveParam, 0, sizeof(BattleFlowMoveParam));
        MI_CpuFill8(flow->hitWork, 0, sizeof(BattleFlowHitWork));
        MI_CpuFill8(flow->stealList, 0, sizeof(BattleFlowReactionList));
        MI_CpuFill8(flow->reflectList, 0, sizeof(BattleFlowReactionList));
        MI_CpuFill8(flow->allyDamages, 0, sizeof(BattleFlowDamageList));
        MI_CpuFill8(flow->foeDamages, 0, sizeof(BattleFlowDamageList));
        flow->targetPosition = BATTLE_POSITION_NONE;
        flow->onceFlag = 0;
        flow->failMessageShown = 0;
    }
}

void BattleHandler_StringClear(BattleHandlerString *string) {
    MI_CpuFill8(string, 0, 0x28);
    string->enabled = 0;
}

BOOL BattleHandler_StringIsEnabled(const BattleHandlerString *string) {
    return string->enabled != 0;
}

void BattleHandler_StringSetup(BattleHandlerString *string, u32 enabled, u16 message) {
    string->enabled = enabled;
    string->message = message;
    string->count = 0;
}

void BattleHandler_AddArg(BattleHandlerString *string, u32 arg) {
    u16 count;

    count = string->count;
    if (count < 9) {
        string->count = count + 1;
        string->args[count] = arg;
    }
}

void BattleHandler_AddSoundEffect(BattleHandlerString *string, u32 soundEffect) {
    if (string->count < 9) {
        string->soundEffect = soundEffect;
        string->hasSound = 1;
    }
}

void *BattleHandler_PushWork(BattleServerFlow *flow, u32 command, u32 monId) {
    return PushWork(&flow->actionState, command, monId);
}

void BattleHandler_PushRun(BattleServerFlow *flow, u32 command, u32 monId) {
    void *work;

    work = BattleHandler_PushWork(flow, command, monId);
    BattleHandler_PopWork(flow, work);
}

void BattleHandler_PopWork(BattleServerFlow *flow, void *work) {
    BattleHandler_Execute(flow, work);
    PopWork(&flow->actionState, work);
}

u32 BattleHandler_Result(BattleServerFlow *handler) {
    BattleActionState *state;

    state = &handler->actionState;
    if (IsUsed(state)) {
        if (GetResult(state)) {
            return 2;
        }
        return 1;
    }
    return 0;
}

u32 BattleServerFlow_GetHandlerResult(BattleServerFlow *flow) {
    return BattleHandler_Result(flow);
}

// Function name from swan.
void BattleHandler_Execute(BattleServerFlow *flow, void *work) {
    BattleHandlerHeader *header = work;
    u16 itemId;
    u8 result;

    itemId = GetUseItemNumber(&flow->actionState);
    if (IsUsed(&flow->actionState)) {
        result = GetPreviousResult(&flow->actionState);
    } else {
        result = TRUE;
    }
    if ((header->checkPreviousResult && !result) ||
        (header->checkFainted && IsFainted(GetPokemonParamConst(flow->pokemonCon, header->monId)))) {
        return;
    }
    switch (header->command) {
    case BATTLE_HANDLER_USE_ITEM_ANIM:
        result = BattleHandler_UseItemAnim(flow, work);
        break;
    case BATTLE_HANDLER_ABILITY_POPUP_ADD:
        result = BattleHandler_AbilityPopupAdd(flow, work);
        break;
    case BATTLE_HANDLER_ABILITY_POPUP_REMOVE:
        result = BattleHandler_AbilityPopupRemove(flow, work);
        break;
    case BATTLE_HANDLER_USE_HELD_ITEM:
        result = BattleHandler_UseHeldItem(flow, work);
        break;
    case BATTLE_HANDLER_RECOVER_HP:
        result = BattleHandler_RecoverHP(flow, work, itemId);
        break;
    case BATTLE_HANDLER_DRAIN:
        result = BattleHandler_Drain(flow, work, itemId);
        break;
    case BATTLE_HANDLER_DAMAGE:
        result = BattleHandler_Damage(flow, work);
        break;
    case BATTLE_HANDLER_CHANGE_HP:
        result = BattleHandler_ChangeHP(flow, work);
        break;
    case BATTLE_HANDLER_RECOVER_PP:
        result = BattleHandler_RecoverPP(flow, work, itemId);
        break;
    case BATTLE_HANDLER_DECREMENT_PP:
        result = BattleHandler_DecrementPP(flow, work, itemId);
        break;
    case BATTLE_HANDLER_CURE_CONDITION:
        result = BattleHandler_CureCondition(flow, work, itemId);
        break;
    case BATTLE_HANDLER_ADD_CONDITION:
        result = BattleHandler_AddCondition(flow, work);
        break;
    case BATTLE_HANDLER_STAT_CHANGE:
        result = BattleHandler_StatChange(flow, work, itemId);
        break;
    case BATTLE_HANDLER_SET_STAT_STAGE:
        result = BattleHandler_SetStatStage(flow, work);
        break;
    case BATTLE_HANDLER_RECOVER_STAT_STAGE:
        result = BattleHandler_RecoverStatStage(flow, work);
        break;
    case BATTLE_HANDLER_RESET_STAT_STAGE:
        result = BattleHandler_ResetStatStage(flow, work);
        break;
    case BATTLE_HANDLER_SET_STATUS:
        result = BattleHandler_SetStatus(flow, work);
        break;
    case BATTLE_HANDLER_FAINT:
        result = BattleHandler_Faint(flow, work);
        break;
    case BATTLE_HANDLER_CHANGE_TYPE:
        result = BattleHandler_ChangeType(flow, work);
        break;
    case BATTLE_HANDLER_MESSAGE:
        result = BattleHandler_Message(flow, work);
        break;
    case BATTLE_HANDLER_SET_TURN_FLAG:
        result = BattleHandler_SetTurnFlag(flow, work);
        break;
    case BATTLE_HANDLER_RESET_TURN_FLAG:
        result = BattleHandler_ResetTurnFlag(flow, work);
        break;
    case BATTLE_HANDLER_SET_CONTINUE_FLAG:
        result = BattleHandler_SetContinueFlag(flow, work);
        break;
    case BATTLE_HANDLER_RESET_CONTINUE_FLAG:
        result = BattleHandler_ResetContinueFlag(flow, work);
        break;
    case BATTLE_HANDLER_ADD_SIDE_EFFECT:
        result = BattleHandler_AddSideEffect(flow, work);
        break;
    case BATTLE_HANDLER_REMOVE_SIDE_EFFECT:
        result = BattleHandler_RemoveSideEffectCore(flow, work);
        break;
    case BATTLE_HANDLER_ADD_FIELD_EFFECT:
        result = BattleHandler_AddFieldEffect(flow, work);
        break;
    case BATTLE_HANDLER_CHANGE_WEATHER:
        result = BattleHandler_ChangeWeather(flow, work);
        break;
    case BATTLE_HANDLER_REMOVE_FIELD_EFFECT:
        result = BattleHandler_RemoveFieldEffect(flow, work);
        break;
    case BATTLE_HANDLER_ADD_POSITION_EFFECT:
        result = BattleHandler_AddPositionEffect(flow, work);
        break;
    case BATTLE_HANDLER_ABILITY_CHANGE:
        result = BattleHandler_AbilityChange(flow, work);
        break;
    case BATTLE_HANDLER_SET_ITEM:
        result = BattleHandler_SetItem(flow, work);
        break;
    case BATTLE_HANDLER_CHECK_HELD_ITEM:
        result = BattleHandler_CheckHeldItem(flow, work);
        break;
    case BATTLE_HANDLER_FORCE_USE_ITEM:
        result = BattleHandler_ForceUseItem(flow, work);
        break;
    case BATTLE_HANDLER_CONSUME_ITEM:
        result = BattleHandler_ConsumeItem(flow, work);
        break;
    case BATTLE_HANDLER_SWAP_ITEM:
        result = BattleHandler_SwapItem(flow, work);
        break;
    case BATTLE_HANDLER_UPDATE_MOVE:
        result = BattleHandler_UpdateMove(flow, work);
        break;
    case BATTLE_HANDLER_SET_COUNTER:
        result = BattleHandler_SetCounter(flow, work);
        break;
    case BATTLE_HANDLER_DELAY_MOVE_DAMAGE:
        result = BattleHandler_DelayMoveDamage(flow, work);
        break;
    case BATTLE_HANDLER_QUIT_BATTLE:
        result = BattleHandler_QuitBattle(flow, work);
        break;
    case BATTLE_HANDLER_SWITCH:
        result = BattleHandler_Switch(flow, work);
        break;
    case BATTLE_HANDLER_BATON_PASS:
        result = BattleHandler_BatonPass(flow, work);
        break;
    case BATTLE_HANDLER_FLINCH:
        result = BattleHandler_Flinch(flow, work);
        break;
    case BATTLE_HANDLER_REVIVE:
        result = BattleHandler_Revive(flow, work);
        break;
    case BATTLE_HANDLER_SET_WEIGHT:
        result = BattleHandler_SetWeight(flow, work);
        break;
    case BATTLE_HANDLER_FORCE_SWITCH:
        result = BattleHandler_ForceSwitch(flow, work);
        break;
    case BATTLE_HANDLER_INTERRUPT_ACTION:
        result = BattleHandler_InterruptAction(flow, work);
        break;
    case BATTLE_HANDLER_INTERRUPT_MOVE:
        result = BattleHandler_InterruptMove(flow, work);
        break;
    case BATTLE_HANDLER_SEND_LAST:
        result = BattleHandler_SendLast(flow, work);
        break;
    case BATTLE_HANDLER_SWAP_POKEMON:
        result = BattleHandler_SwapPokemon(flow, work);
        break;
    case BATTLE_HANDLER_TRANSFORM:
        result = BattleHandler_Transform(flow, work);
        break;
    case BATTLE_HANDLER_ILLUSION_BREAK:
        result = BattleHandler_IllusionBreak(flow, work);
        break;
    case BATTLE_HANDLER_GRAVITY_CHECK:
        result = BattleHandler_GravityCheck(flow, work);
        break;
    case BATTLE_HANDLER_HIDE_TURN_CANCEL:
        result = BattleHandler_HideTurnCancel(flow, work);
        break;
    case BATTLE_HANDLER_EFFECT_AT_POSITION:
        result = BattleHandler_EffectAtPosition(flow, work);
        break;
    case BATTLE_HANDLER_REMOVE_MESSAGE_WINDOW:
        result = BattleHandler_RemoveMessageWindow(flow, work);
        break;
    case BATTLE_HANDLER_CHANGE_FORM:
        result = BattleHandler_ChangeForm(flow, work);
        break;
    case BATTLE_HANDLER_SET_MOVE_EFFECT_INDEX:
        result = BattleHandler_SetMoveEffectIndex(flow, work);
        break;
    case BATTLE_HANDLER_SET_MOVE_EFFECT_ENABLE:
        result = BattleHandler_SetMoveEffectEnable(flow, work);
        break;
    }
    SetResult(&flow->actionState, result);
}

u8 BattleHandler_UseItemAnim(BattleServerFlow *handler, BattleHandlerHeader *param) {
    if (DoesBattleMonExist(&handler->positionPokemon, param->monId)) {
        ServerDisplay_UseHeldItem(handler, GetPokemonParam(handler->pokemonCon, param->monId));
        return TRUE;
    }
    return FALSE;
}

// Function name from swan.
u8 BattleHandler_AbilityPopupAdd(BattleServerFlow *handler, BattleHandlerHeader *param) {
    if (DoesBattleMonExist(&handler->positionPokemon, param->monId)) {
        ServerDisplay_AbilityPopupAdd(handler, GetPokemonParam(handler->pokemonCon, param->monId));
        return TRUE;
    }
    return FALSE;
}

// Function name from swan.
u8 BattleHandler_AbilityPopupRemove(BattleServerFlow *handler, BattleHandlerPopupParam *param) {
    BattleMon *mon = GetPokemonParam(handler->pokemonCon, param->monId);
    ServerDisplay_AbilityPopupRemove(handler, mon);
    return TRUE;
}

// Function name from swan.
u8 BattleHandler_RecoverHP(BattleServerFlow *handler, const BattleHandlerRecoverHPParam *param, u16 itemId) {
    BattleMon *mon;
    BattleMon *target;
    u8 result = FALSE;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    target = GetPokemonParam(handler->pokemonCon, param->targetIndex);
    if (!ServerControl_RecoverHPCheckFail(handler, target)) {
        if (param->popup) {
            ServerDisplay_AbilityPopupAdd(handler, mon);
        }
        if (!param->skipCheck) {
            result = !ServerControl_RecoverHPCheckFailSpecial(handler, target, TRUE);
        } else {
            result = TRUE;
        }
        if (result) {
            ServerControl_RecoverHPCore(handler, target, param->amount);
            if (param->string.enabled) {
                BattleHandler_SetString(handler, &param->string);
            } else if (itemId != 0) {
                BattleServerCommandQueue_PutMessage(handler->queue, SC_MESSAGE_SET, 0x38c, param->targetIndex, itemId,
                                                    SC_MESSAGE_ARG_END);
            }
        }
        if (param->popup) {
            ServerDisplay_AbilityPopupRemove(handler, mon);
        }
    }
    return result;
}

// Function name from swan.
u8 BattleHandler_Drain(BattleServerFlow *handler, BattleHandlerDrainParam *param, u16 itemId) {
    BattleMon *source;
    BattleMon *mon;

    source = NULL;
    if (param->sourceIndex != BATTLE_MONID_NONE) {
        source = GetPokemonParam(handler->pokemonCon, param->sourceIndex);
    }
    if (DoesBattleMonExist(&handler->positionPokemon, param->monIndex)) {
        mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
        if (!IsFainted(mon)) {
            if (ServerControl_DrainCore(handler, mon, source, param->amount)) {
                if (param->string.enabled) {
                    BattleHandler_SetString(handler, &param->string);
                }
                return TRUE;
            }
        }
    }
    return FALSE;
}

// Function name from swan.
u8 BattleHandler_Damage(BattleServerFlow *handler, BattleHandlerDamageParam *param) {
    BattleMon *mon;
    BattleMon *source;

    if (DoesBattleMonExist(&handler->positionPokemon, param->targetIndex)) {
        mon = GetPokemonParam(handler->pokemonCon, param->targetIndex);
        source = NULL;
        if (param->sourceIndex != BATTLE_MONID_NONE) {
            source = GetPokemonParam(handler->pokemonCon, param->sourceIndex);
        }
        if (!IsFainted(mon)) {
            if (!param->checkSemi || !IsSemiInvulnMove(mon)) {
                if (ServerControl_CheckSimpleDamageEnabled(handler, mon, param->amount)) {
                    if (param->popup) {
                        ServerDisplay_AbilityPopupAdd(handler, source);
                    }
                    if (param->showViewEffect) {
                        ServerControl_ViewEffect(handler, param->effect, param->effectArg1, param->effectArg2, 0, 0);
                    }
                    ServerControl_SimpleDamageCore(handler, mon, param->amount, &param->string);
                    if (param->popup) {
                        ServerDisplay_AbilityPopupRemove(handler, source);
                    }
                    return TRUE;
                }
            }
        }
    }
    return FALSE;
}

// Function name from swan.
u8 BattleHandler_ChangeHP(BattleServerFlow *handler, BattleHandlerChangeHPParam *param) {
    u8 result;
    u32 i;
    BattleMon *mon;

    result = FALSE;
    for (i = 0; i < param->count; i++) {
        if (DoesBattleMonExist(&handler->positionPokemon, param->monIds[i])) {
            mon = GetPokemonParam(handler->pokemonCon, param->monIds[i]);
            if (!IsFainted(mon)) {
                ServerDisplay_SimpleHP(handler, mon, param->hpChanges[i], param->suppress == 0);
                if (param->skipReaction == 0) {
                    ServerControl_CheckItemReaction(handler, mon, 1);
                }
                result = TRUE;
            }
        }
    }
    return result;
}

// Function name from swan.
u8 BattleHandler_RecoverPP(BattleServerFlow *handler, const BattleHandlerPPParam *param, u16 itemId) {
    BattleMon *user;
    BattleMon *mon;
    BOOL original;

    user = GetPokemonParam(handler->pokemonCon, param->header.monId);
    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    if (CanPokemonBattle(mon) || param->allowFainted) {
        original = !param->currentMoves;
        if (!Move_IsPPFull(mon, param->moveIndex, original)) {
            ServerDisplay_RecoverPP(handler, mon, param->moveIndex, param->amount, original);
            BattleHandler_SetString(handler, &param->string);
            return TRUE;
        }
    }
    return FALSE;
}

// Function name from swan.
u8 BattleHandler_DecrementPP(BattleServerFlow *handler, BattleHandlerPPParam *param, u16 itemId) {
    BattleMon *mon;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    if (!IsFainted(mon) || param->allowFainted) {
        if (ServerControl_DecrementPP(handler, mon, param->moveIndex, param->amount)) {
            BattleHandler_SetString(handler, &param->string);
            if (ServerEvent_DecrementPP(handler, mon, param->moveIndex)) {
                ServerControl_UseHeldItem(handler, mon);
            }
        }
        return TRUE;
    }
    return FALSE;
}

// Function name from swan.
u8 BattleHandler_CureCondition(BattleServerFlow *handler, const struct BattleHandlerCureConditionParam *param,
                               u16 context) {
    BattleMon *target;
    u8 changed;
    u32 i;
    BattleMon *mon;
    s32 condition;
    s32 code;
    BattleCondition prev;

    target = GetPokemonParam(handler->pokemonCon, param->monIndex);
    changed = FALSE;
    if (param->popup) {
        ServerDisplay_AbilityPopupAdd(handler, target);
    }
    for (i = 0; i < param->count; i++) {
        mon = GetPokemonParam(handler->pokemonCon, param->monIds[i]);
        if (!CanPokemonBattle(mon)) {
            continue;
        }
        condition = param->condition;
        while ((code = ConvertConditionCode(mon, &condition)) != 0) {
            changed = TRUE;
            ServerControl_CureCondition(handler, mon, code, &prev);
            if (param->useString == 0) {
                if (Condition_SetCureMessage(code, prev, mon, context, &handler->message)) {
                    BattleHandler_SetString(handler, &handler->message);
                    BattleHandler_StringClear(&handler->message);
                }
            } else {
                BattleHandler_SetString(handler, &param->string);
            }
            if (code == CONDITION_EMBARGO) {
                ServerControl_CheckItemReaction(handler, mon, 0);
            }
        }
    }
    if (param->popup) {
        ServerDisplay_AbilityPopupRemove(handler, target);
    }
    return changed;
}

// Function name from swan.
u8 BattleHandler_AddCondition(BattleServerFlow *handler, const BattleHandlerAddConditionParam *param) {
    BattleMon *mon;
    u8 showMessage;
    BattleMon *target;

    mon = param->monIndex != BATTLE_MONID_NONE ? GetPokemonParam(handler->pokemonCon, param->monIndex) : NULL;
    showMessage = !BattleHandler_StringIsEnabled(&param->string) && !param->noMessage ? TRUE : FALSE;
    if (DoesBattleMonExist(&handler->positionPokemon, param->targetIndex)) {
        target = GetPokemonParam(handler->pokemonCon, param->targetIndex);
        if (!IsFainted(target) &&
            !ServerControl_AddConditionCheckFail(handler, target, mon, param->condition, param->value, param->overwrite,
                                                 param->showFail)) {
            if (param->popup) {
                ServerDisplay_AbilityPopupAdd(handler, mon);
            }
            ServerControl_AddCondition(handler, target, mon, param->condition, param->value, showMessage,
                                       param->skipItemReaction, &param->string);
            if (param->popup) {
                ServerDisplay_AbilityPopupRemove(handler, mon);
            }
            return TRUE;
        }
    }
    return FALSE;
}

// Function name from swan.
u8 BattleHandler_StatChange(BattleServerFlow *handler, const struct BattleHandlerStatChangeParam *param, u16 context) {
    BattleMon *popupMon;
    BattleMon *mon;
    BOOL valid;
    u8 result;
    u32 i;
    u32 stat;

    popupMon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    valid = FALSE;
    result = FALSE;
    for (i = 0; i < param->count; i++) {
        if (DoesBattleMonExist(&handler->positionPokemon, param->monIds[i])) {
            mon = GetPokemonParam(handler->pokemonCon, param->monIds[i]);
            if (!IsFainted(mon) && IsStatChangeValid(mon, param->stat, param->change)) {
                valid = TRUE;
                break;
            }
        }
    }
    if (valid && param->popup) {
        ServerDisplay_AbilityPopupAdd(handler, popupMon);
    }
    for (i = 0; i < param->count; i++) {
        if (DoesBattleMonExist(&handler->positionPokemon, param->monIds[i])) {
            mon = GetPokemonParam(handler->pokemonCon, param->monIds[i]);
            if (!IsFainted(mon)) {
                stat = param->stat;
                if (ServerControl_StatChangeCore(handler, param->monIndex, mon, stat, param->change, BATTLE_MONID_NONE,
                                                 context, param->value, param->showFail, param->flag == 0)) {
                    BattleHandler_SetString(handler, &param->string);
                    result = TRUE;
                }
            }
        }
    }
    if (valid && param->popup) {
        ServerDisplay_AbilityPopupRemove(handler, popupMon);
    }
    return result;
}

// Function name from swan.
u8 BattleHandler_SetStatStage(BattleServerFlow *handler, const BattleHandlerSetStatStageParam *param) {
    BattleMon *mon;

    if (DoesBattleMonExist(&handler->positionPokemon, param->monIndex)) {
        mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
        if (!IsFainted(mon)) {
            BattleMon_SetStatStage(mon, 1, param->attack);
            BattleMon_SetStatStage(mon, 2, param->defense);
            BattleMon_SetStatStage(mon, 3, param->specialAttack);
            BattleMon_SetStatStage(mon, 4, param->specialDefense);
            BattleMon_SetStatStage(mon, 5, param->speed);
            BattleMon_SetStatStage(mon, 6, param->accuracy);
            BattleMon_SetStatStage(mon, 7, param->evasion);
            BattleServerCommandQueue_Put(handler->queue, SC_OP_SET_STAT_STAGES, param->monIndex, param->attack,
                                         param->defense, param->specialAttack, param->specialDefense, param->speed,
                                         param->accuracy, param->evasion);
            return TRUE;
        }
    }
    return FALSE;
}

// Function names from swan.
u8 BattleHandler_RecoverStatStage(BattleServerFlow *handler, BattleHandlerRecoverStatStageParam *param) {
    BattleMon *mon;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    if (!IsFainted(mon)) {
        BattleServerCommandQueue_Put(handler->queue, SC_OP_RECOVER_STAT_STAGES, param->monIndex);
        return StatStageRecover(mon);
    }
    return FALSE;
}

u8 BattleHandler_ResetStatStage(BattleServerFlow *handler, BattleHandlerResetStatStageParam *param) {
    u32 i;
    u8 result;
    BattleMon *mon;

    result = FALSE;
    for (i = 0; i < param->count; i++) {
        mon = GetPokemonParam(handler->pokemonCon, param->monIndices[i]);
        if (!IsFainted(mon)) {
            BattleServerCommandQueue_Put(handler->queue, SC_OP_RESET_STAT_STAGES, param->monIndices[i]);
            StatStageReset(mon);
            result = TRUE;
        }
    }
    return result;
}

// Function name from swan.
u8 BattleHandler_SetStatus(BattleServerFlow *handler, const BattleHandlerSetStatusParam *param) {
    BattleMon *mon;

    if (DoesBattleMonExist(&handler->positionPokemon, param->monIndex)) {
        mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
        if (param->setAttack) {
            SetBaseStatus(mon, 8, param->attack);
            BattleServerCommandQueue_Put(handler->queue, SC_OP_SET_BASE_STAT, param->monIndex, 8, (u8)param->attack);
        }
        if (param->setDefense) {
            SetBaseStatus(mon, 9, param->defense);
            BattleServerCommandQueue_Put(handler->queue, SC_OP_SET_BASE_STAT, param->monIndex, 9, (u8)param->defense);
        }
        if (param->setSpecialAttack) {
            SetBaseStatus(mon, 10, param->specialAttack);
            BattleServerCommandQueue_Put(handler->queue, SC_OP_SET_BASE_STAT, param->monIndex, 10,
                                         (u8)param->specialAttack);
        }
        if (param->setSpecialDefense) {
            SetBaseStatus(mon, 11, param->specialDefense);
            BattleServerCommandQueue_Put(handler->queue, SC_OP_SET_BASE_STAT, param->monIndex, 11,
                                         (u8)param->specialDefense);
        }
        if (param->setSpeed) {
            SetBaseStatus(mon, 12, param->speed);
            BattleServerCommandQueue_Put(handler->queue, SC_OP_SET_BASE_STAT, param->monIndex, 12, (u8)param->speed);
        }
        BattleHandler_SetString(handler, &param->string);
        return TRUE;
    }
    return FALSE;
}

// Function name from swan.
u8 BattleHandler_Faint(BattleServerFlow *handler, BattleHandlerFaintParam *param) {
    BattleMon *mon;

    if (DoesBattleMonExist(&handler->positionPokemon, param->monIndex)) {
        mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
        if (!IsFainted(mon) || param->force) {
            BattleHandler_SetString(handler, &param->string);
            ServerControl_FaintPokemon(handler, mon);
            return TRUE;
        }
    }
    return FALSE;
}

// Function name from swan.
u8 BattleHandler_ChangeType(BattleServerFlow *handler, BattleHandlerChangeTypeParam *param) {
    BattleMon *mon;

    if (DoesBattleMonExist(&handler->positionPokemon, param->monIndex)) {
        mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
        if (!IsFainted(mon) && !IsArceus(GetBattleMonSpecies(mon))) {
            BattleServerCommandQueue_Put(handler->queue, SC_OP_CHANGE_TYPE, param->monIndex, param->type);
            ChangePokemonType(mon, param->type);
            if (!param->suppressMessage && PokemonTypePair_IsMonotype(param->type)) {
                BattleServerCommandQueue_PutMessage(handler->queue, SC_MESSAGE_SET, 0x380, param->monIndex,
                                                    PokemonTypePair_GetType1(param->type), SC_MESSAGE_ARG_END);
            }
            return TRUE;
        }
    }
    return FALSE;
}

u8 BattleHandler_Message(BattleServerFlow *handler, BattleHandlerMessageParam *param) {
    BattleMon *mon;

    mon = NULL;
    if (param->monIndex != BATTLE_MONID_NONE) {
        mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    }
    if (param->popup && mon != NULL) {
        ServerDisplay_AbilityPopupAdd(handler, mon);
    }
    BattleHandler_SetString(handler, &param->string);
    if (param->popup && mon != NULL) {
        ServerDisplay_AbilityPopupRemove(handler, mon);
    }
    return TRUE;
}

u8 BattleHandler_SetTurnFlag(BattleServerFlow *handler, BattleHandlerFlagParam *param) {
    BattleMon *mon;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    if (!IsFainted(mon)) {
        BattleMon_SetTurnFlag(mon, param->flag);
        return TRUE;
    }
    return FALSE;
}

u8 BattleHandler_ResetTurnFlag(BattleServerFlow *handler, BattleHandlerFlagParam *param) {
    BattleMon *mon;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    if (!IsFainted(mon)) {
        BattleMon_ClearTurnFlag(mon, param->flag);
        return TRUE;
    }
    return FALSE;
}

u8 BattleHandler_SetContinueFlag(BattleServerFlow *handler, BattleHandlerFlagParam *param) {
    BattleMon *mon;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    if (!IsFainted(mon)) {
        scPut_SetContFlag(handler, mon, param->flag);
        return TRUE;
    }
    return FALSE;
}

u8 BattleHandler_ResetContinueFlag(BattleServerFlow *handler, BattleHandlerFlagParam *param) {
    BattleMon *mon;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    if (!IsFainted(mon)) {
        scPut_ResetContFlag(handler, mon, param->flag);
        return TRUE;
    }
    return FALSE;
}

// Function name from swan.
u8 BattleHandler_AddSideEffect(BattleServerFlow *handler, const BattleHandlerAddSideEffectParam *param) {
    BattleCondition cont = param->cont;

    ServerEvent_CheckSideEffectParam(handler, param->header.monId, param->effect, param->side, &cont);
    if (SideEffectEventAdd(param->side, param->effect, cont)) {
        BattleHandler_SetString(handler, &param->string);
        return TRUE;
    }
    return FALSE;
}

// Function name from swan.
u8 BattleHandler_RemoveSideEffectCore(BattleServerFlow *handler, const BattleHandlerRemoveSideEffectParam *param) {
    u8 removed = FALSE;
    u32 i;

    for (i = 0; i < 14; i++) {
        if (BattleHandler_IsFlagSet(param->effects, i) && ServerDisplay_RemoveSideEffect(param->side, i)) {
            ServerDisplay_SideEffectEnd(handler, i, param->side);
            removed = TRUE;
        }
    }
    return removed;
}

u8 BattleHandler_AddFieldEffect(BattleServerFlow *handler, BattleHandlerAddFieldEffectParam *param) {
    if (ServerControl_FieldEffectCore(handler, param->effect, param->value, param->duration)) {
        BattleHandler_SetString(handler, &param->string);
        return TRUE;
    }
    return FALSE;
}

u8 BattleHandler_RemoveFieldEffect(BattleServerFlow *handler, BattleHandlerRemoveFieldEffectParam *param) {
    if (FieldStatusRemoveEffect(param->effect)) {
        ServerControl_FieldEffectEnd(handler, param->effect);
        return TRUE;
    }
    return FALSE;
}

u8 BattleHandler_ChangeWeather(BattleServerFlow *handler, BattleHandlerChangeWeatherParam *param) {
    BattleMon *mon;
    u32 result;
    u32 state;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    result = FALSE;
    if (param->weather != 0) {
        if (ServerControl_ChangeWeatherCheck(handler, param->weather, param->duration)) {
            if (param->popup) {
                ServerDisplay_AbilityPopupAdd(handler, mon);
            }
            ServerControl_ChangeWeatherCore(handler, param->weather, param->duration);
            BattleHandler_SetString(handler, &param->string);
            result = TRUE;
            if (param->popup) {
                ServerDisplay_AbilityPopupRemove(handler, mon);
            }
        }
    } else if (param->notifyAirLock != 0) {
        if (param->popup) {
            ServerDisplay_AbilityPopupAdd(handler, mon);
        }
        BattleHandler_SetString(handler, &param->string);
        state = PushState(&handler->actionState, 0x3c98);
        ServerEvent_NotifyAirLock(handler);
        PopState(&handler->actionState, state, 0x3c9a);
        result = TRUE;
        if (param->popup) {
            ServerDisplay_AbilityPopupRemove(handler, mon);
        }
    }
    return result;
}

// BattleHandlerString.enabled: which message command the string's message goes through
enum {
    // SC_MESSAGE_STD
    BATTLE_HANDLER_STRING_STANDARD = 1,
    // SC_MESSAGE_SET
    BATTLE_HANDLER_STRING_SET = 2,
};

// Function name from swan.
BOOL BattleHandler_SetString(BattleServerFlow *handler, const BattleHandlerString *string) {
    u16 soundEffect;
    u32 flags;

    flags = string->flags;

    if (!((flags << 16) >> 31)) {
        switch ((flags & 0xff)) {
        case BATTLE_HANDLER_STRING_STANDARD:
            ServerDisplay_StandardMessage(handler, string->message, ((flags << 17) >> 25), string->args);
            return TRUE;
        case BATTLE_HANDLER_STRING_SET:
            ServerDisplay_SetMessage(handler, string->message, ((flags << 17) >> 25), string->args);
            return TRUE;
        }
    } else {
        soundEffect = string->soundEffect;
        switch ((flags & 0xff)) {
        case BATTLE_HANDLER_STRING_STANDARD:
            ServerDisplay_StandardMessageEx(handler, string->message, soundEffect, ((flags << 17) >> 25), string->args);
            return TRUE;
        case BATTLE_HANDLER_STRING_SET:
            ServerDisplay_SetMessageEx(handler, string->message, soundEffect, ((flags << 17) >> 25), string->args);
            return TRUE;
        }
    }
    return FALSE;
}

// Adds an effect that waits at a position, as Wish and Future Sight do
u8 BattleHandler_AddPositionEffect(BattleServerFlow *handler, const BattleHandlerPositionEffectParam *param) {
    return PositionEventAdd(param->effect, param->pos, param->header.monId, param->args, param->argCount) ? TRUE
                                                                                                          : FALSE;
}

// Function name from swan.
u8 BattleHandler_AbilityChange(BattleServerFlow *handler, BattleHandlerAbilityChangeParam *param) {
    BattleMon *mon;
    u16 oldAbility;
    u32 state;

    mon = GetPokemonParam(handler->pokemonCon, param->targetIndex);
    oldAbility = GetBattleMonStat(mon, BATTLEMON_ABILITY);
    if (IsAbilityMultitype(oldAbility)) {
        return FALSE;
    }
    if (IsFainted(mon)) {
        return FALSE;
    }
    if (param->force || param->ability != oldAbility) {
        if (param->popup) {
            BattleServerCommandQueue_Put(handler->queue, SC_ABILITY_POPUP_IN, (u8)param->monIndex);
        }
        BattleServerCommandQueue_Put(handler->queue, SC_CHANGE_ABILITY, (u8)param->targetIndex, param->ability);
        BattleHandler_SetString(handler, &param->string);
        state = PushState(&handler->actionState, 0x3cf6);
        ServerEvent_ChangeAbilityBefore(handler, param->targetIndex, oldAbility, param->ability);
        PopState(&handler->actionState, state, 0x3cf8);
        AbilityEvent_RemoveItem(mon);
        ChangeAbility(mon, param->ability);
        BattleServerCommandQueue_Put(handler->queue, SC_OP_CHANGE_ABILITY, (u8)param->targetIndex, param->ability);
        AbilityEvent_AddItem(mon);
        BattleServerCommandQueue_Put(handler->queue, SC_ABILITY_POPUP_OUT, (u8)param->targetIndex);
        if (oldAbility != param->ability) {
            state = PushState(&handler->actionState, 0x3d06);
            ServerEvent_ChangeAbilityAfter(handler, param->targetIndex);
            PopState(&handler->actionState, state, 0x3d08);
        }
        if (param->popup) {
            BattleServerCommandQueue_Put(handler->queue, SC_ABILITY_POPUP_OUT, (u8)param->monIndex);
        }
        if (!CheckCondition(mon, CONDITION_GASTRO_ACID)) {
            if (oldAbility == ABILITY_KLUTZ) {
                ServerControl_CheckItemReaction(handler, mon, 0);
            }
            if (oldAbility == ABILITY_UNNERVE) {
                ServerControl_UnnerveAction(handler, mon);
            }
        }
        return TRUE;
    }
    return FALSE;
}

// Function name from swan.
u8 BattleHandler_SetItem(BattleServerFlow *handler, BattleHandlerSetItemParam *param) {
    BattleMon *mon;
    u8 result;
    u32 state;

    mon = GetPokemonParam(handler->pokemonCon, param->targetIndex);
    if (param->monIndex != param->targetIndex) {
        state = PushState(&handler->actionState, 0x3d2c);
        result = ServerEvent_CheckItemSet(handler, mon, param->item);
        PopState(&handler->actionState, state, 0x3d2e);
        if (result) {
            state = PushState(&handler->actionState, 0x3d32);
            ServerEvent_ItemSetFailed(handler, mon);
            PopState(&handler->actionState, state, 0x3d34);
            return FALSE;
        }
    }
    if (param->popup) {
        BattleServerCommandQueue_Put(handler->queue, SC_ABILITY_POPUP_IN, (u8)param->monIndex);
    }
    BattleHandler_SetString(handler, &param->string);
    ServerControl_ChangeHeldItem(handler, mon, param->item, 0);
    if (param->popup) {
        BattleServerCommandQueue_Put(handler->queue, SC_ABILITY_POPUP_OUT, (u8)param->monIndex);
    }
    if (param->clearConsumed) {
        ClearConsumedItem(mon);
        BattleServerCommandQueue_Put(handler->queue, SC_OP_CLEAR_CONSUMED_ITEM, (u8)param->targetIndex);
    }
    if (param->clearOtherConsumed) {
        ClearConsumedItem(GetPokemonParam(handler->pokemonCon, param->otherIndex));
        BattleServerCommandQueue_Put(handler->queue, SC_OP_CLEAR_CONSUMED_ITEM, (u8)param->otherIndex);
    }
    ServerControl_CheckItemReaction(handler, mon, 0);
    return TRUE;
}

// Function name from swan.
u8 BattleHandler_SwapItem(BattleServerFlow *handler, BattleHandlerSwapItemParam *param) {
    BattleMon *first;
    BattleMon *second;
    u16 firstItem;
    u16 secondItem;
    u8 result;
    u32 state;

    first = GetPokemonParam(handler->pokemonCon, param->otherIndex);
    second = GetPokemonParam(handler->pokemonCon, param->monIndex);
    firstItem = GetBattleMonHeldItem(second);
    secondItem = GetBattleMonHeldItem(first);
    state = PushState(&handler->actionState, 0x3d64);
    result = ServerEvent_CheckItemSet(handler, first, firstItem);
    PopState(&handler->actionState, state, 0x3d66);
    if (result) {
        state = PushState(&handler->actionState, 0x3d69);
        ServerEvent_ItemSetFailed(handler, first);
        PopState(&handler->actionState, state, 0x3d6b);
        return FALSE;
    }
    if (param->popup) {
        ServerDisplay_AbilityPopupAdd(handler, second);
    }
    BattleHandler_SetString(handler, &param->firstString);
    BattleHandler_SetString(handler, &param->secondString);
    BattleHandler_SetString(handler, &param->thirdString);
    if (param->popup) {
        ServerDisplay_AbilityPopupRemove(handler, second);
    }
    ServerControl_ChangeHeldItem(handler, second, secondItem, 0);
    ServerControl_ChangeHeldItem(handler, first, firstItem, 0);
    ServerControl_CheckItemReaction(handler, second, 0);
    ServerControl_CheckItemReaction(handler, first, 0);
    return TRUE;
}

// Function name from swan.
u8 BattleHandler_CheckHeldItem(BattleServerFlow *handler, BattleHandlerCheckHeldItemParam *param) {
    BattleMon *mon;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    ServerControl_CheckItemReaction(handler, mon, param->reaction);
    return TRUE;
}

// Function name from swan.
u8 BattleHandler_UseHeldItem(BattleServerFlow *handler, BattleHandlerUseHeldItemParam *param) {
    BattleMon *mon;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    if (!IsFainted(mon) || param->allowFainted) {
        if (param->checkFullHp && IsMonFullHP(mon)) {
            return FALSE;
        }
        if (ServerControl_UseHeldItem(handler, mon)) {
            return TRUE;
        }
    }
    return FALSE;
}

// Function name from swan.
u8 BattleHandler_ForceUseItem(BattleServerFlow *handler, BattleHandlerForceUseItemParam *param) {
    BattleMon *mon;
    BattleEventItem *temp;
    u32 reserve;
    u32 state;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    if (!IsFainted(mon)) {
        temp = ItemEvent_TempAdd(mon, param->item);
        if (temp != NULL) {
            reserve = SCQUE_RESERVE_Position(handler->queue, SC_USE_HELD_ITEM);
            state = PushState(&handler->actionState, 0x3db8);
            ServerEvent_EquipTempItem(handler, mon, param->monIndex2);
            if (BattleHandler_Result(handler) == BATTLE_HANDLER_RESULT_SUCCEEDED) {
                BattleServerCommandQueue_PutReserved(handler->queue, reserve, SC_USE_HELD_ITEM, param->monIndex);
            }
            PopState(&handler->actionState, state, 0x3dbf);
            ItemEvent_TempRemove(temp);
            return TRUE;
        }
    }
    return FALSE;
}

// Function name from swan.
u8 BattleHandler_ConsumeItem(BattleServerFlow *handler, BattleHandlerConsumeItemParam *param) {
    BattleMon *mon;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    if (param->skipDisplay == 0) {
        ServerDisplay_UseHeldItem(handler, mon);
        BattleHandler_SetString(handler, &param->string);
    }
    ServerControl_ChangeHeldItem(handler, mon, 0, 1);
    return TRUE;
}

// Function name from swan.
u8 BattleHandler_UpdateMove(BattleServerFlow *handler, const BattleHandlerUpdateMoveParam *param) {
    BattleMon *mon;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    BattleServerCommandQueue_Put(handler->queue, SC_OP_UPDATE_MOVE, param->monIndex, param->slot, param->maxPP,
                                 param->updateCurrent, param->move);
    Move_UpdateID(mon, param->slot, param->move, param->maxPP, param->updateCurrent);
    return TRUE;
}

// Function name from swan.
u8 BattleHandler_SetCounter(BattleServerFlow *handler, BattleHandlerSetCounterParam *param) {
    BattleMon *mon;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    ServerControl_SetMonCounter(handler, mon, param->counter, param->value);
    return TRUE;
}

// Function name from swan.
u8 BattleHandler_DelayMoveDamage(BattleServerFlow *handler, const BattleHandlerDelayMoveDamageParam *param) {
    BattleMon *attacker;
    BattleMon *target;
    BattleFlowMoveParam moveParam;
    BattleMoveEffectState savedEffect;
    BOOL result;

    attacker = GetPokemonParam(handler->pokemonCon, param->attackerIndex);
    target = GetPokemonParam(handler->pokemonCon, param->targetIndex);
    ServerEvent_GetMoveParam(handler, param->move, attacker, &moveParam);
    BattleMonSet_Clear(handler->damagedMons);
    BattleMonSet_Clear(handler->tempMons);
    BattleMonSet_Add(handler->tempMons, target);
    BattleMonSet_SetNumberTargets(handler->tempMons, 1);
    BattleMonSet_RemoveFainted(handler->tempMons);
    if (BattleMonSet_IsEmptyAfterTargeting(handler->tempMons)) {
        ServerDisplay_MoveFailed(handler, attacker, moveParam.move);
        return FALSE;
    }
    ServerControl_RemoveHiddenTargets(handler, &moveParam, attacker, handler->tempMons);
    ServerControl_RemoveTypeImmuneTargets(handler, &moveParam, attacker, handler->tempMons,
                                          handler->effectivenessTable);
    ServerControl_RemoveNoEffectTargets(handler, &moveParam, attacker, handler->tempMons, handler->effectivenessTable);
    ServerControl_RemoveMissedTargets(handler, &moveParam, attacker, handler->tempMons);
    if (BattleMonSet_IsEmptyAfterTargeting(handler->tempMons)) {
        return FALSE;
    }
    savedEffect = *handler->moveEffect;
    BattleMoveEffectState_Init(handler->moveEffect);
    BattleMoveEffectState_SetTargets(handler->moveEffect, handler, attacker, handler->tempMons);
    handler->moveEffect->index = 1;
    ServerControl_DamageMove(handler, &moveParam, attacker, handler->tempMons, handler->effectivenessTable, TRUE);
    result = handler->moveEffect->enabled;
    *handler->moveEffect = savedEffect;
    return result;
}

// Function name from swan.
u8 BattleHandler_QuitBattle(BattleServerFlow *handler, BattleHandlerQuitBattleParam *param) {
    BattleMon *mon;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    if (ServerControl_EscapeSub(handler, mon, TRUE)) {
        handler->result = BATTLE_FLOW_RESULT_ESCAPE;
        return TRUE;
    }
    return FALSE;
}

// Function name from swan.
u8 BattleHandler_Switch(BattleServerFlow *handler, BattleHandlerSwitchParam *param) {
    BattleMon *mon;
    u8 pos;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    if (!ServerControl_CheckMatchup(handler) && !BattleServerFlow_IsInSkyDrop(handler, param->monIndex) &&
        handler->result == BATTLE_FLOW_RESULT_NONE) {
        BattleHandler_SetString(handler, &param->firstString);
        if (ServerControl_SwitchOut(handler, mon, param->flag)) {
            pos = MonIDToBattlePosition(handler->mainModule, handler->pokemonCon, param->monIndex);
            RequestChangePokemon(handler->server, pos);
            BattleHandler_SetString(handler, &param->secondString);
            handler->result = BATTLE_FLOW_RESULT_MID_TURN_SWITCH;
            return TRUE;
        }
    }
    return FALSE;
}

// Function name from swan.
u8 BattleHandler_BatonPass(BattleServerFlow *handler, BattleHandlerBatonPassParam *param) {
    BattleMon *source;
    BattleMon *target;
    u8 pos;

    source = GetPokemonParam(handler->pokemonCon, param->sourceMonIndex);
    target = GetPokemonParam(handler->pokemonCon, param->targetMonIndex);
    if (CheckCondition(source, CONDITION_GASTRO_ACID)) {
        ServerEvent_GastroAcidConfirmed(handler, target);
    }
    CopyBatonPassParams(target, source);
    BattleServerCommandQueue_Put(handler->queue, SC_OP_BATON_PASS, param->sourceMonIndex, param->targetMonIndex);
    if (IsSubstituteActive(target)) {
        pos = GetBattlePosition(&handler->positionPokemon, param->targetMonIndex);
        BattleServerCommandQueue_Put(handler->queue, SC_SUBSTITUTE_CREATE, pos);
    }
    return TRUE;
}

// Function name from swan.
u8 BattleHandler_Flinch(BattleServerFlow *handler, BattleHandlerFlinchParam *param) {
    BattleMon *mon;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    if (ServerControl_FlinchCore(handler, mon, param->flag)) {
        return TRUE;
    }
    return FALSE;
}

// Function name from swan.
u8 BattleHandler_Revive(BattleServerFlow *handler, BattleHandlerReviveParam *param) {
    BattleMon *mon;
    u8 pos;
    u8 target;
    u8 slot;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    HPAdd(mon, param->amount);
    BattleServerCommandQueue_Put(handler->queue, SC_OP_ADD_HP, param->monIndex, param->amount);
    handler->faintRecorded[param->monIndex] = 0;
    BattleHandler_SetString(handler, &param->string);
    pos = MonIDToBattlePosition(handler->mainModule, handler->pokemonCon, param->monIndex);
    if (pos != BATTLE_POSITION_MAX) {
        target = GetClientIDFromMonID(param->monIndex);
        slot = GetPositionIndexInClient(handler->mainModule, pos);
        ServerControl_SwitchInFillSlot(handler, target, slot, slot, TRUE);
        ServerControl_AfterSwitchIn(handler);
    }
    return TRUE;
}

// Function name from swan.
u8 BattleHandler_SetWeight(BattleServerFlow *handler, BattleHandlerSetWeightParam *param) {
    BattleMon *mon;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    SetWeight(mon, param->weight);
    BattleServerCommandQueue_Put(handler->queue, SC_OP_SET_WEIGHT, param->monIndex, param->weight);
    BattleHandler_SetString(handler, &param->string);
    return TRUE;
}

// Function name from swan.
u8 BattleHandler_ForceSwitch(BattleServerFlow *handler, const BattleHandlerForceSwitchParam *param) {
    BattleMon *target;
    BOOL failed;

    target = GetPokemonParam(handler->pokemonCon, param->targetIndex);
    return ServerControl_ForceSwitchCore(handler, GetPokemonParam(handler->pokemonCon, param->header.monId), target,
                                         param->forced, &failed, param->effect, param->ignoreLevel, &param->string)
               ? TRUE
               : FALSE;
}

// Function names from swan.
u8 BattleHandler_InterruptAction(BattleServerFlow *handler, BattleHandlerInterruptParam *param) {
    if (ActionOrder_InterruptReserve(handler, param->monId)) {
        BattleHandler_SetString(handler, &param->string);
        return TRUE;
    }
    return FALSE;
}

u8 BattleHandler_InterruptMove(BattleServerFlow *handler, BattleHandlerInterruptParam *param) {
    return ActionOrder_InterruptReserveByMove(handler, param->moveId) != 0;
}

u8 BattleHandler_SendLast(BattleServerFlow *handler, BattleHandlerInterruptParam *param) {
    if (ActionOrder_SendToLast(handler, param->monId)) {
        BattleHandler_SetString(handler, &param->string);
        return TRUE;
    }
    return FALSE;
}

u8 BattleHandler_SwapPokemon(BattleServerFlow *handler, BattleHandlerSwapPokemonParam *param) {
    u8 clientId;
    BattleMon *first;
    BattleMon *second;
    BattleParty *party;
    s16 firstSlot;
    s16 secondSlot;

    if (param->firstMonIndex != param->secondMonIndex) {
        clientId = GetClientIDFromMonID(param->firstMonIndex);
        if (clientId == GetClientIDFromMonID(param->secondMonIndex)) {
            first = GetPokemonParam(handler->pokemonCon, param->firstMonIndex);
            second = GetPokemonParam(handler->pokemonCon, param->secondMonIndex);
            if (!IsFainted(first) && !IsFainted(second)) {
                party = GetPartyData(handler->pokemonCon, clientId);
                firstSlot = FindPartyMon(party, first);
                secondSlot = FindPartyMon(party, second);
                if (firstSlot >= 0 && secondSlot >= 0) {
                    ServerControl_MoveCore(handler, clientId, firstSlot, secondSlot, 0);
                    BattleHandler_SetString(handler, &param->string);
                    ServerControl_AfterMove(handler, clientId, firstSlot, secondSlot);
                    return TRUE;
                }
            }
        }
    }
    return FALSE;
}

u8 BattleHandler_Transform(BattleServerFlow *handler, BattleHandlerTransformParam *param) {
    BattleMon *mon;
    BattleMon *target;
    u16 oldAbility;
    u8 monId;
    u8 targetId;
    u32 state;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    target = GetPokemonParam(handler->pokemonCon, param->targetIndex);
    if (!IsIllusionEnabled(mon) && !IsIllusionEnabled(target) && !IsSemiInvulnMove(mon)) {
        oldAbility = GetBattleMonStat(mon, BATTLEMON_ABILITY);
        if (TransformSet(mon, target)) {
            monId = GetMonID(mon);
            targetId = GetMonID(target);
            if (param->popup) {
                ServerDisplay_AbilityPopupAdd(handler, mon);
            }
            RemoveForceAll(mon);
            AbilityEvent_RemoveItem(mon);
            AbilityEvent_AddItem(mon);
            BattleServerCommandQueue_Put(handler->queue, SC_TRANSFORM, monId, targetId);
            BattleHandler_SetString(handler, &param->string);
            if (param->popup) {
                ServerDisplay_AbilityPopupRemove(handler, mon);
            }
            if (oldAbility != GetBattleMonStat(mon, BATTLEMON_EFFECTIVE_ABILITY)) {
                state = PushState(&handler->actionState, 0x3f37);
                ServerEvent_ChangeAbilityAfter(handler, monId);
                PopState(&handler->actionState, state, 0x3f39);
            }
            return TRUE;
        }
    }
    return FALSE;
}

u8 BattleHandler_IllusionBreak(BattleServerFlow *handler, BattleHandlerIllusionBreakParam *param) {
    BattleMon *mon;

    if (DoesBattleMonExist(&handler->positionPokemon, param->monIndex)) {
        mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
        if (IsIllusionEnabled(mon)) {
            IllusionBreak(mon);
            BattleServerCommandQueue_Put(handler->queue, SC_ILLUSION_BREAK, param->monIndex);
            BattleHandler_SetString(handler, &param->string);
            return TRUE;
        }
    }
    return FALSE;
}

u8 BattleHandler_GravityCheck(BattleServerFlow *handler, BattleHandlerGravityCheckParam *param) {
    u8 monIds[6];
    u8 count;
    u8 i;
    BattleMon *mon;
    u32 changed;
    u16 code;
    u8 pos;

    pos = MonIDToBattlePosition(handler->mainModule, handler->pokemonCon, param->monIndex);
    code = (2 << 10) | pos;
    count = HandlerGetAlivePartyCount(handler, code, monIds);
    for (i = 0; i < count; i++) {
        mon = GetPokemonParam(handler->pokemonCon, monIds[i]);
        changed = FALSE;
        if (GetAdditionalConditionFlag(mon, 3)) {
            ServerControl_HideTurnCancel(handler, mon, 3);
            changed = TRUE;
        }
        if (ServerEvent_CheckFloating(handler, mon, 1)) {
            changed = TRUE;
        }
        if (CheckCondition(mon, CONDITION_MAGNET_RISE)) {
            ServerControl_CureCondition(handler, mon, CONDITION_MAGNET_RISE, 0);
            changed = TRUE;
        }
        if (CheckCondition(mon, CONDITION_TELEKINESIS)) {
            ServerControl_CureCondition(handler, mon, CONDITION_TELEKINESIS, 0);
            changed = TRUE;
        }
        if (changed) {
            BattleServerCommandQueue_PutMessage(handler->queue, SC_MESSAGE_SET, 0x43b, monIds[i], SC_MESSAGE_ARG_END);
        }
    }
    return TRUE;
}

u8 BattleHandler_HideTurnCancel(BattleServerFlow *handler, BattleHandlerHideTurnParam *param) {
    BattleMon *mon;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    if (!IsFainted(mon) && ServerControl_HideTurnCancel(handler, mon, param->flag)) {
        BattleHandler_SetString(handler, &param->string);
        return TRUE;
    }
    return FALSE;
}

// Function name from swan.
u8 BattleHandler_EffectAtPosition(BattleServerFlow *handler, const BattleHandlerEffectAtPositionParam *param) {
    if (param->hideMessageWindow) {
        BattleServerCommandQueue_Put(handler->queue, SC_HIDE_MESSAGE_WINDOW, 0);
    }
    ServerControl_ViewEffect(handler, param->effect, param->position1, param->pos2, param->reserved, param->reserve);
    BattleHandler_SetString(handler, &param->string);
    return TRUE;
}

// Function name from swan.
u8 BattleHandler_RemoveMessageWindow(BattleServerFlow *handler, BattleHandlerHeader *header) {
    BattleServerCommandQueue_Put(handler->queue, SC_HIDE_MESSAGE_WINDOW, 0);
    return TRUE;
}

// Function name from swan.
u8 BattleHandler_ChangeForm(BattleServerFlow *handler, BattleHandlerChangeFormParam *param) {
    BattleMon *mon;
    u8 currentForm;

    mon = GetPokemonParam(handler->pokemonCon, param->monIndex);
    if (!IsFainted(mon) && !TransformCheck(mon)) {
        currentForm = GetBattleMonStat(mon, BATTLEMON_FORM);
        if (currentForm != param->form) {
            if (param->popup) {
                ServerDisplay_AbilityPopupAdd(handler, mon);
            }
            ChangeForm(mon, param->form);
            BattleServerCommandQueue_Put(handler->queue, SC_CHANGE_FORM, param->monIndex, param->form);
            BattleHandler_SetString(handler, &param->string);
            if (param->popup) {
                ServerDisplay_AbilityPopupRemove(handler, mon);
            }
            return TRUE;
        }
    }
    return FALSE;
}

u8 BattleHandler_SetMoveEffectIndex(BattleServerFlow *handler, BattleHandlerMoveEffectParam *param) {
    handler->moveEffect->index = param->index;
    return TRUE;
}

u8 BattleHandler_SetMoveEffectEnable(BattleServerFlow *handler, BattleHandlerHeader *header) {
    if (!handler->moveEffect->enabled) {
        handler->moveEffect->enabled = 1;
    }
    return TRUE;
}

BOOL BattleServerFlow_UsesDamageRoll(BattleServerFlow *flow) {
    return !GetStudioMode(flow->mainModule);
}

u32 BattleServerFlow_GetScriptedRulesOutcome(BattleServerFlow *flow) {
    return flow->scriptedRulesOutcome;
}
