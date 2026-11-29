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

struct WIFI_2D_MAP_OBJDRAWWK {
    const WIFI_2D_MAP_OBJWK *objWork;
    WIFI_2DCWK *drawWork;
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

struct WIFI_2D_MAP_OBJDRAWSYS {
    WIFI_2DCSYS *charSystem;
    WIFI_2D_MAP_OBJDRAWWK *wk;
    u16 num;
    u8 bgPriority;
    u8 vramType;
};

static s32 Wifi2DMap_OBJDrawWorkDrawPriCalculation(s16 y, u32 hero);
static BOOL Wifi2DMap_OBJDrawWorkCleanCheck(const WIFI_2D_MAP_OBJDRAWWK *wk);
static WIFI_2D_MAP_OBJDRAWWK *Wifi2DMap_OBJDrawSystemCleanWorkGet(WIFI_2D_MAP_OBJDRAWSYS *sys);
static u32 Wifi2DMap_OBJDrawWorkAnimTypeGet(const WIFI_2DCWK *drawWork, u32 status);
static void Wifi2DMap_OBJDrawWorkFrameMatrixGet(const WIFI_2D_MAP_OBJDRAWWK *wk, s16 *x, s16 *y);
static void Wifi2DMap_OBJDrawWorkAnimSet(WIFI_2D_MAP_OBJDRAWWK *wk, u32 anmType, u32 way);

// Whether an animation goes on from the frame it was left at when it starts again
static const u8 sWifi2DMap_OBJDrawAnimKeepFrame[WIFI_2DC_ANMNUM] = {
    FALSE, FALSE, TRUE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE, FALSE,
};

// The animation of each WF2DMAP_OBJST_*
static const u8 sWifi2DMap_OBJDrawStAnim[WIFI_2D_MAP_OBJST_NUMBER] = {
    WIFI_2DC_ANMWAY,       WIFI_2DC_ANMTURN,      WIFI_2DC_ANMWALK,     WIFI_2DC_ANMRUN,
    WIFI_2DC_ANMWAY,       WIFI_2DC_ANMWALLWALK,  WIFI_2DC_ANMSLOWWALK, WIFI_2DC_ANMHIGHWALK4,
    WIFI_2DC_ANMHIGHWALK2, WIFI_2DC_ANMHIGHWALK4, WIFI_2DC_ANMWALK,     WIFI_2DC_ANMSLOWWALK,
};

WIFI_2D_MAP_OBJDRAWSYS *Wifi2DMap_OBJDrawSystemInit(CellActorUnit *unit, void *unused, u32 objNumber, u32 characterId,
                                                    u32 moveType, u32 vramType, u32 heapId) {
    WIFI_2D_MAP_OBJDRAWSYS *sys;

    sys = GFL_HeapAllocate(heapId, sizeof(WIFI_2D_MAP_OBJDRAWSYS), TRUE, "wf2dmap_objdraw.c", 161);
    sys->charSystem = Wifi_2DC_SystemInit(unit, unused, objNumber, heapId);
    sys->num = objNumber;
    sys->wk = GFL_HeapAllocate(heapId, sizeof(WIFI_2D_MAP_OBJDRAWWK) * sys->num, TRUE, "wf2dmap_objdraw.c", 168);
    sys->bgPriority = WIFI_2D_MAP_OBJ_DRAW_BG_PRI;
    sys->vramType = vramType;
    Wifi_2DC_ResourceSet(sys->charSystem, characterId, sys->vramType, moveType, heapId);
    Wifi_2DC_ShadowResourceSet(sys->charSystem, sys->vramType, WIFI_2D_MAP_OBJ_DRAW_SHADOW_PRI, heapId);
    return sys;
}

void Wifi2DMap_OBJDrawSystemExit(WIFI_2D_MAP_OBJDRAWSYS *sys) {
    int i;

    for (i = 0; i < sys->num; i++) {
        if (Wifi2DMap_OBJDrawWorkCleanCheck(&sys->wk[i]) == FALSE) {
            Wifi2DMap_OBJDrawWorkDel(&sys->wk[i]);
        }
    }
    Wifi_2DC_ShadowResourceDel(sys->charSystem);
    Wifi2DMap_OBJDrawSystemAllResourceDel(sys);
    Wifi_2DC_SystemExit(sys->charSystem);
    GFL_HeapFree(sys->wk);
    GFL_HeapFree(sys);
}

void Wifi2DMap_OBJDrawSystemAllResourceDel(WIFI_2D_MAP_OBJDRAWSYS *sys) {
    Wifi_2DC_AllResourceDel(sys->charSystem);
}

void Wifi2DMap_OBJDrawSystemUnionResourceSet(WIFI_2D_MAP_OBJDRAWSYS *sys, u32 moveType, u32 heapId) {
    Wifi_2DC_UnionResourceSet(sys->charSystem, sys->vramType, moveType, 0, heapId);
}

WIFI_2D_MAP_OBJDRAWWK *Wifi2DMap_OBJDrawWorkNew(WIFI_2D_MAP_OBJDRAWSYS *sys, const WIFI_2D_MAP_OBJWK *objWork,
                                                BOOL hero, u32 heapId) {
    WIFI_2D_MAP_OBJDRAWWK *wk;
    WIFI_2DC_WKDATA data;

    wk = Wifi2DMap_OBJDrawSystemCleanWorkGet(sys);
    wk->status = Wifi2DMap_OBJWorkDataGet(objWork, WIFI_2D_MAP_OBJPM_ST);
    wk->way = Wifi2DMap_OBJWorkDataGet(objWork, WIFI_2D_MAP_OBJPM_WAY);
    wk->playId = Wifi2DMap_OBJWorkDataGet(objWork, WIFI_2D_MAP_OBJPM_PLID);
    wk->objWork = objWork;
    wk->hero = hero;
    wk->updata = TRUE;
    wk->lastAnimFrame = 0;
    wk->lastAnim = 0;

    data.x = Wifi2DMap_OBJWorkDataGet(objWork, WIFI_2D_MAP_OBJPM_X);
    data.y = Wifi2DMap_OBJWorkDataGet(objWork, WIFI_2D_MAP_OBJPM_Y);
    data.priority = Wifi2DMap_OBJDrawWorkDrawPriCalculation(data.y, wk->hero);
    data.bgPriority = sys->bgPriority;
    wk->drawWork = Wifi_2DC_WorkAdd(sys->charSystem, &data,
                                    Wifi2DMap_OBJWorkDataGet(objWork, WIFI_2D_MAP_OBJPM_CHARACTER), heapId);

    Wifi2DMap_OBJDrawWorkUpdata(wk);
    return wk;
}

void Wifi2DMap_OBJDrawWorkDel(WIFI_2D_MAP_OBJDRAWWK *wk) {
    Wifi_2DC_WorkDel(wk->drawWork);
    MI_CpuFill8(wk, 0, sizeof(WIFI_2D_MAP_OBJDRAWWK));
}

void Wifi2DMap_OBJDrawSystemUpdata(WIFI_2D_MAP_OBJDRAWSYS *sys) {
    int i;

    for (i = 0; i < sys->num; i++) {
        if (Wifi2DMap_OBJDrawWorkCleanCheck(&sys->wk[i]) == FALSE) {
            Wifi2DMap_OBJDrawWorkUpdata(&sys->wk[i]);
        }
    }
}

void Wifi2DMap_OBJDrawWorkUpdata(WIFI_2D_MAP_OBJDRAWWK *wk) {
    s32 status;
    s32 way;
    s16 frame;
    s16 x;
    s16 y;
    u16 priority;

    if (wk->updata) {
        status = Wifi2DMap_OBJWorkDataGet(wk->objWork, WIFI_2D_MAP_OBJPM_ST);
        way = Wifi2DMap_OBJWorkDataGet(wk->objWork, WIFI_2D_MAP_OBJPM_WAY);
        frame = Wifi2DMap_OBJWorkDataGet(wk->objWork, WIFI_2D_MAP_OBJPM_FRAME);

        if (wk->status != status || wk->way != way || frame == 0) {
            wk->status = status;
            wk->way = way;
            Wifi2DMap_OBJDrawWorkAnimSet(wk, Wifi2DMap_OBJDrawWorkAnimTypeGet(wk->drawWork, status), way);
        }

        Wifi2DMap_OBJDrawWorkFrameMatrixGet(wk, &x, &y);
        Wifi_2DC_WorkMatrixSet(wk->drawWork, x, y);
        priority = Wifi2DMap_OBJDrawWorkDrawPriCalculation(y, wk->hero);
        Wifi_2DC_WorkDrawPriSet(wk->drawWork, priority);
        Wifi_2DC_WorkPatAnimMain(wk->drawWork);
    }
}

void Wifi2DMap_OBJDrawWorkUpdataFlagSet(WIFI_2D_MAP_OBJDRAWWK *wk, BOOL flag) {
    wk->updata = flag;
}

void Wifi2DMap_OBJDrawWorkSpinAnimStart(WIFI_2D_MAP_OBJDRAWWK *wk) {
    Wifi2DMap_OBJDrawWorkAnimSet(wk, WIFI_2DC_ANMROTA, wk->way);
}

void Wifi2DMap_OBJDrawWorkSpinAnimMain(WIFI_2D_MAP_OBJDRAWWK *wk) {
    Wifi_2DC_WorkPatAnimMain(wk->drawWork);
}

void Wifi2DMap_OBJDrawWorkSpinAnimEnd(WIFI_2D_MAP_OBJDRAWWK *wk) {
    Wifi2DMap_OBJDrawWorkAnimSet(wk, Wifi2DMap_OBJDrawWorkAnimTypeGet(wk->drawWork, wk->status), wk->way);
    Wifi2DMap_OBJDrawWorkUpdata(wk);
}

void Wifi2DMap_OBJDrawWorkMatrixSet(WIFI_2D_MAP_OBJDRAWWK *wk, WIFI_2D_MAP_POSITION pos) {
    Wifi_2DC_WorkMatrixSet(wk->drawWork, pos.x, pos.y);
}

BOOL Wifi2DMap_OBJDrawWorkDrawFlagGet(const WIFI_2D_MAP_OBJDRAWWK *wk) {
    return Wifi_2DC_WorkDrawFlagGet(wk->drawWork);
}

void Wifi2DMap_OBJDrawWorkDrawFlagSet(WIFI_2D_MAP_OBJDRAWWK *wk, BOOL flag) {
    Wifi_2DC_WorkDrawFlagSet(wk->drawWork, flag);
}

void Wifi2DMap_OBJDrawWorkShadowDrawFlagSet(WIFI_2D_MAP_OBJDRAWWK *wk, BOOL flag) {
    Wifi_2DC_WorkShadowDrawFlagSet(wk->drawWork, flag);
}

u32 Wifi2DMap_OBJDrawWorkDrawPriGet(const WIFI_2D_MAP_OBJDRAWWK *wk) {
    return Wifi_2DC_WorkDrawPriGet(wk->drawWork);
}

void Wifi2DMap_OBJDrawWorkWaySet(WIFI_2D_MAP_OBJDRAWWK *wk, u32 way) {
    Wifi2DMap_OBJDrawWorkAnimSet(wk, WIFI_2DC_ANMWAY, way);
    Wifi_2DC_WorkPatAnimMain(wk->drawWork);
}

// Objects lower on the map are in front
static s32 Wifi2DMap_OBJDrawWorkDrawPriCalculation(s16 y, u32 hero) {
    if (hero == TRUE) {
        return WIFI_2D_MAP_OBJ_DRAW_PRI_HERO - y / 4;
    }
    return WIFI_2D_MAP_OBJ_DRAW_PRI_OTHER - y / 4;
}

void Wifi2DMap_OBJDrawWorkShadowMatrixSet(WIFI_2D_MAP_OBJDRAWWK *wk, WIFI_2D_MAP_POSITION pos) {
    Wifi_2DC_WorkShadowMatrixSet(wk->drawWork, pos.x, pos.y);
}

static BOOL Wifi2DMap_OBJDrawWorkCleanCheck(const WIFI_2D_MAP_OBJDRAWWK *wk) {
    if (wk->drawWork == NULL) {
        return TRUE;
    }
    return FALSE;
}

static WIFI_2D_MAP_OBJDRAWWK *Wifi2DMap_OBJDrawSystemCleanWorkGet(WIFI_2D_MAP_OBJDRAWSYS *sys) {
    int i;

    for (i = 0; i < sys->num; i++) {
        if (Wifi2DMap_OBJDrawWorkCleanCheck(&sys->wk[i]) == TRUE) {
            return &sys->wk[i];
        }
    }
    return NULL;
}

static u32 Wifi2DMap_OBJDrawWorkAnimTypeGet(const WIFI_2DCWK *drawWork, u32 status) {
    if (Wifi_2DC_WorkMoveTypeGet(drawWork) == WIFI_2DC_MOVETURN) {
        return WIFI_2DC_ANMWAY;
    }
    return sWifi2DMap_OBJDrawStAnim[status];
}

static void Wifi2DMap_OBJDrawWorkFrameMatrixGet(const WIFI_2D_MAP_OBJDRAWWK *wk, s16 *x, s16 *y) {
    WIFI_2D_MAP_POSITION pos;

    pos = Wifi2DMap_OBJWorkFrameMatrixGet(wk->objWork);
    *x = pos.x;
    *y = pos.y;
}

static void Wifi2DMap_OBJDrawWorkAnimSet(WIFI_2D_MAP_OBJDRAWWK *wk, u32 anmType, u32 way) {
    u16 frame;
    u16 lastAnim;

    frame = Wifi_2DC_WorkAnimFrameGet(wk->drawWork);
    lastAnim = Wifi_2DC_WorkAnimTypeGet(wk->drawWork);
    Wifi_2DC_WorkPatAnimStart(wk->drawWork, anmType, way);

    if (lastAnim != anmType) {
        if (sWifi2DMap_OBJDrawAnimKeepFrame[anmType] == TRUE) {
            if (wk->lastAnim == anmType) {
                Wifi_2DC_WorkAnimFrameSet(wk->drawWork, wk->lastAnimFrame);
            }
        }
        if (sWifi2DMap_OBJDrawAnimKeepFrame[lastAnim] == TRUE) {
            wk->lastAnim = lastAnim;
            wk->lastAnimFrame = frame;
        }
    }
}
