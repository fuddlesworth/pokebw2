#ifndef POKEBW2_FIELD_SCRIPT_FACILITY_SCRIPT_FACILITY_SCRIPT_COMMAND_JOIN_AVENUE_SHOP_H
#define POKEBW2_FIELD_SCRIPT_FACILITY_SCRIPT_FACILITY_SCRIPT_COMMAND_JOIN_AVENUE_SHOP_H

#include "types.h"
#include "struct_decls.h"

// The command modes; selection can list records or people.
enum {
    JOIN_AVENUE_SHOP_MODE_BUY = 0,
    JOIN_AVENUE_SHOP_MODE_SELECT = 1,
    JOIN_AVENUE_SHOP_MODE_REORDER = 2,
};

// Selection submodes. ALT selects the other prompt pair for the same list.
enum {
    JOIN_AVENUE_SHOP_SELECT_RECORD = 0,
    JOIN_AVENUE_SHOP_SELECT_RECORD_ALT = 1,
    JOIN_AVENUE_SHOP_SELECT_PERSON = 2,
    JOIN_AVENUE_SHOP_SELECT_PERSON_ALT = 3,
};

// Reordering submodes.
enum {
    JOIN_AVENUE_SHOP_REORDER_RECORDS = 0,
    JOIN_AVENUE_SHOP_REORDER_PEOPLE = 1,
};

// Camera placement: player area, current shop side, or the fixed positive-X preset.
enum {
    JOIN_AVENUE_SHOP_CAMERA_PLAYER_AREA = 0,
    JOIN_AVENUE_SHOP_CAMERA_SHOP_SIDE = 1,
    JOIN_AVENUE_SHOP_CAMERA_FIXED = 2,
};

// Script outputs; RESULT is the entry kind, or whether a reordered list changed.
enum {
    JOIN_AVENUE_SHOP_OUT_RESULT = 0,
    JOIN_AVENUE_SHOP_OUT_ITEM = 1,
    JOIN_AVENUE_SHOP_OUT_COUNT = 2,
    JOIN_AVENUE_SHOP_OUT_ENTRY_ID = 3,
    JOIN_AVENUE_SHOP_OUT_PRICE = 4,
};

// Established goods kinds: ordinary bag items and an item drawn from the raffle table.
enum {
    JOIN_AVENUE_SHOP_GOODS_ITEM = 0,
    JOIN_AVENUE_SHOP_GOODS_RANDOM_ITEM = 11,
};

// The selection was cancelled rather than accepted.
#define JOIN_AVENUE_SHOP_SELECTION_CANCEL 0xff

// Hides the item/model icon.
#define JOIN_AVENUE_SHOP_ICON_NONE 0xffff

// The script command of the Join Avenue's shops, overlay 60
BOOL ScriptCommand_JoinAvenueShop_Open(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_FACILITY_SCRIPT_FACILITY_SCRIPT_COMMAND_JOIN_AVENUE_SHOP_H
