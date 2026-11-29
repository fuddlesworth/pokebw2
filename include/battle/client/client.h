#ifndef POKEBW2_BATTLE_CLIENT_CLIENT_H
#define POKEBW2_BATTLE_CLIENT_CLIENT_H

// Overlay 167's battle clients, each the player or an opponent

#include "types.h"
#include "battle/battle_record.h"
#include "battle/server/server_calculation.h"
#include "gfl/heap/heap.h"
#include "nitro/math.h"
#include "struct_decls.h"

void BattleClient_SetForceQuit(BattleClient *client);
void *BattleClient_GetRecordData(BattleClient *client, u32 *size);
void BattleClient_SetViewCore(BattleClient *client, BattleViewCore *viewCore);
void BattleClient_StartChapterSkip(BattleClient *client, u32 chapter);
void BattleClient_EndChapterSkip(BattleClient *client);
u32 BattleClient_GetFirstActionMove(BattleClient *client);
void BattleClient_AddShooterEnergy(BattleClient *client, u8 value);
BOOL BattleClient_IsGameTimeUp(BattleClient *client);
BOOL BattleClient_IsRecordPlayCanceled(BattleClient *client);

BattleClient *BattleClient_Create(BattleMainModule *mainModule, BattlePokemonCon *pokemonCon, u8 commMode,
                                  NetHandle *netHandle, u16 clientId, u16 numberCoverPosition, u8 isAI,
                                  u32 commCompetitor, BOOL recordPlay, MATHRandContext32 *rand, HeapID heapId);
void BattleClient_Delete(BattleClient *client);
void BattleClient_SetRecordPlayData(BattleClient *client, BattleRecordReader *reader);
void BattleClient_SetCommandCheckServer(BattleClient *client, BattleServer *server);
BattleAdapter *BattleClient_GetAdapter(BattleClient *client);
BOOL BattleClient_Main(BattleClient *client);
void BattleClient_GetClientIDList(BattleClient *client, BattleClientIDList *list);

BOOL BattleClient_IsRecordPlay(BattleClient *client);
u16 BattleClient_GetRecordMaxChapter(BattleClient *client);
BOOL BattleClient_IsChapterSkipping(BattleClient *client);
u8 BattleClient_GetClientId(BattleClient *client);
BattleParty *BattleClient_GetParty(BattleClient *client);
u8 BattleClient_GetShooterEnergy(BattleClient *client);

u8 BattleClient_GetWeather(BattleClient *client);
u16 BattleClient_GetAudienceSize(BattleClient *client);
u32 BattleClient_GetAudienceMask(BattleClient *client);

#endif // POKEBW2_BATTLE_CLIENT_CLIENT_H
