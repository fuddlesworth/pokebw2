// The ROM names this file wf2dmap_objdraw.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "wifi/2d_map/2d_map_character.h"
#include "wifi/2d_map/2d_map_common.h"
#include "wifi/2d_map/2d_map_obj.h"
#include "wifi/2d_map/2d_map_obj_draw.h"

// Draws the objects of the Wi-Fi Club's 2D map, named after the ROM's "wf2dmap_objdraw.c"

#define WIFI_2D_MAP_OBJ_DRAW_BG_PRI 2
#define WIFI_2D_MAP_OBJ_DRAW_SHADOW_PRI 0xff

// The priority of an object at the top of the map. The player's own character is in front of the others on its row
#define WIFI_2D_MAP_OBJ_DRAW_PRI_HERO 250
#define WIFI_2D_MAP_OBJ_DRAW_PRI_OTHER 251

struct Wifi2DMapOBJDrawWork {
    const Wifi2DMapOBJWork *objWork;
    Wifi2DCharacterWork *drawWork;
    // What the object did when its animation was last set
    u16 status;
    u16 way;
    u16 playId;
    // The frame the last animation that keeps its frame was left at, and that animation
    u16 lastAnimFrame;
    u16 lastAnim;
    u8 hero;
    u8 updata;
};

struct Wifi2DMapOBJDrawSystem {
    Wifi2DCharacterSystem *charSystem;
    Wifi2DMapOBJDrawWork *work;
    u16 num;
    u8 bgPriority;
    u8 vramType;
};

static s32 Wifi2DMap_OBJDrawWorkDrawPriCalculation(s16 y, u32 hero);
static BOOL Wifi2DMap_OBJDrawWorkCleanCheck(const Wifi2DMapOBJDrawWork *work);
static Wifi2DMapOBJDrawWork *Wifi2DMap_OBJDrawSystemCleanWorkGet(Wifi2DMapOBJDrawSystem *sys);
static u32 Wifi2DMap_OBJDrawWorkAnimTypeGet(const Wifi2DCharacterWork *drawWork, u32 status);
static void Wifi2DMap_OBJDrawWorkFrameMatrixGet(const Wifi2DMapOBJDrawWork *work, s16 *x, s16 *y);
static void Wifi2DMap_OBJDrawWorkAnimSet(Wifi2DMapOBJDrawWork *work, u32 animType, u32 way);

// Whether an animation goes on from the frame it was left at when it starts again
static const u8 sWifi2DMap_OBJDrawAnimKeepFrame[WIFI_2D_CHARACTER_ANIM_COUNT] = {
    FALSE, FALSE, TRUE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE, FALSE,
};

// The animation of each WF2DMAP_OBJST_*
static const u8 sWifi2DMap_OBJDrawStAnim[WIFI_2D_MAP_OBJST_NUMBER] = {
    WIFI_2D_CHARACTER_ANIM_WAY,     WIFI_2D_CHARACTER_ANMTURN,      WIFI_2D_CHARACTER_ANMWALK,
    WIFI_2D_CHARACTER_ANIM_RUN,     WIFI_2D_CHARACTER_ANIM_WAY,     WIFI_2D_CHARACTER_ANMWALLWALK,
    WIFI_2D_CHARACTER_ANMSLOWWALK,  WIFI_2D_CHARACTER_ANMHIGHWALK4, WIFI_2D_CHARACTER_ANMHIGHWALK2,
    WIFI_2D_CHARACTER_ANMHIGHWALK4, WIFI_2D_CHARACTER_ANMWALK,      WIFI_2D_CHARACTER_ANMSLOWWALK,
};

Wifi2DMapOBJDrawSystem *Wifi2DMap_OBJDrawSystemInit(CellActorUnit *unit, void *unused, u32 objNumber, u32 characterId,
                                                    u32 moveType, u32 vramType, u32 heapId) {
    Wifi2DMapOBJDrawSystem *sys;

    sys = GFL_HeapAllocate(heapId, sizeof(Wifi2DMapOBJDrawSystem), TRUE, "wf2dmap_objdraw.c", 161);
    sys->charSystem = Wifi2DCharacter_SystemInit(unit, unused, objNumber, heapId);
    sys->num = objNumber;
    sys->work = GFL_HeapAllocate(heapId, sizeof(Wifi2DMapOBJDrawWork) * sys->num, TRUE, "wf2dmap_objdraw.c", 168);
    sys->bgPriority = WIFI_2D_MAP_OBJ_DRAW_BG_PRI;
    sys->vramType = vramType;
    Wifi2DCharacter_ResourceSet(sys->charSystem, characterId, sys->vramType, moveType, heapId);
    Wifi2DCharacter_ShadowResourceSet(sys->charSystem, sys->vramType, WIFI_2D_MAP_OBJ_DRAW_SHADOW_PRI, heapId);
    return sys;
}

void Wifi2DMap_OBJDrawSystemExit(Wifi2DMapOBJDrawSystem *sys) {
    int i;

    for (i = 0; i < sys->num; i++) {
        if (Wifi2DMap_OBJDrawWorkCleanCheck(&sys->work[i]) == FALSE) {
            Wifi2DMap_OBJDrawWorkDel(&sys->work[i]);
        }
    }
    Wifi2DCharacter_ShadowResourceDelete(sys->charSystem);
    Wifi2DMap_OBJDrawSystemAllResourceDel(sys);
    Wifi2DCharacter_SystemExit(sys->charSystem);
    GFL_HeapFree(sys->work);
    GFL_HeapFree(sys);
}

void Wifi2DMap_OBJDrawSystemAllResourceDel(Wifi2DMapOBJDrawSystem *sys) {
    Wifi2DCharacter_AllResourceDelete(sys->charSystem);
}

void Wifi2DMap_OBJDrawSystemUnionResourceSet(Wifi2DMapOBJDrawSystem *sys, u32 moveType, u32 heapId) {
    Wifi2DCharacter_UnionResourceSet(sys->charSystem, sys->vramType, moveType, 0, heapId);
}

Wifi2DMapOBJDrawWork *Wifi2DMap_OBJDrawWorkNew(Wifi2DMapOBJDrawSystem *sys, const Wifi2DMapOBJWork *objWork, BOOL hero,
                                               u32 heapId) {
    Wifi2DMapOBJDrawWork *work;
    Wifi2DCharacterWorkData data;

    work = Wifi2DMap_OBJDrawSystemCleanWorkGet(sys);
    work->status = Wifi2DMap_OBJWorkDataGet(objWork, WIFI_2D_MAP_OBJPM_ST);
    work->way = Wifi2DMap_OBJWorkDataGet(objWork, WIFI_2D_MAP_OBJPM_WAY);
    work->playId = Wifi2DMap_OBJWorkDataGet(objWork, WIFI_2D_MAP_OBJPM_PLID);
    work->objWork = objWork;
    work->hero = hero;
    work->updata = TRUE;
    work->lastAnimFrame = 0;
    work->lastAnim = 0;

    data.x = Wifi2DMap_OBJWorkDataGet(objWork, WIFI_2D_MAP_OBJPM_X);
    data.y = Wifi2DMap_OBJWorkDataGet(objWork, WIFI_2D_MAP_OBJPM_Y);
    data.priority = Wifi2DMap_OBJDrawWorkDrawPriCalculation(data.y, work->hero);
    data.bgPriority = sys->bgPriority;
    work->drawWork = Wifi2DCharacter_WorkAdd(sys->charSystem, &data,
                                             Wifi2DMap_OBJWorkDataGet(objWork, WIFI_2D_MAP_OBJPM_CHARACTER), heapId);

    Wifi2DMap_OBJDrawWorkUpdata(work);
    return work;
}

void Wifi2DMap_OBJDrawWorkDel(Wifi2DMapOBJDrawWork *work) {
    Wifi2DCharacter_WorkDelete(work->drawWork);
    MI_CpuFill8(work, 0, sizeof(Wifi2DMapOBJDrawWork));
}

void Wifi2DMap_OBJDrawSystemUpdata(Wifi2DMapOBJDrawSystem *sys) {
    int i;

    for (i = 0; i < sys->num; i++) {
        if (Wifi2DMap_OBJDrawWorkCleanCheck(&sys->work[i]) == FALSE) {
            Wifi2DMap_OBJDrawWorkUpdata(&sys->work[i]);
        }
    }
}

void Wifi2DMap_OBJDrawWorkUpdata(Wifi2DMapOBJDrawWork *work) {
    s32 status;
    s32 way;
    s16 frame;
    s16 x;
    s16 y;
    u16 priority;

    if (work->updata) {
        status = Wifi2DMap_OBJWorkDataGet(work->objWork, WIFI_2D_MAP_OBJPM_ST);
        way = Wifi2DMap_OBJWorkDataGet(work->objWork, WIFI_2D_MAP_OBJPM_WAY);
        frame = Wifi2DMap_OBJWorkDataGet(work->objWork, WIFI_2D_MAP_OBJPM_FRAME);

        if (work->status != status || work->way != way || frame == 0) {
            work->status = status;
            work->way = way;
            Wifi2DMap_OBJDrawWorkAnimSet(work, Wifi2DMap_OBJDrawWorkAnimTypeGet(work->drawWork, status), way);
        }

        Wifi2DMap_OBJDrawWorkFrameMatrixGet(work, &x, &y);
        Wifi2DCharacter_WorkMatrixSet(work->drawWork, x, y);
        priority = Wifi2DMap_OBJDrawWorkDrawPriCalculation(y, work->hero);
        Wifi2DCharacter_WorkDrawPriSet(work->drawWork, priority);
        Wifi2DCharacter_WorkPatAnimMain(work->drawWork);
    }
}

void Wifi2DMap_OBJDrawWorkUpdataFlagSet(Wifi2DMapOBJDrawWork *work, BOOL flag) {
    work->updata = flag;
}

void Wifi2DMap_OBJDrawWorkSpinAnimStart(Wifi2DMapOBJDrawWork *work) {
    Wifi2DMap_OBJDrawWorkAnimSet(work, WIFI_2D_CHARACTER_ANMROTA, work->way);
}

void Wifi2DMap_OBJDrawWorkSpinAnimMain(Wifi2DMapOBJDrawWork *work) {
    Wifi2DCharacter_WorkPatAnimMain(work->drawWork);
}

void Wifi2DMap_OBJDrawWorkSpinAnimEnd(Wifi2DMapOBJDrawWork *work) {
    Wifi2DMap_OBJDrawWorkAnimSet(work, Wifi2DMap_OBJDrawWorkAnimTypeGet(work->drawWork, work->status), work->way);
    Wifi2DMap_OBJDrawWorkUpdata(work);
}

void Wifi2DMap_OBJDrawWorkMatrixSet(Wifi2DMapOBJDrawWork *work, Wifi2DMapPosition pos) {
    Wifi2DCharacter_WorkMatrixSet(work->drawWork, pos.x, pos.y);
}

BOOL Wifi2DMap_OBJDrawWorkDrawFlagGet(const Wifi2DMapOBJDrawWork *work) {
    return Wifi2DCharacter_WorkDrawFlagGet(work->drawWork);
}

void Wifi2DMap_OBJDrawWorkDrawFlagSet(Wifi2DMapOBJDrawWork *work, BOOL flag) {
    Wifi2DCharacter_WorkDrawFlagSet(work->drawWork, flag);
}

void Wifi2DMap_OBJDrawWorkShadowDrawFlagSet(Wifi2DMapOBJDrawWork *work, BOOL flag) {
    Wifi2DCharacter_WorkShadowDrawFlagSet(work->drawWork, flag);
}

u32 Wifi2DMap_OBJDrawWorkDrawPriGet(const Wifi2DMapOBJDrawWork *work) {
    return Wifi2DCharacter_WorkDrawPriGet(work->drawWork);
}

void Wifi2DMap_OBJDrawWorkWaySet(Wifi2DMapOBJDrawWork *work, u32 way) {
    Wifi2DMap_OBJDrawWorkAnimSet(work, WIFI_2D_CHARACTER_ANIM_WAY, way);
    Wifi2DCharacter_WorkPatAnimMain(work->drawWork);
}

// Objects lower on the map are in front
static s32 Wifi2DMap_OBJDrawWorkDrawPriCalculation(s16 y, u32 hero) {
    if (hero == TRUE) {
        return WIFI_2D_MAP_OBJ_DRAW_PRI_HERO - y / 4;
    }
    return WIFI_2D_MAP_OBJ_DRAW_PRI_OTHER - y / 4;
}

void Wifi2DMap_OBJDrawWorkShadowMatrixSet(Wifi2DMapOBJDrawWork *work, Wifi2DMapPosition pos) {
    Wifi2DCharacter_WorkShadowMatrixSet(work->drawWork, pos.x, pos.y);
}

static BOOL Wifi2DMap_OBJDrawWorkCleanCheck(const Wifi2DMapOBJDrawWork *work) {
    if (work->drawWork == NULL) {
        return TRUE;
    }
    return FALSE;
}

static Wifi2DMapOBJDrawWork *Wifi2DMap_OBJDrawSystemCleanWorkGet(Wifi2DMapOBJDrawSystem *sys) {
    int i;

    for (i = 0; i < sys->num; i++) {
        if (Wifi2DMap_OBJDrawWorkCleanCheck(&sys->work[i]) == TRUE) {
            return &sys->work[i];
        }
    }
    return NULL;
}

static u32 Wifi2DMap_OBJDrawWorkAnimTypeGet(const Wifi2DCharacterWork *drawWork, u32 status) {
    if (Wifi2DCharacter_WorkMoveTypeGet(drawWork) == WIFI_2D_CHARACTER_MOVETURN) {
        return WIFI_2D_CHARACTER_ANIM_WAY;
    }
    return sWifi2DMap_OBJDrawStAnim[status];
}

static void Wifi2DMap_OBJDrawWorkFrameMatrixGet(const Wifi2DMapOBJDrawWork *work, s16 *x, s16 *y) {
    Wifi2DMapPosition pos;

    pos = Wifi2DMap_OBJWorkFrameMatrixGet(work->objWork);
    *x = pos.x;
    *y = pos.y;
}

static void Wifi2DMap_OBJDrawWorkAnimSet(Wifi2DMapOBJDrawWork *work, u32 animType, u32 way) {
    u16 frame;
    u16 lastAnim;

    frame = Wifi2DCharacter_WorkAnimFrameGet(work->drawWork);
    lastAnim = Wifi2DCharacter_WorkAnimTypeGet(work->drawWork);
    Wifi2DCharacter_WorkPatAnimStart(work->drawWork, animType, way);

    if (lastAnim != animType) {
        if (sWifi2DMap_OBJDrawAnimKeepFrame[animType] == TRUE) {
            if (work->lastAnim == animType) {
                Wifi2DCharacter_WorkAnimFrameSet(work->drawWork, work->lastAnimFrame);
            }
        }
        if (sWifi2DMap_OBJDrawAnimKeepFrame[lastAnim] == TRUE) {
            work->lastAnim = lastAnim;
            work->lastAnimFrame = frame;
        }
    }
}
