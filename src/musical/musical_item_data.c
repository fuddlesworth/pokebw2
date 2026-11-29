// The ROM names this file mus_item_data.c.
#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/heap/heap.h"
#include "musical/musical_item_data.h"
#include "musical/musical_pokemon_draw.h"

// Overlay 210's mus_item_data.c, named after its string: the table of the musical's props

// The file of ARCID_MUSICAL_ITEM that holds the table, after the props' textures
#define MUSICAL_ITEM_DATA_FILE 101

MusItemData *MusicalItemData_Init(HeapID heapId) {
    MusItemData *items = GFL_HeapAllocate(heapId, sizeof(MusItemData), FALSE, "mus_item_data.c", 71);

    items->data = GFL_ArcSysReadHeapNewLZ(ARCID_MUSICAL_ITEM, MUSICAL_ITEM_DATA_FILE, FALSE, heapId);
    items->items = items->data;
    return items;
}

void MusicalItemData_Free(MusItemData *items) {
    GFL_HeapFree(items->data);
    GFL_HeapFree(items);
}

MusicalItemData *MusItemData_GetItem(MusItemData *items, u16 itemId) {
    return &items->items[itemId];
}

void MusicalItemData_GetOffset(MusicalItemData *item, s32 *offset) {
    offset[0] = item->offsetX;
    offset[1] = item->offsetY;
}

u32 MusItemData_GetTexSize(MusicalItemData *item) {
    return item->texSize;
}

BOOL MusicalItemData_CanEquipAtPosition(MusicalItemData *item, s32 pos) {
    switch (pos) {
    case MUSICAL_POKEMON_DRAW_EQUIP_EAR:
    case MUSICAL_POKEMON_DRAW_EQUIP_EAR_2:
        if (item->flags & MUSICAL_ITEM_FLAG_EQUIP_EAR) {
            return TRUE;
        }
        break;
    case MUSICAL_POKEMON_DRAW_EQUIP_HEAD:
        if (item->flags & MUSICAL_ITEM_FLAG_EQUIP_HEAD) {
            return TRUE;
        }
        break;
    case MUSICAL_POKEMON_DRAW_EQUIP_FACE:
        if (item->flags & MUSICAL_ITEM_FLAG_EQUIP_FACE) {
            return TRUE;
        }
        break;
    case MUSICAL_POKEMON_DRAW_EQUIP_FACE_2:
        if (item->flags & MUSICAL_ITEM_FLAG_EQUIP_FACE_2) {
            return TRUE;
        }
        break;
    case MUSICAL_POKEMON_DRAW_EQUIP_BODY:
        if (item->flags & MUSICAL_ITEM_FLAG_EQUIP_BODY) {
            return TRUE;
        }
        break;
    case MUSICAL_POKEMON_DRAW_EQUIP_WAIST:
        if (item->flags & MUSICAL_ITEM_FLAG_EQUIP_WAIST) {
            return TRUE;
        }
        break;
    case MUSICAL_POKEMON_DRAW_EQUIP_HAND_R:
    case MUSICAL_POKEMON_DRAW_EQUIP_HAND_L:
        if (item->flags & MUSICAL_ITEM_FLAG_EQUIP_ARM) {
            return TRUE;
        }
        break;
    case MUSICAL_POKEMON_DRAW_EQUIP_MAX:
        return FALSE;
    }
    return FALSE;
}

BOOL MusicalItemData_CanEquipInGroup(MusicalItemData *item, s32 group) {
    switch (group) {
    case DUP_FITTING_CATEGORY_EAR:
    case DUP_FITTING_CATEGORY_EAR_2:
        if (item->flags & MUSICAL_ITEM_FLAG_EQUIP_EAR) {
            return TRUE;
        }
        break;
    case DUP_FITTING_CATEGORY_HEAD:
        if (item->flags & MUSICAL_ITEM_FLAG_EQUIP_HEAD) {
            return TRUE;
        }
        break;
    case DUP_FITTING_CATEGORY_FACE:
        if (item->flags & (MUSICAL_ITEM_FLAG_EQUIP_FACE | MUSICAL_ITEM_FLAG_EQUIP_FACE_2)) {
            return TRUE;
        }
        break;
    case DUP_FITTING_CATEGORY_BODY:
        if (item->flags & MUSICAL_ITEM_FLAG_EQUIP_BODY) {
            return TRUE;
        }
        break;
    case DUP_FITTING_CATEGORY_WAIST:
        if (item->flags & MUSICAL_ITEM_FLAG_EQUIP_WAIST) {
            return TRUE;
        }
        break;
    case DUP_FITTING_CATEGORY_ARM:
    case DUP_FITTING_CATEGORY_ARM_2:
        if (item->flags & MUSICAL_ITEM_FLAG_EQUIP_ARM) {
            return TRUE;
        }
        break;
    case DUP_FITTING_CATEGORY_ORIGINAL:
        return FALSE;
    }
    return FALSE;
}

BOOL MusicalItemData_IsCategoryOfGroup(MusicalItemData *item, s32 group) {
    switch (group) {
    case DUP_FITTING_CATEGORY_EAR:
    case DUP_FITTING_CATEGORY_EAR_2:
        if (item->category == MUSICAL_ITEM_CATEGORY_EAR) {
            return TRUE;
        }
        break;
    case DUP_FITTING_CATEGORY_HEAD:
        if (item->category == MUSICAL_ITEM_CATEGORY_HEAD) {
            return TRUE;
        }
        break;
    case DUP_FITTING_CATEGORY_FACE:
        if (item->category == MUSICAL_ITEM_CATEGORY_FACE || item->category == MUSICAL_ITEM_CATEGORY_FACE_2) {
            return TRUE;
        }
        break;
    case DUP_FITTING_CATEGORY_BODY:
        if (item->category == MUSICAL_ITEM_CATEGORY_BODY) {
            return TRUE;
        }
        break;
    case DUP_FITTING_CATEGORY_WAIST:
        if (item->category == MUSICAL_ITEM_CATEGORY_WAIST) {
            return TRUE;
        }
        break;
    case DUP_FITTING_CATEGORY_ARM:
    case DUP_FITTING_CATEGORY_ARM_2:
        if (item->category == MUSICAL_ITEM_CATEGORY_ARM) {
            return TRUE;
        }
        break;
    case DUP_FITTING_CATEGORY_ORIGINAL:
        return FALSE;
    }
    return FALSE;
}

BOOL MusicalItemData_UsesLowerDrawDepth(MusicalItemData *item) {
    if (item->flags & MUSICAL_ITEM_FLAG_LOWER_DRAW_DEPTH) {
        return TRUE;
    }
    return FALSE;
}

BOOL MusicalItemData_UsesMarkerFlip(MusicalItemData *item) {
    if (item->flags & MUSICAL_ITEM_FLAG_MARKER_FLIP) {
        return TRUE;
    }
    return FALSE;
}

s32 MusItemData_GetPosGroup(s32 pos) {
    switch (pos) {
    case MUSICAL_POKEMON_DRAW_EQUIP_EAR:
        return DUP_FITTING_CATEGORY_EAR;
    case MUSICAL_POKEMON_DRAW_EQUIP_EAR_2:
        return DUP_FITTING_CATEGORY_EAR_2;
    case MUSICAL_POKEMON_DRAW_EQUIP_HEAD:
        return DUP_FITTING_CATEGORY_HEAD;
    case MUSICAL_POKEMON_DRAW_EQUIP_FACE:
    case MUSICAL_POKEMON_DRAW_EQUIP_FACE_2:
        return DUP_FITTING_CATEGORY_FACE;
    case MUSICAL_POKEMON_DRAW_EQUIP_BODY:
        return DUP_FITTING_CATEGORY_BODY;
    case MUSICAL_POKEMON_DRAW_EQUIP_WAIST:
        return DUP_FITTING_CATEGORY_WAIST;
    case MUSICAL_POKEMON_DRAW_EQUIP_HAND_R:
        return DUP_FITTING_CATEGORY_ARM;
    case MUSICAL_POKEMON_DRAW_EQUIP_HAND_L:
        return DUP_FITTING_CATEGORY_ARM_2;
    case MUSICAL_POKEMON_DRAW_EQUIP_MAX:
        return DUP_FITTING_CATEGORY_ORIGINAL;
    }
    return 9;
}

u32 MusicalItemData_GetKind(MusItemData *items, u16 itemId) {
    return MusItemData_GetItem(items, itemId)->kind;
}

u8 MusicalItemData_GetEffect(MusItemData *items, u16 itemId) {
    return MusItemData_GetItem(items, itemId)->effect;
}

u8 MusItemData_GetCategory(MusItemData *items, u16 itemId) {
    return MusItemData_GetItem(items, itemId)->category;
}
