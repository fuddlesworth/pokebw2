#ifndef POKEBW2_ENTRALINK_ENTRALINK_INTRUDE_WORK_H
#define POKEBW2_ENTRALINK_ENTRALINK_INTRUDE_WORK_H

// Overlay 12's intrude_work.c (the name is a guess, after Black and White's intrusion functions): what the field asks
// of the communication about other players. Most of it is left as stubs that report no one. getGameOrigin and
// getSeasonFromPlayerData are swan's names

#include "types.h"
#include "struct_decls.h"

// Whether the season may change, which it may not while it is kept in sync with another player
BOOL Intrude_CanBootGameComm(GameSystem *gsys);
void *Intrude_GetCommWork(GameCommSys *commSystem);
// The game the other player plays, this one's
u32 getGameOrigin(GameCommSys *commSystem);
u8 getSeasonFromPlayerData(GameCommSys *commSystem);
u32 Intrude_GetAreaOwnerVersionClass(GameCommSys *commSystem, GameData *gameData);
u32 Intrude_GetVisitProgress(GameCommSys *commSystem);
void Intrude_SetCompleted(GameCommSys *commSystem);
u32 Intrude_GetAlertState(GameCommSys *commSystem);
// For the Xtransceiver's screen in the field (comm_tvt_field.c): the number of the player calling, and whether that
// caller is ready, given the name
u32 Intrude_CountEventPeers(GameCommSys *commSystem);
BOOL Intrude_GetRequesterStatus(GameCommSys *commSystem, StrBuf *name);
u32 Intrude_IsSessionEndPending(GameCommSys *commSystem);
// Called when the field changes zone, by the map change and the field's zone update; a stub
void Intrude_OnZoneChange(GameCommSys *commSystem);

#endif // POKEBW2_ENTRALINK_ENTRALINK_INTRUDE_WORK_H
