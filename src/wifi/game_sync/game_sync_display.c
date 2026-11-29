// The ROM names this file gsync_disp.c.
// Game Sync's screens: the BGs, the actors, the Pokémon sent's icon, the top screen's wave and progress gauge, and the
// items and Pokémon of the Dream World that drift down it. The name is the ROM's string, from GFL_HeapAllocate's call.
// Function names are ours.

#include "types.h"
#include "app/ui/ui_scene.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "nnsys/g2d.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_icon.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_walking_pokemon_data.h"
#include "system/system_sine_wave_table.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "wifi/game_sync/game_sync_display.h"

#define GAME_SYNC_DISPLAY_ACTOR_COUNT 17
#define GAME_SYNC_DISPLAY_FLOAT_COUNT (GAME_SYNC_DISPLAY_FLOAT_ITEM_COUNT + GAME_SYNC_DISPLAY_FLOAT_POKEMON_COUNT)

// The actors that aren't one of the top screen's sequences
#define GAME_SYNC_DISPLAY_ACTOR_POKEMON_ICON 14
#define GAME_SYNC_DISPLAY_ACTOR_SUB 15

// The OBJ resources: the palettes, then the characters, then the cell animations
enum {
    GAME_SYNC_DISPLAY_RESOURCE_PLTT_ACTORS,
    GAME_SYNC_DISPLAY_RESOURCE_PLTT_SUB,
    GAME_SYNC_DISPLAY_RESOURCE_PLTT_POKEMON_ICON,
    GAME_SYNC_DISPLAY_RESOURCE_PLTT_3,
    GAME_SYNC_DISPLAY_RESOURCE_PLTT_4,
    GAME_SYNC_DISPLAY_RESOURCE_PLTT_ITEM,
    GAME_SYNC_DISPLAY_RESOURCE_CHAR_ACTORS,
    GAME_SYNC_DISPLAY_RESOURCE_CHAR_SUB,
    GAME_SYNC_DISPLAY_RESOURCE_CHAR_POKEMON_ICON,
    GAME_SYNC_DISPLAY_RESOURCE_CHAR_FLOAT_POKEMON,
    GAME_SYNC_DISPLAY_RESOURCE_CHAR_10,
    GAME_SYNC_DISPLAY_RESOURCE_CHAR_11,
    GAME_SYNC_DISPLAY_RESOURCE_CHAR_ITEM,
    GAME_SYNC_DISPLAY_RESOURCE_CELL_ACTORS,
    GAME_SYNC_DISPLAY_RESOURCE_CELL_SUB,
    GAME_SYNC_DISPLAY_RESOURCE_CELL_POKEMON_ICON,
    GAME_SYNC_DISPLAY_RESOURCE_CELL_16,
    GAME_SYNC_DISPLAY_RESOURCE_CELL_17,
    GAME_SYNC_DISPLAY_RESOURCE_CELL_18,
    GAME_SYNC_DISPLAY_RESOURCE_CELL_ITEM,
    GAME_SYNC_DISPLAY_RESOURCE_COUNT,
};

// An item or a Pokémon floating up the top screen
typedef struct {
    // The shared actor it is drawn with while it floats
    CellActor *actor;
    u16 x;
    u16 y;
    // The angles of its sway
    u16 angleX;
    u16 angleY;
    u16 timer;
    u16 active;
    // The item, or the Pokémon's species, form and sex
    u16 id;
    u16 form;
    u16 sex;
    u16 done;
} GameSyncDisplayFloat;

// What a floating item or Pokémon is drawn with
typedef struct {
    u16 palette[16];
    u8 chars[0x200];
    u32 paletteNumber;
} GameSyncDisplayFloatGraphics;

// Where each top screen actor is
typedef struct {
    s32 x;
    s32 y;
    s32 priority;
} GameSyncDisplayActorPosition;

struct GameSyncDisplay {
    u32 subBgChars;
    u32 mainBgChars;
    u32 unk8;
    CellActorUnit *cellUnit;
    TCB *vblankTask;
    TCB *hblankTask;
    NNSG2dPaletteData *bgPalette;
    void *bgPaletteFile;
    u32 res[GAME_SYNC_DISPLAY_RESOURCE_COUNT];
    u32 unk70;
    CellActor *actors[GAME_SYNC_DISPLAY_ACTOR_COUNT];
    CellActor *floatPokemonActor;
    CellActor *floatItemActor;
    GameSyncDisplayFloatGraphics floatGraphics[GAME_SYNC_DISPLAY_FLOAT_COUNT];
    GameSyncDisplayFloat floats[GAME_SYNC_DISPLAY_FLOAT_COUNT];
    HeapID heapId;
    // The line of the wave's table the screen's first line takes
    s16 waveLine;
    s16 waveTable[192];
    u8 unk454C[0xc];
    fx32 fade;
    int fadeStep;
    // The line the progress gauge is filled up to
    int progressLine;
    u32 unk4564;
    int paletteTimer;
};

static void GameSyncDisplay_CreateBGs(GameSyncDisplay *disp);
static void GameSyncDisplay_VBlank(TCB *task, void *work);
static void GameSyncDisplay_LoadGraphics(GameSyncDisplay *disp);
static void GameSyncDisplay_CreateSubActorAt(GameSyncDisplay *disp, s16 x, s16 y);
static void GameSyncDisplay_InitActor(GameSyncDisplay *disp, int index);
static void GameSyncDisplay_DeleteActors(GameSyncDisplay *disp);
static void GameSyncDisplay_LoadPokemonIconResource(GameSyncDisplay *disp);
static void GameSyncDisplay_HBlank(TCB *task, void *work);
static void GameSyncDisplay_UpdateFade(GameSyncDisplay *disp);
static void GameSyncDisplay_StartPokemonFloat(GameSyncDisplay *disp, int index);
static void GameSyncDisplay_HideFloat(GameSyncDisplayFloat *fl);
static void GameSyncDisplay_StartItemFloat(GameSyncDisplay *disp, int index);
static void GameSyncDisplay_UpdateFloat(GameSyncDisplayFloat *fl);
static void GameSyncDisplay_UploadPokemonFloat(GameSyncDisplay *disp, int index, CellActor *actor);
static void GameSyncDisplay_UploadItemFloat(GameSyncDisplay *disp, int index, CellActor *actor);
static void GameSyncDisplay_CreatePokemonFloatActor(GameSyncDisplay *disp);
static void GameSyncDisplay_CreateItemFloatActor(GameSyncDisplay *disp);

static BGSystemVRAMConfig sGameSyncDisplayVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static GameSyncDisplayActorPosition sActorPositions[] = {
    { 128, 150, 4 }, { 128, 150, 4 }, { 132, 155, 1 }, { 122, 155, 1 }, { 128, 145, 2 },
    { 128, 145, 2 }, { 128, 145, 2 }, { 128, 145, 2 }, { 128, 150, 0 }, { 100, 125, 0 },
    { 128, 160, 1 }, { 128, 160, 5 }, { 128, 160, 5 }, { 128, 30, 0 },
};

static BGSystemLCDConfig sGameSyncDisplayLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

GameSyncDisplay *GameSyncDisplay_Create(HeapID heapId) {
    GameSyncDisplay *disp = GFL_HeapAllocate(heapId, sizeof(GameSyncDisplay), TRUE, "gsync_disp.c", 257);

    disp->heapId = heapId;
    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    GFL_BGSystemSetDisplayLayout(1);
    GXS_DispOn();
    GX_DispOn();
    GFL_BGSystemCreate(disp->heapId);
    CellActorSystem_Create(&gCellActorSystemSetupJoinedScreens, &sGameSyncDisplayVRAMConfig, disp->heapId);
    disp->cellUnit = CellActorUnit_Create(40, 0, disp->heapId);
    GFL_BGSystemSetVRAMBanks(&sGameSyncDisplayVRAMConfig);
    GFL_BGSystemSetLCDConfig(&sGameSyncDisplayLCDConfig);
    GameSyncDisplay_CreateBGs(disp);
    GameSyncDisplay_LoadGraphics(disp);
    GameSyncDisplay_CreatePokemonFloatActor(disp);
    GameSyncDisplay_CreateItemFloatActor(disp);
    disp->vblankTask = GFL_VBlankTCBAdd(GameSyncDisplay_VBlank, disp, 0);
    disp->progressLine = 200;
    GFL_BGSystemSetEnabledBGsB(GX_PLANEMASK_ALL);
    GFL_BGSystemSetEnabledBGsA(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
    return disp;
}

void GameSyncDisplay_Main(GameSyncDisplay *disp) {
    disp->waveLine++;
    if (disp->waveLine >= 192) {
        disp->waveLine = 0;
    }
    CellActorSystem_Draw();
    GameSyncDisplay_UpdateFade(disp);
    GameSyncDisplay_UpdateFloats(disp);
}

void GameSyncDisplay_Free(GameSyncDisplay *disp) {
    int i;

    GameSyncDisplay_DeleteActors(disp);
    GFL_HeapFree(disp->bgPaletteFile);
    CellActor_Delete(disp->floatPokemonActor);
    CellActor_Delete(disp->floatItemActor);
    for (i = 0; i < GAME_SYNC_DISPLAY_RESOURCE_CHAR_ACTORS; i++) {
        if (disp->res[i] != 0) {
            CellActorSystem_FreePltt(disp->res[i]);
        }
    }
    for (; i < GAME_SYNC_DISPLAY_RESOURCE_CELL_ACTORS; i++) {
        if (disp->res[i] != 0) {
            CellActorSystem_FreeChars(disp->res[i]);
        }
    }
    for (; i < GAME_SYNC_DISPLAY_RESOURCE_COUNT; i++) {
        if (disp->res[i] != 0) {
            CellActorSystem_FreeCellAnims(disp->res[i]);
        }
    }
    if (disp->hblankTask != NULL) {
        GFL_TCBRemove(disp->hblankTask);
    }
    GFL_TCBRemove(disp->vblankTask);
    CellActorUnit_Delete(disp->cellUnit);
    CellActorSystem_Delete();
    // BUG: BG 5's filled character is freed from BG 1, which has none, so BG 5's stays allocated until
    // GFL_BGSystemFree
#ifdef BUGFIX
    GFL_BGSystemFreeFilledChar(5, 1, 0);
#else
    GFL_BGSystemFreeFilledChar(1, 1, 0);
#endif
    GFL_BGSystemFreeFilledChar(6, 1, 0);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemSetBGEnabled(5, FALSE);
    GFL_BGSystemFree();
    GFL_HeapFree(disp);
    GFL_OvlUnload(OVERLAY_APP_UI);
}

static void GameSyncDisplay_CreateBGs(GameSyncDisplay *disp) {
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe000),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(0, TRUE);
        GFL_BGSystemLoadScript(0);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe800),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            3,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(1, TRUE);
        GFL_BGSystemLoadScript(1);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x1000,
            0,
            BGRES_512x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(3, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(3, TRUE);
        GFL_BGSystemLoadScript(3);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf800),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(4, TRUE);
        GFL_BGSystemLoadScript(4);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x10000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
        GFL_BGSystemFillChar(5, 0, 1, 0);
        GFL_BGSystemFillScriptArea(5, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemSetBGEnabled(5, TRUE);
        GFL_BGSystemLoadScript(5);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe000),
            GX_BG_CHARBASE(0x18000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(6, TRUE);
        GFL_BGSystemFillChar(6, 0, 1, 0);
        GFL_BGSystemFillScriptArea(6, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(6);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe800),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            3,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(7, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(7, TRUE);
        GFL_BGSystemLoadScript(7);
    }
}

// Cycles palette 2 of both screens' BGs through the palette file's next 8, each for 10 frames
static void GameSyncDisplay_VBlank(TCB *task, void *work) {
    GameSyncDisplay *disp = work;
    int timer;

    CellActorSystem_VBlank();
    timer = ++disp->paletteTimer;
    if (timer % 10 == 1) {
        u8 *palette = disp->bgPalette->pRawData;

        GX_LoadBGPltt(palette + (timer / 10 + 2) * 0x20, 2 * 0x20, 0x20);
        GXS_LoadBGPltt(palette + (timer / 10 + 2) * 0x20, 2 * 0x20, 0x20);
    }
    if (disp->paletteTimer >= 80) {
        disp->paletteTimer = 0;
    }
}

static void GameSyncDisplay_LoadGraphics(GameSyncDisplay *disp) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_GSYNC, disp->heapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, 2, PALTYPE_SUB_BG, 0, 0, disp->heapId);
    disp->subBgChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 8, 4, 0, FALSE, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 21, 4, 0, CHAR_POSITION(disp->subBgChars), 0, FALSE, disp->heapId);
    // BUG: BG 7 is on the sub screen and shares BG 4's characters, but its screen is offset by the main BGs'
    // characters, which aren't loaded yet. Both offsets are 0, so it works
#ifdef BUGFIX
    GFL_G2DIOLoadNSCRSync(arc, 24, 7, 0, CHAR_POSITION(disp->subBgChars), 0, FALSE, disp->heapId);
#else
    GFL_G2DIOLoadNSCRSync(arc, 24, 7, 0, CHAR_POSITION(disp->mainBgChars), 0, FALSE, disp->heapId);
#endif
    disp->bgPaletteFile = GFL_G2DIOReadNCLRArc(arc, 2, &disp->bgPalette, disp->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 2, PALTYPE_MAIN_BG, 0, 0, disp->heapId);
    disp->mainBgChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 8, 0, 0, FALSE, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 23, 0, 0, CHAR_POSITION(disp->mainBgChars), 0, FALSE, disp->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 24, 1, 0, CHAR_POSITION(disp->mainBgChars), 0, FALSE, disp->heapId);
    disp->res[GAME_SYNC_DISPLAY_RESOURCE_CHAR_ACTORS] =
        CellActorSystem_LoadChars(arc, 9, FALSE, CELL_ACTOR_VRAM_BOTH, disp->heapId);
    disp->res[GAME_SYNC_DISPLAY_RESOURCE_PLTT_ACTORS] =
        CellActorSystem_LoadPlttRange(arc, 3, CELL_ACTOR_VRAM_BOTH, 3 * 0x20, 0, 4, disp->heapId);
    disp->res[GAME_SYNC_DISPLAY_RESOURCE_CELL_ACTORS] = CellActorSystem_LoadCellAnims(arc, 12, 25, disp->heapId);
    disp->res[GAME_SYNC_DISPLAY_RESOURCE_CHAR_SUB] =
        CellActorSystem_LoadChars(arc, 10, FALSE, CELL_ACTOR_VRAM_BOTH, disp->heapId);
    disp->res[GAME_SYNC_DISPLAY_RESOURCE_PLTT_SUB] =
        CellActorSystem_LoadPlttRange(arc, 4, CELL_ACTOR_VRAM_BOTH, 7 * 0x20, 0, 0, disp->heapId);
    disp->res[GAME_SYNC_DISPLAY_RESOURCE_CELL_SUB] = CellActorSystem_LoadCellAnims(arc, 13, 26, disp->heapId);
    GameSyncDisplay_LoadPokemonIconResource(disp);
    GFL_ArcToolFree(arc);
}

void GameSyncDisplay_CreateSubActor(GameSyncDisplay *disp) {
    GameSyncDisplay_CreateSubActorAt(disp, 133, 128);
}

void GameSyncDisplay_CreateActor(GameSyncDisplay *disp, int index) {
    GameSyncDisplay_InitActor(disp, index);
}

void GameSyncDisplay_SetActorSequence(GameSyncDisplay *disp, int index, int sequence) {
    CellActor_SetSequence(disp->actors[index], sequence);
}

void GameSyncDisplay_SetActorCallback(GameSyncDisplay *disp, int index, const CellActorCallback *callback) {
    CellActor_SetAnimCallback(disp->actors[index], callback);
}

void GameSyncDisplay_DeleteActor(GameSyncDisplay *disp, int index) {
    if (disp->actors[index] != NULL) {
        CellActor_Delete(disp->actors[index]);
        disp->actors[index] = NULL;
    }
}

static void GameSyncDisplay_CreateSubActorAt(GameSyncDisplay *disp, s16 x, s16 y) {
    if (disp->actors[GAME_SYNC_DISPLAY_ACTOR_SUB] == NULL) {
        CellActorSetup setup;

        setup.x = x;
        setup.y = y;
        setup.sequence = 0;
        setup.priority = 0;
        setup.bgPriority = 1;
        disp->actors[GAME_SYNC_DISPLAY_ACTOR_SUB] = CellActor_Create(
            disp->cellUnit, disp->res[GAME_SYNC_DISPLAY_RESOURCE_CHAR_SUB],
            disp->res[GAME_SYNC_DISPLAY_RESOURCE_PLTT_SUB], disp->res[GAME_SYNC_DISPLAY_RESOURCE_CELL_SUB], &setup,
            CELL_ACTOR_SURFACE_SUB, disp->heapId);
        CellActor_SetAutoAnim(disp->actors[GAME_SYNC_DISPLAY_ACTOR_SUB], TRUE);
        CellActor_SetVisible(disp->actors[GAME_SYNC_DISPLAY_ACTOR_SUB], TRUE);
    }
}

static void GameSyncDisplay_InitActor(GameSyncDisplay *disp, int index) {
    CellActorSetup setup;

    if (disp->actors[index] != NULL) {
        CellActor_Delete(disp->actors[index]);
    }
    setup.x = sActorPositions[index].x;
    setup.y = sActorPositions[index].y;
    setup.sequence = index;
    setup.priority = sActorPositions[index].priority;
    setup.bgPriority = 1;
    disp->actors[index] = CellActor_Create(disp->cellUnit, disp->res[GAME_SYNC_DISPLAY_RESOURCE_CHAR_ACTORS],
                                           disp->res[GAME_SYNC_DISPLAY_RESOURCE_PLTT_ACTORS],
                                           disp->res[GAME_SYNC_DISPLAY_RESOURCE_CELL_ACTORS], &setup,
                                           CELL_ACTOR_SURFACE_MAIN, disp->heapId);
    CellActor_SetAnimTime(disp->actors[index], 0);
    CellActor_SetAutoAnim(disp->actors[index], TRUE);
    CellActor_SetVisible(disp->actors[index], TRUE);
    CellActor_SetAffineMode(disp->actors[index], 2);
}

void GameSyncDisplay_PokemonIconSequence2(GameSyncDisplay *disp) {
    CellActor_SetSequence(disp->actors[GAME_SYNC_DISPLAY_ACTOR_POKEMON_ICON], 2);
}

static void GameSyncDisplay_DeleteActors(GameSyncDisplay *disp) {
    int i;

    for (i = 0; i < GAME_SYNC_DISPLAY_ACTOR_COUNT; i++) {
        if (disp->actors[i] != NULL) {
            CellActor_Delete(disp->actors[i]);
            disp->actors[i] = NULL;
        }
    }
}

static void GameSyncDisplay_LoadPokemonIconResource(GameSyncDisplay *disp) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, disp->heapId);

    disp->res[GAME_SYNC_DISPLAY_RESOURCE_PLTT_POKEMON_ICON] =
        CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), CELL_ACTOR_VRAM_BOTH, 0, disp->heapId);
    GFL_ArcToolFree(arc);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_GSYNC, disp->heapId);
    disp->res[GAME_SYNC_DISPLAY_RESOURCE_CELL_POKEMON_ICON] = CellActorSystem_LoadCellAnims(arc, 14, 27, disp->heapId);
    GFL_ArcToolFree(arc);
}

void GameSyncDisplay_CreatePokemonIcon(GameSyncDisplay *disp, BoxPkm *pkm, u32 surface) {
    const s32 x[] = { 133, 129 };
    const s32 y[] = { 128, 132 };
    CellActorSetup setup;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, disp->heapId);

    disp->res[GAME_SYNC_DISPLAY_RESOURCE_CHAR_POKEMON_ICON] =
        CellActorSystem_LoadChars(arc, PokemonIcon_GetFileOfPkm(pkm), FALSE, CELL_ACTOR_VRAM_BOTH, disp->heapId);
    if (surface == CELL_ACTOR_SURFACE_MAIN) {
        setup.x = x[1];
        setup.y = y[1];
    } else {
        setup.x = x[0];
        setup.y = y[0];
    }
    setup.sequence = 0;
    setup.priority = 3;
    setup.bgPriority = 1;
    disp->actors[GAME_SYNC_DISPLAY_ACTOR_POKEMON_ICON] =
        CellActor_Create(disp->cellUnit, disp->res[GAME_SYNC_DISPLAY_RESOURCE_CHAR_POKEMON_ICON],
                         disp->res[GAME_SYNC_DISPLAY_RESOURCE_PLTT_POKEMON_ICON],
                         disp->res[GAME_SYNC_DISPLAY_RESOURCE_CELL_POKEMON_ICON], &setup, surface, disp->heapId);
    CellActor_SetAutoAnim(disp->actors[GAME_SYNC_DISPLAY_ACTOR_POKEMON_ICON], FALSE);
    CellActor_SetVisible(disp->actors[GAME_SYNC_DISPLAY_ACTOR_POKEMON_ICON], TRUE);
    CellActor_SetPalette(disp->actors[GAME_SYNC_DISPLAY_ACTOR_POKEMON_ICON], PokemonIcon_GetPaletteOfPkm(pkm), 1);
    GFL_ArcToolFree(arc);
}

void GameSyncDisplay_StartPokemonIcon(GameSyncDisplay *disp) {
    CellActor_SetAutoAnim(disp->actors[GAME_SYNC_DISPLAY_ACTOR_POKEMON_ICON], TRUE);
}

void GameSyncDisplay_PokemonIconSequence1(GameSyncDisplay *disp) {
    CellActor_SetSequence(disp->actors[GAME_SYNC_DISPLAY_ACTOR_POKEMON_ICON], 1);
    CellActor_SetAutoAnim(disp->actors[GAME_SYNC_DISPLAY_ACTOR_POKEMON_ICON], TRUE);
}

// The progress gauge's colors, the line where it is filled and the lines below it, then white
static u16 sGaugeColors[10] = {
    GX_RGB(22, 21, 22), GX_RGB(23, 23, 23), GX_RGB(24, 24, 24), GX_RGB(25, 25, 25), GX_RGB(26, 26, 26),
    GX_RGB(27, 27, 27), GX_RGB(28, 28, 28), GX_RGB(29, 29, 29), GX_RGB(30, 30, 30), GX_RGB(31, 31, 31),
};

// Sways BG 3 line by line, and colors the progress gauge's lines
static void GameSyncDisplay_HBlank(TCB *task, void *work) {
    GameSyncDisplay *disp = work;
    s32 vcount = GX_GetVCount();
    int line = (vcount + (disp->waveLine + 1)) % 192;

    if (GX_IsHBlank()) {
        G2_SetBG3Offset(disp->waveTable[line], 0);
        if (disp->progressLine >= 192) {
            GX_LoadBGPltt(sGaugeColors, 10 * 0x20 + 2, 2);
        } else if (disp->progressLine == 0) {
            GX_LoadBGPltt(&sGaugeColors[9], 10 * 0x20 + 2, 2);
        } else if (vcount > 200) {
            GX_LoadBGPltt(sGaugeColors, 10 * 0x20 + 2, 2);
        } else if (disp->progressLine > vcount) {
            GX_LoadBGPltt(sGaugeColors, 10 * 0x20 + 2, 2);
        } else {
            int diff = vcount - disp->progressLine;

            if (diff < NELEMS(sGaugeColors) && diff >= 0) {
                GX_LoadBGPltt(&sGaugeColors[diff], 10 * 0x20 + 2, 2);
            } else {
                GX_LoadBGPltt(&sGaugeColors[9], 10 * 0x20 + 2, 2);
            }
        }
    }
}

void GameSyncDisplay_StartWave(GameSyncDisplay *disp) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_GSYNC, disp->heapId);

    GFL_G2DIOLoadNSCRSync(arc, 22, 3, 0, CHAR_POSITION(disp->mainBgChars), 0, FALSE, disp->heapId);
    GFL_ArcToolFree(arc);
    disp->hblankTask = GFL_HBlankTCBAdd(GameSyncDisplay_HBlank, disp, 0);
    SineWaveTable_Make(disp->waveTable, 192, 0x5b0, 0x1800);
}

void GameSyncDisplay_StartFade(GameSyncDisplay *disp, BOOL fadeIn) {
    if (fadeIn) {
        disp->fade = 0;
        disp->fadeStep = 1;
    } else {
        // BUG: a fade out starts past the 10 that ends a fade, so it stops at once and leaves BG 3 shown
#ifdef BUGFIX
        disp->fade = FX32_CONST(10);
#else
        disp->fade = FX32_CONST(16);
#endif
        disp->fadeStep = -1;
    }
}

// Blends BG 3 in or out over the others
static void GameSyncDisplay_UpdateFade(GameSyncDisplay *disp) {
    int alpha;

    if (disp->fadeStep != 0) {
        disp->fade += disp->fadeStep << 10;
        alpha = disp->fade >> FX32_SHIFT;
        GFL_BGSystemSetBGEnabled(3, TRUE);
        if (alpha > 10) {
            disp->fadeStep = 0;
        } else if (alpha < 0) {
            alpha = 0;
            GFL_BGSystemSetBGEnabled(3, FALSE);
            // The fade ends, with the clamped alpha's 0
            disp->fadeStep = alpha;
        } else {
            G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG3,
                               GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 |
                                   GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD,
                               alpha, 8);
        }
    }
}

void GameSyncDisplay_SetProgress(GameSyncDisplay *disp, int percent) {
    f32 height = (f32)percent * 1.2;
    int line;

    if (percent > 100) {
        line = 0;
    } else {
        line = 120.0f - height;
    }
    if (disp->progressLine > line) {
        disp->progressLine = line;
    }
}

static void GameSyncDisplay_StartPokemonFloat(GameSyncDisplay *disp, int index) {
    GameSyncDisplay_UploadPokemonFloat(disp, index, disp->floatPokemonActor);
    {
        CellActor *actor = disp->floatPokemonActor;
        CellActorPosition pos = { 128, 0 };
        CellActorScale scale = { FX32_ONE, FX32_ONE };

        CellActor_SetSurfacePosition(actor, &pos, CELL_ACTOR_SURFACE_MAIN);
        CellActor_SetScale(actor, &scale);
        CellActor_SetAutoAnim(actor, FALSE);
        CellActor_SetVisible(actor, FALSE);
        CellActor_SetObjMode(actor, 1);
        CellActor_SetAffineMode(actor, 2);
        disp->floats[index].actor = actor;
    }
}

static void GameSyncDisplay_HideFloat(GameSyncDisplayFloat *fl) {
    if (fl->actor != NULL) {
        CellActor_SetVisible(fl->actor, FALSE);
    }
    fl->actor = NULL;
}

static void GameSyncDisplay_StartItemFloat(GameSyncDisplay *disp, int index) {
    GameSyncDisplay_UploadItemFloat(disp, index, disp->floatItemActor);
    {
        CellActor *actor = disp->floatItemActor;
        CellActorPosition pos = { 156, 28 };
        CellActorScale scale = { FX32_ONE, FX32_ONE };

        CellActor_SetSurfacePosition(actor, &pos, CELL_ACTOR_SURFACE_MAIN);
        CellActor_SetScale(actor, &scale);
        CellActor_SetAutoAnim(actor, FALSE);
        CellActor_SetVisible(actor, FALSE);
        CellActor_SetObjMode(actor, 1);
        CellActor_SetAffineMode(actor, 2);
        disp->floats[index].actor = actor;
    }
}

// Moves a float down from the top of the screen, swaying, and shrinks it until it vanishes
static void GameSyncDisplay_UpdateFloat(GameSyncDisplayFloat *fl) {
    CellActorPosition pos;
    CellActorScale scale;
    s16 swayX;
    s16 swayY;

    if (fl == NULL) {
        return;
    }
    swayX = (s16)(FX_SinIdx(fl->angleX) * 4) >> FX32_SHIFT;
    swayY = (s16)(FX_SinIdx(fl->angleY) * 3) >> FX32_SHIFT;
    if (fl->actor != NULL) {
        CellActor_GetSurfacePosition(fl->actor, &pos, CELL_ACTOR_SURFACE_MAIN);
        u16 x = fl->x;

        pos.x = x + swayX + swayY;
        pos.y = (fl->y + swayX + swayY + fl->timer) >> 2;
        if (fl->timer % 8 == 0) {
            if (x > 128) {
                fl->x = x - 1;
            } else {
                fl->x = x + 1;
            }
        }
        CellActor_SetSurfacePosition(fl->actor, &pos, CELL_ACTOR_SURFACE_MAIN);
        CellActor_SetVisible(fl->actor, TRUE);
        fl->timer++;
        if (pos.y > 25) {
            CellActor_GetScale(fl->actor, &scale);
            scale.x -= 16;
            scale.y -= 16;
            if (scale.x < 0 || scale.y < 0) {
                GameSyncDisplay_HideFloat(fl);
            } else {
                CellActor_SetScale(fl->actor, &scale);
            }
        }
        if (pos.y > 50) {
            GameSyncDisplay_HideFloat(fl);
        }
    } else {
        fl->done = TRUE;
    }
    if (!fl->done) {
        fl->angleX += (u16)(GFL_RandomLC(12) + 200);
        fl->angleY -= (u16)(GFL_RandomLC(12) + 666);
    }
}

// Moves the floats. Another item starts when no item is floating, and another Pokémon when nothing is, since
// `floating` isn't cleared between the two
void GameSyncDisplay_UpdateFloats(GameSyncDisplay *disp) {
    BOOL floating = FALSE;
    int i;

    for (i = 0; i < GAME_SYNC_DISPLAY_FLOAT_ITEM_COUNT; i++) {
        if (disp->floats[i].active && !disp->floats[i].done) {
            GameSyncDisplay_UpdateFloat(&disp->floats[i]);
            floating = TRUE;
        }
    }
    if (!floating) {
        for (i = 0; i < GAME_SYNC_DISPLAY_FLOAT_ITEM_COUNT; i++) {
            int index = GFL_RandomLC(GAME_SYNC_DISPLAY_FLOAT_ITEM_COUNT);

            if (!disp->floats[index].active && disp->floats[index].id != 0) {
                disp->floats[index].active = TRUE;
                disp->floats[index].x = GFL_RandomLC(128) + 64;
                disp->floats[index].y = 0;
                GameSyncDisplay_StartItemFloat(disp, index);
                break;
            }
        }
    }
    for (i = 0; i < GAME_SYNC_DISPLAY_FLOAT_POKEMON_COUNT; i++) {
        int index = i + GAME_SYNC_DISPLAY_FLOAT_ITEM_COUNT;

        if (disp->floats[index].active && !disp->floats[index].done) {
            GameSyncDisplay_UpdateFloat(&disp->floats[index]);
            floating = TRUE;
        }
    }
    if (!floating) {
        for (i = 0; i < GAME_SYNC_DISPLAY_FLOAT_POKEMON_COUNT; i++) {
            int index = GFL_RandomLC(GAME_SYNC_DISPLAY_FLOAT_POKEMON_COUNT) + GAME_SYNC_DISPLAY_FLOAT_ITEM_COUNT;

            if (!disp->floats[index].active && disp->floats[index].id != 0) {
                disp->floats[index].active = TRUE;
                disp->floats[index].x = GFL_RandomLC(128) + 64;
                disp->floats[index].y = 0;
                GameSyncDisplay_StartPokemonFloat(disp, index);
                return;
            }
        }
    }
}

// Sets a float's Pokémon, if it is one with an overworld model
void GameSyncDisplay_SetFloatPokemon(GameSyncDisplay *disp, int index, int species, int form, int sex) {
    WalkingPokemonData *data = LoadWalkingPokemonData(disp->heapId);

    if (species != SPECIES_NONE && species <= SPECIES_GENESECT) {
        if (GetFieldPokemonActorLUTIndex_(data, species, sex, form) != WALKING_POKEMON_INDEX_NONE) {
            disp->floats[index].id = species;
            disp->floats[index].form = form;
            if (sex > GENDER_UNKNOWN) {
                sex = GENDER_MALE;
            }
            disp->floats[index].sex = sex;
        }
    }
    FreeWalkingPokemonData(data);
}

void GameSyncDisplay_SetFloatItem(GameSyncDisplay *disp, int index, u16 item) {
    disp->floats[index].id = item;
}

void GameSyncDisplay_LoadFloatGraphics(GameSyncDisplay *disp) {
    NNSG2dCharacterData *chars;
    NNSG2dPaletteData *palette;
    ArcTool *itemArc;
    ArcTool *iconArc;
    void *file;
    int i;

    itemArc = GFL_ArcSystemCreateFileHandle(ARCID_ITEMGRA, disp->heapId);
    for (i = 0; i < GAME_SYNC_DISPLAY_FLOAT_ITEM_COUNT; i++) {
        int item = disp->floats[i].id;

        if (item != ITEM_NONE) {
            file = GFL_ArcToolReadHeapNew(itemArc, GetItemGraphicsDataID(item, ITEM_FILE_ICON_PLTT), disp->heapId);
            NNS_G2dGetUnpackedPaletteData(file, &palette);
            MI_CpuCopy8(palette->pRawData, disp->floatGraphics[i].palette, sizeof(disp->floatGraphics[i].palette));
            GFL_HeapFree(file);
            file = GFL_ArcToolReadHeapNew(itemArc, GetItemGraphicsDataID(item, ITEM_FILE_ICON_CHAR), disp->heapId);
            NNS_G2dGetUnpackedBGCharacterData(file, &chars);
            MI_CpuCopy8(chars->pRawData, disp->floatGraphics[i].chars, sizeof(disp->floatGraphics[i].chars));
            GFL_HeapFree(file);
        }
    }
    GFL_ArcToolFree(itemArc);

    iconArc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, disp->heapId);
    for (i = 0; i < GAME_SYNC_DISPLAY_FLOAT_POKEMON_COUNT; i++) {
        int index = i + GAME_SYNC_DISPLAY_FLOAT_ITEM_COUNT;
        int species = disp->floats[index].id;

        if (species != SPECIES_NONE) {
            int sex = disp->floats[index].sex;
            u32 form = PML_PkmSanitizeForme(species, disp->floats[index].form);
            u32 paletteNumber = PokemonIcon_GetPalette(species, form, sex, FALSE);
            u16 icon = PokemonParty_GetIconIndex(species, form, sex, FALSE);

            file = GFL_ArcToolReadHeapNew(iconArc, icon, disp->heapId);
            NNS_G2dGetUnpackedBGCharacterData(file, &chars);
            MI_CpuCopy8(chars->pRawData, disp->floatGraphics[index].chars, sizeof(disp->floatGraphics[index].chars));
            GFL_HeapFree(file);
            disp->floatGraphics[index].paletteNumber = paletteNumber;
        }
    }
    GFL_ArcToolFree(iconArc);
}

static void GameSyncDisplay_UploadPokemonFloat(GameSyncDisplay *disp, int index, CellActor *actor) {
    NNSG2dImageProxy proxy;

    CellActor_GetImageProxy(actor, &proxy);
    MI_CpuCopy8(disp->floatGraphics[index].chars,
                (void *)(HW_OBJ_VRAM + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                sizeof(disp->floatGraphics[index].chars));
    CellActor_SetPalette(actor, (u8)disp->floatGraphics[index].paletteNumber, 1);
}

static void GameSyncDisplay_UploadItemFloat(GameSyncDisplay *disp, int index, CellActor *actor) {
    NNSG2dImageProxy proxy;

    CellActor_GetImageProxy(actor, &proxy);
    MI_CpuCopy8(disp->floatGraphics[index].chars,
                (void *)(HW_OBJ_VRAM + proxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_2DMAIN]),
                sizeof(disp->floatGraphics[index].chars));
    DC_FlushRange(disp->floatGraphics[index].palette, sizeof(disp->floatGraphics[index].palette));
    GX_LoadOBJPltt(disp->floatGraphics[index].palette, 8 * 0x20, sizeof(disp->floatGraphics[index].palette));
}

// The actor the floating Pokémon are drawn with, by turns
static void GameSyncDisplay_CreatePokemonFloatActor(GameSyncDisplay *disp) {
    CellActorSetup setup;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, disp->heapId);
    u16 icon = PokemonParty_GetIconIndex(SPECIES_BULBASAUR, 0, 0, FALSE);

    disp->res[GAME_SYNC_DISPLAY_RESOURCE_CHAR_FLOAT_POKEMON] =
        CellActorSystem_LoadChars(arc, icon, FALSE, CELL_ACTOR_VRAM_MAIN, disp->heapId);
    setup.x = 133;
    setup.y = 128;
    setup.sequence = 0;
    setup.priority = 3;
    setup.bgPriority = 2;
    disp->floatPokemonActor = CellActor_Create(disp->cellUnit, disp->res[GAME_SYNC_DISPLAY_RESOURCE_CHAR_FLOAT_POKEMON],
                                               disp->res[GAME_SYNC_DISPLAY_RESOURCE_PLTT_POKEMON_ICON],
                                               disp->res[GAME_SYNC_DISPLAY_RESOURCE_CELL_POKEMON_ICON], &setup,
                                               CELL_ACTOR_SURFACE_MAIN, disp->heapId);
    CellActor_SetAutoAnim(disp->floatPokemonActor, FALSE);
    CellActor_SetVisible(disp->floatPokemonActor, FALSE);
    GFL_ArcToolFree(arc);
}

// The actor the floating items are drawn with, by turns
static void GameSyncDisplay_CreateItemFloatActor(GameSyncDisplay *disp) {
    CellActorSetup setup;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_ITEMGRA, disp->heapId);

    disp->res[GAME_SYNC_DISPLAY_RESOURCE_PLTT_ITEM] =
        CellActorSystem_LoadPlttRange(arc, GetItemGraphicsDataID(ITEM_MASTER_BALL, ITEM_FILE_ICON_PLTT),
                                      CELL_ACTOR_VRAM_MAIN, 8 * 0x20, 0, 1, disp->heapId);
    disp->res[GAME_SYNC_DISPLAY_RESOURCE_CHAR_ITEM] = CellActorSystem_LoadChars(
        arc, GetItemGraphicsDataID(ITEM_MASTER_BALL, ITEM_FILE_ICON_CHAR), FALSE, CELL_ACTOR_VRAM_MAIN, disp->heapId);
    disp->res[GAME_SYNC_DISPLAY_RESOURCE_CELL_ITEM] = CellActorSystem_LoadCellAnims(arc, 1, 0, disp->heapId);
    GFL_ArcToolFree(arc);
    setup.x = 156;
    setup.y = 28;
    setup.sequence = 0;
    setup.priority = 0;
    setup.bgPriority = 2;
    disp->floatItemActor = CellActor_Create(disp->cellUnit, disp->res[GAME_SYNC_DISPLAY_RESOURCE_CHAR_ITEM],
                                            disp->res[GAME_SYNC_DISPLAY_RESOURCE_PLTT_ITEM],
                                            disp->res[GAME_SYNC_DISPLAY_RESOURCE_CELL_ITEM], &setup,
                                            CELL_ACTOR_SURFACE_MAIN, disp->heapId);
    CellActor_SetAutoAnim(disp->floatItemActor, FALSE);
    CellActor_SetVisible(disp->floatItemActor, FALSE);
}
