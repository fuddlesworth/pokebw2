#include "battle/select/select_bag_obj.h"
#include "battle/select/select_app_tool.h"
#include "battle/select/select_bag_item.h"
#include "battle/select/select_bag_main.h"
#include "battle/view/view_finger_cursor.h"
#include "constants/arc.h"
#include "constants/items.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/gx.h"
#include "pml/pml_item.h"
#include "system/player/player_shooter_item.h"
#include "system/ui/ui_palette_anim.h"

// The battle bag's OBJ resources and cell actors: the item icons, the Wonder Launcher's costs and energy gauges,
// overlay 285's cursor and overlay 168's finger cursor of the catching demo. The file name is our guess, after the
// ROM's b_bag_main.c and the b_bag_* files of Diamond and Pearl.

#define BATTLE_BAG_RESOURCE_NONE (-1)

// How BattleBagObj_CreateActor creates each of the bag's actors, by index into the work's resources
typedef struct {
    u32 chars;
    u32 palette;
    u32 cellAnims;
} BattleBagActorSetup;

static void BattleBagObj_ClearResources(BattleBagWork *work);
static void BattleBagObj_LoadItemIconResource(BattleBagWork *work);
static void BattleBagObj_LoadItemIcon(BattleBagWork *work, u16 item, u32 chars, u32 row);
static void BattleBagObj_LoadItemIconPalette(BattleBagWork *work, u16 item, u32 row);
static void BattleBagObj_LoadGaugeResource(BattleBagWork *work);
static void BattleBagObj_LoadCursorResource(BattleBagWork *work);
static CellActor *BattleBagObj_CreateActor(BattleBagWork *work, const BattleBagActorSetup *data);
static void BattleBagObj_CreateActors(BattleBagWork *work);
static void BattleBagObj_ShowAt(CellActor *actor, const CellActorPosition *pos);
static void BattleBagObj_ShowPockets(BattleBagWork *work);
static void BattleBagObj_ShowItemList(BattleBagWork *work);
static void BattleBagObj_ShowItem(BattleBagWork *work);
static void BattleBagObj_InitCursor(BattleBagWork *work);
static void BattleBagObj_ExitCursor(BattleBagWork *work);
static void BattleBagObj_CreateFingerCursor(BattleBagWork *work);
static void BattleBagObj_DeleteFingerCursor(BattleBagWork *work);
static void BattleBagObj_ShowFingerCursor(BattleBagWork *work, s16 x, s16 y);
static void BattleBagObj_HideFingerCursor(BattleBagWork *work);
static void BattleBagObj_ShowCost(BattleBagWork *work, u16 actor, u8 cost, u8 spent, const CellActorPosition *pos);

// Declared in the order that MWCC's sort by size lays out in address order (rodata_order.py)

// The last used item on page 0
static const CellActorPosition sBattleBagLastItemPosition = { 0x24, 0xb4 };
// The item's cost on page 2
static const CellActorPosition sBattleBagChosenCostPosition = { 0xa8, 0x28 };
// The item on page 2
static const CellActorPosition sBattleBagChosenItemPosition = { 0x28, 0x2c };
// Page 1: the items, then their costs, then the energy
static const CellActorPosition sBattleBagItemListActorPositions[13] = {
    { 0x24, 0x2d }, { 0xa4, 0x2d }, { 0x24, 0x5d }, { 0xa4, 0x5d }, { 0x24, 0x8d }, { 0xa4, 0x8d }, { 0x34, 0x29 },
    { 0xb4, 0x29 }, { 0x34, 0x59 }, { 0xb4, 0x59 }, { 0x34, 0x89 }, { 0xb4, 0x89 }, { 0x64, 0xac },
};

static const BattleBagActorSetup sBattleBagActorSetups[BATTLE_BAG_ACTOR_MAX] = {
    { 0, 0, BATTLE_BAG_CELL_RESOURCE_ITEM },
    { 1, 1, BATTLE_BAG_CELL_RESOURCE_ITEM },
    { 2, 2, BATTLE_BAG_CELL_RESOURCE_ITEM },
    { 3, 3, BATTLE_BAG_CELL_RESOURCE_ITEM },
    { 4, 4, BATTLE_BAG_CELL_RESOURCE_ITEM },
    { 5, 5, BATTLE_BAG_CELL_RESOURCE_ITEM },
    { BATTLE_BAG_RESOURCE_SHOWN_ITEM, BATTLE_BAG_RESOURCE_SHOWN_ITEM, BATTLE_BAG_CELL_RESOURCE_ITEM },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
    { BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_RESOURCE_GAUGE, BATTLE_BAG_CELL_RESOURCE_GAUGE },
};

void BattleBagObj_Init(BattleBagWork *work) {
    BattleBagObj_ClearResources(work);
    BattleBagObj_LoadItemIconResource(work);
    BattleBagObj_LoadGaugeResource(work);
    BattleBagObj_LoadCursorResource(work);
    BattleBagObj_CreateActors(work);
    BattleBagObj_InitCursor(work);
    BattleBagObj_CreateFingerCursor(work);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void BattleBagObj_ClearResources(BattleBagWork *work) {
    u32 i;

    for (i = 0; i < NELEMS(work->charResource); i++) {
        work->charResource[i] = BATTLE_BAG_RESOURCE_NONE;
    }
    for (i = 0; i < NELEMS(work->plttResource); i++) {
        work->plttResource[i] = BATTLE_BAG_RESOURCE_NONE;
    }
    for (i = 0; i < NELEMS(work->cellResource); i++) {
        work->cellResource[i] = BATTLE_BAG_RESOURCE_NONE;
    }
}

static void BattleBagObj_LoadItemIconResource(BattleBagWork *work) {
    ArcTool *arc;
    u16 item;
    u32 charType;
    u32 plttType;
    u16 i;

    if (work->param->mode == BATTLE_BAG_MODE_SHOOTER) {
        item = ShooterItem_GetItem(0);
        charType = ITEM_FILE_LIST_ICON_CHAR;
        plttType = ITEM_FILE_LIST_ICON_PLTT;
    } else {
        charType = ITEM_FILE_ICON_CHAR;
        item = ITEM_MASTER_BALL;
        plttType = ITEM_FILE_ICON_PLTT;
    }
    arc = GFL_ArcSystemCreateFileHandle(PML_ItemGetIconArcID(), HEAPID_TAIL(work->param->heapId));
    for (i = 0; i < 7; i++) {
        work->charResource[i] = CellActorSystem_LoadChars(arc, GetItemGraphicsDataID(item, charType), FALSE,
                                                          CELL_ACTOR_VRAM_SUB, work->param->heapId);
        work->plttResource[i] = CellActorSystem_LoadPltt(arc, GetItemGraphicsDataID(item, plttType),
                                                         CELL_ACTOR_VRAM_SUB, i * 0x20, work->param->heapId);
    }
    work->cellResource[BATTLE_BAG_CELL_RESOURCE_ITEM] = CellActorSystem_LoadCellAnims(
        arc, PML_ItemGetIconCellDataID(), PML_ItemGetIconAnimDataID(), work->param->heapId);
    GFL_ArcToolFree(arc);
}

static void BattleBagObj_LoadItemIcon(BattleBagWork *work, u16 item, u32 chars, u32 row) {
    NNSG2dCharacterData *charData;
    BattleBagParam *param = work->param;
    ArcTool *arc;
    void *file;
    u32 charType;
    u32 plttType;

    if (param->mode == BATTLE_BAG_MODE_SHOOTER) {
        charType = ITEM_FILE_LIST_ICON_CHAR;
        plttType = ITEM_FILE_LIST_ICON_PLTT;
    } else {
        charType = ITEM_FILE_ICON_CHAR;
        plttType = ITEM_FILE_ICON_PLTT;
    }
    arc = GFL_ArcSystemCreateFileHandle(PML_ItemGetIconArcID(), HEAPID_TAIL(param->heapId));
    file = GFL_G2DIOReadOBJNCGRArc(arc, GetItemGraphicsDataID(item, charType), FALSE, &charData, work->param->heapId);
    CellActorSystem_ReplaceCharData(work->charResource[chars], charData);
    GFL_HeapFree(file);
    PaletteFade_LoadArcNCLR(work->paletteFade, arc, GetItemGraphicsDataID(item, plttType), work->param->heapId,
                            PALFADE_BUFFER_SUB_OBJ, 0x20, row * 16);
    GFL_ArcToolFree(arc);
}

static void BattleBagObj_LoadItemIconPalette(BattleBagWork *work, u16 item, u32 row) {
    BattleBagParam *param = work->param;

    if (param->mode == BATTLE_BAG_MODE_SHOOTER) {
        GFL_BGSystemLoadNCLRDefault(PML_ItemGetIconArcID(), GetItemGraphicsDataID(item, ITEM_FILE_LIST_ICON_PLTT),
                                    PALTYPE_SUB_OBJ, row * 0x20, 0x20, param->heapId);
    } else {
        GFL_BGSystemLoadNCLRDefault(PML_ItemGetIconArcID(), GetItemGraphicsDataID(item, ITEM_FILE_ICON_PLTT),
                                    PALTYPE_SUB_OBJ, row * 0x20, 0x20, param->heapId);
    }
}

static void BattleBagObj_LoadGaugeResource(BattleBagWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_B_BAG, HEAPID_TAIL(work->param->heapId));

    work->charResource[BATTLE_BAG_RESOURCE_GAUGE] =
        CellActorSystem_LoadChars(arc, 14, TRUE, CELL_ACTOR_VRAM_SUB, work->param->heapId);
    work->plttResource[BATTLE_BAG_RESOURCE_GAUGE] =
        CellActorSystem_LoadPltt(arc, 15, CELL_ACTOR_VRAM_SUB, 0xe0, work->param->heapId);
    work->cellResource[BATTLE_BAG_CELL_RESOURCE_GAUGE] =
        CellActorSystem_LoadCellAnims(arc, 16, 17, work->param->heapId);
    PaletteFade_LoadArcNCLR(work->paletteFade, arc, 15, work->param->heapId, PALFADE_BUFFER_SUB_OBJ, 0x20, 0x70);
    GFL_ArcToolFree(arc);
}

static void BattleBagObj_LoadCursorResource(BattleBagWork *work) {
    NNSG2dPaletteData *palette;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_BTLV, HEAPID_TAIL(work->param->heapId));
    void *file;

    work->charResource[BATTLE_BAG_RESOURCE_CURSOR] =
        CellActorSystem_LoadChars(arc, 424, FALSE, CELL_ACTOR_VRAM_SUB, work->param->heapId);
    work->plttResource[BATTLE_BAG_RESOURCE_CURSOR] =
        CellActorSystem_LoadPlttRange(arc, 421, CELL_ACTOR_VRAM_SUB, 0x100, 4, 1, work->param->heapId);
    work->cellResource[BATTLE_BAG_CELL_RESOURCE_CURSOR] =
        CellActorSystem_LoadCellAnims(arc, 425, 426, work->param->heapId);
    file = GFL_G2DIOReadNCLRArc(arc, 421, &palette, HEAPID_TAIL(work->param->heapId));
    PaletteFade_LoadData(work->paletteFade, (u16 *)palette->pRawData + 4 * 16, PALFADE_BUFFER_SUB_OBJ, 0x80, 0x20);
    GFL_HeapFree(file);
    GFL_ArcToolFree(arc);
}

static CellActor *BattleBagObj_CreateActor(BattleBagWork *work, const BattleBagActorSetup *data) {
    CellActorSetup setup;

    setup.x = 0;
    setup.y = 0;
    setup.sequence = 0;
    setup.priority = 1;
    setup.bgPriority = 1;
    return CellActor_Create(work->actorUnit, work->charResource[data->chars], work->plttResource[data->palette],
                            work->cellResource[data->cellAnims], &setup, CELL_ACTOR_SURFACE_SUB, work->param->heapId);
}

static void BattleBagObj_CreateActors(BattleBagWork *work) {
    u32 i;

    work->actorUnit = CellActorUnit_Create(BATTLE_BAG_ACTOR_MAX + 4, 0, work->param->heapId);
    for (i = 0; i < NELEMS(work->actors); i++) {
        work->actors[i] = BattleBagObj_CreateActor(work, &sBattleBagActorSetups[i]);
    }
}

void BattleBagObj_Exit(BattleBagWork *work) {
    u32 i;

    BattleBagObj_DeleteFingerCursor(work);
    for (i = 0; i < NELEMS(work->actors); i++) {
        CellActor_Delete(work->actors[i]);
    }
    BattleBagObj_ExitCursor(work);
    for (i = 0; i < NELEMS(work->charResource); i++) {
        if (work->charResource[i] != BATTLE_BAG_RESOURCE_NONE) {
            CellActorSystem_FreeChars(work->charResource[i]);
        }
    }
    for (i = 0; i < NELEMS(work->plttResource); i++) {
        if (work->plttResource[i] != BATTLE_BAG_RESOURCE_NONE) {
            CellActorSystem_FreePltt(work->plttResource[i]);
        }
    }
    for (i = 0; i < NELEMS(work->cellResource); i++) {
        if (work->cellResource[i] != BATTLE_BAG_RESOURCE_NONE) {
            CellActorSystem_FreeCellAnims(work->cellResource[i]);
        }
    }
    CellActorUnit_Delete(work->actorUnit);
}

static void BattleBagObj_ShowAt(CellActor *actor, const CellActorPosition *pos) {
    CellActor_SetVisible(actor, TRUE);
    CellActor_SetSurfacePosition(actor, pos, CELL_ACTOR_SURFACE_SUB);
}

void BattleBagObj_SetPage(BattleBagWork *work, u8 page) {
    u32 i;

    for (i = 0; i < NELEMS(work->actors); i++) {
        CellActor_SetVisible(work->actors[i], FALSE);
    }
    BattleBagObj_HideFingerCursor(work);
    switch (page) {
    case BATTLE_BAG_PAGE_POCKETS:
        BattleBagObj_ShowPockets(work);
        break;
    case BATTLE_BAG_PAGE_ITEMS:
        BattleBagObj_ShowItemList(work);
        break;
    case BATTLE_BAG_PAGE_USE:
        BattleBagObj_ShowItem(work);
        break;
    }
}

static void BattleBagObj_ShowPockets(BattleBagWork *work) {
    if (work->lastItem != ITEM_NONE) {
        BattleBagObj_LoadItemIcon(work, work->lastItem, BATTLE_BAG_RESOURCE_SHOWN_ITEM, BATTLE_BAG_RESOURCE_SHOWN_ITEM);
        BattleBagObj_ShowAt(work->actors[BATTLE_BAG_ACTOR_SHOWN_ITEM], &sBattleBagLastItemPosition);
    }
    if (work->param->mode == BATTLE_BAG_MODE_CAPTURE_DEMO) {
        BattleBagObj_ShowFingerCursor(work, 192, 24);
    }
}

static void BattleBagObj_ShowItemList(BattleBagWork *work) {
    u32 i;

    for (i = 0; i < 6; i++) {
        u16 item = BattleBagItem_GetSlotItem(work, i);
        if (item != 0) {
            BattleBagObj_LoadItemIcon(work, item, i, i);
            BattleBagObj_LoadItemIconPalette(work, item, i);
            BattleBagObj_ShowAt(work->actors[BATTLE_BAG_ACTOR_ITEM + i], &sBattleBagItemListActorPositions[i]);
            if (work->param->mode == BATTLE_BAG_MODE_SHOOTER) {
                BattleBagObj_ShowCost(work, BATTLE_BAG_ACTOR_COST + i * 8, BattleBagItem_GetShooterCost(item), 0,
                                      &sBattleBagItemListActorPositions[i + 6]);
            }
        }
    }
    if (work->param->mode == BATTLE_BAG_MODE_SHOOTER) {
        BattleBagObj_ShowCost(work, BATTLE_BAG_ACTOR_ENERGY, work->param->shooterEnergy, work->param->shooterSpent,
                              &sBattleBagItemListActorPositions[i + 6]);
    }
    if (work->param->mode == BATTLE_BAG_MODE_CAPTURE_DEMO) {
        BattleBagObj_ShowFingerCursor(work, 64, 16);
    }
}

static void BattleBagObj_ShowItem(BattleBagWork *work) {
    u16 item = BattleBagItem_GetSlotItem(work, work->param->rows[work->pocket]);

    BattleBagObj_LoadItemIcon(work, item, BATTLE_BAG_RESOURCE_SHOWN_ITEM, BATTLE_BAG_RESOURCE_SHOWN_ITEM);
    BattleBagObj_ShowAt(work->actors[BATTLE_BAG_ACTOR_SHOWN_ITEM], &sBattleBagChosenItemPosition);
    if (work->param->mode == BATTLE_BAG_MODE_SHOOTER) {
        BattleBagObj_ShowCost(work, BATTLE_BAG_ACTOR_COST, BattleBagItem_GetShooterCost(item), 0,
                              &sBattleBagChosenCostPosition);
    }
    if (work->param->mode == BATTLE_BAG_MODE_CAPTURE_DEMO) {
        BattleBagObj_ShowFingerCursor(work, 104, 152);
    }
}

static void BattleBagObj_InitCursor(BattleBagWork *work) {
    BattleAppCursor_CreateActors(work->cursor, work->actorUnit, work->charResource[BATTLE_BAG_RESOURCE_CURSOR],
                                 work->plttResource[BATTLE_BAG_RESOURCE_CURSOR],
                                 work->cellResource[BATTLE_BAG_CELL_RESOURCE_CURSOR]);
    BattleAppCursor_SetVisible(work->cursor, FALSE);
}

static void BattleBagObj_ExitCursor(BattleBagWork *work) {
    BattleAppCursor_DeleteActors(work->cursor);
}

static void BattleBagObj_CreateFingerCursor(BattleBagWork *work) {
    work->fingerCursor = BattleViewFingerCursor_Create(work->paletteFade, 9, work->param->heapId);
}

static void BattleBagObj_DeleteFingerCursor(BattleBagWork *work) {
    BattleViewFingerCursor_Delete(work->fingerCursor);
}

static void BattleBagObj_ShowFingerCursor(BattleBagWork *work, s16 x, s16 y) {
    BattleViewFingerCursor_Start(work->fingerCursor, x, y, 2, 6, 20);
}

static void BattleBagObj_HideFingerCursor(BattleBagWork *work) {
    BattleViewFingerCursor_RemoveActor(work->fingerCursor);
}

static void BattleBagObj_ShowCost(BattleBagWork *work, u16 actor, u8 cost, u8 spent, const CellActorPosition *pos) {
    CellActorPosition p;
    s8 c;
    s8 s;
    u16 i;

    BattleBagObj_ShowAt(work->actors[actor], pos);
    CellActor_SetSequence(work->actors[actor], cost);
    actor++;
    c = cost;
    s = spent;
    p = *pos;
    p.x += 12;
    for (i = 0; i < 7; i++) {
        if (c <= 0) {
            if (s <= 0) {
                CellActor_SetSequence(work->actors[actor], BATTLE_BAG_GAUGE_ANIM_EMPTY);
            } else if (s == 1) {
                CellActor_SetSequence(work->actors[actor], BATTLE_BAG_GAUGE_ANIM_SPENT_ONE);
                s -= 1;
            } else {
                CellActor_SetSequence(work->actors[actor], BATTLE_BAG_GAUGE_ANIM_SPENT_TWO);
                s -= 2;
            }
        } else if (c == 1) {
            if (s == 0) {
                CellActor_SetSequence(work->actors[actor], BATTLE_BAG_GAUGE_ANIM_UNSPENT_ONE);
            } else if (s > 0) {
                CellActor_SetSequence(work->actors[actor], BATTLE_BAG_GAUGE_ANIM_UNSPENT_ONE_SPENT_ONE);
                s -= 1;
            }
            c -= 1;
        } else {
            CellActor_SetSequence(work->actors[actor], BATTLE_BAG_GAUGE_ANIM_UNSPENT_TWO);
            c -= 2;
        }
        BattleBagObj_ShowAt(work->actors[actor], &p);
        p.x += 8;
        actor++;
    }
}
