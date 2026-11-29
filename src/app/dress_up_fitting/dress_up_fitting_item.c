// The ROM names this file dup_fitting_item.c.
#include "types.h"
#include "app/dress_up_fitting/dress_up_fitting_item.h"
#include "gfl/heap/heap.h"
#include "musical/musical_item_draw.h"
#include "nitro/fx.h"

// Overlay 208's dup_fitting_item.c, named after its string: the lists and nodes of the props in the dressing room.
// Its function names are guessed from what the dressing room does with them

DressUpFittingItemList *DressUpFittingItemList_Create(HeapID heapId, u16 max) {
    DressUpFittingItemList *list =
        GFL_HeapAllocate(heapId, sizeof(DressUpFittingItemList), FALSE, "dup_fitting_item.c", 76);

    list->heapId = heapId;
    list->count = 0;
    list->max = max;
    list->head = NULL;
    list->tail = NULL;
    return list;
}

void DressUpFittingItemList_Free(DressUpFittingItemList *list) {
    GFL_HeapFree(list);
}

void DressUpFittingItemList_AddTail(DressUpFittingItemList *list, DressUpFittingItemNode *node) {
    if (list->count < list->max) {
        if (list->head == NULL) {
            list->head = node;
        } else {
            list->tail->next = node;
        }
        list->tail = node;
        node->next = NULL;
        list->count++;
    }
}

void DressUpFittingItemList_AddHead(DressUpFittingItemList *list, DressUpFittingItemNode *node) {
    if (list->count < list->max) {
        if (list->head == NULL) {
            list->head = node;
            list->tail = node;
            node->next = NULL;
        } else {
            node->next = list->head;
            list->head = node;
        }
        list->count++;
    }
}

void DressUpFittingItemList_Remove(DressUpFittingItemList *list, DressUpFittingItemNode *node) {
    DressUpFittingItemNode *prev = NULL;
    DressUpFittingItemNode *cur = list->head;

    while (cur != node && cur != NULL) {
        prev = cur;
        cur = cur->next;
    }
    if (cur != NULL) {
        if (prev != NULL) {
            prev->next = cur->next;
        } else {
            list->head = cur->next;
        }
        if (list->tail == node) {
            list->tail = prev;
        }
        cur->next = NULL;
        list->count--;
    }
}

DressUpFittingItemNode *DressUpFittingItemList_GetHead(DressUpFittingItemList *list) {
    return list->head;
}

u16 DressUpFittingItemList_GetCount(DressUpFittingItemList *list) {
    return list->count;
}

BOOL DressUpFittingItemList_IsFull(DressUpFittingItemList *list) {
    if (list->count == list->max) {
        return TRUE;
    }
    return FALSE;
}

DressUpFittingItemNode *DressUpFittingItemNode_Create(HeapID heapId, MusicalItemDrawSystem *sys,
                                                      DressUpFittingItemEntry *entry, const VecFx32 *pos) {
    DressUpFittingItemNode *node =
        GFL_HeapAllocate(heapId, sizeof(DressUpFittingItemNode), FALSE, "dup_fitting_item.c", 204);

    node->next = NULL;
    node->entry = entry;
    node->draw = MusicalItemDraw_AddItemWithMaterial(sys, entry->itemId, entry->material, pos);
    node->frames = 0;
    node->equipPosition = 10;
    return node;
}

void DressUpFittingItemNode_Delete(DressUpFittingItemNode *node, MusicalItemDrawSystem *sys) {
    MusicalItemDraw_DelItem(sys, node->draw);
    GFL_HeapFree(node);
}

void DressUpFittingItemNode_ChangeEntry(DressUpFittingItemNode *node, MusicalItemDrawSystem *sys,
                                        DressUpFittingItemEntry *entry) {
    node->entry = entry;
    MusicalItemDraw_ChangeItem(sys, node->draw, entry->itemId, entry->material);
}

DressUpFittingItemNode *DressUpFittingItemNode_GetNext(DressUpFittingItemNode *node) {
    return node->next;
}

DressUpFittingItemEntry *DressUpFittingItemNode_GetEntry(DressUpFittingItemNode *node) {
    return node->entry;
}

void DressUpFittingItemNode_SetNextEntry(DressUpFittingItemNode *node, DressUpFittingItemEntry *entry) {
    node->nextEntry = entry;
}

DressUpFittingItemEntry *DressUpFittingItemNode_GetNextEntry(DressUpFittingItemNode *node) {
    return node->nextEntry;
}

MusicalItemDraw *DressUpFittingItemNode_GetDraw(DressUpFittingItemNode *node) {
    return node->draw;
}

void DressUpFittingItemNode_SetPosition(DressUpFittingItemNode *node, const DressUpFittingPoint *pos) {
    node->pos = *pos;
}

DressUpFittingPoint *DressUpFittingItemNode_GetPosition(DressUpFittingItemNode *node) {
    return &node->pos;
}

void DressUpFittingItemNode_SetOrigin(DressUpFittingItemNode *node, const DressUpFittingPoint *origin) {
    node->origin = *origin;
}

DressUpFittingPoint *DressUpFittingItemNode_GetOrigin(DressUpFittingItemNode *node) {
    return &node->origin;
}

void DressUpFittingItemNode_SetBaseScale(DressUpFittingItemNode *node, s32 baseScale) {
    node->baseScale = baseScale;
}

s32 DressUpFittingItemNode_GetBaseScale(DressUpFittingItemNode *node) {
    return node->baseScale;
}

void DressUpFittingItemNode_SetScale(DressUpFittingItemNode *node, s32 scale) {
    node->scale = scale;
}

s32 DressUpFittingItemNode_GetScale(DressUpFittingItemNode *node) {
    return node->scale;
}

void DressUpFittingItemNode_SetFrames(DressUpFittingItemNode *node, u16 frames) {
    node->frames = frames;
}

u16 DressUpFittingItemNode_GetFrames(DressUpFittingItemNode *node) {
    return node->frames;
}

void DressUpFittingItemNode_SetEquipPosition(DressUpFittingItemNode *node, s32 equipPosition) {
    node->equipPosition = equipPosition;
}

s32 DressUpFittingItemNode_GetEquipPosition(DressUpFittingItemNode *node) {
    return node->equipPosition;
}

BOOL DressUpFittingItemNode_IsAtPoint(DressUpFittingItemNode *node, s32 x, s32 y) {
    s32 offset[2];
    u16 rotation;
    s16 dx;
    s16 dy;
    s32 py;

    MusicalItemDraw_GetItemOffset(node->draw, offset);
    if (MusicalItemDraw_GetUseOffset(NULL, node->draw) == TRUE) {
        fx16 sin;
        fx16 cos;
        s32 offX;
        s32 offY;

        MusicalItemDraw_GetRotation(NULL, node->draw, &rotation);
        sin = FX_SinIdx(rotation);
        cos = FX_CosIdx(rotation);
        offX = FX_FX32_TO_F32(offset[0] * cos - offset[1] * sin);
        offY = FX_FX32_TO_F32(offset[0] * sin + offset[1] * cos);
        dx = node->pos.x - offX - x;
        py = node->pos.y - offY;
    } else {
        dx = node->pos.x - x;
        py = node->pos.y;
    }
    dy = py - y;
    if (dx < 16 && dx > -16 && dy < 16 && dy > -16) {
        return TRUE;
    }
    return FALSE;
}

u32 DressUpFittingItemNode_GetDistanceSq(DressUpFittingItemNode *node, s32 x, s32 y) {
    s32 offset[2];
    u16 rotation;
    s16 dx;
    s16 dy;
    s32 py;

    MusicalItemDraw_GetItemOffset(node->draw, offset);
    if (MusicalItemDraw_GetUseOffset(NULL, node->draw) == TRUE) {
        fx16 sin;
        fx16 cos;
        s32 offX;
        s32 offY;

        MusicalItemDraw_GetRotation(NULL, node->draw, &rotation);
        sin = FX_SinIdx(rotation);
        cos = FX_CosIdx(rotation);
        offX = FX_FX32_TO_F32(offset[0] * cos - offset[1] * sin);
        offY = FX_FX32_TO_F32(offset[0] * sin + offset[1] * cos);
        dx = node->pos.x - offX - x;
        py = node->pos.y - offY;
    } else {
        dx = node->pos.x - x;
        py = node->pos.y;
    }
    dy = py - y;
    return dx * dx + dy * dy;
}
