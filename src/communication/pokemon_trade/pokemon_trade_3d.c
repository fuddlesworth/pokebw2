// The ROM names this file pokemontrade_3d.c.
#include "types.h"
#include "communication/pokemon_trade/pokemon_trade_3d.h"
#include "communication/pokemon_trade/pokemon_trade_local.h"
#include "communication/pokemon_trade/pokemon_trade_proc.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_particle.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/os.h"
#include "pml/pml_multi_cell_sprite.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "wifi/device/device_dwc_wrapper.h"

// The trade's 3D: the scenes, camera paths and particles of the trade demo, the Pokémon's sprites, and the ring of
// cubes in the box strip, one for the partner's party and one for each of their boxes, textured with the colours of
// their slots

// The work that each particle system draws in
#define PARTICLE_WORK_SIZE 0x4800

// The cubes' textures, 32 by 32 pixels of 16 colours, from this address of texture VRAM on, and their palette
#define CUBE_TEX_SIZE 0x200
#define CUBE_TEX_ADDR 0x3000
#define CUBE_PLTT_ADDR 0x2000

// No scene is loaded
#define SCENE_NONE 0xffff

// A scene's camera setup, and what it draws each frame
typedef struct {
    void (*init)(PokemonTradeWork *work);
    void (*draw)(PokemonTradeWork *work, SRTMatrix *mtx);
} TradeSceneFuncs;

// A TradeSpriteOffset's sex that matches every sex
#define TRADE_SPRITE_SEX_ANY 3

// The way a sprite faces, for a TradeSpriteOffset
enum {
    TRADE_SPRITE_DIRECTION_FRONT,
    TRADE_SPRITE_DIRECTION_BACK,
    TRADE_SPRITE_DIRECTION_ANY,
};

// Where a species' sprite moves to, for the sexes and directions the entry takes
typedef struct {
    u32 species;
    u32 form;
    // A sex, or TRADE_SPRITE_SEX_ANY
    u32 sex;
    // A TRADE_SPRITE_DIR_*
    u32 dir;
    f32 x;
    f32 y;
    f32 z;
} TradeSpriteOffset;

// How the box cubes are turned and how far from the ring's centre they are, and the step of the scenes' animations
typedef struct {
    u16 rotY;
    u16 rotX;
    fx32 step;
    fx32 distance;
} TradeCubeParams;

static void PokemonTradeSave_Init3DProjection(HeapID heapId);
static void PokemonTradeSave_Free3DLightSet(void);
static void PokemonTradeSave_SetCameraSummary(PokemonTradeWork *work);
static void PokemonTradeSave_SetCameraTrade(PokemonTradeWork *work);
static void PokemonTrade3D_DrawBoxCubes(PokemonTradeWork *work, SRTMatrix *mtx);
static void PokemonTradeSave_Setup3DDrawState(PokemonTradeWork *work, SRTMatrix *mtx);
static void PokemonTrade3D_DeleteIcaStreams(PokemonTrade3DWork *work);
static void PokemonTrade3D_AddUnit(PokemonTradeWork *work, int sceneId);
static void PokemonTrade3D_RemoveUnit(PokemonTradeWork *work);
static void PokemonTrade3D_Draw3DScene(PokemonTradeWork *work);
static void PokemonTrade3D_SetMultiCellSpriteOffsetForSpecies(MULTI_CELL_SPRITE *multiCellSprite, const VecFx32 *scale,
                                                              BOOL front, PartyPkm *pkm);
static void PokemonTrade3D_EmitCubeVertex(int vertex);
static void PokemonTrade3D_SetCubeNormal(int normal);
static void PokemonTrade3D_SetCubeTexCoord(int texCoord);
static void PokemonTrade3D_FillTextureCell(u16 *tex, int col, int row, u8 color);
static void PokemonTrade3D_FillTexturePage(u16 *tex, const u8 (*boxes)[30], int box, int unused);
static void PokemonTrade3D_FillTextureHeader(u16 *tex, const u8 *party, int unused);
static void PokemonTrade3D_UploadTexturePages(PokemonTradeWork *work, int count);
static void PokemonTrade3D_SetToonEdgeColors(BOOL vtxColor, BOOL shininess);
static void PokemonTrade3D_DrawCubeFace(fx32 distance, int index, u16 angle, u16 rotation);
static void PokemonTrade3D_DrawRotatingCube(PokemonTradeWork *work);
static void PokemonTrade3D_LoadTexturePalette(PokemonTradeWork *work);

// Nothing reads it
const u32 data_ov194_021c679c = 16;

static const LightSetup sLightSetups[4] = {
    { 0, { { -(FX16_ONE - 1), -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
    { 1, { { FX16_ONE - 1, -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
    { 2, { { -(FX16_ONE - 1), -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
    { 3, { { -(FX16_ONE - 1), -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
};

static const LightSetupList sLightSetupList = { sLightSetups, NELEMS(sLightSetups) };

static const G3DSceneAnimationSetup sSceneAnimations[2] = { { 1, 0 }, { 2, 0 } };

static const VecFx32 sCameraUp = { 0, FX32_ONE, 0 };

static const G3DSceneActorSetup sSceneActor = { 0, 0, 0, 0, sSceneAnimations, NELEMS(sSceneAnimations) };

static const G3DSceneResourceSetup sScene1Resources[3] = {
    { ARCID_POKEMONTRADE_DEMO, 0x17, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_POKEMONTRADE_DEMO, 0x16, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_POKEMONTRADE_DEMO, 0x18, 0, G3D_SCENE_RESOURCE_ARCSYS },
};

static const G3DSceneResourceSetup sScene2Resources[3] = {
    { ARCID_POKEMONTRADE_2D, 0x6, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_POKEMONTRADE_2D, 0x5, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_POKEMONTRADE_2D, 0x7, 0, G3D_SCENE_RESOURCE_ARCSYS },
};

static const G3DSceneResourceSetup sScene3Resources[3] = {
    { ARCID_POKEMONTRADE_DEMO, 0x2f, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_POKEMONTRADE_DEMO, 0x2e, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_POKEMONTRADE_DEMO, 0x30, 0, G3D_SCENE_RESOURCE_ARCSYS },
};

static const G3DSceneResourceSetup sScene4Resources[3] = {
    { ARCID_POKEMONTRADE_DEMO, 0x2c, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_POKEMONTRADE_DEMO, 0x2b, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_POKEMONTRADE_DEMO, 0x2d, 0, G3D_SCENE_RESOURCE_ARCSYS },
};

static const G3DSceneResourceSetup sScene5Resources[3] = {
    { ARCID_POKEMONTRADE_DEMO, 0x21, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_POKEMONTRADE_DEMO, 0x20, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_POKEMONTRADE_DEMO, 0x22, 0, G3D_SCENE_RESOURCE_ARCSYS },
};

static const Light sLights[4] = {
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -FX16_ONE, 0 }, GX_RGB(16, 16, 16) },
};

// Scene 0 has nothing to load, and its camera looks at the box cubes
static const TradeSceneFuncs sSceneFuncs[6] = {
    { PokemonTradeSave_SetCameraSummary, PokemonTrade3D_DrawBoxCubes },
    { PokemonTradeSave_SetCameraTrade, PokemonTradeSave_Setup3DDrawState },
    { PokemonTradeSave_SetCameraTrade, PokemonTradeSave_Setup3DDrawState },
    { PokemonTradeSave_SetCameraTrade, PokemonTradeSave_Setup3DDrawState },
    { PokemonTradeSave_SetCameraTrade, PokemonTradeSave_Setup3DDrawState },
    { PokemonTradeSave_SetCameraTrade, PokemonTradeSave_Setup3DDrawState },
};

static const G3DSceneSetup sSceneSetups[6] = {
    { NULL, 0, NULL, 0 },
    { sScene1Resources, NELEMS(sScene1Resources), &sSceneActor, 1 },
    { sScene2Resources, NELEMS(sScene2Resources), &sSceneActor, 1 },
    { sScene3Resources, NELEMS(sScene3Resources), &sSceneActor, 1 },
    { sScene4Resources, NELEMS(sScene4Resources), &sSceneActor, 1 },
    { sScene5Resources, NELEMS(sScene5Resources), &sSceneActor, 1 },
};

static const TradeSpriteOffset sSpriteOffsets[4] = {
    { SPECIES_FURRET, 0, TRADE_SPRITE_SEX_ANY, TRADE_SPRITE_DIRECTION_BACK, -2.08f, 0.0f, 0.0f },
    { SPECIES_DRIFLOON, 0, TRADE_SPRITE_SEX_ANY, TRADE_SPRITE_DIRECTION_FRONT, 6.66f, 0.0f, 0.0f },
    { SPECIES_MILOTIC, 0, TRADE_SPRITE_SEX_ANY, TRADE_SPRITE_DIRECTION_FRONT, 4.36f, 0.1f, 0.0f },
    // The ROM's x is 0x40533334, one step above the float nearest 3.3
    { SPECIES_KADABRA, 0, TRADE_SPRITE_SEX_ANY, TRADE_SPRITE_DIRECTION_FRONT, 3.3000002f, -0.1f, 0.0f },
};

static VecFx32 sCameraPosition = { 0, 0x100, 0x3000 };

static VecFx32 sCameraTarget = { 0, 0xaa0, 0 };

static TradeCubeParams sCubeParams = { 0x8000, 0x299a, FX32_ONE, 0x13cd };

static fx16 sCubeVertices[8 * 3] = {
    FX16_ONE, FX16_ONE,  FX16_ONE,  FX16_ONE,  FX16_ONE,  -FX16_ONE, FX16_ONE,  -FX16_ONE,
    FX16_ONE, FX16_ONE,  -FX16_ONE, -FX16_ONE, -FX16_ONE, FX16_ONE,  FX16_ONE,  -FX16_ONE,
    FX16_ONE, -FX16_ONE, -FX16_ONE, -FX16_ONE, FX16_ONE,  -FX16_ONE, -FX16_ONE, -FX16_ONE,
};

static u32 sCubeTexCoords[4] = {
    GX_ST(0, 0),
    GX_ST(0, FX32_CONST(32)),
    GX_ST(FX32_CONST(32), 0),
    GX_ST(FX32_CONST(32), FX32_CONST(32)),
};

static u32 sCubeNormals[6] = {
    GX_VECFX10(0, 0, GX_FX16_FX10(FX16_ONE - 1)), GX_VECFX10(0, GX_FX16_FX10(FX16_ONE - 1), 0),
    GX_VECFX10(GX_FX16_FX10(FX16_ONE - 1), 0, 0), GX_VECFX10(0, 0, GX_FX16_FX10(-FX16_ONE)),
    GX_VECFX10(0, GX_FX16_FX10(-FX16_ONE), 0),    GX_VECFX10(GX_FX16_FX10(-FX16_ONE), 0, 0),
};

static G3DLight *sG3DLight;

static void PokemonTradeSave_Init3DProjection(HeapID heapId) {
    sG3DLight = GFL_G3DLightCreate(&sLightSetupList, heapId);
    GFL_G3DLightFlush(sG3DLight);
    {
        G3DCameraProjection projection = {
            G3DCAM_PROJECTION_ORTHO,
            FX_SinIdx(DEG_TO_IDX(16)),
            FX_CosIdx(DEG_TO_IDX(16)),
            FX32_CONST(4.0 / 3.0),
            0,
            FX32_ONE,
            FX32_CONST(400),
            0,
        };
        GFL_G3DSystemMtxSetProjection(&projection);
    }
}

static void PokemonTradeSave_Free3DLightSet(void) {
    GFL_G3DLightFree(sG3DLight);
}

static void PokemonTradeSave_SetCameraSummary(PokemonTradeWork *work) {
    VecFx32 pos;
    VecFx32 vec;

    pos.x = 0;
    pos.y = FX32_CONST(43);
    pos.z = FX32_CONST(241);
    vec.x = 0;
    vec.y = FX32_CONST(43);
    vec.z = 0;
    GFL_G3DCameraSetLookatPosition(work->sceneCamera, &pos);
    GFL_G3DCameraSetLookatTarget(work->sceneCamera, &vec);
    pos.z -= FX32_ONE;
    GFL_G3DCameraSetProjectionZFar(work->sceneCamera, &pos.z);
    vec.x = 0;
    vec.y = FX32_ONE;
    vec.z = 0;
    GFL_G3DCameraSetLookatUpVector(work->sceneCamera, &vec);
}

static void PokemonTradeSave_SetCameraTrade(PokemonTradeWork *work) {
    VecFx32 pos;
    VecFx32 vec;
    fx32 far;
    fx32 near;

    near = FX32_ONE;
    far = FX32_CONST(8000);
    pos.x = 0;
    pos.y = FX32_CONST(3);
    pos.z = FX32_CONST(15);
    vec.x = 0;
    vec.y = 0;
    vec.z = 0;
    GFL_G3DCameraSetLookatPosition(work->sceneCamera, &pos);
    GFL_G3DCameraSetLookatTarget(work->sceneCamera, &vec);
    GFL_G3DCameraSetProjectionZNear(work->sceneCamera, &near);
    GFL_G3DCameraSetProjectionZFar(work->sceneCamera, &far);
    vec.x = 0;
    vec.y = FX32_CONST(16);
    vec.z = FX32_ONE;
    GFL_G3DCameraSetLookatUpVector(work->sceneCamera, &vec);
}

// Scene 0's drawing: the ring of box cubes
static void PokemonTrade3D_DrawBoxCubes(PokemonTradeWork *work, SRTMatrix *mtx) {
    PokemonTrade3D_DrawRotatingCube(work);
}

static void PokemonTradeSave_Setup3DDrawState(PokemonTradeWork *work, SRTMatrix *mtx) {
    u32 i;

    mtx->translation.x = 0;
    mtx->translation.y = 0;
    mtx->translation.z = 0;
    mtx->scale.x = FX32_ONE;
    mtx->scale.y = FX32_ONE;
    mtx->scale.z = FX32_ONE;
    MTX_Identity33_(&mtx->rotation);
    if (work->work3D != NULL) {
        if (!work->work3D->cameraPositionDone) {
            GFL_G3DCurveApplyCameraPositionTranslation(work->sceneCamera, work->work3D->cameraPositionPath);
        }
        if (!work->work3D->cameraTargetDone) {
            GFL_G3DCurveApplyCameraTgtTranslation(work->sceneCamera, work->work3D->cameraTargetPath);
        }
    }
    GFL_G3DCameraFlush(work->sceneCamera);
    G3X_SetShading(GX_SHADING_HIGHLIGHT);
    G3X_AntiAlias(TRUE);
    G3X_AlphaTest(FALSE, 0);
    G3X_AlphaBlend(FALSE);
    G3X_EdgeMarking(FALSE);
    G3X_SetFog(TRUE, GX_FOGBLEND_COLOR_ALPHA, GX_FOGSLOPE_0x8000, 0);
    G3X_SetClearColor(GX_RGB(0, 0, 0), 0, 0x7fff, 63, FALSE);
    G3_ViewPort(0, 0, 255, 191);
    for (i = 0; i < NELEMS(sLights); i++) {
        GFL_G3DSystemLightSet(i, &sLights[i]);
    }
    if (work->work3D != NULL) {
        if (work->work3D->emitters[0] != NULL) {
            VecFx32 pos;
            GFL_G3DCurveGetNowTranslation(work->work3D->emitterPaths[0], &pos);
            ParticleEmitter_SetPosition(work->work3D->emitters[0], &pos);
        }
        if (work->work3D->emitters[1] != NULL) {
            VecFx32 pos;
            GFL_G3DCurveGetNowTranslation(work->work3D->emitterPaths[1], &pos);
            ParticleEmitter_SetPosition(work->work3D->emitters[1], &pos);
        }
    }
}

void PokemonTrade3D_CreateIcaStreamsForMode(PokemonTrade3DWork *data, int path) {
    switch (path) {
    case 0:
        data->cameraPositionPath = GFL_G3DCurveLoadFileStream(data->heapId, ARCID_POKEMONTRADE_DEMO, 0x38, 10);
        data->cameraTargetPath = GFL_G3DCurveLoadFileStream(data->heapId, ARCID_POKEMONTRADE_DEMO, 0x39, 10);
        data->emitterPaths[0] = GFL_G3DCurveLoadFileStream(data->heapId, ARCID_POKEMONTRADE_DEMO, 0x36, 10);
        data->emitterPaths[1] = GFL_G3DCurveLoadFileStream(data->heapId, ARCID_POKEMONTRADE_DEMO, 0x37, 10);
        break;
    case 1:
        data->cameraPositionPath = GFL_G3DCurveLoadFileStream(data->heapId, ARCID_POKEMONTRADE_DEMO, 0x3f, 10);
        data->cameraTargetPath = GFL_G3DCurveLoadFileStream(data->heapId, ARCID_POKEMONTRADE_DEMO, 0x3e, 10);
        data->emitterPaths[0] = GFL_G3DCurveLoadFileStream(data->heapId, ARCID_POKEMONTRADE_DEMO, 0x36, 10);
        break;
    case 2:
        data->cameraPositionPath = GFL_G3DCurveLoadFileStream(data->heapId, ARCID_POKEMONTRADE_DEMO, 0x3d, 10);
        data->cameraTargetPath = GFL_G3DCurveLoadFileStream(data->heapId, ARCID_POKEMONTRADE_DEMO, 0x3c, 10);
        break;
    case 3:
        data->cameraPositionPath = GFL_G3DCurveLoadFileStream(data->heapId, ARCID_POKEMONTRADE_DEMO, 0x3b, 10);
        data->cameraTargetPath = GFL_G3DCurveLoadFileStream(data->heapId, ARCID_POKEMONTRADE_DEMO, 0x3a, 10);
        data->emitterPaths[1] = GFL_G3DCurveLoadFileStream(data->heapId, ARCID_POKEMONTRADE_DEMO, 0x37, 10);
        GFL_G3DCurveFrameSet(data->emitterPaths[1], FX32_CONST(693));
        break;
    }
}

static void PokemonTrade3D_DeleteIcaStreams(PokemonTrade3DWork *data) {
    if (data->cameraPositionPath != NULL) {
        GFL_G3DCurveFree(data->cameraPositionPath);
        data->cameraPositionPath = NULL;
    }
    if (data->cameraTargetPath != NULL) {
        GFL_G3DCurveFree(data->cameraTargetPath);
        data->cameraTargetPath = NULL;
    }
    if (data->emitterPaths[0] != NULL) {
        GFL_G3DCurveFree(data->emitterPaths[0]);
        data->emitterPaths[0] = NULL;
    }
    if (data->emitterPaths[1] != NULL) {
        GFL_G3DCurveFree(data->emitterPaths[1]);
        data->emitterPaths[1] = NULL;
    }
}

void PokemonTrade3D_CreateIcaStreamsEnding(PokemonTrade3DWork *data) {
    data->cameraPositionPath = GFL_G3DCurveLoadFileStream(data->heapId, ARCID_POKEMONTRADE_2D, 0xb, 10);
    data->cameraTargetPath = GFL_G3DCurveLoadFileStream(data->heapId, ARCID_POKEMONTRADE_2D, 0xc, 10);
}

void PokemonTrade3D_FreeParticleResources(PokemonTrade3DWork *data) {
    PokemonTrade3D_DeleteIcaStreams(data);
}

void PokemonTrade3D_InitParticleSystems(PokemonTrade3DWork *data) {
    int i;
    BOOL camera;

    Particle_Init(data->heapId);
    data->resource = NULL;
    for (i = 0; i < 9; i++) {
        data->systemWork[i] = GFL_HeapAllocate(data->heapId, PARTICLE_WORK_SIZE, TRUE, "pokemontrade_3d.c", 513);
        switch (i) {
        case 0:
        case 1:
        case 2:
        case 5:
        case 6:
        case 8:
            camera = FALSE;
            break;
        default:
            camera = TRUE;
            break;
        }
        data->systems[i] = Particle_CreateSystem(data->systemWork[i], PARTICLE_WORK_SIZE, camera, data->heapId);
    }
}

// Reads the particles' resource and gives it to the first four systems, PokemonTrade3D_SetupParticleSystemsHigh to the
// others
void PokemonTrade3D_SetupParticleSystemsLow(PokemonTrade3DWork *data) {
    int i;

    data->resource = Particle_ReadResource(ARCID_POKEMONTRADE_DEMO, 0x35, HEAPID_TAIL(data->heapId));
    for (i = 0; i < 4; i++) {
        OS_WaitInterrupt(TRUE, OS_IE_V_BLANK);
        Particle_SetExternalResource(data->systems[i], data->resource, TRUE, GFL_VBlankGetTCBManager());
    }
}

void PokemonTrade3D_SetupParticleSystemsHigh(PokemonTrade3DWork *data) {
    int i;

    for (i = 4; i < 9; i++) {
        OS_WaitInterrupt(TRUE, OS_IE_V_BLANK);
        Particle_SetExternalResource(data->systems[i], data->resource, TRUE, GFL_VBlankGetTCBManager());
    }
}

void PokemonTrade3D_ExitParticleManager(PokemonTrade3DWork *data, int count) {
    int i;

    Particle_Free();
    if (data->resource != NULL) {
        GFL_HeapFree(data->resource);
        data->resource = NULL;
    }
    for (i = 0; i < 9; i++) {
        if (data->systemWork[i] != NULL) {
            GFL_HeapFree(data->systemWork[i]);
            data->systemWork[i] = NULL;
        }
    }
}

void PokemonTrade3D_InitTradeParticleSet(PokemonTrade3DWork *data) {
    int i;
    void *resource;

    Particle_Init(data->heapId);
    for (i = 0; i < 6; i++) {
        data->systemWork[i] = GFL_HeapAllocate(data->heapId, PARTICLE_WORK_SIZE, TRUE, "pokemontrade_3d.c", 627);
        data->systems[i] = Particle_CreateSystem(data->systemWork[i], PARTICLE_WORK_SIZE, FALSE, data->heapId);
    }
    resource = Particle_ReadResource(ARCID_POKEMONTRADE_2D, 0xa, data->heapId);
    for (i = 0; i < 6; i++) {
        Particle_SetResource(data->systems[i], resource, TRUE, NULL);
    }
}

void PokemonTrade3D_Init3DScene(PokemonTradeWork *work) {
    work->scene = SCENE_NONE;
    work->sceneId = -1;
    PokemonTradeSave_Init3DProjection(HEAPID_POKEMON_TRADE);
    work->sceneManager = GFL_G3DManagerCreate(20, 20, HEAPID_POKEMON_TRADE);
    if (work->sceneCamera == NULL) {
        VecFx32 pos = { 0, 0, 0 };
        VecFx32 target = { 0, 0, 0 };
        HeapID heapId = work->heapId;
        VecFx32 up = { 0, FX32_ONE, 0 };

        work->sceneCamera =
            GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, FX_SinIdx(DEG_TO_IDX(20)), FX_CosIdx(DEG_TO_IDX(20)),
                                FX32_CONST(4.0 / 3.0), 0, FX32_ONE, FX32_CONST(1024), 0, &pos, &up, &target, heapId);
    }
    if (work->sceneId != -1) {
        sSceneFuncs[work->sceneId].init(work);
    }
}

void PokemonTrade3D_Update3DScene(PokemonTradeWork *work) {
    PokemonTrade3D_Draw3DScene(work);
}

void PokemonTrade3D_Delete3DScene(PokemonTradeWork *work) {
    if (work->sceneCamera != NULL) {
        GFL_G3DCameraFree(work->sceneCamera);
    }
    GFL_G3DManagerFree(work->sceneManager);
    if (work->work3D != NULL) {
        PokemonTrade3D_ExitParticleManager(work->work3D, 6);
        PokemonTrade3D_FreeParticleResources(work->work3D);
        GFL_HeapFree(work->work3D);
        work->work3D = NULL;
    }
    PokemonTradeSave_Free3DLightSet();
}

void PokemonTrade3D_UploadCubeTextures(PokemonTradeWork *work) {
    PokemonTrade3D_UploadTexturePages(work, 25);
}

void PokemonTrade3D_AddUnitAndInit(PokemonTradeWork *work, int sceneId) {
    PokemonTrade3D_AddUnit(work, sceneId);
    if (work->sceneId != -1) {
        sSceneFuncs[work->sceneId].init(work);
    }
}

void PokemonTrade3D_RemoveCurrentUnit(PokemonTradeWork *work) {
    if (work->sceneId != -1) {
        PokemonTrade3D_RemoveUnit(work);
        work->sceneId = -1;
    }
}

static void PokemonTrade3D_AddUnit(PokemonTradeWork *work, int sceneId) {
    if (sSceneSetups[sceneId].actorCount != 0) {
        work->scene = GFL_G3DManagerNewScene(work->sceneManager, &sSceneSetups[sceneId]);
    } else {
        work->scene = SCENE_NONE;
    }
    if (work->scene != SCENE_NONE) {
        G3DActor *actor = GFL_G3DManagerGetActor(work->sceneManager, work->scene);
        int i;
        int count = GFL_G3DActorGetAnimCount(actor);

        for (i = 0; i < count; i++) {
            GFL_G3DActorBindAnim(actor, i);
        }
    }
    work->sceneId = sceneId;
}

static void PokemonTrade3D_RemoveUnit(PokemonTradeWork *work) {
    if (work->scene != SCENE_NONE) {
        GFL_G3DManagerDeleteScene(work->sceneManager, work->scene);
    }
    work->scene = SCENE_NONE;
}

static void PokemonTrade3D_Draw3DScene(PokemonTradeWork *work) {
    SRTMatrix mtx;

    if (work->sceneId != -1) {
        if (sSceneFuncs[work->sceneId].draw != NULL) {
            sSceneFuncs[work->sceneId].draw(work, &mtx);
        }
        if (work->scene != SCENE_NONE) {
            G3DActor *actor = GFL_G3DManagerGetActor(work->sceneManager, work->scene);
            int count = GFL_G3DActorGetAnimCount(actor);
            int i;

            for (i = 0; i < count; i++) {
                GFL_G3DActorStepAnimFrameLoop(actor, i, sCubeParams.step);
            }
        }
        GFL_G3DSystemReset();
        GFL_G3DCameraFlush(work->sceneCamera);
        GFL_G3DSystemMtxViewFlush();
        if (work->work3D != NULL) {
            Particle_DrawAll();
            Particle_UpdateAll();
        }
        if (work->scene != SCENE_NONE) {
            GFL_G3DSystemDrawObj(GFL_G3DManagerGetActor(work->sceneManager, work->scene), &mtx);
        }
        if (work->work3D != NULL) {
            if (work->work3D->cameraPositionPath != NULL) {
                if (!work->work3D->cameraPositionDone) {
                    work->work3D->cameraPositionDone =
                        GFL_G3DCurveFrameStepLoop(work->work3D->cameraPositionPath, sCubeParams.step);
                }
                if (!work->work3D->cameraTargetDone) {
                    work->work3D->cameraTargetDone =
                        GFL_G3DCurveFrameStepLoop(work->work3D->cameraTargetPath, sCubeParams.step);
                }
            }
            if (work->work3D->emitterPaths[1] != NULL) {
                GFL_G3DCurveFrameStepLoop(work->work3D->emitterPaths[1], sCubeParams.step);
            }
            if (work->work3D->emitterPaths[0] != NULL) {
                GFL_G3DCurveFrameStepLoop(work->work3D->emitterPaths[0], sCubeParams.step);
            }
        }
    }
}

// Moves the sprite to where its species is drawn off centre, or else by a third of its width toward the middle
static void PokemonTrade3D_SetMultiCellSpriteOffsetForSpecies(MULTI_CELL_SPRITE *multiCellSprite, const VecFx32 *scale,
                                                              BOOL front, PartyPkm *pkm) {
    VecFx32 offset;
    BOOL found;
    int dir = TRADE_SPRITE_DIRECTION_FRONT;
    u32 species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    u32 form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
    u32 sex = PokemonParty_GetSex(pkm);
    u8 i;

    if (!front) {
        dir = TRADE_SPRITE_DIRECTION_BACK;
    }
    found = FALSE;
    for (i = 0; i < NELEMS(sSpriteOffsets); i++) {
        if (species == sSpriteOffsets[i].species && form == sSpriteOffsets[i].form &&
            (sSpriteOffsets[i].sex == TRADE_SPRITE_SEX_ANY || sex == sSpriteOffsets[i].sex) &&
            (sSpriteOffsets[i].dir == TRADE_SPRITE_DIRECTION_ANY || dir == sSpriteOffsets[i].dir)) {
            offset.x = FX32_CONST(sSpriteOffsets[i].x);
            if (scale->x >= 0) {
                offset.x = -offset.x;
            }
            offset.y = FX32_CONST(sSpriteOffsets[i].y);
            offset.z = FX32_CONST(sSpriteOffsets[i].z);
            found = TRUE;
            break;
        }
    }
    if (!found) {
        int width;
        f32 x;

        // The result is left unused
        MultiCellSprite_GetWidth(multiCellSprite);
        width = MultiCellSprite_GetOffsetX(multiCellSprite);
        if (scale->x < 0) {
            x = width * 0.33f;
        } else {
            x = -width * 0.33f;
        }
        offset.x = FX32_CONST(x);
        offset.y = 0;
        offset.z = 0;
    }
    MultiCellSprite_SetPositionOffset(multiCellSprite, &offset);
}

void PokemonTrade3D_AddPokemonMultiCellSprite(PokemonTradeWork *work, int side, BOOL front, PartyPkm *pkm,
                                              BOOL mirror) {
    VecFx32 scale = { FX32_CONST(16), FX32_CONST(16), FX32_ONE };
    fx32 x[4] = { FX32_CONST(-55), FX32_CONST(55), FX32_CONST(-55), FX32_CONST(55) };

    if (mirror) {
        u16 species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
        u16 form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
        PersonalData *personal = PML_PersonalLoad(species, form, work->heapId);
        // The species' flag that its sprite is never mirrored
        u32 noMirror = PML_PersonalGetParam(personal, PERSONAL_NO_FLIP);

        PML_PersonalFree(personal);
        if (noMirror == FALSE) {
            scale.x = -scale.x;
        }
    }
    if (work->type == TRADE_TYPE_WIFICLUB) {
        DWCRap_SetMic(TRUE);
    }
    if (front) {
        work->multiCellSprite[side] =
            MultiCellSpriteSystem_AddPartyPkm(work->multiCellSpriteSystem, pkm, 0, x[side], FX32_CONST(-28), 0);
    } else {
        work->multiCellSprite[side] =
            MultiCellSpriteSystem_AddPartyPkm(work->multiCellSpriteSystem, pkm, 1, x[side], FX32_CONST(-28), 0);
    }
    if (work->type == TRADE_TYPE_WIFICLUB) {
        DWCRap_SetMic(FALSE);
    }
    MultiCellSprite_SetLoopAnimation(work->multiCellSprite[side]);
    MultiCellSprite_SetScale(work->multiCellSprite[side], &scale);
    MultiCellSprite_SetNoShadow(work->multiCellSprite[side], 1);
    PokemonTrade3D_SetMultiCellSpriteOffsetForSpecies(work->multiCellSprite[side], &scale, front, pkm);
}

void PokemonTrade3D_AddPokemonMultiCellSpriteFlipped(PokemonTradeWork *work, int side, BOOL front, PartyPkm *pkm,
                                                     BOOL mirror, BOOL alwaysFront) {
    if (alwaysFront && !front) {
        front = TRUE;
        mirror = FALSE;
    }
    PokemonTrade3D_AddPokemonMultiCellSprite(work, side, front, pkm, mirror);
}

void PokemonTrade3D_AddPokemonMultiCellSpritePlain(PokemonTradeWork *work, int side, BOOL front, PartyPkm *pkm,
                                                   BOOL mirror) {
    PokemonTrade3D_AddPokemonMultiCellSprite(work, side, front, pkm, mirror);
}

void PokemonTrade3D_DeleteMultiCellSpriteSlot(PokemonTradeWork *work, int side) {
    if (work->multiCellSprite[side] != NULL) {
        MultiCellSprite_Hide(work->multiCellSprite[side]);
        MultiCellSpriteSystem_Remove(work->multiCellSpriteSystem, work->multiCellSprite[side]);
        work->multiCellSprite[side] = NULL;
    }
}

static void PokemonTrade3D_EmitCubeVertex(int vertex) {
    G3_Vtx(sCubeVertices[vertex * 3], sCubeVertices[vertex * 3 + 1], sCubeVertices[vertex * 3 + 2]);
}

static void PokemonTrade3D_SetCubeNormal(int normal) {
    reg_G3_NORMAL = sCubeNormals[normal];
}

static void PokemonTrade3D_SetCubeTexCoord(int texCoord) {
    reg_G3_TEXCOORD = sCubeTexCoords[texCoord];
}

// Paints a slot's 3 by 3 square of a box texture, the slots 5 pixels apart across and 6 down
static void PokemonTrade3D_FillTextureCell(u16 *tex, int col, int row, u8 color) {
    int x;
    int y;
    int left = col * 5 + 2;
    int top = row * 6 + 3;

    for (y = top; y < top + 3; y++) {
        for (x = left; x < left + 3; x++) {
            int pixel = y * 32 + x;
            int shift = (pixel % 4) * 4;

            tex[pixel / 4] &= ~(0xf << shift);
            tex[pixel / 4] |= color << shift;
        }
    }
}

static void PokemonTrade3D_FillTexturePage(u16 *tex, const u8 (*boxes)[30], int box, int unused) {
    int row;
    int col;

    for (row = 0; row < 5; row++) {
        for (col = 0; col < 6; col++) {
            PokemonTrade3D_FillTextureCell(tex, col, row, boxes[box][row * 6 + col]);
        }
    }
}

static void PokemonTrade3D_FillTextureHeader(u16 *tex, const u8 *party, int unused) {
    int i;

    for (i = 0; i < 6; i++) {
        PokemonTrade3D_FillTextureCell(tex, i % 2 + 2, i / 2 + 1, party[i]);
    }
}

// Draws the textures of the partner's party and boxes' cubes and loads their palette
static void PokemonTrade3D_UploadTexturePages(PokemonTradeWork *work, int count) {
    u16 *tex;
    int i;

    GX_BeginLoadTex();
    tex = GFL_HeapAllocate(work->heapId, CUBE_TEX_SIZE, TRUE, "pokemontrade_3d.c", 1296);
    for (i = 0; i < count; i++) {
        MI_CpuFill8(tex, 0, CUBE_TEX_SIZE);
        if (i == 0) {
            PokemonTrade3D_FillTextureHeader(tex, work->boxColors[1].party, 2);
        } else {
            PokemonTrade3D_FillTexturePage(tex, work->boxColors[1].boxes, i - 1, 2);
        }
        DC_FlushRange(tex, CUBE_TEX_SIZE);
        GX_LoadTex(tex, i * CUBE_TEX_SIZE + CUBE_TEX_ADDR, CUBE_TEX_SIZE);
    }
    GFL_HeapFree(tex);
    GX_EndLoadTex();
    PokemonTrade3D_LoadTexturePalette(work);
}

static void PokemonTrade3D_SetToonEdgeColors(BOOL vtxColor, BOOL shininess) {
    G3_MaterialColorDiffAmb(GX_RGB(23, 23, 23), GX_RGB(26, 26, 26), vtxColor);
    G3_MaterialColorSpecEmi(GX_RGB(31, 31, 31), GX_RGB(0, 0, 0), shininess);
}

// Draws the face of a cube with its texture, at the angle of the ring that the ring's rotation turns
static void PokemonTrade3D_DrawCubeFace(fx32 distance, int index, u16 angle, u16 rotation) {
    G3_PushMtx();
    G3_MtxMode(GX_MTXMODE_POSITION);
    G3_RotY(FX_SinIdx(rotation), FX_CosIdx(rotation));
    G3_PushMtx();
    G3_RotY(FX_SinIdx(angle), FX_CosIdx(angle));
    G3_Translate(0, 0, distance);
    G3_RotY(FX_SinIdx(sCubeParams.rotY), FX_CosIdx(sCubeParams.rotY));
    G3_RotX(FX_SinIdx(sCubeParams.rotX), FX_CosIdx(sCubeParams.rotX));
    G3_Scale(FX32_CONST(0.15), FX32_CONST(0.15), FX32_CONST(0.15));
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    PokemonTrade3D_SetToonEdgeColors(TRUE, TRUE);
    G3_TexImageParam(GX_TEXFMT_PLTT16, GX_TEXGEN_TEXCOORD, GX_TEXSIZE_S32, GX_TEXSIZE_T32, GX_TEXREPEAT_NONE,
                     GX_TEXFLIP_NONE, GX_TEXPLTTCOLOR0_USE, index * CUBE_TEX_SIZE + CUBE_TEX_ADDR);
    G3_TexPlttBase(CUBE_PLTT_ADDR, GX_TEXFMT_PLTT16);
    G3_PolygonAttr(GX_LIGHTMASK_0, GX_POLYGONMODE_MODULATE, GX_CULL_FRONT, index, 31, 0);
    G3_Begin(GX_BEGIN_QUADS);
    PokemonTrade3D_SetCubeTexCoord(1);
    PokemonTrade3D_SetCubeNormal(0);
    PokemonTrade3D_EmitCubeVertex(2);
    PokemonTrade3D_SetCubeTexCoord(0);
    PokemonTrade3D_SetCubeNormal(0);
    PokemonTrade3D_EmitCubeVertex(0);
    PokemonTrade3D_SetCubeTexCoord(2);
    PokemonTrade3D_SetCubeNormal(0);
    PokemonTrade3D_EmitCubeVertex(4);
    PokemonTrade3D_SetCubeTexCoord(3);
    PokemonTrade3D_SetCubeNormal(0);
    PokemonTrade3D_EmitCubeVertex(6);
    G3_End();
    G3_PopMtx(1);
    G3_PopMtx(1);
}

// Draws the ring of cubes, the party's and one per box, turned so that the one the strip is scrolled to faces the
// camera
static void PokemonTrade3D_DrawRotatingCube(PokemonTradeWork *work) {
    int boxCount;
    int i;
    int count;
    int width;
    int scroll;
    int x;
    int end;
    int pos;

    G3X_Reset();
    G3i_LookAt_(&sCameraPosition, &sCameraUp, &sCameraTarget, TRUE, NULL);
    G3_LightVector(GX_LIGHTID_0, FX16_CONST(0.577), -FX16_CONST(0.577), -FX16_CONST(0.577));
    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    boxCount = PokemonTrade_GetStoredBoxIndex(work);
    count = boxCount + 1;
    width = count * 160;
    scroll = work->partnerScrollX;
    if (scroll < 96) {
        if (scroll < 48) {
            x = scroll * 112 / 48;
        } else {
            x = scroll - 48 + 112;
        }
    } else {
        x = scroll - 96 + 160;
    }
    end = boxCount * 160;
    if (x > end) {
        u32 over = x - end;

        if (over < 80) {
            x = end + over * 112 / 80;
        } else {
            x = end + (over - 80) * 48 / 80 + 112;
        }
    }
    x += 48;
    x %= width;
    pos = ((u64)x << 16) / width;
    for (i = 0; i < count; i++) {
        PokemonTrade3D_DrawCubeFace(sCubeParams.distance, i, (i << 16) / count, 0x10000 - pos);
    }
}

// Loads the palette of the box slots' colours, its first colour a dark grey, and keeps a copy
static void PokemonTrade3D_LoadTexturePalette(PokemonTradeWork *work) {
    NNSG2dPaletteData *palette;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(0x75, work->heapId);
    void *file = GFL_G2DIOReadNCLRArc(arc, 0x48, &palette, work->heapId);
    u16 *colors = palette->pRawData;

    DC_FlushRange(&colors[16], 16 * sizeof(GXRgb));
    MI_CpuMove(&colors[16], &colors[17], 15 * sizeof(GXRgb));
    colors[16] = GX_RGB(5, 5, 5);
    DC_FlushRange(&colors[16], 16 * sizeof(GXRgb));
    GX_BeginLoadTexPltt();
    GX_LoadTexPltt(&colors[16], CUBE_PLTT_ADDR, 16 * sizeof(GXRgb));
    GX_EndLoadTexPltt();
    MI_CpuCopy8(&colors[16], work->boxPalette, sizeof(work->boxPalette));
    GFL_HeapFree(file);
    GFL_ArcToolFree(arc);
}

// Loads the box slots' palette a step darker
void PokemonTrade3D_FadeTexturePalette(PokemonTradeWork *work) {
    int i;
    int j;

    for (i = 0; i < 16; i++) {
        work->boxPaletteDim[i] = 0;
        for (j = 0; j < 3; j++) {
            // The order of these declarations sets the locals' registers
            int c;
            int shift = j * 5;
            c = (work->boxPalette[i] >> shift) & 0x1f;
            if (c != 0) {
                c--;
            }
            work->boxPaletteDim[i] |= (c & 0x1f) << shift;
        }
    }
    GX_BeginLoadTexPltt();
    GX_LoadTexPltt(work->boxPaletteDim, CUBE_PLTT_ADDR, sizeof(work->boxPaletteDim));
    GX_EndLoadTexPltt();
}
