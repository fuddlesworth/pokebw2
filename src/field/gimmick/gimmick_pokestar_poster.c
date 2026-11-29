// The movie posters of Pokéstar Studios (Pokewood). The file's name is descriptive: the overlay has no name string.
// A model with four poster textures, which show the series of the last four movies filmed, as the save keeps them
#include "types.h"
#include "constants/arc.h"
#include "field/gimmick/gimmick_pokestar_poster.h"
#include "field/map/map.h"
#include "field/map/map_expansion_obj.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/os.h"
#include "nitro/std.h"
#include "nnsys/g3d.h"
#include "nnsys/gfd.h"
#include "system/game/game_system.h"
#include "system/save_data/save_data_pokestar.h"

#define POSTER_COUNT 4

typedef struct {
    FieldExpObjSystem *expObj;
    Field *field;
} PokestarPosterGimmickWork;

static void PokestarPoster_Init(PokestarPosterGimmickWork *work);
static void PokestarPoster_Free(PokestarPosterGimmickWork *work);
static void PokestarPoster_StepAnimations(PokestarPosterGimmickWork *work);
static void PokestarPoster_LoadPoster(PokestarPosterGimmickWork *work, u32 poster);
static void PokestarPoster_WriteImage(G3DResource *texResource, const char *texName, const char *plttName, u32 image,
                                      HeapID heapId);
static u32 PokestarPoster_GetTexAddr(const NNSG3dResTex *tex, const NNSG3dResDictTexData *texData);
static u32 PokestarPoster_GetPlttAddr(const NNSG3dResTex *tex, const NNSG3dResDictPlttData *plttData);
static void PokestarPoster_MakeResourceName(NNSG3dResName *resourceName, const char *name);
static u32 PokestarPoster_FindTexAddr(const NNSG3dResTex *tex, const char *name);
static u32 PokestarPoster_FindPlttAddr(const NNSG3dResTex *tex, const char *name);

// The poster model, from ARCID_GIMMICK_POKEWOOD_POSTER_MODEL
static const G3DSceneResourceSetup sResources[] = { { ARCID_GIMMICK_POKEWOOD_POSTER_MODEL, 0, 0 } };

static const G3DSceneActorSetup sActors[] = { { 0, 0, 0, 0, NULL, 0 } };

static const G3DSceneSetup sSceneSetup = { sResources, NELEMS(sResources), sActors, NELEMS(sActors) };

// The textures and palettes of the posters, newest movie first
static const char *sPosterTexNames[POSTER_COUNT] = { "c15_poster1", "c15_poster2", "c15_poster3", "c15_poster4" };
static const char *sPosterPlttNames[POSTER_COUNT] = { "c15_poster1_pl", "c15_poster2_pl", "c15_poster3_pl",
                                                      "c15_poster4_pl" };

void GimmickPokestarPoster_Setup(Field *field) {
    int i;
    PokestarPosterGimmickWork *work =
        Field_AllocGimmickWorkBlock(field, 1, Field_GetHeapID(field), sizeof(PokestarPosterGimmickWork));

    work->expObj = Field_GetExpObjSystem(field);
    work->field = field;
    PokestarPoster_Init(work);
    for (i = 0; i < POSTER_COUNT; i++) {
        PokestarPoster_LoadPoster(work, i);
    }
}

void GimmickPokestarPoster_End(Field *field) {
    PokestarPoster_Free(Field_GetGimmickWorkBlock(field, 1));
    Field_DeleteGimmickWorkBlock(field, 1);
}

void GimmickPokestarPoster_Update(Field *field) {
    PokestarPoster_StepAnimations(Field_GetGimmickWorkBlock(field, 1));
}

static void PokestarPoster_Init(PokestarPosterGimmickWork *work) {
    LoadFieldExpandObjData(work->expObj, &sSceneSetup, 0);
    {
        VecFx32 position = { FX32_CONST(728), FX32_CONST(16), FX32_CONST(288) };
        SRTMatrix *matrix = FieldExpObj_GetActorMatrixPtr(work->expObj, 0, 0);

        matrix->translation.x = position.x;
        matrix->translation.y = position.y;
        matrix->translation.z = position.z;
    }
    FieldExpObj_SetActorCulling(work->expObj, 0, 0, 1);
    FieldExpObj_SetActorHidden(work->expObj, 0, 0, FALSE);
}

static void PokestarPoster_Free(PokestarPosterGimmickWork *work) {
    FieldExpObj_FreeScene(work->expObj, 0);
}

static void PokestarPoster_StepAnimations(PokestarPosterGimmickWork *work) {
    FieldExpObj_StepAllAnimations(work->expObj);
}

static void PokestarPoster_LoadPoster(PokestarPosterGimmickWork *work, u32 poster) {
    HeapID heapId = HEAPID_TAIL(Field_GetHeapID(work->field));
    PokestarSave *save = PokestarSave_Get(GSYS_GetGameData(Field_GetGameSystem(work->field)));
    G3DResource *texResource = GFL_G3DMdlGetTexResource(GFL_G3DActorGetMdl(FieldExpObj_GetActor(work->expObj, 0, 0)));
    int series = PokestarSave_GetLastSeries(save, poster);

    if (series > 0) {
        PokestarPoster_WriteImage(texResource, sPosterTexNames[poster], sPosterPlttNames[poster], series - 1, heapId);
    }
}

static void PokestarPoster_WriteImage(G3DResource *texResource, const char *texName, const char *plttName, u32 image,
                                      HeapID heapId) {
    // A poster's size in tiles and a tile's in pixels. The reads are folded, but a function's constants stay in
    // .rodata, as three bytes of 8; which 8 is which is a guess
    static const u8 sTileWidth = 8;
    static const u8 sTileHeight = 8;
    static const u8 sTilePixels = 8;
    NNSGfdTexKey texKey = GFL_G3DResourceGetTexVRAMHandle(texResource);
    NNSGfdPlttKey plttKey = GFL_G3DResourceGetPltVRAMHandle(texResource);
    NNSG3dResTex *tex = NNS_G3dGetTex(GFL_G3DResourceGetResourceData(texResource));
    u32 texAddr = PokestarPoster_FindTexAddr(tex, texName);
    u32 plttAddr = PokestarPoster_FindPlttAddr(tex, plttName);
    NNSG2dCharacterData *character = NULL;
    NNSG2dPaletteData *palette = NULL;
    void *characterFile = GFL_G2DIOReadBGNCGR(ARCID_GIMMICK_POKEWOOD_POSTER, image * 2 + 1, TRUE, &character, heapId);
    void *paletteFile = GFL_G2DIOReadNCLR(ARCID_GIMMICK_POKEWOOD_POSTER, image * 2, &palette, heapId);
    GFLBitmap *bitmap =
        GFL_BitmapWrap(character->pRawData, sTileWidth, sTileHeight, sTilePixels * sTilePixels / 2, heapId);

    GFL_BitmapMakeLinear(bitmap, FALSE, heapId);

    GX_BeginLoadTex();
    DC_FlushRange(character->pRawData, 0x800);
    GX_LoadTex(character->pRawData, texAddr, 0x800);
    GX_EndLoadTex();

    GX_BeginLoadTexPltt();
    DC_FlushRange(palette->pRawData, 0x20);
    GX_LoadTexPltt(palette->pRawData, plttAddr, 0x20);
    GX_EndLoadTexPltt();

    GFL_HeapFree(characterFile);
    GFL_HeapFree(paletteFile);
    GFL_BitmapFree(bitmap);
}

static u32 PokestarPoster_GetTexAddr(const NNSG3dResTex *tex, const NNSG3dResDictTexData *texData) {
    return ((texData->texImageParam & 0xffff) << 3) + NNS_GfdGetTexKeyAddr(tex->texInfo.vramKey);
}

static u32 PokestarPoster_GetPlttAddr(const NNSG3dResTex *tex, const NNSG3dResDictPlttData *plttData) {
    return (plttData->offset << 3) + NNS_GfdGetPlttKeyAddr(tex->plttInfo.vramKey);
}

static void PokestarPoster_MakeResourceName(NNSG3dResName *resourceName, const char *name) {
    int len = STD_GetStringLength(name);
    u8 i;

    for (i = 0; i < 4; i++) {
        resourceName->val[i] = 0;
    }
    for (i = 0; i < len; i++) {
        resourceName->name[i] = name[i];
    }
}

static u32 PokestarPoster_FindTexAddr(const NNSG3dResTex *tex, const char *name) {
    NNSG3dResName resourceName;
    const NNSG3dResDictTexData *texData;

    PokestarPoster_MakeResourceName(&resourceName, name);
    if (tex != NULL) {
        texData = NNS_G3dGetResDataByName(&tex->dict, &resourceName);
    } else {
        texData = NULL;
    }
    if (texData == NULL) {
        return 0;
    }
    return PokestarPoster_GetTexAddr(tex, texData);
}

static u32 PokestarPoster_FindPlttAddr(const NNSG3dResTex *tex, const char *name) {
    NNSG3dResName resourceName;
    const NNSG3dResDictPlttData *plttData;

    PokestarPoster_MakeResourceName(&resourceName, name);
    if (tex != NULL && tex->plttInfo.ofsDict != 0) {
        plttData = NNS_G3dGetResDataByName((const NNSG3dResDict *)((u8 *)tex + tex->plttInfo.ofsDict), &resourceName);
    } else {
        plttData = NULL;
    }
    if (plttData == NULL) {
        return 0;
    }
    return PokestarPoster_GetPlttAddr(tex, plttData);
}
