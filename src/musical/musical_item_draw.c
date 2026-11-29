// The ROM names this file mus_item_draw.c.
#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/g3d/g3d_billboard.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_graphics.h"
#include "gfl/heap/heap.h"
#include "musical/musical_event.h"
#include "musical/musical_item_data.h"
#include "musical/musical_item_draw.h"
#include "nitro/fx.h"
#include "nnsys/gfd.h"

// Overlay 209's mus_item_draw.c: the props of the musical, drawn as billboard actors. A prop's texture comes from
// ARCID_MUSICAL_ITEM, its size, offset and the positions it fits from overlay 210's table

// ARCID_MUSICAL_ITEM holds the props' textures, then two other files. Out of range is drawn as prop 100

static u16 MusicalItemDraw_GetTexFileId(int itemId);
static void MusicalItemDraw_GetFaceSize(MusicalItemDraw *item, u8 *width, u8 *height);
static u16 MusicalItemDraw_GetFreeIndex(MusicalItemDrawSystem *sys);
static MusicalItemDraw *MusicalItemDraw_InitActor(MusicalItemDrawSystem *sys, u16 index, const VecFx32 *pos, s16 scaleX,
                                                  s16 scaleY);

// Nothing reads these
const BOOL MUSICAL_ITEM_DRAW_UNUSED_0 = TRUE;
const BOOL MUSICAL_ITEM_DRAW_UNUSED_1 = TRUE;

static const BOOL MUSICAL_ITEM_DRAW_SHOW = TRUE;

MusicalItemDrawSystem *MusicalItemDraw_InitSystem(BillboardActorScene *billboardActor, u16 count, HeapID heapId) {
    int i;
    MusicalItemDrawSystem *sys = GFL_HeapAllocate(heapId, sizeof(MusicalItemDrawSystem), FALSE, "mus_item_draw.c", 85);

    sys->items = GFL_HeapAllocate(heapId, sizeof(MusicalItemDraw) * count, FALSE, "mus_item_draw.c", 87);
    sys->heapId = heapId;
    sys->count = count;
    sys->billboardActor = billboardActor;
    for (i = 0; i < sys->count; i++) {
        sys->items[i].active = FALSE;
        sys->items[i].update = FALSE;
    }
    sys->itemData = MusicalItemData_Init(heapId);
    for (i = 0; i < 16; i++) {
        sys->shadowPalette[i] = GX_RGB(22, 18, 22);
    }
    return sys;
}

void MusicalItemDraw_TermSystem(MusicalItemDrawSystem *sys) {
    int i;

    NNS_GfdClearVramTransferManagerTask();
    MusicalItemData_Free(sys->itemData);
    for (i = 0; i < sys->count; i++) {
        if (sys->items[i].active == TRUE) {
            MusicalItemDraw_DelItem(sys, &sys->items[i]);
        }
    }
    GFL_HeapFree(sys->items);
    GFL_HeapFree(sys);
}

void MusicalItemDraw_UpdateSystem(MusicalItemDrawSystem *sys) {
    int i;

    for (i = 0; i < sys->count; i++) {
        MusicalItemDraw *item = &sys->items[i];

        if (sys->items[i].active == TRUE && sys->items[i].update == TRUE) {
            fx32 dx;
            fx32 dy;
            VecFx32 pos;
            s32 offset[2];
            s16 scaleX;
            s16 scaleY;
            u8 width;
            u8 height;

            if (item->useOffset == TRUE) {
                MusicalItemData_GetOffset(item->data, offset);
                if (item->scaleX < 0) {
                    offset[0] *= -1;
                }
                dx = offset[0] * FX_CosIdx(item->rotation) - offset[1] * FX_SinIdx(item->rotation);
                dy = FX_SinIdx(item->rotation) * offset[0] + offset[1] * FX_CosIdx(item->rotation);
            } else {
                dx = 0;
                dy = 0;
            }
            pos.x = (item->pos.x - dx) / 16;
            pos.y = (FX32_CONST(192) - (item->pos.y - dy)) / 16;
            pos.z = item->pos.z;
            BillboardActorScene_SetActorPosition(sys->billboardActor, item->actor, &pos);
            MusicalItemDraw_GetFaceSize(item, &width, &height);
            scaleX = item->scaleX * width;
            scaleY = item->scaleY * height;
            BillboardActorScene_SetActorScale(sys->billboardActor, item->actor, &scaleX, &scaleY);
            BillboardActorScene_SetActorRotation(sys->billboardActor, item->actor, &item->rotation);
            sys->items[i].update = FALSE;
        }
    }
}

void MusicalItemDraw_DrawSystem(MusicalItemDrawSystem *sys) {
}

static u16 MusicalItemDraw_GetTexFileId(int itemId) {
    if (itemId >= (u16)GFL_ArcSystemGetDataMax(ARCID_MUSICAL_ITEM) - 2) {
        return 100;
    }
    return itemId;
}

static void MusicalItemDraw_GetFaceSize(MusicalItemDraw *item, u8 *width, u8 *height) {
    u16 texWidth;
    u16 texHeight;

    BillboardActor_GetTexDimensions(MusicalItemData_GetTexSize(item->data), &texWidth, &texHeight);
    *width = texWidth / 32;
    *height = texHeight / 32;
}

BOOL MusicalItemDraw_CanEquipPosition(MusicalItemDraw *item, s32 pos) {
    return MusicalItemData_CanEquipAtPosition(item->data, pos);
}

BOOL MusicalItemDraw_ItemCanEquipPosition(MusicalItemDrawSystem *sys, u16 itemId, s32 pos) {
    return MusicalItemData_CanEquipInGroup(MusicalItemData_GetItem(sys->itemData, itemId), pos);
}

BOOL MusicalItemDraw_IsItemOfPosition(MusicalItemDrawSystem *sys, u16 itemId, s32 pos) {
    return MusicalItemData_IsCategoryOfGroup(MusicalItemData_GetItem(sys->itemData, itemId), pos);
}

BOOL MusicalItemDraw_UsesLowerDrawDepth(MusicalItemDraw *item) {
    return MusicalItemData_UsesLowerDrawDepth(item->data);
}

BOOL MusicalItemDraw_UsesMarkerFlip(MusicalItemDraw *item) {
    return MusicalItemData_UsesMarkerFlip(item->data);
}

G3DResource *MusicalItemDraw_LoadTexResource(u16 itemId) {
    return GFL_G3DSystemReadArcSystemResource(ARCID_MUSICAL_ITEM, MusicalItemDraw_GetTexFileId(itemId));
}

void MusicalItemDraw_FreeTexResource(G3DResource *resource) {
    GFL_G3DResourceFree(resource);
}

static u16 MusicalItemDraw_GetFreeIndex(MusicalItemDrawSystem *sys) {
    int i;

    for (i = 0; i < sys->count; i++) {
        if (sys->items[i].active == FALSE) {
            break;
        }
    }
    if (i == sys->count) {
        return 0;
    }
    return i;
}

MusicalItemDraw *MusicalItemDraw_AddItem(MusicalItemDrawSystem *sys, u16 itemId, G3DResource *texResource,
                                         const VecFx32 *pos) {
    int index = MusicalItemDraw_GetFreeIndex(sys);
    u32 size;
    u8 width;
    u8 height;

    sys->items[index].texFileId = MusicalItemDraw_GetTexFileId(itemId);
    sys->items[index].data = MusicalItemData_GetItem(sys->itemData, itemId);
    size = MusicalItemData_GetTexSize(sys->items[index].data);
    MusicalItemDraw_GetFaceSize(&sys->items[index], &width, &height);
    sys->items[index].material =
        BillboardActorScene_AddMaterialNewTex(sys->billboardActor, texResource, 0, size, width * 32, height * 32);
    sys->items[index].ownMaterial = TRUE;
    MusicalItemDraw_InitActor(sys, index, pos, width, height);
    return &sys->items[index];
}

MusicalItemDraw *MusicalItemDraw_AddItemWithMaterial(MusicalItemDrawSystem *sys, u16 itemId, u32 material,
                                                     const VecFx32 *pos) {
    int index = MusicalItemDraw_GetFreeIndex(sys);
    u8 width;
    u8 height;

    sys->items[index].texFileId = MusicalItemDraw_GetTexFileId(itemId);
    sys->items[index].data = MusicalItemData_GetItem(sys->itemData, itemId);
    MusicalItemData_GetTexSize(sys->items[index].data);
    MusicalItemDraw_GetFaceSize(&sys->items[index], &width, &height);
    sys->items[index].material = material;
    sys->items[index].ownMaterial = FALSE;
    MusicalItemDraw_InitActor(sys, index, pos, width, height);
    return &sys->items[index];
}

static MusicalItemDraw *MusicalItemDraw_InitActor(MusicalItemDrawSystem *sys, u16 index, const VecFx32 *pos, s16 scaleX,
                                                  s16 scaleY) {
    sys->items[index].actor = BillboardActorScene_AddNewActor(sys->billboardActor, sys->items[index].material, FX32_ONE,
                                                              FX32_ONE, pos, 31, 0, 0);
    BillboardActorScene_SetActorHidden(sys->billboardActor, sys->items[index].actor, &MUSICAL_ITEM_DRAW_SHOW);
    sys->items[index].active = TRUE;
    sys->items[index].update = TRUE;
    sys->items[index].useOffset = TRUE;
    sys->items[index].shadow = FALSE;
    sys->items[index].pos.x = pos->x;
    sys->items[index].pos.y = pos->y;
    sys->items[index].pos.z = pos->z;
    sys->items[index].scaleX = scaleX;
    sys->items[index].scaleY = scaleY;
    sys->items[index].rotation = 0;
    return &sys->items[index];
}

void MusicalItemDraw_DelItem(MusicalItemDrawSystem *sys, MusicalItemDraw *item) {
    BillboardActorScene_ClearActorMaterial(sys->billboardActor, item->actor);
    if (item->ownMaterial == TRUE) {
        BillboardActorScene_FreeMaterialVramIfTex(sys->billboardActor, item->material);
    }
    item->active = FALSE;
    item->update = FALSE;
}

void MusicalItemDraw_ChangeItem(MusicalItemDrawSystem *sys, MusicalItemDraw *item, u16 itemId, u16 material) {
    item->texFileId = MusicalItemDraw_GetTexFileId(itemId);
    item->data = MusicalItemData_GetItem(sys->itemData, itemId);
    item->shadow = FALSE;
    BillboardActorScene_SetActorMaterial(sys->billboardActor, item->actor, &material);
    if (item->ownMaterial == TRUE) {
        BillboardActorScene_FreeMaterialVramIfTex(sys->billboardActor, item->material);
    }
    item->ownMaterial = FALSE;
    item->material = material;
    item->active = TRUE;
    item->update = TRUE;
}

void MusicalItemDraw_SetShadowPalette(MusicalItemDrawSystem *sys, MusicalItemDraw *item, G3DResource *texResource) {
    if (item->shadow == FALSE) {
        u32 plttAddr;
        NNSGfdPlttKey plttKey;

        BillboardActorScene_GetMaterialPlttAddr(sys->billboardActor, item->material, &plttAddr);
        BillboardActorScene_GetMaterialPlttKey(sys->billboardActor, item->material, &plttKey);
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_3D_TEX_PLTT, plttAddr, sys->shadowPalette,
                                           NNS_GfdGetPlttKeySize(plttKey));
        item->shadow = TRUE;
    }
}

void MusicalItemDraw_CopyShadowPosition(MusicalItemDrawSystem *sys, MusicalItemDraw *item, MusicalItemDraw *shadow) {
    shadow->pos.x = item->pos.x + FX32_CONST(2);
    shadow->pos.y = item->pos.y + FX32_CONST(2);
    shadow->pos.z = item->pos.z - FX32_CONST(0.5);
    shadow->scaleX = item->scaleX;
    shadow->scaleY = item->scaleY;
    shadow->rotation = item->rotation;
    shadow->useOffset = item->useOffset;
}

void MusicalItemDraw_SetVisible(MusicalItemDrawSystem *sys, MusicalItemDraw *item, BOOL visible) {
    BillboardActorScene_SetActorHidden(sys->billboardActor, item->actor, &visible);
    item->update = TRUE;
}

void MusicalItemDraw_SetPosition(MusicalItemDrawSystem *sys, MusicalItemDraw *item, const VecFx32 *pos) {
    item->pos.x = pos->x;
    item->pos.y = pos->y;
    item->pos.z = pos->z;
    item->update = TRUE;
}

void MusicalItemDraw_GetPosition(MusicalItemDrawSystem *sys, MusicalItemDraw *item, VecFx32 *pos) {
    pos->x = item->pos.x;
    pos->y = item->pos.y;
    pos->z = item->pos.z;
}

void MusicalItemDraw_SetSize(MusicalItemDrawSystem *sys, MusicalItemDraw *item, s16 scaleX, s16 scaleY) {
    item->scaleX = scaleX;
    item->scaleY = scaleY;
    item->update = TRUE;
}

void MusicalItemDraw_GetSize(MusicalItemDrawSystem *sys, MusicalItemDraw *item, s16 *scaleX, s16 *scaleY) {
    *scaleX = item->scaleX;
    *scaleY = item->scaleY;
}

void MusicalItemDraw_SetRotation(MusicalItemDrawSystem *sys, MusicalItemDraw *item, u16 rotation) {
    item->rotation = rotation;
    item->update = TRUE;
}

void MusicalItemDraw_GetRotation(MusicalItemDrawSystem *sys, MusicalItemDraw *item, u16 *rotation) {
    *rotation = item->rotation;
}

void MusicalItemDraw_SetUseOffset(MusicalItemDrawSystem *sys, MusicalItemDraw *item, BOOL useOffset) {
    item->useOffset = useOffset;
}

BOOL MusicalItemDraw_GetUseOffset(MusicalItemDrawSystem *sys, MusicalItemDraw *item) {
    return item->useOffset;
}

void MusicalItemDraw_GetItemOffset(MusicalItemDraw *item, s32 *offset) {
    MusicalItemData_GetOffset(item->data, offset);
}

MusicalItemTable *MusicalItemDraw_GetItemData(MusicalItemDrawSystem *sys) {
    return sys->itemData;
}
