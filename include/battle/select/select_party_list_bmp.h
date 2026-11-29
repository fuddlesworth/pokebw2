#ifndef POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_BMP_H
#define POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_BMP_H

#include "types.h"
#include "struct_decls.h"

void BattlePartyListBmp_Init(BattlePartyListWork *work);
void BattlePartyListBmp_CreatePageWindows(BattlePartyListWork *work, u8 page);
void BattlePartyListBmp_FreePageWindows(BattlePartyListWork *work);
void BattlePartyListBmp_Exit(BattlePartyListWork *work);
void BattlePartyListBmp_DrawPage(BattlePartyListWork *work, u8 page);
void BattlePartyListBmp_PrintChoosePokemonPrompt(BattlePartyListWork *work);
void BattlePartyListBmp_PrintChooseSwitchPositionPrompt(BattlePartyListWork *work);
void BattlePartyListBmp_PrintMessage(BattlePartyListWork *work);
void BattlePartyListBmp_OpenMessage(BattlePartyListWork *work);
void BattlePartyListBmp_SetEmbargoMessage(BattlePartyListWork *work);
void BattlePartyListBmp_FlushWindows(BattlePartyListWork *work);
void BattlePartyListBmp_TransferPage(BattlePartyListWork *work);
void BattlePartyListBmp_DrawInfoFrame(BattlePartyListWork *work);

#endif // POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_BMP_H
