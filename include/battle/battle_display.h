#ifndef POKEBW2_BATTLE_BATTLE_DISPLAY_H
#define POKEBW2_BATTLE_BATTLE_DISPLAY_H

#include "types.h"
#include "struct_decls.h"

void ServerDisplay_AbilityPopupAdd(BattleServerFlow *handler, BattleMon *mon);
void ServerDisplay_AbilityPopupRemove(BattleServerFlow *handler, BattleMon *mon);
void scPut_SetContFlag(BattleServerFlow *handler, BattleMon *mon, u32 flag);
void scPut_ResetContFlag(BattleServerFlow *handler, BattleMon *mon, u32 flag);
void ServerDisplay_SetTurnFlag(BattleServerFlow *handler, BattleMon *mon, u32 flag);
void ServerDisplay_UseHeldItem(BattleServerFlow *handler, BattleMon *mon);
void ServerDisplay_RecoverPP(BattleServerFlow *handler, BattleMon *mon, u8 slot, u8 amount, BOOL original);
void ServerDisplay_SimpleHP(BattleServerFlow *handler, BattleMon *mon, s32 amount, BOOL show);
void ServerDisplay_StandardMessage(BattleServerFlow *handler, u16 message, u32 count, const u32 *args);
void ServerDisplay_SetMessage(BattleServerFlow *handler, u16 message, u32 count, const u32 *args);
void ServerDisplay_StandardMessageEx(BattleServerFlow *handler, u16 message, u16 soundEffect, u32 count,
                                     const u32 *args);
void ServerDisplay_SetMessageEx(BattleServerFlow *handler, u16 message, u16 soundEffect, u32 count, const u32 *args);

#endif // POKEBW2_BATTLE_BATTLE_DISPLAY_H
