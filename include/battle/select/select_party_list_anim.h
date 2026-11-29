#ifndef POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_ANIM_H
#define POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_ANIM_H

#include "types.h"
#include "struct_decls.h"

void BattlePartyListAnim_CutButtonScrn(BattlePartyListWork *work, const void *scrn);
void BattlePartyListAnim_CutPageScrn(BattlePartyListWork *work, const void *scrn);
void BattlePartyListAnim_StartButtonAnim(BattlePartyListWork *work, u8 button);
void BattlePartyListAnim_MainButtonAnim(BattlePartyListWork *work);
void BattlePartyListAnim_PutPageButtons(BattlePartyListWork *work, u8 page);
void BattlePartyListAnim_RestorePalette(BattlePartyListWork *work, u8 page);
void BattlePartyListAnim_PutReturnButton(BattlePartyListWork *work);

#endif // POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_ANIM_H
