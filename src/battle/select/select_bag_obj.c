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

static void BattleBagObj_ClearResources(BBagWork *wk);
static void BattleBagObj_LoadItemIconResource(BBagWork *wk);
static void BattleBagObj_LoadItemIcon(BBagWork *wk, u16 item, u32 chars, u32 row);
static void BattleBagObj_LoadItemIconPalette(BBagWork *wk, u16 item, u32 row);
static void BattleBagObj_LoadGaugeResource(BBagWork *wk);
static void BattleBagObj_LoadCursorResource(BBagWork *wk);
static CellActor *BattleBagObj_CreateActor(BBagWork *wk, const BattleBagActorSetup *data);
static void BattleBagObj_CreateActors(BBagWork *wk);
static void BattleBagObj_ShowAt(CellActor *actor, const CellActorPosition *pos);
static void BattleBagObj_ShowPockets(BBagWork *wk);
static void BattleBagObj_ShowItemList(BBagWork *wk);
static void BattleBagObj_ShowItem(BBagWork *wk);
static void BattleBagObj_InitCursor(BBagWork *wk);
static void BattleBagObj_ExitCursor(BBagWork *wk);
static void BattleBagObj_CreateFingerCursor(BBagWork *wk);
static void BattleBagObj_DeleteFingerCursor(BBagWork *wk);
static void BattleBagObj_ShowFingerCursor(BBagWork *wk, s16 x, s16 y);
static void BattleBagObj_HideFingerCursor(BBagWork *wk);
static void BattleBagObj_ShowCost(BBagWork *wk, u16 actor, u8 cost, u8 spent, const CellActorPosition *pos);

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

void BattleBagObj_Init(BBagWork *wk) {
    BattleBagObj_ClearResources(wk);
    BattleBagObj_LoadItemIconResource(wk);
    BattleBagObj_LoadGaugeResource(wk);
    BattleBagObj_LoadCursorResource(wk);
    BattleBagObj_CreateActors(wk);
    BattleBagObj_InitCursor(wk);
    BattleBagObj_CreateFingerCursor(wk);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void BattleBagObj_ClearResources(BBagWork *wk) {
    u32 i;

    for (i = 0; i < NELEMS(wk->charResource); i++) {
        wk->charResource[i] = BATTLE_BAG_RESOURCE_NONE;
    }
    for (i = 0; i < NELEMS(wk->plttResource); i++) {
        wk->plttResource[i] = BATTLE_BAG_RESOURCE_NONE;
    }
    for (i = 0; i < NELEMS(wk->cellResource); i++) {
        wk->cellResource[i] = BATTLE_BAG_RESOURCE_NONE;
    }
}

static void BattleBagObj_LoadItemIconResource(BBagWork *wk) {
    ArcTool *arc;
    u16 item;
    u32 charType;
    u32 plttType;
    u16 i;

    if (wk->param->mode == BATTLE_BAG_MODE_SHOOTER) {
        item = ShooterItem_GetItem(0);
        charType = ITEM_FILE_LIST_ICON_CHAR;
        plttType = ITEM_FILE_LIST_ICON_PLTT;
    } else {
        charType = ITEM_FILE_ICON_CHAR;
        item = ITEM_MASTER_BALL;
        plttType = ITEM_FILE_ICON_PLTT;
    }
    arc = GFL_ArcSystemCreateFileHandle(PML_ItemGetIconArcID(), HEAPID_TAIL(wk->param->heapId));
    for (i = 0; i < 7; i++) {
        wk->charResource[i] = CellActorSystem_LoadChars(arc, GetItemGraphicsDataID(item, charType), FALSE,
                                                        CELL_ACTOR_VRAM_SUB, wk->param->heapId);
        wk->plttResource[i] = CellActorSystem_LoadPltt(arc, GetItemGraphicsDataID(item, plttType), CELL_ACTOR_VRAM_SUB,
                                                       i * 0x20, wk->param->heapId);
    }
    wk->cellResource[BATTLE_BAG_CELL_RESOURCE_ITEM] =
        CellActorSystem_LoadCellAnims(arc, PML_ItemGetIconCellDataID(), PML_ItemGetIconAnimDataID(), wk->param->heapId);
    GFL_ArcToolFree(arc);
}

static void BattleBagObj_LoadItemIcon(BBagWork *wk, u16 item, u32 chars, u32 row) {
    NNSG2dCharacterData *charData;
    BattleBagParam *param = wk->param;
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
    file = GFL_G2DIOReadOBJNCGRArc(arc, GetItemGraphicsDataID(item, charType), FALSE, &charData, wk->param->heapId);
    CellActorSystem_ReplaceCharData(wk->charResource[chars], charData);
    GFL_HeapFree(file);
    PaletteFade_LoadArcNCLR(wk->paletteFade, arc, GetItemGraphicsDataID(item, plttType), wk->param->heapId,
                            PALFADE_BUFFER_SUB_OBJ, 0x20, row * 16);
    GFL_ArcToolFree(arc);
}

static void BattleBagObj_LoadItemIconPalette(BBagWork *wk, u16 item, u32 row) {
    BattleBagParam *param = wk->param;

    if (param->mode == BATTLE_BAG_MODE_SHOOTER) {
        GFL_BGSystemLoadNCLRDefault(PML_ItemGetIconArcID(), GetItemGraphicsDataID(item, ITEM_FILE_LIST_ICON_PLTT),
                                    PALTYPE_SUB_OBJ, row * 0x20, 0x20, param->heapId);
    } else {
        GFL_BGSystemLoadNCLRDefault(PML_ItemGetIconArcID(), GetItemGraphicsDataID(item, ITEM_FILE_ICON_PLTT),
                                    PALTYPE_SUB_OBJ, row * 0x20, 0x20, param->heapId);
    }
}

static void BattleBagObj_LoadGaugeResource(BBagWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_B_BAG, HEAPID_TAIL(wk->param->heapId));

    wk->charResource[BATTLE_BAG_RESOURCE_GAUGE] =
        CellActorSystem_LoadChars(arc, 14, TRUE, CELL_ACTOR_VRAM_SUB, wk->param->heapId);
    wk->plttResource[BATTLE_BAG_RESOURCE_GAUGE] =
        CellActorSystem_LoadPltt(arc, 15, CELL_ACTOR_VRAM_SUB, 0xe0, wk->param->heapId);
    wk->cellResource[BATTLE_BAG_CELL_RESOURCE_GAUGE] = CellActorSystem_LoadCellAnims(arc, 16, 17, wk->param->heapId);
    PaletteFade_LoadArcNCLR(wk->paletteFade, arc, 15, wk->param->heapId, PALFADE_BUFFER_SUB_OBJ, 0x20, 0x70);
    GFL_ArcToolFree(arc);
}

static void BattleBagObj_LoadCursorResource(BBagWork *wk) {
    NNSG2dPaletteData *palette;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_BTLV, HEAPID_TAIL(wk->param->heapId));
    void *file;

    wk->charResource[BATTLE_BAG_RESOURCE_CURSOR] =
        CellActorSystem_LoadChars(arc, 424, FALSE, CELL_ACTOR_VRAM_SUB, wk->param->heapId);
    wk->plttResource[BATTLE_BAG_RESOURCE_CURSOR] =
        CellActorSystem_LoadPlttRange(arc, 421, CELL_ACTOR_VRAM_SUB, 0x100, 4, 1, wk->param->heapId);
    wk->cellResource[BATTLE_BAG_CELL_RESOURCE_CURSOR] = CellActorSystem_LoadCellAnims(arc, 425, 426, wk->param->heapId);
    file = GFL_G2DIOReadNCLRArc(arc, 421, &palette, HEAPID_TAIL(wk->param->heapId));
    PaletteFade_LoadData(wk->paletteFade, (u16 *)palette->pRawData + 4 * 16, PALFADE_BUFFER_SUB_OBJ, 0x80, 0x20);
    GFL_HeapFree(file);
    GFL_ArcToolFree(arc);
}

static CellActor *BattleBagObj_CreateActor(BBagWork *wk, const BattleBagActorSetup *data) {
    CellActorSetup setup;

    setup.x = 0;
    setup.y = 0;
    setup.sequence = 0;
    setup.priority = 1;
    setup.bgPriority = 1;
    return CellActor_Create(wk->actorUnit, wk->charResource[data->chars], wk->plttResource[data->palette],
                            wk->cellResource[data->cellAnims], &setup, CELL_ACTOR_SURFACE_SUB, wk->param->heapId);
}

static void BattleBagObj_CreateActors(BBagWork *wk) {
    u32 i;

    wk->actorUnit = CellActorUnit_Create(BATTLE_BAG_ACTOR_MAX + 4, 0, wk->param->heapId);
    for (i = 0; i < NELEMS(wk->actors); i++) {
        wk->actors[i] = BattleBagObj_CreateActor(wk, &sBattleBagActorSetups[i]);
    }
}

void BattleBagObj_Exit(BBagWork *wk) {
    u32 i;

    BattleBagObj_DeleteFingerCursor(wk);
    for (i = 0; i < NELEMS(wk->actors); i++) {
        CellActor_Delete(wk->actors[i]);
    }
    BattleBagObj_ExitCursor(wk);
    for (i = 0; i < NELEMS(wk->charResource); i++) {
        if (wk->charResource[i] != BATTLE_BAG_RESOURCE_NONE) {
            CellActorSystem_FreeChars(wk->charResource[i]);
        }
    }
    for (i = 0; i < NELEMS(wk->plttResource); i++) {
        if (wk->plttResource[i] != BATTLE_BAG_RESOURCE_NONE) {
            CellActorSystem_FreePltt(wk->plttResource[i]);
        }
    }
    for (i = 0; i < NELEMS(wk->cellResource); i++) {
        if (wk->cellResource[i] != BATTLE_BAG_RESOURCE_NONE) {
            CellActorSystem_FreeCellAnims(wk->cellResource[i]);
        }
    }
    CellActorUnit_Delete(wk->actorUnit);
}

static void BattleBagObj_ShowAt(CellActor *actor, const CellActorPosition *pos) {
    CellActor_SetVisible(actor, TRUE);
    CellActor_SetSurfacePosition(actor, pos, CELL_ACTOR_SURFACE_SUB);
}

void BattleBagObj_SetPage(BBagWork *wk, u8 page) {
    u32 i;

    for (i = 0; i < NELEMS(wk->actors); i++) {
        CellActor_SetVisible(wk->actors[i], FALSE);
    }
    BattleBagObj_HideFingerCursor(wk);
    switch (page) {
    case BATTLE_BAG_PAGE_POCKETS:
        BattleBagObj_ShowPockets(wk);
        break;
    case BATTLE_BAG_PAGE_ITEMS:
        BattleBagObj_ShowItemList(wk);
        break;
    case BATTLE_BAG_PAGE_USE:
        BattleBagObj_ShowItem(wk);
        break;
    }
}

static void BattleBagObj_ShowPockets(BBagWork *wk) {
    if (wk->lastItem != ITEM_NONE) {
        BattleBagObj_LoadItemIcon(wk, wk->lastItem, BATTLE_BAG_RESOURCE_SHOWN_ITEM, BATTLE_BAG_RESOURCE_SHOWN_ITEM);
        BattleBagObj_ShowAt(wk->actors[BATTLE_BAG_ACTOR_SHOWN_ITEM], &sBattleBagLastItemPosition);
    }
    if (wk->param->mode == BATTLE_BAG_MODE_CAPTURE_DEMO) {
        BattleBagObj_ShowFingerCursor(wk, 192, 24);
    }
}

static void BattleBagObj_ShowItemList(BBagWork *wk) {
    u32 i;

    for (i = 0; i < 6; i++) {
        u16 item = BattleBagItem_GetSlotItem(wk, i);
        if (item != 0) {
            BattleBagObj_LoadItemIcon(wk, item, i, i);
            BattleBagObj_LoadItemIconPalette(wk, item, i);
            BattleBagObj_ShowAt(wk->actors[BATTLE_BAG_ACTOR_ITEM + i], &sBattleBagItemListActorPositions[i]);
            if (wk->param->mode == BATTLE_BAG_MODE_SHOOTER) {
                BattleBagObj_ShowCost(wk, BATTLE_BAG_ACTOR_COST + i * 8, BattleBagItem_GetShooterCost(item), 0,
                                      &sBattleBagItemListActorPositions[i + 6]);
            }
        }
    }
    if (wk->param->mode == BATTLE_BAG_MODE_SHOOTER) {
        BattleBagObj_ShowCost(wk, BATTLE_BAG_ACTOR_ENERGY, wk->param->shooterEnergy, wk->param->shooterSpent,
                              &sBattleBagItemListActorPositions[i + 6]);
    }
    if (wk->param->mode == BATTLE_BAG_MODE_CAPTURE_DEMO) {
        BattleBagObj_ShowFingerCursor(wk, 64, 16);
    }
}

static void BattleBagObj_ShowItem(BBagWork *wk) {
    u16 item = BattleBagItem_GetSlotItem(wk, wk->param->rows[wk->pocket]);

    BattleBagObj_LoadItemIcon(wk, item, BATTLE_BAG_RESOURCE_SHOWN_ITEM, BATTLE_BAG_RESOURCE_SHOWN_ITEM);
    BattleBagObj_ShowAt(wk->actors[BATTLE_BAG_ACTOR_SHOWN_ITEM], &sBattleBagChosenItemPosition);
    if (wk->param->mode == BATTLE_BAG_MODE_SHOOTER) {
        BattleBagObj_ShowCost(wk, BATTLE_BAG_ACTOR_COST, BattleBagItem_GetShooterCost(item), 0,
                              &sBattleBagChosenCostPosition);
    }
    if (wk->param->mode == BATTLE_BAG_MODE_CAPTURE_DEMO) {
        BattleBagObj_ShowFingerCursor(wk, 104, 152);
    }
}

static void BattleBagObj_InitCursor(BBagWork *wk) {
    BattleAppCursor_CreateActors(wk->cursor, wk->actorUnit, wk->charResource[BATTLE_BAG_RESOURCE_CURSOR],
                                 wk->plttResource[BATTLE_BAG_RESOURCE_CURSOR],
                                 wk->cellResource[BATTLE_BAG_CELL_RESOURCE_CURSOR]);
    BattleAppCursor_SetVisible(wk->cursor, FALSE);
}

static void BattleBagObj_ExitCursor(BBagWork *wk) {
    BattleAppCursor_DeleteActors(wk->cursor);
}

static void BattleBagObj_CreateFingerCursor(BBagWork *wk) {
    wk->fingerCursor = BattleViewFingerCursor_Create(wk->paletteFade, 9, wk->param->heapId);
}

static void BattleBagObj_DeleteFingerCursor(BBagWork *wk) {
    BattleViewFingerCursor_Delete(wk->fingerCursor);
}

static void BattleBagObj_ShowFingerCursor(BBagWork *wk, s16 x, s16 y) {
    BattleViewFingerCursor_Start(wk->fingerCursor, x, y, 2, 6, 20);
}

static void BattleBagObj_HideFingerCursor(BBagWork *wk) {
    BattleViewFingerCursor_RemoveActor(wk->fingerCursor);
}

static void BattleBagObj_ShowCost(BBagWork *wk, u16 actor, u8 cost, u8 spent, const CellActorPosition *pos) {
    CellActorPosition p;
    s8 c;
    s8 s;
    u16 i;

    BattleBagObj_ShowAt(wk->actors[actor], pos);
    CellActor_SetSequence(wk->actors[actor], cost);
    actor++;
    c = cost;
    s = spent;
    p = *pos;
    p.x += 12;
    for (i = 0; i < 7; i++) {
        if (c <= 0) {
            if (s <= 0) {
                CellActor_SetSequence(wk->actors[actor], BATTLE_BAG_GAUGE_ANIM_EMPTY);
            } else if (s == 1) {
                CellActor_SetSequence(wk->actors[actor], BATTLE_BAG_GAUGE_ANIM_SPENT_ONE);
                s -= 1;
            } else {
                CellActor_SetSequence(wk->actors[actor], BATTLE_BAG_GAUGE_ANIM_SPENT_TWO);
                s -= 2;
            }
        } else if (c == 1) {
            if (s == 0) {
                CellActor_SetSequence(wk->actors[actor], BATTLE_BAG_GAUGE_ANIM_UNSPENT_ONE);
            } else if (s > 0) {
                CellActor_SetSequence(wk->actors[actor], BATTLE_BAG_GAUGE_ANIM_UNSPENT_ONE_SPENT_ONE);
                s -= 1;
            }
            c -= 1;
        } else {
            CellActor_SetSequence(wk->actors[actor], BATTLE_BAG_GAUGE_ANIM_UNSPENT_TWO);
            c -= 2;
        }
        BattleBagObj_ShowAt(wk->actors[actor], &p);
        p.x += 8;
        actor++;
    }
}
