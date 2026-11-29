#ifndef POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_ANIM_H
#define POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_ANIM_H

#include "types.h"
#include "struct_decls.h"

void BattlePartyListAnim_CutButtonScrn(BPlistWork *work, const void *scrn);
void BattlePartyListAnim_CutPageScrn(BPlistWork *work, const void *scrn);
void BattlePartyListAnim_StartButtonAnim(BPlistWork *work, u8 button);
void BattlePartyListAnim_MainButtonAnim(BPlistWork *work);
void BattlePartyListAnim_PutPageButtons(BPlistWork *work, u8 page);
void BattlePartyListAnim_RestorePalette(BPlistWork *work, u8 page);
void BattlePartyListAnim_PutReturnButton(BPlistWork *work);

#endif // POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_ANIM_H
