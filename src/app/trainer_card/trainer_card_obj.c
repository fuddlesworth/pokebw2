#include "types.h"
#include "app/trainer_card/trainer_card.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "system/ui/ui_app_menu_common.h"

// The trainer card screen's cell actors: its buttons, the scroll arrows and the rank. The ROM has no name for this
// file; trcard_obj.c is a guess

typedef struct {
    u16 x;
    u16 y;
    // Which of the work's resources the actor uses: the card's own (0) or the touch bar's (1)
    u8 charResource;
    u8 paletteResource;
    u8 cellResource;
    u8 bgPriority;
    u32 sequence;
} TrainerCardObjActorDef;

void TrainerCardObj_Init(TrainerCardObjWork *obj, const BGSystemVRAMConfig *vram) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_TRAINER_CARD_GRA, obj->heapId);

    CellActorSystem_Create(&gCellActorSystemSetupSplitScreens, vram, obj->heapId);
    obj->unit = CellActorUnit_Create(35, 0, obj->heapId);
    obj->res[0].palette = CellActorSystem_LoadPlttRange(arc, 15, CELL_ACTOR_VRAM_SUB, 0, 0, 5, obj->heapId);
    obj->res[0].chars = CellActorSystem_LoadChars(arc, 34, FALSE, CELL_ACTOR_VRAM_SUB, obj->heapId);
    obj->res[0].cellAnims = CellActorSystem_LoadCellAnims(arc, 53, 55, obj->heapId);
    GFL_ArcToolFree(arc);
    arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), obj->heapId);
    obj->res[1].palette =
        CellActorSystem_LoadPltt(arc, AppMenuCommon_GetTouchBarPaletteFile(), CELL_ACTOR_VRAM_SUB, 0xa0, obj->heapId);
    obj->res[1].chars =
        CellActorSystem_LoadChars(arc, AppMenuCommon_GetTouchBarCharFile(), FALSE, CELL_ACTOR_VRAM_SUB, obj->heapId);
    obj->res[1].cellAnims = CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetTouchBarCellFile(0),
                                                          AppMenuCommon_GetTouchBarAnimFile(0), obj->heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemSetBGEnabledA(0x10, TRUE);
    GFL_BGSystemSetBGEnabledB(0x10, TRUE);
}

void TrainerCardObj_AddActors(TrainerCardObjWork *obj) {
    TrainerCardObjActorDef defs[TRAINER_CARD_ACTOR_COUNT] = {
        { 228, 168, 1, 1, 1, 0, 1 },  { 204, 168, 1, 1, 1, 0, 0 }, { 4, 168, 0, 0, 0, 0, 16 },
        { 0, 0, 0, 0, 0, 0, 5 },      { 36, 168, 0, 0, 0, 0, 18 }, { 68, 168, 0, 0, 0, 0, 6 },
        { 100, 168, 0, 0, 0, 0, 22 }, { 180, 172, 1, 1, 1, 0, 6 }, { 16, 48, 0, 0, 0, 1, 24 },
        { 16, 64, 0, 0, 0, 1, 24 },   { 16, 120, 0, 0, 0, 1, 25 }, { 236, 16, 0, 0, 0, 1, 26 },
        { 236, 72, 0, 0, 0, 1, 27 },  { 224, 80, 0, 0, 0, 1, 28 },
    };
    int i;
    CellActorSetup setup;

    for (i = 0; i < TRAINER_CARD_ACTOR_COUNT; i++) {
        setup.x = defs[i].x;
        setup.y = defs[i].y;
        setup.sequence = defs[i].sequence;
        setup.bgPriority = defs[i].bgPriority;
        // BUG: the palette's resource is passed for the characters and the characters' for the palette. Both kinds
        // are numbered from 0 in the order they are loaded in, so the indices are the same
#ifdef BUGFIX
        obj->actors[i] =
            CellActor_Create(obj->unit, obj->res[defs[i].charResource].chars, obj->res[defs[i].paletteResource].palette,
                             obj->res[defs[i].cellResource].cellAnims, &setup, CELL_ACTOR_SURFACE_SUB, obj->heapId);
#else
        obj->actors[i] =
            CellActor_Create(obj->unit, obj->res[defs[i].paletteResource].palette, obj->res[defs[i].charResource].chars,
                             obj->res[defs[i].cellResource].cellAnims, &setup, CELL_ACTOR_SURFACE_SUB, obj->heapId);
#endif
        CellActor_SetVisible(obj->actors[i], TRUE);
        CellActor_SetAutoAnimSpeed(obj->actors[i], FX32_ONE);
        CellActor_SetAutoAnim(obj->actors[i], TRUE);
        if (i == TRAINER_CARD_ACTOR_3) {
            CellActor_SetVisible(obj->actors[i], FALSE);
        }
    }
    CellActor_SetVisible(obj->actors[TRAINER_CARD_ACTOR_BRUSH], FALSE);
}

void TrainerCardObj_Exit(TrainerCardObjWork *obj) {
    u8 i;

    for (i = 0; i < 2; i++) {
        CellActorSystem_FreePltt(obj->res[i].palette);
        CellActorSystem_FreeChars(obj->res[i].chars);
        CellActorSystem_FreeCellAnims(obj->res[i].cellAnims);
    }
    CellActorUnit_Delete(obj->unit);
    CellActorSystem_Delete();
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_32K);
}

// Restarts an actor on an animation
void TrainerCardObj_SetAnim(TrainerCardObjWork *obj, int actor, u8 sequence, u8 visible) {
    CellActor_SetSequence(obj->actors[actor], sequence);
    CellActor_RestartAnim(obj->actors[actor]);
    CellActor_SetVisible(obj->actors[actor], visible);
}

// Changes an actor's animation and palette, unless it is already on the animation
void TrainerCardObj_SetAnimPalette(TrainerCardObjWork *obj, int actor, u8 sequence, u8 visible, u8 palette) {
    u16 old = CellActor_GetSequence(obj->actors[actor]);

    CellActor_SetVisible(obj->actors[actor], visible);
    if (old != sequence) {
        CellActor_SetSequence(obj->actors[actor], sequence);
        CellActor_RestartAnim(obj->actors[actor]);
        CellActor_SetPalette(obj->actors[actor], palette, 0);
    }
}

void TrainerCardObj_SetVisible(TrainerCardObjWork *obj, u8 actor, BOOL visible) {
    CellActor_SetVisible(obj->actors[actor], visible);
}
