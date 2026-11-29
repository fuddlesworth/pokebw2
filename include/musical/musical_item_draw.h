#ifndef POKEBW2_MUSICAL_MUSICAL_ITEM_DRAW_H
#define POKEBW2_MUSICAL_MUSICAL_ITEM_DRAW_H

// Overlay 209's mus_item_draw.c: draws the props the musical's Pokémon wear, each a billboard actor of a BillboardActor
// scene. The dressing room (overlay 208) and the stage share it

#include "types.h"
#include "gfl/g3d/g3d_billboard.h"
#include "gfl/heap/heap.h"
#include "musical/musical_event.h"
#include "nitro/fx.h"
#include "struct_decls.h"

// A prop being drawn
typedef struct {
    u16 active : 1;
    // Whether its actor needs its position, scale and rotation again
    u16 update : 1;
    // Whether it is moved by its offset from where it is worn
    u16 useOffset : 1;
    // Whether its palette is the shadow's
    u16 shadow : 1;
    // Whether its material is its own, to free with it
    u16 ownMaterial : 1;
    u16 rotation;
    u32 material;
    u32 actor;
    u32 texFileId;
    VecFx32 pos;
    s16 scaleX;
    s16 scaleY;
    MusicalItemData *data;
} MusicalItemDraw;

struct MusicalItemDrawSystem {
    HeapID heapId;
    BillboardActorScene *billboardActor;
    MusicalItemDraw *items;
    // Overlay 210's table of the props
    MusicalItemTable *itemData;
    u16 count;
    GXRgb shadowPalette[16];
};

MusicalItemDrawSystem *MusicalItemDraw_InitSystem(BillboardActorScene *billboardActor, u16 count, HeapID heapId);
void MusicalItemDraw_TermSystem(MusicalItemDrawSystem *sys);
void MusicalItemDraw_UpdateSystem(MusicalItemDrawSystem *sys);
void MusicalItemDraw_DrawSystem(MusicalItemDrawSystem *sys);
BOOL MusicalItemDraw_CanEquipPosition(MusicalItemDraw *item, s32 pos);
BOOL MusicalItemDraw_ItemCanEquipPosition(MusicalItemDrawSystem *sys, u16 itemId, s32 pos);
BOOL MusicalItemDraw_IsItemOfPosition(MusicalItemDrawSystem *sys, u16 itemId, s32 pos);
BOOL MusicalItemDraw_UsesLowerDrawDepth(MusicalItemDraw *item);
BOOL MusicalItemDraw_UsesMarkerFlip(MusicalItemDraw *item);
// The texture of a prop, as a 3D resource
G3DResource *MusicalItemDraw_LoadTexResource(u16 itemId);
void MusicalItemDraw_FreeTexResource(G3DResource *resource);
MusicalItemDraw *MusicalItemDraw_AddItem(MusicalItemDrawSystem *sys, u16 itemId, G3DResource *texResource,
                                         const VecFx32 *pos);
// Adds a prop that draws with a material the scene already has
MusicalItemDraw *MusicalItemDraw_AddItemWithMaterial(MusicalItemDrawSystem *sys, u16 itemId, u32 material,
                                                     const VecFx32 *pos);
void MusicalItemDraw_DelItem(MusicalItemDrawSystem *sys, MusicalItemDraw *item);
void MusicalItemDraw_ChangeItem(MusicalItemDrawSystem *sys, MusicalItemDraw *item, u16 itemId, u16 material);
// Gives the prop the shadow's palette
void MusicalItemDraw_SetShadowPalette(MusicalItemDrawSystem *sys, MusicalItemDraw *item, G3DResource *texResource);
// Puts a shadow prop a little behind and below right of its prop
void MusicalItemDraw_CopyShadowPosition(MusicalItemDrawSystem *sys, MusicalItemDraw *item, MusicalItemDraw *shadow);
void MusicalItemDraw_SetVisible(MusicalItemDrawSystem *sys, MusicalItemDraw *item, BOOL visible);
void MusicalItemDraw_SetPosition(MusicalItemDrawSystem *sys, MusicalItemDraw *item, const VecFx32 *pos);
void MusicalItemDraw_GetPosition(MusicalItemDrawSystem *sys, MusicalItemDraw *item, VecFx32 *pos);
void MusicalItemDraw_SetSize(MusicalItemDrawSystem *sys, MusicalItemDraw *item, s16 scaleX, s16 scaleY);
void MusicalItemDraw_GetSize(MusicalItemDrawSystem *sys, MusicalItemDraw *item, s16 *scaleX, s16 *scaleY);
void MusicalItemDraw_SetRotation(MusicalItemDrawSystem *sys, MusicalItemDraw *item, u16 rotation);
void MusicalItemDraw_GetRotation(MusicalItemDrawSystem *sys, MusicalItemDraw *item, u16 *rotation);
void MusicalItemDraw_SetUseOffset(MusicalItemDrawSystem *sys, MusicalItemDraw *item, BOOL useOffset);
BOOL MusicalItemDraw_GetUseOffset(MusicalItemDrawSystem *sys, MusicalItemDraw *item);
void MusicalItemDraw_GetItemOffset(MusicalItemDraw *item, s32 *offset);
MusicalItemTable *MusicalItemDraw_GetItemData(MusicalItemDrawSystem *sys);

#endif // POKEBW2_MUSICAL_MUSICAL_ITEM_DRAW_H
