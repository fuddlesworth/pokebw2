#ifndef POKEBW2_APP_DRESS_UP_FITTING_DRESS_UP_FITTING_ITEM_H
#define POKEBW2_APP_DRESS_UP_FITTING_DRESS_UP_FITTING_ITEM_H

// Overlay 208's dup_fitting_item.c (named after its string): the dressing room's props. Each prop on the screen is a
// node of one of the dressing room's lists, which holds the entry of the prop that it shows and the overlay 209
// drawing of it

#include "types.h"
#include "gfl/heap/heap.h"
#include "musical/musical_item_draw.h"
#include "nitro/fx.h"

// A point of the touch screen
typedef struct {
    s32 x;
    s32 y;
} DressUpFittingPoint;

// A prop that the player owns, as the dressing room keeps it
typedef struct {
    u16 itemId;
    // The materials of the BillboardActor scene that hold its texture, in colors and dimmed
    u32 material;
    u32 dimMaterial;
    // Whether it is on the stage or worn
    BOOL used;
    // Whether the game flags it, which sorts it first
    BOOL isNew;
} DressUpFittingItemEntry;

typedef struct DressUpFittingItemNode DressUpFittingItemNode;

struct DressUpFittingItemNode {
    u32 unk0;
    // The prop that it shows now, and the one that it will show when the drawing is next updated
    DressUpFittingItemEntry *entry;
    DressUpFittingItemEntry *nextEntry;
    MusicalItemDraw *draw;
    // Where it is on the touch screen
    DressUpFittingPoint pos;
    s32 scale;
    // How many frames it still moves for, when it goes back to the shelf
    u16 frames;
    // The position of the Pokémon that it is worn at, or 10 when it is not worn
    s32 equipPosition;
    // Where it was before it moved
    DressUpFittingPoint origin;
    s32 baseScale;
    DressUpFittingItemNode *next;
};

// A list of nodes, with the most that it holds
typedef struct {
    u16 heapId;
    u16 unk2;
    u16 count;
    u16 max;
    DressUpFittingItemNode *head;
    DressUpFittingItemNode *tail;
} DressUpFittingItemList;

// Creates a list that holds at most max nodes
DressUpFittingItemList *DressUpFittingItemList_Create(HeapID heapId, u16 max);
void DressUpFittingItemList_Free(DressUpFittingItemList *list);
// Adds a node after the last one, or before the first one. Nothing happens when the list is full
void DressUpFittingItemList_AddTail(DressUpFittingItemList *list, DressUpFittingItemNode *node);
void DressUpFittingItemList_AddHead(DressUpFittingItemList *list, DressUpFittingItemNode *node);
void DressUpFittingItemList_Remove(DressUpFittingItemList *list, DressUpFittingItemNode *node);
DressUpFittingItemNode *DressUpFittingItemList_GetHead(DressUpFittingItemList *list);
u16 DressUpFittingItemList_GetCount(DressUpFittingItemList *list);
BOOL DressUpFittingItemList_IsFull(DressUpFittingItemList *list);
// Makes a node that shows an entry's prop at a position of the scene
DressUpFittingItemNode *DressUpFittingItemNode_Create(HeapID heapId, MusicalItemDrawSystem *sys,
                                                      DressUpFittingItemEntry *entry, const VecFx32 *pos);
void DressUpFittingItemNode_Delete(DressUpFittingItemNode *node, MusicalItemDrawSystem *sys);
// Shows another entry's prop
void DressUpFittingItemNode_ChangeEntry(DressUpFittingItemNode *node, MusicalItemDrawSystem *sys,
                                        DressUpFittingItemEntry *entry);
DressUpFittingItemNode *DressUpFittingItemNode_GetNext(DressUpFittingItemNode *node);
DressUpFittingItemEntry *DressUpFittingItemNode_GetEntry(DressUpFittingItemNode *node);
void DressUpFittingItemNode_SetNextEntry(DressUpFittingItemNode *node, DressUpFittingItemEntry *entry);
DressUpFittingItemEntry *DressUpFittingItemNode_GetNextEntry(DressUpFittingItemNode *node);
MusicalItemDraw *DressUpFittingItemNode_GetDraw(DressUpFittingItemNode *node);
void DressUpFittingItemNode_SetPosition(DressUpFittingItemNode *node, const DressUpFittingPoint *pos);
DressUpFittingPoint *DressUpFittingItemNode_GetPosition(DressUpFittingItemNode *node);
void DressUpFittingItemNode_SetOrigin(DressUpFittingItemNode *node, const DressUpFittingPoint *origin);
DressUpFittingPoint *DressUpFittingItemNode_GetOrigin(DressUpFittingItemNode *node);
void DressUpFittingItemNode_SetBaseScale(DressUpFittingItemNode *node, s32 baseScale);
s32 DressUpFittingItemNode_GetBaseScale(DressUpFittingItemNode *node);
void DressUpFittingItemNode_SetScale(DressUpFittingItemNode *node, s32 scale);
s32 DressUpFittingItemNode_GetScale(DressUpFittingItemNode *node);
void DressUpFittingItemNode_SetFrames(DressUpFittingItemNode *node, u16 frames);
u16 DressUpFittingItemNode_GetFrames(DressUpFittingItemNode *node);
void DressUpFittingItemNode_SetEquipPosition(DressUpFittingItemNode *node, s32 equipPosition);
s32 DressUpFittingItemNode_GetEquipPosition(DressUpFittingItemNode *node);
// Whether a point of the touch screen is on the node's prop, within 16 pixels of where its center is
BOOL DressUpFittingItemNode_IsAtPoint(DressUpFittingItemNode *node, s32 x, s32 y);
// How far a point is from the node's prop, squared
u32 DressUpFittingItemNode_GetDistanceSq(DressUpFittingItemNode *node, s32 x, s32 y);

#endif // POKEBW2_APP_DRESS_UP_FITTING_DRESS_UP_FITTING_ITEM_H
