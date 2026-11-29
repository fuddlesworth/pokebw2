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
    BattleAdapter *adapter;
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
typedef BOOL (*BattleServerProc)(BattleServer *server, int *seq);

struct BattleServer {
    BattleServerProc proc;
    int seq;
    u32 padding08;
    BattleMainModule *mainModule;
    BattlePokemonCon *pokemonCon;
    BattleServerClient clients[4];
    BattleServerFlow *flow;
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
    StringBuf *stringBuf;
    BattleClientIDList *clientIdList;
    BattleClientActions clientActions;
    u8 paddingE8[4];
    u8 switchModeMonId;
    u8 state;
    u8 paddingEE[2];
    BattleServerCommandQueue queue;
    BattleServerCommandQueue *queuePtr;
    u8 positionList[6];
    u8 count;
    u8 paddingCBB[4];
    u8 changeLock;
    u16 heapId;
    u8 paddingCC2[2];
};

BattleServer *BattleServer_Create(BattleMainModule *mainModule, const MATHRandContext32 *rand,
                                  BattlePokemonCon *pokemonCon, u32 commCompetitor, HeapID heapId);
void BattleServer_AttachClient(BattleServer *server, BattleAdapter *adapter, u8 clientId, u8 numberCoverPosition);
void BattleServer_AttachNetClient(BattleServer *server, u32 mode, NetHandle *netHandle, u8 clientId,
                                  u8 numberCoverPosition);
void BattleServer_AttachCommandCheckClient(BattleServer *server, u8 clientId, u8 numberCoverPosition);
void BattleServer_Start(BattleServer *server);
void BattleServer_Delete(BattleServer *server);
BOOL BattleServer_Main(BattleServer *server);
void BattleServer_GetClientIDList(BattleServer *server, BattleClientIDList *out);
void BattleServer_SetProc(BattleServer *server, BattleServerProc proc);
void BattleServer_SetSelectActionProc(BattleServer *server);
BOOL BattleServer_ProcStart(BattleServer *server, int *seq);
BOOL BattleServer_ProcSelectAction(BattleServer *server, int *seq);
BOOL BattleServer_IsActionChapter(BattleServer *server);
BOOL BattleServer_ProcAskEscape(BattleServer *server, int *seq);
BOOL BattleServer_ProcChangePokemonEndTurn(BattleServer *server, int *seq);
BOOL DoesSwitchModeNeedConfirming(BattleServer *server);
u8 GetNextEnemyForSwitchMode(BattleServer *server);
BOOL BattleServer_ProcChangePokemonMidTurn(BattleServer *server, int *seq);
BOOL BattleServer_ProcTimeUp(BattleServer *server, int *seq);
BOOL BattleServer_ProcBattleEnd(BattleServer *server, int *seq);
BOOL BattleServer_ProcWaitExit(BattleServer *server, int *seq);
BOOL BattleServer_ProcWildWindow(BattleServer *server, int *seq);
BOOL BattleServer_ProcWildLose(BattleServer *server, int *seq);
BOOL BattleServer_ProcCommEnd(BattleServer *server, int *seq);
BOOL BattleServer_ProcTrainerEnd(BattleServer *server, int *seq);
BOOL BattleServer_ProcFacilityEnd(BattleServer *server, int *seq);
void BattleServer_ReadRecordActions(BattleServer *server, const void *data, u32 size);
void BattleServer_NoOp(BattleClientActions *clientActions);
BOOL BattleServer_CheckCommandMismatch(BattleServer *server, u32 mode, const void *data, u32 size);
BOOL BattleServer_SendRecordStartChunk(BattleServer *server, BOOL value);
BOOL BattleServer_SendRecordActionsChunk(BattleServer *server, u8 value, BOOL flag);
void *BattleServer_MakeRecordActionsChunk(BattleServer *server, u8 value, BOOL flag, u32 *size);
void BattleServer_StoreClientActions(BattleServer *server);
void BattleServer_BroadcastCommand(BattleServer *server, u32 cmd);
void BattleServer_BroadcastCommandData(BattleServer *server, u32 cmd, const void *data, u32 size);
void BattleServer_SendCommandToClient(BattleServer *server, u32 cmd, u8 clientId, const void *data, u32 size);
BOOL BattleServer_AllClientsReplied(BattleServer *server);
void BattleServer_FinishCommand(BattleServer *server);
void BattleServer_ResetAdapters(BattleServer *server);
void ServerClient_Clear(BattleServerClient *client);
BOOL IsSwitchModeEnabled(BattleServerClient *client);
void ServerClient_Attach(BattleServerClient *client, u8 clientId, BattleAdapter *adapter, u8 isAttached);
void ServerClient_SetParty(BattleServerClient *client, BattleParty *party, u8 numberCoverPosition);
BattleServerClient *BattleServer_GetClient(BattleServer *server, u8 clientId);
BattleServerClient *BattleServer_GetClientNoCheck(BattleServer *server, u8 clientId);
BOOL BattleServer_IsClientActive(BattleServer *server, u8 clientId);
u8 ClientActions_GetCount(const BattleClientActions *clientActions, u8 clientId);
BattleAction ClientActions_GetAction(const BattleClientActions *clientActions, u8 clientId, u8 index);
void BattleServer_SendNicknameBeacon(BattleServer *server, BattleMon *mon);
void BattleServer_NotifyCapture(BattleServer *server, BattleMon *mon);
void BattleServer_AddPayDayMoney(BattleServer *server, u32 money);
void BattleServer_SetDoublePrizeMoney(BattleServer *server);
void BattleServer_ClearChangeRequests(BattleServer *server);
void RequestChangePokemon(BattleServer *server, u8 pos);
BattleServerFlow *BattleServer_GetFlow(BattleServer *server);

#endif // POKEBW2_BATTLE_SERVER_SERVER_H
