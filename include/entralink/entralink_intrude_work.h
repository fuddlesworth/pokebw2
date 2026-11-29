#ifndef POKEBW2_ENTRALINK_ENTRALINK_INTRUDE_WORK_H
#define POKEBW2_ENTRALINK_ENTRALINK_INTRUDE_WORK_H

// Overlay 12's intrude_work.c (the name is a guess, after Black and White's intrusion functions): what the field asks
// of the communication about other players. Most of it is left as stubs that report no one. getGameOrigin and
// getSeasonFromPlayerData are swan's names

#include "types.h"
#include "struct_decls.h"

// Whether the season may change, which it may not while it is kept in sync with another player
BOOL Intrude_CanBootGameComm(GameSystem *gsys);
void *Intrude_GetCommWork(GameCommSystem *commSystem);
// The game the other player plays, this one's
u32 getGameOrigin(GameCommSystem *commSystem);
u8 getSeasonFromPlayerData(GameCommSystem *commSystem);
u32 Intrude_GetAreaOwnerVersionClass(GameCommSystem *commSystem, GameData *gameData);
u32 Intrude_GetVisitProgress(GameCommSystem *commSystem);
void Intrude_SetCompleted(GameCommSystem *commSystem);
u32 Intrude_GetAlertState(GameCommSystem *commSystem);
// For the Xtransceiver's screen in the field (comm_tvt_field.c): the number of the player calling, and whether that
// caller is ready, given the name
u32 Intrude_CountEventPeers(GameCommSystem *commSystem);
BOOL Intrude_GetRequesterStatus(GameCommSystem *commSystem, StringBuf *name);
u32 Intrude_IsSessionEndPending(GameCommSystem *commSystem);
// Called when the field changes zone, by the map change and the field's zone update; a stub
void Intrude_OnZoneChange(GameCommSystem *commSystem);

#endif // POKEBW2_ENTRALINK_ENTRALINK_INTRUDE_WORK_H
