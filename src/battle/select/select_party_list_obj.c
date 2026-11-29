#include "battle/select/select_party_list_obj.h"
#include "battle/select/select_app_tool.h"
#include "battle/select/select_party_list_main.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "pml/pml_item.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_pokemon_party.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_hp_gauge.h"
#include "system/ui/ui_palette_anim.h"

// The battle party list's OBJ resources and cell actors: the Pokémon icons with their status and item icons, the
// type and category icons of the summary pages, and overlay 285's cursor. The file name is our guess, after the
// ROM's b_plist_main.c and b_plist_anm.c and the b_plist_* files of the earlier games.

// How BattlePartyListObj_CreateActor creates each of the list's actors, by index into the work's resources
typedef struct {
    u32 chars;
    u32 palette;
    u32 cellAnims;
    u32 bgPriority;
    u32 priority;
} BattlePartyListActorSetup;

static void BattlePartyListObj_ClearResources(BPlistWork *wk);
static void BattlePartyListObj_LoadPokemonIconResource(BPlistWork *wk);
static void BattlePartyListObj_LoadStatusIconResource(BPlistWork *wk);
static void BattlePartyListObj_LoadTypeIconResource(BPlistWork *wk);
static void BattlePartyListObj_LoadItemIconResource(BPlistWork *wk);
static void BattlePartyListObj_LoadCursorResource(BPlistWork *wk);
static void BattlePartyListObj_LoadHpBarResource(BPlistWork *wk);
static CellActor *BattlePartyListObj_CreateActor(BPlistWork *wk, const BattlePartyListActorSetup *data);
static void BattlePartyListObj_CreateActors(BPlistWork *wk);
static void BattlePartyListObj_ShowAt(CellActor *actor, const CellActorPosition *pos);
static void BattlePartyListObj_SetPokemonIconPalettes(BPlistWork *wk);
static void BattlePartyListObj_LoadTypeIcon(BPlistWork *wk, CellActor *actor, u32 chars, u32 type);
static void BattlePartyListObj_LoadCategoryIcon(BPlistWork *wk, u32 actor, u32 chars, u32 category);
static void BattlePartyListObj_ShowStatusIcon(u8 status, CellActor *actor, const CellActorPosition *pos);
static void BattlePartyListObj_ShowPokemonTypes(BPlistWork *wk, BPlistPokemon *pkm, const CellActorPosition *pos);
static void BattlePartyListObj_ShowItemIcon(u16 item, CellActor *actor, const CellActorPosition *pos);
static void BattlePartyListObj_ShowList(BPlistWork *wk);
static void BattlePartyListObj_ShowSelectedPage(BPlistWork *wk);
static void BattlePartyListObj_ShowSummaryPage(BPlistWork *wk);
static void BattlePartyListObj_ShowMovesPage(BPlistWork *wk);
static void BattlePartyListObj_ShowMoveInfoPage(BPlistWork *wk);
static void BattlePartyListObj_ShowForgetMovePage(BPlistWork *wk);
static void BattlePartyListObj_ShowConfirmForgetPage(BPlistWork *wk);
static void BattlePartyListObj_ShowPPRestorePage(BPlistWork *wk);
static void BattlePartyListObj_ChangeAnim(CellActor *actor, u16 sequence);
static u16 BattlePartyListObj_GetPokemonIconAnim(BPlistPokemon *pkm);
static void BattlePartyListObj_InitCursor(BPlistWork *wk);

// Declared in the order that MWCC's sort by size lays out in address order (rodata_order.py)
static const CellActorPosition sBattlePartyListForgetAndPPRestoreStatusPosition = { 0xc6, 0x14 };
static const CellActorPosition sBattlePartyListConfirmForgetPokemonPosition = { 0x18, 0x0c };
static const CellActorPosition sBattlePartyListSummaryPokemonPosition = { 0x18, 0x0c };
static const CellActorPosition sBattlePartyListForgetAndPPRestorePokemonPosition = { 0x18, 0x0c };
static const CellActorPosition sBattlePartyListConfirmForgetStatusPosition = { 0xc6, 0x14 };
static const CellActorPosition sBattlePartyListConfirmForgetMoveTypePosition = { 0x88, 0x28 };
static const CellActorPosition sBattlePartyListSelectedPokemonPosition = { 0x80, 0x48 };
static const CellActorPosition sBattlePartyListMoveInfoCategoryPosition = { 0x18, 0x50 };
static const CellActorPosition sBattlePartyListSummaryHeldItemPosition = { 0x14, 0x84 };
static const CellActorPosition sBattlePartyListSummaryHpBarPosition = { 0xdf, 0x34 };
static const CellActorPosition sBattlePartyListMovesPokemonPosition = { 0x18, 0x0c };
static const CellActorPosition sBattlePartyListMovesStatusPosition = { 0xc6, 0x14 };
static const CellActorPosition sBattlePartyListSummaryStatusPosition = { 0xc6, 0x14 };
static const CellActorPosition sBattlePartyListMoveInfoPokemonPosition = { 0x18, 0x0c };
static const CellActorPosition sBattlePartyListMoveInfoStatusPosition = { 0xc6, 0x14 };
static const CellActorPosition sBattlePartyListConfirmForgetCategoryPosition = { 0x18, 0x50 };
static const CellActorPosition sBattlePartyListMoveInfoMoveTypePosition = { 0x88, 0x28 };
static const CellActorPosition sBattlePartyListMoveInfoPokemonTypePositions[2] = { { 0x82, 0x10 }, { 0xa4, 0x10 } };
static const CellActorPosition sBattlePartyListConfirmForgetPokemonTypePositions[2] = { { 0x82, 0x10 },
                                                                                        { 0xa4, 0x10 } };
static const CellActorPosition sBattlePartyListSummaryPokemonTypePositions[2] = { { 0x82, 0x10 }, { 0xa4, 0x10 } };
static const CellActorPosition sBattlePartyListMovesPokemonTypePositions[2] = { { 0x82, 0x10 }, { 0xa4, 0x10 } };
static const CellActorPosition sBattlePartyListForgetAndPPRestorePokemonTypePositions[2] = { { 0x82, 0x10 },
                                                                                             { 0xa4, 0x10 } };
static const CellActorPosition sBattlePartyListMoveListTypePositions[5] = {
    { 0x1e, 0x50 }, { 0x9e, 0x50 }, { 0x1e, 0x80 }, { 0x9e, 0x80 }, { 0x5e, 0xb0 }
};
static const CellActorPosition sBattlePartyListPartyStatusPositions[6] = { { 0x1c, 0x28 }, { 0x9c, 0x30 },
                                                                           { 0x1c, 0x58 }, { 0x9c, 0x60 },
                                                                           { 0x1c, 0x88 }, { 0x9c, 0x90 } };
static const CellActorPosition sBattlePartyListPartyPokemonPositions[6] = { { 0x10, 0x10 }, { 0x90, 0x18 },
                                                                            { 0x10, 0x40 }, { 0x90, 0x48 },
                                                                            { 0x10, 0x70 }, { 0x90, 0x78 } };
static const CellActorPosition sBattlePartyListPartyHpBarPositions[6] = { { 0x57, 0x1c }, { 0xd7, 0x24 },
                                                                          { 0x57, 0x4c }, { 0xd7, 0x54 },
                                                                          { 0x57, 0x7c }, { 0xd7, 0x84 } };

static const BattlePartyListActorSetup sBattlePartyListActorSetups[41] = {
    { 7, 2, 2, 1, 0 },  { 7, 2, 2, 1, 0 },  { 7, 2, 2, 1, 0 },  { 7, 2, 2, 1, 0 },  { 7, 2, 2, 1, 0 },
    { 7, 2, 2, 1, 0 },  { 7, 2, 2, 1, 0 },  { 0, 0, 0, 1, 1 },  { 1, 0, 0, 1, 1 },  { 2, 0, 0, 1, 1 },
    { 3, 0, 0, 1, 1 },  { 4, 0, 0, 1, 1 },  { 5, 0, 0, 1, 1 },  { 6, 1, 1, 1, 1 },  { 6, 1, 1, 1, 1 },
    { 6, 1, 1, 1, 1 },  { 6, 1, 1, 1, 1 },  { 6, 1, 1, 1, 1 },  { 6, 1, 1, 1, 1 },  { 25, 5, 5, 2, 0 },
    { 25, 5, 5, 2, 0 }, { 25, 5, 5, 2, 0 }, { 25, 5, 5, 2, 0 }, { 25, 5, 5, 2, 0 }, { 25, 5, 5, 2, 0 },
    { 8, 3, 3, 1, 0 },  { 9, 3, 3, 1, 0 },  { 10, 3, 3, 1, 0 }, { 11, 3, 3, 1, 0 }, { 12, 3, 3, 1, 0 },
    { 13, 3, 3, 1, 0 }, { 14, 3, 3, 1, 0 }, { 15, 3, 3, 1, 0 }, { 16, 3, 3, 1, 0 }, { 17, 3, 3, 1, 0 },
    { 18, 3, 3, 1, 0 }, { 19, 3, 3, 1, 0 }, { 20, 3, 3, 1, 0 }, { 21, 3, 3, 1, 0 }, { 22, 3, 3, 1, 0 },
    { 23, 3, 3, 1, 0 },
};

void BattlePartyListObj_Init(BPlistWork *wk) {
    BattlePartyListObj_ClearResources(wk);
    BattlePartyListObj_LoadPokemonIconResource(wk);
    BattlePartyListObj_LoadStatusIconResource(wk);
    BattlePartyListObj_LoadItemIconResource(wk);
    BattlePartyListObj_LoadTypeIconResource(wk);
    BattlePartyListObj_LoadCursorResource(wk);
    BattlePartyListObj_LoadHpBarResource(wk);
    BattlePartyListObj_CreateActors(wk);
    BattlePartyListObj_InitCursor(wk);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void BattlePartyListObj_ClearResources(BPlistWork *wk) {
    u32 i;

    for (i = 0; i < NELEMS(wk->charResource); i++) {
        wk->charResource[i] = -1;
    }
    for (i = 0; i < NELEMS(wk->plttResource); i++) {
        wk->plttResource[i] = -1;
    }
    for (i = 0; i < NELEMS(wk->cellResource); i++) {
        wk->cellResource[i] = -1;
    }
}

static void BattlePartyListObj_LoadPokemonIconResource(BPlistWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, HEAPID_TAIL(wk->param->heapId));
    u32 *res = wk->charResource;
    u16 i;

    for (i = 0; i < 6; i++) {
        if (wk->pokemon[i].species != 0) {
            res[i] = CellActorSystem_LoadChars(arc, PokemonIcon_GetFileOfPkm(PokemonParty_ToBoxPkm(wk->pokemon[i].pkm)),
                                               FALSE, CELL_ACTOR_VRAM_SUB, wk->param->heapId);
        } else {
            res[i] = CellActorSystem_LoadChars(arc, PokemonParty_GetIconIndex(0, 0, 0, FALSE), FALSE,
                                               CELL_ACTOR_VRAM_SUB, wk->param->heapId);
        }
    }
    wk->plttResource[0] =
        CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), CELL_ACTOR_VRAM_SUB, 0, wk->param->heapId);
    wk->cellResource[0] = CellActorSystem_LoadCellAnims(arc, PokemonIcon_GetCellFile_Sub(), getOBJTileMapping_SubEng(),
                                                        wk->param->heapId);
    GFL_ArcToolFree(arc);
}

static void BattlePartyListObj_LoadStatusIconResource(BPlistWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, HEAPID_TAIL(wk->param->heapId));

    wk->charResource[6] = CellActorSystem_LoadChars(arc, 12, FALSE, CELL_ACTOR_VRAM_SUB, wk->param->heapId);
    wk->plttResource[1] = CellActorSystem_LoadPltt(arc, 11, CELL_ACTOR_VRAM_SUB, 0x60, wk->param->heapId);
    wk->cellResource[1] = CellActorSystem_LoadCellAnims(arc, 13, 16, wk->param->heapId);
    GFL_ArcToolFree(arc);
}

static void BattlePartyListObj_LoadTypeIconResource(BPlistWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, HEAPID_TAIL(wk->param->heapId));
    u32 i;

    wk->plttResource[3] = CellActorSystem_LoadPltt(arc, 33, CELL_ACTOR_VRAM_SUB, 0xa0, wk->param->heapId);
    wk->cellResource[3] = CellActorSystem_LoadCellAnims(arc, 59, 62, wk->param->heapId);
    for (i = 8; i <= 21; i++) {
        wk->charResource[i] = CellActorSystem_LoadChars(arc, AppMenuCommon_GetTypeIconCharFile(0), FALSE,
                                                        CELL_ACTOR_VRAM_SUB, wk->param->heapId);
    }
    wk->charResource[22] = CellActorSystem_LoadChars(arc, AppMenuCommon_GetCategoryIconCharFile(0), FALSE,
                                                     CELL_ACTOR_VRAM_SUB, wk->param->heapId);
    wk->charResource[23] = CellActorSystem_LoadChars(arc, AppMenuCommon_GetCategoryIconCharFile(0), FALSE,
                                                     CELL_ACTOR_VRAM_SUB, wk->param->heapId);
    GFL_ArcToolFree(arc);
}

static void BattlePartyListObj_LoadItemIconResource(BPlistWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, HEAPID_TAIL(wk->param->heapId));

    wk->charResource[7] = CellActorSystem_LoadChars(arc, 65, FALSE, CELL_ACTOR_VRAM_SUB, wk->param->heapId);
    wk->plttResource[2] = CellActorSystem_LoadPltt(arc, 66, CELL_ACTOR_VRAM_SUB, 0x80, wk->param->heapId);
    wk->cellResource[2] = CellActorSystem_LoadCellAnims(arc, 67, 70, wk->param->heapId);
    GFL_ArcToolFree(arc);
}

static void BattlePartyListObj_LoadCursorResource(BPlistWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_BTLV, HEAPID_TAIL(wk->param->heapId));

    wk->charResource[24] = CellActorSystem_LoadChars(arc, 424, FALSE, CELL_ACTOR_VRAM_SUB, wk->param->heapId);
    wk->plttResource[4] = CellActorSystem_LoadPlttRange(arc, 421, CELL_ACTOR_VRAM_SUB, 0x100, 4, 1, wk->param->heapId);
    wk->cellResource[4] = CellActorSystem_LoadCellAnims(arc, 425, 426, wk->param->heapId);
    GFL_ArcToolFree(arc);
}

static void BattlePartyListObj_LoadHpBarResource(BPlistWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_TAIL(wk->param->heapId));

    wk->charResource[25] = CellActorSystem_LoadChars(arc, AppMenuCommon_GetHpBarCharFile(0), FALSE, CELL_ACTOR_VRAM_SUB,
                                                     wk->param->heapId);
    wk->plttResource[5] = CellActorSystem_LoadPltt(arc, AppMenuCommon_GetHpBarPaletteFile(), CELL_ACTOR_VRAM_SUB, 0x120,
                                                   wk->param->heapId);
    wk->cellResource[5] = CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetHpBarCellFile(0),
                                                        AppMenuCommon_GetHpBarAnimFile(0), wk->param->heapId);
    GFL_ArcToolFree(arc);
}

static CellActor *BattlePartyListObj_CreateActor(BPlistWork *wk, const BattlePartyListActorSetup *data) {
    CellActorSetup setup;

    setup.x = 0;
    setup.y = 0;
    setup.sequence = 0;
    setup.priority = data->priority;
    setup.bgPriority = data->bgPriority;
    return CellActor_Create(wk->actorUnit, wk->charResource[data->chars], wk->plttResource[data->palette],
                            wk->cellResource[data->cellAnims], &setup, CELL_ACTOR_SURFACE_SUB, wk->param->heapId);
}

static void BattlePartyListObj_CreateActors(BPlistWork *wk) {
    u32 i;

    wk->actorUnit = CellActorUnit_Create(45, 0, HEAPID_TAIL(wk->param->heapId));
    for (i = 0; i < NELEMS(wk->actors); i++) {
        wk->actors[i] = BattlePartyListObj_CreateActor(wk, &sBattlePartyListActorSetups[i]);
    }
    GFL_NetSetIconScreen(FALSE, wk->param->heapId);
    PaletteFade_LoadFromVRAM(wk->paletteFade, PALFADE_VRAM_SUB_OBJ, 0, 0x1e0);
    BattlePartyListObj_SetPokemonIconPalettes(wk);
}

void BattlePartyListObj_Exit(BPlistWork *wk) {
    u32 i;

    for (i = 0; i < NELEMS(wk->actors); i++) {
        CellActor_Delete(wk->actors[i]);
    }
    BattleAppCursor_DeleteActors(wk->cursor);
    for (i = 0; i < NELEMS(wk->charResource); i++) {
        CellActorSystem_FreeChars(wk->charResource[i]);
    }
    for (i = 0; i < NELEMS(wk->plttResource); i++) {
        CellActorSystem_FreePltt(wk->plttResource[i]);
    }
    for (i = 0; i < NELEMS(wk->cellResource); i++) {
        CellActorSystem_FreeCellAnims(wk->cellResource[i]);
    }
    CellActorUnit_Delete(wk->actorUnit);
}

static void BattlePartyListObj_ShowAt(CellActor *actor, const CellActorPosition *pos) {
    CellActor_SetVisible(actor, TRUE);
    CellActor_SetSurfacePosition(actor, pos, CELL_ACTOR_SURFACE_SUB);
}

static void BattlePartyListObj_SetPokemonIconPalettes(BPlistWork *wk) {
    s16 i;

    for (i = 0; i < 6; i++) {
        if (wk->pokemon[i].species != 0) {
            CellActor_SetPalette(wk->pokemonIcons[i],
                                 PokemonIcon_GetPalette(wk->pokemon[i].species, wk->pokemon[i].form, wk->pokemon[i].sex,
                                                        wk->pokemon[i].isEgg),
                                 1);
        }
    }
}

static void BattlePartyListObj_LoadTypeIcon(BPlistWork *wk, CellActor *actor, u32 chars, u32 type) {
    NNSG2dCharacterData *charData;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, HEAPID_TAIL(wk->param->heapId));
    void *file = GFL_G2DIOReadOBJNCGRArc(arc, AppMenuCommon_GetTypeIconCharFile(type), FALSE, &charData,
                                         HEAPID_TAIL(wk->param->heapId));

    CellActorSystem_ReplaceCharData(wk->charResource[chars], charData);
    GFL_HeapFree(file);
    GFL_ArcToolFree(arc);
    CellActor_SetPalette(actor, AppMenuCommon_GetTypeIconPaletteIndex(type), 1);
}

static void BattlePartyListObj_LoadCategoryIcon(BPlistWork *wk, u32 actor, u32 chars, u32 category) {
    NNSG2dCharacterData *charData;
    ArcTool *arc;
    void *file;

    actor += wk->categoryIconBuf;
    chars += wk->categoryIconBuf;
    arc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, HEAPID_TAIL(wk->param->heapId));
    file = GFL_G2DIOReadOBJNCGRArc(arc, AppMenuCommon_GetCategoryIconCharFile(category), FALSE, &charData,
                                   HEAPID_TAIL(wk->param->heapId));
    CellActorSystem_ReplaceCharData(wk->charResource[chars], charData);
    GFL_HeapFree(file);
    GFL_ArcToolFree(arc);
    CellActor_SetPalette(wk->actors[actor], AppMenuCommon_GetCategoryIconPaletteIndex(category), 1);
    wk->categoryIconBuf ^= 1;
}

static void BattlePartyListObj_ShowStatusIcon(u8 status, CellActor *actor, const CellActorPosition *pos) {
    if (status == APP_STATUS_ICON_NONE) {
        CellActor_SetSurfacePosition(actor, pos, CELL_ACTOR_SURFACE_SUB);
        return;
    }
    CellActor_SetSequence(actor, status);
    BattlePartyListObj_ShowAt(actor, pos);
}

static void BattlePartyListObj_ShowPokemonTypes(BPlistWork *wk, BPlistPokemon *pkm, const CellActorPosition *pos) {
    unsigned int actor;
    u32 chars;

    if (wk->pokemonTypeIconBuf == 0) {
        actor = BATTLE_PARTY_LIST_ACTOR_POKEMON_TYPE;
        chars = 8;
    } else {
        actor = BATTLE_PARTY_LIST_ACTOR_POKEMON_TYPE + 2;
        chars = 10;
    }
    BattlePartyListObj_LoadTypeIcon(wk, wk->actors[actor], chars, pkm->type1);
    BattlePartyListObj_ShowAt(wk->actors[actor], &pos[0]);
    if (pkm->type1 != pkm->type2) {
        BattlePartyListObj_LoadTypeIcon(wk, wk->actors[actor + 1], chars + 1, pkm->type2);
        BattlePartyListObj_ShowAt(wk->actors[actor + 1], &pos[1]);
    }
    wk->pokemonTypeIconBuf ^= 1;
}

static void BattlePartyListObj_ShowItemIcon(u16 item, CellActor *actor, const CellActorPosition *pos) {
    if (item == 0) {
        CellActor_SetSurfacePosition(actor, pos, CELL_ACTOR_SURFACE_SUB);
        return;
    }
    if (PML_ItemIsMail(item) == TRUE) {
        CellActor_SetSequence(actor, 1);
    } else {
        CellActor_SetSequence(actor, 0);
    }
    BattlePartyListObj_ShowAt(actor, pos);
}

void BattlePartyListObj_SetPage(BPlistWork *wk, u8 page) {
    u32 i;

    for (i = 0; i < NELEMS(wk->actors); i++) {
        CellActor_SetVisible(wk->actors[i], FALSE);
    }
    switch (page) {
    case BATTLE_PARTY_LIST_PAGE_PARTY:
    case BATTLE_PARTY_LIST_PAGE_SWITCH_POSITION:
        BattlePartyListObj_ShowList(wk);
        break;
    case BATTLE_PARTY_LIST_PAGE_SELECTED:
        BattlePartyListObj_ShowSelectedPage(wk);
        break;
    case BATTLE_PARTY_LIST_PAGE_SUMMARY:
        BattlePartyListObj_ShowSummaryPage(wk);
        break;
    case BATTLE_PARTY_LIST_PAGE_MOVES:
        BattlePartyListObj_ShowMovesPage(wk);
        break;
    case BATTLE_PARTY_LIST_PAGE_MOVE_INFO:
        BattlePartyListObj_ShowMoveInfoPage(wk);
        break;
    case BATTLE_PARTY_LIST_PAGE_PP_RESTORE:
        BattlePartyListObj_ShowPPRestorePage(wk);
        break;
    case BATTLE_PARTY_LIST_PAGE_FORGET_MOVE:
        BattlePartyListObj_ShowForgetMovePage(wk);
        break;
    case BATTLE_PARTY_LIST_PAGE_CONFIRM_FORGET:
        BattlePartyListObj_ShowConfirmForgetPage(wk);
        break;
    }
}

static void BattlePartyListObj_ShowList(BPlistWork *wk) {
    s16 i;

    for (i = 0; i < 6; i++) {
        u8 slot = BattlePartyListMain_GetPartySlot(wk, i);
        if (wk->pokemon[slot].species != 0) {
            CellActorPosition pos;
            BattlePartyListObj_ShowAt(wk->actors[BATTLE_PARTY_LIST_ACTOR_POKEMON + slot],
                                      &sBattlePartyListPartyPokemonPositions[i]);
            BattlePartyListObj_ShowStatusIcon(wk->pokemon[slot].status,
                                              wk->actors[BATTLE_PARTY_LIST_ACTOR_STATUS + slot],
                                              &sBattlePartyListPartyStatusPositions[i]);
            if (!wk->pokemon[slot].isEgg) {
                BattlePartyListObj_ShowAt(wk->actors[BATTLE_PARTY_LIST_ACTOR_HP_BAR + slot],
                                          &sBattlePartyListPartyHpBarPositions[i]);
            }
            pos = sBattlePartyListPartyPokemonPositions[i];
            pos.x += 8;
            pos.y += 8;
            BattlePartyListObj_ShowItemIcon(wk->pokemon[slot].item, wk->actors[BATTLE_PARTY_LIST_ACTOR_ITEM + slot],
                                            &pos);
        }
    }
}

static void BattlePartyListObj_ShowSelectedPage(BPlistWork *wk) {
    u8 slot = BattlePartyListMain_GetPartySlot(wk, wk->param->partyIndex);
    CellActorPosition pos = sBattlePartyListSelectedPokemonPosition;

    BattlePartyListObj_ShowAt(wk->pokemonIcons[slot], &pos);
    pos.x += 8;
    pos.y += 8;
    BattlePartyListObj_ShowItemIcon(wk->pokemon[slot].item, wk->itemIcons[slot], &pos);
}

static void BattlePartyListObj_ShowSummaryPage(BPlistWork *wk) {
    u8 slot = BattlePartyListMain_GetPartySlot(wk, wk->param->partyIndex);
    BPlistPokemon *pkm = &wk->pokemon[slot];
    CellActorPosition pos = sBattlePartyListSummaryPokemonPosition;

    BattlePartyListObj_ShowAt(wk->pokemonIcons[slot], &pos);
    BattlePartyListObj_ShowStatusIcon(pkm->status, wk->statusIcons[slot], &sBattlePartyListSummaryStatusPosition);
    BattlePartyListObj_ShowPokemonTypes(wk, pkm, sBattlePartyListSummaryPokemonTypePositions);
    pos.x += 8;
    pos.y += 8;
    BattlePartyListObj_ShowItemIcon(pkm->item, wk->itemIcons[slot], &pos);
    BattlePartyListObj_ShowItemIcon(pkm->item, wk->itemIcons[6], &sBattlePartyListSummaryHeldItemPosition);
    BattlePartyListObj_ShowAt(wk->hpBarActors[0], &sBattlePartyListSummaryHpBarPosition);
}

static void BattlePartyListObj_ShowMovesPage(BPlistWork *wk) {
    u8 slot = BattlePartyListMain_GetPartySlot(wk, wk->param->partyIndex);
    BPlistPokemon *pkm = &wk->pokemon[slot];
    CellActorPosition pos = sBattlePartyListMovesPokemonPosition;

    BattlePartyListObj_ShowAt(wk->pokemonIcons[slot], &pos);
    BattlePartyListObj_ShowStatusIcon(pkm->status, wk->statusIcons[slot], &sBattlePartyListMovesStatusPosition);
    BattlePartyListObj_ShowPokemonTypes(wk, pkm, sBattlePartyListMovesPokemonTypePositions);
    pos.x += 8;
    pos.y += 8;
    BattlePartyListObj_ShowItemIcon(pkm->item, wk->itemIcons[slot], &pos);
    BattlePartyListObj_ShowMoveTypes(wk);
}

static void BattlePartyListObj_ShowMoveInfoPage(BPlistWork *wk) {
    u8 slot = BattlePartyListMain_GetPartySlot(wk, wk->param->partyIndex);
    BPlistPokemon *pkm = &wk->pokemon[slot];
    CellActorPosition pos = sBattlePartyListMoveInfoPokemonPosition;

    BattlePartyListObj_ShowAt(wk->pokemonIcons[slot], &pos);
    BattlePartyListObj_ShowStatusIcon(pkm->status, wk->statusIcons[slot], &sBattlePartyListMoveInfoStatusPosition);
    BattlePartyListObj_ShowPokemonTypes(wk, pkm, sBattlePartyListMoveInfoPokemonTypePositions);
    pos.x += 8;
    pos.y += 8;
    BattlePartyListObj_ShowItemIcon(pkm->item, wk->itemIcons[slot], &pos);
    if (wk->typeIconBuf == 0) {
        BattlePartyListObj_ShowAt(wk->actors[BATTLE_PARTY_LIST_ACTOR_MOVE_TYPE + 5 + wk->param->slot],
                                  &sBattlePartyListMoveInfoMoveTypePosition);
    } else {
        BattlePartyListObj_ShowAt(wk->actors[BATTLE_PARTY_LIST_ACTOR_MOVE_TYPE + wk->param->slot],
                                  &sBattlePartyListMoveInfoMoveTypePosition);
    }
    if (wk->categoryIconBuf == 0) {
        BattlePartyListObj_ShowAt(wk->categoryIcons[0], &sBattlePartyListMoveInfoCategoryPosition);
    } else {
        BattlePartyListObj_ShowAt(wk->categoryIcons[1], &sBattlePartyListMoveInfoCategoryPosition);
    }
    BattlePartyListObj_LoadCategoryIcon(wk, BATTLE_PARTY_LIST_ACTOR_CATEGORY, 22, pkm->moves[wk->param->slot].category);
}

static void BattlePartyListObj_ShowForgetMovePage(BPlistWork *wk) {
    u8 slot = BattlePartyListMain_GetPartySlot(wk, wk->param->partyIndex);
    BPlistPokemon *pkm = &wk->pokemon[slot];
    CellActorPosition pos = sBattlePartyListForgetAndPPRestorePokemonPosition;

    BattlePartyListObj_ShowAt(wk->pokemonIcons[slot], &pos);
    BattlePartyListObj_ShowStatusIcon(pkm->status, wk->statusIcons[slot],
                                      &sBattlePartyListForgetAndPPRestoreStatusPosition);
    BattlePartyListObj_ShowPokemonTypes(wk, pkm, sBattlePartyListForgetAndPPRestorePokemonTypePositions);
    pos.x += 8;
    pos.y += 8;
    BattlePartyListObj_ShowItemIcon(pkm->item, wk->itemIcons[slot], &pos);
    BattlePartyListObj_ShowMoveTypes(wk);
}

static void BattlePartyListObj_ShowConfirmForgetPage(BPlistWork *wk) {
    u8 slot = BattlePartyListMain_GetPartySlot(wk, wk->param->partyIndex);
    BPlistPokemon *pkm = &wk->pokemon[slot];
    CellActorPosition pos = sBattlePartyListConfirmForgetPokemonPosition;

    BattlePartyListObj_ShowAt(wk->pokemonIcons[slot], &pos);
    BattlePartyListObj_ShowStatusIcon(pkm->status, wk->statusIcons[slot], &sBattlePartyListConfirmForgetStatusPosition);
    BattlePartyListObj_ShowPokemonTypes(wk, pkm, sBattlePartyListConfirmForgetPokemonTypePositions);
    pos.x += 8;
    pos.y += 8;
    BattlePartyListObj_ShowItemIcon(pkm->item, wk->itemIcons[slot], &pos);
    if (wk->typeIconBuf == 0) {
        BattlePartyListObj_ShowAt(wk->actors[BATTLE_PARTY_LIST_ACTOR_MOVE_TYPE + 5 + wk->param->slot],
                                  &sBattlePartyListConfirmForgetMoveTypePosition);
    } else {
        BattlePartyListObj_ShowAt(wk->actors[BATTLE_PARTY_LIST_ACTOR_MOVE_TYPE + wk->param->slot],
                                  &sBattlePartyListConfirmForgetMoveTypePosition);
    }
    if (wk->categoryIconBuf == 0) {
        BattlePartyListObj_ShowAt(wk->categoryIcons[0], &sBattlePartyListConfirmForgetCategoryPosition);
    } else {
        BattlePartyListObj_ShowAt(wk->categoryIcons[1], &sBattlePartyListConfirmForgetCategoryPosition);
    }
    if (wk->param->slot < 4) {
        BattlePartyListObj_LoadCategoryIcon(wk, BATTLE_PARTY_LIST_ACTOR_CATEGORY, 22,
                                            pkm->moves[wk->param->slot].category);
    } else {
        BattlePartyListObj_LoadCategoryIcon(wk, BATTLE_PARTY_LIST_ACTOR_CATEGORY, 22,
                                            PML_MoveGetParam(wk->param->move, MOVE_PARAM_CATEGORY));
    }
}

static void BattlePartyListObj_ShowPPRestorePage(BPlistWork *wk) {
    u8 slot = BattlePartyListMain_GetPartySlot(wk, wk->param->partyIndex);
    BPlistPokemon *pkm = &wk->pokemon[slot];
    CellActorPosition pos = sBattlePartyListForgetAndPPRestorePokemonPosition;

    BattlePartyListObj_ShowAt(wk->pokemonIcons[slot], &pos);
    BattlePartyListObj_ShowStatusIcon(pkm->status, wk->statusIcons[slot],
                                      &sBattlePartyListForgetAndPPRestoreStatusPosition);
    BattlePartyListObj_ShowPokemonTypes(wk, pkm, sBattlePartyListForgetAndPPRestorePokemonTypePositions);
    pos.x += 8;
    pos.y += 8;
    BattlePartyListObj_ShowItemIcon(pkm->item, wk->itemIcons[slot], &pos);
    BattlePartyListObj_ShowMoveTypes(wk);
}

void BattlePartyListObj_ShowMoveTypes(BPlistWork *wk) {
    BPlistPokemon *pkm;
    u8 chars;
    u8 actor;
    u32 i;

    pkm = &wk->pokemon[BattlePartyListMain_GetPartySlot(wk, wk->param->partyIndex)];
    if (wk->typeIconBuf == 0) {
        actor = BATTLE_PARTY_LIST_ACTOR_MOVE_TYPE;
        chars = 12;
    } else {
        actor = BATTLE_PARTY_LIST_ACTOR_MOVE_TYPE + 5;
        chars = 17;
    }
    for (i = 0; i < 4; i++) {
        if (pkm->moves[i].move != 0) {
            BattlePartyListObj_LoadTypeIcon(wk, wk->actors[actor + i], chars + i, pkm->moves[i].type);
            BattlePartyListObj_ShowAt(wk->actors[actor + i], &sBattlePartyListMoveListTypePositions[i]);
        }
    }
    if (wk->param->move != 0 && wk->param->mode == BATTLE_PARTY_LIST_MODE_FORGET_MOVE) {
        BattlePartyListObj_LoadTypeIcon(wk, wk->actors[actor + i], chars + i,
                                        PML_MoveGetParam(wk->param->move, MOVE_PARAM_TYPE));
        BattlePartyListObj_ShowAt(wk->actors[actor + i], &sBattlePartyListMoveListTypePositions[i]);
    }
    wk->typeIconBuf ^= 1;
}

static void BattlePartyListObj_ChangeAnim(CellActor *actor, u16 sequence) {
    if (sequence != CellActor_GetSequence(actor)) {
        CellActor_SetAnimTime(actor, 0);
        CellActor_SetSequence(actor, sequence);
    }
}

static u16 BattlePartyListObj_GetPokemonIconAnim(BPlistPokemon *pkm) {
    if (pkm->hp == 0) {
        return 0;
    }
    if (pkm->status != APP_STATUS_ICON_NONE && pkm->status != APP_STATUS_ICON_FAINTED) {
        return 5;
    }
    if (pkm->hp == pkm->maxHp) {
        return 1;
    }
    switch (HPGauge_GetColor(pkm->hp, pkm->maxHp)) {
    case HP_GAUGE_COLOR_GREEN:
        return 2;
    case HP_GAUGE_COLOR_YELLOW:
        return 3;
    case HP_GAUGE_COLOR_RED:
        return 4;
    }
    return 0;
}

void BattlePartyListObj_UpdatePokemonIconAnims(BPlistWork *wk) {
    u16 i;

    for (i = 0; i < 6; i++) {
        u8 slot = BattlePartyListMain_GetPartySlot(wk, i);
        if (wk->pokemon[slot].species != 0) {
            u16 seq = BattlePartyListObj_GetPokemonIconAnim(&wk->pokemon[slot]);
            BattlePartyListObj_ChangeAnim(wk->pokemonIcons[slot], seq);
            CellActor_SetAnimSpeed(wk->pokemonIcons[slot], FX32_ONE);
        }
    }
}

static void BattlePartyListObj_InitCursor(BPlistWork *wk) {
    BattleAppCursor_CreateActors(wk->cursor, wk->actorUnit, wk->charResource[24], wk->plttResource[4],
                                 wk->cellResource[4]);
    BattleAppCursor_SetVisible(wk->cursor, FALSE);
}

void BattlePartyListObj_MovePlate(BPlistWork *wk, int pos, s16 dx) {
    u8 slot = BattlePartyListMain_GetPartySlot(wk, pos);
    CellActorPosition p;

    CellActor_GetSurfacePosition(wk->itemIcons[slot], &p, CELL_ACTOR_SURFACE_SUB);
    p.x += dx;
    CellActor_SetSurfacePosition(wk->itemIcons[slot], &p, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(wk->pokemonIcons[slot], &p, CELL_ACTOR_SURFACE_SUB);
    p.x += dx;
    CellActor_SetSurfacePosition(wk->pokemonIcons[slot], &p, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(wk->statusIcons[slot], &p, CELL_ACTOR_SURFACE_SUB);
    p.x += dx;
    CellActor_SetSurfacePosition(wk->statusIcons[slot], &p, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(wk->hpBarActors[slot], &p, CELL_ACTOR_SURFACE_SUB);
    p.x += dx;
    CellActor_SetSurfacePosition(wk->hpBarActors[slot], &p, CELL_ACTOR_SURFACE_SUB);
}

void BattlePartyListObj_SwapPlates(BPlistWork *wk, int positionA, int positionB) {
    u8 slotA = BattlePartyListMain_GetPartySlot(wk, positionA);
    u8 slotB = BattlePartyListMain_GetPartySlot(wk, positionB);
    CellActorPosition a;
    CellActorPosition b;

    CellActor_GetSurfacePosition(wk->itemIcons[slotA], &a, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(wk->itemIcons[slotB], &b, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetSurfacePosition(wk->itemIcons[slotA], &b, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetSurfacePosition(wk->itemIcons[slotB], &a, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(wk->pokemonIcons[slotA], &a, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(wk->pokemonIcons[slotB], &b, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetSurfacePosition(wk->pokemonIcons[slotA], &b, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetSurfacePosition(wk->pokemonIcons[slotB], &a, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(wk->statusIcons[slotA], &a, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(wk->statusIcons[slotB], &b, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetSurfacePosition(wk->statusIcons[slotA], &b, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetSurfacePosition(wk->statusIcons[slotB], &a, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(wk->hpBarActors[slotA], &a, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(wk->hpBarActors[slotB], &b, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetSurfacePosition(wk->hpBarActors[slotA], &b, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetSurfacePosition(wk->hpBarActors[slotB], &a, CELL_ACTOR_SURFACE_SUB);
}
