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

static void BattlePartyListObj_ClearResources(BattlePartyListWork *work);
static void BattlePartyListObj_LoadPokemonIconResource(BattlePartyListWork *work);
static void BattlePartyListObj_LoadStatusIconResource(BattlePartyListWork *work);
static void BattlePartyListObj_LoadTypeIconResource(BattlePartyListWork *work);
static void BattlePartyListObj_LoadItemIconResource(BattlePartyListWork *work);
static void BattlePartyListObj_LoadCursorResource(BattlePartyListWork *work);
static void BattlePartyListObj_LoadHpBarResource(BattlePartyListWork *work);
static CellActor *BattlePartyListObj_CreateActor(BattlePartyListWork *work, const BattlePartyListActorSetup *data);
static void BattlePartyListObj_CreateActors(BattlePartyListWork *work);
static void BattlePartyListObj_ShowAt(CellActor *actor, const CellActorPosition *pos);
static void BattlePartyListObj_SetPokemonIconPalettes(BattlePartyListWork *work);
static void BattlePartyListObj_LoadTypeIcon(BattlePartyListWork *work, CellActor *actor, u32 chars, u32 type);
static void BattlePartyListObj_LoadCategoryIcon(BattlePartyListWork *work, u32 actor, u32 chars, u32 category);
static void BattlePartyListObj_ShowStatusIcon(u8 status, CellActor *actor, const CellActorPosition *pos);
static void BattlePartyListObj_ShowPokemonTypes(BattlePartyListWork *work, BattlePartyListPokemon *pkm,
                                                const CellActorPosition *pos);
static void BattlePartyListObj_ShowItemIcon(u16 item, CellActor *actor, const CellActorPosition *pos);
static void BattlePartyListObj_ShowList(BattlePartyListWork *work);
static void BattlePartyListObj_ShowSelectedPage(BattlePartyListWork *work);
static void BattlePartyListObj_ShowSummaryPage(BattlePartyListWork *work);
static void BattlePartyListObj_ShowMovesPage(BattlePartyListWork *work);
static void BattlePartyListObj_ShowMoveInfoPage(BattlePartyListWork *work);
static void BattlePartyListObj_ShowForgetMovePage(BattlePartyListWork *work);
static void BattlePartyListObj_ShowConfirmForgetPage(BattlePartyListWork *work);
static void BattlePartyListObj_ShowPPRestorePage(BattlePartyListWork *work);
static void BattlePartyListObj_ChangeAnim(CellActor *actor, u16 sequence);
static u16 BattlePartyListObj_GetPokemonIconAnim(BattlePartyListPokemon *pkm);
static void BattlePartyListObj_InitCursor(BattlePartyListWork *work);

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

void BattlePartyListObj_Init(BattlePartyListWork *work) {
    BattlePartyListObj_ClearResources(work);
    BattlePartyListObj_LoadPokemonIconResource(work);
    BattlePartyListObj_LoadStatusIconResource(work);
    BattlePartyListObj_LoadItemIconResource(work);
    BattlePartyListObj_LoadTypeIconResource(work);
    BattlePartyListObj_LoadCursorResource(work);
    BattlePartyListObj_LoadHpBarResource(work);
    BattlePartyListObj_CreateActors(work);
    BattlePartyListObj_InitCursor(work);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void BattlePartyListObj_ClearResources(BattlePartyListWork *work) {
    u32 i;

    for (i = 0; i < NELEMS(work->charResource); i++) {
        work->charResource[i] = -1;
    }
    for (i = 0; i < NELEMS(work->plttResource); i++) {
        work->plttResource[i] = -1;
    }
    for (i = 0; i < NELEMS(work->cellResource); i++) {
        work->cellResource[i] = -1;
    }
}

static void BattlePartyListObj_LoadPokemonIconResource(BattlePartyListWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, HEAPID_TAIL(work->param->heapId));
    u32 *res = work->charResource;
    u16 i;

    for (i = 0; i < PARTY_SIZE; i++) {
        if (work->pokemon[i].species != 0) {
            res[i] =
                CellActorSystem_LoadChars(arc, PokemonIcon_GetFileOfPkm(PokemonParty_ToBoxPkm(work->pokemon[i].pkm)),
                                          FALSE, CELL_ACTOR_VRAM_SUB, work->param->heapId);
        } else {
            res[i] = CellActorSystem_LoadChars(arc, PokemonParty_GetIconIndex(0, 0, 0, FALSE), FALSE,
                                               CELL_ACTOR_VRAM_SUB, work->param->heapId);
        }
    }
    work->plttResource[0] =
        CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), CELL_ACTOR_VRAM_SUB, 0, work->param->heapId);
    work->cellResource[0] = CellActorSystem_LoadCellAnims(arc, PokemonIcon_GetCellFile_Sub(),
                                                          getOBJTileMapping_SubEng(), work->param->heapId);
    GFL_ArcToolFree(arc);
}

static void BattlePartyListObj_LoadStatusIconResource(BattlePartyListWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, HEAPID_TAIL(work->param->heapId));

    work->charResource[6] = CellActorSystem_LoadChars(arc, 12, FALSE, CELL_ACTOR_VRAM_SUB, work->param->heapId);
    work->plttResource[1] = CellActorSystem_LoadPltt(arc, 11, CELL_ACTOR_VRAM_SUB, 0x60, work->param->heapId);
    work->cellResource[1] = CellActorSystem_LoadCellAnims(arc, 13, 16, work->param->heapId);
    GFL_ArcToolFree(arc);
}

static void BattlePartyListObj_LoadTypeIconResource(BattlePartyListWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, HEAPID_TAIL(work->param->heapId));
    u32 i;

    work->plttResource[3] = CellActorSystem_LoadPltt(arc, 33, CELL_ACTOR_VRAM_SUB, 0xa0, work->param->heapId);
    work->cellResource[3] = CellActorSystem_LoadCellAnims(arc, 59, 62, work->param->heapId);
    for (i = 8; i <= 21; i++) {
        work->charResource[i] = CellActorSystem_LoadChars(arc, AppMenuCommon_GetTypeIconCharFile(0), FALSE,
                                                          CELL_ACTOR_VRAM_SUB, work->param->heapId);
    }
    work->charResource[22] = CellActorSystem_LoadChars(arc, AppMenuCommon_GetCategoryIconCharFile(0), FALSE,
                                                       CELL_ACTOR_VRAM_SUB, work->param->heapId);
    work->charResource[23] = CellActorSystem_LoadChars(arc, AppMenuCommon_GetCategoryIconCharFile(0), FALSE,
                                                       CELL_ACTOR_VRAM_SUB, work->param->heapId);
    GFL_ArcToolFree(arc);
}

static void BattlePartyListObj_LoadItemIconResource(BattlePartyListWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, HEAPID_TAIL(work->param->heapId));

    work->charResource[7] = CellActorSystem_LoadChars(arc, 65, FALSE, CELL_ACTOR_VRAM_SUB, work->param->heapId);
    work->plttResource[2] = CellActorSystem_LoadPltt(arc, 66, CELL_ACTOR_VRAM_SUB, 0x80, work->param->heapId);
    work->cellResource[2] = CellActorSystem_LoadCellAnims(arc, 67, 70, work->param->heapId);
    GFL_ArcToolFree(arc);
}

static void BattlePartyListObj_LoadCursorResource(BattlePartyListWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_BTLV, HEAPID_TAIL(work->param->heapId));

    work->charResource[24] = CellActorSystem_LoadChars(arc, 424, FALSE, CELL_ACTOR_VRAM_SUB, work->param->heapId);
    work->plttResource[4] =
        CellActorSystem_LoadPlttRange(arc, 421, CELL_ACTOR_VRAM_SUB, 0x100, 4, 1, work->param->heapId);
    work->cellResource[4] = CellActorSystem_LoadCellAnims(arc, 425, 426, work->param->heapId);
    GFL_ArcToolFree(arc);
}

static void BattlePartyListObj_LoadHpBarResource(BattlePartyListWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_TAIL(work->param->heapId));

    work->charResource[25] = CellActorSystem_LoadChars(arc, AppMenuCommon_GetHpBarCharFile(0), FALSE,
                                                       CELL_ACTOR_VRAM_SUB, work->param->heapId);
    work->plttResource[5] = CellActorSystem_LoadPltt(arc, AppMenuCommon_GetHpBarPaletteFile(), CELL_ACTOR_VRAM_SUB,
                                                     0x120, work->param->heapId);
    work->cellResource[5] = CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetHpBarCellFile(0),
                                                          AppMenuCommon_GetHpBarAnimFile(0), work->param->heapId);
    GFL_ArcToolFree(arc);
}

static CellActor *BattlePartyListObj_CreateActor(BattlePartyListWork *work, const BattlePartyListActorSetup *data) {
    CellActorSetup setup;

    setup.x = 0;
    setup.y = 0;
    setup.sequence = 0;
    setup.priority = data->priority;
    setup.bgPriority = data->bgPriority;
    return CellActor_Create(work->actorUnit, work->charResource[data->chars], work->plttResource[data->palette],
                            work->cellResource[data->cellAnims], &setup, CELL_ACTOR_SURFACE_SUB, work->param->heapId);
}

static void BattlePartyListObj_CreateActors(BattlePartyListWork *work) {
    u32 i;

    work->actorUnit = CellActorUnit_Create(45, 0, HEAPID_TAIL(work->param->heapId));
    for (i = 0; i < NELEMS(work->actors); i++) {
        work->actors[i] = BattlePartyListObj_CreateActor(work, &sBattlePartyListActorSetups[i]);
    }
    GFL_NetSetIconScreen(FALSE, work->param->heapId);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_VRAM_SUB_OBJ, 0, 0x1e0);
    BattlePartyListObj_SetPokemonIconPalettes(work);
}

void BattlePartyListObj_Exit(BattlePartyListWork *work) {
    u32 i;

    for (i = 0; i < NELEMS(work->actors); i++) {
        CellActor_Delete(work->actors[i]);
    }
    BattleAppCursor_DeleteActors(work->cursor);
    for (i = 0; i < NELEMS(work->charResource); i++) {
        CellActorSystem_FreeChars(work->charResource[i]);
    }
    for (i = 0; i < NELEMS(work->plttResource); i++) {
        CellActorSystem_FreePltt(work->plttResource[i]);
    }
    for (i = 0; i < NELEMS(work->cellResource); i++) {
        CellActorSystem_FreeCellAnims(work->cellResource[i]);
    }
    CellActorUnit_Delete(work->actorUnit);
}

static void BattlePartyListObj_ShowAt(CellActor *actor, const CellActorPosition *pos) {
    CellActor_SetVisible(actor, TRUE);
    CellActor_SetSurfacePosition(actor, pos, CELL_ACTOR_SURFACE_SUB);
}

static void BattlePartyListObj_SetPokemonIconPalettes(BattlePartyListWork *work) {
    s16 i;

    for (i = 0; i < 6; i++) {
        if (work->pokemon[i].species != 0) {
            CellActor_SetPalette(work->pokemonIcons[i],
                                 PokemonIcon_GetPalette(work->pokemon[i].species, work->pokemon[i].form,
                                                        work->pokemon[i].sex, work->pokemon[i].isEgg),
                                 1);
        }
    }
}

static void BattlePartyListObj_LoadTypeIcon(BattlePartyListWork *work, CellActor *actor, u32 chars, u32 type) {
    NNSG2dCharacterData *charData;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, HEAPID_TAIL(work->param->heapId));
    void *file = GFL_G2DIOReadOBJNCGRArc(arc, AppMenuCommon_GetTypeIconCharFile(type), FALSE, &charData,
                                         HEAPID_TAIL(work->param->heapId));

    CellActorSystem_ReplaceCharData(work->charResource[chars], charData);
    GFL_HeapFree(file);
    GFL_ArcToolFree(arc);
    CellActor_SetPalette(actor, AppMenuCommon_GetTypeIconPaletteIndex(type), 1);
}

static void BattlePartyListObj_LoadCategoryIcon(BattlePartyListWork *work, u32 actor, u32 chars, u32 category) {
    NNSG2dCharacterData *charData;
    ArcTool *arc;
    void *file;

    actor += work->categoryIconBuf;
    chars += work->categoryIconBuf;
    arc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, HEAPID_TAIL(work->param->heapId));
    file = GFL_G2DIOReadOBJNCGRArc(arc, AppMenuCommon_GetCategoryIconCharFile(category), FALSE, &charData,
                                   HEAPID_TAIL(work->param->heapId));
    CellActorSystem_ReplaceCharData(work->charResource[chars], charData);
    GFL_HeapFree(file);
    GFL_ArcToolFree(arc);
    CellActor_SetPalette(work->actors[actor], AppMenuCommon_GetCategoryIconPaletteIndex(category), 1);
    work->categoryIconBuf ^= 1;
}

static void BattlePartyListObj_ShowStatusIcon(u8 status, CellActor *actor, const CellActorPosition *pos) {
    if (status == APP_STATUS_ICON_NONE) {
        CellActor_SetSurfacePosition(actor, pos, CELL_ACTOR_SURFACE_SUB);
        return;
    }
    CellActor_SetSequence(actor, status);
    BattlePartyListObj_ShowAt(actor, pos);
}

static void BattlePartyListObj_ShowPokemonTypes(BattlePartyListWork *work, BattlePartyListPokemon *pkm,
                                                const CellActorPosition *pos) {
    unsigned int actor;
    u32 chars;

    if (work->pokemonTypeIconBuf == 0) {
        actor = BATTLE_PARTY_LIST_ACTOR_POKEMON_TYPE;
        chars = 8;
    } else {
        actor = BATTLE_PARTY_LIST_ACTOR_POKEMON_TYPE + 2;
        chars = 10;
    }
    BattlePartyListObj_LoadTypeIcon(work, work->actors[actor], chars, pkm->type1);
    BattlePartyListObj_ShowAt(work->actors[actor], &pos[0]);
    if (pkm->type1 != pkm->type2) {
        BattlePartyListObj_LoadTypeIcon(work, work->actors[actor + 1], chars + 1, pkm->type2);
        BattlePartyListObj_ShowAt(work->actors[actor + 1], &pos[1]);
    }
    work->pokemonTypeIconBuf ^= 1;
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

void BattlePartyListObj_SetPage(BattlePartyListWork *work, u8 page) {
    u32 i;

    for (i = 0; i < NELEMS(work->actors); i++) {
        CellActor_SetVisible(work->actors[i], FALSE);
    }
    switch (page) {
    case BATTLE_PARTY_LIST_PAGE_PARTY:
    case BATTLE_PARTY_LIST_PAGE_SWITCH_POSITION:
        BattlePartyListObj_ShowList(work);
        break;
    case BATTLE_PARTY_LIST_PAGE_SELECTED:
        BattlePartyListObj_ShowSelectedPage(work);
        break;
    case BATTLE_PARTY_LIST_PAGE_SUMMARY:
        BattlePartyListObj_ShowSummaryPage(work);
        break;
    case BATTLE_PARTY_LIST_PAGE_MOVES:
        BattlePartyListObj_ShowMovesPage(work);
        break;
    case BATTLE_PARTY_LIST_PAGE_MOVE_INFO:
        BattlePartyListObj_ShowMoveInfoPage(work);
        break;
    case BATTLE_PARTY_LIST_PAGE_PP_RESTORE:
        BattlePartyListObj_ShowPPRestorePage(work);
        break;
    case BATTLE_PARTY_LIST_PAGE_FORGET_MOVE:
        BattlePartyListObj_ShowForgetMovePage(work);
        break;
    case BATTLE_PARTY_LIST_PAGE_CONFIRM_FORGET:
        BattlePartyListObj_ShowConfirmForgetPage(work);
        break;
    }
}

static void BattlePartyListObj_ShowList(BattlePartyListWork *work) {
    s16 i;

    for (i = 0; i < PARTY_SIZE; i++) {
        u8 slot = BattlePartyListMain_GetPartySlot(work, i);
        if (work->pokemon[slot].species != 0) {
            CellActorPosition pos;
            BattlePartyListObj_ShowAt(work->actors[BATTLE_PARTY_LIST_ACTOR_POKEMON + slot],
                                      &sBattlePartyListPartyPokemonPositions[i]);
            BattlePartyListObj_ShowStatusIcon(work->pokemon[slot].status,
                                              work->actors[BATTLE_PARTY_LIST_ACTOR_STATUS + slot],
                                              &sBattlePartyListPartyStatusPositions[i]);
            if (!work->pokemon[slot].isEgg) {
                BattlePartyListObj_ShowAt(work->actors[BATTLE_PARTY_LIST_ACTOR_HP_BAR + slot],
                                          &sBattlePartyListPartyHpBarPositions[i]);
            }
            pos = sBattlePartyListPartyPokemonPositions[i];
            pos.x += 8;
            pos.y += 8;
            BattlePartyListObj_ShowItemIcon(work->pokemon[slot].item, work->actors[BATTLE_PARTY_LIST_ACTOR_ITEM + slot],
                                            &pos);
        }
    }
}

static void BattlePartyListObj_ShowSelectedPage(BattlePartyListWork *work) {
    u8 slot = BattlePartyListMain_GetPartySlot(work, work->param->partyIndex);
    CellActorPosition pos = sBattlePartyListSelectedPokemonPosition;

    BattlePartyListObj_ShowAt(work->pokemonIcons[slot], &pos);
    pos.x += 8;
    pos.y += 8;
    BattlePartyListObj_ShowItemIcon(work->pokemon[slot].item, work->itemIcons[slot], &pos);
}

static void BattlePartyListObj_ShowSummaryPage(BattlePartyListWork *work) {
    u8 slot = BattlePartyListMain_GetPartySlot(work, work->param->partyIndex);
    BattlePartyListPokemon *pkm = &work->pokemon[slot];
    CellActorPosition pos = sBattlePartyListSummaryPokemonPosition;

    BattlePartyListObj_ShowAt(work->pokemonIcons[slot], &pos);
    BattlePartyListObj_ShowStatusIcon(pkm->status, work->statusIcons[slot], &sBattlePartyListSummaryStatusPosition);
    BattlePartyListObj_ShowPokemonTypes(work, pkm, sBattlePartyListSummaryPokemonTypePositions);
    pos.x += 8;
    pos.y += 8;
    BattlePartyListObj_ShowItemIcon(pkm->item, work->itemIcons[slot], &pos);
    BattlePartyListObj_ShowItemIcon(pkm->item, work->itemIcons[6], &sBattlePartyListSummaryHeldItemPosition);
    BattlePartyListObj_ShowAt(work->hpBarActors[0], &sBattlePartyListSummaryHpBarPosition);
}

static void BattlePartyListObj_ShowMovesPage(BattlePartyListWork *work) {
    u8 slot = BattlePartyListMain_GetPartySlot(work, work->param->partyIndex);
    BattlePartyListPokemon *pkm = &work->pokemon[slot];
    CellActorPosition pos = sBattlePartyListMovesPokemonPosition;

    BattlePartyListObj_ShowAt(work->pokemonIcons[slot], &pos);
    BattlePartyListObj_ShowStatusIcon(pkm->status, work->statusIcons[slot], &sBattlePartyListMovesStatusPosition);
    BattlePartyListObj_ShowPokemonTypes(work, pkm, sBattlePartyListMovesPokemonTypePositions);
    pos.x += 8;
    pos.y += 8;
    BattlePartyListObj_ShowItemIcon(pkm->item, work->itemIcons[slot], &pos);
    BattlePartyListObj_ShowMoveTypes(work);
}

static void BattlePartyListObj_ShowMoveInfoPage(BattlePartyListWork *work) {
    u8 slot = BattlePartyListMain_GetPartySlot(work, work->param->partyIndex);
    BattlePartyListPokemon *pkm = &work->pokemon[slot];
    CellActorPosition pos = sBattlePartyListMoveInfoPokemonPosition;

    BattlePartyListObj_ShowAt(work->pokemonIcons[slot], &pos);
    BattlePartyListObj_ShowStatusIcon(pkm->status, work->statusIcons[slot], &sBattlePartyListMoveInfoStatusPosition);
    BattlePartyListObj_ShowPokemonTypes(work, pkm, sBattlePartyListMoveInfoPokemonTypePositions);
    pos.x += 8;
    pos.y += 8;
    BattlePartyListObj_ShowItemIcon(pkm->item, work->itemIcons[slot], &pos);
    if (work->typeIconBuf == 0) {
        BattlePartyListObj_ShowAt(work->actors[BATTLE_PARTY_LIST_ACTOR_MOVE_TYPE + 5 + work->param->slot],
                                  &sBattlePartyListMoveInfoMoveTypePosition);
    } else {
        BattlePartyListObj_ShowAt(work->actors[BATTLE_PARTY_LIST_ACTOR_MOVE_TYPE + work->param->slot],
                                  &sBattlePartyListMoveInfoMoveTypePosition);
    }
    if (work->categoryIconBuf == 0) {
        BattlePartyListObj_ShowAt(work->categoryIcons[0], &sBattlePartyListMoveInfoCategoryPosition);
    } else {
        BattlePartyListObj_ShowAt(work->categoryIcons[1], &sBattlePartyListMoveInfoCategoryPosition);
    }
    BattlePartyListObj_LoadCategoryIcon(work, BATTLE_PARTY_LIST_ACTOR_CATEGORY, 22,
                                        pkm->moves[work->param->slot].category);
}

static void BattlePartyListObj_ShowForgetMovePage(BattlePartyListWork *work) {
    u8 slot = BattlePartyListMain_GetPartySlot(work, work->param->partyIndex);
    BattlePartyListPokemon *pkm = &work->pokemon[slot];
    CellActorPosition pos = sBattlePartyListForgetAndPPRestorePokemonPosition;

    BattlePartyListObj_ShowAt(work->pokemonIcons[slot], &pos);
    BattlePartyListObj_ShowStatusIcon(pkm->status, work->statusIcons[slot],
                                      &sBattlePartyListForgetAndPPRestoreStatusPosition);
    BattlePartyListObj_ShowPokemonTypes(work, pkm, sBattlePartyListForgetAndPPRestorePokemonTypePositions);
    pos.x += 8;
    pos.y += 8;
    BattlePartyListObj_ShowItemIcon(pkm->item, work->itemIcons[slot], &pos);
    BattlePartyListObj_ShowMoveTypes(work);
}

static void BattlePartyListObj_ShowConfirmForgetPage(BattlePartyListWork *work) {
    u8 slot = BattlePartyListMain_GetPartySlot(work, work->param->partyIndex);
    BattlePartyListPokemon *pkm = &work->pokemon[slot];
    CellActorPosition pos = sBattlePartyListConfirmForgetPokemonPosition;

    BattlePartyListObj_ShowAt(work->pokemonIcons[slot], &pos);
    BattlePartyListObj_ShowStatusIcon(pkm->status, work->statusIcons[slot],
                                      &sBattlePartyListConfirmForgetStatusPosition);
    BattlePartyListObj_ShowPokemonTypes(work, pkm, sBattlePartyListConfirmForgetPokemonTypePositions);
    pos.x += 8;
    pos.y += 8;
    BattlePartyListObj_ShowItemIcon(pkm->item, work->itemIcons[slot], &pos);
    if (work->typeIconBuf == 0) {
        BattlePartyListObj_ShowAt(work->actors[BATTLE_PARTY_LIST_ACTOR_MOVE_TYPE + 5 + work->param->slot],
                                  &sBattlePartyListConfirmForgetMoveTypePosition);
    } else {
        BattlePartyListObj_ShowAt(work->actors[BATTLE_PARTY_LIST_ACTOR_MOVE_TYPE + work->param->slot],
                                  &sBattlePartyListConfirmForgetMoveTypePosition);
    }
    if (work->categoryIconBuf == 0) {
        BattlePartyListObj_ShowAt(work->categoryIcons[0], &sBattlePartyListConfirmForgetCategoryPosition);
    } else {
        BattlePartyListObj_ShowAt(work->categoryIcons[1], &sBattlePartyListConfirmForgetCategoryPosition);
    }
    if (work->param->slot < 4) {
        BattlePartyListObj_LoadCategoryIcon(work, BATTLE_PARTY_LIST_ACTOR_CATEGORY, 22,
                                            pkm->moves[work->param->slot].category);
    } else {
        BattlePartyListObj_LoadCategoryIcon(work, BATTLE_PARTY_LIST_ACTOR_CATEGORY, 22,
                                            PML_MoveGetParam(work->param->move, MOVE_PARAM_CATEGORY));
    }
}

static void BattlePartyListObj_ShowPPRestorePage(BattlePartyListWork *work) {
    u8 slot = BattlePartyListMain_GetPartySlot(work, work->param->partyIndex);
    BattlePartyListPokemon *pkm = &work->pokemon[slot];
    CellActorPosition pos = sBattlePartyListForgetAndPPRestorePokemonPosition;

    BattlePartyListObj_ShowAt(work->pokemonIcons[slot], &pos);
    BattlePartyListObj_ShowStatusIcon(pkm->status, work->statusIcons[slot],
                                      &sBattlePartyListForgetAndPPRestoreStatusPosition);
    BattlePartyListObj_ShowPokemonTypes(work, pkm, sBattlePartyListForgetAndPPRestorePokemonTypePositions);
    pos.x += 8;
    pos.y += 8;
    BattlePartyListObj_ShowItemIcon(pkm->item, work->itemIcons[slot], &pos);
    BattlePartyListObj_ShowMoveTypes(work);
}

void BattlePartyListObj_ShowMoveTypes(BattlePartyListWork *work) {
    BattlePartyListPokemon *pkm;
    u8 chars;
    u8 actor;
    u32 i;

    pkm = &work->pokemon[BattlePartyListMain_GetPartySlot(work, work->param->partyIndex)];
    if (work->typeIconBuf == 0) {
        actor = BATTLE_PARTY_LIST_ACTOR_MOVE_TYPE;
        chars = 12;
    } else {
        actor = BATTLE_PARTY_LIST_ACTOR_MOVE_TYPE + 5;
        chars = 17;
    }
    for (i = 0; i < 4; i++) {
        if (pkm->moves[i].move != 0) {
            BattlePartyListObj_LoadTypeIcon(work, work->actors[actor + i], chars + i, pkm->moves[i].type);
            BattlePartyListObj_ShowAt(work->actors[actor + i], &sBattlePartyListMoveListTypePositions[i]);
        }
    }
    if (work->param->move != 0 && work->param->mode == BATTLE_PARTY_LIST_MODE_FORGET_MOVE) {
        BattlePartyListObj_LoadTypeIcon(work, work->actors[actor + i], chars + i,
                                        PML_MoveGetParam(work->param->move, MOVE_PARAM_TYPE));
        BattlePartyListObj_ShowAt(work->actors[actor + i], &sBattlePartyListMoveListTypePositions[i]);
    }
    work->typeIconBuf ^= 1;
}

static void BattlePartyListObj_ChangeAnim(CellActor *actor, u16 sequence) {
    if (sequence != CellActor_GetSequence(actor)) {
        CellActor_SetAnimTime(actor, 0);
        CellActor_SetSequence(actor, sequence);
    }
}

static u16 BattlePartyListObj_GetPokemonIconAnim(BattlePartyListPokemon *pkm) {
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

void BattlePartyListObj_UpdatePokemonIconAnims(BattlePartyListWork *work) {
    u16 i;

    for (i = 0; i < PARTY_SIZE; i++) {
        u8 slot = BattlePartyListMain_GetPartySlot(work, i);
        if (work->pokemon[slot].species != 0) {
            u16 seq = BattlePartyListObj_GetPokemonIconAnim(&work->pokemon[slot]);
            BattlePartyListObj_ChangeAnim(work->pokemonIcons[slot], seq);
            CellActor_SetAnimSpeed(work->pokemonIcons[slot], FX32_ONE);
        }
    }
}

static void BattlePartyListObj_InitCursor(BattlePartyListWork *work) {
    BattleAppCursor_CreateActors(work->cursor, work->actorUnit, work->charResource[24], work->plttResource[4],
                                 work->cellResource[4]);
    BattleAppCursor_SetVisible(work->cursor, FALSE);
}

void BattlePartyListObj_MovePlate(BattlePartyListWork *work, int pos, s16 dx) {
    u8 slot = BattlePartyListMain_GetPartySlot(work, pos);
    CellActorPosition p;

    CellActor_GetSurfacePosition(work->itemIcons[slot], &p, CELL_ACTOR_SURFACE_SUB);
    p.x += dx;
    CellActor_SetSurfacePosition(work->itemIcons[slot], &p, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(work->pokemonIcons[slot], &p, CELL_ACTOR_SURFACE_SUB);
    p.x += dx;
    CellActor_SetSurfacePosition(work->pokemonIcons[slot], &p, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(work->statusIcons[slot], &p, CELL_ACTOR_SURFACE_SUB);
    p.x += dx;
    CellActor_SetSurfacePosition(work->statusIcons[slot], &p, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(work->hpBarActors[slot], &p, CELL_ACTOR_SURFACE_SUB);
    p.x += dx;
    CellActor_SetSurfacePosition(work->hpBarActors[slot], &p, CELL_ACTOR_SURFACE_SUB);
}

void BattlePartyListObj_SwapPlates(BattlePartyListWork *work, int positionA, int positionB) {
    u8 slotA = BattlePartyListMain_GetPartySlot(work, positionA);
    u8 slotB = BattlePartyListMain_GetPartySlot(work, positionB);
    CellActorPosition a;
    CellActorPosition b;

    CellActor_GetSurfacePosition(work->itemIcons[slotA], &a, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(work->itemIcons[slotB], &b, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetSurfacePosition(work->itemIcons[slotA], &b, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetSurfacePosition(work->itemIcons[slotB], &a, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(work->pokemonIcons[slotA], &a, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(work->pokemonIcons[slotB], &b, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetSurfacePosition(work->pokemonIcons[slotA], &b, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetSurfacePosition(work->pokemonIcons[slotB], &a, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(work->statusIcons[slotA], &a, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(work->statusIcons[slotB], &b, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetSurfacePosition(work->statusIcons[slotA], &b, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetSurfacePosition(work->statusIcons[slotB], &a, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(work->hpBarActors[slotA], &a, CELL_ACTOR_SURFACE_SUB);
    CellActor_GetSurfacePosition(work->hpBarActors[slotB], &b, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetSurfacePosition(work->hpBarActors[slotA], &b, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetSurfacePosition(work->hpBarActors[slotB], &a, CELL_ACTOR_SURFACE_SUB);
}
