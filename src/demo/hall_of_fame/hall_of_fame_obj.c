#include "types.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/trainer_classes.h"
#include "demo/hall_of_fame/hall_of_fame_demo.h"
#include "demo/hall_of_fame/hall_of_fame_main.h"
#include "demo/hall_of_fame/hall_of_fame_obj.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_double_3d_display.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "pml/pml_pokemon_graphic.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_playtime.h"
#include "system/player/player_my_status.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/hall_of_fame_demo.h"

// The Hall of Fame entry demo's actors, their resources and the texts drawn on sprites (overlay 265). The file's name
// is a guess, after the Hall of Fame PC's hall_of_fame_pc_obj.c

// An actor: its setup, its resources (HALL_OF_FAME_DEMO_CHR_*, HALL_OF_FAME_DEMO_PAL_* and HALL_OF_FAME_DEMO_CEL_*) and
// its surface
typedef struct {
    CellActorSetup setup;
    u32 chr;
    u32 pal;
    u32 cel;
    u16 unk14;
    u16 surface;
} HallOfFameDemoObjSetup;

#define RESOURCE_NONE 0xffffffff

// The texts' color
#define FONT_COLOR PRINT_COLOR(15, 2, 0)

static void HallOfFameDemoObj_Animate(HallOfFameDemoWork *wk);
static void HallOfFameDemoObj_InitResources(HallOfFameDemoWork *wk);
static void HallOfFameDemoObj_FreeChars(HallOfFameDemoWork *wk, u32 id);
static void HallOfFameDemoObj_FreePalette(HallOfFameDemoWork *wk, u32 id);
static void HallOfFameDemoObj_FreeCellAnims(HallOfFameDemoWork *wk, u32 id);
static void HallOfFameDemoObj_FreeResources(HallOfFameDemoWork *wk);
static CellActor *HallOfFameDemoObj_Add(HallOfFameDemoWork *wk, const HallOfFameDemoObjSetup *setup);
static void HallOfFameDemoObj_Delete(HallOfFameDemoWork *wk, u32 id);
static void HallOfFameDemoObj_DeleteAll(HallOfFameDemoWork *wk);
static void HallOfFameDemoObj_DeleteFontOam(HallOfFameDemoWork *wk, u32 id);
static void HallOfFameDemoObj_DeleteFontOamAll(HallOfFameDemoWork *wk);
static void HallOfFameDemoObj_PrintFontOam(HallOfFameDemoWork *wk, u32 id, Font *font, StrBuf *str, int x, int y);
static void HallOfFameDemoObj_InitFontOam1st(HallOfFameDemoWork *wk);
static void HallOfFameDemoObj_InitFontOam2nd(HallOfFameDemoWork *wk);
static void HallOfFameDemoObj_LoadResources(HallOfFameDemoWork *wk);

// The palette file of each type, for the plates
static const u32 sHallOfFameDemoTypePalettes[] = {
    3, 9, 11, 16, 14, 18, 5, 12, 19, 10, 20, 13, 8, 17, 15, 7, 6,
};

// The actors. The order they are declared in gives the order the game has them in
static const HallOfFameDemoObjSetup sHallOfFameDemoObjPokemonFront = {
    { -48, 144, 0, 10, 0 },
    HALL_OF_FAME_DEMO_CHARACTER_POKEMON_FRONT,
    HALL_OF_FAME_DEMO_PALETTE_POKEMON_FRONT,
    HALL_OF_FAME_DEMO_CEL_POKEMON_FRONT,
    0,
    CELL_ACTOR_SURFACE_MAIN,
};
static const HallOfFameDemoObjSetup sHallOfFameDemoObjPokemonBack = {
    { 304, 144, 0, 10, 0 },
    HALL_OF_FAME_DEMO_CHARACTER_POKEMON_BACK,
    HALL_OF_FAME_DEMO_PALETTE_POKEMON_BACK,
    HALL_OF_FAME_DEMO_CEL_POKEMON_BACK,
    0,
    CELL_ACTOR_SURFACE_MAIN,
};
static const HallOfFameDemoObjSetup sHallOfFameDemoObjTrainerSub = {
    { 88, -48, 0, 10, 1 },
    HALL_OF_FAME_DEMO_CHARACTER_TRAINER_SUB,
    HALL_OF_FAME_DEMO_PALETTE_TRAINER_SUB,
    HALL_OF_FAME_DEMO_CEL_TRAINER_SUB,
    0,
    CELL_ACTOR_SURFACE_SUB,
};
static const HallOfFameDemoObjSetup sHallOfFameDemoObjTrainerMain = {
    { 88, -304, 0, 10, 1 },
    HALL_OF_FAME_DEMO_CHARACTER_TRAINER_MAIN,
    HALL_OF_FAME_DEMO_PALETTE_TRAINER_MAIN,
    HALL_OF_FAME_DEMO_CEL_TRAINER_MAIN,
    0,
    CELL_ACTOR_SURFACE_MAIN,
};
static const HallOfFameDemoObjSetup sHallOfFameDemoObjConfettiSub = {
    { 0, 0, 4, 8, 0 },
    HALL_OF_FAME_DEMO_CHARACTER_OBJ_SUB,
    HALL_OF_FAME_DEMO_PALETTE_OBJ_SUB,
    HALL_OF_FAME_DEMO_CEL_OBJ_SUB,
    0,
    CELL_ACTOR_SURFACE_SUB,
};
static const HallOfFameDemoObjSetup sHallOfFameDemoObjConfettiMain = {
    { 0, 0, 4, 8, 0 },
    HALL_OF_FAME_DEMO_CHARACTER_OBJ,
    HALL_OF_FAME_DEMO_PALETTE_OBJ,
    HALL_OF_FAME_DEMO_CEL_OBJ,
    0,
    CELL_ACTOR_SURFACE_MAIN,
};
static const HallOfFameDemoObjSetup sHallOfFameDemoObjPlateUpper = {
    { 128, 24, 2, 10, 0 },
    HALL_OF_FAME_DEMO_CHARACTER_OBJ,
    HALL_OF_FAME_DEMO_PALETTE_OBJ,
    HALL_OF_FAME_DEMO_CEL_OBJ,
    0,
    CELL_ACTOR_SURFACE_MAIN,
};
static const HallOfFameDemoObjSetup sHallOfFameDemoObjPlateLower = {
    { 128, 168, 2, 10, 0 },
    HALL_OF_FAME_DEMO_CHARACTER_OBJ,
    HALL_OF_FAME_DEMO_PALETTE_OBJ,
    HALL_OF_FAME_DEMO_CEL_OBJ,
    0,
    CELL_ACTOR_SURFACE_MAIN,
};
static const HallOfFameDemoObjSetup sHallOfFameDemoObjPlateName = {
    { 264, 168, 1, 10, 0 },
    HALL_OF_FAME_DEMO_CHARACTER_OBJ,
    HALL_OF_FAME_DEMO_PALETTE_OBJ,
    HALL_OF_FAME_DEMO_CEL_OBJ,
    0,
    CELL_ACTOR_SURFACE_MAIN,
};
static const HallOfFameDemoObjSetup sHallOfFameDemoObjPlateTitle = {
    { -8, 24, 0, 10, 0 },
    HALL_OF_FAME_DEMO_CHARACTER_OBJ,
    HALL_OF_FAME_DEMO_PALETTE_OBJ,
    HALL_OF_FAME_DEMO_CEL_OBJ,
    0,
    CELL_ACTOR_SURFACE_MAIN,
};
static const HallOfFameDemoObjSetup sHallOfFameDemoObjFlash = {
    { 48, 144, 6, 8, 0 },
    HALL_OF_FAME_DEMO_CHARACTER_OBJ,
    HALL_OF_FAME_DEMO_PALETTE_OBJ,
    HALL_OF_FAME_DEMO_CEL_OBJ,
    0,
    CELL_ACTOR_SURFACE_MAIN,
};

// Sets up the actors, on the main screen alone for the first scene
void HallOfFameDemoObj_Init(HallOfFameDemoWork *wk, u32 scene) {
    if (scene == 0) {
        CellActorSystemSetup setup = { 0, 0, 0, 512, 4, 124, 0, 0, 0, 222, 7, 222, 0, 16, 0 };

        CellActorSystem_Create(&setup, HallOfFameDemoMain_GetVramConfig(scene), HEAPID_HALL_OF_FAME_DEMO);
    } else {
        CellActorSystemSetup setup = { 0, 0, 0, 512, 4, 124, 4, 124, 0, 222, 7, 222, 0, 16, 16 };

        CellActorSystem_Create(&setup, HallOfFameDemoMain_GetVramConfig(scene), HEAPID_HALL_OF_FAME_DEMO);
    }
    wk->cellUnit = CellActorUnit_Create(HALL_OF_FAME_DEMO_OBJ_COUNT + 216, 0, HEAPID_HALL_OF_FAME_DEMO);
    wk->bmpOam = BmpOam_Init(HEAPID_HALL_OF_FAME_DEMO, wk->cellUnit);
    HallOfFameDemoObj_InitResources(wk);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

void HallOfFameDemoObj_Exit(HallOfFameDemoWork *wk) {
    BmpOam_Exit(wk->bmpOam);
    CellActorUnit_Delete(wk->cellUnit);
    CellActorSystem_Delete();
}

static void HallOfFameDemoObj_Animate(HallOfFameDemoWork *wk) {
    u32 i;

    for (i = 0; i < HALL_OF_FAME_DEMO_OBJ_COUNT; i++) {
        if (wk->cellActor[i] != NULL) {
            if (CellActor_IsAutoAnim(wk->cellActor[i]) != TRUE) {
                CellActor_SetAnimSpeed(wk->cellActor[i], FX32_ONE);
            }
        }
    }
    CellActorSystem_Draw();
}

void HallOfFameDemoObj_SetPosition(HallOfFameDemoWork *wk, u32 id, s16 x, s16 y) {
    CellActorPosition pos;

    pos.x = x;
    pos.y = y;
    CellActor_SetSurfacePosition(wk->cellActor[id], &pos, CELL_ACTOR_SURFACE_MAIN);
}

void HallOfFameDemoObj_GetPosition(HallOfFameDemoWork *wk, u32 id, s16 *x, s16 *y) {
    CellActorPosition pos;

    CellActor_GetSurfacePosition(wk->cellActor[id], &pos, CELL_ACTOR_SURFACE_MAIN);
    *x = pos.x;
    *y = pos.y;
}

void HallOfFameDemoObj_Move(HallOfFameDemoWork *wk, u32 id, s16 x, s16 y) {
    s16 posX, posY;

    HallOfFameDemoObj_GetPosition(wk, id, &posX, &posY);
    posX += x;
    posY += y;
    HallOfFameDemoObj_SetPosition(wk, id, posX, posY);
}

void HallOfFameDemoObj_SetVisible(HallOfFameDemoWork *wk, u32 id, BOOL visible) {
    if (wk->cellActor[id] != NULL) {
        CellActor_SetVisible(wk->cellActor[id], visible);
    }
}

void HallOfFameDemoObj_SetAnim(HallOfFameDemoWork *wk, u32 id, u32 sequence) {
    CellActor_SetAnimTime(wk->cellActor[id], 0);
    CellActor_SetSequence(wk->cellActor[id], sequence);
    CellActor_SetAutoAnim(wk->cellActor[id], TRUE);
}

BOOL HallOfFameDemoObj_IsAnimating(HallOfFameDemoWork *wk, u32 id) {
    return CellActor_IsAnimActive(wk->cellActor[id]);
}

static void HallOfFameDemoObj_InitResources(HallOfFameDemoWork *wk) {
    u32 i;

    for (i = 0; i < HALL_OF_FAME_DEMO_CHARACTER_COUNT; i++) {
        wk->characterResource[i] = RESOURCE_NONE;
    }
    for (i = 0; i < HALL_OF_FAME_DEMO_PALETTE_COUNT; i++) {
        wk->palRes[i] = RESOURCE_NONE;
    }
    for (i = 0; i < HALL_OF_FAME_DEMO_CEL_COUNT; i++) {
        wk->celResource[i] = RESOURCE_NONE;
    }
}

static void HallOfFameDemoObj_FreeChars(HallOfFameDemoWork *wk, u32 id) {
    if (wk->characterResource[id] != RESOURCE_NONE) {
        CellActorSystem_FreeChars(wk->characterResource[id]);
        wk->characterResource[id] = RESOURCE_NONE;
    }
}

static void HallOfFameDemoObj_FreePalette(HallOfFameDemoWork *wk, u32 id) {
    if (wk->palRes[id] != RESOURCE_NONE) {
        CellActorSystem_FreePltt(wk->palRes[id]);
        wk->palRes[id] = RESOURCE_NONE;
    }
}

static void HallOfFameDemoObj_FreeCellAnims(HallOfFameDemoWork *wk, u32 id) {
    if (wk->celResource[id] != RESOURCE_NONE) {
        CellActorSystem_FreeCellAnims(wk->celResource[id]);
        wk->celResource[id] = RESOURCE_NONE;
    }
}

static void HallOfFameDemoObj_FreeResources(HallOfFameDemoWork *wk) {
    u32 i;

    for (i = 0; i < HALL_OF_FAME_DEMO_CHARACTER_COUNT; i++) {
        HallOfFameDemoObj_FreeChars(wk, i);
    }
    for (i = 0; i < HALL_OF_FAME_DEMO_PALETTE_COUNT; i++) {
        HallOfFameDemoObj_FreePalette(wk, i);
    }
    for (i = 0; i < HALL_OF_FAME_DEMO_CEL_COUNT; i++) {
        HallOfFameDemoObj_FreeCellAnims(wk, i);
    }
}

static CellActor *HallOfFameDemoObj_Add(HallOfFameDemoWork *wk, const HallOfFameDemoObjSetup *setup) {
    return CellActor_Create(wk->cellUnit, wk->characterResource[setup->chr], wk->palRes[setup->pal],
                            wk->celResource[setup->cel], &setup->setup, setup->surface, HEAPID_HALL_OF_FAME_DEMO);
}

static void HallOfFameDemoObj_Delete(HallOfFameDemoWork *wk, u32 id) {
    if (wk->cellActor[id] != NULL) {
        CellActor_Delete(wk->cellActor[id]);
        wk->cellActor[id] = NULL;
    }
}

static void HallOfFameDemoObj_DeleteAll(HallOfFameDemoWork *wk) {
    u32 i;

    for (i = 0; i < HALL_OF_FAME_DEMO_OBJ_COUNT; i++) {
        HallOfFameDemoObj_Delete(wk, i);
    }
}

void HallOfFameDemoObj_AddPokemon(HallOfFameDemoWork *wk) {
    ArcTool *arc;
    BoxPkm *pkm;
    BOOL wasEncrypted;

    if (wk->cellActor[HALL_OF_FAME_DEMO_OBJ_POKEMON_FRONT] != NULL) {
        HallOfFameDemoObj_Delete(wk, HALL_OF_FAME_DEMO_OBJ_POKEMON_FRONT);
        HallOfFameDemoObj_FreeChars(wk, HALL_OF_FAME_DEMO_CHARACTER_POKEMON_FRONT);
        HallOfFameDemoObj_FreePalette(wk, HALL_OF_FAME_DEMO_PALETTE_POKEMON_FRONT);
        HallOfFameDemoObj_FreeCellAnims(wk, HALL_OF_FAME_DEMO_CEL_POKEMON_FRONT);
    }
    if (wk->cellActor[HALL_OF_FAME_DEMO_OBJ_POKEMON_BACK] != NULL) {
        HallOfFameDemoObj_Delete(wk, HALL_OF_FAME_DEMO_OBJ_POKEMON_BACK);
        HallOfFameDemoObj_FreeChars(wk, HALL_OF_FAME_DEMO_CHARACTER_POKEMON_BACK);
        HallOfFameDemoObj_FreePalette(wk, HALL_OF_FAME_DEMO_PALETTE_POKEMON_BACK);
        HallOfFameDemoObj_FreeCellAnims(wk, HALL_OF_FAME_DEMO_CEL_POKEMON_BACK);
    }
    arc = MakePokemonGraphicArcHandle(HEAPID_HALL_OF_FAME_DEMO);
    pkm = PokemonParty_GetBoxPkm(wk->mons[wk->monIndex]);
    wasEncrypted = PML_PkmDecrypt(pkm);
    wk->characterResource[HALL_OF_FAME_DEMO_CHARACTER_POKEMON_FRONT] = PokemonGraphic_LoadCellActorCharsByBoxData(
        arc, pkm, POKEMON_GRAPHIC_DIRECTION_FRONT, CELL_ACTOR_VRAM_MAIN, HEAPID_HALL_OF_FAME_DEMO);
    wk->palRes[HALL_OF_FAME_DEMO_PALETTE_POKEMON_FRONT] = PokemonGraphic_LoadCellActorPaletteByBoxData(
        arc, pkm, POKEMON_GRAPHIC_DIRECTION_FRONT, CELL_ACTOR_VRAM_MAIN, 0x60, HEAPID_HALL_OF_FAME_DEMO);
    wk->celResource[HALL_OF_FAME_DEMO_CEL_POKEMON_FRONT] = PokemonGraphic_LoadCellActorCellAnimsByBoxData(
        pkm, POKEMON_GRAPHIC_DIRECTION_FRONT, 2, CELL_ACTOR_VRAM_MAIN, HEAPID_HALL_OF_FAME_DEMO);
    wk->characterResource[HALL_OF_FAME_DEMO_CHARACTER_POKEMON_BACK] = PokemonGraphic_LoadCellActorCharsByBoxData(
        arc, pkm, POKEMON_GRAPHIC_DIRECTION_BACK, CELL_ACTOR_VRAM_MAIN, HEAPID_HALL_OF_FAME_DEMO);
    wk->palRes[HALL_OF_FAME_DEMO_PALETTE_POKEMON_BACK] = PokemonGraphic_LoadCellActorPaletteByBoxData(
        arc, pkm, POKEMON_GRAPHIC_DIRECTION_BACK, CELL_ACTOR_VRAM_MAIN, 0x80, HEAPID_HALL_OF_FAME_DEMO);
    wk->celResource[HALL_OF_FAME_DEMO_CEL_POKEMON_BACK] = PokemonGraphic_LoadCellActorCellAnimsByBoxData(
        pkm, POKEMON_GRAPHIC_DIRECTION_BACK, 2, CELL_ACTOR_VRAM_MAIN, HEAPID_HALL_OF_FAME_DEMO);
    PML_PkmReEncrypt(pkm, wasEncrypted);
    GFL_ArcToolFree(arc);
    wk->cellActor[HALL_OF_FAME_DEMO_OBJ_POKEMON_FRONT] = HallOfFameDemoObj_Add(wk, &sHallOfFameDemoObjPokemonFront);
    wk->cellActor[HALL_OF_FAME_DEMO_OBJ_POKEMON_BACK] = HallOfFameDemoObj_Add(wk, &sHallOfFameDemoObjPokemonBack);
}

void HallOfFameDemoObj_LoadTypePalette(HallOfFameDemoWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_HALL_OF_FAME_DEMO, HEAPID_TAIL(HEAPID_HALL_OF_FAME_DEMO));
    NNSG2dPaletteData *palette;
    void *file = GFL_G2DIOReadNCLRArc(arc, sHallOfFameDemoTypePalettes[wk->type], &palette, HEAPID_HALL_OF_FAME_DEMO);

    CellActorSystem_ReplacePlttData(wk->palRes[HALL_OF_FAME_DEMO_PALETTE_OBJ], palette, 1);
    GFL_HeapFree(file);
    GFL_ArcToolFree(arc);
}

static void HallOfFameDemoObj_DeleteFontOam(HallOfFameDemoWork *wk, u32 id) {
    if (wk->fontOam[id].oam != NULL) {
        BmpOam_ActorDel(wk->fontOam[id].oam);
        GFL_BitmapFree(wk->fontOam[id].bmp);
        wk->fontOam[id].oam = NULL;
    }
}

static void HallOfFameDemoObj_DeleteFontOamAll(HallOfFameDemoWork *wk) {
    u32 i;

    for (i = 0; i < HALL_OF_FAME_DEMO_FOAM_COUNT; i++) {
        HallOfFameDemoObj_DeleteFontOam(wk, i);
    }
}

static void HallOfFameDemoObj_PrintFontOam(HallOfFameDemoWork *wk, u32 id, Font *font, StrBuf *str, int x, int y) {
    GFL_TextRendererDrawToBitmapEx(wk->fontOam[id].bmp, x, y, str, font, FONT_COLOR);
    BmpOam_ActorBmpTrans(wk->fontOam[id].oam);
}

// The first scene's texts: the title on its plate, and the Pokémon's, which HallOfFameDemoObj_PrintPokemonInfo draws
static void HallOfFameDemoObj_InitFontOam1st(HallOfFameDemoWork *wk) {
    BmpOamActorSetup setup;
    HallOfFameDemoFontOam *fontOam;
    StrBuf *str;

    setup.palette = wk->palRes[HALL_OF_FAME_DEMO_PALETTE_FONT];
    setup.paletteOffset = 0;
    setup.priority = 4;
    setup.bgPriority = 0;
    setup.surface = 0xffff;
    setup.vramType = CELL_ACTOR_VRAM_MAIN;

    fontOam = &wk->fontOam[HALL_OF_FAME_DEMO_FOAM_TITLE];
    fontOam->bmp = GFL_BitmapCreate(22, 2, BGSYS_TILE_SIZE_16, HEAPID_HALL_OF_FAME_DEMO);
    setup.bitmap = fontOam->bmp;
    setup.x = -184;
    setup.y = 16;
    wk->fontOam[HALL_OF_FAME_DEMO_FOAM_TITLE].oam = BmpOam_ActorAdd(wk->bmpOam, &setup);
    GFL_BitmapFill(wk->fontOam[HALL_OF_FAME_DEMO_FOAM_TITLE].bmp, 0);
    str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFameDemo_Text_HallFame);
    HallOfFameDemoObj_PrintFontOam(wk, HALL_OF_FAME_DEMO_FOAM_TITLE, wk->font, str, 12, 0);
    GFL_StringBufFree(str);

    fontOam = &wk->fontOam[HALL_OF_FAME_DEMO_FOAM_NAME];
    fontOam->bmp = GFL_BitmapCreate(22, 2, BGSYS_TILE_SIZE_16, HEAPID_HALL_OF_FAME_DEMO);
    setup.bitmap = fontOam->bmp;
    setup.x = 264;
    setup.y = 160;
    wk->fontOam[HALL_OF_FAME_DEMO_FOAM_NAME].oam = BmpOam_ActorAdd(wk->bmpOam, &setup);
}

// Draws the name and level of the Pokémon being shown
void HallOfFameDemoObj_PrintPokemonInfo(HallOfFameDemoWork *wk) {
    BoxPkm *pkm = PokemonParty_GetBoxPkm(wk->mons[wk->monIndex]);
    BOOL wasEncrypted = PML_PkmDecrypt(pkm);
    StrBuf *str;
    u32 width;

    GFL_BitmapFill(wk->fontOam[HALL_OF_FAME_DEMO_FOAM_NAME].bmp, 0);

    str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFameDemo_Text_Empty);
    loadBoxPokemonNameToStringBuffer(wk->wordSet, 0, pkm);
    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->stringBuffer, str);
    HallOfFameDemoObj_PrintFontOam(wk, HALL_OF_FAME_DEMO_FOAM_NAME, wk->font, wk->stringBuffer, 8, 0);
    GFL_StringBufFree(str);

    str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFameDemo_Text_Lv);
    width = GFL_FontGetBlockWidth(str, wk->font, 0);
    HallOfFameDemoObj_PrintFontOam(wk, HALL_OF_FAME_DEMO_FOAM_NAME, wk->font, str, 112, 0);
    GFL_StringBufFree(str);

    str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFameDemo_Text_Empty_2);
    WordSetNumber(wk->wordSet, 0, PML_PkmGetParam(pkm, PKM_PARAM_LEVEL, NULL), 3, 0, TRUE);
    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->stringBuffer, str);
    HallOfFameDemoObj_PrintFontOam(wk, HALL_OF_FAME_DEMO_FOAM_NAME, wk->font, wk->stringBuffer, 112 + width, 0);
    GFL_StringBufFree(str);

    PML_PkmReEncrypt(pkm, wasEncrypted);
}

// The second scene's texts, hidden: the congratulations, and the trainer's name, ID and play time
static void HallOfFameDemoObj_InitFontOam2nd(HallOfFameDemoWork *wk) {
    BmpOamActorSetup setup;
    HallOfFameDemoFontOam *fontOam;
    StrBuf *str;
    u32 width;

    setup.palette = wk->palRes[HALL_OF_FAME_DEMO_PALETTE_FONT];
    setup.paletteOffset = 0;
    setup.priority = 4;
    setup.bgPriority = 0;
    setup.surface = 0xffff;
    setup.vramType = CELL_ACTOR_VRAM_MAIN;

    fontOam = &wk->fontOam[HALL_OF_FAME_DEMO_FOAM_TITLE_2ND];
    fontOam->bmp = GFL_BitmapCreate(32, 2, BGSYS_TILE_SIZE_16, HEAPID_HALL_OF_FAME_DEMO);
    setup.bitmap = fontOam->bmp;
    setup.x = 0;
    setup.y = 16;
    wk->fontOam[HALL_OF_FAME_DEMO_FOAM_TITLE_2ND].oam = BmpOam_ActorAdd(wk->bmpOam, &setup);
    BmpOam_ActorSetDrawEnable(wk->fontOam[HALL_OF_FAME_DEMO_FOAM_TITLE_2ND].oam, FALSE);
    GFL_BitmapFill(wk->fontOam[HALL_OF_FAME_DEMO_FOAM_TITLE_2ND].bmp, 0);

    str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFameDemo_Text_LeagueChampionCongratulations);
    width = GFL_FontGetBlockWidth(str, wk->font, 0);
    HallOfFameDemoObj_PrintFontOam(wk, HALL_OF_FAME_DEMO_FOAM_TITLE_2ND, wk->font, str, (256 - width) / 2, 0);
    GFL_StringBufFree(str);

    fontOam = &wk->fontOam[HALL_OF_FAME_DEMO_FOAM_PLAYER];
    fontOam->bmp = GFL_BitmapCreate(32, 2, BGSYS_TILE_SIZE_16, HEAPID_HALL_OF_FAME_DEMO);
    setup.bitmap = fontOam->bmp;
    setup.x = 0;
    setup.y = 160;
    wk->fontOam[HALL_OF_FAME_DEMO_FOAM_PLAYER].oam = BmpOam_ActorAdd(wk->bmpOam, &setup);
    BmpOam_ActorSetDrawEnable(wk->fontOam[HALL_OF_FAME_DEMO_FOAM_PLAYER].oam, FALSE);
    GFL_BitmapFill(wk->fontOam[HALL_OF_FAME_DEMO_FOAM_PLAYER].bmp, 0);

    str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFameDemo_Text_Empty_3);
    copyVarForText(wk->wordSet, 0, wk->param->playerInfo);
    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->stringBuffer, str);
    HallOfFameDemoObj_PrintFontOam(wk, HALL_OF_FAME_DEMO_FOAM_PLAYER, wk->font, wk->stringBuffer, 8, 0);
    GFL_StringBufFree(str);

    str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFameDemo_Text_IdNo);
    WordSetNumber(wk->wordSet, 0, getTrainerID(wk->param->playerInfo), 5, 2, TRUE);
    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->stringBuffer, str);
    HallOfFameDemoObj_PrintFontOam(wk, HALL_OF_FAME_DEMO_FOAM_PLAYER, wk->font, wk->stringBuffer, 92, 0);
    GFL_StringBufFree(str);

    str = GFL_MessageDataLoadStringBufferNew(wk->msgData, HallOfFameDemo_Text_Empty_4);
    WordSetNumber(wk->wordSet, 0, PlayTime_GetHours(wk->param->playTime), 3, 0, TRUE);
    WordSetNumber(wk->wordSet, 1, PlayTime_GetMinutes(wk->param->playTime), 2, 2, TRUE);
    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->stringBuffer, str);
    HallOfFameDemoObj_PrintFontOam(wk, HALL_OF_FAME_DEMO_FOAM_PLAYER, wk->font, wk->stringBuffer, 200, 0);
    GFL_StringBufFree(str);
}

void HallOfFameDemoObj_MoveFontOam(HallOfFameDemoWork *wk) {
    s16 x, y;

    HallOfFameDemoObj_GetPosition(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_TITLE, &x, &y);
    BmpOam_ActorSetPosition(wk->fontOam[HALL_OF_FAME_DEMO_FOAM_TITLE].oam, x - 176, y - 8);
    HallOfFameDemoObj_GetPosition(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_NAME, &x, &y);
    BmpOam_ActorSetPosition(wk->fontOam[HALL_OF_FAME_DEMO_FOAM_NAME].oam, x, y - 8);
}

void HallOfFameDemoObj_SetFontOamVisible(HallOfFameDemoWork *wk, u32 id, BOOL visible) {
    BmpOam_ActorSetDrawEnable(wk->fontOam[id].oam, visible);
}

// Loads the main screen's actors' graphics and the font's palette
static void HallOfFameDemoObj_LoadResources(HallOfFameDemoWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_HALL_OF_FAME_DEMO, HEAPID_TAIL(HEAPID_HALL_OF_FAME_DEMO));

    wk->characterResource[HALL_OF_FAME_DEMO_CHARACTER_OBJ] = CellActorSystem_LoadChars(
        arc, NARC_HALL_OF_FAME_DEMO_OBJ_1ST_NCGR, FALSE, CELL_ACTOR_VRAM_MAIN, HEAPID_HALL_OF_FAME_DEMO);
    wk->palRes[HALL_OF_FAME_DEMO_PALETTE_OBJ] = CellActorSystem_LoadPltt(
        arc, NARC_HALL_OF_FAME_DEMO_OBJ_NCLR, CELL_ACTOR_VRAM_MAIN, 0, HEAPID_HALL_OF_FAME_DEMO);
    wk->celResource[HALL_OF_FAME_DEMO_CEL_OBJ] = CellActorSystem_LoadCellAnims(
        arc, NARC_HALL_OF_FAME_DEMO_OBJ_1ST_NCER, NARC_HALL_OF_FAME_DEMO_OBJ_1ST_NANR, HEAPID_HALL_OF_FAME_DEMO);
    GFL_ArcToolFree(arc);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, HEAPID_TAIL(HEAPID_HALL_OF_FAME_DEMO));
    wk->palRes[HALL_OF_FAME_DEMO_PALETTE_FONT] =
        CellActorSystem_LoadPlttEx(arc, 5, CELL_ACTOR_VRAM_MAIN, 0xa0, HEAPID_HALL_OF_FAME_DEMO);
    GFL_ArcToolFree(arc);
}

void HallOfFameDemoObj_Init1st(HallOfFameDemoWork *wk) {
    HallOfFameDemoObj_LoadResources(wk);
    HallOfFameDemoObj_LoadTypePalette(wk);
    wk->cellActor[HALL_OF_FAME_DEMO_OBJ_PLATE_TITLE] = HallOfFameDemoObj_Add(wk, &sHallOfFameDemoObjPlateTitle);
    wk->cellActor[HALL_OF_FAME_DEMO_OBJ_PLATE_NAME] = HallOfFameDemoObj_Add(wk, &sHallOfFameDemoObjPlateName);
    wk->cellActor[HALL_OF_FAME_DEMO_OBJ_FLASH] = HallOfFameDemoObj_Add(wk, &sHallOfFameDemoObjFlash);
    HallOfFameDemoObj_SetVisible(wk, HALL_OF_FAME_DEMO_OBJ_FLASH, FALSE);
    HallOfFameDemoObj_InitFontOam1st(wk);
}

void HallOfFameDemoObj_Exit1st(HallOfFameDemoWork *wk) {
    HallOfFameDemoObj_DeleteFontOamAll(wk);
    HallOfFameDemoObj_DeleteAll(wk);
    HallOfFameDemoObj_FreeResources(wk);
}

// Shows the actors on the frames that draw the main screen
void HallOfFameDemoObj_Main1st(HallOfFameDemoWork *wk) {
    if (GFL_G3DDual3DGetRenderDisplay() == TRUE) {
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, FALSE);
    } else {
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    }
    HallOfFameDemoObj_Animate(wk);
}

// The second scene's actors, on a renderer of their own whose sub screen is 512 below the main one
void HallOfFameDemoObj_Init2nd(HallOfFameDemoWork *wk) {
    ArcTool *arc;
    u32 trainerClass;

    HallOfFameDemoObj_LoadResources(wk);
    {
        CellActorSurfaceSetup surfaces[] = {
            { 0, 0, 256, 192, CELL_ACTOR_VRAM_MAIN, TRUE },
            { 0, 512, 256, 192, CELL_ACTOR_VRAM_SUB, TRUE },
        };

        wk->renderer = CellActorRenderer_Create(surfaces, NELEMS(surfaces), HEAPID_HALL_OF_FAME_DEMO);
    }
    CellActorRenderer_SetCulling(wk->renderer, TRUE);
    CellActorUnit_SetRenderer(wk->cellUnit, wk->renderer);
    wk->cellActor[HALL_OF_FAME_DEMO_OBJ_PLATE_UPPER] = HallOfFameDemoObj_Add(wk, &sHallOfFameDemoObjPlateUpper);
    wk->cellActor[HALL_OF_FAME_DEMO_OBJ_PLATE_LOWER] = HallOfFameDemoObj_Add(wk, &sHallOfFameDemoObjPlateLower);
    HallOfFameDemoObj_SetVisible(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_UPPER, FALSE);
    HallOfFameDemoObj_SetVisible(wk, HALL_OF_FAME_DEMO_OBJ_PLATE_LOWER, FALSE);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_HALL_OF_FAME_DEMO, HEAPID_TAIL(HEAPID_HALL_OF_FAME_DEMO));
    wk->characterResource[HALL_OF_FAME_DEMO_CHARACTER_OBJ_SUB] = CellActorSystem_LoadChars(
        arc, NARC_HALL_OF_FAME_DEMO_OBJ_2ND_NCGR, FALSE, CELL_ACTOR_VRAM_SUB, HEAPID_HALL_OF_FAME_DEMO);
    wk->palRes[HALL_OF_FAME_DEMO_PALETTE_OBJ_SUB] = CellActorSystem_LoadPltt(
        arc, NARC_HALL_OF_FAME_DEMO_OBJ_NCLR, CELL_ACTOR_VRAM_SUB, 0, HEAPID_HALL_OF_FAME_DEMO);
    wk->celResource[HALL_OF_FAME_DEMO_CEL_OBJ_SUB] = CellActorSystem_LoadCellAnims(
        arc, NARC_HALL_OF_FAME_DEMO_OBJ_2ND_NCER, NARC_HALL_OF_FAME_DEMO_OBJ_2ND_NANR, HEAPID_HALL_OF_FAME_DEMO);
    GFL_ArcToolFree(arc);

    trainerClass = TRAINER_CLASS_PKMN_TRAINER_ROSA;
    if (getTrainerGender(wk->param->playerInfo) == GENDER_MALE) {
        trainerClass = TRAINER_CLASS_PKMN_TRAINER_NATE;
    }
    arc = MakeTrainerGraphicArcHandle(HEAPID_TAIL(HEAPID_HALL_OF_FAME_DEMO));
    wk->characterResource[HALL_OF_FAME_DEMO_CHARACTER_TRAINER_MAIN] =
        TrainerGraphic_LoadCellActorChars(arc, trainerClass, CELL_ACTOR_VRAM_MAIN, HEAPID_HALL_OF_FAME_DEMO);
    wk->palRes[HALL_OF_FAME_DEMO_PALETTE_TRAINER_MAIN] =
        TrainerGraphic_LoadCellActorPalette(arc, trainerClass, CELL_ACTOR_VRAM_MAIN, 0xc0, HEAPID_HALL_OF_FAME_DEMO);
    wk->celResource[HALL_OF_FAME_DEMO_CEL_TRAINER_MAIN] =
        TrainerGraphic_LoadCellActorCellAnims(trainerClass, 2, CELL_ACTOR_VRAM_MAIN, HEAPID_HALL_OF_FAME_DEMO);
    wk->characterResource[HALL_OF_FAME_DEMO_CHARACTER_TRAINER_SUB] =
        TrainerGraphic_LoadCellActorChars(arc, trainerClass, CELL_ACTOR_VRAM_SUB, HEAPID_HALL_OF_FAME_DEMO);
    wk->palRes[HALL_OF_FAME_DEMO_PALETTE_TRAINER_SUB] =
        TrainerGraphic_LoadCellActorPalette(arc, trainerClass, CELL_ACTOR_VRAM_SUB, 0x60, HEAPID_HALL_OF_FAME_DEMO);
    wk->celResource[HALL_OF_FAME_DEMO_CEL_TRAINER_SUB] =
        TrainerGraphic_LoadCellActorCellAnims(trainerClass, 0, CELL_ACTOR_VRAM_SUB, HEAPID_HALL_OF_FAME_DEMO);
    GFL_ArcToolFree(arc);
    wk->cellActor[HALL_OF_FAME_DEMO_OBJ_TRAINER_MAIN] = HallOfFameDemoObj_Add(wk, &sHallOfFameDemoObjTrainerMain);
    wk->cellActor[HALL_OF_FAME_DEMO_OBJ_TRAINER_SUB] = HallOfFameDemoObj_Add(wk, &sHallOfFameDemoObjTrainerSub);
    HallOfFameDemoObj_InitFontOam2nd(wk);
}

void HallOfFameDemoObj_Exit2nd(HallOfFameDemoWork *wk) {
    HallOfFameDemoObj_DeleteFontOamAll(wk);
    HallOfFameDemoObj_DeleteAll(wk);
    CellActorRenderer_Delete(wk->renderer);
    HallOfFameDemoObj_FreeResources(wk);
}

void HallOfFameDemoObj_Main2nd(HallOfFameDemoWork *wk) {
    HallOfFameDemoObj_Animate(wk);
}

void HallOfFameDemoObj_MainConfetti(HallOfFameDemoWork *wk) {
    s16 x, y;
    u16 i;
    u16 rand;

    for (i = HALL_OF_FAME_DEMO_OBJ_CONFETTI; i < HALL_OF_FAME_DEMO_OBJ_COUNT; i++) {
        if (wk->cellActor[i] != NULL) {
            if (HallOfFameDemoObj_IsAnimating(wk, i) != TRUE) {
                HallOfFameDemoObj_Delete(wk, i);
            }
        }
    }
    rand = GFL_RandomLC(4);
    if (rand < 2) {
        for (i = HALL_OF_FAME_DEMO_OBJ_CONFETTI; i < HALL_OF_FAME_DEMO_OBJ_COUNT; i++) {
            if (wk->cellActor[i] == NULL) {
                HallOfFameDemoObjSetup setup;

                x = GFL_RandomLC(256);
                y = GFL_RandomLC(216);
                if (y < 192) {
                    setup = sHallOfFameDemoObjConfettiMain;
                    setup.setup.x = x;
                    setup.setup.y = y;
                } else {
                    setup = sHallOfFameDemoObjConfettiSub;
                    setup.setup.x = x;
                    setup.setup.y = y - 24;
                }
                wk->cellActor[i] = HallOfFameDemoObj_Add(wk, &setup);
                HallOfFameDemoObj_SetAnim(wk, i, rand + 4);
                break;
            }
        }
    }
}
