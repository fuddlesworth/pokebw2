// The ROM names this file mus_shot_photo.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_billboard.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "musical/musical_event.h"
#include "musical/musical_item_draw.h"
#include "musical/musical_pokemon_draw.h"
#include "musical/musical_shot_photo.h"
#include "musical/musical_stage_bg.h"
#include "musical/musical_stage_light.h"
#include "musical/musical_stage_pokemon.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/save_data/save_data_save_control.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/musical_photo.h"

// Overlay 209's mus_shot_photo.c: the photo of a musical's finale on the main screen, the four Pokémon in the props
// they wore, under spotlights, with the date and the program's title

struct MusicalShotPhoto {
    HeapID heapId;
    MusicalShot *shot;
    MusicalPokemon *pokes[4];
    G3DCamera *camera;
    BillboardActorScene *billboardActor;
    MusicalPokemonDrawSystem *pokemonDraw;
    MusicalItemDrawSystem *itemDraw;
    StageBg *bg;
    StagePokemonSystem *staPokemon;
    StagePokemon *pokemonActs[4];
    StageLightSystem *lightSystem;
    StageLight *lights[4];
    BmpWindow *dateWindow;
    BmpWindow *titleWindow;
    Font *dateFont;
    Font *titleFont;
};

static void MusicalShotPhoto_InitGraphics(MusicalShotPhoto *photo);
static void MusicalShotPhoto_InitBG(const BGSetup *setup, u8 bg, u8 mode);
static void MusicalShotPhoto_ExitGraphics(MusicalShotPhoto *photo);
static void MusicalShotPhoto_InitPokes(MusicalShotPhoto *photo);
static fx32 MusicalShotPhoto_GetPokemonX(MusicalShotPhoto *photo, u8 pos, u16 species);
static void MusicalShotPhoto_InitText(MusicalShotPhoto *photo);
static void MusicalShotPhoto_Debug(MusicalShotPhoto *photo);

static const BGSetup MUSICAL_SHOT_PHOTO_BG2_SETUP = {
    0,
    0,
    0x2000,
    0,
    BGRES_512x512,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x5000),
    GX_BG_CHARBASE(0x08000),
    0x8000,
    GX_BG_EXTPLTT_01,
    1,
    GX_BG_AREAOVER_REPEAT,
    FALSE,
};

static const BGSetup MUSICAL_SHOT_PHOTO_BG3_SETUP = {
    0,
    0,
    0x1000,
    0,
    BGRES_512x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x7000),
    GX_BG_CHARBASE(0x10000),
    0x8000,
    GX_BG_EXTPLTT_23,
    2,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const VecFx32 MUSICAL_SHOT_PHOTO_CAMERA_TARGET = { FX32_CONST(8), 0, 0 };
static const VecFx32 MUSICAL_SHOT_PHOTO_CAMERA_POSITION = { FX32_CONST(8), 0, FX32_CONST(301) };
static const VecFx32 MUSICAL_SHOT_PHOTO_CAMERA_UP = { 0, FX32_ONE, 0 };
static const GXRgb MUSICAL_SHOT_PHOTO_EDGE_COLORS[8] = { 0 };

static const BGSetup MUSICAL_SHOT_PHOTO_BG1_SETUP = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x4800),
    GX_BG_CHARBASE(0x00000),
    0x5000,
    GX_BG_EXTPLTT_01,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

MusicalShotPhoto *MusicalShotPhoto_Create(MusicalShot *shot, HeapID heapId) {
    u8 i, j;
    MusicalShotPhoto *photo = GFL_HeapAllocate(heapId, sizeof(MusicalShotPhoto), TRUE, "mus_shot_photo.c", 133);

    photo->heapId = heapId;
    photo->shot = shot;
    for (i = 0; i < 4; i++) {
        photo->pokes[i] = MusicalSystem_InitPokemon(shot->pokes[i].species, shot->pokes[i].sex, shot->pokes[i].form,
                                                    shot->pokes[i].rare, shot->pokes[i].personality, heapId);
        for (j = 0; j < 8; j++) {
            u8 equip = shot->pokes[i].equips[j].pos;

            if (equip != MUSICAL_SAVED_EQUIP_NONE) {
                photo->pokes[i]->equips[equip].itemId = shot->pokes[i].equips[j].itemId;
                photo->pokes[i]->equips[equip].rotation = shot->pokes[i].equips[j].rotation;
                photo->pokes[i]->equips[equip].slot = j;
            }
        }
    }
    MusicalShotPhoto_InitGraphics(photo);
    MusicalShotPhoto_InitPokes(photo);
    MusicalShotPhoto_InitText(photo);
    photo->bg = StageBg_InitSystem(photo->heapId, NULL);
    StageBg_LoadBg(photo->bg, photo->shot->programId);
    StagePokemon_SetScrollOffset(photo->staPokemon, 0x80);
    StageBg_SetScrollOffset(photo->bg, 0x80);
    return photo;
}

void MusicalShotPhoto_Delete(MusicalShotPhoto *photo) {
    u8 i;

    StageLight_TermSystem(photo->lightSystem);
    StageBg_TermSystem(photo->bg);
    StagePokemon_TermSystem(photo->staPokemon);
    MusicalPokemonDraw_TermSystem(photo->pokemonDraw);
    MusicalItemDraw_TermSystem(photo->itemDraw);
    BmpWindow_Free(photo->titleWindow);
    BmpWindow_Free(photo->dateWindow);
    GFL_FontFree(photo->titleFont);
    GFL_FontFree(photo->dateFont);
    MusicalShotPhoto_ExitGraphics(photo);
    for (i = 0; i < 4; i++) {
        GFL_HeapFree(photo->pokes[i]);
    }
    GFL_HeapFree(photo);
}

void MusicalShotPhoto_Main(MusicalShotPhoto *photo) {
    StagePokemon_UpdateSystem(photo->staPokemon);
    MusicalPokemonDraw_UpdateSystem(photo->pokemonDraw);
    StageLight_UpdateSystem(photo->lightSystem);
    GFL_G3DSystemReset();
    GFL_G3DSystemMtxViewFlush();
    StageLight_DrawSystem(photo->lightSystem);
    StagePokemon_DrawSystem(photo->staPokemon);
    MusicalPokemonDraw_DrawSystem(photo->pokemonDraw);
    StagePokemon_UpdateSystem_Item(photo->staPokemon);
    StageBg_DrawSystem(photo->bg);
    BillboardActorScene_Draw(photo->billboardActor, photo->camera, NULL);
    MusicalShotPhoto_Debug(photo);
    GFL_G3DSystemRequestSwapBuffers();
}

static void MusicalShotPhoto_InitGraphics(MusicalShotPhoto *photo) {
    ArcTool *arc;

    GFL_G3DSystemCreate(FALSE, 2, FALSE, 4, 0, photo->heapId, NULL);
    GFL_BGSystemSet3DBGPriority(3);
    GFL_G3DSystemSetSwapBufferParams(0, 1);
    photo->camera =
        GFL_G3DCameraCreate(G3DCAM_PROJECTION_ORTHO, FX32_CONST(12), 0, 0, FX32_CONST(16), FX32_ONE, FX32_CONST(1000),
                            0, &MUSICAL_SHOT_PHOTO_CAMERA_POSITION, &MUSICAL_SHOT_PHOTO_CAMERA_UP,
                            &MUSICAL_SHOT_PHOTO_CAMERA_TARGET, photo->heapId);
    GFL_G3DCameraFlush(photo->camera);
    G3X_SetEdgeColorTable(MUSICAL_SHOT_PHOTO_EDGE_COLORS);
    G3X_EdgeMarking(FALSE);
    G3X_AntiAlias(TRUE);
    G3X_AlphaBlend(TRUE);
    GFL_G3DSystemSetSwapBufferParams(0, 0);
    {
        BillboardActorSceneSetup setup = { 128, 128, { FX32_ONE, FX32_ONE, FX32_ONE }, 0, 0, 0, 0, 63, 0 };
        VecFx32 scale = { FX32_CONST(4), FX32_CONST(4), FX32_ONE };

        photo->billboardActor = BillboardActorScene_Create(&setup, photo->heapId);
        BillboardActorScene_SetScale(photo->billboardActor, &scale);
    }
    MusicalShotPhoto_InitBG(&MUSICAL_SHOT_PHOTO_BG1_SETUP, 1, 0);
    MusicalShotPhoto_InitBG(&MUSICAL_SHOT_PHOTO_BG2_SETUP, 2, 0);
    MusicalShotPhoto_InitBG(&MUSICAL_SHOT_PHOTO_BG3_SETUP, 3, 0);
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_Y, 224);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_MUSICAL, photo->heapId);
    GFL_G2DIOLoadArcNCLR(arc, 3, 0, 0, 0, 0x20, photo->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 9, 2, 0, 0, FALSE, photo->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 15, 2, 0, 0, FALSE, photo->heapId);
    GFL_G2DIOLoadArcNCLR(arc, 2, 0, 0x20, 0x20, 0x20, photo->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 8, 3, 0, 0, FALSE, photo->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 14, 3, 0, 0, FALSE, photo->heapId);
    GFL_BGSystemLoadScript(2);
    GFL_BGSystemLoadScript(3);
    GFL_ArcToolFree(arc);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG3, GX_BLEND_PLANEMASK_BG0, 0, 10);
    GX_SetVisibleWnd(GX_WNDMASK_OW);
    G2_SetWndOBJInsidePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_OBJ, TRUE);
    G2_SetWndOutsidePlane(GX_PLANEMASK_ALL, TRUE);
}

static void MusicalShotPhoto_InitBG(const BGSetup *setup, u8 bg, u8 mode) {
    GFL_BGSystemCreateBG(bg, setup, mode);
    GFL_BGSystemSetBGEnabled(bg, TRUE);
    GFL_BGSystemClearBG(bg);
    GFL_BGSystemLoadScript(bg);
}

static void MusicalShotPhoto_ExitGraphics(MusicalShotPhoto *photo) {
    GFL_BGSystemReleaseBG(3);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(2);
    BillboardActorScene_Delete(photo->billboardActor);
    GFL_G3DCameraFree(photo->camera);
    GFL_G3DSystemFree();
    GFL_BGSystemReleaseBG(0);
}

static void MusicalShotPhoto_InitPokes(MusicalShotPhoto *photo) {
    VecFx32 pos = { FX32_CONST(64), FX32_CONST(155), FX32_CONST(170) };
    VecFx32 lightPosition = { FX32_CONST(64), FX32_CONST(128), FX32_CONST(200) };
    fx32 z = FX32_CONST(80);
    fx32 zs[4];
    u32 tops;
    u8 mask;
    u8 i;
    u8 bit;

    photo->pokemonDraw = MusicalPokemonDraw_InitSystem(photo->heapId);
    MusicalPokemonDraw_SetTexBase(photo->pokemonDraw, FX32_CONST(32));
    photo->itemDraw = MusicalItemDraw_InitSystem(photo->billboardActor, 36, photo->heapId);
    photo->staPokemon =
        StagePokemon_InitSystem(photo->heapId, NULL, photo->pokemonDraw, photo->itemDraw, photo->billboardActor);
    for (i = 0; i < 4; i++) {
        photo->pokemonActs[i] = NULL;
    }
    for (i = 0; i < 4; i++) {
        photo->pokemonActs[i] = StagePokemon_CreatePokemon(photo->staPokemon, photo->pokes[i]);
        StagePokemon_StopAnim(photo->staPokemon, photo->pokemonActs[i]);
        StagePokemon_SetShowItem(photo->staPokemon, photo->pokemonActs[i], TRUE);
    }

    // The Pokémon that got the most points stand in front
    tops = photo->shot->tops;
    bit = 1;
    for (i = 0; i < 4; i++) {
        if (!(tops & bit)) {
            zs[i] = z;
            z += FX32_CONST(30);
        }
        bit <<= 1;
    }
    mask = 1;
    for (i = 0; i < 4; i++) {
        if (tops & mask) {
            zs[i] = z;
            z += FX32_CONST(30);
        }
        mask <<= 1;
    }

    mask = 1;
    photo->lightSystem = StageLight_InitSystem(photo->heapId, NULL);
    for (i = 0; i < 4; i++) {
        lightPosition.x = MusicalShotPhoto_GetPokemonX(photo, i, photo->pokes[i]->species);
        if (mask & photo->shot->tops) {
            VecFx32 offset = { 0, FX32_CONST(-35), 0 };

            pos.x = MusicalShotPhoto_GetPokemonX(photo, i, photo->pokes[i]->species);
            pos.y = FX32_CONST(155);
            pos.z = zs[i];
            StagePokemon_SetPosition(photo->staPokemon, photo->pokemonActs[i], &pos);
            StagePokemon_SetPositionOffset(photo->staPokemon, photo->pokemonActs[i], &offset);
            lightPosition.y = FX32_CONST(88);
        } else {
            pos.x = MusicalShotPhoto_GetPokemonX(photo, i, photo->pokes[i]->species);
            pos.y = FX32_CONST(155);
            pos.z = zs[i];
            StagePokemon_SetPosition(photo->staPokemon, photo->pokemonActs[i], &pos);
            lightPosition.y = FX32_CONST(128);
        }
        photo->lights[i] = StageLight_AddLight(photo->lightSystem, 1);
        StageLight_SetPosition(photo->lightSystem, photo->lights[i], &lightPosition);
        mask <<= 1;
    }
}

static fx32 MusicalShotPhoto_GetPokemonX(MusicalShotPhoto *photo, u8 pos, u16 species) {
    fx32 xs[4] = { FX32_CONST(160), FX32_CONST(224), FX32_CONST(288), FX32_CONST(352) };

    return xs[pos];
}

static void MusicalShotPhoto_InitText(MusicalShotPhoto *photo) {
    StringBuf *str;
    WordSet *wordSet;
    MessageData *messageData;
    StringBuf *format;
    StringBuf *title;

    photo->dateWindow = BmpWindow_CreateDynamic(1, 24, 22, 8, 2, 10, TRUE);
    photo->titleWindow = BmpWindow_CreateDynamic(1, 1, 1, 30, 2, 10, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(photo->dateWindow), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(photo->titleWindow), 0);
    photo->dateFont = GFL_FontCreate(ARCID_FONT, 3, 0, FALSE, photo->heapId);
    photo->titleFont = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, photo->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x140, 0x20, photo->heapId);

    str = GFL_StringBufCreate(128, photo->heapId);
    wordSet = GFL_WordSetSystemCreateDefault(photo->heapId);
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MUSICAL_PHOTO, photo->heapId);
    format = GFL_MessageDataLoadStringBufferNew(messageData, MusicalPhoto_Text_Empty);
    WordSetNumber(wordSet, 0, photo->shot->year, 2, 2, TRUE);
    WordSetNumber(wordSet, 1, photo->shot->month, 2, 2, TRUE);
    WordSetNumber(wordSet, 2, photo->shot->day, 2, 2, TRUE);
    GFL_WordSetFormatStringBuffer(wordSet, str, format);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(photo->dateWindow), 0, 0, str, photo->dateFont,
                                   PRINT_COLOR(3, 11, 0));
    GFL_StringBufFree(str);
    GFL_StringBufFree(format);
    GFL_WordSetSystemFree(wordSet);
    GFL_MessageDataFree(messageData);

    title = GFL_StringBufCreate(0x25, photo->heapId);
    GFL_StringBufLoadString(title, photo->shot->title);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(photo->titleWindow), 0, 0, title, photo->titleFont,
                                   PRINT_COLOR(15, 2, 0));
    GFL_StringBufFree(title);
    BmpWindow_FlushChar(photo->dateWindow);
    BmpWindow_FlushMap(photo->dateWindow);
    BmpWindow_FlushChar(photo->titleWindow);
    BmpWindow_FlushMap(photo->titleWindow);
    GFL_BGSystemLoadScript(1);
}

// Nothing reads it; perhaps a step of the debug controls that MusicalShotPhoto_Debug lost in the release build
const fx32 MUSICAL_SHOT_PHOTO_UNUSED = 0x33333;

static void MusicalShotPhoto_Debug(MusicalShotPhoto *photo) {
}
