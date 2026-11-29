#ifndef POKEBW2_COMMUNICATION_UNION_UNION_COLOSSEUM_TOOL_H
#define POKEBW2_COMMUNICATION_UNION_UNION_COLOSSEUM_TOOL_H

#include "types.h"
#include "communication/union/union_comm.h"
#include "struct_decls.h"

// colosseum_tool.c, overlay 34 (the name is a guess, the ROM has no string of it): the colosseum's checks of who is
// here and ready, and the spots that its players stand on

// Whether all the players are here, and whether the cards of all of them are in
BOOL UnionEffect_AllColosseumMembersHere(UnionColosseum *colosseum);
BOOL UnionEffect_AllColosseumCardsIn(UnionColosseum *colosseum);
BOOL UnionEffect_AreColosseumPositionsReceived(UnionColosseum *colosseum);
void UnionEffect_ClearColosseumPositionsReceived(UnionColosseum *colosseum);
BOOL UnionEffect_GetEntrySpot(Field *field, u32 playerCount, u32 *index);
BOOL UnionEffect_AreAllColosseumMembersLeaving(UnionColosseum *colosseum);
BOOL UnionEffect_IsAnyColosseumMemberLeaving(UnionColosseum *colosseum);
BOOL UnionEffect_IsOnSeatSpot(Field *field);
void UnionEffect_UpdateColosseumCommPlayers(UnionColosseum *colosseum);

#endif // POKEBW2_COMMUNICATION_UNION_UNION_COLOSSEUM_TOOL_H
