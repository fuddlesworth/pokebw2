// The ROM names this file wf2dmap_obj.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "wifi/2d_map/2d_map_common.h"
#include "wifi/2d_map/2d_map_obj.h"

// The objects of the Wi-Fi Club's 2D map, named after the ROM's "wf2dmap_obj.c"

struct WIFI_2D_MAP_OBJWK {
    BOOL used;
    WIFI_2D_MAP_POSITION pos;
    WIFI_2D_MAP_POSITION lastPos;
    u16 playId;
    u16 characterId;
    u16 frame;
    u16 endFrame;
    u8 way;
    u8 status;
    u16 statusFrame;
};

struct WIFI_2D_MAP_OBJSYS {
    WIFI_2D_MAP_OBJWK *work;
    u32 num;
};

typedef struct {
    s8 x;
    s8 y;
} WIFI_2D_MAP_OBJWAYPOS;

static WIFI_2D_MAP_OBJWK *Wifi2DMap_OBJSystemCleanWorkGet(WIFI_2D_MAP_OBJSYS *sys);
static void Wifi2DMap_OBJWorkCommandSet(WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_ACTCMD *actor);
static void Wifi2DMap_OBJWorkMain(WIFI_2D_MAP_OBJWK *work);
static void Wifi2DMap_OBJWorkStInit_None(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_Turn(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_Walk(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_Run(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_Busy(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_WallWalk(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_SlowWalk(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_Walk4(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_StayWalk2(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_StayWalk4(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_StayWalk8(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_StayWalk16(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way);
static BOOL Wifi2DMap_OBJWorkStMain_None(WIFI_2D_MAP_OBJWK *work);
static BOOL Wifi2DMap_OBJWorkStMain_Turn(WIFI_2D_MAP_OBJWK *work);
static BOOL Wifi2DMap_OBJWorkStMain_Walk(WIFI_2D_MAP_OBJWK *work);
static BOOL Wifi2DMap_OBJWorkStMain_Run(WIFI_2D_MAP_OBJWK *work);
static BOOL Wifi2DMap_OBJWorkStMain_Busy(WIFI_2D_MAP_OBJWK *work);
static BOOL Wifi2DMap_OBJWorkStMain_WallWalk(WIFI_2D_MAP_OBJWK *work);
static BOOL Wifi2DMap_OBJWorkStMain_StayWalk(WIFI_2D_MAP_OBJWK *work);
static WIFI_2D_MAP_POSITION Wifi2DMap_OBJWayPositionGet(WIFI_2D_MAP_POSITION pos, u32 way);
static BOOL Wifi2DMap_OBJWorkFrameCount(WIFI_2D_MAP_OBJWK *work);
static void Wifi2DMap_OBJWorkStEnd(WIFI_2D_MAP_OBJWK *work);

static const u8 sWifi2DMap_OBJRetWay[WIFI_2D_MAP_WAY_NUMBER] = {
    WIFI_2D_MAP_WAY_DOWN,
    WIFI_2D_MAP_WAY_UP,
    WIFI_2D_MAP_WAY_RIGHT,
    WIFI_2D_MAP_WAY_LEFT,
};

static const WIFI_2D_MAP_OBJWAYPOS sWifi2DMap_OBJWayPosition[WIFI_2D_MAP_WAY_NUMBER] = {
    { 0, -WIFI_2D_MAP_GRID_SIZE },
    { 0, WIFI_2D_MAP_GRID_SIZE },
    { -WIFI_2D_MAP_GRID_SIZE, 0 },
    { WIFI_2D_MAP_GRID_SIZE, 0 },
};

static void (*const sWifi2DMap_OBJStInitFuncs[WIFI_2D_MAP_OBJST_NUMBER])(WIFI_2D_MAP_OBJWK *work,
                                                                         WIFI_2D_MAP_POSITION pos, u32 way) = {
    Wifi2DMap_OBJWorkStInit_None,      Wifi2DMap_OBJWorkStInit_Turn,      Wifi2DMap_OBJWorkStInit_Walk,
    Wifi2DMap_OBJWorkStInit_Run,       Wifi2DMap_OBJWorkStInit_Busy,      Wifi2DMap_OBJWorkStInit_WallWalk,
    Wifi2DMap_OBJWorkStInit_SlowWalk,  Wifi2DMap_OBJWorkStInit_Walk4,     Wifi2DMap_OBJWorkStInit_StayWalk2,
    Wifi2DMap_OBJWorkStInit_StayWalk4, Wifi2DMap_OBJWorkStInit_StayWalk8, Wifi2DMap_OBJWorkStInit_StayWalk16,
};

// Each returns TRUE when the state is over
static BOOL (*const sWifi2DMap_OBJStMainFuncs[WIFI_2D_MAP_OBJST_NUMBER])(WIFI_2D_MAP_OBJWK *work) = {
    Wifi2DMap_OBJWorkStMain_None,     Wifi2DMap_OBJWorkStMain_Turn,     Wifi2DMap_OBJWorkStMain_Walk,
    Wifi2DMap_OBJWorkStMain_Run,      Wifi2DMap_OBJWorkStMain_Busy,     Wifi2DMap_OBJWorkStMain_WallWalk,
    Wifi2DMap_OBJWorkStMain_Walk,     Wifi2DMap_OBJWorkStMain_Walk,     Wifi2DMap_OBJWorkStMain_StayWalk,
    Wifi2DMap_OBJWorkStMain_StayWalk, Wifi2DMap_OBJWorkStMain_StayWalk, Wifi2DMap_OBJWorkStMain_StayWalk,
};

WIFI_2D_MAP_OBJSYS *Wifi2DMap_OBJSystemInit(u32 objNumber, u32 heapId) {
    WIFI_2D_MAP_OBJSYS *sys;

    sys = GFL_HeapAllocate(heapId, sizeof(WIFI_2D_MAP_OBJSYS), TRUE, "wf2dmap_obj.c", 128);
    sys->num = objNumber;
    sys->work = GFL_HeapAllocate(heapId, sizeof(WIFI_2D_MAP_OBJWK) * sys->num, TRUE, "wf2dmap_obj.c", 133);
    return sys;
}

void Wifi2DMap_OBJSystemExit(WIFI_2D_MAP_OBJSYS *sys) {
    GFL_HeapFree(sys->work);
    GFL_HeapFree(sys);
}

void Wifi2DMap_OBJSystemCommandSet(WIFI_2D_MAP_OBJSYS *sys, const WIFI_2D_MAP_ACTCMD *actor) {
    WIFI_2D_MAP_OBJWK *work;

    work = Wifi2DMap_OBJWorkGet(sys, actor->playId);
    Wifi2DMap_OBJWorkCommandSet(work, actor);
}

void Wifi2DMap_OBJSystemMain(WIFI_2D_MAP_OBJSYS *sys) {
    u32 i;
    u32 num;
    WIFI_2D_MAP_OBJWK *work;

    num = Wifi2DMap_OBJSystemObjNumberGet(sys);
    for (i = 0; i < num; i++) {
        work = Wifi2DMap_OBJWorkIdxGet(sys, i);
        if (work != NULL) {
            Wifi2DMap_OBJWorkMain(work);
        }
    }
}

u32 Wifi2DMap_OBJSystemObjNumberGet(const WIFI_2D_MAP_OBJSYS *sys) {
    return sys->num;
}

WIFI_2D_MAP_OBJWK *Wifi2DMap_OBJWorkNew(WIFI_2D_MAP_OBJSYS *sys, const WIFI_2D_MAP_OBJDATA *data) {
    WIFI_2D_MAP_OBJWK *work;

    work = Wifi2DMap_OBJSystemCleanWorkGet(sys);
    work->pos.x = data->x;
    work->pos.y = data->y;
    work->lastPos.x = data->x;
    work->lastPos.y = data->y;
    work->playId = data->playId;
    work->status = data->status;
    work->way = data->way;
    work->characterId = data->characterId;
    work->used = TRUE;
    return work;
}

void Wifi2DMap_OBJWorkDel(WIFI_2D_MAP_OBJWK *work) {
    MI_CpuFill8(work, 0, sizeof(WIFI_2D_MAP_OBJWK));
}

WIFI_2D_MAP_OBJWK *Wifi2DMap_OBJWorkGet(WIFI_2D_MAP_OBJSYS *sys, u16 playId) {
    int i;

    for (i = 0; i < sys->num; i++) {
        if (sys->work[i].used == TRUE) {
            if (sys->work[i].playId == playId) {
                return &sys->work[i];
            }
        }
    }
    return NULL;
}

WIFI_2D_MAP_OBJWK *Wifi2DMap_OBJWorkIdxGet(WIFI_2D_MAP_OBJSYS *sys, u16 index) {
    if (sys->work[index].used == TRUE) {
        return &sys->work[index];
    }
    return NULL;
}

const WIFI_2D_MAP_OBJWK *Wifi2DMap_OBJWorkConstGet(const WIFI_2D_MAP_OBJSYS *sys, u16 playId) {
    return Wifi2DMap_OBJWorkGet((WIFI_2D_MAP_OBJSYS *)sys, playId);
}

const WIFI_2D_MAP_OBJWK *Wifi2DMap_OBJWorkConstIdxGet(const WIFI_2D_MAP_OBJSYS *sys, u16 index) {
    return Wifi2DMap_OBJWorkIdxGet((WIFI_2D_MAP_OBJSYS *)sys, index);
}

s32 Wifi2DMap_OBJWorkDataGet(const WIFI_2D_MAP_OBJWK *work, u32 id) {
    s32 data;

    switch (id) {
    case WIFI_2D_MAP_OBJPM_X:
        data = work->pos.x;
        break;
    case WIFI_2D_MAP_OBJPM_Y:
        data = work->pos.y;
        break;
    case WIFI_2D_MAP_OBJPM_LX:
        data = work->lastPos.x;
        break;
    case WIFI_2D_MAP_OBJPM_LY:
        data = work->lastPos.y;
        break;
    case WIFI_2D_MAP_OBJPM_PLID:
        data = work->playId;
        break;
    case WIFI_2D_MAP_OBJPM_ST:
        data = work->status;
        break;
    case WIFI_2D_MAP_OBJPM_WAY:
        data = work->way;
        break;
    case WIFI_2D_MAP_OBJPM_CHARACTER:
        data = work->characterId;
        break;
    case WIFI_2D_MAP_OBJPM_FRAME:
        data = work->frame;
        break;
    case WIFI_2D_MAP_OBJPM_ENDFRAME:
        data = work->endFrame;
        break;
    case WIFI_2D_MAP_OBJPM_STFRAME:
        data = work->statusFrame;
        break;
    }
    return data;
}

void Wifi2DMap_OBJWorkDataSet(WIFI_2D_MAP_OBJWK *work, u32 id, s32 data) {
    switch (id) {
    case WIFI_2D_MAP_OBJPM_X:
        work->pos.x = data;
        break;
    case WIFI_2D_MAP_OBJPM_Y:
        work->pos.y = data;
        break;
    case WIFI_2D_MAP_OBJPM_LX:
        work->lastPos.x = data;
        break;
    case WIFI_2D_MAP_OBJPM_LY:
        work->lastPos.y = data;
        break;
    case WIFI_2D_MAP_OBJPM_PLID:
        work->playId = data;
        break;
    case WIFI_2D_MAP_OBJPM_ST:
        work->status = data;
        break;
    case WIFI_2D_MAP_OBJPM_WAY:
        work->way = data;
        break;
    case WIFI_2D_MAP_OBJPM_CHARACTER:
        work->characterId = data;
        break;
    case WIFI_2D_MAP_OBJPM_FRAME:
        work->frame = data;
        break;
    case WIFI_2D_MAP_OBJPM_ENDFRAME:
        work->endFrame = data;
        break;
    case WIFI_2D_MAP_OBJPM_STFRAME:
        work->statusFrame = data;
        break;
    }
}

WIFI_2D_MAP_POSITION Wifi2DMap_OBJToolWayPositionGet(WIFI_2D_MAP_POSITION pos, u32 way) {
    pos.x += sWifi2DMap_OBJWayPosition[way].x;
    pos.y += sWifi2DMap_OBJWayPosition[way].y;
    return pos;
}

u32 Wifi2DMap_OBJToolRetWayGet(u32 way) {
    return sWifi2DMap_OBJRetWay[way];
}

static WIFI_2D_MAP_OBJWK *Wifi2DMap_OBJSystemCleanWorkGet(WIFI_2D_MAP_OBJSYS *sys) {
    int i;

    for (i = 0; i < sys->num; i++) {
        if (sys->work[i].used == FALSE) {
            return &sys->work[i];
        }
    }
    return NULL;
}

WIFI_2D_MAP_POSITION Wifi2DMap_OBJWorkMatrixGet(const WIFI_2D_MAP_OBJWK *work) {
    return work->pos;
}

WIFI_2D_MAP_POSITION Wifi2DMap_OBJWorkLastMatrixGet(const WIFI_2D_MAP_OBJWK *work) {
    return work->lastPos;
}

WIFI_2D_MAP_POSITION Wifi2DMap_OBJWorkFrameMatrixGet(const WIFI_2D_MAP_OBJWK *work) {
    WIFI_2D_MAP_POSITION pos;
    WIFI_2D_MAP_POSITION lastPos;
    s32 frame;
    s32 endFrame;

    frame = Wifi2DMap_OBJWorkDataGet(work, WIFI_2D_MAP_OBJPM_FRAME);
    endFrame = Wifi2DMap_OBJWorkDataGet(work, WIFI_2D_MAP_OBJPM_ENDFRAME);
    pos = Wifi2DMap_OBJWorkMatrixGet(work);
    lastPos = Wifi2DMap_OBJWorkLastMatrixGet(work);

    pos.x -= lastPos.x;
    pos.y -= lastPos.y;
    if (frame > 0) {
        pos.x = (frame * pos.x) / endFrame;
        pos.y = (frame * pos.y) / endFrame;
    } else {
        pos.x = 0;
        pos.y = 0;
    }
    pos.x += lastPos.x;
    pos.y += lastPos.y;
    return pos;
}

void Wifi2DMap_OBJWorkMatrixSet(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos) {
    work->pos = pos;
}

void Wifi2DMap_OBJWorkLastMatrixSet(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos) {
    work->lastPos = pos;
}

const WIFI_2D_MAP_OBJWK *Wifi2DMap_OBJSystemHitCheck(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_OBJSYS *sys,
                                                     u32 way) {
    WIFI_2D_MAP_POSITION pos;
    WIFI_2D_MAP_POSITION objPosition;
    const WIFI_2D_MAP_OBJWK *obj;
    u32 num;
    s32 playId;
    s32 objPlayId;
    int i;

    pos = Wifi2DMap_OBJWorkMatrixGet(work);
    pos = Wifi2DMap_OBJToolWayPositionGet(pos, way);
    playId = Wifi2DMap_OBJWorkDataGet(work, WIFI_2D_MAP_OBJPM_PLID);
    num = Wifi2DMap_OBJSystemObjNumberGet(sys);

    for (i = 0; i < num; i++) {
        obj = Wifi2DMap_OBJWorkConstIdxGet(sys, i);
        if (obj != NULL) {
            objPlayId = Wifi2DMap_OBJWorkDataGet(obj, WIFI_2D_MAP_OBJPM_PLID);
            if (objPlayId != playId) {
                objPosition = Wifi2DMap_OBJWorkMatrixGet(obj);
                if (objPosition.x == pos.x && objPosition.y == pos.y) {
                    return obj;
                }
                objPosition = Wifi2DMap_OBJWorkLastMatrixGet(obj);
                if (objPosition.x == pos.x && objPosition.y == pos.y) {
                    return obj;
                }
            }
        }
    }
    return NULL;
}

static void Wifi2DMap_OBJWorkCommandSet(WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_ACTCMD *actor) {
    sWifi2DMap_OBJStInitFuncs[actor->cmd](work, actor->pos, actor->way);
    work->statusFrame = 0;
}

static void Wifi2DMap_OBJWorkMain(WIFI_2D_MAP_OBJWK *work) {
    s32 status;
    BOOL end;

    status = Wifi2DMap_OBJWorkDataGet(work, WIFI_2D_MAP_OBJPM_ST);
    end = sWifi2DMap_OBJStMainFuncs[status](work);
    work->statusFrame++;
    if (end == TRUE) {
        Wifi2DMap_OBJWorkStEnd(work);
        work->statusFrame = 0;
    }
}

static void Wifi2DMap_OBJWorkStInit_None(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way) {
    Wifi2DMap_OBJWorkMatrixSet(work, pos);
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_NONE);
}

static void Wifi2DMap_OBJWorkStInit_Turn(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way) {
    Wifi2DMap_OBJWorkMatrixSet(work, pos);
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_TURN);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 2);
}

static void Wifi2DMap_OBJWorkStInit_Walk(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way) {
    WIFI_2D_MAP_POSITION wayPosition;

    wayPosition = Wifi2DMap_OBJWayPositionGet(pos, way);
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkMatrixSet(work, wayPosition);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_WALK);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 8);
}

static void Wifi2DMap_OBJWorkStInit_Run(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way) {
    WIFI_2D_MAP_POSITION wayPosition;

    wayPosition = Wifi2DMap_OBJWayPositionGet(pos, way);
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkMatrixSet(work, wayPosition);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_RUN);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 4);
}

static void Wifi2DMap_OBJWorkStInit_Busy(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way) {
    Wifi2DMap_OBJWorkMatrixSet(work, pos);
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_BUSY);
}

static void Wifi2DMap_OBJWorkStInit_WallWalk(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way) {
    Wifi2DMap_OBJWorkMatrixSet(work, pos);
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_WALLWALK);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 16);
}

static void Wifi2DMap_OBJWorkStInit_SlowWalk(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way) {
    WIFI_2D_MAP_POSITION wayPosition;

    wayPosition = Wifi2DMap_OBJWayPositionGet(pos, way);
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkMatrixSet(work, wayPosition);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_SLOWWALK);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 16);
}

static void Wifi2DMap_OBJWorkStInit_Walk4(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way) {
    WIFI_2D_MAP_POSITION wayPosition;

    wayPosition = Wifi2DMap_OBJWayPositionGet(pos, way);
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkMatrixSet(work, wayPosition);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_WALK4);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 4);
}

static void Wifi2DMap_OBJWorkStInit_StayWalk2(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way) {
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkMatrixSet(work, pos);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_STAYWALK2);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 2);
}

static void Wifi2DMap_OBJWorkStInit_StayWalk4(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way) {
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkMatrixSet(work, pos);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_STAYWALK4);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 4);
}

static void Wifi2DMap_OBJWorkStInit_StayWalk8(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way) {
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkMatrixSet(work, pos);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_STAYWALK8);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 8);
}

static void Wifi2DMap_OBJWorkStInit_StayWalk16(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos, u32 way) {
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkMatrixSet(work, pos);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_STAYWALK16);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 16);
}

static BOOL Wifi2DMap_OBJWorkStMain_None(WIFI_2D_MAP_OBJWK *work) {
    return FALSE;
}

static BOOL Wifi2DMap_OBJWorkStMain_Turn(WIFI_2D_MAP_OBJWK *work) {
    return Wifi2DMap_OBJWorkFrameCount(work);
}

// Arrives when the frames are over
static BOOL Wifi2DMap_OBJWorkStMain_Walk(WIFI_2D_MAP_OBJWK *work) {
    BOOL end;
    WIFI_2D_MAP_POSITION pos;

    end = Wifi2DMap_OBJWorkFrameCount(work);
    if (end == TRUE) {
        pos = Wifi2DMap_OBJWorkMatrixGet(work);
        Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    }
    return end;
}

static BOOL Wifi2DMap_OBJWorkStMain_Run(WIFI_2D_MAP_OBJWK *work) {
    BOOL end;
    WIFI_2D_MAP_POSITION pos;

    end = Wifi2DMap_OBJWorkFrameCount(work);
    if (end == TRUE) {
        pos = Wifi2DMap_OBJWorkMatrixGet(work);
        Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    }
    return end;
}

static BOOL Wifi2DMap_OBJWorkStMain_Busy(WIFI_2D_MAP_OBJWK *work) {
    return FALSE;
}

static BOOL Wifi2DMap_OBJWorkStMain_WallWalk(WIFI_2D_MAP_OBJWK *work) {
    return Wifi2DMap_OBJWorkFrameCount(work);
}

static BOOL Wifi2DMap_OBJWorkStMain_StayWalk(WIFI_2D_MAP_OBJWK *work) {
    return Wifi2DMap_OBJWorkFrameCount(work);
}

static WIFI_2D_MAP_POSITION Wifi2DMap_OBJWayPositionGet(WIFI_2D_MAP_POSITION pos, u32 way) {
    return Wifi2DMap_OBJToolWayPositionGet(pos, way);
}

// Returns TRUE at the state's last frame
static BOOL Wifi2DMap_OBJWorkFrameCount(WIFI_2D_MAP_OBJWK *work) {
    s32 frame;
    s32 endFrame;

    frame = Wifi2DMap_OBJWorkDataGet(work, WIFI_2D_MAP_OBJPM_FRAME);
    endFrame = Wifi2DMap_OBJWorkDataGet(work, WIFI_2D_MAP_OBJPM_ENDFRAME);
    if (frame < endFrame) {
        Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, frame + 1);
        if (frame + 1 < endFrame) {
            return FALSE;
        }
    }
    return TRUE;
}

// Stands where it is
static void Wifi2DMap_OBJWorkStEnd(WIFI_2D_MAP_OBJWK *work) {
    WIFI_2D_MAP_POSITION pos;
    s32 way;

    pos = Wifi2DMap_OBJWorkMatrixGet(work);
    way = Wifi2DMap_OBJWorkDataGet(work, WIFI_2D_MAP_OBJPM_WAY);
    Wifi2DMap_OBJWorkStInit_None(work, pos, way);
}
