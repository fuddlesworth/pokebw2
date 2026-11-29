#include "types.h"
#include "constants/arc.h"
#include "field/gimmick/gimmick_league_center.h"
#include "field/map/map.h"
#include "field/map/map_expansion_obj.h"
#include "field/weather/weather_light.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "system/game/game_system.h"

// The gimmick of the Pokémon League's central room once the Elite Four are beaten (zone 139, which shares zone 138's
// map): a model with three animations, a flash of light and a picture on BG 3. The file name is a guess

#define GIMMICK_WORK_ID 1
#define GIMMICK_BG 3
// The BG's palette in that archive, one for each version
#ifdef BLACK2
#define GIMMICK_BG_NCLR 4
#else
#define GIMMICK_BG_NCLR 5
#endif

typedef struct {
    FieldExpObjSystem *expObj;
    Field *field;
    BOOL bgLoaded;
} LeagueCenterGimmickWork;

static void LeagueCenter_LoadBG(LeagueCenterGimmickWork *work);
static void LeagueCenter_FreeBG(LeagueCenterGimmickWork *work);
static void LeagueCenter_LoadModel(LeagueCenterGimmickWork *work);
static void LeagueCenter_FreeScene(LeagueCenterGimmickWork *work);
static void LeagueCenter_StepAnimations(LeagueCenterGimmickWork *work);
static void LeagueCenter_PlayActor(FieldExpObjSystem *system, u16 actor);

static const G3DSceneResourceSetup sResources[] = {
    { ARCID_GIMMICK, 0, 0 },
    { ARCID_GIMMICK, 1, 0 },
    { ARCID_GIMMICK, 2, 0 },
    { ARCID_GIMMICK, 3, 0 },
};

static const G3DSceneAnimationSetup sAnimations[] = { { 1, 0 }, { 2, 0 }, { 3, 0 } };

static const G3DSceneActorSetup sActors[] = {
    { 0, 0, 0, 0, sAnimations, NELEMS(sAnimations) },
};

static const G3DSceneSetup sSceneSetup = { sResources, NELEMS(sResources), sActors, NELEMS(sActors) };

void LeagueCenter_Init(Field *field) {
    LeagueCenterGimmickWork *work;

    Field_AllocGimmickWorkBlock(field, GIMMICK_WORK_ID, Field_GetHeapID(field), sizeof(LeagueCenterGimmickWork));
    work = Field_GetGimmickWorkBlock(field, GIMMICK_WORK_ID);
    work->field = field;
    work->expObj = Field_GetExpObjSystem(field);
    work->bgLoaded = FALSE;
    LeagueCenter_LoadModel(work);
    FieldLight_StartFlashOneWay(Field_GetLightSystem(field), GX_RGB(11, 11, 16), 1);
}

void LeagueCenter_End(Field *field) {
    LeagueCenterGimmickWork *work;

    work = Field_GetGimmickWorkBlock(field, GIMMICK_WORK_ID);
    LeagueCenter_FreeBG(work);
    LeagueCenter_FreeScene(work);
    Field_DeleteGimmickWorkBlock(field, GIMMICK_WORK_ID);
}

void LeagueCenter_Update(Field *field) {
    LeagueCenterGimmickWork *work;

    work = Field_GetGimmickWorkBlock(field, GIMMICK_WORK_ID);
    if (!work->bgLoaded) {
        LeagueCenter_LoadBG(work);
        work->bgLoaded = TRUE;
    }
    LeagueCenter_StepAnimations(work);
}

void LeagueCenter_PlayModel(GameSystem *gsys) {
    GameData *gameData;
    LeagueCenterGimmickWork *work;

    gameData = GSYS_GetGameData(gsys);
    work = Field_GetGimmickWorkBlock(GSYS_GetField(gsys), GIMMICK_WORK_ID);
    LeagueCenter_PlayActor(work->expObj, 0);
}

static void LeagueCenter_LoadBG(LeagueCenterGimmickWork *work) {
    HeapID heapId;
    ArcTool *arc;

    heapId = Field_GetHeapID(work->field);
    GFL_BGSystemReleaseBG(GIMMICK_BG);
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0x2000),
                          GX_BG_CHARBASE(0x04000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          1,
                          GX_BG_AREAOVER_XLU,
                          FALSE };

        GFL_BGSystemCreateBG(GIMMICK_BG, &setup, BGMODE_TEXT);
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_GIMMICK, HEAPID_TAIL(heapId));
    GFL_G2DIOLoadArcNCLRDefault(arc, GIMMICK_BG_NCLR, 0, 0, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 6, GIMMICK_BG, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 7, GIMMICK_BG, 0, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadScript(GIMMICK_BG);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG3, TRUE);
}

static void LeagueCenter_FreeBG(LeagueCenterGimmickWork *work) {
    GFL_BGSystemReleaseBG(GIMMICK_BG);
}

// Loads the model, at its place, with its animations stopped at their first frame
static void LeagueCenter_LoadModel(LeagueCenterGimmickWork *work) {
    SRTMatrix *matrix;
    FieldExpObjAnim *anm;
    u32 i;

    LoadFieldExpandObjData(work->expObj, &sSceneSetup, 0);
    matrix = FieldExpObj_GetActorMatrixPtr(work->expObj, 0, 0);
    matrix->translation.x = FX32_CONST(512);
    matrix->translation.y = FX32_CONST(768);
    matrix->translation.z = FX32_CONST(-256);
    FieldExpObj_SetActorCulling(work->expObj, 0, 0, 1);
    FieldExpObj_SetActorHidden(work->expObj, 0, 0, FALSE);
    for (i = 0; i < NELEMS(sAnimations); i++) {
        anm = FieldExpObj_GetAnimInfo(work->expObj, 0, 0, i);
        FieldExpObjAnim_SetLooped(anm, FALSE);
        FieldExpObjAnim_SetPaused(anm, TRUE);
        FieldExpObj_SetAnim(work->expObj, 0, 0, i, FALSE);
    }
}

static void LeagueCenter_FreeScene(LeagueCenterGimmickWork *work) {
    FieldExpObj_FreeScene(work->expObj, 0);
}

static void LeagueCenter_StepAnimations(LeagueCenterGimmickWork *work) {
    FieldExpObj_StepAllAnimations(work->expObj);
}

// Plays the actor's animations from their first frame
static void LeagueCenter_PlayActor(FieldExpObjSystem *system, u16 actor) {
    FieldExpObjAnim *anm;
    s32 i;

    FieldExpObj_SetActorHidden(system, 0, actor, FALSE);
    for (i = 0; i < 3; i++) {
        anm = FieldExpObj_GetAnimInfo(system, 0, actor, i);
        FieldExpObj_SetAnim(system, 0, actor, i, TRUE);
        FieldExpObj_SetAnimFrame(system, 0, actor, i, 0);
        FieldExpObjAnim_SetLooped(anm, TRUE);
        FieldExpObjAnim_SetPaused(anm, FALSE);
    }
}
