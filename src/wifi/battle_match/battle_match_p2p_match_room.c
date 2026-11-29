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

static BOOL WifiMcr_PlayerKeyCheck(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj);
static void WifiMcr_PlayerKeyCheckAll(WIFI_MATCHROOM *work);
static void WifiMcr_DelPeopleAll(WIFI_MATCHROOM *work);
static BOOL WifiMcr_PlayerMoveEndCheck(const WIFI_MATCHROOM *work);
static BOOL WifiMcr_PlayerFrontPcCheck(const WIFI_MATCHROOM *work);
static void WifiMcr_RequestCommandMain(WIFI_MATCHROOM *work);
static void WifiMcr_MoveObjMoveAll(WIFI_MATCHROOM *work);
static void WifiMcr_MoveObjDrawAll(WIFI_MATCHROOM *work);
static MCR_MOVEOBJ *WifiMcr_HitObjGet(WIFI_MATCHROOM *work, const MCR_MOVEOBJ *obj, u32 way);
static void WifiMcr_ObjDrawInit(WIFI_MATCHROOM *work, u32 heroView, u32 heapId);
static void WifiMcr_ObjDrawExit(WIFI_MATCHROOM *work);
static void WifiMcr_ScreenDrawInit(WIFI_MATCHROOM *work, u32 heapId, ArcTool *arc, u32 mapNumber);
static void WifiMcr_ScreenDrawExit(WIFI_MATCHROOM *work);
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
static void WifiMcr_ExitCursorOn(WIFI_MATCHROOM *work);
static void WifiMcr_ExitCursorOff(WIFI_MATCHROOM *work);
static void WifiMcr_CursorSet(WIFI_MATCHROOM *work, WIFI_2D_MAP_POSITION pos, u32 priority);
static void WifiMcr_CursorHide(WIFI_MATCHROOM *work);
static BOOL WifiMcr_PlayerOnExitCheck(const WIFI_MATCHROOM *work);
static void WifiMcr_FriendSeatPositionGet(const WIFI_MATCHROOM *work, WIFI_2D_MAP_POSITION *pos, u32 friendIndex);
static void WifiMcr_ExitPositionGet(const WIFI_MATCHROOM *work, WIFI_2D_MAP_POSITION *pos);
static MCR_MOVEOBJ *WifiMcr_FreeObjGet(WIFI_MATCHROOM *work);
static void WifiMcr_ObjDrawNew(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj, BOOL hero);
static void WifiMcr_ObjNew(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj, const WIFI_2D_MAP_POSITION *pos, u32 friendNumber,
                           u16 view, u8 way, u32 status);
static BOOL WifiMcr_ObjAccessCheck(const MCR_MOVEOBJ *obj);
static void WifiMcr_PlayerMoveInit(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj);
static void WifiMcr_NpcInMoveInit(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj);
static void WifiMcr_NpcNormalMoveInit(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj);
static void WifiMcr_NpcJumpMoveInit(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj);
static void WifiMcr_DrawNone(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj);
static void WifiMcr_DrawSpin(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj);
static void WifiMcr_DrawJump(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj);
static BOOL WifiMcr_PlayerMove(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj);
static BOOL WifiMcr_NpcInMove(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj);
static BOOL WifiMcr_NpcOutMove(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj);
static BOOL WifiMcr_NpcNormalMove(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj);
static BOOL WifiMcr_NpcJumpMove(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj);
static BOOL WifiMcr_NpcPauseMove(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj);
static void WifiMcr_RequestCommandSet(WIFI_MATCHROOM *work, u32 cmd, u32 way, u32 playId);
static void WifiMcr_RequestCommandSetObj(WIFI_MATCHROOM *work, u32 cmd, const MCR_MOVEOBJ *obj);
static BOOL WifiMcr_NpcMoveSetCheck(const MCR_MOVEOBJ *obj);
static void WifiMcr_NpcMoveInit(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj, u32 moveId);
static void WifiMcr_PcAnimInit(WIFI_MATCHROOM *work, MCR_PCANM *anm, ArcTool *arc, u32 arcId);
static void WifiMcr_PcAnimExit(WIFI_MATCHROOM *work, MCR_PCANM *anm);
static void WifiMcr_PcAnimMain(WIFI_MATCHROOM *work, MCR_PCANM *anm);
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

void WIFI_MCR_Init(WIFI_MATCHROOM *work, u32 heapId, ArcTool *arc, u32 heroView, u32 friendNumber, u32 arcId,
                   CellActorUnit *unit, CellActorRenderer *renderer) {
    u32 mapNumber = 0;
    WIFI_MCR_MAPSIZE size;

    MI_CpuFill8(work, 0, sizeof(WIFI_MATCHROOM));

    if (friendNumber != 0) {
        mapNumber = (friendNumber - 1) / WIFI_MCR_BLOCK_FRIEND_NUMBER;
    }

    work->heapId = heapId;
    work->cellActor.unit = unit;
    work->cellActor.renderer = renderer;

    WifiMcr_CellActorInit(&work->cellActor, heapId, arc);
    WifiMcr_BgInit(work->unk10, heapId);

    size = WIFI_MCR_MapSizeGet(mapNumber);
    work->mapSystem = Wifi2DMap_MAPSystemInit(size.x, size.y, heapId);
    Wifi2DMap_MAPSystemDataSet(work->mapSystem, WIFI_MCR_MapDataGet(mapNumber));

    work->objSystem = Wifi2DMap_OBJSystemInit(WIFI_MCR_OBJ_MAX, heapId);
    WifiMcr_ObjDrawInit(work, heroView, heapId);
    Wifi2DMap_SCROLLSystemDataInit(&work->scroll);
    WifiMcr_ScreenDrawInit(work, heapId, arc, mapNumber);
    WifiMcr_BgLoad(work->unk10, heapId, arc, arcId);
    WifiMcr_PcAnimInit(work, &work->pcAnim, arc, arcId);
    work->commandQueue = Wifi2DMap_REQCMDQSystemInit(128, heapId);

    work->init = TRUE;
}

void WIFI_MCR_Dest(WIFI_MATCHROOM *work) {
    Wifi2DMap_REQCMDQSystemExit(work->commandQueue);
    WifiMcr_ScreenDrawExit(work);
    WifiMcr_PcAnimExit(work, &work->pcAnim);
    WifiMcr_DelPeopleAll(work);
    WifiMcr_ObjDrawExit(work);
    Wifi2DMap_OBJSystemExit(work->objSystem);
    Wifi2DMap_MAPSystemExit(work->mapSystem);
    WifiMcr_CellActorExit(&work->cellActor);
    WifiMcr_BgExit(work->unk10);
    MI_CpuFill8(work, 0, sizeof(WIFI_MATCHROOM));
}

BOOL WIFI_MCR_GetInitFlag(const WIFI_MATCHROOM *work) {
    return work->init;
}

u32 WIFI_MCR_Main(WIFI_MATCHROOM *work) {
    // The room runs at 30 frames a second
    if (OS_GetVBlankCount() & 1) {
        Wifi2DMap_OBJSystemMain(work->objSystem);
        WifiMcr_MoveObjMoveAll(work);
        WifiMcr_RequestCommandMain(work);
        Wifi2DMap_ScriptContSystemMain(&work->scroll, work->player->obj);
        Wifi2DMap_ScreenDrawSystemMain(work->screenDraw, &work->scroll);
        Wifi2DMap_OBJDrawSystemUpdata(work->objDrawSystem);
        WifiMcr_MoveObjDrawAll(work);
        WifiMcr_ExitCursorOff(work);
    }

    if (WifiMcr_PlayerMoveEndCheck(work) == TRUE) {
        WifiMcr_PlayerKeyCheckAll(work);

        if (WifiMcr_PlayerOnExitCheck(work) == TRUE) {
            WifiMcr_ExitCursorOn(work);
            if (GCTX_HIDGetHeldKeys() & PAD_KEY_DOWN) {
                return WIFI_MCR_RET_CANCEL;
            }
        }

        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            if (WIFI_MCR_PlayerSelect(work) != 0) {
                return WIFI_MCR_RET_SELECT;
            }
            if (WifiMcr_PlayerFrontPcCheck(work) == TRUE) {
                return WIFI_MCR_RET_MYSELECT;
            }
        }
    }

    return WIFI_MCR_RET_NONE;
}

static BOOL WifiMcr_PlayerKeyCheck(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj) {
    u32 way = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_WAY);

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        MCR_MOVEOBJ *hitObj = WifiMcr_HitObjGet(work, obj, way);
        u32 friendNumber;

        if (hitObj != NULL) {
            if (WifiMcr_ObjAccessCheck(hitObj) == TRUE) {
                friendNumber = Wifi2DMap_OBJWorkDataGet(hitObj->obj, WIFI_2D_MAP_OBJPM_PLID);
            } else {
                friendNumber = 0;
            }
        } else {
            friendNumber = 0;
        }
        obj->accessFriend = friendNumber;
    }

    return TRUE;
}

static void WifiMcr_PlayerKeyCheckAll(WIFI_MATCHROOM *work) {
    int i;

    for (i = 0; i < WIFI_MCR_OBJ_MAX; i++) {
        if (work->objs[i].obj != NULL) {
            WifiMcr_PlayerKeyCheck(work, &work->objs[i]);
        }
    }
}

u8 WIFI_MCR_PlayerSelect(const WIFI_MATCHROOM *work) {
    return work->player->accessFriend;
}

u32 WIFI_MCR_GetPlayerOnMapParam(const WIFI_MATCHROOM *work) {
    WIFI_2D_MAP_POSITION pos;

    pos = Wifi2DMap_OBJWorkMatrixGet(work->player->obj);
    return Wifi2DMap_MAPSystemParamGet(work->mapSystem, pos.x / WIFI_2D_MAP_GRID_SIZE, pos.y / WIFI_2D_MAP_GRID_SIZE);
}

u32 WIFI_MCR_GetPlayerOnUnderMapParam(const WIFI_MATCHROOM *work) {
    WIFI_2D_MAP_POSITION pos;

    pos = Wifi2DMap_OBJWorkMatrixGet(work->player->obj);
    return Wifi2DMap_MAPSystemParamGet(work->mapSystem, pos.x / WIFI_2D_MAP_GRID_SIZE,
                                       pos.y / WIFI_2D_MAP_GRID_SIZE + 1);
}

void WIFI_MCR_CursorOn(WIFI_MATCHROOM *work, const MCR_MOVEOBJ *obj) {
    WIFI_2D_MAP_POSITION pos;
    u32 priority;

    pos = Wifi2DMap_OBJWorkMatrixGet(obj->obj);
    priority = Wifi2DMap_OBJDrawWorkDrawPriGet(obj->draw);
    WifiMcr_CursorSet(work, pos, priority - 2);
    Wifi2DMap_OBJDrawWorkShadowDrawFlagSet(obj->draw, FALSE);
}

void WIFI_MCR_ShadowOn(WIFI_MATCHROOM *work, const MCR_MOVEOBJ *obj) {
    Wifi2DMap_OBJDrawWorkShadowDrawFlagSet(obj->draw, TRUE);
}

void WIFI_MCR_CursorOff(WIFI_MATCHROOM *work) {
    WifiMcr_CursorHide(work);
}

void WIFI_MCR_PlayerMovePause(WIFI_MATCHROOM *work, BOOL pause) {
    work->playerPause = pause;
}

BOOL WIFI_MCR_PlayerMovePauseGet(const WIFI_MATCHROOM *work) {
    return work->playerPause;
}

MCR_MOVEOBJ *WIFI_MCR_SetPlayer(WIFI_MATCHROOM *work, u32 view) {
    MCR_MOVEOBJ *obj;
    WIFI_2D_MAP_POSITION pos;

    obj = WifiMcr_FreeObjGet(work);
    work->player = obj;

    WifiMcr_ExitPositionGet(work, &pos);
    WifiMcr_ObjNew(work, obj, &pos, 0, view, WIFI_2D_MAP_WAY_UP, WIFI_2D_MAP_OBJST_NONE);
    WifiMcr_PlayerMoveInit(work, obj);
    WifiMcr_ObjDrawNew(work, obj, TRUE);

    Wifi2DMap_ScriptContSystemMain(&work->scroll, work->player->obj);
    Wifi2DMap_ScreenDrawSystemMain(work->screenDraw, &work->scroll);

    return obj;
}

MCR_MOVEOBJ *WIFI_MCR_SetNpc(WIFI_MATCHROOM *work, u32 view, u32 friendNumber) {
    MCR_MOVEOBJ *obj;
    WIFI_2D_MAP_POSITION pos;
    WIFI_2D_MAP_POSITION playerPosition;

    obj = WifiMcr_FreeObjGet(work);
    WifiMcr_FriendSeatPositionGet(work, &pos, friendNumber - 1);

    if (work->player != NULL) {
        playerPosition = Wifi2DMap_OBJWorkMatrixGet(work->player->obj);
        if (playerPosition.x == pos.x && playerPosition.y == pos.y) {
            return NULL;
        }
    }

    WifiMcr_ObjNew(work, obj, &pos, friendNumber, view, WIFI_2D_MAP_WAY_DOWN, WIFI_2D_MAP_OBJST_BUSY);
    WifiMcr_NpcInMoveInit(work, obj);
    WifiMcr_ObjDrawNew(work, obj, FALSE);

    return obj;
}

void WIFI_MCR_DelPeopleRequest(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj) {
    Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_WAY);

    obj->move = WifiMcr_NpcOutMove;
    obj->drawFunction = WifiMcr_DrawSpin;
    obj->moveCount = 0;
    obj->moveState = WIFI_MCR_MOVESTATE_NPC_OUT;

    Wifi2DMap_OBJDrawWorkUpdataFlagSet(obj->draw, FALSE);
    Wifi2DMap_OBJDrawWorkSpinAnimStart(obj->draw);
    WifiMcr_RequestCommandSetObj(work, WIFI_2D_MAP_OBJST_BUSY, obj);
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

void WIFI_MCR_NpcPauseOn(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj, u32 way) {
    WIFI_2D_MAP_POSITION pos;

    obj->moveTmp = obj->move;
    obj->move = WifiMcr_NpcPauseMove;
    obj->moveStateTmp = obj->moveState;
    obj->moveState = WIFI_MCR_MOVESTATE_NPC_PAUSE;

    WifiMcr_RequestCommandSet(work, WIFI_2D_MAP_OBJST_NONE, way,
                              Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_PLID));

    Wifi2DMap_OBJDrawWorkUpdataFlagSet(obj->draw, FALSE);
    Wifi2DMap_OBJDrawWorkWaySet(obj->draw, way);

    pos.x = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_X);
    pos.y = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_Y);
    Wifi2DMap_OBJDrawWorkMatrixSet(obj->draw, pos);
}

void WIFI_MCR_NpcPauseOff(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj) {
    if (obj != NULL) {
        if (obj->moveTmp != NULL) {
            obj->move = obj->moveTmp;
            obj->moveTmp = NULL;
            obj->moveState = obj->moveStateTmp;
            Wifi2DMap_OBJDrawWorkUpdataFlagSet(obj->draw, TRUE);
        }
    }
}

void WIFI_MCR_NpcMoveSet(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj, u32 moveId) {
    // A friend that is spinning in takes its move when it has arrived
    if (WifiMcr_NpcMoveSetCheck(obj) == FALSE) {
        obj->moveId = moveId;
        return;
    }

    WifiMcr_NpcMoveInit(work, obj, moveId);
}

void WIFI_MCR_PCAnimStart(WIFI_MATCHROOM *work) {
    if (WifiMcr_PlayerFrontPcCheck(work) == TRUE) {
        s8 pcNumber = WIFI_MCR_GetPlayerOnUnderMapParam(work);

        pcNumber -= WIFI_MCR_MAPPM_BLOCK0;
        WifiMcr_PcAnimUseStart(&work->pcAnim, pcNumber);
    }
}

void WIFI_MCR_PCAnimOff(WIFI_MATCHROOM *work) {
    WifiMcr_PcAnimUseStop(&work->pcAnim);
}

void WIFI_MCR_PCAnimMain(WIFI_MATCHROOM *work) {
    if (OS_GetVBlankCount() & 1) {
        WifiMcr_PcAnimMain(work, &work->pcAnim);
    }
}

static void WifiMcr_DelPeopleAll(WIFI_MATCHROOM *work) {
    int i;

    for (i = 0; i < WIFI_MCR_OBJ_MAX; i++) {
        if (work->objs[i].obj != NULL) {
            WIFI_MCR_DelPeople(&work->objs[i]);
        }
    }
}

static BOOL WifiMcr_PlayerMoveEndCheck(const WIFI_MATCHROOM *work) {
    if (Wifi2DMap_OBJWorkDataGet(work->player->obj, WIFI_2D_MAP_OBJPM_ST) == WIFI_2D_MAP_OBJST_NONE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL WifiMcr_PlayerFrontPcCheck(const WIFI_MATCHROOM *work) {
    WIFI_2D_MAP_POSITION pos;
    WIFI_2D_MAP_POSITION frontPosition;
    u32 way;
    u32 param;

    pos = Wifi2DMap_OBJWorkMatrixGet(work->player->obj);
    way = Wifi2DMap_OBJWorkDataGet(work->player->obj, WIFI_2D_MAP_OBJPM_WAY);
    frontPosition = Wifi2DMap_OBJToolWayPositionGet(pos, way);
    param = Wifi2DMap_MAPSystemParamGet(work->mapSystem, frontPosition.x / WIFI_2D_MAP_GRID_SIZE,
                                        frontPosition.y / WIFI_2D_MAP_GRID_SIZE);

    if (way == WIFI_2D_MAP_WAY_UP && param == WIFI_MCR_MAPPM_PC) {
        return TRUE;
    }
    return FALSE;
}

static void WifiMcr_RequestCommandMain(WIFI_MATCHROOM *work) {
    WIFI_2D_MAP_REQCMD req;
    WIFI_2D_MAP_ACTCMD actor;

    while (Wifi2DMap_REQCMDQSystemCommandPop(work->commandQueue, &req) == TRUE) {
        if (Wifi2DMap_JUDGESystemCommandJudge(work->mapSystem, work->objSystem, &req, &actor) == TRUE) {
            Wifi2DMap_OBJSystemCommandSet(work->objSystem, &actor);
        }
    }
}

static void WifiMcr_MoveObjMoveAll(WIFI_MATCHROOM *work) {
    int i;

    for (i = 0; i < WIFI_MCR_OBJ_MAX; i++) {
        if (work->objs[i].obj != NULL) {
            if (work->objs[i].move(work, &work->objs[i]) == TRUE) {
                WIFI_MCR_DelPeople(&work->objs[i]);
            }
        }
    }
}

static void WifiMcr_MoveObjDrawAll(WIFI_MATCHROOM *work) {
    int i;

    for (i = 0; i < WIFI_MCR_OBJ_MAX; i++) {
        if (work->objs[i].obj != NULL) {
            work->objs[i].drawFunction(work, &work->objs[i]);
        }
    }
}

// The character in front of obj, or NULL
static MCR_MOVEOBJ *WifiMcr_HitObjGet(WIFI_MATCHROOM *work, const MCR_MOVEOBJ *obj, u32 way) {
    const WIFI_2D_MAP_OBJWK *hitObj = Wifi2DMap_OBJSystemHitCheck(obj->obj, work->objSystem, way);
    int i;

    if (hitObj != NULL) {
        for (i = 0; i < WIFI_MCR_OBJ_MAX; i++) {
            if (work->objs[i].obj == hitObj) {
                return &work->objs[i];
            }
        }
    }
    return NULL;
}

static void WifiMcr_ObjDrawInit(WIFI_MATCHROOM *work, u32 heroView, u32 heapId) {
    work->objDrawSystem =
        Wifi2DMap_OBJDrawSystemInit(work->cellActor.unit, NULL, WIFI_MCR_OBJ_MAX, heroView, 0, 0, heapId);
    Wifi2DMap_OBJDrawSystemUnionResourceSet(work->objDrawSystem, 2, heapId);
}

static void WifiMcr_ObjDrawExit(WIFI_MATCHROOM *work) {
    Wifi2DMap_OBJDrawSystemExit(work->objDrawSystem);
}

static void WifiMcr_ScreenDrawInit(WIFI_MATCHROOM *work, u32 heapId, ArcTool *arc, u32 mapNumber) {
    // The maps' screens follow each other in the archive
    WIFI_2D_MAP_SCRDRAWINIT init = { 0, 0, 0, 28, 0, 0, 3, 0, ARCID_WIFIP2PMATCH, 26, FALSE };

    init.fileId += mapNumber;
    work->screenDraw = Wifi2DMap_ScreenDrawSystemInit(work->cellActor.renderer, work->unk10, &init, heapId);
}

static void WifiMcr_ScreenDrawExit(WIFI_MATCHROOM *work) {
    Wifi2DMap_ScreenDrawSystemExit(work->screenDraw);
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

static void WifiMcr_ExitCursorOn(WIFI_MATCHROOM *work) {
    WIFI_2D_MAP_POSITION pos;
    CellActorPosition actorPosition;

    WifiMcr_ExitPositionGet(work, &pos);
    pos.x += 8;
    pos.y += 32;

    actorPosition.x = pos.x;
    actorPosition.y = pos.y;
    CellActor_SetPosition(work->cellActor.exitCursor, &actorPosition);
    CellActor_SetVisible(work->cellActor.exitCursor, TRUE);
}

static void WifiMcr_ExitCursorOff(WIFI_MATCHROOM *work) {
    CellActor_SetVisible(work->cellActor.exitCursor, FALSE);
}

static void WifiMcr_CursorSet(WIFI_MATCHROOM *work, WIFI_2D_MAP_POSITION pos, u32 priority) {
    CellActorPosition actorPosition;

    actorPosition.x = pos.x + 8;
    actorPosition.y = pos.y;
    CellActor_SetPosition(work->cellActor.cursor, &actorPosition);
    CellActor_SetPriority(work->cellActor.cursor, priority);
    CellActor_SetVisible(work->cellActor.cursor, TRUE);
}

static void WifiMcr_CursorHide(WIFI_MATCHROOM *work) {
    CellActor_SetVisible(work->cellActor.cursor, FALSE);
}

static BOOL WifiMcr_PlayerOnExitCheck(const WIFI_MATCHROOM *work) {
    WIFI_2D_MAP_POSITION pos;
    u32 way;
    u32 param;

    if (work->player == NULL) {
        return FALSE;
    }

    pos = Wifi2DMap_OBJWorkMatrixGet(work->player->obj);
    way = Wifi2DMap_OBJWorkDataGet(work->player->obj, WIFI_2D_MAP_OBJPM_WAY);
    param = Wifi2DMap_MAPSystemParamGet(work->mapSystem, pos.x / WIFI_2D_MAP_GRID_SIZE, pos.y / WIFI_2D_MAP_GRID_SIZE);

    if (param == WIFI_MCR_MAPPM_EXIT && way == WIFI_2D_MAP_WAY_DOWN) {
        return TRUE;
    }
    return FALSE;
}

// A friend's seat is the square of its number in the block that the square below names
static void WifiMcr_FriendSeatPositionGet(const WIFI_MATCHROOM *work, WIFI_2D_MAP_POSITION *pos, u32 friendIndex) {
    u32 x;
    u32 y;
    u32 gridX;
    u32 gridY;
    u32 block;
    u32 seat;

    seat = friendIndex % WIFI_MCR_BLOCK_FRIEND_NUMBER;
    block = friendIndex / WIFI_MCR_BLOCK_FRIEND_NUMBER;
    gridX = Wifi2DMap_MAPSystemGridXGet(work->mapSystem);
    gridY = Wifi2DMap_MAPSystemGridYGet(work->mapSystem);

    for (y = 0; y < gridY; y++) {
        for (x = 0; x < gridX; x++) {
            u32 param = Wifi2DMap_MAPSystemParamGet(work->mapSystem, x, y);

            if (param == WIFI_MCR_MAPPM_FRIEND0 + seat) {
                param = Wifi2DMap_MAPSystemParamGet(work->mapSystem, x, y + 1);
                if (param == WIFI_MCR_MAPPM_BLOCK0 + block) {
                    pos->x = x * WIFI_2D_MAP_GRID_SIZE;
                    pos->y = y * WIFI_2D_MAP_GRID_SIZE;
                    return;
                }
            }
        }
    }
}

static void WifiMcr_ExitPositionGet(const WIFI_MATCHROOM *work, WIFI_2D_MAP_POSITION *pos) {
    u32 x;
    u32 y;
    u32 gridX = Wifi2DMap_MAPSystemGridXGet(work->mapSystem);
    u32 gridY = Wifi2DMap_MAPSystemGridYGet(work->mapSystem);

    for (y = 0; y < gridY; y++) {
        for (x = 0; x < gridX; x++) {
            if (Wifi2DMap_MAPSystemParamGet(work->mapSystem, x, y) == WIFI_MCR_MAPPM_EXIT) {
                pos->x = x * WIFI_2D_MAP_GRID_SIZE;
                pos->y = y * WIFI_2D_MAP_GRID_SIZE;
                return;
            }
        }
    }
}

static MCR_MOVEOBJ *WifiMcr_FreeObjGet(WIFI_MATCHROOM *work) {
    int i;

    for (i = 0; i < WIFI_MCR_OBJ_MAX; i++) {
        if (work->objs[i].obj == NULL) {
            return &work->objs[i];
        }
    }
    return NULL;
}

static void WifiMcr_ObjDrawNew(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj, BOOL hero) {
    obj->draw = Wifi2DMap_OBJDrawWorkNew(work->objDrawSystem, obj->obj, hero, work->heapId);

    // A friend spins in
    if (hero == FALSE) {
        Wifi2DMap_OBJDrawWorkUpdataFlagSet(obj->draw, FALSE);
        Wifi2DMap_OBJDrawWorkSpinAnimStart(obj->draw);
        Wifi2DMap_OBJDrawWorkDrawFlagSet(obj->draw, FALSE);
    }
}

static void WifiMcr_ObjNew(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj, const WIFI_2D_MAP_POSITION *pos, u32 friendNumber,
                           u16 view, u8 way, u32 status) {
    WIFI_2D_MAP_OBJDATA data;

    data.x = pos->x;
    data.y = pos->y;
    data.playId = friendNumber;
    data.status = status;
    data.way = way;
    data.characterId = view;
    obj->obj = Wifi2DMap_OBJWorkNew(work->objSystem, &data);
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

static void WifiMcr_PlayerMoveInit(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj) {
    obj->move = WifiMcr_PlayerMove;
    obj->drawFunction = WifiMcr_DrawNone;
    obj->moveState = WIFI_MCR_MOVESTATE_PLAYER;
    WifiMcr_RequestCommandSetObj(work, WIFI_2D_MAP_OBJST_NONE, obj);
}

static void WifiMcr_NpcInMoveInit(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj) {
    obj->move = WifiMcr_NpcInMove;
    obj->drawFunction = WifiMcr_DrawSpin;
    obj->moveCount = WIFI_MCR_NPC_SPIN_FRAMES;
    obj->moveState = WIFI_MCR_MOVESTATE_NPC_IN;
}

static void WifiMcr_NpcNormalMoveInit(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj) {
    obj->move = WifiMcr_NpcNormalMove;
    obj->drawFunction = WifiMcr_DrawNone;
    obj->moveCount = GFL_RandomLC(WIFI_MCR_NPC_TURN_WAIT_RANDOM) + WIFI_MCR_NPC_TURN_WAIT_MIN;
    obj->moveState = WIFI_MCR_MOVESTATE_NPC_NORMAL;
    WifiMcr_RequestCommandSetObj(work, WIFI_2D_MAP_OBJST_NONE, obj);
    Wifi2DMap_OBJDrawWorkUpdataFlagSet(obj->draw, TRUE);
}

static void WifiMcr_NpcJumpMoveInit(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj) {
    obj->move = WifiMcr_NpcJumpMove;
    obj->drawFunction = WifiMcr_DrawJump;
    obj->moveCount = WIFI_MCR_NPC_JUMP_FRAMES;
    obj->moveState = WIFI_MCR_MOVESTATE_NPC_JUMP;
    WifiMcr_RequestCommandSetObj(work, WIFI_2D_MAP_OBJST_BUSY, obj);
    Wifi2DMap_OBJDrawWorkUpdataFlagSet(obj->draw, FALSE);
}

static void WifiMcr_DrawNone(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj) {
}

// Spinning, the character comes down from, or goes up to, 192 pixels above its square
static void WifiMcr_DrawSpin(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj) {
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

static void WifiMcr_DrawJump(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj) {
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

static BOOL WifiMcr_PlayerMove(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj) {
    u32 way = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_WAY);
    u32 playId = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_PLID);
    u32 cmd;

    if (Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_ST) != WIFI_2D_MAP_OBJST_NONE) {
        return FALSE;
    }
    if (work->playerPause == TRUE) {
        return FALSE;
    }

    cmd = (GCTX_HIDGetHeldKeys() & PAD_BUTTON_B) ? WIFI_2D_MAP_OBJST_RUN : WIFI_2D_MAP_OBJST_WALK;

    // A key of another way than the one the player faces only turns the player
    if (GCTX_HIDGetHeldKeys() & PAD_KEY_UP) {
        if (way == WIFI_2D_MAP_WAY_UP) {
            WifiMcr_RequestCommandSet(work, cmd, way, playId);
        } else {
            WifiMcr_RequestCommandSet(work, WIFI_2D_MAP_OBJST_TURN, WIFI_2D_MAP_WAY_UP, playId);
        }
    } else if (GCTX_HIDGetHeldKeys() & PAD_KEY_DOWN) {
        if (way == WIFI_2D_MAP_WAY_DOWN) {
            WifiMcr_RequestCommandSet(work, cmd, way, playId);
        } else {
            WifiMcr_RequestCommandSet(work, WIFI_2D_MAP_OBJST_TURN, WIFI_2D_MAP_WAY_DOWN, playId);
        }
    } else if (GCTX_HIDGetHeldKeys() & PAD_KEY_LEFT) {
        if (way == WIFI_2D_MAP_WAY_LEFT) {
            WifiMcr_RequestCommandSet(work, cmd, way, playId);
        } else {
            WifiMcr_RequestCommandSet(work, WIFI_2D_MAP_OBJST_TURN, WIFI_2D_MAP_WAY_LEFT, playId);
        }
    } else if (GCTX_HIDGetHeldKeys() & PAD_KEY_RIGHT) {
        if (way == WIFI_2D_MAP_WAY_RIGHT) {
            WifiMcr_RequestCommandSet(work, cmd, way, playId);
        } else {
            WifiMcr_RequestCommandSet(work, WIFI_2D_MAP_OBJST_TURN, WIFI_2D_MAP_WAY_RIGHT, playId);
        }
    }

    return FALSE;
}

static BOOL WifiMcr_NpcInMove(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj) {
    obj->moveCount--;
    if (obj->moveCount <= 0) {
        u32 playerId;
        u32 friendNumber;

        Wifi2DMap_OBJDrawWorkSpinAnimEnd(obj->draw);
        Wifi2DMap_OBJDrawWorkUpdataFlagSet(obj->draw, TRUE);

        playerId = Wifi2DMap_OBJWorkDataGet(work->player->obj, WIFI_2D_MAP_OBJPM_PLID);
        friendNumber = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_PLID);
        if (friendNumber == playerId) {
            WifiMcr_PlayerMoveInit(work, obj);
        } else {
            WifiMcr_NpcMoveInit(work, obj, obj->moveId);
        }
    }
    return FALSE;
}

static BOOL WifiMcr_NpcOutMove(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj) {
    obj->moveCount++;
    if (obj->moveCount > WIFI_MCR_NPC_SPIN_FRAMES) {
        return TRUE;
    }
    return FALSE;
}

static BOOL WifiMcr_NpcNormalMove(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj) {
    obj->moveCount--;
    if (obj->moveCount <= 0) {
        u32 way;

        obj->moveCount = GFL_RandomLC(WIFI_MCR_NPC_TURN_WAIT_RANDOM) + WIFI_MCR_NPC_TURN_WAIT_MIN;
        way = GFL_RandomLC(WIFI_2D_MAP_WAY_NUMBER);
        WifiMcr_RequestCommandSet(work, WIFI_2D_MAP_OBJST_NONE, way,
                                  Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_PLID));
    }
    return FALSE;
}

static BOOL WifiMcr_NpcJumpMove(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj) {
    obj->moveCount--;
    if (obj->moveCount < 0) {
        obj->moveCount = WIFI_MCR_NPC_JUMP_FRAMES;
    }
    return FALSE;
}

static BOOL WifiMcr_NpcPauseMove(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj) {
    return FALSE;
}

static void WifiMcr_RequestCommandSet(WIFI_MATCHROOM *work, u32 cmd, u32 way, u32 playId) {
    WIFI_2D_MAP_REQCMD req;

    req.cmd = cmd;
    req.way = way;
    req.playId = playId;
    Wifi2DMap_REQCMDQSystemCommandPush(work->commandQueue, &req);
}

// Asks for cmd with the way the character faces
static void WifiMcr_RequestCommandSetObj(WIFI_MATCHROOM *work, u32 cmd, const MCR_MOVEOBJ *obj) {
    u32 way = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_WAY);
    u32 playId = Wifi2DMap_OBJWorkDataGet(obj->obj, WIFI_2D_MAP_OBJPM_PLID);

    WifiMcr_RequestCommandSet(work, cmd, way, playId);
}

// Whether the character is done spinning
static BOOL WifiMcr_NpcMoveSetCheck(const MCR_MOVEOBJ *obj) {
    if (obj->drawFunction != WifiMcr_DrawSpin) {
        return TRUE;
    }
    return FALSE;
}

static void WifiMcr_NpcMoveInit(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj, u32 moveId) {
    switch (moveId) {
    case WIFI_MCR_NPC_MOVE_NORMAL:
        WifiMcr_NpcNormalMoveInit(work, obj);
        break;
    case WIFI_MCR_NPC_MOVE_JUMP:
        WifiMcr_NpcJumpMoveInit(work, obj);
        break;
    }
    obj->moveId = moveId;
}

static void WifiMcr_PcAnimInit(WIFI_MATCHROOM *work, MCR_PCANM *anm, ArcTool *arc, u32 arcId) {
    MI_CpuFill8(anm, 0, sizeof(MCR_PCANM));

    anm->buffer = GFL_G2DIOReadNCLR(arcId, 9, &anm->palette, work->heapId);
    anm->frame = 0;
    anm->freeBits = (1 << WIFI_MCR_PC_NUMBER) - 1;
    anm->wait = sWifiMcrPcAnimFreeWait[anm->frame];
}

static void WifiMcr_PcAnimExit(WIFI_MATCHROOM *work, MCR_PCANM *anm) {
    GFL_HeapFree(anm->buffer);
    MI_CpuFill8(anm, 0, sizeof(MCR_PCANM));
}

static void WifiMcr_PcAnimMain(WIFI_MATCHROOM *work, MCR_PCANM *anm) {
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
