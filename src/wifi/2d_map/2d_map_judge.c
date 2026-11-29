#include "types.h"
#include "wifi/2d_map/2d_map_common.h"
#include "wifi/2d_map/2d_map_judge.h"
#include "wifi/2d_map/2d_map_map.h"
#include "wifi/2d_map/2d_map_obj.h"

// Decides whether an object of the Wi-Fi Club's 2D map can do what its player asks. The ROM has no name for this
// file: it is named after the older games' wf2dmap_judge.c

// How long an object has to stand before it walks against a wall
#define WIFI_2D_MAP_JUDGE_WALLWALK_FRAME 8

static BOOL Wifi2DMap_JUDGESystemNoneJudge(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_MAPSYS *mapSystem,
                                           const WIFI_2D_MAP_OBJSYS *objSystem, const WIFI_2D_MAP_REQCMD *req,
                                           WIFI_2D_MAP_ACTCMD *act);
static BOOL Wifi2DMap_JUDGESystemTurnJudge(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_MAPSYS *mapSystem,
                                           const WIFI_2D_MAP_OBJSYS *objSystem, const WIFI_2D_MAP_REQCMD *req,
                                           WIFI_2D_MAP_ACTCMD *act);
static BOOL Wifi2DMap_JUDGESystemWalkJudge(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_MAPSYS *mapSystem,
                                           const WIFI_2D_MAP_OBJSYS *objSystem, const WIFI_2D_MAP_REQCMD *req,
                                           WIFI_2D_MAP_ACTCMD *act);
static BOOL Wifi2DMap_JUDGESystemRunJudge(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_MAPSYS *mapSystem,
                                          const WIFI_2D_MAP_OBJSYS *objSystem, const WIFI_2D_MAP_REQCMD *req,
                                          WIFI_2D_MAP_ACTCMD *act);
static BOOL Wifi2DMap_JUDGESystemBusyJudge(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_MAPSYS *mapSystem,
                                           const WIFI_2D_MAP_OBJSYS *objSystem, const WIFI_2D_MAP_REQCMD *req,
                                           WIFI_2D_MAP_ACTCMD *act);
static BOOL Wifi2DMap_JUDGESystemWallWalkJudge(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_MAPSYS *mapSystem,
                                               const WIFI_2D_MAP_OBJSYS *objSystem, const WIFI_2D_MAP_REQCMD *req,
                                               WIFI_2D_MAP_ACTCMD *act);
static BOOL Wifi2DMap_JUDGESystemSlowWalkJudge(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_MAPSYS *mapSystem,
                                               const WIFI_2D_MAP_OBJSYS *objSystem, const WIFI_2D_MAP_REQCMD *req,
                                               WIFI_2D_MAP_ACTCMD *act);
static BOOL Wifi2DMap_JUDGESystemStayWalkJudge(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_MAPSYS *mapSystem,
                                               const WIFI_2D_MAP_OBJSYS *objSystem, const WIFI_2D_MAP_REQCMD *req,
                                               WIFI_2D_MAP_ACTCMD *act);
static BOOL Wifi2DMap_JUDGESystemMapHitCheck(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_MAPSYS *mapSystem,
                                             u32 way);
static BOOL Wifi2DMap_JUDGESystemObjHitCheck(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_OBJSYS *objSystem,
                                             u32 way);
static void Wifi2DMap_JUDGESystemActorCommandSet(WIFI_2D_MAP_ACTCMD *act, const WIFI_2D_MAP_OBJWK *work, u32 cmd,
                                                 u32 playId, u32 way);

// By the request's command, a WF2DMAP_OBJST_*
static BOOL (*const sWifi2DMap_JUDGEFuncs[WIFI_2D_MAP_OBJST_NUMBER])(const WIFI_2D_MAP_OBJWK *work,
                                                                     const WIFI_2D_MAP_MAPSYS *mapSystem,
                                                                     const WIFI_2D_MAP_OBJSYS *objSystem,
                                                                     const WIFI_2D_MAP_REQCMD *req,
                                                                     WIFI_2D_MAP_ACTCMD *act) = {
    Wifi2DMap_JUDGESystemNoneJudge,     Wifi2DMap_JUDGESystemTurnJudge,     Wifi2DMap_JUDGESystemWalkJudge,
    Wifi2DMap_JUDGESystemRunJudge,      Wifi2DMap_JUDGESystemBusyJudge,     Wifi2DMap_JUDGESystemWallWalkJudge,
    Wifi2DMap_JUDGESystemSlowWalkJudge, Wifi2DMap_JUDGESystemWalkJudge,     Wifi2DMap_JUDGESystemStayWalkJudge,
    Wifi2DMap_JUDGESystemStayWalkJudge, Wifi2DMap_JUDGESystemStayWalkJudge, Wifi2DMap_JUDGESystemStayWalkJudge,
};

BOOL Wifi2DMap_JUDGESystemCommandJudge(const WIFI_2D_MAP_MAPSYS *mapSystem, const WIFI_2D_MAP_OBJSYS *objSystem,
                                       const WIFI_2D_MAP_REQCMD *req, WIFI_2D_MAP_ACTCMD *act) {
    const WIFI_2D_MAP_OBJWK *work;

    work = Wifi2DMap_OBJWorkConstGet(objSystem, req->playId);
    return sWifi2DMap_JUDGEFuncs[req->cmd](work, mapSystem, objSystem, req, act);
}

static BOOL Wifi2DMap_JUDGESystemNoneJudge(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_MAPSYS *mapSystem,
                                           const WIFI_2D_MAP_OBJSYS *objSystem, const WIFI_2D_MAP_REQCMD *req,
                                           WIFI_2D_MAP_ACTCMD *act) {
    s32 status;

    status = Wifi2DMap_OBJWorkDataGet(work, WIFI_2D_MAP_OBJPM_ST);
    if (status == WIFI_2D_MAP_OBJST_NONE || status == WIFI_2D_MAP_OBJST_BUSY) {
        Wifi2DMap_JUDGESystemActorCommandSet(act, work, req->cmd, req->playId, req->way);
        return TRUE;
    }
    return FALSE;
}

static BOOL Wifi2DMap_JUDGESystemTurnJudge(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_MAPSYS *mapSystem,
                                           const WIFI_2D_MAP_OBJSYS *objSystem, const WIFI_2D_MAP_REQCMD *req,
                                           WIFI_2D_MAP_ACTCMD *act) {
    s32 status;
    s32 way;

    status = Wifi2DMap_OBJWorkDataGet(work, WIFI_2D_MAP_OBJPM_ST);
    way = Wifi2DMap_OBJWorkDataGet(work, WIFI_2D_MAP_OBJPM_WAY);
    if (status == WIFI_2D_MAP_OBJST_NONE && way != req->way) {
        Wifi2DMap_JUDGESystemActorCommandSet(act, work, req->cmd, req->playId, req->way);
        return TRUE;
    }
    return FALSE;
}

// An object that has stood facing a wall for a while walks against it instead
static BOOL Wifi2DMap_JUDGESystemWalkJudge(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_MAPSYS *mapSystem,
                                           const WIFI_2D_MAP_OBJSYS *objSystem, const WIFI_2D_MAP_REQCMD *req,
                                           WIFI_2D_MAP_ACTCMD *act) {
    s32 status;

    status = Wifi2DMap_OBJWorkDataGet(work, WIFI_2D_MAP_OBJPM_ST);
    if (status == WIFI_2D_MAP_OBJST_NONE) {
        if (Wifi2DMap_JUDGESystemMapHitCheck(work, mapSystem, req->way) != TRUE) {
            if (Wifi2DMap_JUDGESystemObjHitCheck(work, objSystem, req->way) != TRUE) {
                Wifi2DMap_JUDGESystemActorCommandSet(act, work, req->cmd, req->playId, req->way);
                return TRUE;
            }
        }
    }

    if (status == WIFI_2D_MAP_OBJST_NONE) {
        if (Wifi2DMap_OBJWorkDataGet(work, WIFI_2D_MAP_OBJPM_STFRAME) >= WIFI_2D_MAP_JUDGE_WALLWALK_FRAME) {
            Wifi2DMap_JUDGESystemActorCommandSet(act, work, WIFI_2D_MAP_OBJST_WALLWALK, req->playId, req->way);
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL Wifi2DMap_JUDGESystemRunJudge(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_MAPSYS *mapSystem,
                                          const WIFI_2D_MAP_OBJSYS *objSystem, const WIFI_2D_MAP_REQCMD *req,
                                          WIFI_2D_MAP_ACTCMD *act) {
    return Wifi2DMap_JUDGESystemWalkJudge(work, mapSystem, objSystem, req, act);
}

static BOOL Wifi2DMap_JUDGESystemBusyJudge(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_MAPSYS *mapSystem,
                                           const WIFI_2D_MAP_OBJSYS *objSystem, const WIFI_2D_MAP_REQCMD *req,
                                           WIFI_2D_MAP_ACTCMD *act) {
    s32 status;

    status = Wifi2DMap_OBJWorkDataGet(work, WIFI_2D_MAP_OBJPM_ST);
    if (status == WIFI_2D_MAP_OBJST_NONE) {
        Wifi2DMap_JUDGESystemActorCommandSet(act, work, req->cmd, req->playId, req->way);
        return TRUE;
    }
    return FALSE;
}

static BOOL Wifi2DMap_JUDGESystemWallWalkJudge(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_MAPSYS *mapSystem,
                                               const WIFI_2D_MAP_OBJSYS *objSystem, const WIFI_2D_MAP_REQCMD *req,
                                               WIFI_2D_MAP_ACTCMD *act) {
    return FALSE;
}

static BOOL Wifi2DMap_JUDGESystemSlowWalkJudge(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_MAPSYS *mapSystem,
                                               const WIFI_2D_MAP_OBJSYS *objSystem, const WIFI_2D_MAP_REQCMD *req,
                                               WIFI_2D_MAP_ACTCMD *act) {
    return Wifi2DMap_JUDGESystemWalkJudge(work, mapSystem, objSystem, req, act);
}

static BOOL Wifi2DMap_JUDGESystemStayWalkJudge(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_MAPSYS *mapSystem,
                                               const WIFI_2D_MAP_OBJSYS *objSystem, const WIFI_2D_MAP_REQCMD *req,
                                               WIFI_2D_MAP_ACTCMD *act) {
    s32 status;

    status = Wifi2DMap_OBJWorkDataGet(work, WIFI_2D_MAP_OBJPM_ST);
    if (status == WIFI_2D_MAP_OBJST_NONE) {
        Wifi2DMap_JUDGESystemActorCommandSet(act, work, req->cmd, req->playId, req->way);
        return TRUE;
    }
    return FALSE;
}

static BOOL Wifi2DMap_JUDGESystemMapHitCheck(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_MAPSYS *mapSystem,
                                             u32 way) {
    WIFI_2D_MAP_POSITION pos;

    pos = Wifi2DMap_OBJWorkMatrixGet(work);
    pos = Wifi2DMap_OBJToolWayPositionGet(pos, way);
    return Wifi2DMap_MAPSystemHitGet(mapSystem, pos.x / WIFI_2D_MAP_GRID_SIZE, pos.y / WIFI_2D_MAP_GRID_SIZE);
}

static BOOL Wifi2DMap_JUDGESystemObjHitCheck(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_OBJSYS *objSystem,
                                             u32 way) {
    if (Wifi2DMap_OBJSystemHitCheck(work, objSystem, way) != NULL) {
        return TRUE;
    }
    return FALSE;
}

static void Wifi2DMap_JUDGESystemActorCommandSet(WIFI_2D_MAP_ACTCMD *act, const WIFI_2D_MAP_OBJWK *work, u32 cmd,
                                                 u32 playId, u32 way) {
    act->pos = Wifi2DMap_OBJWorkMatrixGet(work);
    act->cmd = cmd;
    act->playId = playId;
    act->way = way;
}
