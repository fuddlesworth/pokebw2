#include "types.h"
#include "app/box/box_bmp.h"
#include "app/box/box_main.h"
#include "app/box/box_obj.h"
#include "app/box/box_ui.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_graphic.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "system/save_data/save_data_box.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_bg_window_frame.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_cursor_move.h"

// The PC box's actors: the cursor, the Pokémon and item icons, the tray icons of the box list and the buttons. The ROM
// doesn't name this file; box2_obj.c is a guess after box2_main.c. Names are ours

// No resource loaded
#define BOX2_RESOURCE_NONE 0xffffffff

// An actor to create: where, its resources and its surface
typedef struct {
    CellActorSetup setup;
    u32 character;
    u32 paletteResource;
    u32 cell;
    // A palette set once the actor is created, by the code that uses it
    u16 palette;
    u16 surface;
} Box2ActorData;

// An area of the screen, with its right and bottom edges in it
typedef struct {
    s32 left;
    s32 top;
    s32 right;
    s32 bottom;
} Box2Rect;

// Character-resource slots.
enum {
    BOX2_CHAR_POKEMON_ICON_FIRST = 0,
    BOX2_CHAR_POKEMON_GRAPHIC_FIRST = 96,
    BOX2_CHAR_POKEMON_GRAPHIC_SECOND = 97,
    BOX2_CHAR_ITEM_ICON = 98,
    BOX2_CHAR_TYPE_ICON_FIRST = 99,
    BOX2_CHAR_TRAY_ICON_FIRST = 116,
    BOX2_CHAR_BOX_UI = 122,
    BOX2_CHAR_SUMMARY_BUTTON = 123,
    BOX2_CHAR_TOUCH_BAR = 124,
    BOX2_CHAR_MARK_MAIN = 125,
    BOX2_CHAR_MARK_SUB = 126,
    BOX2_CHAR_POKERUS = 127,
    BOX2_CHAR_SEARCH_BUTTON = 128,
};

// Palette-resource slots.
enum {
    BOX2_PALETTE_POKEMON_ICON = 0,
    BOX2_PALETTE_POKEMON_GRAPHIC_FIRST = 1,
    BOX2_PALETTE_POKEMON_GRAPHIC_SECOND = 2,
    BOX2_PALETTE_ITEM_ICON = 3,
    BOX2_PALETTE_TYPE_ICON = 4,
    BOX2_PALETTE_TRAY_ICON = 5,
    BOX2_PALETTE_BOX_UI = 6,
    BOX2_PALETTE_TOUCH_BAR = 7,
    BOX2_PALETTE_MARK_MAIN = 8,
    BOX2_PALETTE_MARK_SUB = 9,
    BOX2_PALETTE_POKERUS = 10,
};

// Cell-animation resource slots.
enum {
    BOX2_CELL_POKEMON_ICON = 0,
    BOX2_CELL_POKEMON_GRAPHIC_FIRST = 1,
    BOX2_CELL_POKEMON_GRAPHIC_SECOND = 2,
    BOX2_CELL_ITEM_ICON = 3,
    BOX2_CELL_TYPE_ICON = 4,
    BOX2_CELL_TRAY_ICON = 5,
    BOX2_CELL_BOX_UI = 6,
    BOX2_CELL_SUMMARY_BUTTON = 7,
    BOX2_CELL_TOUCH_BAR = 8,
    BOX2_CELL_MARK_MAIN = 9,
    BOX2_CELL_MARK_SUB = 10,
    BOX2_CELL_POKERUS = 11,
    BOX2_CELL_SEARCH_BUTTON = 12,
};

static void CreateCellActorSystem(Box2AppWork *app);
static void LoadResources(Box2AppWork *app);
static void FreeResources(Box2AppWork *app);
static void CreateActors(Box2SystemWork *syswk);
static CellActor *CreateActor(Box2AppWork *app, const Box2ActorData *data);
static void DeleteBoxActor(Box2AppWork *app, u32 id);
static void DeleteBoxActors(Box2AppWork *app);
static void SetBgPriority(Box2AppWork *app, u32 id, u32 priority);
static void SetSoftPriority(Box2AppWork *app, u32 id, u32 priority);
static void SetBlend(Box2AppWork *app, u32 id, BOOL blend);
static void SetPalette(Box2AppWork *app, u32 id, u32 palette);
static void LoadBoxResources(Box2AppWork *app);
static void LoadUiResources(Box2AppWork *app);
static void LoadPokemonIconResources(Box2AppWork *app);
static void CreatePokemonIconActors(Box2AppWork *app);
static void *ReadPokemonIconChar(Box2AppWork *app, BoxPkm *pkm, NNSG2dCharacterData **character);
static BOOL MatchesSearch(Box2SearchParam *search, BoxPkm *pkm);
static u32 GetPokemonIconPalette(Box2SystemWork *syswk, BoxPkm *pkm);
static void TransferIconChar(Box2AppWork *app, void *character, u32 id, u32 palette);
static void SetPokemonIcon(Box2SystemWork *syswk, BoxPkm *pkm, u32 id);
static void SetIconsBlend(Box2SystemWork *syswk, BOOL blend, u32 start, u32 end, BOOL check);
static void SetIconBlendChecked(Box2SystemWork *syswk, u32 pos);
static void ClearPokemonGraphicResources(Box2AppWork *app);
static void LoadInfoResources(Box2AppWork *app);
static void CreateTypeIconActors(Box2AppWork *app);
static void ShowTypeIcons(Box2AppWork *app, u32 type1, u32 type2);
static void LoadItemIconPalette(Box2AppWork *app);
static void CreateFixedActors(Box2SystemWork *syswk);
static void CreateTrayIconActors(Box2AppWork *app);
static void PlaceTrayIcons(Box2SystemWork *syswk);
static void SetTrayIconChar(Box2SystemWork *syswk, u32 tray, u32 id);
static void RefreshTrayIconRow(Box2SystemWork *syswk, u32 tray, u32 row);
static void ReplaceTrayIconColor(Box2SystemWork *syswk, u8 *character, u32 wallpaper, u32 color, u32 size);
static void DrawTrayIconPokes(Box2SystemWork *syswk, u32 tray, u8 *character);
static void PutBoxNameFrame(Box2SystemWork *syswk, u32 index);
static void CreateFontOams(Box2AppWork *app);
static void DeleteFontOams(Box2AppWork *app);
static void InitRangeSelect(Box2SystemWork *syswk);
static void SortPair(s32 *a, s32 *b);
static void SetRangeRect(Box2SystemWork *syswk, s32 left, s32 top, s32 right, s32 bottom);
static s32 Min4(s32 a, s32 b, s32 c, s32 d);
static s32 Max4(s32 a, s32 b, s32 c, s32 d);
static void GetTrayPokemonRect(int pos, Box2Rect *rect);
static void GetPartyPokemonRect(int pos, Box2Rect *rect);
static void GetPartyPokemonRectCompact(int pos, Box2Rect *rect);
static void GetTrayRangeCorners(int start, int end, s32 *x1, s32 *y1, s32 *x2, s32 *y2);
static void GetPartyRangeCorners(int start, int end, s32 *x1, s32 *y1, s32 *x2, s32 *y2);
static BOOL IsInPickedRange(Box2SystemWork *syswk, u32 pos);

// Where the copies of the held item's icon that outline it are, around the icon
static const s8 sItemOutlineX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
static const s8 sItemOutlineY[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };

// Where the box name's frame is, by its position
static const s16 sBoxNameY[4] = { 52, 86, 120, 154 };

// The animations of the three buttons, by set
static const u8 sButtonAnims[3][3] = {
    { 19, 20, 22 },
    { 18, 21, 22 },
    { 18, 20, 23 },
};

// Where the party's icons are on the party's frame
static const u8 sPartyFramePokemonPosition[PARTY_SIZE][2] = {
    { 24, 16 }, { 64, 24 }, { 24, 48 }, { 64, 56 }, { 24, 80 }, { 64, 88 },
};

// The type icons on the upper screen
static const Box2ActorData sTypeIconData = {
    { 160, 48, 0, 0, 1 },   BOX2_CHAR_TYPE_ICON_FIRST, BOX2_PALETTE_TYPE_ICON, BOX2_CELL_TYPE_ICON, 0,
    CELL_ACTOR_SURFACE_SUB,
};

// The first of the tray's Pokémon icons
static const Box2ActorData sPokemonIconData = {
    { 24, 48, 0, 10, 3 },    BOX2_CHAR_POKEMON_ICON_FIRST, BOX2_PALETTE_POKEMON_ICON, BOX2_CELL_POKEMON_ICON, 0,
    CELL_ACTOR_SURFACE_MAIN,
};

// Where the party's icons are on the lower screen
static const CellActorPosition sPartyPokemonPosition[PARTY_SIZE] = {
    { 40, 208 }, { 80, 216 }, { 40, 240 }, { 80, 248 }, { 40, 272 }, { 80, 280 },
};

// The dots that run around the picked range
static const Box2ActorData sRangeDotData = {
    { 220, 120, 25, 19, 0 }, BOX2_CHAR_BOX_UI, BOX2_PALETTE_BOX_UI, BOX2_CELL_BOX_UI, 0, CELL_ACTOR_SURFACE_MAIN,
};

// The tray icons of the box list
static const Box2ActorData sTrayIconData = {
    { 300, 0, 0, 80, 1 },    BOX2_CHAR_TRAY_ICON_FIRST, BOX2_PALETTE_TRAY_ICON, BOX2_CELL_TRAY_ICON, 0,
    CELL_ACTOR_SURFACE_MAIN,
};

static const CellActorSystemSetup sCellActorSystemSetup = {
    0, 0, 0, 512, 4, 124, 4, 124, 0, 217, 11, 101, 0, 16, 16,
};

// The color of the tray icons' background, by wallpaper
static const u8 sTrayIconColors[24] = {
    0x1b, 0x17, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25,
    0x26, 0x27, 0x10, 0x28, 0x18, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f,
};

// The actors that are created from one setup each, by their ID
// clang-format off
static const Box2ActorData sActorData[32] = {
    { { 12, 28, 1, 0, 3 }, BOX2_CHAR_BOX_UI, BOX2_PALETTE_BOX_UI, BOX2_CELL_BOX_UI, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 156, 28, 3, 0, 3 }, BOX2_CHAR_BOX_UI, BOX2_PALETTE_BOX_UI, BOX2_CELL_BOX_UI, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 0, -21, 0, 6, 1 }, BOX2_CHAR_BOX_UI, BOX2_PALETTE_BOX_UI, BOX2_CELL_BOX_UI, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 128, -40, 5, 40, 0 }, BOX2_CHAR_BOX_UI, BOX2_PALETTE_BOX_UI, BOX2_CELL_BOX_UI, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 128, 128, 6, 0, 0 }, BOX2_CHAR_BOX_UI, BOX2_PALETTE_BOX_UI, BOX2_CELL_BOX_UI, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 128, 160, 9, 0, 0 }, BOX2_CHAR_BOX_UI, BOX2_PALETTE_BOX_UI, BOX2_CELL_BOX_UI, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 232, 168, 1, 64, 0 }, BOX2_CHAR_TOUCH_BAR, BOX2_PALETTE_TOUCH_BAR, BOX2_CELL_TOUCH_BAR, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 200, 168, 0, 64, 0 }, BOX2_CHAR_TOUCH_BAR, BOX2_PALETTE_TOUCH_BAR, BOX2_CELL_TOUCH_BAR, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 112, 168, 0, 64, 0 }, BOX2_CHAR_SUMMARY_BUTTON, BOX2_PALETTE_TOUCH_BAR, BOX2_CELL_SUMMARY_BUTTON, 3, CELL_ACTOR_SURFACE_MAIN },
    { { 32, 7, 19, 100, 0 }, BOX2_CHAR_BOX_UI, BOX2_PALETTE_BOX_UI, BOX2_CELL_BOX_UI, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 84, 7, 20, 100, 0 }, BOX2_CHAR_BOX_UI, BOX2_PALETTE_BOX_UI, BOX2_CELL_BOX_UI, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 136, 7, 22, 100, 0 }, BOX2_CHAR_BOX_UI, BOX2_PALETTE_BOX_UI, BOX2_CELL_BOX_UI, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 0, 0, 0, 0, 0 }, BOX2_CHAR_ITEM_ICON, BOX2_PALETTE_ITEM_ICON, BOX2_CELL_ITEM_ICON, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 200, 56, 0, 10, 1 }, BOX2_CHAR_POKEMON_GRAPHIC_FIRST, BOX2_PALETTE_POKEMON_GRAPHIC_FIRST, BOX2_CELL_POKEMON_GRAPHIC_FIRST, 0, CELL_ACTOR_SURFACE_SUB },
    { { 200, 56, 0, 10, 1 }, BOX2_CHAR_POKEMON_GRAPHIC_SECOND, BOX2_PALETTE_POKEMON_GRAPHIC_SECOND, BOX2_CELL_POKEMON_GRAPHIC_SECOND, 0, CELL_ACTOR_SURFACE_SUB },
    { { 192, 200, 0, 10, 1 }, BOX2_CHAR_MARK_MAIN, BOX2_PALETTE_MARK_MAIN, BOX2_CELL_MARK_MAIN, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 224, 200, 0, 10, 1 }, BOX2_CHAR_MARK_MAIN, BOX2_PALETTE_MARK_MAIN, BOX2_CELL_MARK_MAIN, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 192, 224, 0, 10, 1 }, BOX2_CHAR_MARK_MAIN, BOX2_PALETTE_MARK_MAIN, BOX2_CELL_MARK_MAIN, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 224, 224, 0, 10, 1 }, BOX2_CHAR_MARK_MAIN, BOX2_PALETTE_MARK_MAIN, BOX2_CELL_MARK_MAIN, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 192, 248, 0, 10, 1 }, BOX2_CHAR_MARK_MAIN, BOX2_PALETTE_MARK_MAIN, BOX2_CELL_MARK_MAIN, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 224, 248, 0, 10, 1 }, BOX2_CHAR_MARK_MAIN, BOX2_PALETTE_MARK_MAIN, BOX2_CELL_MARK_MAIN, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 200, 103, 0, 10, 1 }, BOX2_CHAR_MARK_SUB, BOX2_PALETTE_MARK_SUB, BOX2_CELL_MARK_SUB, 0, CELL_ACTOR_SURFACE_SUB },
    { { 208, 103, 0, 10, 1 }, BOX2_CHAR_MARK_SUB, BOX2_PALETTE_MARK_SUB, BOX2_CELL_MARK_SUB, 0, CELL_ACTOR_SURFACE_SUB },
    { { 216, 103, 0, 10, 1 }, BOX2_CHAR_MARK_SUB, BOX2_PALETTE_MARK_SUB, BOX2_CELL_MARK_SUB, 0, CELL_ACTOR_SURFACE_SUB },
    { { 224, 103, 0, 10, 1 }, BOX2_CHAR_MARK_SUB, BOX2_PALETTE_MARK_SUB, BOX2_CELL_MARK_SUB, 0, CELL_ACTOR_SURFACE_SUB },
    { { 232, 103, 0, 10, 1 }, BOX2_CHAR_MARK_SUB, BOX2_PALETTE_MARK_SUB, BOX2_CELL_MARK_SUB, 0, CELL_ACTOR_SURFACE_SUB },
    { { 240, 103, 0, 10, 1 }, BOX2_CHAR_MARK_SUB, BOX2_PALETTE_MARK_SUB, BOX2_CELL_MARK_SUB, 0, CELL_ACTOR_SURFACE_SUB },
    { { 160, 103, 12, 10, 1 }, BOX2_CHAR_MARK_SUB, BOX2_PALETTE_MARK_SUB, BOX2_CELL_MARK_SUB, 0, CELL_ACTOR_SURFACE_SUB },
    { { 168, 103, 13, 10, 1 }, BOX2_CHAR_MARK_SUB, BOX2_PALETTE_MARK_SUB, BOX2_CELL_MARK_SUB, 0, CELL_ACTOR_SURFACE_SUB },
    { { 116, 104, 0, 10, 1 }, BOX2_CHAR_POKERUS, BOX2_PALETTE_POKERUS, BOX2_CELL_POKERUS, 0, CELL_ACTOR_SURFACE_SUB },
    { { 168, 168, 0, 64, 0 }, BOX2_CHAR_SEARCH_BUTTON, BOX2_PALETTE_TOUCH_BAR, BOX2_CELL_SEARCH_BUTTON, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 0, 0, 24, 50, 0 }, BOX2_CHAR_BOX_UI, BOX2_PALETTE_BOX_UI, BOX2_CELL_BOX_UI, 0, CELL_ACTOR_SURFACE_MAIN },
};

// clang-format on

void Box2Obj_Init(Box2SystemWork *syswk) {
    CreateCellActorSystem(syswk->app);
    LoadResources(syswk->app);
    CreateActors(syswk);
    Box2Obj_SetButtons(syswk, syswk->backButtonState, syswk->closeButtonState, syswk->summaryButtonState,
                       syswk->searchButtonState);
    CreateFontOams(syswk->app);
    InitRangeSelect(syswk);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

void Box2Obj_Exit(Box2AppWork *app) {
    DeleteFontOams(app);
    DeleteBoxActors(app);
    FreeResources(app);
    CellActorSystem_Delete();
}

static void CreateCellActorSystem(Box2AppWork *app) {
    CellActorSystemSetup setup = sCellActorSystemSetup;
    CellActorSystem_Create(&setup, Box2Main_GetVramBanks(), HEAPID_BOX2_APP);
}

static void LoadResources(Box2AppWork *app) {
    LoadBoxResources(app);
    LoadUiResources(app);
    LoadPokemonIconResources(app);
    LoadItemIconPalette(app);
    ClearPokemonGraphicResources(app);
    LoadInfoResources(app);
}

static void FreeResources(Box2AppWork *app) {
    u32 i;

    for (i = 0; i < NELEMS(app->characterResource); i++) {
        if (app->characterResource[i] != BOX2_RESOURCE_NONE) {
            CellActorSystem_FreeChars(app->characterResource[i]);
        }
    }
    for (i = 0; i < NELEMS(app->paletteResource); i++) {
        if (app->paletteResource[i] != BOX2_RESOURCE_NONE) {
            CellActorSystem_FreePltt(app->paletteResource[i]);
        }
    }
    for (i = 0; i < NELEMS(app->cellResource); i++) {
        if (app->cellResource[i] != BOX2_RESOURCE_NONE) {
            CellActorSystem_FreeCellAnims(app->cellResource[i]);
        }
    }
}

static void CreateActors(Box2SystemWork *syswk) {
    syswk->app->clunit = CellActorUnit_Create(233, 0, HEAPID_BOX2_APP);
    CreateTrayIconActors(syswk->app);
    CreatePokemonIconActors(syswk->app);
    CreateFixedActors(syswk);
    CreateTypeIconActors(syswk->app);
}

static CellActor *CreateActor(Box2AppWork *app, const Box2ActorData *data) {
    CellActor *actor = CellActor_Create(app->clunit, app->characterResource[data->character],
                                        app->paletteResource[data->paletteResource], app->cellResource[data->cell],
                                        &data->setup, data->surface, HEAPID_BOX2_APP);
    CellActor_SetDrawAnim(actor, FALSE);
    return actor;
}

static void DeleteBoxActor(Box2AppWork *app, u32 id) {
    if (app->actors[id] != NULL) {
        CellActor_Delete(app->actors[id]);
        app->actors[id] = NULL;
    }
}

static void DeleteBoxActors(Box2AppWork *app) {
    u32 i;

    for (i = 0; i < NELEMS(app->actors); i++) {
        DeleteBoxActor(app, i);
    }
    CellActorUnit_Delete(app->clunit);
}

void Box2Obj_UpdateAnim(Box2AppWork *app) {
    u32 i;

    for (i = 0; i < BOX2_ACTOR_TRAY_ICON; i++) {
        if (app->actors[i] != NULL && CellActor_IsAutoAnim(app->actors[i]) != TRUE) {
            CellActor_SetAnimSpeed(app->actors[i], FX32_ONE);
        }
    }
    CellActorSystem_Draw();
}

void Box2Obj_SetAnim(Box2AppWork *app, u32 id, u32 anim) {
    CellActor_SetAnimTime(app->actors[id], 0);
    CellActor_SetSequence(app->actors[id], anim);
}

void Box2Obj_SetAnimAndPlay(Box2AppWork *app, u32 id, u32 anim) {
    Box2Obj_SetAnim(app, id, anim);
    CellActor_SetAutoAnim(app->actors[id], TRUE);
}

BOOL Box2Obj_IsAnimActive(Box2AppWork *app, u32 id) {
    return CellActor_IsAnimActive(app->actors[id]);
}

void Box2Obj_SetVisible(Box2AppWork *app, u32 id, BOOL visible) {
    if (app->actors[id] != NULL) {
        CellActor_SetVisible(app->actors[id], visible);
    }
}

BOOL Box2Obj_IsVisible(Box2AppWork *app, u32 id) {
    return CellActor_IsVisible(app->actors[id]);
}

static void SetBgPriority(Box2AppWork *app, u32 id, u32 priority) {
    CellActor_SetBgPriority(app->actors[id], (u8)priority);
}

static void SetSoftPriority(Box2AppWork *app, u32 id, u32 priority) {
    CellActor_SetPriority(app->actors[id], priority);
}

static void SetBlend(Box2AppWork *app, u32 id, BOOL blend) {
    if (blend == TRUE) {
        CellActor_SetObjMode(app->actors[id], GX_OAM_MODE_XLU);
    } else {
        CellActor_SetObjMode(app->actors[id], GX_OAM_MODE_NORMAL);
    }
}

void Box2Obj_SetPosition(Box2AppWork *app, u32 id, s16 x, s16 y, u16 surface) {
    CellActorPosition pos;

    pos.x = x;
    pos.y = y;
    CellActor_SetSurfacePosition(app->actors[id], &pos, surface);
}

void Box2Obj_GetPosition(Box2AppWork *app, u32 id, s16 *x, s16 *y, u16 surface) {
    CellActorPosition pos;

    CellActor_GetSurfacePosition(app->actors[id], &pos, surface);
    *x = pos.x;
    *y = pos.y;
}

static void SetPalette(Box2AppWork *app, u32 id, u32 palette) {
    CellActor_SetPalette(app->actors[id], (u8)palette, 1);
}

static void LoadBoxResources(Box2AppWork *app) {
    ArcTool *arc;
    u32 i;
    u32 j;

    arc = GFL_ArcSystemCreateFileHandle(ARCID_BOX2, HEAPID_BOX2_APP);
    for (i = 0; i < 6; i++) {
        app->characterResource[BOX2_CHAR_TRAY_ICON_FIRST + i] =
            CellActorSystem_LoadChars(arc, 71, TRUE, CELL_ACTOR_VRAM_MAIN, HEAPID_BOX2_APP);
    }
    app->paletteResource[BOX2_PALETTE_TRAY_ICON] =
        CellActorSystem_LoadPltt(arc, 72, CELL_ACTOR_VRAM_MAIN, 0, HEAPID_BOX2_APP);
    app->cellResource[BOX2_CELL_TRAY_ICON] = CellActorSystem_LoadCellAnims(arc, 73, 74, HEAPID_BOX2_APP);
    for (j = 0; j < 96; j++) {
        app->characterResource[j] = CellActorSystem_LoadChars(arc, 75, TRUE, CELL_ACTOR_VRAM_MAIN, HEAPID_BOX2_APP);
    }
    app->characterResource[BOX2_CHAR_BOX_UI] =
        CellActorSystem_LoadChars(arc, 67, TRUE, CELL_ACTOR_VRAM_MAIN, HEAPID_BOX2_APP);
    app->paletteResource[BOX2_PALETTE_BOX_UI] =
        CellActorSystem_LoadPltt(arc, 70, CELL_ACTOR_VRAM_MAIN, 0xe0, HEAPID_BOX2_APP);
    app->cellResource[BOX2_CELL_BOX_UI] = CellActorSystem_LoadCellAnims(arc, 68, 69, HEAPID_BOX2_APP);
    app->characterResource[BOX2_CHAR_SUMMARY_BUTTON] =
        CellActorSystem_LoadChars(arc, 64, TRUE, CELL_ACTOR_VRAM_MAIN, HEAPID_BOX2_APP);
    app->cellResource[BOX2_CELL_SUMMARY_BUTTON] = CellActorSystem_LoadCellAnims(arc, 65, 66, HEAPID_BOX2_APP);
    app->characterResource[BOX2_CHAR_ITEM_ICON] =
        CellActorSystem_LoadChars(arc, 76, TRUE, CELL_ACTOR_VRAM_MAIN, HEAPID_BOX2_APP);
    app->cellResource[BOX2_CELL_ITEM_ICON] = CellActorSystem_LoadCellAnims(arc, 77, 78, HEAPID_BOX2_APP);
    GFL_ArcToolFree(arc);
}

static void LoadUiResources(Box2AppWork *app) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_BOX2_APP);

    app->characterResource[BOX2_CHAR_TOUCH_BAR] = CellActorSystem_LoadChars(
        arc, AppMenuCommon_GetTouchBarCharFile(), FALSE, CELL_ACTOR_VRAM_MAIN, HEAPID_BOX2_APP);
    app->paletteResource[BOX2_PALETTE_TOUCH_BAR] = CellActorSystem_LoadPltt(
        arc, AppMenuCommon_GetTouchBarPaletteFile(), CELL_ACTOR_VRAM_MAIN, 0x120, HEAPID_BOX2_APP);
    app->cellResource[BOX2_CELL_TOUCH_BAR] =
        CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetTouchBarCellFile(BOX2_OBJ_MAPPING_128K),
                                      AppMenuCommon_GetTouchBarAnimFile(BOX2_OBJ_MAPPING_128K), HEAPID_BOX2_APP);
    GFL_ArcToolFree(arc);
}

static void LoadPokemonIconResources(Box2AppWork *app) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, HEAPID_BOX2_APP);

    app->paletteResource[BOX2_PALETTE_POKEMON_ICON] =
        CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetAltPaletteFile(), CELL_ACTOR_VRAM_MAIN, 0x60, HEAPID_BOX2_APP);
    app->cellResource[BOX2_CELL_POKEMON_ICON] = CellActorSystem_LoadCellAnims(
        arc, PokemonIcon_GetCellFile_Main(), getOBJTileMapping_MainEng(), HEAPID_BOX2_APP);
    GFL_ArcToolFree(arc);
}

static void CreatePokemonIconActors(Box2AppWork *app) {
    Box2ActorData data;
    Box2ActorData base = sPokemonIconData;
    u32 i;

    for (i = 0; i < NELEMS(app->pokemonIconId); i++) {
        data = base;

        data.setup.x += (s16)(i % 6 * 24);
        data.setup.y += (s16)(i / 6 * 24);
        data.setup.priority = 146 - i * 2;
        data.character = i;
        app->actors[BOX2_ACTOR_POKEICON + i] = CreateActor(app, &data);
        app->pokemonIconId[i] = BOX2_ACTOR_POKEICON + i;
        Box2Obj_SetVisible(app, BOX2_ACTOR_POKEICON + i, FALSE);
    }
}

static void *ReadPokemonIconChar(Box2AppWork *app, BoxPkm *pkm, NNSG2dCharacterData **character) {
    return GFL_G2DIOReadOBJNCGRArc(app->pokemonIconArc, PokemonIcon_GetFileOfPkm(pkm), FALSE, character,
                                   HEAPID_BOX2_APP);
}

void Box2Obj_LoadTrayPokemonIcons(Box2SystemWork *syswk, u32 tray) {
    BoxPkm *pkm;
    void *buf;
    NNSG2dCharacterData *character;
    u32 i;

    for (i = 0; i < BOX2_TRAY_POKEMON_MAX; i++) {
        if (BoxSaveAccessor_GetPkmParam(syswk->param->boxes, tray, i, PKM_PARAM_SPECIES_VALID, NULL) == 0) {
            syswk->app->pokemonIconExist[i] = FALSE;
        } else if (syswk->param->mode != BOX2_MODE_MOVE_ITEMS && syswk->tray == syswk->getTray &&
                   IsInPickedRange(syswk, i) == TRUE) {
            syswk->app->pokemonIconExist[i] = FALSE;
        } else {
            pkm = Box2Main_GetBoxPkm(syswk, tray, i);
            buf = ReadPokemonIconChar(syswk->app, pkm, &character);
            MIi_CpuCopy32(character->pRawData, syswk->app->pokemonIconChar[i], 0x200);
            GFL_HeapFree(buf);
            syswk->app->pokemonIconPalette[i] = GetPokemonIconPalette(syswk, pkm);
            syswk->app->pokemonIconExist[i] = TRUE;
        }
    }
}

static BOOL MatchesSearch(Box2SearchParam *search, BoxPkm *pkm) {
    BOOL egg;
    u32 marks;
    u32 i;

    if (search->active == FALSE) {
        return TRUE;
    }
    egg = PML_PkmGetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    if (search->species != 0) {
        if (search->species != PML_PkmGetParam(pkm, PKM_PARAM_SPECIES, NULL) || egg != FALSE) {
            return FALSE;
        }
    }
    if (search->item == BOX2_SEARCH_ITEM_WITHOUT) {
        if (PML_PkmGetParam(pkm, PKM_PARAM_ITEM, NULL) != 0 || egg != FALSE) {
            return FALSE;
        }
    } else if (search->item == BOX2_SEARCH_ITEM_WITH) {
        if (PML_PkmGetParam(pkm, PKM_PARAM_ITEM, NULL) == 0 || egg != FALSE) {
            return FALSE;
        }
    }
    if (search->nature != 0) {
        if (search->nature - 1 != PML_PkmGetParam(pkm, PKM_PARAM_NATURE, NULL) || egg != FALSE) {
            return FALSE;
        }
    }
    if (search->ability != 0) {
        if (search->ability != PML_PkmGetParam(pkm, PKM_PARAM_ABILITY, NULL) || egg != FALSE) {
            return FALSE;
        }
    }
    if (search->sex != BOX2_SEARCH_GENDER_ANY) {
        if (search->sex - 1 != PML_PkmGetParam(pkm, PKM_PARAM_SEX, NULL) || egg != FALSE) {
            return FALSE;
        }
    }
    if (search->marks != 0) {
        marks = PML_PkmGetParam(pkm, PKM_PARAM_MARKINGS, NULL);
        for (i = 0; i < BOX2_MARK_COUNT; i++) {
            if ((search->marks & (1 << i)) && !(marks & (1 << i))) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

static u32 GetPokemonIconPalette(Box2SystemWork *syswk, BoxPkm *pkm) {
    if (MatchesSearch(&syswk->search, pkm)) {
        return PokemonIcon_GetPaletteOfPkm(pkm);
    }
    return 3;
}

static void TransferIconChar(Box2AppWork *app, void *character, u32 id, u32 palette) {
    CellActorSystem_WriteCharData(CellActor_GetCharIdx(app->actors[id]), character, 0x200, 0, CELL_ACTOR_VRAM_MAIN);
    CellActor_SetPalette(app->actors[id], (u8)palette, 1);
}

static void SetPokemonIcon(Box2SystemWork *syswk, BoxPkm *pkm, u32 id) {
    NNSG2dCharacterData *character;
    void *buf = ReadPokemonIconChar(syswk->app, pkm, &character);

    TransferIconChar(syswk->app, character->pRawData, id, GetPokemonIconPalette(syswk, pkm));
    GFL_HeapFree(buf);
}

void Box2Obj_SetTrayPokemonIcon(Box2SystemWork *syswk, u32 tray, u32 pos, u32 id) {
    Box2AppWork *app = syswk->app;

    Box2Obj_SetVisible(app, id, FALSE);
    if (Box2Main_GetPokemonParam(syswk, pos, tray, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
        SetPokemonIcon(syswk, Box2Main_GetBoxPkm(syswk, tray, pos), id);
        Box2Obj_SetVisible(app, id, TRUE);
    }
}

void Box2Obj_SetTrayPokemonIcons(Box2SystemWork *syswk) {
    u32 i;

    for (i = 0; i < BOX2_TRAY_POKEMON_MAX; i++) {
        Box2Obj_SetTrayPokemonIcon(syswk, syswk->tray, i, BOX2_ACTOR_POKEICON + i);
    }
}

void Box2Obj_SetPartyPokemonIcons(Box2SystemWork *syswk) {
    u32 count = PokemonParty_GetPkmCount(syswk->param->party);
    u32 i;

    for (i = 0; i < count; i++) {
        SetPokemonIcon(syswk, PokemonParty_ToBoxPkm(PokemonParty_GetPkm(syswk->param->party, i)),
                       syswk->app->pokemonIconId[BOX2_PARTY_POSITION + i]);
        Box2Obj_SetVisible(syswk->app, syswk->app->pokemonIconId[BOX2_PARTY_POSITION + i], FALSE);
    }
}

void Box2Obj_GetIconPosition(u32 pos, s16 *x, s16 *y, u32 mode) {
    if (pos < BOX2_TRAY_POKEMON_MAX) {
        *x = (pos % 6 + 1) * 24;
        *y = pos / 6 * 24 + 48;
    } else {
        pos -= BOX2_TRAY_POKEMON_MAX;
        *x = sPartyPokemonPosition[pos].x;
        *y = sPartyPokemonPosition[pos].y - 144;
        if (mode == BOX2_ICON_POSITION_PARTY_RIGHT) {
            *x += 152;
        }
    }
}

void Box2Obj_PutPartyIconsLeftBelow(Box2SystemWork *syswk, BOOL hideGet) {
    u32 count = PokemonParty_GetPkmCount(syswk->param->party);
    u32 i;

    for (i = 0; i < PARTY_SIZE; i++) {
        u32 id = syswk->app->pokemonIconId[BOX2_PARTY_POSITION + i];

        Box2Obj_SetPosition(syswk->app, id, sPartyPokemonPosition[i].x, sPartyPokemonPosition[i].y,
                            CELL_ACTOR_SURFACE_MAIN);
        Box2Obj_SetIconPriority(syswk->app, BOX2_PARTY_POSITION + i, TRUE);
        if (i < count && (hideGet == FALSE || syswk->pos != BOX2_PARTY_POSITION + i)) {
            Box2Obj_SetVisible(syswk->app, id, TRUE);
        } else {
            Box2Obj_SetVisible(syswk->app, id, FALSE);
        }
    }
}

void Box2Obj_HidePartyRangeIcons(Box2SystemWork *syswk) {
    u32 i;
    u32 pos;
    u32 x;

    if (syswk->pos >= BOX2_PARTY_POSITION) {
        pos = syswk->pos - BOX2_PARTY_POSITION;
        x = pos & 1;
        for (i = 0; i < PARTY_SIZE; i++) {
            if ((i & 1) >= x && (i & 1) < x + syswk->app->rangeWidth && (i >> 1) >= (pos >> 1) &&
                (i >> 1) < (pos >> 1) + syswk->app->rangeHeight) {
                Box2Obj_SetVisible(syswk->app, syswk->app->pokemonIconId[BOX2_PARTY_POSITION + i], FALSE);
            }
        }
    }
}

void Box2Obj_PutPartyIconsRightBelow(Box2SystemWork *syswk) {
    u32 count = PokemonParty_GetPkmCount(syswk->param->party);
    u32 i;

    for (i = 0; i < PARTY_SIZE; i++) {
        u32 id = syswk->app->pokemonIconId[BOX2_PARTY_POSITION + i];

        Box2Obj_SetPosition(syswk->app, id, sPartyPokemonPosition[i].x + 152, sPartyPokemonPosition[i].y,
                            CELL_ACTOR_SURFACE_MAIN);
        Box2Obj_SetIconPriority(syswk->app, BOX2_PARTY_POSITION + i, TRUE);
        if (i < count) {
            Box2Obj_SetVisible(syswk->app, id, TRUE);
        } else {
            Box2Obj_SetVisible(syswk->app, id, FALSE);
        }
    }
}

void Box2Obj_PutPartyIconsLeft(Box2SystemWork *syswk) {
    u32 count = PokemonParty_GetPkmCount(syswk->param->party);
    u32 i;

    for (i = 0; i < PARTY_SIZE; i++) {
        u32 id = syswk->app->pokemonIconId[BOX2_PARTY_POSITION + i];

        Box2Obj_SetPosition(syswk->app, id, sPartyPokemonPosition[i].x, sPartyPokemonPosition[i].y - 144,
                            CELL_ACTOR_SURFACE_MAIN);
        Box2Obj_SetIconPriority(syswk->app, BOX2_PARTY_POSITION + i, TRUE);
        if (i < count) {
            Box2Obj_SetVisible(syswk->app, id, TRUE);
        } else {
            Box2Obj_SetVisible(syswk->app, id, FALSE);
        }
    }
}

void Box2Obj_PutPartyIconsRight(Box2SystemWork *syswk) {
    u32 count = PokemonParty_GetPkmCount(syswk->param->party);
    u32 i;

    for (i = 0; i < PARTY_SIZE; i++) {
        u32 id = syswk->app->pokemonIconId[BOX2_PARTY_POSITION + i];

        Box2Obj_SetPosition(syswk->app, id, sPartyPokemonPosition[i].x + 152, sPartyPokemonPosition[i].y - 144,
                            CELL_ACTOR_SURFACE_MAIN);
        Box2Obj_SetIconPriority(syswk->app, BOX2_PARTY_POSITION + i, TRUE);
        if (i < count) {
            Box2Obj_SetVisible(syswk->app, id, TRUE);
        } else {
            Box2Obj_SetVisible(syswk->app, id, FALSE);
        }
    }
}

void Box2Obj_SetIconPriority(Box2AppWork *app, u32 iconPosition, BOOL put) {
    u32 id = app->pokemonIconId[iconPosition];

    if (put == FALSE) {
        SetBgPriority(app, id, 0);
        SetSoftPriority(app, id, 20);
    } else {
        if (iconPosition < BOX2_TRAY_POKEMON_MAX || iconPosition == BOX2_BOXLIST_POSITION) {
            SetBgPriority(app, id, 3);
        } else {
            SetBgPriority(app, id, 1);
        }
        SetSoftPriority(app, id, 146 - iconPosition * 2);
    }
}

void Box2Obj_SetIconPriorityAt(Box2AppWork *app, u32 iconPosition, u32 pos, BOOL put) {
    u32 id = app->pokemonIconId[iconPosition];

    if (put == FALSE) {
        SetBgPriority(app, id, 0);
        SetSoftPriority(app, id, 20);
    } else {
        if (pos < BOX2_TRAY_POKEMON_MAX) {
            SetBgPriority(app, id, 3);
        } else {
            SetBgPriority(app, id, 1);
        }
        SetSoftPriority(app, id, 146 - pos * 2);
    }
}

void Box2Obj_ScrollTrayIcons(Box2SystemWork *syswk, s32 mv) {
    s16 start;
    int end;
    s16 x;
    s16 y;
    u16 i;
    u32 id;

    if (mv >= 0) {
        end = 176;
        start = -8;
    } else {
        end = -8;
        start = 176;
    }
    for (i = 0; i < BOX2_TRAY_POKEMON_MAX; i++) {
        id = syswk->app->pokemonIconId[i];
        Box2Obj_GetPosition(syswk->app, id, &x, &y, CELL_ACTOR_SURFACE_MAIN);
        x = x + mv;
        if (x == end) {
            x = start;
            TransferIconChar(syswk->app, syswk->app->pokemonIconChar[i], id, syswk->app->pokemonIconPalette[i]);
            Box2Obj_SetVisible(syswk->app, id, syswk->app->pokemonIconExist[i]);
            if (syswk->app->boxJumpOpen == 0 &&
                (syswk->param->mode == BOX2_MODE_MOVE_ITEMS || syswk->param->mode == BOX2_MODE_DREAM_WORLD)) {
                SetIconBlendChecked(syswk, i);
            }
        }
        Box2Obj_SetPosition(syswk->app, id, x, y, CELL_ACTOR_SURFACE_MAIN);
    }
}

void Box2Obj_MovePartyIconsWithFrame(Box2SystemWork *syswk) {
    s8 x;
    s8 y;
    s16 px;
    s16 py;
    u16 i;

    BGWindowFrame_GetPosition(syswk->app->bgWindowFrame, BOX2_FRAME_PARTY, &x, &y);
    py = y * 8;
    px = x * 8;
    for (i = 0; i < PARTY_SIZE; i++) {
        Box2Obj_SetPosition(syswk->app, syswk->app->pokemonIconId[BOX2_PARTY_POSITION + i],
                            px + sPartyFramePokemonPosition[i][0], py + sPartyFramePokemonPosition[i][1],
                            CELL_ACTOR_SURFACE_MAIN);
    }
}

void Box2PokemonFree_Start(Box2PokemonFreeWork *work) {
    CellActorScale scale;
    CellActorPosition center;

    work->scale = 4096.0f;
    work->scaleCount = 0;
    CellActor_SetAffineMode(work->cap, NNS_G2D_RND_AFFINE_OVERWRITE_NORMAL);
    scale.x = work->scale;
    scale.y = work->scale;
    CellActor_SetScale(work->cap, &scale);
    center.x = 0;
    center.y = 8;
    CellActor_SetAffineCenter(work->cap, &center);
}

BOOL Box2PokemonFree_Shrink(Box2PokemonFreeWork *work) {
    CellActorScale scale;

    work->scaleCount++;
    work->scale -= 102.0f;
    if (work->scaleCount == 40) {
        return FALSE;
    }
    scale.x = work->scale;
    scale.y = work->scale;
    CellActor_SetScale(work->cap, &scale);
    return TRUE;
}

BOOL Box2PokemonFree_Grow(Box2PokemonFreeWork *work) {
    CellActorScale scale;

    work->scaleCount -= 2;
    work->scale += 102.0f;
    work->scale += 102.0f;
    if (work->scaleCount == 0) {
        return FALSE;
    }
    scale.x = work->scale;
    scale.y = work->scale;
    CellActor_SetScale(work->cap, &scale);
    return TRUE;
}

void Box2PokemonFree_End(Box2PokemonFreeWork *work) {
    CellActor_SetVisible(work->cap, FALSE);
    Box2PokemonFree_ResetActor(work);
}

void Box2PokemonFree_ResetActor(Box2PokemonFreeWork *work) {
    CellActorScale scale;
    CellActorPosition center;

    center.x = 0;
    center.y = 0;
    CellActor_SetAffineCenter(work->cap, &center);
    scale.x = FX32_ONE;
    scale.y = FX32_ONE;
    CellActor_SetScale(work->cap, &scale);
    CellActor_SetAffineMode(work->cap, NNS_G2D_RND_AFFINE_OVERWRITE_NONE);
}

static void SetIconsBlend(Box2SystemWork *syswk, BOOL blend, u32 start, u32 end, BOOL check) {
    u32 i;

    if (check == TRUE) {
        if (syswk->param->mode == BOX2_MODE_DREAM_WORLD) {
            for (i = start; i < end; i++) {
                if (Box2Main_IsSpeciesSendable(syswk, i) == TRUE &&
                    Box2Main_GetPokemonParam(syswk, i, syswk->tray, PKM_PARAM_IS_EGG, NULL) == 0) {
                    SetBlend(syswk->app, syswk->app->pokemonIconId[i], FALSE);
                } else {
                    SetBlend(syswk->app, syswk->app->pokemonIconId[i], TRUE);
                }
            }
        } else {
            for (i = start; i < end; i++) {
                if (Box2Main_GetPokemonParam(syswk, i, syswk->tray, PKM_PARAM_ITEM, NULL) == 0) {
                    SetBlend(syswk->app, syswk->app->pokemonIconId[i], TRUE);
                } else {
                    SetBlend(syswk->app, syswk->app->pokemonIconId[i], FALSE);
                }
            }
        }
    } else {
        for (i = start; i < end; i++) {
            SetBlend(syswk->app, syswk->app->pokemonIconId[i], blend);
        }
    }
}

void Box2Obj_SetIconsBlend(Box2SystemWork *syswk, u32 flags, BOOL blend) {
    BOOL check;

    if (flags & BOX2_ICON_CHECK_ELIGIBILITY) {
        check = TRUE;
    } else {
        check = FALSE;
    }
    if (flags & BOX2_ICON_GROUP_TRAY) {
        SetIconsBlend(syswk, blend, 0, BOX2_TRAY_POKEMON_MAX, check);
    }
    if (flags & BOX2_ICON_GROUP_PARTY_AND_HELD) {
        SetIconsBlend(syswk, blend, BOX2_TRAY_POKEMON_MAX, NELEMS(syswk->app->pokemonIconId), check);
    }
}

void Box2Obj_SetIconBlend(Box2AppWork *app, u32 iconPosition, BOOL blend) {
    SetBlend(app, app->pokemonIconId[iconPosition], blend);
}

static void SetIconBlendChecked(Box2SystemWork *syswk, u32 pos) {
    SetIconsBlend(syswk, TRUE, pos, pos + 1, TRUE);
}

void Box2Obj_PickUpRangeIcons(Box2SystemWork *syswk, u32 pos, int width, int height) {
    int i;
    int j;
    Box2AppWork *app;
    unsigned int y;
    u32 x;
    unsigned int rowWidth;
    s16 px;
    s16 py;
    u8 tmp;

    app = syswk->app;
    rowWidth = Box2Main_GetRowWidth(syswk, pos);
    x = pos % rowWidth;
    y = pos / rowWidth;
    for (j = 0; j < height; j++) {
        for (i = 0; i < width; i++) {
            Box2Obj_GetPosition(app, app->pokemonIconId[x + (y + j) * rowWidth + i], &px, &py, CELL_ACTOR_SURFACE_MAIN);
            tmp = app->pokemonIconId[BOX2_BOXLIST_POSITION + j * width + i];
            app->pokemonIconId[BOX2_BOXLIST_POSITION + j * width + i] = app->pokemonIconId[x + (y + j) * rowWidth + i];
            app->pokemonIconId[x + (y + j) * rowWidth + i] = tmp;
            Box2Obj_SetPosition(app, app->pokemonIconId[x + (y + j) * rowWidth + i], px, py, CELL_ACTOR_SURFACE_MAIN);
            Box2Obj_SetIconPriority(app, x + (y + j) * rowWidth + i, TRUE);
        }
    }
    app->rangeWidth = width;
    app->rangeHeight = height;
}

void Box2Obj_PutDownRangeIcons(Box2AppWork *app, u32 pos, int width, int height) {
    s16 px;
    s16 py;
    u32 x;
    unsigned int y;
    int i;
    int j;
    u8 tmp;

    Box2Obj_GetPosition(app, app->pokemonIconId[BOX2_BOXLIST_POSITION], &px, &py, CELL_ACTOR_SURFACE_MAIN);
    x = pos % 6;
    y = pos / 6;
    for (j = 0; j < height; j++) {
        for (i = 0; i < width; i++) {
            Box2Obj_GetPosition(app, app->pokemonIconId[BOX2_BOXLIST_POSITION + j * 6 + i], &px, &py,
                                CELL_ACTOR_SURFACE_MAIN);
            tmp = app->pokemonIconId[x + (y + j) * 6 + i];
            app->pokemonIconId[x + (y + j) * 6 + i] = app->pokemonIconId[BOX2_BOXLIST_POSITION + j * 6 + i];
            app->pokemonIconId[BOX2_BOXLIST_POSITION + j * 6 + i] = tmp;

            Box2Obj_SetPosition(app, app->pokemonIconId[BOX2_BOXLIST_POSITION + j * 6 + i], px, py,
                                CELL_ACTOR_SURFACE_MAIN);
        }
    }
}

void Box2Obj_MoveHeldIcons(Box2SystemWork *syswk) {
    s16 x;
    s16 y;
    int j;
    int i;

    if (syswk->pickState != BOX2_PICK_NONE) {
        Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_CURSOR, &x, &y, CELL_ACTOR_SURFACE_MAIN);
        if (syswk->param->mode == BOX2_MODE_MOVE_ITEMS) {
            y += 8;
            Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_ITEM_ICON, x, y, CELL_ACTOR_SURFACE_MAIN);
        } else {
            y += 4;
            for (j = 0; j < syswk->app->rangeHeight; j++) {
                for (i = 0; i < syswk->app->rangeWidth; i++) {
                    Box2Obj_SetPosition(
                        syswk->app, syswk->app->pokemonIconId[BOX2_BOXLIST_POSITION + j * syswk->app->rangeWidth + i],
                        x + i * 24, y + j * 24, CELL_ACTOR_SURFACE_MAIN);
                }
            }
            Box2Obj_PutRangeCount(syswk->app, x, y + 9);
        }
        if (syswk->param->mode == BOX2_MODE_MOVE_ITEMS) {
            Box2Obj_MoveItemOutline(syswk->app);
        } else {
            if (syswk->app->actors[BOX2_ACTOR_ITEM_OUTLINE] == NULL) {
                Box2Obj_PutPokemonOutline(syswk);
            }
            if (syswk->moveMode != BOX2_MOVE_MODE_RANGE) {
                Box2Obj_MoveOutlineToIcon(syswk->app, BOX2_BOXLIST_POSITION);
            } else {
                Box2Obj_ShowPokemonOutline(syswk, FALSE);
            }
        }
    }
}

void Box2Obj_UpdatePokemonIconPalette(Box2SystemWork *syswk, u32 tray, u32 pos) {
    u32 palette = GetPokemonIconPalette(syswk, Box2Main_GetBoxPkm(syswk, tray, pos));

    if (pos < BOX2_TRAY_POKEMON_MAX) {
        syswk->app->pokemonIconPalette[pos] = palette;
    }
    SetPalette(syswk->app, syswk->app->pokemonIconId[pos], palette);
}

static void ClearPokemonGraphicResources(Box2AppWork *app) {
    app->characterResource[BOX2_CHAR_POKEMON_GRAPHIC_FIRST] = BOX2_RESOURCE_NONE;
    app->paletteResource[BOX2_PALETTE_POKEMON_GRAPHIC_FIRST] = BOX2_RESOURCE_NONE;
    app->cellResource[BOX2_CELL_POKEMON_GRAPHIC_FIRST] = BOX2_RESOURCE_NONE;
    app->characterResource[BOX2_CHAR_POKEMON_GRAPHIC_SECOND] = BOX2_RESOURCE_NONE;
    app->paletteResource[BOX2_PALETTE_POKEMON_GRAPHIC_SECOND] = BOX2_RESOURCE_NONE;
    app->cellResource[BOX2_CELL_POKEMON_GRAPHIC_SECOND] = BOX2_RESOURCE_NONE;
}

void Box2Obj_ShowPokemonGraphic(Box2SystemWork *syswk, Box2PokemonInfo *info, u32 id) {
    u32 *character;
    u32 *palette;
    u32 *cell;
    u32 other;
    u16 paletteOffset;
    ArcTool *arc;
    BOOL encrypted;

    if (syswk->app->pokemonGraphicSwap == 0) {
        character = &syswk->app->characterResource[BOX2_CHAR_POKEMON_GRAPHIC_FIRST];
        palette = &syswk->app->paletteResource[BOX2_PALETTE_POKEMON_GRAPHIC_FIRST];
        cell = &syswk->app->cellResource[BOX2_CELL_POKEMON_GRAPHIC_FIRST];
        paletteOffset = 0x60;
        other = id + 1;
    } else {
        character = &syswk->app->characterResource[BOX2_CHAR_POKEMON_GRAPHIC_SECOND];
        palette = &syswk->app->paletteResource[BOX2_PALETTE_POKEMON_GRAPHIC_SECOND];
        cell = &syswk->app->cellResource[BOX2_CELL_POKEMON_GRAPHIC_SECOND];
        paletteOffset = 0x80;
        other = id;
        id++;
    }
    if (syswk->app->actors[id] != NULL) {
        CellActor_Delete(syswk->app->actors[id]);
        CellActorSystem_FreeChars(*character);
        CellActorSystem_FreePltt(*palette);
        CellActorSystem_FreeCellAnims(*cell);
    }
    arc = MakePokemonGraphicArcHandle(HEAPID_BOX2_APP);
    encrypted = PML_PkmDecrypt(info->pkm);
    *character = PokemonGraphic_LoadCellActorCharsByBoxData(arc, info->pkm, POKEMON_GRAPHIC_DIRECTION_FRONT,
                                                            CELL_ACTOR_VRAM_SUB, HEAPID_BOX2_APP);
    *palette = PokemonGraphic_LoadCellActorPaletteByBoxData(arc, info->pkm, POKEMON_GRAPHIC_DIRECTION_FRONT,
                                                            CELL_ACTOR_VRAM_SUB, paletteOffset, HEAPID_BOX2_APP);
    *cell = PokemonGraphic_LoadCellActorCellAnimsByBoxData(info->pkm, POKEMON_GRAPHIC_DIRECTION_FRONT, 2,
                                                           CELL_ACTOR_VRAM_SUB, HEAPID_BOX2_APP);
    PML_PkmReEncrypt(info->pkm, encrypted);
    GFL_ArcToolFree(arc);
    syswk->app->actors[id] = CreateActor(syswk->app, &sActorData[id]);
    Box2Obj_SetVisible(syswk->app, id, TRUE);
    if (syswk->app->actors[other] != NULL) {
        Box2Obj_SetVisible(syswk->app, other, FALSE);
    }
    syswk->app->pokemonGraphicSwap ^= 1;
}

static void LoadInfoResources(Box2AppWork *app) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_BOX2_APP | HEAPID_TAIL_BIT);
    u32 i;

    for (i = 0; i < 17; i++) {
        app->characterResource[BOX2_CHAR_TYPE_ICON_FIRST + i] = CellActorSystem_LoadChars(
            arc, AppMenuCommon_GetTypeIconCharFile(i), FALSE, CELL_ACTOR_VRAM_SUB, HEAPID_BOX2_APP);
    }
    app->cellResource[BOX2_CELL_TYPE_ICON] =
        CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetTypeIconCellFile(BOX2_OBJ_MAPPING_128K),
                                      AppMenuCommon_GetTypeIconAnimFile(BOX2_OBJ_MAPPING_128K), HEAPID_BOX2_APP);
    app->paletteResource[BOX2_PALETTE_TYPE_ICON] =
        CellActorSystem_LoadPltt(arc, AppMenuCommon_GetTypeIconPaletteFile(), CELL_ACTOR_VRAM_SUB, 0, HEAPID_BOX2_APP);
    app->characterResource[BOX2_CHAR_MARK_SUB] = CellActorSystem_LoadChars(
        arc, AppMenuCommon_GetMarkingIconCharFile(BOX2_OBJ_MAPPING_128K), FALSE, CELL_ACTOR_VRAM_SUB, HEAPID_BOX2_APP);
    app->cellResource[BOX2_CELL_MARK_SUB] =
        CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetMarkingIconCellFile(BOX2_OBJ_MAPPING_128K),
                                      AppMenuCommon_GetMarkingIconAnimFile(BOX2_OBJ_MAPPING_128K), HEAPID_BOX2_APP);
    app->paletteResource[BOX2_PALETTE_MARK_SUB] = CellActorSystem_LoadPltt(
        arc, AppMenuCommon_GetMarkingIconPaletteFile(), CELL_ACTOR_VRAM_SUB, 0xa0, HEAPID_BOX2_APP);
    app->characterResource[BOX2_CHAR_POKERUS] = CellActorSystem_LoadChars(
        arc, AppMenuCommon_GetPokerusIconCharFile(BOX2_OBJ_MAPPING_128K), FALSE, CELL_ACTOR_VRAM_SUB, HEAPID_BOX2_APP);
    app->cellResource[BOX2_CELL_POKERUS] =
        CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetPokerusIconCellFile(BOX2_OBJ_MAPPING_128K),
                                      AppMenuCommon_GetPokerusIconAnimFile(BOX2_OBJ_MAPPING_128K), HEAPID_BOX2_APP);
    app->paletteResource[BOX2_PALETTE_POKERUS] = CellActorSystem_LoadPltt(
        arc, AppMenuCommon_GetPokerusIconPaletteFile(), CELL_ACTOR_VRAM_SUB, 0xc0, HEAPID_BOX2_APP);
    app->characterResource[BOX2_CHAR_MARK_MAIN] = CellActorSystem_LoadChars(
        arc, AppMenuCommon_GetMarkingIconCharFile(BOX2_OBJ_MAPPING_128K), FALSE, CELL_ACTOR_VRAM_MAIN, HEAPID_BOX2_APP);
    app->cellResource[BOX2_CELL_MARK_MAIN] =
        CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetMarkingIconCellFile(BOX2_OBJ_MAPPING_128K),
                                      AppMenuCommon_GetMarkingIconAnimFile(BOX2_OBJ_MAPPING_128K), HEAPID_BOX2_APP);
    app->paletteResource[BOX2_PALETTE_MARK_MAIN] = CellActorSystem_LoadPltt(
        arc, AppMenuCommon_GetMarkingIconPaletteFile(), CELL_ACTOR_VRAM_MAIN, 0x1c0, HEAPID_BOX2_APP);
    app->characterResource[BOX2_CHAR_SEARCH_BUTTON] =
        CellActorSystem_LoadChars(arc, 175, FALSE, CELL_ACTOR_VRAM_MAIN, HEAPID_BOX2_APP);
    app->cellResource[BOX2_CELL_SEARCH_BUTTON] = CellActorSystem_LoadCellAnims(arc, 174, 173, HEAPID_BOX2_APP);
    GFL_ArcToolFree(arc);
}

static void CreateTypeIconActors(Box2AppWork *app) {
    Box2ActorData data = sTypeIconData;
    u32 i;

    for (i = 0; i < 17; i++) {
        data.character = BOX2_CHAR_TYPE_ICON_FIRST + i;
        app->actors[BOX2_ACTOR_TYPE_ICON + i] = CreateActor(app, &data);
        CellActor_SetPalette(app->actors[BOX2_ACTOR_TYPE_ICON + i], AppMenuCommon_GetTypeIconPaletteIndex(i), 1);
        Box2Obj_SetVisible(app, 32 + i, FALSE);
    }
}

static void ShowTypeIcons(Box2AppWork *app, u32 type1, u32 type2) {
    u32 id = BOX2_ACTOR_TYPE_ICON + type1;

    Box2Obj_SetVisible(app, id, TRUE);
    Box2Obj_SetPosition(app, id, 88, 56, CELL_ACTOR_SURFACE_SUB);
    if (type2 != 0 && type1 != type2) {
        id = BOX2_ACTOR_TYPE_ICON + type2;
        Box2Obj_SetVisible(app, id, TRUE);
        Box2Obj_SetPosition(app, id, 122, 56, CELL_ACTOR_SURFACE_SUB);
    }
}

void Box2Obj_PutTypeIcons(Box2AppWork *app, Box2PokemonInfo *info) {
    u32 i;

    for (i = BOX2_ACTOR_TYPE_ICON; i < BOX2_ACTOR_TYPE_ICON + 17; i++) {
        Box2Obj_SetVisible(app, i, FALSE);
    }
    if (info->egg == 0) {
        ShowTypeIcons(app, info->type1, info->type2);
    }
}

static void LoadItemIconPalette(Box2AppWork *app) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_ITEMGRA, HEAPID_BOX2_APP);

    app->paletteResource[BOX2_PALETTE_ITEM_ICON] = CellActorSystem_LoadPltt(
        arc, GetItemGraphicsDataID(0, ITEM_FILE_ICON_PLTT), CELL_ACTOR_VRAM_MAIN, 0x1a0, HEAPID_BOX2_APP);
    GFL_ArcToolFree(arc);
}

void Box2Obj_SetItemIcon(Box2AppWork *app, u16 item) {
    NNSG2dCharacterData *character;
    NNSG2dPaletteData *palette;
    void *buf;

    buf = GFL_G2DIOReadOBJNCGR(PML_ItemGetIconArcID(), GetItemGraphicsDataID(item, ITEM_FILE_ICON_CHAR), FALSE,
                               &character, HEAPID_BOX2_APP);
    CellActorSystem_ReplaceCharData(CellActor_GetCharIdx(app->actors[BOX2_ACTOR_ITEM_ICON]), character);
    GFL_HeapFree(buf);
    buf = GFL_G2DIOReadNCLR(PML_ItemGetIconArcID(), GetItemGraphicsDataID(item, ITEM_FILE_ICON_PLTT), &palette,
                            HEAPID_BOX2_APP);
    CellActorSystem_ReplacePlttData(CellActor_GetPlttIdx(app->actors[BOX2_ACTOR_ITEM_ICON]), palette, 1);
    GFL_HeapFree(buf);
}

void Box2Obj_SetItemIconAffine(Box2AppWork *app, BOOL affine) {
    CellActorPosition center;

    if (affine == TRUE) {
        CellActor_SetAffineMode(app->actors[BOX2_ACTOR_ITEM_ICON], NNS_G2D_RND_AFFINE_OVERWRITE_NORMAL);
        center.x = 12;
        center.y = 12;
        CellActor_SetAffineCenter(app->actors[BOX2_ACTOR_ITEM_ICON], &center);
    } else {
        center.x = 0;
        center.y = 0;
        CellActor_SetAffineCenter(app->actors[BOX2_ACTOR_ITEM_ICON], &center);
        CellActor_SetAffineMode(app->actors[BOX2_ACTOR_ITEM_ICON], NNS_G2D_RND_AFFINE_OVERWRITE_NONE);
    }
}

void Box2Obj_SetItemIconPosition(Box2AppWork *app, s16 x, s16 y) {
    Box2Obj_SetPosition(app, BOX2_ACTOR_ITEM_ICON, x, y, CELL_ACTOR_SURFACE_MAIN);
}

void Box2Obj_PutItemIconAtIcon(Box2AppWork *app, u32 pos, u32 mode) {
    s16 x;
    s16 y;

    Box2Obj_GetIconPosition(pos, &x, &y, mode);
    Box2Obj_SetItemIconPosition(app, x + 8, y + 8);
}

void Box2Obj_PutItemIconAtCursor(Box2AppWork *app, u32 pos, u32 mode) {
    s16 x;
    s16 y;

    Box2Obj_GetIconPosition(pos, &x, &y, mode);
    Box2Obj_SetItemIconPosition(app, x, y + 4);
}

void Box2Obj_InitItemOutline(Box2AppWork *app) {
    Box2ActorData data;
    s16 x;
    s16 y;
    u32 i;

    if (app->getItem != 0) {
        Box2Obj_GetPosition(app, BOX2_ACTOR_ITEM_ICON, &x, &y, CELL_ACTOR_SURFACE_MAIN);
        if (app->actors[BOX2_ACTOR_ITEM_OUTLINE] == NULL) {
            data = sActorData[BOX2_ACTOR_ITEM_ICON];
            data.setup.priority = CellActor_GetPriority(app->actors[BOX2_ACTOR_ITEM_ICON]) + 1;
            data.setup.bgPriority = CellActor_GetBgPriority(app->actors[BOX2_ACTOR_ITEM_ICON]);
            data.character = BOX2_CHAR_ITEM_ICON;
            data.paletteResource = BOX2_PALETTE_BOX_UI;
            data.palette = 1;
            for (i = 0; i < 8; i++) {
                data.setup.x = x + sItemOutlineX[i];
                data.setup.y = y + sItemOutlineY[i];
                app->actors[BOX2_ACTOR_ITEM_OUTLINE + i] = CreateActor(app, &data);
                CellActor_SetPalette(app->actors[BOX2_ACTOR_ITEM_OUTLINE + i], (u8)data.palette, 1);
                Box2Obj_SetVisible(app, BOX2_ACTOR_ITEM_OUTLINE + i, FALSE);
            }
        } else {
            u32 priority = CellActor_GetPriority(app->actors[BOX2_ACTOR_ITEM_ICON]);
            u32 bgPriority = CellActor_GetBgPriority(app->actors[BOX2_ACTOR_ITEM_ICON]);

            for (i = 0; i < 8; i++) {
                Box2Obj_SetPosition(app, BOX2_ACTOR_ITEM_OUTLINE + i, x + sItemOutlineX[i], y + sItemOutlineY[i],
                                    CELL_ACTOR_SURFACE_MAIN);
                SetSoftPriority(app, BOX2_ACTOR_ITEM_OUTLINE + i, priority + 1);
                SetBgPriority(app, BOX2_ACTOR_ITEM_OUTLINE + i, bgPriority);
                Box2Obj_SetVisible(app, BOX2_ACTOR_ITEM_OUTLINE + i, FALSE);
            }
        }
    }
}

void Box2Obj_ShowItemOutline(Box2AppWork *app) {
    u32 i;

    for (i = 0; i < 8; i++) {
        Box2Obj_SetVisible(app, BOX2_ACTOR_ITEM_OUTLINE + i, TRUE);
    }
}

void Box2Obj_MoveItemOutline(Box2AppWork *app) {
    s16 x;
    s16 y;
    u32 i;

    if (app->actors[BOX2_ACTOR_ITEM_OUTLINE] != NULL) {
        Box2Obj_GetPosition(app, BOX2_ACTOR_ITEM_ICON, &x, &y, CELL_ACTOR_SURFACE_MAIN);
        for (i = 0; i < 8; i++) {
            Box2Obj_SetPosition(app, BOX2_ACTOR_ITEM_OUTLINE + i, x + sItemOutlineX[i], y + sItemOutlineY[i],
                                CELL_ACTOR_SURFACE_MAIN);
        }
    }
}

static void CreateFixedActors(Box2SystemWork *syswk) {
    Box2AppWork *app = syswk->app;
    u32 i;

    app->actors[BOX2_ACTOR_SCROLL_LEFT] = CreateActor(app, &sActorData[BOX2_ACTOR_SCROLL_LEFT]);
    app->actors[BOX2_ACTOR_SCROLL_RIGHT] = CreateActor(app, &sActorData[BOX2_ACTOR_SCROLL_RIGHT]);
    app->actors[BOX2_ACTOR_TRAY_HIGHLIGHT] = CreateActor(app, &sActorData[BOX2_ACTOR_TRAY_HIGHLIGHT]);
    app->actors[BOX2_ACTOR_BOX_NAME_FRAME] = CreateActor(app, &sActorData[BOX2_ACTOR_BOX_NAME_FRAME]);
    app->actors[BOX2_ACTOR_CURSOR] = CreateActor(app, &sActorData[BOX2_ACTOR_CURSOR]);
    app->actors[BOX2_ACTOR_UNUSED] = CreateActor(app, &sActorData[BOX2_ACTOR_UNUSED]);
    app->actors[BOX2_ACTOR_ITEM_ICON] = CreateActor(app, &sActorData[BOX2_ACTOR_ITEM_ICON]);
    app->actors[BOX2_ACTOR_BACK_BUTTON] = CreateActor(app, &sActorData[BOX2_ACTOR_BACK_BUTTON]);
    app->actors[BOX2_ACTOR_CLOSE_BUTTON] = CreateActor(app, &sActorData[BOX2_ACTOR_CLOSE_BUTTON]);
    app->actors[BOX2_ACTOR_SUMMARY_BUTTON] = CreateActor(app, &sActorData[BOX2_ACTOR_SUMMARY_BUTTON]);
    app->actors[BOX2_ACTOR_MENU_MODE] = CreateActor(app, &sActorData[BOX2_ACTOR_MENU_MODE]);
    app->actors[BOX2_ACTOR_SINGLE_MODE] = CreateActor(app, &sActorData[BOX2_ACTOR_SINGLE_MODE]);
    app->actors[BOX2_ACTOR_RANGE_MODE] = CreateActor(app, &sActorData[BOX2_ACTOR_RANGE_MODE]);
    for (i = 0; i < 6; i++) {
        app->actors[BOX2_ACTOR_MARK_MAIN + i] = CreateActor(app, &sActorData[BOX2_ACTOR_MARK_MAIN + i]);
        app->actors[BOX2_ACTOR_MARK_SUB + i] = CreateActor(app, &sActorData[BOX2_ACTOR_MARK_SUB + i]);
    }
    app->actors[BOX2_ACTOR_SHINY] = CreateActor(app, &sActorData[BOX2_ACTOR_SHINY]);
    app->actors[BOX2_ACTOR_POKERUS_CURED] = CreateActor(app, &sActorData[BOX2_ACTOR_POKERUS_CURED]);
    app->actors[BOX2_ACTOR_POKERUS_ACTIVE] = CreateActor(app, &sActorData[BOX2_ACTOR_POKERUS_ACTIVE]);
    app->actors[BOX2_ACTOR_SEARCH_BUTTON] = CreateActor(app, &sActorData[BOX2_ACTOR_SEARCH_BUTTON]);
    app->actors[BOX2_ACTOR_RANGE_COUNT] = CreateActor(app, &sActorData[BOX2_ACTOR_RANGE_COUNT]);
    Box2Obj_SetVisible(app, BOX2_ACTOR_UNUSED, FALSE);
    Box2Obj_SetVisible(app, BOX2_ACTOR_ITEM_ICON, FALSE);
    Box2Obj_SetVisible(app, BOX2_ACTOR_SHINY, FALSE);
    Box2Obj_SetVisible(app, BOX2_ACTOR_POKERUS_CURED, FALSE);
    Box2Obj_SetVisible(app, BOX2_ACTOR_POKERUS_ACTIVE, FALSE);
    Box2Obj_SetVisible(app, BOX2_ACTOR_RANGE_COUNT, FALSE);
    for (i = 0; i < 16; i++) {
        app->actors[BOX2_ACTOR_RANGE_DOT + i] = CreateActor(app, &sRangeDotData);
        Box2Obj_SetVisible(app, BOX2_ACTOR_RANGE_DOT + i, FALSE);
    }
    Box2Obj_SetToolButtons(syswk, BOX2_ACTOR_MENU_MODE, TRUE);
}

void Box2Obj_SetToolButtons(Box2SystemWork *syswk, unsigned int set, BOOL visible) {
    int i;

    if (syswk->param->mode != BOX2_MODE_MOVE_POKEMON && syswk->param->mode != BOX2_MODE_BATTLE_BOX &&
        syswk->param->mode != BOX2_MODE_MOVE_ITEMS) {
        for (i = 9; i <= 11; i++) {
            Box2Obj_SetVisible(syswk->app, i, FALSE);
        }
    } else {
        for (i = 0; i < 3; i++) {
            Box2Obj_SetAnim(syswk->app, 9 + i, sButtonAnims[set - 9][i]);
            Box2Obj_SetVisible(syswk->app, 9 + i, visible);
        }
        if (syswk->param->mode == BOX2_MODE_MOVE_ITEMS) {
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_RANGE_MODE, FALSE);
        }
    }
}

void Box2Obj_SetCursorAnim(Box2SystemWork *syswk, u32 anim) {
    if (syswk->moveMode == BOX2_MOVE_MODE_SINGLE) {
        anim += 4;
    } else if (syswk->moveMode == BOX2_MOVE_MODE_RANGE) {
        anim += 9;
    }
    Box2Obj_SetAnim(syswk->app, BOX2_ACTOR_CURSOR, anim);
}

void Box2Obj_ShowCursor(Box2SystemWork *syswk, BOOL show) {
    if (show == TRUE) {
        if (CursorMove_IsCursorVisible(syswk->app->cursorMove) == TRUE) {
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, TRUE);
        }
    } else {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CURSOR, FALSE);
    }
}

void Box2Obj_PutPokemonOutline(Box2SystemWork *syswk) {
    Box2Obj_PutPokemonOutlineAt(syswk, syswk->pos);
}

void Box2Obj_PutPokemonOutlineAt(Box2SystemWork *syswk, u32 pos) {
    Box2ActorData data;
    NNSG2dImageProxy proxy;
    s16 x;
    s16 y;
    Box2AppWork *app;
    u32 id;
    u16 i;

    if (pos != BOX2_GET_NONE) {
        app = syswk->app;
        id = app->pokemonIconId[pos];
        Box2Obj_GetPosition(app, id, &x, &y, CELL_ACTOR_SURFACE_MAIN);
        if (app->actors[BOX2_ACTOR_ITEM_OUTLINE] == NULL) {
            data = sPokemonIconData;
            data.setup.priority = CellActor_GetPriority(app->actors[id]) + 1;
            data.setup.bgPriority = CellActor_GetBgPriority(app->actors[id]);
            data.character = id - BOX2_ACTOR_POKEICON;
            data.paletteResource = BOX2_PALETTE_BOX_UI;
            data.palette = 1;
            for (i = 0; i < 8; i++) {
                data.setup.x = x + sItemOutlineX[i];
                data.setup.y = y + sItemOutlineY[i];
                app->actors[BOX2_ACTOR_ITEM_OUTLINE + i] = CreateActor(app, &data);
                CellActor_SetPalette(app->actors[BOX2_ACTOR_ITEM_OUTLINE + i], (u8)data.palette, 1);
            }
        } else {
            u32 priority;
            u32 bgPriority;

            CellActor_GetImageProxy(app->actors[id], &proxy);
            priority = CellActor_GetPriority(app->actors[id]);
            bgPriority = CellActor_GetBgPriority(app->actors[id]);
            for (i = 0; i < 8; i++) {
                CellActor_SetImageProxy(app->actors[BOX2_ACTOR_ITEM_OUTLINE + i], &proxy);
                Box2Obj_SetPosition(app, BOX2_ACTOR_ITEM_OUTLINE + i, x + sItemOutlineX[i], y + sItemOutlineY[i],
                                    CELL_ACTOR_SURFACE_MAIN);
                SetSoftPriority(app, BOX2_ACTOR_ITEM_OUTLINE + i, priority + 1);
                SetBgPriority(app, BOX2_ACTOR_ITEM_OUTLINE + i, bgPriority);
                Box2Obj_SetVisible(app, BOX2_ACTOR_ITEM_OUTLINE + i, TRUE);
            }
        }
    }
}

void Box2Obj_ShowPokemonOutline(Box2SystemWork *syswk, BOOL visible) {
    u32 i;
    u32 id;

    for (i = 0; i < 8; i++) {
        if (syswk->app->actors[BOX2_ACTOR_ITEM_OUTLINE + i] != NULL) {
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_ITEM_OUTLINE + i, visible);
            if (visible == TRUE && syswk->pos != BOX2_GET_NONE) {
                id = syswk->app->pokemonIconId[syswk->pos];
                SetSoftPriority(syswk->app, BOX2_ACTOR_ITEM_OUTLINE + i,
                                CellActor_GetPriority(syswk->app->actors[id]) + 1);
                SetBgPriority(syswk->app, BOX2_ACTOR_ITEM_OUTLINE + i, CellActor_GetBgPriority(syswk->app->actors[id]));
            }
        }
    }
}

void Box2Obj_UpdateOutlinePriority(Box2SystemWork *syswk, u32 pos) {
    u32 id = syswk->app->pokemonIconId[pos];
    u32 priority = CellActor_GetPriority(syswk->app->actors[id]);
    u32 bgPriority = CellActor_GetBgPriority(syswk->app->actors[id]);
    u32 i;

    for (i = 0; i < 8; i++) {
        if (syswk->app->actors[BOX2_ACTOR_ITEM_OUTLINE + i] != NULL && syswk->pos != BOX2_GET_NONE) {
            SetSoftPriority(syswk->app, BOX2_ACTOR_ITEM_OUTLINE + i, priority + 1);
            SetBgPriority(syswk->app, BOX2_ACTOR_ITEM_OUTLINE + i, bgPriority);
        }
    }
}

void Box2Obj_MoveOutlineToIcon(Box2AppWork *app, u32 pos) {
    s16 x;
    s16 y;
    u32 i;

    if (pos != BOX2_GET_NONE) {
        Box2Obj_GetPosition(app, app->pokemonIconId[pos], &x, &y, CELL_ACTOR_SURFACE_MAIN);
        for (i = 0; i < 8; i++) {
            Box2Obj_SetPosition(app, BOX2_ACTOR_ITEM_OUTLINE + i, x + sItemOutlineX[i], y + sItemOutlineY[i],
                                CELL_ACTOR_SURFACE_MAIN);
        }
    }
}

static void CreateTrayIconActors(Box2AppWork *app) {
    Box2ActorData data;
    Box2ActorData base = sTrayIconData;
    u32 i;

    for (i = 0; i < BOX2_BOX_LIST_DRAW_ROWS; i++) {
        data = base;
        data.setup.y += (s16)(i * 34);
        data.character = BOX2_CHAR_TRAY_ICON_FIRST + i;
        app->actors[BOX2_ACTOR_TRAY_ICON + i] = CreateActor(app, &data);
    }
}

void Box2Obj_ShowScrollArrows(Box2AppWork *app, BOOL visible) {
    Box2Obj_SetVisible(app, BOX2_ACTOR_SCROLL_LEFT, visible);
    Box2Obj_SetVisible(app, BOX2_ACTOR_SCROLL_RIGHT, visible);
}

void Box2Obj_MoveMarkIcons(Box2SystemWork *syswk) {
    s8 x;
    s8 y;
    s16 px;
    s16 py;
    u32 i;

    BGWindowFrame_GetPosition(syswk->app->bgWindowFrame, BOX2_FRAME_MARKINGS, &x, &y);
    py = y * 8 + 8;
    px = x * 8 + 23;
    for (i = 0; i < BOX2_MARK_COUNT; i++) {
        Box2Obj_SetPosition(syswk->app, 15 + i, px + (i % 2) * 32, py + (i / 2) * 24, CELL_ACTOR_SURFACE_MAIN);
    }
}

void Box2Obj_ResetBoxList(Box2SystemWork *syswk) {
    Box2Obj_MakeTrayIconChar(syswk, syswk->tray);
    PlaceTrayIcons(syswk);
}

void Box2Obj_ScrollBoxListX(Box2SystemWork *syswk, s32 mv) {
    s16 x;
    s16 y;
    u32 i;

    Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_TRAY_HIGHLIGHT, &x, &y, CELL_ACTOR_SURFACE_MAIN);
    Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_TRAY_HIGHLIGHT, x - mv, y, CELL_ACTOR_SURFACE_MAIN);
    for (i = 0; i < BOX2_BOX_LIST_DRAW_ROWS; i++) {
        Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_TRAY_ICON + i, &x, &y, CELL_ACTOR_SURFACE_MAIN);
        Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_TRAY_ICON + i, x - mv, y, CELL_ACTOR_SURFACE_MAIN);
        BmpOam_ActorGetPosition(syswk->app->fontOam[BOX2_FONT_OAM_BOX_COUNT_FIRST + i].oam, &x, &y);
        BmpOam_ActorSetPosition(syswk->app->fontOam[BOX2_FONT_OAM_BOX_COUNT_FIRST + i].oam, x - mv, y);
    }
}

void Box2Obj_HideTrayHighlight(Box2AppWork *app) {
    Box2Obj_SetPosition(app, BOX2_ACTOR_TRAY_HIGHLIGHT, 300, 34, CELL_ACTOR_SURFACE_MAIN);
}

static void PlaceTrayIcons(Box2SystemWork *syswk) {
    Box2ActorData data;
    Box2ActorData base = sTrayIconData;
    u32 tray;
    s16 i;

    for (i = 0; i < BOX2_BOX_LIST_DRAW_ROWS; i++) {
        tray = Box2Main_GetTrayScroll(syswk, i - 1);
        data = base;
        data.setup.y += (s16)(i * 34);
        Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_TRAY_ICON + i, data.setup.x, data.setup.y, CELL_ACTOR_SURFACE_MAIN);
        SetTrayIconChar(syswk, tray, BOX2_ACTOR_TRAY_ICON + i);
        BmpOam_ActorSetPosition(syswk->app->fontOam[BOX2_FONT_OAM_BOX_COUNT_FIRST + i].oam, 316, i * 34 + 2);
        Box2Bmp_PutTrayCount(syswk, tray, i + 1);
    }
}

void Box2Obj_GetTrayIconPosition(Box2AppWork *app, u32 row, s16 *x, s16 *y) {
    u32 i;

    row = (row + 1) * 34;
    for (i = 0; i < BOX2_BOX_LIST_DRAW_ROWS; i++) {
        Box2Obj_GetPosition(app, BOX2_ACTOR_TRAY_ICON + i, x, y, CELL_ACTOR_SURFACE_MAIN);
        if (row == *y) {
            return;
        }
    }
    *x = 0;
    *y = 0;
}

void Box2Obj_MakeTrayIconChar(Box2SystemWork *syswk, u32 tray) {
    NNSG2dCharacterData *character;
    void *buf = GFL_G2DIOReadOBJNCGR(ARCID_BOX2, 71, TRUE, &character, HEAPID_BOX2_APP);

    MI_CpuCopy8(character->pRawData, syswk->app->trayIconChar[tray], 0x400);
    GFL_HeapFree(buf);
    ReplaceTrayIconColor(syswk, syswk->app->trayIconChar[tray], Box2Main_GetWallPaperNumber(syswk, tray), 8, 0x400);
    DrawTrayIconPokes(syswk, tray, syswk->app->trayIconChar[tray]);
}

void Box2Obj_MakeAllTrayIconChars(Box2SystemWork *syswk) {
    u32 i;

    for (i = 0; i < BOX2_TRAY_MAX; i++) {
        Box2Obj_MakeTrayIconChar(syswk, i);
    }
}

void Box2Obj_RefreshTrayIcon(Box2SystemWork *syswk, u32 tray) {
    s16 i;

    for (i = 0; i < BOX2_BOX_LIST_DRAW_ROWS; i++) {
        u32 scroll = Box2Main_GetTrayScroll(syswk, i - 1);

        if (scroll == tray) {
            RefreshTrayIconRow(syswk, tray, i);
            return;
        }
    }
}

static void SetTrayIconChar(Box2SystemWork *syswk, u32 tray, u32 id) {
    Box2AppWork *app = syswk->app;

    CellActorSystem_WriteCharData(CellActor_GetCharIdx(app->actors[id]), app->trayIconChar[tray], 0x400, 0,
                                  CELL_ACTOR_VRAM_MAIN);
}

static void RefreshTrayIconRow(Box2SystemWork *syswk, u32 tray, u32 row) {
    s16 x;
    s16 y;
    u32 i;

    row *= 34;
    for (i = 0; i < BOX2_BOX_LIST_DRAW_ROWS; i++) {
        Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_TRAY_ICON + i, &x, &y, CELL_ACTOR_SURFACE_MAIN);
        if (row == y) {
            SetTrayIconChar(syswk, tray, BOX2_ACTOR_TRAY_ICON + i);
            Box2Bmp_PutTrayCount(syswk, tray, i + 1);
            return;
        }
    }
}

static void ReplaceTrayIconColor(Box2SystemWork *syswk, u8 *character, u32 wallpaper, u32 color, u32 size) {
    u32 i;

    for (i = 0; i < size; i++) {
        if (character[i] == color) {
            character[i] = sTrayIconColors[wallpaper];
        }
    }
}

static void DrawTrayIconPokes(Box2SystemWork *syswk, u32 tray, u8 *character) {
    BoxPkm *pkm;
    BOOL encrypted;
    u8 j;
    u8 i;
    u8 px;
    u8 py;
    u32 species;
    PersonalData *personal;
    u8 y;
    u16 color;
    u16 form;

    py = 11;
    for (j = 0; j < 5; j++) {
        px = 10;
        for (i = 0; i < 6; i++) {
            pkm = BoxSaveAccessor_GetPkm(syswk->param->boxes, tray, i + j * 6);
            encrypted = PML_PkmDecrypt(pkm);
            species = PML_PkmGetParam(pkm, PKM_PARAM_SPECIES, NULL);
            if (PML_PkmGetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
                if (PML_PkmGetParam(pkm, PKM_PARAM_IS_EGG, NULL) == 0) {
                    form = PML_PkmGetParam(pkm, PKM_PARAM_FORM, NULL);
                    personal = PML_PersonalLoad(species, form, HEAPID_BOX2_APP);
                    color = PML_PersonalGetParam(personal, PERSONAL_COLOR);
                    PML_PersonalFree(personal);
                } else if (species == SPECIES_MANAPHY) {
                    color = 1;
                } else {
                    color = 8;
                }
                color += 16;
                color = (color << 8) | color;
                for (y = py; y < py + 2; y++) {
                    MIi_CpuClear16(color, &character[((y & 7) << 3) + ((((y >> 3) << 2) + (px >> 3)) << 6) + (px & 7)],
                                   2);
                }
            }
            PML_PkmReEncrypt(pkm, encrypted);
            px += 2;
        }
        py += 2;
    }
}

void Box2Obj_ScrollBoxListY(Box2SystemWork *syswk, s16 mv) {
    s16 x;
    s16 y;
    s16 fx;
    s16 fy;
    s32 speed;
    s16 ny;
    s16 nfy;
    u32 i;

    speed = (mv < 0 ? -mv : mv) == 5 ? 2 : 8;
    if (mv < 0) {
        speed *= -1;
    }
    for (i = 0; i < BOX2_BOX_LIST_DRAW_ROWS; i++) {
        Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_TRAY_ICON + i, &x, &y, CELL_ACTOR_SURFACE_MAIN);
        ny = y + speed;
        Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_TRAY_ICON + i, x, ny, CELL_ACTOR_SURFACE_MAIN);
        BmpOam_ActorGetPosition(syswk->app->fontOam[BOX2_FONT_OAM_BOX_COUNT_FIRST + i].oam, &fx, &fy);
        nfy = fy + speed;
        BmpOam_ActorSetPosition(syswk->app->fontOam[BOX2_FONT_OAM_BOX_COUNT_FIRST + i].oam, fx, nfy);
        if (ny < -16) {
            u32 tray = Box2Main_GetTrayScroll(syswk, 4);

            SetTrayIconChar(syswk, tray, BOX2_ACTOR_TRAY_ICON + i);
            Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_TRAY_ICON + i, x, ny + 204, CELL_ACTOR_SURFACE_MAIN);
            Box2Bmp_PutTrayCount(syswk, tray, i + 1);
            BmpOam_ActorSetPosition(syswk->app->fontOam[BOX2_FONT_OAM_BOX_COUNT_FIRST + i].oam, fx, nfy + 204);
        } else if (ny >= 186) {
            u32 tray = Box2Main_GetTrayScroll(syswk, -1);

            SetTrayIconChar(syswk, tray, BOX2_ACTOR_TRAY_ICON + i);
            Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_TRAY_ICON + i, x, ny - 204, CELL_ACTOR_SURFACE_MAIN);
            Box2Bmp_PutTrayCount(syswk, tray, i + 1);
            BmpOam_ActorSetPosition(syswk->app->fontOam[BOX2_FONT_OAM_BOX_COUNT_FIRST + i].oam, fx, nfy - 204);
        }
    }
    if (Box2Obj_IsVisible(syswk->app, BOX2_ACTOR_TRAY_HIGHLIGHT) == TRUE) {
        Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_TRAY_HIGHLIGHT, &x, &y, CELL_ACTOR_SURFACE_MAIN);
        Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_TRAY_HIGHLIGHT, x, y + speed, CELL_ACTOR_SURFACE_MAIN);
    }
}

void Box2Obj_StartHighlightScroll(Box2SystemWork *syswk, s32 mv) {
    s16 x;
    s16 y;

    if (mv < 0 && Box2Main_GetTrayScroll(syswk, -1) == syswk->tray) {
        Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_TRAY_HIGHLIGHT, &x, &y, CELL_ACTOR_SURFACE_MAIN);
        Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_TRAY_HIGHLIGHT, x, -34, CELL_ACTOR_SURFACE_MAIN);
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_TRAY_HIGHLIGHT, TRUE);
    } else if (mv > 0 && Box2Main_GetTrayScroll(syswk, 4) == syswk->tray) {
        Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_TRAY_HIGHLIGHT, &x, &y, CELL_ACTOR_SURFACE_MAIN);
        Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_TRAY_HIGHLIGHT, x, 204, CELL_ACTOR_SURFACE_MAIN);
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_TRAY_HIGHLIGHT, TRUE);
    }
}

void Box2Obj_PlaceTrayHighlight(Box2SystemWork *syswk) {
    s16 x;
    s16 y;
    u32 i;

    for (i = 0; i < BOX2_BOX_LIST_DRAW_ROWS; i++) {
        if (Box2Main_GetTrayScroll(syswk, i - 1) == syswk->tray) {
            Box2Obj_GetPosition(syswk->app, BOX2_ACTOR_TRAY_HIGHLIGHT, &x, &y, CELL_ACTOR_SURFACE_MAIN);
            Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_TRAY_HIGHLIGHT, x, i * 34, CELL_ACTOR_SURFACE_MAIN);
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_TRAY_HIGHLIGHT, TRUE);
            return;
        }
    }
    Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_TRAY_HIGHLIGHT, FALSE);
}

static void PutBoxNameFrame(Box2SystemWork *syswk, u32 index) {
    s16 y = sBoxNameY[index];

    Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_BOX_NAME_FRAME, 206, y, CELL_ACTOR_SURFACE_MAIN);
    Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_BOX_NAME_FRAME, TRUE);
    BmpOam_ActorSetPosition(syswk->app->fontOam[BOX2_FONT_OAM_BOX_NAME].oam, 158, y - 8);
    BmpOam_ActorSetDrawEnable(syswk->app->fontOam[BOX2_FONT_OAM_BOX_NAME].oam, TRUE);
}

void Box2Obj_ShowBoxNameFrame(Box2SystemWork *syswk, u32 index, BOOL show) {
    if (show == TRUE) {
        Box2Bmp_DrawScrolledTrayName(syswk, index);
        PutBoxNameFrame(syswk, index);
    } else {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_BOX_NAME_FRAME, FALSE);
        BmpOam_ActorSetDrawEnable(syswk->app->fontOam[BOX2_FONT_OAM_BOX_NAME].oam, FALSE);
    }
}

void Box2Obj_SetButtons(Box2SystemWork *syswk, u8 backButtonState, u8 closeButtonState, u8 summaryButtonState,
                        u8 searchButtonState) {
    syswk->closeButtonState = closeButtonState;
    syswk->summaryButtonState = summaryButtonState;
    syswk->backButtonState = backButtonState;
    syswk->searchButtonState = searchButtonState;
    if (backButtonState == BOX2_BUTTON_ENABLED) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_BACK_BUTTON, TRUE);
        Box2Obj_SetAnimAndPlay(syswk->app, BOX2_ACTOR_BACK_BUTTON, 1);
    } else if (backButtonState == BOX2_BUTTON_HIDDEN) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_BACK_BUTTON, FALSE);
    } else {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_BACK_BUTTON, TRUE);
        Box2Obj_SetAnimAndPlay(syswk->app, BOX2_ACTOR_BACK_BUTTON, 15);
    }
    if (closeButtonState == BOX2_BUTTON_ENABLED) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CLOSE_BUTTON, TRUE);
        Box2Obj_SetAnimAndPlay(syswk->app, BOX2_ACTOR_CLOSE_BUTTON, 0);
    } else if (closeButtonState == BOX2_BUTTON_HIDDEN) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CLOSE_BUTTON, FALSE);
    } else {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CLOSE_BUTTON, TRUE);
        Box2Obj_SetAnimAndPlay(syswk->app, BOX2_ACTOR_CLOSE_BUTTON, 14);
    }
    if (summaryButtonState == BOX2_BUTTON_ENABLED) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_SUMMARY_BUTTON, TRUE);
        Box2Obj_SetAnimAndPlay(syswk->app, BOX2_ACTOR_SUMMARY_BUTTON, 0);
    } else if (summaryButtonState == BOX2_BUTTON_HIDDEN) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_SUMMARY_BUTTON, FALSE);
    } else {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_SUMMARY_BUTTON, TRUE);
        Box2Obj_SetAnimAndPlay(syswk->app, BOX2_ACTOR_SUMMARY_BUTTON, 2);
    }
    if (searchButtonState == BOX2_BUTTON_ENABLED) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_SEARCH_BUTTON, TRUE);
        Box2Obj_SetAnimAndPlay(syswk->app, BOX2_ACTOR_SEARCH_BUTTON, 0);
    } else if (searchButtonState == BOX2_BUTTON_HIDDEN) {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_SEARCH_BUTTON, FALSE);
    } else {
        Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_SEARCH_BUTTON, TRUE);
        Box2Obj_SetAnimAndPlay(syswk->app, BOX2_ACTOR_SEARCH_BUTTON, 2);
    }
}

void Box2Obj_HideButtons(Box2SystemWork *syswk) {
    Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_BACK_BUTTON, FALSE);
    Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_CLOSE_BUTTON, FALSE);
    Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_SUMMARY_BUTTON, FALSE);
    Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_SEARCH_BUTTON, FALSE);
}

static void CreateFontOams(Box2AppWork *app) {
    BmpOamActorSetup setup;
    u32 i;
    Box2FontOam *font;

    app->bmpOam = BmpOam_Init(HEAPID_BOX2_APP, app->clunit);
    app->fontOam[BOX2_FONT_OAM_BOX_NAME].bitmap = GFL_BitmapCreate(12, 2, 0x20, HEAPID_BOX2_APP);
    setup.bitmap = app->fontOam[BOX2_FONT_OAM_BOX_NAME].bitmap;
    setup.x = 0;
    setup.y = 0;
    setup.palette = app->paletteResource[BOX2_PALETTE_BOX_UI];
    setup.paletteOffset = 0;
    setup.priority = 30;
    setup.bgPriority = 0;
    setup.surface = 0xffff;
    setup.vramType = CELL_ACTOR_VRAM_MAIN;
    app->fontOam[BOX2_FONT_OAM_BOX_NAME].oam = BmpOam_ActorAdd(app->bmpOam, &setup);
    BmpOam_ActorSetDrawEnable(app->fontOam[BOX2_FONT_OAM_BOX_NAME].oam, FALSE);
    for (i = BOX2_FONT_OAM_TRAY_NAME_FIRST; i <= BOX2_FONT_OAM_TRAY_NAME_SECOND; i++) {
        font = &app->fontOam[i];
        font->bitmap = GFL_BitmapCreate(12, 2, 0x20, HEAPID_BOX2_APP);
        setup.bitmap = font->bitmap;
        setup.x = 36;
        setup.y = 20;
        setup.bgPriority = 3;
        font->oam = BmpOam_ActorAdd(app->bmpOam, &setup);
    }
    for (i = 0; i < BOX2_BOX_LIST_DRAW_ROWS; i++) {
        font = &app->fontOam[BOX2_FONT_OAM_BOX_COUNT_FIRST + i];
        font->bitmap = GFL_BitmapCreate(2, 1, 0x20, HEAPID_BOX2_APP);
        setup.bitmap = font->bitmap;
        setup.x = 316;
        setup.y = i * 34 + 2;
        setup.bgPriority = 1;
        font->oam = BmpOam_ActorAdd(app->bmpOam, &setup);
    }
    font = &app->fontOam[BOX2_FONT_OAM_RANGE_COUNT];
    font->bitmap = GFL_BitmapCreate(2, 2, 0x20, HEAPID_BOX2_APP);
    setup.bitmap = font->bitmap;
    setup.x = 0;
    setup.y = 0;
    setup.priority = 45;
    setup.bgPriority = 0;
    font->oam = BmpOam_ActorAdd(app->bmpOam, &setup);
    Box2Obj_SetFontOamVisible(app, BOX2_FONT_OAM_RANGE_COUNT, FALSE);
}

static void DeleteFontOams(Box2AppWork *app) {
    u32 i;

    for (i = 0; i < NELEMS(app->fontOam); i++) {
        BmpOam_ActorDel(app->fontOam[i].oam);
        GFL_BitmapFree(app->fontOam[i].bitmap);
    }
    BmpOam_Exit(app->bmpOam);
}

void Box2Obj_SetFontOamVisible(Box2AppWork *app, u32 index, BOOL visible) {
    BmpOam_ActorSetDrawEnable(app->fontOam[index].oam, visible);
}

BOOL Box2Obj_IsFontOamVisible(Box2AppWork *app, u32 index) {
    return BmpOam_ActorGetDrawEnable(app->fontOam[index].oam);
}

void Box2Obj_PutFontOamOffscreen(Box2AppWork *app, u32 index, u32 dir) {
    if (dir == 0) {
        BmpOam_ActorSetPosition(app->fontOam[index].oam, -148, 20);
    } else {
        BmpOam_ActorSetPosition(app->fontOam[index].oam, 220, 20);
    }
}

void Box2Obj_ScrollFontOams(Box2AppWork *app, s32 mv) {
    s16 x;
    s16 y;
    u32 i;

    for (i = BOX2_FONT_OAM_TRAY_NAME_FIRST; i <= BOX2_FONT_OAM_TRAY_NAME_SECOND; i++) {
        BmpOam_ActorGetPosition(app->fontOam[i].oam, &x, &y);
        BmpOam_ActorSetPosition(app->fontOam[i].oam, x + mv, y);
        if (x + mv == -148 || x + mv == 220) {
            Box2Obj_SetFontOamVisible(app, i, FALSE);
        }
    }
}

static void InitRangeSelect(Box2SystemWork *syswk) {
    MI_CpuFill8(&syswk->app->rangeSelect, 0, sizeof(Box2RangeSelect));
    syswk->app->rangeSelect.animMax = 384;
}

void Box2Obj_SetRangeAnim(Box2SystemWork *syswk, u32 anm) {
    syswk->app->rangeSelect.anm = anm;
}

void Box2Obj_UpdateRangeDots(Box2SystemWork *syswk) {
    s16 x;
    s16 y;
    s32 length;
    s32 half;
    s32 top;
    s32 right;
    s32 bottom;
    s32 left;
    s32 width;
    s32 height;
    s32 pos;
    s32 px;
    s32 py;
    int i;
    Box2RangeSelect *rs = &syswk->app->rangeSelect;

    if (rs->anm != rs->previousAnim) {
        for (i = 0; i < 16; i++) {
            Box2Obj_SetVisible(syswk->app, BOX2_ACTOR_RANGE_DOT + i, rs->anm);
        }
    }
    rs->previousAnim = rs->anm;
    rs->animCount++;
    if (rs->animCount >= rs->animMax) {
        rs->animCount = 0;
    }
    width = rs->right - rs->left;
    height = rs->bottom - rs->top;
    left = rs->left;
    top = rs->top;
    right = rs->right;
    bottom = rs->bottom;
    half = width + height;
    length = half * 2;
    if (syswk->pickState == BOX2_PICK_RANGE_HELD) {
        Box2Obj_GetPosition(syswk->app, syswk->app->pokemonIconId[BOX2_BOXLIST_POSITION], &x, &y,
                            CELL_ACTOR_SURFACE_MAIN);
        left = x - 14;
        top = y - 6;
        right = left + width;
        bottom = top + height;
    }
    for (i = 0; i < 16; i++) {
        pos = (rs->animCount + i * 24) * length / rs->animMax % length;
        if (pos < half) {
            if (pos < width) {
                px = left + pos;
                py = top;
            } else {
                px = right;
                py = top + (pos - width);
            }
        } else {
            pos -= half;
            if (pos < width) {
                px = right - pos;
                py = bottom;
            } else {
                px = left;
                py = bottom - (pos - width);
            }
        }
        Box2Obj_SetPosition(syswk->app, BOX2_ACTOR_RANGE_DOT + i, px, py, CELL_ACTOR_SURFACE_MAIN);
    }
}

static void SortPair(s32 *a, s32 *b) {
    s32 tmp;

    if (*a > *b) {
        tmp = *a;
        *a = *b;
        *b = tmp;
    }
}

static void SetRangeRect(Box2SystemWork *syswk, s32 left, s32 top, s32 right, s32 bottom) {
    Box2RangeSelect *rs = &syswk->app->rangeSelect;

    SortPair(&left, &right);
    SortPair(&top, &bottom);
    rs->left = left;
    rs->top = top;
    rs->right = right;
    rs->bottom = bottom;
}

static s32 Min4(s32 a, s32 b, s32 c, s32 d) {
    if (a <= b && a <= c && a <= d) {
        return a;
    }
    if (b <= a && b <= c && b <= d) {
        return b;
    }
    if (c <= a && c <= b && c <= d) {
        return c;
    }
    return d;
}

static s32 Max4(s32 a, s32 b, s32 c, s32 d) {
    if (a >= b && a >= c && a >= d) {
        return a;
    }
    if (b >= a && b >= c && b >= d) {
        return b;
    }
    if (c >= a && c >= b && c >= d) {
        return c;
    }
    return d;
}

static void GetTrayPokemonRect(int pos, Box2Rect *rect) {
    rect->left = pos % 6 * 24 + 10;
    rect->top = pos / 6 * 24 + 42;
    rect->right = rect->left + 26;
    rect->bottom = rect->top + 22;
}

static void GetPartyPokemonRect(int pos, Box2Rect *rect) {
    int col;
    int row;

    pos -= BOX2_PARTY_POSITION;
    col = pos % 2;
    row = pos / 2;
    rect->left = col * 40 + 178;
    if (pos & 1) {
        rect->top = row * 32 + 66;
    } else {
        rect->top = row * 32 + 58;
    }
    rect->right = rect->left + 26;
    rect->bottom = rect->top + 22;
}

static void GetPartyPokemonRectCompact(int pos, Box2Rect *rect) {
    s32 x;
    s32 y;

    pos -= BOX2_PARTY_POSITION;
    x = pos % 2 * 24 + 178;
    y = pos / 2 * 24 + 58;
    rect->left = x;
    rect->top = y;
    rect->right = x + 26;
    rect->bottom = y + 22;
}

void Box2Obj_SetRangeRect(Box2SystemWork *syswk, int start, int end, u32 mode) {
    Box2Rect rect1;
    Box2Rect rect2;
    s32 left;
    s32 top;
    s32 right;

    if (start < BOX2_TRAY_POKEMON_MAX) {
        GetTrayPokemonRect(start, &rect1);
        GetTrayPokemonRect(end, &rect2);
    } else if (mode == 1) {
        GetPartyPokemonRectCompact(start, &rect1);
        GetPartyPokemonRectCompact(end, &rect2);
    } else {
        GetPartyPokemonRect(start, &rect1);
        GetPartyPokemonRect(end, &rect2);
    }
    left = Min4(rect1.left, rect1.right, rect2.left, rect2.right);
    top = Min4(rect1.top, rect1.bottom, rect2.top, rect2.bottom);
    right = Max4(rect1.left, rect1.right, rect2.left, rect2.right);
    SetRangeRect(syswk, left, top, right, Max4(rect1.top, rect1.bottom, rect2.top, rect2.bottom));
}

static void GetTrayRangeCorners(int start, int end, s32 *x1, s32 *y1, s32 *x2, s32 *y2) {
    *x1 = start % 6;
    *y1 = start / 6;
    *x2 = end % 6;
    *y2 = end / 6;
    SortPair(x1, x2);
    SortPair(y1, y2);
}

static void GetPartyRangeCorners(int start, int end, s32 *x1, s32 *y1, s32 *x2, s32 *y2) {
    *x1 = start % 2;
    *y1 = start / 2;
    *x2 = end % 2;
    *y2 = end / 2;
    SortPair(x1, x2);
    SortPair(y1, y2);
}

void Box2Obj_GetRangeSize(int start, int end, u32 *width, u32 *height) {
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;

    if (start >= BOX2_TRAY_POKEMON_MAX) {
        GetPartyRangeCorners(start - BOX2_TRAY_POKEMON_MAX, end - BOX2_TRAY_POKEMON_MAX, &x1, &y1, &x2, &y2);
    } else {
        GetTrayRangeCorners(start, end, &x1, &y1, &x2, &y2);
    }
    *width = x2 - x1 + 1;
    *height = y2 - y1 + 1;
}

u32 Box2Obj_GetTrayRangeStart(int start, int end) {
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;

    GetTrayRangeCorners(start, end, &x1, &y1, &x2, &y2);
    return x1 + y1 * 6;
}

u32 Box2Obj_GetPartyRangeStart(int start, int end) {
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;

    GetPartyRangeCorners(start - BOX2_TRAY_POKEMON_MAX, end - BOX2_TRAY_POKEMON_MAX, &x1, &y1, &x2, &y2);
    return x1 + y1 * 2 + BOX2_TRAY_POKEMON_MAX;
}

void Box2Obj_ResetRangeIconPriority(Box2AppWork *app, u32 pos, u32 width, u32 height, BOOL put) {
    u32 id;
    u32 i;
    u32 j;

    for (j = 0; j < height; j++) {
        for (i = 0; i < width; i++) {
            id = app->pokemonIconId[BOX2_BOXLIST_POSITION + j * width + i];
            if (put == FALSE) {
                SetBgPriority(app, id, 0);
                SetSoftPriority(app, id, 20);
            }
        }
    }
}

static BOOL IsInPickedRange(Box2SystemWork *syswk, u32 pos) {
    u32 j;

    if (syswk->pos >= BOX2_TRAY_POKEMON_MAX) {
        return FALSE;
    }
    for (j = 0; j < syswk->app->rangeHeight; j++) {
        if (pos >= syswk->pos + j * 6 && pos < syswk->app->rangeWidth + (syswk->pos + j * 6)) {
            return TRUE;
        }
    }
    return FALSE;
}

void Box2Obj_ShowRangeCount(Box2AppWork *app, BOOL visible) {
    Box2Obj_SetVisible(app, BOX2_ACTOR_RANGE_COUNT, visible);
    Box2Obj_SetFontOamVisible(app, BOX2_FONT_OAM_RANGE_COUNT, visible);
}

void Box2Obj_PutRangeCount(Box2AppWork *app, s16 x, s16 y) {
    Box2Obj_SetPosition(app, BOX2_ACTOR_RANGE_COUNT, x, y, CELL_ACTOR_SURFACE_MAIN);
    BmpOam_ActorSetPosition(app->fontOam[BOX2_FONT_OAM_RANGE_COUNT].oam, x - 16, y - 16);
}

void Box2Obj_ShowRangeIcons(Box2SystemWork *syswk, BOOL visible) {
    u32 rowWidth;
    u16 j;
    u16 i;

    if (syswk->moveMode == BOX2_MOVE_MODE_RANGE) {
        Box2Obj_ShowRangeCount(syswk->app, visible);
        visible ^= 1;
        rowWidth = Box2Main_GetRowWidth(syswk, syswk->app->rangeSelect.startPosition);
        for (j = 0; j < syswk->app->rangeHeight; j++) {
            for (i = 0; i < syswk->app->rangeWidth; i++) {
                if (syswk->app->rangeFlags[j * rowWidth + i] != 0) {
                    Box2Obj_SetVisible(
                        syswk->app, syswk->app->pokemonIconId[BOX2_BOXLIST_POSITION + j * syswk->app->rangeWidth + i],
                        visible);
                }
            }
        }
        Box2Obj_SetRangeAnim(syswk, visible);
    }
}
