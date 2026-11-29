#ifndef POKEBW2_BATTLE_SERVER_SERVER_H
#define POKEBW2_BATTLE_SERVER_SERVER_H

// Overlay 167's btl_server.c: the battle server, which runs the turns with btl_server_flow.c and sends the commands to
// the clients through their adapters. Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
// where it has them

#include "types.h"
#include "battle/battle_action.h"
#include "battle/battle_record.h"
#include "battle/server/server_calculation.h"
#include "battle/server/server_command.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/math.h"
#include "struct_decls.h"

// The client ID of a BattleServerClient slot without a client
#define BATTLE_SERVER_CLIENT_NONE 0xff

// A client the server sends commands to
typedef struct {
    BtlAdapter *adapter;
    BattleParty *party;
    u8 numberMons;
    u8 numberCoverPosition;
    // Whether the adapter was given to the server, rather than made by it
    u8 isAttached;
    // BATTLE_SERVER_CLIENT_NONE for no client
    u8 clientId;
} BattleServerClient;

// The actions each client chose
typedef struct {
    BattleAction actions[4][3];
    u8 count[4];
} BattleClientActions;

// A step of the server, which returns TRUE when the battle ends
typedef BOOL (*BattleServerProc)(BtlServer *server, int *seq);

struct BtlServer {
    BattleServerProc proc;
    int seq;
    u32 padding08;
    BtlMainModule *mainModule;
    BtlPokeCon *pokemonCon;
    BattleServerClient clients[4];
    BtlServerFlow *flow;
    // What the flow's last turn ended with, a BTL_FLOW_RESULT_*
    u32 flowResult;
    // Whether it is a link battle's (BattleMain_IsCommCompetitor)
    u32 commCompetitor;
    MATHRandContext32 rand;
    BattleRecordTool recordTool;
    // Sent to the clients when the battle ends
    struct {
        u16 playerClientId;
        u16 result;
    } exitData;
    StrBuf *stringBuf;
    BattleClientIDList *clientIdList;
    BattleClientActions clientActions;
    u8 paddingE8[4];
    u8 switchModeMonId;
    u8 state;
    u8 paddingEE[2];
    BtlServerCmdQueue queue;
    BtlServerCmdQueue *queuePtr;
    u8 positionList[6];
    u8 count;
    u8 paddingCBB[4];
    u8 changeLock;
    u16 heapId;
    u8 paddingCC2[2];
};

BtlServer *BattleServer_Create(BtlMainModule *mainModule, const MATHRandContext32 *rand, BtlPokeCon *pokemonCon,
                               u32 commCompetitor, HeapID heapId);
void BattleServer_AttachClient(BtlServer *server, BtlAdapter *adapter, u8 clientId, u8 numberCoverPosition);
void BattleServer_AttachNetClient(BtlServer *server, u32 mode, NetHandle *netHandle, u8 clientId,
                                  u8 numberCoverPosition);
void BattleServer_AttachCommandCheckClient(BtlServer *server, u8 clientId, u8 numberCoverPosition);
void BattleServer_Start(BtlServer *server);
void BattleServer_Delete(BtlServer *server);
BOOL BattleServer_Main(BtlServer *server);
void BattleServer_GetClientIDList(BtlServer *server, BattleClientIDList *out);
void BattleServer_SetProc(BtlServer *server, BattleServerProc proc);
void BattleServer_SetSelectActionProc(BtlServer *server);
BOOL BattleServer_ProcStart(BtlServer *server, int *seq);
BOOL BattleServer_ProcSelectAction(BtlServer *server, int *seq);
BOOL BattleServer_IsActionChapter(BtlServer *server);
BOOL BattleServer_ProcAskEscape(BtlServer *server, int *seq);
BOOL BattleServer_ProcChangePokemonEndTurn(BtlServer *server, int *seq);
BOOL DoesSwitchModeNeedConfirming(BtlServer *server);
u8 GetNextEnemyForSwitchMode(BtlServer *server);
BOOL BattleServer_ProcChangePokemonMidTurn(BtlServer *server, int *seq);
BOOL BattleServer_ProcTimeUp(BtlServer *server, int *seq);
BOOL BattleServer_ProcBattleEnd(BtlServer *server, int *seq);
BOOL BattleServer_ProcWaitExit(BtlServer *server, int *seq);
BOOL BattleServer_ProcWildWindow(BtlServer *server, int *seq);
BOOL BattleServer_ProcWildLose(BtlServer *server, int *seq);
BOOL BattleServer_ProcCommEnd(BtlServer *server, int *seq);
BOOL BattleServer_ProcTrainerEnd(BtlServer *server, int *seq);
BOOL BattleServer_ProcFacilityEnd(BtlServer *server, int *seq);
void BattleServer_ReadRecordActions(BtlServer *server, const void *data, u32 size);
void BattleServer_NoOp(BattleClientActions *clientActions);
BOOL BattleServer_CheckCommandMismatch(BtlServer *server, u32 mode, const void *data, u32 size);
BOOL BattleServer_SendRecordStartChunk(BtlServer *server, BOOL value);
BOOL BattleServer_SendRecordActionsChunk(BtlServer *server, u8 value, BOOL flag);
void *BattleServer_MakeRecordActionsChunk(BtlServer *server, u8 value, BOOL flag, u32 *size);
void BattleServer_StoreClientActions(BtlServer *server);
void BattleServer_BroadcastCommand(BtlServer *server, u32 cmd);
void BattleServer_BroadcastCommandData(BtlServer *server, u32 cmd, const void *data, u32 size);
void BattleServer_SendCommandToClient(BtlServer *server, u32 cmd, u8 clientId, const void *data, u32 size);
BOOL BattleServer_AllClientsReplied(BtlServer *server);
void BattleServer_FinishCommand(BtlServer *server);
void BattleServer_ResetAdapters(BtlServer *server);
void ServerClient_Clear(BattleServerClient *client);
BOOL IsSwitchModeEnabled(BattleServerClient *client);
void ServerClient_Attach(BattleServerClient *client, u8 clientId, BtlAdapter *adapter, u8 isAttached);
void ServerClient_SetParty(BattleServerClient *client, BattleParty *party, u8 numberCoverPosition);
BattleServerClient *BattleServer_GetClient(BtlServer *server, u8 clientId);
BattleServerClient *BattleServer_GetClientNoCheck(BtlServer *server, u8 clientId);
BOOL BattleServer_IsClientActive(BtlServer *server, u8 clientId);
u8 ClientActions_GetCount(const BattleClientActions *clientActions, u8 clientId);
BattleAction ClientActions_GetAction(const BattleClientActions *clientActions, u8 clientId, u8 index);
void BattleServer_SendNicknameBeacon(BtlServer *server, BattleMon *mon);
void BattleServer_NotifyCapture(BtlServer *server, BattleMon *mon);
void BattleServer_AddPayDayMoney(BtlServer *server, u32 money);
void BattleServer_SetDoublePrizeMoney(BtlServer *server);
void BattleServer_ClearChangeRequests(BtlServer *server);
void RequestChangePokemon(BtlServer *server, u8 pos);
BtlServerFlow *BattleServer_GetFlow(BtlServer *server);

#endif // POKEBW2_BATTLE_SERVER_SERVER_H
