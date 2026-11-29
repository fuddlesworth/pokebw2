#ifndef POKEBW2_BATTLE_HANDLER_HANDLER_COMMON_H
#define POKEBW2_BATTLE_HANDLER_HANDLER_COMMON_H

// Overlay 167's handler_common.c, named descriptively: the helpers that the ability, item and move event handlers
// share. Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0) where it has them

#include "types.h"
#include "struct_decls.h"

BOOL IsEventTargetMon(u32 monId);
BOOL IsMonLastInTurnOrder(BattleServerFlow *flow, u8 monId);
BOOL GiratinaArceusGenesectItemCheck(u16 species, u16 item);
BOOL IsItemUnremovable(BattleServerFlow *flow, u8 monId);
BOOL IsWildOpponent(BattleServerFlow *flow, u8 monId);
BOOL IsItemSwapBlocked(BattleServerFlow *flow, u8 monId, u8 otherId);
void CommonMagicCoatCheckMoveEffect(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
void CommonMagicCoatWait(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
void CommonMoveProtectedMessage(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
void MultiplyBasePower(u32 factor);
void CommonRunCalculationSkip(BattleEventItem *item, BattleServerFlow *flow, u8 monId, s32 *work);
BOOL CommonCheckRunMessage(BattleEventItem *item, BattleServerFlow *flow, u8 monId);

#endif // POKEBW2_BATTLE_HANDLER_HANDLER_COMMON_H
