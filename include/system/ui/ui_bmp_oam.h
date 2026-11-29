#ifndef POKEBW2_SYSTEM_UI_UI_BMP_OAM_H
#define POKEBW2_SYSTEM_UI_UI_BMP_OAM_H

#include "types.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// Bitmaps shown as OAM sprites (bmp_oam.c): a bitmap is cut into 32x16 cell actors whose characters are uploaded from
// it. Our names; swan has none for this file

typedef struct {
    GFLBitmap *bitmap;
    s16 x;
    s16 y;
    u32 palette;
    u32 paletteOffset;
    u8 priority;
    u8 bgPriority;
    u16 surface;
    // CELL_ACTOR_VRAM_MAIN or CELL_ACTOR_VRAM_SUB
    u32 vramType;
} BmpOamActorSetup;

BmpOamSystem *BmpOam_Init(HeapID heapId, CellActorUnit *unit);
void BmpOam_Exit(BmpOamSystem *sys);
BmpOamActor *BmpOam_ActorAdd(BmpOamSystem *sys, const BmpOamActorSetup *setup);
void BmpOam_ActorDel(BmpOamActor *actor);
void BmpOam_ActorSetDrawEnable(BmpOamActor *actor, BOOL enable);
BOOL BmpOam_ActorGetDrawEnable(BmpOamActor *actor);
// Uploads the bitmap's pixels to the actors' characters
void BmpOam_ActorBmpTrans(BmpOamActor *actor);
void BmpOam_ActorGetPosition(BmpOamActor *actor, s16 *x, s16 *y);
void BmpOam_ActorSetPosition(BmpOamActor *actor, s16 x, s16 y);
// GX_OAM_MODE_*
void BmpOam_ActorSetObjMode(BmpOamActor *actor, u32 mode);
void BmpOam_ActorSetPriority(BmpOamActor *actor, u8 priority);
void BmpOam_ActorSetBgPriority(BmpOamActor *actor, u32 bgPriority);
void BmpOam_ActorSetPaletteOffset(BmpOamActor *actor, u32 offset);

#endif // POKEBW2_SYSTEM_UI_UI_BMP_OAM_H
