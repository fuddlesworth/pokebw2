#ifndef POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_BMP_H
#define POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_BMP_H

#include "types.h"
#include "struct_decls.h"

void BattlePartyListBmp_Init(BPlistWork *work);
void BattlePartyListBmp_CreatePageWindows(BPlistWork *work, u8 page);
void BattlePartyListBmp_FreePageWindows(BPlistWork *work);
void BattlePartyListBmp_Exit(BPlistWork *work);
void BattlePartyListBmp_DrawPage(BPlistWork *work, u8 page);
void BattlePartyListBmp_PrintChoosePokemonPrompt(BPlistWork *work);
void BattlePartyListBmp_PrintChooseSwitchPositionPrompt(BPlistWork *work);
void BattlePartyListBmp_PrintMessage(BPlistWork *work);
void BattlePartyListBmp_OpenMessage(BPlistWork *work);
void BattlePartyListBmp_SetEmbargoMessage(BPlistWork *work);
void BattlePartyListBmp_FlushWindows(BPlistWork *work);
void BattlePartyListBmp_TransferPage(BPlistWork *work);
void BattlePartyListBmp_DrawInfoFrame(BPlistWork *work);

#endif // POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_BMP_H
