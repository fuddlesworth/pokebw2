#ifndef POKEBW2_BATTLE_SELECT_SELECT_BAG_BMP_H
#define POKEBW2_BATTLE_SELECT_SELECT_BAG_BMP_H

#include "types.h"
#include "struct_decls.h"

// The two template messages for each slot
enum {
    BATTLE_BAG_SLOT_MESSAGE_NAME,
    BATTLE_BAG_SLOT_MESSAGE_COUNT,
};

#define BATTLE_BAG_WINDOW_LIST_END 0xff

void BattleBagBmp_Init(BattleBagWork *work);
void BattleBagBmp_Exit(BattleBagWork *work);
void BattleBagBmp_DrawPage(BattleBagWork *work, u8 page);
void BattleBagBmp_DrawSlots(BattleBagWork *work);
void BattleBagBmp_PrintPageNumber(BattleBagWork *work);
void BattleBagBmp_OpenMessage(BattleBagWork *work);
void BattleBagBmp_FlushWindows(BattleBagWork *work);
void BattleBagBmp_TransferPage(BattleBagWork *work);

#endif // POKEBW2_BATTLE_SELECT_SELECT_BAG_BMP_H
