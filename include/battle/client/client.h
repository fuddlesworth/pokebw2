#ifndef POKEBW2_BATTLE_CLIENT_CLIENT_H
#define POKEBW2_BATTLE_CLIENT_CLIENT_H

// Overlay 167's battle clients, each the player or an opponent

#include "types.h"
#include "battle/battle_record.h"
#include "battle/server/server_calculation.h"
#include "gfl/heap/heap.h"
#include "nitro/math.h"
#include "struct_decls.h"

void BattleClient_SetForceQuit(BtlClient *client);
void *BattleClient_GetRecordData(BtlClient *client, u32 *size);
void BattleClient_SetViewCore(BtlClient *client, BtlvCore *viewCore);
void BattleClient_StartChapterSkip(BtlClient *client, u32 chapter);
void BattleClient_EndChapterSkip(BtlClient *client);
u32 BattleClient_GetFirstActionMove(BtlClient *client);
void BattleClient_AddShooterEnergy(BtlClient *client, u8 value);
BOOL BattleClient_IsGameTimeUp(BtlClient *client);
BOOL BattleClient_IsRecordPlayCanceled(BtlClient *client);

BtlClient *BattleClient_Create(BtlMainModule *mainModule, BtlPokeCon *pokemonCon, u8 commMode, NetHandle *netHandle,
                               u16 clientId, u16 numberCoverPosition, u8 isAI, u32 commCompetitor, BOOL recordPlay,
                               MATHRandContext32 *rand, HeapID heapId);
void BattleClient_Delete(BtlClient *client);
void BattleClient_SetRecordPlayData(BtlClient *client, BattleRecordReader *reader);
void BattleClient_SetCommandCheckServer(BtlClient *client, BtlServer *server);
BtlAdapter *BattleClient_GetAdapter(BtlClient *client);
BOOL BattleClient_Main(BtlClient *client);
void BattleClient_GetClientIDList(BtlClient *client, BattleClientIDList *list);

BOOL BattleClient_IsRecordPlay(BtlClient *client);
u16 BattleClient_GetRecordMaxChapter(BtlClient *client);
BOOL BattleClient_IsChapterSkipping(BtlClient *client);
u8 BattleClient_GetClientId(BtlClient *client);
BattleParty *BattleClient_GetParty(BtlClient *client);
u8 BattleClient_GetShooterEnergy(BtlClient *client);

u8 BattleClient_GetWeather(BtlClient *client);
u16 BattleClient_GetAudienceSize(BtlClient *client);
u32 BattleClient_GetAudienceMask(BtlClient *client);

#endif // POKEBW2_BATTLE_CLIENT_CLIENT_H
