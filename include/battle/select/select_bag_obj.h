#ifndef POKEBW2_BATTLE_SELECT_SELECT_BAG_OBJ_H
#define POKEBW2_BATTLE_SELECT_SELECT_BAG_OBJ_H

#include "types.h"
#include "struct_decls.h"

// The battle bag's OBJ resources and cell actors (b_bag_obj.c, our name)

// Character/palette resource slots, and cell/animation resource slots
// 1 to 5 are BATTLE_BAG_RESOURCE_ITEM + 1 to 5
enum {
    BATTLE_BAG_RESOURCE_ITEM = 0,
    BATTLE_BAG_RESOURCE_SHOWN_ITEM = 6,
    BATTLE_BAG_RESOURCE_GAUGE = 7,
    BATTLE_BAG_RESOURCE_CURSOR = 8,
};

enum {
    BATTLE_BAG_CELL_RESOURCE_ITEM = 0,
    BATTLE_BAG_CELL_RESOURCE_GAUGE = 1,
    BATTLE_BAG_CELL_RESOURCE_CURSOR = 2,
};

// Two energy units fit in each gauge pip; cost-number sequences use the number itself
enum {
    BATTLE_BAG_GAUGE_ANIM_EMPTY = 15,
    BATTLE_BAG_GAUGE_ANIM_UNSPENT_ONE = 16,
    BATTLE_BAG_GAUGE_ANIM_UNSPENT_TWO = 17,
    BATTLE_BAG_GAUGE_ANIM_UNSPENT_ONE_SPENT_ONE = 18,
    BATTLE_BAG_GAUGE_ANIM_SPENT_ONE = 19,
    BATTLE_BAG_GAUGE_ANIM_SPENT_TWO = 20,
};

void BattleBagObj_Init(BattleBagWork *work);
void BattleBagObj_Exit(BattleBagWork *work);
void BattleBagObj_SetPage(BattleBagWork *work, u8 page);

#endif // POKEBW2_BATTLE_SELECT_SELECT_BAG_OBJ_H
