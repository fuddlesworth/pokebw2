// The ROM names this file demo3d_exp_c_cruiser.c.
#include "types.h"
#include "app/ui/ui_scene.h"
#include "constants/arc.h"
#include "demo/demo_3d/demo_3d_engine.h"
#include "demo/demo_3d/demo_3d_exp.h"
#include "demo/demo_3d/demo_3d_graphic.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/gx.h"

// The Royal Unova's cruise's own part of its 3D demo, named after the ROM's "demo3d_exp_c_cruiser.c": a map of the
// bay on the lower screen, with a marker that follows the ship's course

// The marker moves every 100 frames of the camera's animation
#define POSITION_FRAMES 100
#define POSITION_COUNT 54

typedef struct {
    // The next of the marker's positions
    u8 position;
    UIObjResource objResource;
    CellActor *marker;
} Demo3DExpCCruiser;

static void Demo3DExpCCruiser_LoadBG(HeapID heapId);
static void Demo3DExpCCruiser_Init(Demo3DExp *exp);
static void Demo3DExpCCruiser_Main(Demo3DExp *exp);
static void Demo3DExpCCruiser_Exit(Demo3DExp *exp);

const Demo3DExpFuncs gDemo3DExpCCruiserFuncs = {
    Demo3DExpCCruiser_Init,
    Demo3DExpCCruiser_Main,
    Demo3DExpCCruiser_Exit,
};

static const CellActorPosition sDemo3DExpCCruiserPositions[POSITION_COUNT] = {
    { 120, 136 }, { 120, 132 }, { 120, 128 }, { 120, 124 }, { 120, 120 }, { 120, 116 }, { 120, 112 }, { 120, 108 },
    { 120, 104 }, { 120, 100 }, { 120, 96 },  { 120, 92 },  { 120, 88 },  { 120, 84 },  { 120, 80 },  { 120, 76 },
    { 120, 72 },  { 120, 68 },  { 120, 64 },  { 120, 60 },  { 120, 56 },  { 120, 52 },  { 120, 48 },  { 120, 44 },
    { 120, 40 },  { 124, 36 },  { 132, 36 },  { 136, 40 },  { 136, 44 },  { 136, 48 },  { 136, 52 },  { 136, 56 },
    { 136, 60 },  { 136, 64 },  { 136, 68 },  { 136, 72 },  { 136, 76 },  { 136, 80 },  { 136, 84 },  { 136, 88 },
    { 136, 92 },  { 136, 96 },  { 136, 100 }, { 136, 104 }, { 136, 110 }, { 136, 116 }, { 136, 122 }, { 136, 128 },
    { 136, 134 }, { 136, 140 }, { 136, 146 }, { 136, 152 }, { 136, 158 }, { 136, 164 },
};

static void Demo3DExpCCruiser_LoadBG(HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_TOWNMAP_GRA, heapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, 3, 4, 0, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 9, 6, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 18, 6, 0, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
}

static void Demo3DExpCCruiser_Init(Demo3DExp *exp) {
    Demo3DExpCCruiser *work =
        GFL_HeapAllocate(exp->heapId, sizeof(Demo3DExpCCruiser), TRUE, "demo3d_exp_c_cruiser.c", 179);
    UIObjResourceSetup setup;
    CellActorUnit *unit;

    exp->work = work;
    Demo3DExpCCruiser_LoadBG(exp->heapId);
    work->position = (Demo3DEngine_GetNowFrame(exp->engine) >> FX32_SHIFT) / POSITION_FRAMES;
    if (work->position >= POSITION_COUNT) {
        work->position = POSITION_COUNT - 1;
    }
    unit = Demo3DGraphic_GetCellActorUnit(exp->graphic);
    setup.vramType = 1;
    setup.flags = 0;
    setup.arcId = ARCID_TOWNMAP_GRA;
    setup.paletteFile = 4;
    setup.charFile = 10;
    setup.cellFile = 13;
    setup.animFile = 20;
    setup.paletteOffset = 0;
    setup.paletteStart = 0;
    setup.paletteCount = 1;
    UIObjResource_Load(&work->objResource, &setup, unit, exp->heapId);
    work->marker = UIObjResource_CreateActor(&work->objResource, unit, sDemo3DExpCCruiserPositions[work->position].x,
                                             sDemo3DExpCCruiserPositions[work->position].y, 0, exp->heapId);
    CellActor_SetVisible(work->marker, TRUE);
    CellActor_SetAutoAnim(work->marker, TRUE);
    GFL_BGSystemSetBGEnabled(6, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void Demo3DExpCCruiser_Main(Demo3DExp *exp) {
    Demo3DExpCCruiser *work = exp->work;
    int frame = Demo3DEngine_GetNowFrame(exp->engine) >> FX32_SHIFT;

    if (work->position < POSITION_COUNT && work->position * POSITION_FRAMES <= frame) {
        CellActor_SetSurfacePosition(work->marker, &sDemo3DExpCCruiserPositions[work->position], 1);
        work->position++;
        if (work->position == POSITION_COUNT) {
            CellActor_SetVisible(work->marker, FALSE);
        }
    }
}

static void Demo3DExpCCruiser_Exit(Demo3DExp *exp) {
    UIObjResource_Free(&((Demo3DExpCCruiser *)exp->work)->objResource);
    GFL_HeapFree(exp->work);
}
