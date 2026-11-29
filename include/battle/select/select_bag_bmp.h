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

void BattleBagBmp_Init(BBagWork *work);
void BattleBagBmp_Exit(BBagWork *work);
void BattleBagBmp_DrawPage(BBagWork *work, u8 page);
void BattleBagBmp_DrawSlots(BBagWork *work);
void BattleBagBmp_PrintPageNumber(BBagWork *work);
void BattleBagBmp_OpenMessage(BBagWork *work);
void BattleBagBmp_FlushWindows(BBagWork *work);
void BattleBagBmp_TransferPage(BBagWork *work);

#endif // POKEBW2_BATTLE_SELECT_SELECT_BAG_BMP_H
