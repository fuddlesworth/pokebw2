// The ROM names this file wf2dmap_obj.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "wifi/2d_map/2d_map_common.h"
#include "wifi/2d_map/2d_map_obj.h"

// The objects of the Wi-Fi Club's 2D map, named after the ROM's "wf2dmap_obj.c"

struct Wifi2DMapOBJWork {
    BOOL used;
    Wifi2DMapPosition pos;
    Wifi2DMapPosition lastPos;
    u16 playId;
    u16 characterId;
    u16 frame;
    u16 endFrame;
    u8 way;
    u8 status;
    u16 statusFrame;
};

struct Wifi2DMapOBJSystem {
    Wifi2DMapOBJWork *work;
    u32 num;
};

typedef struct {
    s8 x;
    s8 y;
} Wifi2DMapOBJWayPosition;

static Wifi2DMapOBJWork *Wifi2DMap_OBJSystemCleanWorkGet(Wifi2DMapOBJSystem *sys);
static void Wifi2DMap_OBJWorkCommandSet(Wifi2DMapOBJWork *work, const Wifi2DMapActionCommand *actor);
static void Wifi2DMap_OBJWorkMain(Wifi2DMapOBJWork *work);
static void Wifi2DMap_OBJWorkStInit_None(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_Turn(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_Walk(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_Run(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_Busy(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_WallWalk(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_SlowWalk(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_Walk4(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_StayWalk2(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_StayWalk4(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_StayWalk8(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way);
static void Wifi2DMap_OBJWorkStInit_StayWalk16(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way);
static BOOL Wifi2DMap_OBJWorkStMain_None(Wifi2DMapOBJWork *work);
static BOOL Wifi2DMap_OBJWorkStMain_Turn(Wifi2DMapOBJWork *work);
static BOOL Wifi2DMap_OBJWorkStMain_Walk(Wifi2DMapOBJWork *work);
static BOOL Wifi2DMap_OBJWorkStMain_Run(Wifi2DMapOBJWork *work);
static BOOL Wifi2DMap_OBJWorkStMain_Busy(Wifi2DMapOBJWork *work);
static BOOL Wifi2DMap_OBJWorkStMain_WallWalk(Wifi2DMapOBJWork *work);
static BOOL Wifi2DMap_OBJWorkStMain_StayWalk(Wifi2DMapOBJWork *work);
static Wifi2DMapPosition Wifi2DMap_OBJWayPositionGet(Wifi2DMapPosition pos, u32 way);
static BOOL Wifi2DMap_OBJWorkFrameCount(Wifi2DMapOBJWork *work);
static void Wifi2DMap_OBJWorkStEnd(Wifi2DMapOBJWork *work);

static const u8 sWifi2DMap_OBJRetWay[DIR_COUNT] = {
    DIR_DOWN,
    DIR_UP,
    DIR_RIGHT,
    DIR_LEFT,
};

static const Wifi2DMapOBJWayPosition sWifi2DMap_OBJWayPosition[DIR_COUNT] = {
    { 0, -WIFI_2D_MAP_GRID_SIZE },
    { 0, WIFI_2D_MAP_GRID_SIZE },
    { -WIFI_2D_MAP_GRID_SIZE, 0 },
    { WIFI_2D_MAP_GRID_SIZE, 0 },
};

static void (*const sWifi2DMap_OBJStInitFuncs[WIFI_2D_MAP_OBJST_NUMBER])(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos,
                                                                         u32 way) = {
    Wifi2DMap_OBJWorkStInit_None,      Wifi2DMap_OBJWorkStInit_Turn,      Wifi2DMap_OBJWorkStInit_Walk,
    Wifi2DMap_OBJWorkStInit_Run,       Wifi2DMap_OBJWorkStInit_Busy,      Wifi2DMap_OBJWorkStInit_WallWalk,
    Wifi2DMap_OBJWorkStInit_SlowWalk,  Wifi2DMap_OBJWorkStInit_Walk4,     Wifi2DMap_OBJWorkStInit_StayWalk2,
    Wifi2DMap_OBJWorkStInit_StayWalk4, Wifi2DMap_OBJWorkStInit_StayWalk8, Wifi2DMap_OBJWorkStInit_StayWalk16,
};

// Each returns TRUE when the state is over
static BOOL (*const sWifi2DMap_OBJStMainFuncs[WIFI_2D_MAP_OBJST_NUMBER])(Wifi2DMapOBJWork *work) = {
    Wifi2DMap_OBJWorkStMain_None,     Wifi2DMap_OBJWorkStMain_Turn,     Wifi2DMap_OBJWorkStMain_Walk,
    Wifi2DMap_OBJWorkStMain_Run,      Wifi2DMap_OBJWorkStMain_Busy,     Wifi2DMap_OBJWorkStMain_WallWalk,
    Wifi2DMap_OBJWorkStMain_Walk,     Wifi2DMap_OBJWorkStMain_Walk,     Wifi2DMap_OBJWorkStMain_StayWalk,
    Wifi2DMap_OBJWorkStMain_StayWalk, Wifi2DMap_OBJWorkStMain_StayWalk, Wifi2DMap_OBJWorkStMain_StayWalk,
};

Wifi2DMapOBJSystem *Wifi2DMap_OBJSystemInit(u32 objNumber, u32 heapId) {
    Wifi2DMapOBJSystem *sys;

    sys = GFL_HeapAllocate(heapId, sizeof(Wifi2DMapOBJSystem), TRUE, "wf2dmap_obj.c", 128);
    sys->num = objNumber;
    sys->work = GFL_HeapAllocate(heapId, sizeof(Wifi2DMapOBJWork) * sys->num, TRUE, "wf2dmap_obj.c", 133);
    return sys;
}

void Wifi2DMap_OBJSystemExit(Wifi2DMapOBJSystem *sys) {
    GFL_HeapFree(sys->work);
    GFL_HeapFree(sys);
}

void Wifi2DMap_OBJSystemCommandSet(Wifi2DMapOBJSystem *sys, const Wifi2DMapActionCommand *actor) {
    Wifi2DMapOBJWork *work;

    work = Wifi2DMap_OBJWorkGet(sys, actor->playId);
    Wifi2DMap_OBJWorkCommandSet(work, actor);
}

void Wifi2DMap_OBJSystemMain(Wifi2DMapOBJSystem *sys) {
    u32 i;
    u32 num;
    Wifi2DMapOBJWork *work;

    num = Wifi2DMap_OBJSystemObjNumberGet(sys);
    for (i = 0; i < num; i++) {
        work = Wifi2DMap_OBJWorkIdxGet(sys, i);
        if (work != NULL) {
            Wifi2DMap_OBJWorkMain(work);
        }
    }
}

u32 Wifi2DMap_OBJSystemObjNumberGet(const Wifi2DMapOBJSystem *sys) {
    return sys->num;
}

Wifi2DMapOBJWork *Wifi2DMap_OBJWorkNew(Wifi2DMapOBJSystem *sys, const Wifi2DMapOBJData *data) {
    Wifi2DMapOBJWork *work;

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

void Wifi2DMap_OBJWorkDel(Wifi2DMapOBJWork *work) {
    MI_CpuFill8(work, 0, sizeof(Wifi2DMapOBJWork));
}

Wifi2DMapOBJWork *Wifi2DMap_OBJWorkGet(Wifi2DMapOBJSystem *sys, u16 playId) {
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

Wifi2DMapOBJWork *Wifi2DMap_OBJWorkIdxGet(Wifi2DMapOBJSystem *sys, u16 index) {
    if (sys->work[index].used == TRUE) {
        return &sys->work[index];
    }
    return NULL;
}

const Wifi2DMapOBJWork *Wifi2DMap_OBJWorkConstGet(const Wifi2DMapOBJSystem *sys, u16 playId) {
    return Wifi2DMap_OBJWorkGet((Wifi2DMapOBJSystem *)sys, playId);
}

const Wifi2DMapOBJWork *Wifi2DMap_OBJWorkConstIdxGet(const Wifi2DMapOBJSystem *sys, u16 index) {
    return Wifi2DMap_OBJWorkIdxGet((Wifi2DMapOBJSystem *)sys, index);
}

s32 Wifi2DMap_OBJWorkDataGet(const Wifi2DMapOBJWork *work, u32 id) {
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

void Wifi2DMap_OBJWorkDataSet(Wifi2DMapOBJWork *work, u32 id, s32 data) {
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

Wifi2DMapPosition Wifi2DMap_OBJToolWayPositionGet(Wifi2DMapPosition pos, u32 way) {
    pos.x += sWifi2DMap_OBJWayPosition[way].x;
    pos.y += sWifi2DMap_OBJWayPosition[way].y;
    return pos;
}

u32 Wifi2DMap_OBJToolRetWayGet(u32 way) {
    return sWifi2DMap_OBJRetWay[way];
}

static Wifi2DMapOBJWork *Wifi2DMap_OBJSystemCleanWorkGet(Wifi2DMapOBJSystem *sys) {
    int i;

    for (i = 0; i < sys->num; i++) {
        if (sys->work[i].used == FALSE) {
            return &sys->work[i];
        }
    }
    return NULL;
}

Wifi2DMapPosition Wifi2DMap_OBJWorkMatrixGet(const Wifi2DMapOBJWork *work) {
    return work->pos;
}

Wifi2DMapPosition Wifi2DMap_OBJWorkLastMatrixGet(const Wifi2DMapOBJWork *work) {
    return work->lastPos;
}

Wifi2DMapPosition Wifi2DMap_OBJWorkFrameMatrixGet(const Wifi2DMapOBJWork *work) {
    Wifi2DMapPosition pos;
    Wifi2DMapPosition lastPos;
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

void Wifi2DMap_OBJWorkMatrixSet(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos) {
    work->pos = pos;
}

void Wifi2DMap_OBJWorkLastMatrixSet(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos) {
    work->lastPos = pos;
}

const Wifi2DMapOBJWork *Wifi2DMap_OBJSystemHitCheck(const Wifi2DMapOBJWork *work, const Wifi2DMapOBJSystem *sys,
                                                    u32 way) {
    Wifi2DMapPosition pos;
    Wifi2DMapPosition objPosition;
    const Wifi2DMapOBJWork *obj;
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

static void Wifi2DMap_OBJWorkCommandSet(Wifi2DMapOBJWork *work, const Wifi2DMapActionCommand *actor) {
    sWifi2DMap_OBJStInitFuncs[actor->cmd](work, actor->pos, actor->way);
    work->statusFrame = 0;
}

static void Wifi2DMap_OBJWorkMain(Wifi2DMapOBJWork *work) {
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

static void Wifi2DMap_OBJWorkStInit_None(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way) {
    Wifi2DMap_OBJWorkMatrixSet(work, pos);
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_NONE);
}

static void Wifi2DMap_OBJWorkStInit_Turn(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way) {
    Wifi2DMap_OBJWorkMatrixSet(work, pos);
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_TURN);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 2);
}

static void Wifi2DMap_OBJWorkStInit_Walk(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way) {
    Wifi2DMapPosition wayPosition;

    wayPosition = Wifi2DMap_OBJWayPositionGet(pos, way);
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkMatrixSet(work, wayPosition);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_WALK);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 8);
}

static void Wifi2DMap_OBJWorkStInit_Run(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way) {
    Wifi2DMapPosition wayPosition;

    wayPosition = Wifi2DMap_OBJWayPositionGet(pos, way);
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkMatrixSet(work, wayPosition);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_RUN);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 4);
}

static void Wifi2DMap_OBJWorkStInit_Busy(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way) {
    Wifi2DMap_OBJWorkMatrixSet(work, pos);
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_BUSY);
}

static void Wifi2DMap_OBJWorkStInit_WallWalk(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way) {
    Wifi2DMap_OBJWorkMatrixSet(work, pos);
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_WALLWALK);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 16);
}

static void Wifi2DMap_OBJWorkStInit_SlowWalk(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way) {
    Wifi2DMapPosition wayPosition;

    wayPosition = Wifi2DMap_OBJWayPositionGet(pos, way);
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkMatrixSet(work, wayPosition);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_SLOWWALK);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 16);
}

static void Wifi2DMap_OBJWorkStInit_Walk4(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way) {
    Wifi2DMapPosition wayPosition;

    wayPosition = Wifi2DMap_OBJWayPositionGet(pos, way);
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkMatrixSet(work, wayPosition);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_WALK4);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 4);
}

static void Wifi2DMap_OBJWorkStInit_StayWalk2(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way) {
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkMatrixSet(work, pos);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_STAYWALK2);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 2);
}

static void Wifi2DMap_OBJWorkStInit_StayWalk4(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way) {
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkMatrixSet(work, pos);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_STAYWALK4);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 4);
}

static void Wifi2DMap_OBJWorkStInit_StayWalk8(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way) {
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkMatrixSet(work, pos);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_STAYWALK8);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 8);
}

static void Wifi2DMap_OBJWorkStInit_StayWalk16(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos, u32 way) {
    Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    Wifi2DMap_OBJWorkMatrixSet(work, pos);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_WAY, way);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ST, WIFI_2D_MAP_OBJST_STAYWALK16);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_FRAME, 0);
    Wifi2DMap_OBJWorkDataSet(work, WIFI_2D_MAP_OBJPM_ENDFRAME, 16);
}

static BOOL Wifi2DMap_OBJWorkStMain_None(Wifi2DMapOBJWork *work) {
    return FALSE;
}

static BOOL Wifi2DMap_OBJWorkStMain_Turn(Wifi2DMapOBJWork *work) {
    return Wifi2DMap_OBJWorkFrameCount(work);
}

// Arrives when the frames are over
static BOOL Wifi2DMap_OBJWorkStMain_Walk(Wifi2DMapOBJWork *work) {
    BOOL end;
    Wifi2DMapPosition pos;

    end = Wifi2DMap_OBJWorkFrameCount(work);
    if (end == TRUE) {
        pos = Wifi2DMap_OBJWorkMatrixGet(work);
        Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    }
    return end;
}

static BOOL Wifi2DMap_OBJWorkStMain_Run(Wifi2DMapOBJWork *work) {
    BOOL end;
    Wifi2DMapPosition pos;

    end = Wifi2DMap_OBJWorkFrameCount(work);
    if (end == TRUE) {
        pos = Wifi2DMap_OBJWorkMatrixGet(work);
        Wifi2DMap_OBJWorkLastMatrixSet(work, pos);
    }
    return end;
}

static BOOL Wifi2DMap_OBJWorkStMain_Busy(Wifi2DMapOBJWork *work) {
    return FALSE;
}

static BOOL Wifi2DMap_OBJWorkStMain_WallWalk(Wifi2DMapOBJWork *work) {
    return Wifi2DMap_OBJWorkFrameCount(work);
}

static BOOL Wifi2DMap_OBJWorkStMain_StayWalk(Wifi2DMapOBJWork *work) {
    return Wifi2DMap_OBJWorkFrameCount(work);
}

static Wifi2DMapPosition Wifi2DMap_OBJWayPositionGet(Wifi2DMapPosition pos, u32 way) {
    return Wifi2DMap_OBJToolWayPositionGet(pos, way);
}

// Returns TRUE at the state's last frame
static BOOL Wifi2DMap_OBJWorkFrameCount(Wifi2DMapOBJWork *work) {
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
static void Wifi2DMap_OBJWorkStEnd(Wifi2DMapOBJWork *work) {
    Wifi2DMapPosition pos;
    s32 way;

    pos = Wifi2DMap_OBJWorkMatrixGet(work);
    way = Wifi2DMap_OBJWorkDataGet(work, WIFI_2D_MAP_OBJPM_WAY);
    Wifi2DMap_OBJWorkStInit_None(work, pos, way);
}
