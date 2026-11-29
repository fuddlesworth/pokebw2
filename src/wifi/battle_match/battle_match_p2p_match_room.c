#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_math_util.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "nitro/fx.h"
#include "nitro/os.h"
#include "nnsys/gfd.h"
#include "wifi/2d_map/2d_map_judge.h"
#include "wifi/battle_match/battle_match_p2p_match_room.h"
#include "wifi/battle_match/battle_match_p2p_match_room_map.h"

// The room of the Wi-Fi Club's match board, where the player walks among the friends who are online. The ROM has no
// name for this file: it is named after the older games' wifi_p2pmatchroom.c, and so are its functions

// How long a friend takes to spin in and out, in frames
#define WIFI_MCR_NPC_SPIN_FRAMES 45
// The frames of a friend's jump, and how many of them it stands before jumping
#define WIFI_MCR_NPC_JUMP_FRAMES 28
#define WIFI_MCR_NPC_JUMP_WAIT 16
// A jump is this many frames up and down
#define WIFI_MCR_NPC_JUMP_ONE 6
// How long a friend waits before it turns: at least the minimum, plus up to the random part
#define WIFI_MCR_NPC_TURN_WAIT_MIN 0x100
#define WIFI_MCR_NPC_TURN_WAIT_RANDOM 0x400

// Where the color of a PC's screen is in the BG palettes, in bytes: PC n has color n + 1 of palette 7
#define WIFI_MCR_PCANM_COLOR(pc) (((pc) + 1) * 2 + 7 * 32)
#define WIFI_MCR_PCANM_STEP_NUMBER 8

// A step of the animation of the PC the player uses
typedef struct {
    // Whether the step ends after wait frames, rather than when asked to
    u8 timed;
    u8 wait;
    // Whether the step changes the color, and the color it changes it to
    u8 trans;
    u8 color;
} MCR_PCANM_STEP;

static BOOL WifiMcr_PlayerKeyCheck(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj);
static void WifiMcr_PlayerKeyCheckAll(WIFI_MATCHROOM *wk);
static void WifiMcr_DelPeopleAll(WIFI_MATCHROOM *wk);
static BOOL WifiMcr_PlayerMoveEndCheck(const WIFI_MATCHROOM *wk);
static BOOL WifiMcr_PlayerFrontPcCheck(const WIFI_MATCHROOM *wk);
static void WifiMcr_RequestCommandMain(WIFI_MATCHROOM *wk);
static void WifiMcr_MoveObjMoveAll(WIFI_MATCHROOM *wk);
static void WifiMcr_MoveObjDrawAll(WIFI_MATCHROOM *wk);
static MCR_MOVEOBJ *WifiMcr_HitObjGet(WIFI_MATCHROOM *wk, const MCR_MOVEOBJ *obj, u32 way);
static void WifiMcr_ObjDrawInit(WIFI_MATCHROOM *wk, u32 heroView, u32 heapId);
static void WifiMcr_ObjDrawExit(WIFI_MATCHROOM *wk);
static void WifiMcr_ScreenDrawInit(WIFI_MATCHROOM *wk, u32 heapId, ArcTool *arc, u32 mapNumber);
static void WifiMcr_ScreenDrawExit(WIFI_MATCHROOM *wk);
static void WifiMcr_CellActorInit(MCR_CELL_ACTOR *cellActor, u32 heapId, ArcTool *arc);
static void WifiMcr_CellActorExit(MCR_CELL_ACTOR *cellActor);
static void WifiMcr_CellActorResourceLoad(MCR_CELL_ACTOR *cellActor, u32 heapId, ArcTool *arc);
static void WifiMcr_CellActorResourceFree(MCR_CELL_ACTOR *cellActor);
static void WifiMcr_CellActorActorAdd(MCR_CELL_ACTOR *cellActor, u32 heapId);
static void WifiMcr_CellActorActorDel(MCR_CELL_ACTOR *cellActor);
static void WifiMcr_BgInit(void *unused, u32 heapId);
static void WifiMcr_BgExit(void *unused);
static void WifiMcr_BgLoad(void *unused, u32 heapId, ArcTool *arc, u32 arcId);
static void WifiMcr_CellActorResourceLoadCore(MCR_CELL_ACTOR *cellActor, u32 heapId, ArcTool *arc);
static void WifiMcr_CellActorResourceFreeCore(MCR_CELL_ACTOR *cellActor);
static void WifiMcr_CellActorActorAddCore(MCR_CELL_ACTOR *cellActor, u32 heapId);
static void WifiMcr_CellActorActorDelCore(MCR_CELL_ACTOR *cellActor);
static void WifiMcr_ExitCursorOn(WIFI_MATCHROOM *wk);
static void WifiMcr_ExitCursorOff(WIFI_MATCHROOM *wk);
static void WifiMcr_CursorSet(WIFI_MATCHROOM *wk, WIFI_2D_MAP_POSITION pos, u32 priority);
static void WifiMcr_CursorHide(WIFI_MATCHROOM *wk);
static BOOL WifiMcr_PlayerOnExitCheck(const WIFI_MATCHROOM *wk);
static void WifiMcr_FriendSeatPositionGet(const WIFI_MATCHROOM *wk, WIFI_2D_MAP_POSITION *pos, u32 friendIndex);
static void WifiMcr_ExitPositionGet(const WIFI_MATCHROOM *wk, WIFI_2D_MAP_POSITION *pos);
static MCR_MOVEOBJ *WifiMcr_FreeObjGet(WIFI_MATCHROOM *wk);
static void WifiMcr_ObjDrawNew(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj, BOOL hero);
static void WifiMcr_ObjNew(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj, const WIFI_2D_MAP_POSITION *pos, u32 friendNo,
                           u16 view, u8 way, u32 status);
static BOOL WifiMcr_ObjAccessCheck(const MCR_MOVEOBJ *obj);
static void WifiMcr_PlayerMoveInit(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj);
static void WifiMcr_NpcInMoveInit(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj);
static void WifiMcr_NpcNormalMoveInit(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj);
static void WifiMcr_NpcJumpMoveInit(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj);
static void WifiMcr_DrawNone(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj);
static void WifiMcr_DrawSpin(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj);
static void WifiMcr_DrawJump(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj);
static BOOL WifiMcr_PlayerMove(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj);
static BOOL WifiMcr_NpcInMove(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj);
static BOOL WifiMcr_NpcOutMove(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj);
static BOOL WifiMcr_NpcNormalMove(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj);
static BOOL WifiMcr_NpcJumpMove(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj);
static BOOL WifiMcr_NpcPauseMove(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj);
static void WifiMcr_RequestCommandSet(WIFI_MATCHROOM *wk, u32 cmd, u32 way, u32 playId);
static void WifiMcr_RequestCommandSetObj(WIFI_MATCHROOM *wk, u32 cmd, const MCR_MOVEOBJ *obj);
static BOOL WifiMcr_NpcMoveSetCheck(const MCR_MOVEOBJ *obj);
static void WifiMcr_NpcMoveInit(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj, u32 moveId);
static void WifiMcr_PcAnimInit(WIFI_MATCHROOM *wk, MCR_PCANM *anm, ArcTool *arc, u32 arcId);
static void WifiMcr_PcAnimExit(WIFI_MATCHROOM *wk, MCR_PCANM *anm);
static void WifiMcr_PcAnimMain(WIFI_MATCHROOM *wk, MCR_PCANM *anm);
static void WifiMcr_PcAnimFreeMain(MCR_PCANM *anm);
static void WifiMcr_PcAnimUseMain(MCR_PCANM *anm);
static const u16 *WifiMcr_PcAnimColorGet(const MCR_PCANM *anm, u32 color);
static void WifiMcr_PcAnimUseEnd(MCR_PCANM *anm);
static void WifiMcr_PcAnimNextRequest(MCR_PCANM *anm);
static void WifiMcr_PcAnimUseStart(MCR_PCANM *anm, u8 pcNumber);
static void WifiMcr_PcAnimUseStop(MCR_PCANM *anm);

// How long a free PC's screen keeps each of its two colors
static const u16 sWifiMcrPcAnimFreeWait[2] = { 3, 2 };

static const MCR_PCANM_STEP sWifiMcrPcAnimSteps[WIFI_MCR_PCANM_STEP_NUMBER] = {
    { FALSE, 0, FALSE, 1 }, { TRUE, 2, TRUE, 0 }, { TRUE, 4, TRUE, 1 }, { TRUE, 2, TRUE, 0 },
    { FALSE, 0, FALSE, 1 }, { TRUE, 2, TRUE, 1 }, { TRUE, 4, TRUE, 0 }, { TRUE, 3, TRUE, 1 },
};

void WIFI_MCR_Init(WIFI_MATCHROOM *wk, u32 heapId, ArcTool *arc, u32 heroView, u32 friendNum, u32 arcId,
                   CellActorUnit *unit, CellActorRenderer *renderer) {
    u32 mapNumber = 0;
    WIFI_MCR_MAPSIZE size;

    MI_CpuFill8(wk, 0, sizeof(WIFI_MATCHROOM));

    if (friendNum != 0) {
        mapNumber = (friendNum - 1) / WIFI_MCR_BLOCK_FRIEND_NUMBER;
    }

    wk->heapId = heapId;
    wk->cellActor.unit = unit;
    wk->cellActor.renderer = renderer;

    WifiMcr_CellActorInit(&wk->cellActor, heapId, arc);
    WifiMcr_BgInit(wk->unk10, heapId);

    size = WIFI_MCR_MapSizeGet(mapNumber);
    wk->mapSystem = Wifi2DMap_MAPSystemInit(size.x, size.y, heapId);
    Wifi2DMap_MAPSystemDataSet(wk->mapSystem, WIFI_MCR_MapDataGet(mapNumber));

    wk->objSystem = Wifi2DMap_OBJSystemInit(WIFI_MCR_OBJ_MAX, heapId);
    WifiMcr_ObjDrawInit(wk, heroView, heapId);
    Wifi2DMap_SCROLLSystemDataInit(&wk->scroll);
    WifiMcr_ScreenDrawInit(wk, heapId, arc, mapNumber);
    WifiMcr_BgLoad(wk->unk10, heapId, arc, arcId);
    WifiMcr_PcAnimInit(wk, &wk->pcAnim, arc, arcId);
    wk->commandQueue = Wifi2DMap_REQCMDQSystemInit(128, heapId);

    wk->init = TRUE;
}

void WIFI_MCR_Dest(WIFI_MATCHROOM *wk) {
    Wifi2DMap_REQCMDQSystemExit(wk->commandQueue);
    WifiMcr_ScreenDrawExit(wk);
    WifiMcr_PcAnimExit(wk, &wk->pcAnim);
    WifiMcr_DelPeopleAll(wk);
    WifiMcr_ObjDrawExit(wk);
    Wifi2DMap_OBJSystemExit(wk->objSystem);
    Wifi2DMap_MAPSystemExit(wk->mapSystem);
    WifiMcr_CellActorExit(&wk->cellActor);
    WifiMcr_BgExit(wk->unk10);
    MI_CpuFill8(wk, 0, sizeof(WIFI_MATCHROOM));
}

BOOL WIFI_MCR_GetInitFlag(const WIFI_MATCHROOM *wk) {
    return wk->init;
}

u32 WIFI_MCR_Main(WIFI_MATCHROOM *wk) {
    // The room runs at 30 frames a second
    if (OS_GetVBlankCount() & 1) {
        Wifi2DMap_OBJSystemMain(wk->objSystem);
        WifiMcr_MoveObjMoveAll(wk);
        WifiMcr_RequestCommandMain(wk);
        Wifi2DMap_ScriptContSystemMain(&wk->scroll, wk->player->obj);
        Wifi2DMap_ScreenDrawSystemMain(wk->screenDraw, &wk->scroll);
        Wifi2DMap_OBJDrawSystemUpdata(wk->objDrawSystem);
        WifiMcr_MoveObjDrawAll(wk);
        WifiMcr_ExitCursorOff(wk);
    }

    if (WifiMcr_PlayerMoveEndCheck(wk) == TRUE) {
        WifiMcr_PlayerKeyCheckAll(wk);

        if (WifiMcr_PlayerOnExitCheck(wk) == TRUE) {
            WifiMcr_ExitCursorOn(wk);
            if (GCTX_HIDGetHeldKeys() & PAD_KEY_DOWN) {
                return WIFI_MCR_RET_CANCEL;
            }
        }

        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            if (WIFI_MCR_PlayerSelect(wk) != 0) {
                return WIFI_MCR_RET_SELECT;
            }
            if (WifiMcr_PlayerFrontPcCheck(wk) == TRUE) {
                return WIFI_MCR_RET_MYSELECT;
            }
        }
    }

    return WIFI_MCR_RET_NONE;
}

static BOOL WifiMcr_PlayerKeyCheck(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj) {
    u32 way = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_WAY);

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        MCR_MOVEOBJ *hitObj = WifiMcr_HitObjGet(wk, obj, way);
        u32 friendNo;

        if (hitObj != NULL) {
            if (WifiMcr_ObjAccessCheck(hitObj) == TRUE) {
                friendNo = Wifi2DMap_OBJWorkDataGet(hitObj->obj, WIFI_2D_MAP_OBJPM_PLID);
            } else {
                friendNo = 0;
            }
        } else {
            friendNo = 0;
        }
        obj->accessFriend = friendNo;
    }

    return TRUE;
}

static void WifiMcr_PlayerKeyCheckAll(WIFI_MATCHROOM *wk) {
    int i;

    for (i = 0; i < WIFI_MCR_OBJ_MAX; i++) {
        if (wk->objs[i].obj != NULL) {
            WifiMcr_PlayerKeyCheck(wk, &wk->objs[i]);
        }
    }
}

u8 WIFI_MCR_PlayerSelect(const WIFI_MATCHROOM *wk) {
    return wk->player->accessFriend;
}

u32 WIFI_MCR_GetPlayerOnMapParam(const WIFI_MATCHROOM *wk) {
    WIFI_2D_MAP_POSITION pos;

    pos = Wifi2DMap_OBJWorkMatrixGet(wk->player->obj);
    return Wifi2DMap_MAPSystemParamGet(wk->mapSystem, pos.x / WIFI_2D_MAP_GRID_SIZE, pos.y / WIFI_2D_MAP_GRID_SIZE);
}

u32 WIFI_MCR_GetPlayerOnUnderMapParam(const WIFI_MATCHROOM *wk) {
    WIFI_2D_MAP_POSITION pos;

    pos = Wifi2DMap_OBJWorkMatrixGet(wk->player->obj);
    return Wifi2DMap_MAPSystemParamGet(wk->mapSystem, pos.x / WIFI_2D_MAP_GRID_SIZE, pos.y / WIFI_2D_MAP_GRID_SIZE + 1);
}

void WIFI_MCR_CursorOn(WIFI_MATCHROOM *wk, const MCR_MOVEOBJ *obj) {
    WIFI_2D_MAP_POSITION pos;
    u32 priority;

    pos = Wifi2DMap_OBJWorkMatrixGet(obj->obj);
    priority = Wifi2DMap_OBJDrawWorkDrawPriGet(obj->draw);
    WifiMcr_CursorSet(wk, pos, priority - 2);
    Wifi2DMap_OBJDrawWorkShadowDrawFlagSet(obj->draw, FALSE);
}

void WIFI_MCR_ShadowOn(WIFI_MATCHROOM *wk, const MCR_MOVEOBJ *obj) {
    Wifi2DMap_OBJDrawWorkShadowDrawFlagSet(obj->draw, TRUE);
}

void WIFI_MCR_CursorOff(WIFI_MATCHROOM *wk) {
    WifiMcr_CursorHide(wk);
}

void WIFI_MCR_PlayerMovePause(WIFI_MATCHROOM *wk, BOOL pause) {
    wk->playerPause = pause;
}

BOOL WIFI_MCR_PlayerMovePauseGet(const WIFI_MATCHROOM *wk) {
    return wk->playerPause;
}

MCR_MOVEOBJ *WIFI_MCR_SetPlayer(WIFI_MATCHROOM *wk, u32 view) {
    MCR_MOVEOBJ *obj;
    WIFI_2D_MAP_POSITION pos;

    obj = WifiMcr_FreeObjGet(wk);
    wk->player = obj;

    WifiMcr_ExitPositionGet(wk, &pos);
    WifiMcr_ObjNew(wk, obj, &pos, 0, view, WIFI_2D_MAP_WAY_UP, WIFI_2D_MAP_OBJST_NONE);
    WifiMcr_PlayerMoveInit(wk, obj);
    WifiMcr_ObjDrawNew(wk, obj, TRUE);

    Wifi2DMap_ScriptContSystemMain(&wk->scroll, wk->player->obj);
    Wifi2DMap_ScreenDrawSystemMain(wk->screenDraw, &wk->scroll);

    return obj;
}

MCR_MOVEOBJ *WIFI_MCR_SetNpc(WIFI_MATCHROOM *wk, u32 view, u32 friendNo) {
    MCR_MOVEOBJ *obj;
    WIFI_2D_MAP_POSITION pos;
    WIFI_2D_MAP_POSITION playerPosition;

    obj = WifiMcr_FreeObjGet(wk);
    WifiMcr_FriendSeatPositionGet(wk, &pos, friendNo - 1);

    if (wk->player != NULL) {
        playerPosition = Wifi2DMap_OBJWorkMatrixGet(wk->player->obj);
        if (playerPosition.x == pos.x && playerPosition.y == pos.y) {
            return NULL;
        }
    }

    WifiMcr_ObjNew(wk, obj, &pos, friendNo, view, WIFI_2D_MAP_WAY_DOWN, WIFI_2D_MAP_OBJST_BUSY);
    WifiMcr_NpcInMoveInit(wk, obj);
    WifiMcr_ObjDrawNew(wk, obj, FALSE);

    return obj;
}

void WIFI_MCR_DelPeopleRequest(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj) {
    Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_WAY);

    obj->move = WifiMcr_NpcOutMove;
    obj->drawFunction = WifiMcr_DrawSpin;
    obj->moveCount = 0;
    obj->moveState = WIFI_MCR_MOVESTATE_NPC_OUT;

    Wifi2DMap_OBJDrawWorkUpdataFlagSet(obj->draw, FALSE);
    Wifi2DMap_OBJDrawWorkSpinAnimStart(obj->draw);
    WifiMcr_RequestCommandSetObj(wk, WIFI_2D_MAP_OBJST_BUSY, obj);
}

void WIFI_MCR_DelPeople(MCR_MOVEOBJ *obj) {
    Wifi2DMap_OBJDrawWorkDel(obj->draw);
    Wifi2DMap_OBJWorkDel(obj->obj);
    MI_CpuFill8(obj, 0, sizeof(MCR_MOVEOBJ));
}

u8 WIFI_MCR_GetFriendNumber(const MCR_MOVEOBJ *obj) {
    return Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_PLID);
}

u32 WIFI_MCR_GetRetWay(const MCR_MOVEOBJ *obj) {
    return Wifi2DMap_OBJToolRetWayGet(Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_WAY));
}

void WIFI_MCR_NpcPauseOn(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj, u32 way) {
    WIFI_2D_MAP_POSITION pos;

    obj->moveTmp = obj->move;
    obj->move = WifiMcr_NpcPauseMove;
    obj->moveStateTmp = obj->moveState;
    obj->moveState = WIFI_MCR_MOVESTATE_NPC_PAUSE;

    WifiMcr_RequestCommandSet(wk, WIFI_2D_MAP_OBJST_NONE, way,
                              Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_PLID));

    Wifi2DMap_OBJDrawWorkUpdataFlagSet(obj->draw, FALSE);
    Wifi2DMap_OBJDrawWorkWaySet(obj->draw, way);

    pos.x = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_X);
    pos.y = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_Y);
    Wifi2DMap_OBJDrawWorkMatrixSet(obj->draw, pos);
}

void WIFI_MCR_NpcPauseOff(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj) {
    if (obj != NULL) {
        if (obj->moveTmp != NULL) {
            obj->move = obj->moveTmp;
            obj->moveTmp = NULL;
            obj->moveState = obj->moveStateTmp;
            Wifi2DMap_OBJDrawWorkUpdataFlagSet(obj->draw, TRUE);
        }
    }
}

void WIFI_MCR_NpcMoveSet(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj, u32 moveId) {
    // A friend that is spinning in takes its move when it has arrived
    if (WifiMcr_NpcMoveSetCheck(obj) == FALSE) {
        obj->moveId = moveId;
        return;
    }

    WifiMcr_NpcMoveInit(wk, obj, moveId);
}

void WIFI_MCR_PCAnimStart(WIFI_MATCHROOM *wk) {
    if (WifiMcr_PlayerFrontPcCheck(wk) == TRUE) {
        s8 pcNumber = WIFI_MCR_GetPlayerOnUnderMapParam(wk);

        pcNumber -= WIFI_MCR_MAPPM_BLOCK0;
        WifiMcr_PcAnimUseStart(&wk->pcAnim, pcNumber);
    }
}

void WIFI_MCR_PCAnimOff(WIFI_MATCHROOM *wk) {
    WifiMcr_PcAnimUseStop(&wk->pcAnim);
}

void WIFI_MCR_PCAnimMain(WIFI_MATCHROOM *wk) {
    if (OS_GetVBlankCount() & 1) {
        WifiMcr_PcAnimMain(wk, &wk->pcAnim);
    }
}

static void WifiMcr_DelPeopleAll(WIFI_MATCHROOM *wk) {
    int i;

    for (i = 0; i < WIFI_MCR_OBJ_MAX; i++) {
        if (wk->objs[i].obj != NULL) {
            WIFI_MCR_DelPeople(&wk->objs[i]);
        }
    }
}

static BOOL WifiMcr_PlayerMoveEndCheck(const WIFI_MATCHROOM *wk) {
    if (Wifi2DMap_OBJWorkDataGet(wk->player->obj, WIFI_2D_MAP_OBJPM_ST) == WIFI_2D_MAP_OBJST_NONE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL WifiMcr_PlayerFrontPcCheck(const WIFI_MATCHROOM *wk) {
    WIFI_2D_MAP_POSITION pos;
    WIFI_2D_MAP_POSITION frontPosition;
    u32 way;
    u32 param;

    pos = Wifi2DMap_OBJWorkMatrixGet(wk->player->obj);
    way = Wifi2DMap_OBJWorkDataGet(wk->player->obj, WIFI_2D_MAP_OBJPM_WAY);
    frontPosition = Wifi2DMap_OBJToolWayPositionGet(pos, way);
    param = Wifi2DMap_MAPSystemParamGet(wk->mapSystem, frontPosition.x / WIFI_2D_MAP_GRID_SIZE,
                                        frontPosition.y / WIFI_2D_MAP_GRID_SIZE);

    if (way == WIFI_2D_MAP_WAY_UP && param == WIFI_MCR_MAPPM_PC) {
        return TRUE;
    }
    return FALSE;
}

static void WifiMcr_RequestCommandMain(WIFI_MATCHROOM *wk) {
    WIFI_2D_MAP_REQCMD req;
    WIFI_2D_MAP_ACTCMD act;

    while (Wifi2DMap_REQCMDQSystemCommandPop(wk->commandQueue, &req) == TRUE) {
        if (Wifi2DMap_JUDGESystemCommandJudge(wk->mapSystem, wk->objSystem, &req, &act) == TRUE) {
            Wifi2DMap_OBJSystemCommandSet(wk->objSystem, &act);
        }
    }
}

static void WifiMcr_MoveObjMoveAll(WIFI_MATCHROOM *wk) {
    int i;

    for (i = 0; i < WIFI_MCR_OBJ_MAX; i++) {
        if (wk->objs[i].obj != NULL) {
            if (wk->objs[i].move(wk, &wk->objs[i]) == TRUE) {
                WIFI_MCR_DelPeople(&wk->objs[i]);
            }
        }
    }
}

static void WifiMcr_MoveObjDrawAll(WIFI_MATCHROOM *wk) {
    int i;

    for (i = 0; i < WIFI_MCR_OBJ_MAX; i++) {
        if (wk->objs[i].obj != NULL) {
            wk->objs[i].drawFunction(wk, &wk->objs[i]);
        }
    }
}

// The character in front of obj, or NULL
static MCR_MOVEOBJ *WifiMcr_HitObjGet(WIFI_MATCHROOM *wk, const MCR_MOVEOBJ *obj, u32 way) {
    const WIFI_2D_MAP_OBJWK *hitObj = Wifi2DMap_OBJSystemHitCheck(obj->obj, wk->objSystem, way);
    int i;

    if (hitObj != NULL) {
        for (i = 0; i < WIFI_MCR_OBJ_MAX; i++) {
            if (wk->objs[i].obj == hitObj) {
                return &wk->objs[i];
            }
        }
    }
    return NULL;
}

static void WifiMcr_ObjDrawInit(WIFI_MATCHROOM *wk, u32 heroView, u32 heapId) {
    wk->objDrawSystem = Wifi2DMap_OBJDrawSystemInit(wk->cellActor.unit, NULL, WIFI_MCR_OBJ_MAX, heroView, 0, 0, heapId);
    Wifi2DMap_OBJDrawSystemUnionResourceSet(wk->objDrawSystem, 2, heapId);
}

static void WifiMcr_ObjDrawExit(WIFI_MATCHROOM *wk) {
    Wifi2DMap_OBJDrawSystemExit(wk->objDrawSystem);
}

static void WifiMcr_ScreenDrawInit(WIFI_MATCHROOM *wk, u32 heapId, ArcTool *arc, u32 mapNumber) {
    // The maps' screens follow each other in the archive
    WIFI_2D_MAP_SCRDRAWINIT init = { 0, 0, 0, 28, 0, 0, 3, 0, ARCID_WIFIP2PMATCH, 26, FALSE };

    init.fileId += mapNumber;
    wk->screenDraw = Wifi2DMap_ScreenDrawSystemInit(wk->cellActor.renderer, wk->unk10, &init, heapId);
}

static void WifiMcr_ScreenDrawExit(WIFI_MATCHROOM *wk) {
    Wifi2DMap_ScreenDrawSystemExit(wk->screenDraw);
}

static void WifiMcr_CellActorInit(MCR_CELL_ACTOR *cellActor, u32 heapId, ArcTool *arc) {
    WifiMcr_CellActorResourceLoad(cellActor, heapId, arc);
    WifiMcr_CellActorActorAdd(cellActor, heapId);
}

static void WifiMcr_CellActorExit(MCR_CELL_ACTOR *cellActor) {
    WifiMcr_CellActorActorDel(cellActor);
    WifiMcr_CellActorResourceFree(cellActor);
}

static void WifiMcr_CellActorResourceLoad(MCR_CELL_ACTOR *cellActor, u32 heapId, ArcTool *arc) {
    WifiMcr_CellActorResourceLoadCore(cellActor, heapId, arc);
}

static void WifiMcr_CellActorResourceFree(MCR_CELL_ACTOR *cellActor) {
    WifiMcr_CellActorResourceFreeCore(cellActor);
}

static void WifiMcr_CellActorActorAdd(MCR_CELL_ACTOR *cellActor, u32 heapId) {
    WifiMcr_CellActorActorAddCore(cellActor, heapId);
}

static void WifiMcr_CellActorActorDel(MCR_CELL_ACTOR *cellActor) {
    WifiMcr_CellActorActorDelCore(cellActor);
}

static void WifiMcr_BgInit(void *unused, u32 heapId) {
}

static void WifiMcr_BgExit(void *unused) {
}

static void WifiMcr_BgLoad(void *unused, u32 heapId, ArcTool *arc, u32 arcId) {
    GFL_BGSystemLoadNCLRDefault(arcId, 7, 0, 0, 0x100, heapId);
    GFL_BGSystemResetStdPalette(0, 0);
    GFL_BGSystemLoadNCGRStatic(arcId, 16, 0, 0, 0, FALSE, heapId);
}

static void WifiMcr_CellActorResourceLoadCore(MCR_CELL_ACTOR *cellActor, u32 heapId, ArcTool *arc) {
    cellActor->chars = CellActorSystem_LoadChars(arc, 17, FALSE, 0, heapId);
    cellActor->palette = CellActorSystem_LoadPlttRange(arc, 8, 0, 11 * 32, 0, 2, heapId);
    cellActor->cellAnims = CellActorSystem_LoadCellAnims(arc, 20, 32, heapId);
}

static void WifiMcr_CellActorResourceFreeCore(MCR_CELL_ACTOR *cellActor) {
    CellActorSystem_FreeChars(cellActor->chars);
    CellActorSystem_FreePltt(cellActor->palette);
    CellActorSystem_FreeCellAnims(cellActor->cellAnims);
}

static void WifiMcr_CellActorActorAddCore(MCR_CELL_ACTOR *cellActor, u32 heapId) {
    CellActorSetup setup;

    setup.x = 1;
    setup.y = 1;
    setup.sequence = 0;
    setup.priority = 0;
    setup.bgPriority = 0;
    cellActor->exitCursor = CellActor_Create(cellActor->unit, cellActor->chars, cellActor->palette,
                                             cellActor->cellAnims, &setup, 0, heapId);

    setup.sequence = 2;
    setup.priority = 254;
    setup.bgPriority = 3;
    cellActor->cursor = CellActor_Create(cellActor->unit, cellActor->chars, cellActor->palette, cellActor->cellAnims,
                                         &setup, 0, heapId);

    CellActor_SetVisible(cellActor->exitCursor, FALSE);
    CellActor_SetVisible(cellActor->cursor, FALSE);
    CellActor_SetAutoAnim(cellActor->exitCursor, TRUE);
    CellActor_SetAutoAnim(cellActor->cursor, TRUE);
}

static void WifiMcr_CellActorActorDelCore(MCR_CELL_ACTOR *cellActor) {
    CellActor_Delete(cellActor->exitCursor);
    CellActor_Delete(cellActor->cursor);
}

static void WifiMcr_ExitCursorOn(WIFI_MATCHROOM *wk) {
    WIFI_2D_MAP_POSITION pos;
    CellActorPosition actorPosition;

    WifiMcr_ExitPositionGet(wk, &pos);
    pos.x += 8;
    pos.y += 32;

    actorPosition.x = pos.x;
    actorPosition.y = pos.y;
    CellActor_SetPosition(wk->cellActor.exitCursor, &actorPosition);
    CellActor_SetVisible(wk->cellActor.exitCursor, TRUE);
}

static void WifiMcr_ExitCursorOff(WIFI_MATCHROOM *wk) {
    CellActor_SetVisible(wk->cellActor.exitCursor, FALSE);
}

static void WifiMcr_CursorSet(WIFI_MATCHROOM *wk, WIFI_2D_MAP_POSITION pos, u32 priority) {
    CellActorPosition actorPosition;

    actorPosition.x = pos.x + 8;
    actorPosition.y = pos.y;
    CellActor_SetPosition(wk->cellActor.cursor, &actorPosition);
    CellActor_SetPriority(wk->cellActor.cursor, priority);
    CellActor_SetVisible(wk->cellActor.cursor, TRUE);
}

static void WifiMcr_CursorHide(WIFI_MATCHROOM *wk) {
    CellActor_SetVisible(wk->cellActor.cursor, FALSE);
}

static BOOL WifiMcr_PlayerOnExitCheck(const WIFI_MATCHROOM *wk) {
    WIFI_2D_MAP_POSITION pos;
    u32 way;
    u32 param;

    if (wk->player == NULL) {
        return FALSE;
    }

    pos = Wifi2DMap_OBJWorkMatrixGet(wk->player->obj);
    way = Wifi2DMap_OBJWorkDataGet(wk->player->obj, WIFI_2D_MAP_OBJPM_WAY);
    param = Wifi2DMap_MAPSystemParamGet(wk->mapSystem, pos.x / WIFI_2D_MAP_GRID_SIZE, pos.y / WIFI_2D_MAP_GRID_SIZE);

    if (param == WIFI_MCR_MAPPM_EXIT && way == WIFI_2D_MAP_WAY_DOWN) {
        return TRUE;
    }
    return FALSE;
}

// A friend's seat is the square of its number in the block that the square below names
static void WifiMcr_FriendSeatPositionGet(const WIFI_MATCHROOM *wk, WIFI_2D_MAP_POSITION *pos, u32 friendIndex) {
    u32 x;
    u32 y;
    u32 gridX;
    u32 gridY;
    u32 block;
    u32 seat;

    seat = friendIndex % WIFI_MCR_BLOCK_FRIEND_NUMBER;
    block = friendIndex / WIFI_MCR_BLOCK_FRIEND_NUMBER;
    gridX = Wifi2DMap_MAPSystemGridXGet(wk->mapSystem);
    gridY = Wifi2DMap_MAPSystemGridYGet(wk->mapSystem);

    for (y = 0; y < gridY; y++) {
        for (x = 0; x < gridX; x++) {
            u32 param = Wifi2DMap_MAPSystemParamGet(wk->mapSystem, x, y);

            if (param == WIFI_MCR_MAPPM_FRIEND0 + seat) {
                param = Wifi2DMap_MAPSystemParamGet(wk->mapSystem, x, y + 1);
                if (param == WIFI_MCR_MAPPM_BLOCK0 + block) {
                    pos->x = x * WIFI_2D_MAP_GRID_SIZE;
                    pos->y = y * WIFI_2D_MAP_GRID_SIZE;
                    return;
                }
            }
        }
    }
}

static void WifiMcr_ExitPositionGet(const WIFI_MATCHROOM *wk, WIFI_2D_MAP_POSITION *pos) {
    u32 x;
    u32 y;
    u32 gridX = Wifi2DMap_MAPSystemGridXGet(wk->mapSystem);
    u32 gridY = Wifi2DMap_MAPSystemGridYGet(wk->mapSystem);

    for (y = 0; y < gridY; y++) {
        for (x = 0; x < gridX; x++) {
            if (Wifi2DMap_MAPSystemParamGet(wk->mapSystem, x, y) == WIFI_MCR_MAPPM_EXIT) {
                pos->x = x * WIFI_2D_MAP_GRID_SIZE;
                pos->y = y * WIFI_2D_MAP_GRID_SIZE;
                return;
            }
        }
    }
}

static MCR_MOVEOBJ *WifiMcr_FreeObjGet(WIFI_MATCHROOM *wk) {
    int i;

    for (i = 0; i < WIFI_MCR_OBJ_MAX; i++) {
        if (wk->objs[i].obj == NULL) {
            return &wk->objs[i];
        }
    }
    return NULL;
}

static void WifiMcr_ObjDrawNew(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj, BOOL hero) {
    obj->draw = Wifi2DMap_OBJDrawWorkNew(wk->objDrawSystem, obj->obj, hero, wk->heapId);

    // A friend spins in
    if (hero == FALSE) {
        Wifi2DMap_OBJDrawWorkUpdataFlagSet(obj->draw, FALSE);
        Wifi2DMap_OBJDrawWorkSpinAnimStart(obj->draw);
        Wifi2DMap_OBJDrawWorkDrawFlagSet(obj->draw, FALSE);
    }
}

static void WifiMcr_ObjNew(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj, const WIFI_2D_MAP_POSITION *pos, u32 friendNo,
                           u16 view, u8 way, u32 status) {
    WIFI_2D_MAP_OBJDATA data;

    data.x = pos->x;
    data.y = pos->y;
    data.playId = friendNo;
    data.status = status;
    data.way = way;
    data.characterId = view;
    obj->obj = Wifi2DMap_OBJWorkNew(wk->objSystem, &data);
}

// Whether the player can talk to the character
static BOOL WifiMcr_ObjAccessCheck(const MCR_MOVEOBJ *obj) {
    switch (obj->moveState) {
    case WIFI_MCR_MOVESTATE_PLAYER:
    case WIFI_MCR_MOVESTATE_NPC_NORMAL:
    case WIFI_MCR_MOVESTATE_NPC_JUMP:
        return TRUE;
    case WIFI_MCR_MOVESTATE_NPC_IN:
    case WIFI_MCR_MOVESTATE_NPC_OUT:
    case WIFI_MCR_MOVESTATE_NPC_PAUSE:
        return FALSE;
    }
    return FALSE;
}

static void WifiMcr_PlayerMoveInit(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj) {
    obj->move = WifiMcr_PlayerMove;
    obj->drawFunction = WifiMcr_DrawNone;
    obj->moveState = WIFI_MCR_MOVESTATE_PLAYER;
    WifiMcr_RequestCommandSetObj(wk, WIFI_2D_MAP_OBJST_NONE, obj);
}

static void WifiMcr_NpcInMoveInit(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj) {
    obj->move = WifiMcr_NpcInMove;
    obj->drawFunction = WifiMcr_DrawSpin;
    obj->moveCount = WIFI_MCR_NPC_SPIN_FRAMES;
    obj->moveState = WIFI_MCR_MOVESTATE_NPC_IN;
}

static void WifiMcr_NpcNormalMoveInit(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj) {
    obj->move = WifiMcr_NpcNormalMove;
    obj->drawFunction = WifiMcr_DrawNone;
    obj->moveCount = GFL_RandomLC(WIFI_MCR_NPC_TURN_WAIT_RANDOM) + WIFI_MCR_NPC_TURN_WAIT_MIN;
    obj->moveState = WIFI_MCR_MOVESTATE_NPC_NORMAL;
    WifiMcr_RequestCommandSetObj(wk, WIFI_2D_MAP_OBJST_NONE, obj);
    Wifi2DMap_OBJDrawWorkUpdataFlagSet(obj->draw, TRUE);
}

static void WifiMcr_NpcJumpMoveInit(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj) {
    obj->move = WifiMcr_NpcJumpMove;
    obj->drawFunction = WifiMcr_DrawJump;
    obj->moveCount = WIFI_MCR_NPC_JUMP_FRAMES;
    obj->moveState = WIFI_MCR_MOVESTATE_NPC_JUMP;
    WifiMcr_RequestCommandSetObj(wk, WIFI_2D_MAP_OBJST_BUSY, obj);
    Wifi2DMap_OBJDrawWorkUpdataFlagSet(obj->draw, FALSE);
}

static void WifiMcr_DrawNone(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj) {
}

// Spinning, the character comes down from, or goes up to, 192 pixels above its square
static void WifiMcr_DrawSpin(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj) {
    WIFI_2D_MAP_POSITION pos;
    WIFI_2D_MAP_POSITION shadowPosition;

    Wifi2DMap_OBJDrawWorkSpinAnimMain(obj->draw);
    if (Wifi2DMap_OBJDrawWorkDrawFlagGet(obj->draw) == FALSE) {
        Wifi2DMap_OBJDrawWorkDrawFlagSet(obj->draw, TRUE);
    }

    pos.x = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_X);
    pos.y = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_Y);
    shadowPosition = pos;

    pos.y += FX_Mul(GFL_MathSinDeg(obj->moveCount), -192 * FX32_ONE) >> FX32_SHIFT;

    Wifi2DMap_OBJDrawWorkMatrixSet(obj->draw, pos);
    Wifi2DMap_OBJDrawWorkShadowMatrixSet(obj->draw, shadowPosition);
}

static void WifiMcr_DrawJump(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj) {
    WIFI_2D_MAP_POSITION pos;
    WIFI_2D_MAP_POSITION shadowPosition;
    s16 count;

    pos.x = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_X);
    pos.y = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_Y);
    shadowPosition = pos;

    count = obj->moveCount - WIFI_MCR_NPC_JUMP_WAIT;
    if (count > 0) {
        u16 degrees;

        count %= WIFI_MCR_NPC_JUMP_ONE;
        degrees = (count * 180) / WIFI_MCR_NPC_JUMP_ONE;
        pos.y -= FX_Mul(GFL_MathSinDeg(degrees), 4 * FX32_ONE) >> FX32_SHIFT;
    }

    Wifi2DMap_OBJDrawWorkMatrixSet(obj->draw, pos);
    Wifi2DMap_OBJDrawWorkShadowMatrixSet(obj->draw, shadowPosition);
    Wifi2DMap_OBJDrawWorkWaySet(obj->draw, WIFI_2D_MAP_WAY_DOWN);
}

static BOOL WifiMcr_PlayerMove(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj) {
    u32 way = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_WAY);
    u32 playId = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_PLID);
    u32 cmd;

    if (Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_ST) != WIFI_2D_MAP_OBJST_NONE) {
        return FALSE;
    }
    if (wk->playerPause == TRUE) {
        return FALSE;
    }

    cmd = (GCTX_HIDGetHeldKeys() & PAD_BUTTON_B) ? WIFI_2D_MAP_OBJST_RUN : WIFI_2D_MAP_OBJST_WALK;

    // A key of another way than the one the player faces only turns the player
    if (GCTX_HIDGetHeldKeys() & PAD_KEY_UP) {
        if (way == WIFI_2D_MAP_WAY_UP) {
            WifiMcr_RequestCommandSet(wk, cmd, way, playId);
        } else {
            WifiMcr_RequestCommandSet(wk, WIFI_2D_MAP_OBJST_TURN, WIFI_2D_MAP_WAY_UP, playId);
        }
    } else if (GCTX_HIDGetHeldKeys() & PAD_KEY_DOWN) {
        if (way == WIFI_2D_MAP_WAY_DOWN) {
            WifiMcr_RequestCommandSet(wk, cmd, way, playId);
        } else {
            WifiMcr_RequestCommandSet(wk, WIFI_2D_MAP_OBJST_TURN, WIFI_2D_MAP_WAY_DOWN, playId);
        }
    } else if (GCTX_HIDGetHeldKeys() & PAD_KEY_LEFT) {
        if (way == WIFI_2D_MAP_WAY_LEFT) {
            WifiMcr_RequestCommandSet(wk, cmd, way, playId);
        } else {
            WifiMcr_RequestCommandSet(wk, WIFI_2D_MAP_OBJST_TURN, WIFI_2D_MAP_WAY_LEFT, playId);
        }
    } else if (GCTX_HIDGetHeldKeys() & PAD_KEY_RIGHT) {
        if (way == WIFI_2D_MAP_WAY_RIGHT) {
            WifiMcr_RequestCommandSet(wk, cmd, way, playId);
        } else {
            WifiMcr_RequestCommandSet(wk, WIFI_2D_MAP_OBJST_TURN, WIFI_2D_MAP_WAY_RIGHT, playId);
        }
    }

    return FALSE;
}

static BOOL WifiMcr_NpcInMove(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj) {
    obj->moveCount--;
    if (obj->moveCount <= 0) {
        u32 playerId;
        u32 friendNo;

        Wifi2DMap_OBJDrawWorkSpinAnimEnd(obj->draw);
        Wifi2DMap_OBJDrawWorkUpdataFlagSet(obj->draw, TRUE);

        playerId = Wifi2DMap_OBJWorkDataGet(wk->player->obj, WIFI_2D_MAP_OBJPM_PLID);
        friendNo = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_PLID);
        if (friendNo == playerId) {
            WifiMcr_PlayerMoveInit(wk, obj);
        } else {
            WifiMcr_NpcMoveInit(wk, obj, obj->moveId);
        }
    }
    return FALSE;
}

static BOOL WifiMcr_NpcOutMove(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj) {
    obj->moveCount++;
    if (obj->moveCount > WIFI_MCR_NPC_SPIN_FRAMES) {
        return TRUE;
    }
    return FALSE;
}

static BOOL WifiMcr_NpcNormalMove(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj) {
    obj->moveCount--;
    if (obj->moveCount <= 0) {
        u32 way;

        obj->moveCount = GFL_RandomLC(WIFI_MCR_NPC_TURN_WAIT_RANDOM) + WIFI_MCR_NPC_TURN_WAIT_MIN;
        way = GFL_RandomLC(WIFI_2D_MAP_WAY_NUMBER);
        WifiMcr_RequestCommandSet(wk, WIFI_2D_MAP_OBJST_NONE, way,
                                  Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_PLID));
    }
    return FALSE;
}

static BOOL WifiMcr_NpcJumpMove(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj) {
    obj->moveCount--;
    if (obj->moveCount < 0) {
        obj->moveCount = WIFI_MCR_NPC_JUMP_FRAMES;
    }
    return FALSE;
}

static BOOL WifiMcr_NpcPauseMove(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj) {
    return FALSE;
}

static void WifiMcr_RequestCommandSet(WIFI_MATCHROOM *wk, u32 cmd, u32 way, u32 playId) {
    WIFI_2D_MAP_REQCMD req;

    req.cmd = cmd;
    req.way = way;
    req.playId = playId;
    Wifi2DMap_REQCMDQSystemCommandPush(wk->commandQueue, &req);
}

// Asks for cmd with the way the character faces
static void WifiMcr_RequestCommandSetObj(WIFI_MATCHROOM *wk, u32 cmd, const MCR_MOVEOBJ *obj) {
    u32 way = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_WAY);
    u32 playId = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_PLID);

    WifiMcr_RequestCommandSet(wk, cmd, way, playId);
}

// Whether the character is done spinning
static BOOL WifiMcr_NpcMoveSetCheck(const MCR_MOVEOBJ *obj) {
    if (obj->drawFunction != WifiMcr_DrawSpin) {
        return TRUE;
    }
    return FALSE;
}

static void WifiMcr_NpcMoveInit(WIFI_MATCHROOM *wk, MCR_MOVEOBJ *obj, u32 moveId) {
    switch (moveId) {
    case WIFI_MCR_NPC_MOVE_NORMAL:
        WifiMcr_NpcNormalMoveInit(wk, obj);
        break;
    case WIFI_MCR_NPC_MOVE_JUMP:
        WifiMcr_NpcJumpMoveInit(wk, obj);
        break;
    }
    obj->moveId = moveId;
}

static void WifiMcr_PcAnimInit(WIFI_MATCHROOM *wk, MCR_PCANM *anm, ArcTool *arc, u32 arcId) {
    MI_CpuFill8(anm, 0, sizeof(MCR_PCANM));

    anm->buffer = GFL_G2DIOReadNCLR(arcId, 9, &anm->palette, wk->heapId);
    anm->frame = 0;
    anm->freeBits = (1 << WIFI_MCR_PC_NUMBER) - 1;
    anm->wait = sWifiMcrPcAnimFreeWait[anm->frame];
}

static void WifiMcr_PcAnimExit(WIFI_MATCHROOM *wk, MCR_PCANM *anm) {
    GFL_HeapFree(anm->buffer);
    MI_CpuFill8(anm, 0, sizeof(MCR_PCANM));
}

static void WifiMcr_PcAnimMain(WIFI_MATCHROOM *wk, MCR_PCANM *anm) {
    WifiMcr_PcAnimFreeMain(anm);
    WifiMcr_PcAnimUseMain(anm);
}

// The screens of the PCs nobody uses blink
static void WifiMcr_PcAnimFreeMain(MCR_PCANM *anm) {
    anm->wait--;
    if (anm->wait <= 0) {
        u32 color;
        int i;

        anm->frame = (anm->frame + 1) % 2;
        anm->wait = sWifiMcrPcAnimFreeWait[anm->frame];

        if (anm->frame == 1) {
            color = 2;
        } else {
            color = 1;
        }

        for (i = 0; i < WIFI_MCR_PC_NUMBER; i++) {
            if (anm->freeBits & (1 << i)) {
                NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_MAIN, WIFI_MCR_PCANM_COLOR(i),
                                                   WifiMcr_PcAnimColorGet(anm, color), sizeof(u16));
            }
        }
    }
}

static void WifiMcr_PcAnimUseMain(MCR_PCANM *anm) {
    u32 trans = FALSE;
    u32 color = 0;
    BOOL next = FALSE;

    if (sWifiMcrPcAnimSteps[anm->seq].timed == TRUE) {
        anm->sequenceWait--;
        if (anm->sequenceWait <= 0) {
            next = TRUE;
        }
    } else {
        if (anm->nextRequest) {
            anm->nextRequest = FALSE;
            next = TRUE;
        }
    }

    if (next) {
        anm->seq++;
        if (anm->seq >= WIFI_MCR_PCANM_STEP_NUMBER) {
            WifiMcr_PcAnimUseEnd(anm);
            return;
        }

        anm->sequenceWait = sWifiMcrPcAnimSteps[anm->seq].wait;
        trans = sWifiMcrPcAnimSteps[anm->seq].trans;
        color = sWifiMcrPcAnimSteps[anm->seq].color;
    }

    if (trans) {
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_MAIN, WIFI_MCR_PCANM_COLOR(anm->pcNumber),
                                           WifiMcr_PcAnimColorGet(anm, color), sizeof(u16));
    }
}

static const u16 *WifiMcr_PcAnimColorGet(const MCR_PCANM *anm, u32 color) {
    const u16 *colors = anm->palette->pRawData;

    return &colors[color + 1];
}

// The PC goes back to blinking
static void WifiMcr_PcAnimUseEnd(MCR_PCANM *anm) {
    anm->freeBits |= 1 << anm->pcNumber;
    anm->pcNumber = 0;
    anm->seq = 0;
    anm->sequenceWait = 0;
    anm->nextRequest = FALSE;
}

static void WifiMcr_PcAnimNextRequest(MCR_PCANM *anm) {
    anm->nextRequest = TRUE;
}

static void WifiMcr_PcAnimUseStart(MCR_PCANM *anm, u8 pcNumber) {
    if (anm->seq != 0) {
        WifiMcr_PcAnimUseEnd(anm);
    }

    anm->pcNumber = pcNumber;
    anm->freeBits ^= 1 << pcNumber;
    WifiMcr_PcAnimNextRequest(anm);
}

static void WifiMcr_PcAnimUseStop(MCR_PCANM *anm) {
    if (anm->seq != 0) {
        WifiMcr_PcAnimNextRequest(anm);
    }
}
