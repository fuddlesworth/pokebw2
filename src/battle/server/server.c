// The ROM names this file btl_server.c.
#include "types.h"
#include "battle/battle_action.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"
#include "battle/battle_record.h"
#include "battle/battle_result.h"
#include "battle/client/client_adapter.h"
#include "battle/server/server.h"
#include "battle/server/server_calculation.h"
#include "battle/server/server_flow.h"
#include "constants/pokemon.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_pokemon_party.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/net/net_game_beacon.h"
#include "system/net/net_game_comm.h"
#include "system/sound/sound_system.h"

// The steps of BattleServer_ProcStart: send the setup, run the battle's start, then send its first commands and wait
// for the clients to take them
enum {
    BATTLE_SERVER_START_SEQUENCE_SETUP_VIEW,
    BATTLE_SERVER_START_SEQUENCE_WAIT_SETUP_VIEW,
    BATTLE_SERVER_START_SEQUENCE_WAIT_RECORD_START,
    BATTLE_SERVER_START_SEQUENCE_SEND_COMMANDS,
    BATTLE_SERVER_START_SEQUENCE_WAIT_COMMANDS,
};

// The steps of BattleServer_ProcSelectAction: the bag's mode setup, the clients' actions, and the turn they make
enum {
    BATTLE_SERVER_ACTION_SEQUENCE_RUN_BAG,
    BATTLE_SERVER_ACTION_SEQUENCE_WAIT_BAG,
    BATTLE_SERVER_ACTION_SEQUENCE_SELECT_ACTION,
    BATTLE_SERVER_ACTION_SEQUENCE_WAIT_SELECT,
    BATTLE_SERVER_ACTION_SEQUENCE_WAIT_RECORD,
    BATTLE_SERVER_ACTION_SEQUENCE_PREPARE_TURN,
    BATTLE_SERVER_ACTION_SEQUENCE_RUN_TURN,
    BATTLE_SERVER_ACTION_SEQUENCE_WAIT_TURN,
};

// The steps of BattleServer_ProcAskEscape: ask whether the player goes on, then try to escape
enum {
    BATTLE_SERVER_ESCAPE_SEQUENCE_CONFIRM,
    BATTLE_SERVER_ESCAPE_SEQUENCE_WAIT_CONFIRM,
    BATTLE_SERVER_ESCAPE_SEQUENCE_WAIT_ESCAPE,
};

// The steps of BattleServer_ProcChangePokemonEndTurn: the switch after a faint, and the turn it takes
enum {
    BATTLE_SERVER_FAINT_SEQUENCE_SELECT_CHANGE,
    BATTLE_SERVER_FAINT_SEQUENCE_WAIT_SELECT,
    BATTLE_SERVER_FAINT_SEQUENCE_WAIT_CONFIRM,
    BATTLE_SERVER_FAINT_SEQUENCE_WAIT_RECORD,
    BATTLE_SERVER_FAINT_SEQUENCE_PREPARE,
    BATTLE_SERVER_FAINT_SEQUENCE_RUN,
    BATTLE_SERVER_FAINT_SEQUENCE_WAIT_RUN,
};

// The steps of BattleServer_ProcChangePokemonMidTurn: the switch a move makes in the middle of a turn, and the turn it
// takes
enum {
    BATTLE_SERVER_MID_TURN_SEQUENCE_SELECT_CHANGE,
    BATTLE_SERVER_MID_TURN_SEQUENCE_WAIT_SELECT,
    BATTLE_SERVER_MID_TURN_SEQUENCE_WAIT_RECORD,
    BATTLE_SERVER_MID_TURN_SEQUENCE_PREPARE,
    BATTLE_SERVER_MID_TURN_SEQUENCE_RUN,
    BATTLE_SERVER_MID_TURN_SEQUENCE_WAIT_RUN,
};

// The steps of BattleServer_ProcTimeUp: record the timeout, then tell the clients that time is up
enum {
    BATTLE_SERVER_TIME_UP_SEQUENCE_SEND_TIMEOUT,
    BATTLE_SERVER_TIME_UP_SEQUENCE_WAIT_TIMEOUT,
    BATTLE_SERVER_TIME_UP_SEQUENCE_WAIT_TIME_UP,
};

// The steps of BattleServer_ProcWaitExit: wait for the player to press a key or touch the screen
enum {
    BATTLE_SERVER_WAIT_EXIT_SEQUENCE_WAIT_INPUT,
    BATTLE_SERVER_WAIT_EXIT_SEQUENCE_END,
};

// The steps of the procs that end a battle: send the exit command, wait for the replies, then end
enum {
    BATTLE_SERVER_EXIT_SEQUENCE_SEND_EXIT,
    BATTLE_SERVER_EXIT_SEQUENCE_WAIT_EXIT,
    BATTLE_SERVER_EXIT_SEQUENCE_END,
};

BattleServer *BattleServer_Create(BattleMainModule *mainModule, const MATHRandContext32 *rand,
                                  BattlePokemonCon *pokemonCon, u32 commCompetitor, HeapID heapId) {
    BattleServer *server = GFL_HeapAllocate(heapId, sizeof(BattleServer), TRUE, "btl_server.c", 0xae);
    int i;

    server->mainModule = mainModule;
    server->pokemonCon = pokemonCon;
    server->heapId = heapId;
    server->queuePtr = &server->queue;
    server->state = 0;
    server->flow = NULL;
    server->count = 0;
    server->changeLock = 0;
    server->commCompetitor = commCompetitor;
    server->rand = *rand;
    server->stringBuf = GFL_StringBufCreate(0x20, heapId);
    BattleCalculation_ResetRand(rand);
    for (i = 0; i < 4; i++) {
        ServerClient_Clear(&server->clients[i]);
    }
    server->flow = BattleServerFlow_Create(server, server->mainModule, server->pokemonCon, &server->queue,
                                           server->commCompetitor, server->heapId);
    server->clientIdList = BattleServerFlow_GetClientIDList(server->flow);
    BattleServer_SetProc(server, BattleServer_ProcStart);
    return server;
}

void BattleServer_AttachClient(BattleServer *server, BattleAdapter *adapter, u8 clientId, u8 numberCoverPosition) {
    BattleParty *party = GetPartyData(server->pokemonCon, clientId);

    ServerClient_Attach(&server->clients[clientId], clientId, adapter, TRUE);
    ServerClient_SetParty(&server->clients[clientId], party, numberCoverPosition);
}

void BattleServer_AttachNetClient(BattleServer *server, u32 mode, NetHandle *netHandle, u8 clientId,
                                  u8 numberCoverPosition) {
    BattleParty *party = GetPartyData(server->pokemonCon, clientId);
    BattleAdapter *adapter = BattleAdapter_Create(netHandle, clientId, TRUE, server->heapId);

    ServerClient_Attach(&server->clients[clientId], clientId, adapter, FALSE);
    ServerClient_SetParty(&server->clients[clientId], party, numberCoverPosition);
}

void BattleServer_AttachCommandCheckClient(BattleServer *server, u8 clientId, u8 numberCoverPosition) {
    BattleParty *party = GetPartyData(server->pokemonCon, clientId);

    ServerClient_Attach(&server->clients[clientId], clientId, NULL, FALSE);
    ServerClient_SetParty(&server->clients[clientId], party, numberCoverPosition);
}

void BattleServer_Start(BattleServer *server) {
    BattleServer_SetProc(server, BattleServer_ProcStart);
    BattleServer_ResetAdapters(server);
    BattleServerFlow_ResetSystem(server->flow);
}

void BattleServer_Delete(BattleServer *server) {
    int i;

    GFL_StringBufFree(server->stringBuf);
    BattleServerFlow_Delete(server->flow);
    for (i = 0; i < 4; i++) {
        if (server->clients[i].clientId != BATTLE_SERVER_CLIENT_NONE && server->clients[i].adapter != NULL &&
            !server->clients[i].isAttached) {
            BattleAdapter_Delete(server->clients[i].adapter);
        }
    }
    GFL_HeapFree(server);
}

BOOL BattleServer_Main(BattleServer *server) {
    if (server->state != 2) {
        if (server->proc(server, &server->seq)) {
            BattleServer_BroadcastCommandData(server, BATTLE_ACTION_COMMAND_QUIT, server->clientIdList,
                                              sizeof(BattleClientIDList));
            server->state = 2;
        }
    } else if (BattleServer_AllClientsReplied(server)) {
        return TRUE;
    }
    return FALSE;
}

void BattleServer_GetClientIDList(BattleServer *server, BattleClientIDList *out) {
    *out = *server->clientIdList;
}

void BattleServer_SetProc(BattleServer *server, BattleServerProc proc) {
    server->proc = proc;
    server->seq = 0;
}

void BattleServer_SetSelectActionProc(BattleServer *server) {
    BattleServer_SetProc(server, BattleServer_ProcSelectAction);
}

BOOL BattleServer_ProcStart(BattleServer *server, int *seq) {
    switch (*seq) {
    case BATTLE_SERVER_START_SEQUENCE_SETUP_VIEW:
        BattleServer_BroadcastCommand(server, BATTLE_ACTION_COMMAND_SETUP_VIEW);
        (*seq)++;
    case BATTLE_SERVER_START_SEQUENCE_WAIT_SETUP_VIEW:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            if (BattleSetup_GetBattleType(server->mainModule) != BTL_TYPE_CAPTURE_DEMO) {
                BattleServer_SendRecordStartChunk(server, BattleServerFlow_StartBattle(server->flow));
                (*seq)++;
            } else {
                BattleServer_SetProc(server, BattleServer_ProcBattleEnd);
            }
        }
        break;
    case BATTLE_SERVER_START_SEQUENCE_WAIT_RECORD_START:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            (*seq)++;
        }
        break;
    case BATTLE_SERVER_START_SEQUENCE_SEND_COMMANDS:
        BattleServer_BroadcastCommandData(server, BATTLE_ACTION_COMMAND_SERVER_COMMAND, server->queuePtr->buffer,
                                          server->queuePtr->writePtr);
        (*seq)++;
        break;
    case BATTLE_SERVER_START_SEQUENCE_WAIT_COMMANDS:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            BattleServer_SetSelectActionProc(server);
        }
        break;
    }
    return FALSE;
}

BOOL BattleServer_ProcSelectAction(BattleServer *server, int *seq) {
    switch (*seq) {
    case BATTLE_SERVER_ACTION_SEQUENCE_RUN_BAG:
        if (ServerControl_RunBagModeSetup(server->flow)) {
            BattleServer_BroadcastCommandData(server, BATTLE_ACTION_COMMAND_SERVER_COMMAND, server->queuePtr->buffer,
                                              server->queuePtr->writePtr);
            (*seq)++;
        } else {
            *seq += 2;
        }
        break;
    case BATTLE_SERVER_ACTION_SEQUENCE_WAIT_BAG:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            (*seq)++;
        }
        break;
    case BATTLE_SERVER_ACTION_SEQUENCE_SELECT_ACTION:
        BattleServer_BroadcastCommand(server, BATTLE_ACTION_COMMAND_SELECT_ACTION);
        (*seq)++;
        break;
    case BATTLE_SERVER_ACTION_SEQUENCE_WAIT_SELECT:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            if (IsGameTimeUp(server->mainModule)) {
                BattleServer_SetProc(server, BattleServer_ProcTimeUp);
            } else if (BattleMain_CheckOwnWindowDone(server->mainModule)) {
                BattleServer_SetProc(server, BattleServer_ProcBattleEnd);
            } else {
                BattleServer_StoreClientActions(server);
                if (BattleServer_SendRecordActionsChunk(server, BATTLE_RECORD_CHECK_TURN,
                                                        BattleServer_IsActionChapter(server))) {
                    (*seq)++;
                } else {
                    *seq += 2;
                }
            }
        }
        break;
    case BATTLE_SERVER_ACTION_SEQUENCE_WAIT_RECORD:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            (*seq)++;
        }
        break;
    case BATTLE_SERVER_ACTION_SEQUENCE_PREPARE_TURN:
        BattleServerFlow_PrepareTurn(server->flow);
        BattleServer_FinishCommand(server);
        (*seq)++;
    case BATTLE_SERVER_ACTION_SEQUENCE_RUN_TURN:
        server->flowResult = BattleServerFlow_RunTurn(server->flow, &server->clientActions);
        if (GetCommMode(server->mainModule)) {
            BattleServer_NoOp(&server->clientActions);
        }
        BattleServer_BroadcastCommandData(server, BATTLE_ACTION_COMMAND_SERVER_COMMAND, server->queuePtr->buffer,
                                          server->queuePtr->writePtr);
        (*seq)++;
        break;
    case BATTLE_SERVER_ACTION_SEQUENCE_WAIT_TURN:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            switch (server->flowResult) {
            case BATTLE_FLOW_RESULT_NONE:
                BattleServer_SetSelectActionProc(server);
                break;
            case BATTLE_FLOW_RESULT_CONTINUE:
                *seq = BATTLE_SERVER_ACTION_SEQUENCE_RUN_TURN;
                break;
            case BATTLE_FLOW_RESULT_FAINT_SWITCH: {
                u32 battleType = BattleSetup_GetBattleType(server->mainModule);
                u32 battleStyle = BattleSetup_GetBattleStyle(server->mainModule);

                if (battleType == BTL_TYPE_WILD && battleStyle == BTL_STYLE_SINGLE) {
                    BattleServer_SetProc(server, BattleServer_ProcAskEscape);
                } else {
                    BattleServer_SetProc(server, BattleServer_ProcChangePokemonEndTurn);
                }
                break;
            }
            case BATTLE_FLOW_RESULT_MID_TURN_SWITCH:
                BattleServer_SetProc(server, BattleServer_ProcChangePokemonMidTurn);
                break;
            case BATTLE_FLOW_RESULT_CAPTURE:
                BattleMain_StoreSlotNthResult(server->mainModule, ServerControl_GetChosenSlot(server->flow));
                BattleServer_SetProc(server, BattleServer_ProcBattleEnd);
                return FALSE;
            case BATTLE_FLOW_RESULT_BATTLE_END:
                SetBattleResult(server->mainModule, BattleServerFlow_GetBattleResult(server->flow));
                BattleServer_SetProc(server, BattleServer_ProcBattleEnd);
                return FALSE;
            case BATTLE_FLOW_RESULT_ESCAPE:
            default:
                return TRUE;
            }
        }
        break;
    }
    return FALSE;
}

BOOL BattleServer_IsActionChapter(BattleServer *server) {
    return TRUE;
}

BOOL BattleServer_ProcAskEscape(BattleServer *server, int *seq) {
    switch (*seq) {
    case BATTLE_SERVER_ESCAPE_SEQUENCE_CONFIRM:
        BattleServer_BroadcastCommand(server, BATTLE_ACTION_COMMAND_CONFIRM_NEXT_POKEMON);
        (*seq)++;
        break;
    case BATTLE_SERVER_ESCAPE_SEQUENCE_WAIT_CONFIRM:
        if (BattleServer_AllClientsReplied(server)) {
            u8 clientId = GetPlayerClientID(server->mainModule);
            u8 *reply;

            BattleServer_FinishCommand(server);
            reply = BattleAdapter_GetReturnData(server->clients[clientId].adapter, NULL);
            if (*reply == 0) {
                BattleServer_SetProc(server, BattleServer_ProcChangePokemonEndTurn);
                break;
            }
            server->flowResult = BattleServerFlow_TryEscape(server->flow);
            BattleServer_BroadcastCommandData(server, BATTLE_ACTION_COMMAND_SERVER_COMMAND, server->queuePtr->buffer,
                                              server->queuePtr->writePtr);
            (*seq)++;
        }
        break;
    case BATTLE_SERVER_ESCAPE_SEQUENCE_WAIT_ESCAPE:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            if (server->flowResult) {
                return TRUE;
            }
            BattleServer_SetProc(server, BattleServer_ProcChangePokemonEndTurn);
        }
        break;
    }
    return FALSE;
}

BOOL BattleServer_ProcChangePokemonEndTurn(BattleServer *server, int *seq) {
    switch (*seq) {
    case BATTLE_SERVER_FAINT_SEQUENCE_SELECT_CHANGE:
        BattleServer_BroadcastCommandData(server, BATTLE_ACTION_COMMAND_SELECT_CHANGE_FAINTED, server->positionList,
                                          server->count);
        (*seq)++;
        break;
    case BATTLE_SERVER_FAINT_SEQUENCE_WAIT_SELECT:
        if (BattleServer_AllClientsReplied(server)) {
            if (DoesSwitchModeNeedConfirming(server)) {
                server->switchModeMonId = GetNextEnemyForSwitchMode(server);
                BattleServer_SendCommandToClient(server, BATTLE_ACTION_COMMAND_CONFIRM_SHIFT_SWITCH, 0,
                                                 &server->switchModeMonId, 1);
            }
            (*seq)++;
        }
        break;
    case BATTLE_SERVER_FAINT_SEQUENCE_WAIT_CONFIRM:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            if (BattleMain_CheckOwnWindowDone(server->mainModule)) {
                BattleServer_SetProc(server, BattleServer_ProcBattleEnd);
            } else {
                BattleServer_StoreClientActions(server);
                if (BattleServer_SendRecordActionsChunk(server, BATTLE_RECORD_CHECK_FAINT_SWITCH, FALSE)) {
                    (*seq)++;
                } else {
                    *seq += 2;
                }
            }
        }
        break;
    case BATTLE_SERVER_FAINT_SEQUENCE_WAIT_RECORD:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            (*seq)++;
        }
        break;
    case BATTLE_SERVER_FAINT_SEQUENCE_PREPARE:
        BattleServer_FinishCommand(server);
        BattleServerFlow_PrepareFaintSwitch(server->flow);
        (*seq)++;
    case BATTLE_SERVER_FAINT_SEQUENCE_RUN:
        server->flowResult = BattleServerFlow_RunFaintSwitch(server->flow, &server->clientActions);
        BattleServer_BroadcastCommandData(server, BATTLE_ACTION_COMMAND_SERVER_COMMAND, server->queuePtr->buffer,
                                          server->queuePtr->writePtr);
        (*seq)++;
        break;
    case BATTLE_SERVER_FAINT_SEQUENCE_WAIT_RUN:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            switch (server->flowResult) {
            case BATTLE_FLOW_RESULT_FAINT_SWITCH:
                *seq = BATTLE_SERVER_FAINT_SEQUENCE_SELECT_CHANGE;
                break;
            case BATTLE_FLOW_RESULT_CONTINUE:
                *seq = BATTLE_SERVER_FAINT_SEQUENCE_RUN;
                break;
            case BATTLE_FLOW_RESULT_BATTLE_END:
                SetBattleResult(server->mainModule, BattleServerFlow_GetBattleResult(server->flow));
                BattleServer_SetProc(server, BattleServer_ProcBattleEnd);
                break;
            case BATTLE_FLOW_RESULT_ESCAPE:
                return TRUE;
            default:
                BattleServer_SetSelectActionProc(server);
                break;
            }
        }
        break;
    }
    return FALSE;
}

// Function names from swan.
BOOL DoesSwitchModeNeedConfirming(BattleServer *server) {
    u32 i;
    BattleParty *party;

    if (IsSwitchMode(server->mainModule) && server->count != 0) {
        for (i = 0; i < server->count; i++) {
            if (GetClientIDFromPosition(server->mainModule, server->positionList[i]) == 0) {
                return FALSE;
            }
        }
        party = GetPartyData(server->pokemonCon, GetPlayerClientID(server->mainModule));
        if (GetAlivePartyCount(party) < 2) {
            return FALSE;
        }
        return TRUE;
    }
    return FALSE;
}

u8 GetNextEnemyForSwitchMode(BattleServer *server) {
    BattleServerClient *client;
    BattleAction *action;
    u8 slot;

    client = &server->clients[1];
    if (IsSwitchModeEnabled(client)) {
        action = BattleAdapter_GetReturnData(client->adapter, NULL);
        if (BattleAction_GetAction(action) == BATTLE_ACTION_CHANGE) {
            slot = action->change.slot;
            return GetMonID(GetClientMonData(server->pokemonCon, 1, slot));
        }
    }
    return BATTLE_MONID_NONE;
}

BOOL BattleServer_ProcChangePokemonMidTurn(BattleServer *server, int *seq) {
    switch (*seq) {
    case BATTLE_SERVER_MID_TURN_SEQUENCE_SELECT_CHANGE:
        BattleServer_BroadcastCommandData(server, BATTLE_ACTION_COMMAND_SELECT_CHANGE_MID_TURN, server->positionList,
                                          server->count);
        (*seq)++;
        break;
    case BATTLE_SERVER_MID_TURN_SEQUENCE_WAIT_SELECT:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            if (BattleMain_CheckOwnWindowDone(server->mainModule)) {
                BattleServer_SetProc(server, BattleServer_ProcBattleEnd);
            } else {
                BattleServer_StoreClientActions(server);
                if (BattleServer_SendRecordActionsChunk(server, BATTLE_RECORD_CHECK_MID_TURN_SWITCH, FALSE)) {
                    (*seq)++;
                } else {
                    *seq += 2;
                }
            }
        }
        break;
    case BATTLE_SERVER_MID_TURN_SEQUENCE_WAIT_RECORD:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            (*seq)++;
        }
        break;
    case BATTLE_SERVER_MID_TURN_SEQUENCE_PREPARE:
        BattleServer_FinishCommand(server);
        BattleServerFlow_PrepareMidTurnSwitch(server->flow);
        (*seq)++;
    case BATTLE_SERVER_MID_TURN_SEQUENCE_RUN:
        BattleServerCommandQueue_Init(server->queuePtr);
        server->flowResult = BattleServerFlow_RunMidTurnSwitch(server->flow, &server->clientActions);
        BattleServer_BroadcastCommandData(server, BATTLE_ACTION_COMMAND_SERVER_COMMAND, server->queuePtr->buffer,
                                          server->queuePtr->writePtr);
        (*seq)++;
        break;
    case BATTLE_SERVER_MID_TURN_SEQUENCE_WAIT_RUN:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            switch (server->flowResult) {
            case BATTLE_FLOW_RESULT_MID_TURN_SWITCH:
                *seq = BATTLE_SERVER_MID_TURN_SEQUENCE_SELECT_CHANGE;
                break;
            case BATTLE_FLOW_RESULT_CONTINUE:
                *seq = BATTLE_SERVER_MID_TURN_SEQUENCE_RUN;
                break;
            case BATTLE_FLOW_RESULT_FAINT_SWITCH:
                BattleServer_SetProc(server, BattleServer_ProcChangePokemonEndTurn);
                break;
            case BATTLE_FLOW_RESULT_BATTLE_END:
                SetBattleResult(server->mainModule, BattleServerFlow_GetBattleResult(server->flow));
                BattleServer_SetProc(server, BattleServer_ProcBattleEnd);
                break;
            case BATTLE_FLOW_RESULT_ESCAPE:
                return TRUE;
            default:
                BattleServer_SetSelectActionProc(server);
                break;
            }
        }
        break;
    }
    return FALSE;
}

BOOL BattleServer_ProcTimeUp(BattleServer *server, int *seq) {
    switch (*seq) {
    case BATTLE_SERVER_TIME_UP_SEQUENCE_SEND_TIMEOUT: {
        u32 size;
        void *data = BattleRecordTool_MakeTimeoutChunk(&server->recordTool, &size);

        BattleServer_BroadcastCommandData(server, BATTLE_ACTION_COMMAND_STORE_RECORD, data, size);
        (*seq)++;
        break;
    }
    case BATTLE_SERVER_TIME_UP_SEQUENCE_WAIT_TIMEOUT:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            BattleServer_BroadcastCommand(server, BATTLE_ACTION_COMMAND_TIME_UP);
            (*seq)++;
        }
        break;
    case BATTLE_SERVER_TIME_UP_SEQUENCE_WAIT_TIME_UP:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            SetBattleResult(server->mainModule, BattleServerFlow_GetBattleResult(server->flow));
            BattleServer_SetProc(server, BattleServer_ProcBattleEnd);
        }
        break;
    }
    return FALSE;
}

BOOL BattleServer_ProcBattleEnd(BattleServer *server, int *seq) {
    u32 result = GetBattleResult(server->mainModule);

    server->exitData.result = result;
    server->exitData.playerClientId = GetPlayerClientID(server->mainModule);
    switch (BattleSetup_GetBattleType(server->mainModule)) {
    case BTL_TYPE_TRAINER:
        BattleServer_SetProc(server, BattleServer_ProcTrainerEnd);
        break;
    case BTL_TYPE_FACILITY:
        BattleServer_SetProc(server, BattleServer_ProcFacilityEnd);
        break;
    case BTL_TYPE_COMM:
        BattleServer_SetProc(server, BattleServer_ProcCommEnd);
        break;
    case BTL_TYPE_WILD:
        if (result == BATTLE_RESULT_VICTORY) {
            BattleServer_SetProc(server, BattleServer_ProcWildWindow);
        } else if (result == BATTLE_RESULT_DEFEAT || result == BATTLE_RESULT_DRAW) {
            BattleServer_SetProc(server, BattleServer_ProcWildLose);
        } else {
            BattleServer_SetProc(server, BattleServer_ProcWaitExit);
        }
        break;
    default:
        if (result == BATTLE_RESULT_VICTORY) {
            GFL_SoundBGMPlay(GetWindowBGM(server->mainModule), 0xffff);
        }
        BattleServer_SetProc(server, BattleServer_ProcWaitExit);
        break;
    }
    return FALSE;
}

BOOL BattleServer_ProcWaitExit(BattleServer *server, int *seq) {
    switch (*seq) {
    case BATTLE_SERVER_WAIT_EXIT_SEQUENCE_WAIT_INPUT: {
        BOOL done = FALSE;

        if (!IsRecordPlayMode(server->mainModule)) {
            if ((GCTX_HIDGetPressedKeys() & 3) || GFL_HIDIsTouchPressed()) {
                done = TRUE;
            }
        } else {
            done = TRUE;
        }
        if (done) {
            (*seq)++;
            return TRUE;
        }
        break;
    }
    case BATTLE_SERVER_WAIT_EXIT_SEQUENCE_END:
        return TRUE;
    }
    return FALSE;
}

BOOL BattleServer_ProcWildWindow(BattleServer *server, int *seq) {
    switch (*seq) {
    case BATTLE_SERVER_EXIT_SEQUENCE_SEND_EXIT:
        BattleServer_BroadcastCommandData(server, BATTLE_ACTION_COMMAND_EXIT_WILD_WINDOW, &server->exitData,
                                          sizeof(server->exitData));
        (*seq)++;
        break;
    case BATTLE_SERVER_EXIT_SEQUENCE_WAIT_EXIT:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            (*seq)++;
        }
        break;
    case BATTLE_SERVER_EXIT_SEQUENCE_END:
        BattleServer_SetProc(server, BattleServer_ProcWaitExit);
        break;
    }
    return FALSE;
}

BOOL BattleServer_ProcWildLose(BattleServer *server, int *seq) {
    switch (*seq) {
    case BATTLE_SERVER_EXIT_SEQUENCE_SEND_EXIT:
        BattleServer_BroadcastCommandData(server, BATTLE_ACTION_COMMAND_EXIT_WILD_LOSE, &server->exitData,
                                          sizeof(server->exitData));
        (*seq)++;
        break;
    case BATTLE_SERVER_EXIT_SEQUENCE_WAIT_EXIT:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            (*seq)++;
        }
        break;
    case BATTLE_SERVER_EXIT_SEQUENCE_END:
        BattleServer_SetProc(server, BattleServer_ProcWaitExit);
        break;
    }
    return FALSE;
}

BOOL BattleServer_ProcCommEnd(BattleServer *server, int *seq) {
    switch (*seq) {
    case BATTLE_SERVER_EXIT_SEQUENCE_SEND_EXIT:
        BattleServer_BroadcastCommandData(server, BATTLE_ACTION_COMMAND_EXIT_COMM, &server->exitData,
                                          sizeof(server->exitData));
        (*seq)++;
        break;
    case BATTLE_SERVER_EXIT_SEQUENCE_WAIT_EXIT:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            (*seq)++;
        }
        break;
    case BATTLE_SERVER_EXIT_SEQUENCE_END:
        return TRUE;
    }
    return FALSE;
}

BOOL BattleServer_ProcTrainerEnd(BattleServer *server, int *seq) {
    switch (*seq) {
    case BATTLE_SERVER_EXIT_SEQUENCE_SEND_EXIT:
        BattleServer_BroadcastCommandData(server, BATTLE_ACTION_COMMAND_EXIT_TRAINER, &server->exitData,
                                          sizeof(server->exitData));
        (*seq)++;
        break;
    case BATTLE_SERVER_EXIT_SEQUENCE_WAIT_EXIT:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            (*seq)++;
        }
        break;
    case BATTLE_SERVER_EXIT_SEQUENCE_END:
        BattleServer_SetProc(server, BattleServer_ProcWaitExit);
        break;
    }
    return FALSE;
}

BOOL BattleServer_ProcFacilityEnd(BattleServer *server, int *seq) {
    switch (*seq) {
    case BATTLE_SERVER_EXIT_SEQUENCE_SEND_EXIT:
        BattleServer_BroadcastCommandData(server, BATTLE_ACTION_COMMAND_EXIT_FACILITY, &server->exitData,
                                          sizeof(server->exitData));
        (*seq)++;
        break;
    case BATTLE_SERVER_EXIT_SEQUENCE_WAIT_EXIT:
        if (BattleServer_AllClientsReplied(server)) {
            BattleServer_FinishCommand(server);
            (*seq)++;
        }
        break;
    case BATTLE_SERVER_EXIT_SEQUENCE_END:
        if (!GetCommMode(server->mainModule)) {
            BattleServer_SetProc(server, BattleServer_ProcWaitExit);
            break;
        }
        return TRUE;
    }
    return FALSE;
}

// Reads the actions of a recorded turn
void BattleServer_ReadRecordActions(BattleServer *server, const void *data, u32 size) {
    BattleAction actions[3];
    u32 pos;
    u8 clientId;
    u8 count;
    u8 i;

    pos = 0;
    for (i = 0; i < 4; i++) {
        server->clientActions.count[i] = 0;
    }
    BattleRecordTool_SetData(&server->recordTool, data, size);
    while (BattleRecordTool_ReadClientActions(&server->recordTool, &pos, &clientId, &count, actions)) {
        for (i = 0; i < count; i++) {
            server->clientActions.actions[clientId][i] = actions[i];
        }
        server->clientActions.count[clientId] = count;
    }
}

void BattleServer_NoOp(BattleClientActions *clientActions) {
}

// Whether running the step mode writes commands different from data
BOOL BattleServer_CheckCommandMismatch(BattleServer *server, u32 mode, const void *data, u32 size) {
    BattleServerCommandQueue_Init(server->queuePtr);
    switch (mode) {
    case BATTLE_RECORD_CHECK_START:
        BattleServerFlow_StartBattle(server->flow);
        break;
    case BATTLE_RECORD_CHECK_TURN:
        BattleServerFlow_PrepareTurn(server->flow);
        BattleServerFlow_RunTurn(server->flow, &server->clientActions);
        break;
    case BATTLE_RECORD_CHECK_FAINT_SWITCH:
        BattleServerFlow_PrepareFaintSwitch(server->flow);
        BattleServerFlow_RunFaintSwitch(server->flow, &server->clientActions);
        break;
    case BATTLE_RECORD_CHECK_MID_TURN_SWITCH:
        BattleServerFlow_PrepareMidTurnSwitch(server->flow);
        BattleServerFlow_RunMidTurnSwitch(server->flow, &server->clientActions);
        break;
    }
    if (server->queuePtr->writePtr == size && GFL_STD_MemCmp(server->queuePtr->buffer, data, size) == 0) {
        return FALSE;
    }
    return TRUE;
}

BOOL BattleServer_SendRecordStartChunk(BattleServer *server, BOOL value) {
    u32 size;
    void *data;

    BattleRecordTool_Init(&server->recordTool, TRUE);
    data = BattleRecordTool_MakeTurnChunk(&server->recordTool, &size, value);
    BattleServer_BroadcastCommandData(server, BATTLE_ACTION_COMMAND_STORE_RECORD, data, size);
    return TRUE;
}

BOOL BattleServer_SendRecordActionsChunk(BattleServer *server, u8 value, BOOL flag) {
    u32 size;
    void *data = BattleServer_MakeRecordActionsChunk(server, value, flag, &size);

    if (data != NULL) {
        BattleServer_BroadcastCommandData(server, BATTLE_ACTION_COMMAND_STORE_RECORD, data, size);
        return TRUE;
    }
    return FALSE;
}

void *BattleServer_MakeRecordActionsChunk(BattleServer *server, u8 value, BOOL flag, u32 *size) {
    u32 i;

    BattleRecordTool_Init(&server->recordTool, flag);
    for (i = 0; i < 4; i++) {
        if (server->clients[i].clientId != BATTLE_SERVER_CLIENT_NONE) {
            u32 actionSize;
            void *actions = BattleAdapter_GetReturnData(server->clients[i].adapter, &actionSize);

            BattleRecordTool_AddClientActions(&server->recordTool, i, actions, actionSize / sizeof(BattleAction));
        }
    }
    return BattleRecordTool_FinishChunk(&server->recordTool, value, size);
}

void BattleServer_StoreClientActions(BattleServer *server) {
    u32 i;

    for (i = 0; i < 4; i++) {
        BattleServerClient *client = &server->clients[i];

        server->clientActions.count[i] = 0;
        if (IsSwitchModeEnabled(client)) {
            u32 size;
            BattleAction *actions = BattleAdapter_GetReturnData(client->adapter, &size);
            u32 j;
            u32 count = size / sizeof(BattleAction);

            for (j = 0; j < count; j++) {
                server->clientActions.actions[i][j] = *actions++;
                server->clientActions.count[i]++;
            }
        }
    }
}

void BattleServer_BroadcastCommand(BattleServer *server, u32 cmd) {
    BattleServer_BroadcastCommandData(server, cmd, NULL, 0);
}

void BattleServer_BroadcastCommandData(BattleServer *server, u32 cmd, const void *data, u32 size) {
    int i;

    BattleAdapter_ClearNetReplies();
    for (i = 0; i < 4; i++) {
        if (IsSwitchModeEnabled(&server->clients[i])) {
            BattleAdapter_SetCommand(server->clients[i].adapter, cmd, data, size);
        }
    }
    BattleAdapter_Idle();
}

void BattleServer_SendCommandToClient(BattleServer *server, u32 cmd, u8 clientId, const void *data, u32 size) {
    BattleServerClient *client = &server->clients[clientId];

    if (IsSwitchModeEnabled(client)) {
        BattleAdapter_SetIdle(client->adapter);
        BattleAdapter_SetCommand(client->adapter, cmd, data, size);
    }
}

BOOL BattleServer_AllClientsReplied(BattleServer *server) {
    BOOL done = TRUE;
    int i;

    for (i = 0; i < 4; i++) {
        if (IsSwitchModeEnabled(&server->clients[i]) && !BattleAdapter_WaitCommand(server->clients[i].adapter)) {
            done = FALSE;
        }
    }
    return done;
}

void BattleServer_FinishCommand(BattleServer *server) {
    int i;

    for (i = 0; i < 4; i++) {
        if (IsSwitchModeEnabled(&server->clients[i])) {
            BattleAdapter_SetIdle(server->clients[i].adapter);
        }
    }
}

void BattleServer_ResetAdapters(BattleServer *server) {
    int i;

    for (i = 0; i < 4; i++) {
        if (IsSwitchModeEnabled(&server->clients[i])) {
            BattleAdapter_ResetState(server->clients[i].adapter);
        }
    }
}

void ServerClient_Clear(BattleServerClient *client) {
    client->clientId = BATTLE_SERVER_CLIENT_NONE;
}

// Function name from swan.
BOOL IsSwitchModeEnabled(BattleServerClient *client) {
    if (client->clientId != BATTLE_SERVER_CLIENT_NONE) {
        return TRUE;
    }
    return FALSE;
}

void ServerClient_Attach(BattleServerClient *client, u8 clientId, BattleAdapter *adapter, u8 isAttached) {
    client->clientId = clientId;
    client->adapter = adapter;
    client->isAttached = isAttached;
}

void ServerClient_SetParty(BattleServerClient *client, BattleParty *party, u8 numberCoverPosition) {
    client->party = party;
    client->numberMons = GetNumberMonsInParty(party);
    client->numberCoverPosition = numberCoverPosition;
}

BattleServerClient *BattleServer_GetClient(BattleServer *server, u8 clientId) {
    if (clientId < 4 && server->clients[clientId].clientId != BATTLE_SERVER_CLIENT_NONE) {
        return &server->clients[clientId];
    }
    return NULL;
}

BattleServerClient *BattleServer_GetClientNoCheck(BattleServer *server, u8 clientId) {
    if (server->clients[clientId].clientId != BATTLE_SERVER_CLIENT_NONE) {
        return &server->clients[clientId];
    }
    return NULL;
}

BOOL BattleServer_IsClientActive(BattleServer *server, u8 clientId) {
    if (clientId < 4) {
        return IsSwitchModeEnabled(&server->clients[clientId]);
    }
    return FALSE;
}

u8 ClientActions_GetCount(const BattleClientActions *clientActions, u8 clientId) {
    return clientActions->count[clientId];
}

BattleAction ClientActions_GetAction(const BattleClientActions *clientActions, u8 clientId, u8 index) {
    return clientActions->actions[clientId][index];
}

void BattleServer_SendNicknameBeacon(BattleServer *server, BattleMon *mon) {
    PokemonParty_GetParam(GetSrcData(mon), PKM_PARAM_NICKNAME, server->stringBuf);
    GameBeaconSystem_SendNickname(server->stringBuf);
}

void BattleServer_NotifyCapture(BattleServer *server, BattleMon *mon) {
    u32 species = PokemonParty_GetParam(GetSrcData(mon), PKM_PARAM_SPECIES, NULL);
    BOOL a = BattleSetup_IsBattleType(server->mainModule, BATTLE_SETUP_FLAG_EFFECT_ENCOUNTER);
    BOOL b = BattleSetup_IsBattleType(server->mainModule, BATTLE_SETUP_FLAG_DISGUISED);

    GameBeaconSystem_SendCapture(species, a, b);
    IncRecord(server->mainModule, 7);
    IncRecord(server->mainModule, 0x54);
    JoinAvenue_RecordActivity(0x1f);
}

void BattleServer_AddPayDayMoney(BattleServer *server, u32 money) {
    AddBonusMoney(server->mainModule, money);
}

void BattleServer_SetDoublePrizeMoney(BattleServer *server) {
    SetMoneyDoubled(server->mainModule);
}

void BattleServer_ClearChangeRequests(BattleServer *server) {
    server->count = 0;
    server->changeLock = 0;
}

// Function name from swan.
void RequestChangePokemon(BattleServer *server, u8 pos) {
    u32 i;

    for (i = 0; i < server->count; i++) {
        if (pos == server->positionList[i]) {
            return;
        }
    }
    server->positionList[server->count++] = pos;
}

BattleServerFlow *BattleServer_GetFlow(BattleServer *server) {
    return server->flow;
}
