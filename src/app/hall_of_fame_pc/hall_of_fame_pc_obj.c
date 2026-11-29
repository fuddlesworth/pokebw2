#include "types.h"
#include "app/hall_of_fame_pc/hall_of_fame_pc_main.h"
#include "app/hall_of_fame_pc/hall_of_fame_pc_obj.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_math_util.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "pml/pml_pokemon_graphic.h"
#include "pml/pml_pokemon_party.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_palette_anim.h"

// The Hall of Fame PC's actors: the Pokémon on their ring, the buttons and the page number. The ROM doesn't name
// this file; the name is a guess, after box2_obj.c

#define HALL_OF_FAME_PC_OBJ_RESOURCE_NONE 0xffffffff

// The common cells for the screen's OBJ VRAM mapping, 128 KB
#define HALL_OF_FAME_PC_OBJ_MAPPING_128K 2

// The ring's center and radii, in pixels
#define HALL_OF_FAME_PC_OBJ_RING_X 128
#define HALL_OF_FAME_PC_OBJ_RING_Y 88
#define HALL_OF_FAME_PC_OBJ_RING_RADIUS_X 100
#define HALL_OF_FAME_PC_OBJ_RING_RADIUS_Y 44

// An actor and the resources it uses
typedef struct {
    CellActorSetup setup;
    u32 chars;
    u32 palette;
    u32 cellAnims;
    u16 unk14;
    u16 surface;
} HallOfFamePCObjSetup;

// Where a Pokémon is on the ring, in degrees, and how dark it is there
typedef struct {
    u16 angle;
    u16 fade;
} HallOfFamePCObjPlace;

static void HallOfFamePCObj_InitCellActor(void);
static void HallOfFamePCObj_InitResources(HallOfFamePCWork *work);
static void HallOfFamePCObj_FreeChars(HallOfFamePCWork *work, u32 id);
static void HallOfFamePCObj_FreePalette(HallOfFamePCWork *work, u32 id);
static void HallOfFamePCObj_FreeCellAnims(HallOfFamePCWork *work, u32 id);
static void HallOfFamePCObj_FreeResources(HallOfFamePCWork *work);
static CellActor *HallOfFamePCObj_AddActor(HallOfFamePCWork *work, const HallOfFamePCObjSetup *setup);
static void HallOfFamePCObj_AddButtons(HallOfFamePCWork *work);
static void HallOfFamePCObj_DeleteActor(HallOfFamePCWork *work, u32 id);
static void HallOfFamePCObj_DeleteActors(HallOfFamePCWork *work);
static void HallOfFamePCObj_InitPageOam(HallOfFamePCWork *work);
static void HallOfFamePCObj_ExitPageOam(HallOfFamePCWork *work);

static const HallOfFamePCObjSetup sHallOfFamePCObjButtonSetups[] = {
    { { 8, 168, 4, 0, 0 },
      HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON,
      HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON,
      HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON,
      0,
      CELL_ACTOR_SURFACE_MAIN },
    { { 88, 168, 5, 0, 0 },
      HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON,
      HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON,
      HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON,
      0,
      CELL_ACTOR_SURFACE_MAIN },
    { { 200, 168, 0, 0, 0 },
      HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON,
      HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON,
      HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON,
      0,
      CELL_ACTOR_SURFACE_MAIN },
    { { 232, 168, 1, 0, 0 },
      HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON,
      HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON,
      HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON,
      0,
      CELL_ACTOR_SURFACE_MAIN },
};

// The Pokémon; HallOfFamePCObj_SetPokemonPosition moves them onto the ring
static const HallOfFamePCObjSetup sHallOfFamePCObjPokemonSetups[HALL_OF_FAME_TEAM_SIZE] = {
    { { 128, 132, 0, 0, 2 }, 0, 0, 0, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 40, 124, 0, 1, 2 }, 1, 1, 1, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 224, 124, 0, 2, 2 }, 2, 2, 2, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 128, 44, 0, 3, 2 }, 3, 3, 3, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 40, 52, 0, 4, 2 }, 4, 4, 4, 0, CELL_ACTOR_SURFACE_MAIN },
    { { 224, 52, 0, 5, 2 }, 5, 5, 5, 0, CELL_ACTOR_SURFACE_MAIN },
};

// The places of a team's Pokémon by their number, the first at the front
static const HallOfFamePCObjPlace sHallOfFamePCObjPlaces[HALL_OF_FAME_TEAM_SIZE][HALL_OF_FAME_TEAM_SIZE] = {
    { { 90, 0 } },
    { { 90, 0 }, { 270, 12 } },
    { { 90, 0 }, { 210, 10 }, { 330, 10 } },
    { { 90, 0 }, { 180, 7 }, { 270, 12 }, { 0, 7 } },
    { { 90, 0 }, { 162, 8 }, { 234, 10 }, { 306, 10 }, { 18, 8 } },
    { { 90, 0 }, { 150, 8 }, { 210, 10 }, { 270, 12 }, { 330, 10 }, { 30, 8 } },
};

void HallOfFamePCObj_Init(HallOfFamePCWork *work) {
    HallOfFamePCObj_InitCellActor();
    HallOfFamePCObj_InitResources(work);
    HallOfFamePCObj_AddButtons(work);
    HallOfFamePCObj_InitPageOam(work);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

void HallOfFamePCObj_Exit(HallOfFamePCWork *work) {
    HallOfFamePCObj_ExitPageOam(work);
    HallOfFamePCObj_DeleteActors(work);
    HallOfFamePCObj_FreeResources(work);
    CellActorSystem_Delete();
}

void HallOfFamePCObj_Animate(HallOfFamePCWork *work) {
    u32 i;

    for (i = 0; i < HALL_OF_FAME_PC_OBJ_MAX; i++) {
        if (work->actors[i] != NULL && CellActor_IsAutoAnim(work->actors[i]) != TRUE) {
            CellActor_SetAnimSpeed(work->actors[i], FX32_ONE);
        }
    }
    CellActorSystem_Draw();
}

void HallOfFamePCObj_SetVisible(HallOfFamePCWork *work, u32 id, BOOL visible) {
    if (work->actors[id] != NULL) {
        CellActor_SetVisible(work->actors[id], visible);
    }
}

void HallOfFamePCObj_SetAnim(HallOfFamePCWork *work, u32 id, u32 sequence) {
    CellActor_SetAnimTime(work->actors[id], 0);
    CellActor_SetSequence(work->actors[id], sequence);
    CellActor_SetAutoAnim(work->actors[id], TRUE);
}

BOOL HallOfFamePCObj_IsAnimating(HallOfFamePCWork *work, u32 id) {
    return CellActor_IsAnimActive(work->actors[id]);
}

void HallOfFamePCObj_SetPosition(HallOfFamePCWork *work, u32 id, s16 x, s16 y) {
    CellActorPosition pos;

    pos.x = x;
    pos.y = y;
    CellActor_SetSurfacePosition(work->actors[id], &pos, CELL_ACTOR_SURFACE_MAIN);
}

void HallOfFamePCObj_GetPosition(HallOfFamePCWork *work, u32 id, s16 *x, s16 *y) {
    CellActorPosition pos;

    CellActor_GetSurfacePosition(work->actors[id], &pos, CELL_ACTOR_SURFACE_MAIN);
    *x = pos.x;
    *y = pos.y;
}

static void HallOfFamePCObj_InitCellActor(void) {
    CellActorSystemSetup setup = {
        0, 0, 0, 512, 4, 124, 4, 124, 0, 28, HALL_OF_FAME_PC_OBJ_RESOURCE_MAX, 28, 0, 16, 16
    };

    CellActorSystem_Create(&setup, HallOfFamePCMain_GetVramBanks(), HEAPID_HALL_OF_FAME_PC);
}

static void HallOfFamePCObj_InitResources(HallOfFamePCWork *work) {
    ArcTool *arc;
    u32 i;

    for (i = 0; i < HALL_OF_FAME_PC_OBJ_RESOURCE_MAX; i++) {
        work->chars[i] = HALL_OF_FAME_PC_OBJ_RESOURCE_NONE;
    }
    for (i = 0; i < HALL_OF_FAME_PC_OBJ_RESOURCE_MAX; i++) {
        work->palettes[i] = HALL_OF_FAME_PC_OBJ_RESOURCE_NONE;
    }
    for (i = 0; i < HALL_OF_FAME_PC_OBJ_RESOURCE_MAX; i++) {
        work->cellAnims[i] = HALL_OF_FAME_PC_OBJ_RESOURCE_NONE;
    }

    arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_TAIL(HEAPID_HALL_OF_FAME_PC));
    work->chars[HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON] = CellActorSystem_LoadChars(
        arc, AppMenuCommon_GetTouchBarCharFile(), FALSE, CELL_ACTOR_VRAM_MAIN, HEAPID_HALL_OF_FAME_PC);
    work->palettes[HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON] =
        CellActorSystem_LoadPltt(arc, AppMenuCommon_GetTouchBarPaletteFile(), CELL_ACTOR_VRAM_MAIN,
                                 HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON * 0x20, HEAPID_HALL_OF_FAME_PC);
    work->cellAnims[HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON] = CellActorSystem_LoadCellAnims(
        arc, AppMenuCommon_GetTouchBarCellFile(HALL_OF_FAME_PC_OBJ_MAPPING_128K),
        AppMenuCommon_GetTouchBarAnimFile(HALL_OF_FAME_PC_OBJ_MAPPING_128K), HEAPID_HALL_OF_FAME_PC);
    GFL_ArcToolFree(arc);
}

static void HallOfFamePCObj_FreeChars(HallOfFamePCWork *work, u32 id) {
    if (work->chars[id] != HALL_OF_FAME_PC_OBJ_RESOURCE_NONE) {
        CellActorSystem_FreeChars(work->chars[id]);
        work->chars[id] = HALL_OF_FAME_PC_OBJ_RESOURCE_NONE;
    }
}

static void HallOfFamePCObj_FreePalette(HallOfFamePCWork *work, u32 id) {
    if (work->palettes[id] != HALL_OF_FAME_PC_OBJ_RESOURCE_NONE) {
        CellActorSystem_FreePltt(work->palettes[id]);
        work->palettes[id] = HALL_OF_FAME_PC_OBJ_RESOURCE_NONE;
    }
}

static void HallOfFamePCObj_FreeCellAnims(HallOfFamePCWork *work, u32 id) {
    if (work->cellAnims[id] != HALL_OF_FAME_PC_OBJ_RESOURCE_NONE) {
        CellActorSystem_FreeCellAnims(work->cellAnims[id]);
        work->cellAnims[id] = HALL_OF_FAME_PC_OBJ_RESOURCE_NONE;
    }
}

static void HallOfFamePCObj_FreeResources(HallOfFamePCWork *work) {
    u32 i;

    for (i = 0; i < HALL_OF_FAME_PC_OBJ_RESOURCE_MAX; i++) {
        HallOfFamePCObj_FreeChars(work, i);
    }
    for (i = 0; i < HALL_OF_FAME_PC_OBJ_RESOURCE_MAX; i++) {
        HallOfFamePCObj_FreePalette(work, i);
    }
    for (i = 0; i < HALL_OF_FAME_PC_OBJ_RESOURCE_MAX; i++) {
        HallOfFamePCObj_FreeCellAnims(work, i);
    }
}

static CellActor *HallOfFamePCObj_AddActor(HallOfFamePCWork *work, const HallOfFamePCObjSetup *setup) {
    return CellActor_Create(work->unit, work->chars[setup->chars], work->palettes[setup->palette],
                            work->cellAnims[setup->cellAnims], &setup->setup, setup->surface, HEAPID_HALL_OF_FAME_PC);
}

static void HallOfFamePCObj_AddButtons(HallOfFamePCWork *work) {
    u32 i;

    work->unit = CellActorUnit_Create(31, 0, HEAPID_HALL_OF_FAME_PC);
    for (i = 0; i < HALL_OF_FAME_PC_OBJ_MAX; i++) {
        work->actors[i] = NULL;
    }
    for (i = HALL_OF_FAME_PC_OBJ_ARROW_LEFT; i <= HALL_OF_FAME_PC_OBJ_RETURN; i++) {
        work->actors[i] =
            HallOfFamePCObj_AddActor(work, &sHallOfFamePCObjButtonSetups[i - HALL_OF_FAME_PC_OBJ_ARROW_LEFT]);
    }

    // A single page has no arrows
    if (work->pageMax == 1) {
        HallOfFamePCObj_SetVisible(work, HALL_OF_FAME_PC_OBJ_ARROW_LEFT, FALSE);
        HallOfFamePCObj_SetVisible(work, HALL_OF_FAME_PC_OBJ_ARROW_RIGHT, FALSE);
    }
}

static void HallOfFamePCObj_DeleteActor(HallOfFamePCWork *work, u32 id) {
    if (work->actors[id] != NULL) {
        CellActor_Delete(work->actors[id]);
        work->actors[id] = NULL;
    }
}

static void HallOfFamePCObj_DeleteActors(HallOfFamePCWork *work) {
    u32 i;

    for (i = 0; i < HALL_OF_FAME_PC_OBJ_MAX; i++) {
        HallOfFamePCObj_DeleteActor(work, i);
    }
    CellActorUnit_Delete(work->unit);
}

void HallOfFamePCObj_LoadPokemon(HallOfFamePCWork *work) {
    ArcTool *arc;
    HallOfFamePCTeam *team;
    HallOfFamePokemon *pokemon;
    HallOfFamePCObjSetup setup;
    CellActor **actor;
    BOOL rare;
    u32 i;
    u16 id;

    for (i = HALL_OF_FAME_PC_OBJ_POKEMON_A; i <= HALL_OF_FAME_PC_OBJ_POKEMON_B + HALL_OF_FAME_TEAM_SIZE - 1; i++) {
        HallOfFamePCObj_SetVisible(work, i, FALSE);
    }

    team = &work->teams[work->page];
    arc = MakePokemonGraphicArcHandle(HEAPID_TAIL(HEAPID_HALL_OF_FAME_PC));

    for (i = 0; i < team->count; i++) {
        setup = sHallOfFamePCObjPokemonSetups[i];
        pokemon = &team->pokemon[i];
        rare = PML_UtilPIDIsRare(pokemon->trainerId, pokemon->personality);

        if (work->objSwap == 1) {
            setup.chars += HALL_OF_FAME_TEAM_SIZE;
            setup.palette += HALL_OF_FAME_TEAM_SIZE;
            setup.cellAnims += HALL_OF_FAME_TEAM_SIZE;
            id = i + HALL_OF_FAME_PC_OBJ_POKEMON_B;
            actor = &work->actors[id];
        } else {
            id = i;
            actor = &work->actors[id];
        }

        work->chars[setup.chars] =
            PokemonGraphic_LoadCellActorChars(arc, pokemon->species, pokemon->form, pokemon->sex, rare, 0, FALSE,
                                              pokemon->personality, CELL_ACTOR_VRAM_MAIN, HEAPID_HALL_OF_FAME_PC);
        work->palettes[setup.palette] =
            PokemonGraphic_LoadCellActorPalette(arc, pokemon->species, pokemon->form, pokemon->sex, rare, 0, FALSE,
                                                CELL_ACTOR_VRAM_MAIN, id * 0x20, HEAPID_HALL_OF_FAME_PC);
        work->cellAnims[setup.cellAnims] = PokemonGraphic_LoadCellActorCellAnims(
            pokemon->species, pokemon->form, pokemon->sex, rare, 0, FALSE, HALL_OF_FAME_PC_OBJ_MAPPING_128K,
            CELL_ACTOR_VRAM_MAIN, HEAPID_HALL_OF_FAME_PC);
        *actor = HallOfFamePCObj_AddActor(work, &setup);

        HallOfFamePCObj_SetPokemonPosition(work, id, sHallOfFamePCObjPlaces[team->count - 1][i].angle);
        work->angle[i] = sHallOfFamePCObjPlaces[team->count - 1][i].angle;
    }

    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_VRAM_MAIN_OBJ, 0, 0x200);
    GFL_ArcToolFree(arc);

    // Free the set that the last page used
    if (work->objSwap == 1) {
        for (i = HALL_OF_FAME_PC_OBJ_POKEMON_A; i <= HALL_OF_FAME_PC_OBJ_POKEMON_A + HALL_OF_FAME_TEAM_SIZE - 1; i++) {
            HallOfFamePCObj_DeleteActor(work, i);
        }
        for (i = HALL_OF_FAME_PC_OBJ_POKEMON_A; i <= HALL_OF_FAME_PC_OBJ_POKEMON_A + HALL_OF_FAME_TEAM_SIZE - 1; i++) {
            HallOfFamePCObj_FreeChars(work, i);
        }
        for (i = HALL_OF_FAME_PC_OBJ_POKEMON_A; i <= HALL_OF_FAME_PC_OBJ_POKEMON_A + HALL_OF_FAME_TEAM_SIZE - 1; i++) {
            HallOfFamePCObj_FreePalette(work, i);
        }
        for (i = HALL_OF_FAME_PC_OBJ_POKEMON_A; i <= HALL_OF_FAME_PC_OBJ_POKEMON_A + HALL_OF_FAME_TEAM_SIZE - 1; i++) {
            HallOfFamePCObj_FreeCellAnims(work, i);
        }
    } else {
        for (i = HALL_OF_FAME_PC_OBJ_POKEMON_B; i <= HALL_OF_FAME_PC_OBJ_POKEMON_B + HALL_OF_FAME_TEAM_SIZE - 1; i++) {
            HallOfFamePCObj_DeleteActor(work, i);
        }
        for (i = HALL_OF_FAME_PC_OBJ_POKEMON_B; i <= HALL_OF_FAME_PC_OBJ_POKEMON_B + HALL_OF_FAME_TEAM_SIZE - 1; i++) {
            HallOfFamePCObj_FreeChars(work, i);
        }
        for (i = HALL_OF_FAME_PC_OBJ_POKEMON_B; i <= HALL_OF_FAME_PC_OBJ_POKEMON_B + HALL_OF_FAME_TEAM_SIZE - 1; i++) {
            HallOfFamePCObj_FreePalette(work, i);
        }
        for (i = HALL_OF_FAME_PC_OBJ_POKEMON_B; i <= HALL_OF_FAME_PC_OBJ_POKEMON_B + HALL_OF_FAME_TEAM_SIZE - 1; i++) {
            HallOfFamePCObj_FreeCellAnims(work, i);
        }
    }
    work->objSwap ^= 1;

    HallOfFamePCObj_SortPriority(work);
}

u32 HallOfFamePCObj_GetPokemonBase(HallOfFamePCWork *work) {
    if (work->objSwap == 0) {
        return HALL_OF_FAME_PC_OBJ_POKEMON_B;
    }
    return HALL_OF_FAME_PC_OBJ_POKEMON_A;
}

void HallOfFamePCObj_SetPokemonPosition(HallOfFamePCWork *work, u32 id, s32 angle) {
    fx32 x = FX_MUL(GFL_MathCosDegWrap(angle), HALL_OF_FAME_PC_OBJ_RING_RADIUS_X * FX32_ONE);
    fx32 y = FX_MUL(GFL_MathSinDegWrap(angle), HALL_OF_FAME_PC_OBJ_RING_RADIUS_Y * FX32_ONE);

    HallOfFamePCObj_SetPosition(work, id, FX_Whole((x + HALL_OF_FAME_PC_OBJ_RING_X * FX32_ONE) & 0x7ffff000),
                                FX_Whole((y + HALL_OF_FAME_PC_OBJ_RING_Y * FX32_ONE) & 0x7ffff000));
}

void HallOfFamePCObj_SortPriority(HallOfFamePCWork *work) {
    u8 ids[HALL_OF_FAME_TEAM_SIZE];
    s16 x, y;
    s16 otherX, otherY;
    u32 base;
    u8 i, j;
    u8 tmp;

    base = HallOfFamePCObj_GetPokemonBase(work);
    for (i = 0; i < HALL_OF_FAME_TEAM_SIZE; i++) {
        ids[i] = base + i;
    }

    // The lower on the screen, the nearer
    for (i = 0; i < work->teams[work->page].count - 1; i++) {
        HallOfFamePCObj_GetPosition(work, ids[i], &x, &y);
        for (j = i + 1; j < work->teams[work->page].count; j++) {
            HallOfFamePCObj_GetPosition(work, ids[j], &otherX, &otherY);
            if (y < otherY) {
                tmp = ids[i];
                ids[i] = ids[j];
                ids[j] = tmp;
                y = otherY;
            }
        }
    }

    for (i = 0; i < work->teams[work->page].count; i++) {
        if (work->actors[ids[i]] != NULL) {
            CellActor_SetPriority(work->actors[ids[i]], i);
        }
    }
}

void HallOfFamePCObj_SetPokemonFade(HallOfFamePCWork *work, BOOL on) {
    u16 pos = work->pokemonPosition;
    u16 i;

    for (i = 0; i < work->teams[work->page].count; i++) {
        if (on == TRUE) {
            work->fade[pos] = sHallOfFamePCObjPlaces[work->teams[work->page].count - 1][i].fade;
            work->fadeNow[pos] = work->fade[pos];
            pos++;
            if (pos >= work->teams[work->page].count) {
                pos = 0;
            }
        } else {
            work->fade[i] = 0;
            work->fadeNow[i] = 0;
        }
    }
}

static void HallOfFamePCObj_InitPageOam(HallOfFamePCWork *work) {
    BmpOamActorSetup setup;

    work->bmpOam = BmpOam_Init(HEAPID_HALL_OF_FAME_PC, work->unit);
    work->pageBitmap = GFL_BitmapCreate(5, 3, 0x20, HEAPID_HALL_OF_FAME_PC);

    setup.bitmap = work->pageBitmap;
    setup.x = 40;
    setup.y = 168;
    setup.palette = work->palettes[HALL_OF_FAME_PC_OBJ_RESOURCE_BUTTON];
    setup.paletteOffset = 1;
    setup.priority = 0;
    setup.bgPriority = 0;
    setup.surface = 0xffff;
    setup.vramType = CELL_ACTOR_VRAM_MAIN;
    work->pageActor = BmpOam_ActorAdd(work->bmpOam, &setup);

    if (work->pageMax == 1) {
        BmpOam_ActorSetDrawEnable(work->pageActor, FALSE);
    }
}

static void HallOfFamePCObj_ExitPageOam(HallOfFamePCWork *work) {
    BmpOam_ActorDel(work->pageActor);
    GFL_BitmapFree(work->pageBitmap);
    BmpOam_Exit(work->bmpOam);
}
