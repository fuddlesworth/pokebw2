#ifndef POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_P2P_MATCH_ROOM_H
#define POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_P2P_MATCH_ROOM_H

// The room of the Wi-Fi Club's match board (overlay 173), where the player and the friends who are online walk around
// on the 2D map of overlay 203. The ROM has no name for the file: it and its names follow the older games'
// wifi_p2pmatchroom.c (ours, not swan's)

#include "types.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "nnsys/g2d.h"
#include "wifi/2d_map/2d_map_command_queue.h"
#include "wifi/2d_map/2d_map_common.h"
#include "wifi/2d_map/2d_map_map.h"
#include "wifi/2d_map/2d_map_obj.h"
#include "wifi/2d_map/2d_map_obj_draw.h"
#include "wifi/2d_map/2d_map_screen_draw.h"
#include "wifi/2d_map/2d_map_scroll.h"

// How many characters the room holds: the player and the friends
#define WIFI_MATCH_ROOM_OBJ_MAX 48
// How many friends a block of the room seats, and so how many each of the room's maps adds
#define WIFI_MATCH_ROOM_BLOCK_FRIEND_NUMBER 8
// The PCs of the room, one per block
#define WIFI_MATCH_ROOM_PC_NUMBER 4

// What a square of the room's maps is (its Wifi2DMapMap param)
enum {
    WIFI_MATCH_ROOM_MAPPM_NONE,
    WIFI_MATCH_ROOM_MAPPM_WALL,
    WIFI_MATCH_ROOM_MAPPM_PC,
    // The square under a friend's seat tells the block it belongs to
    WIFI_MATCH_ROOM_MAPPM_BLOCK0,
    WIFI_MATCH_ROOM_MAPPM_BLOCK1,
    WIFI_MATCH_ROOM_MAPPM_BLOCK2,
    WIFI_MATCH_ROOM_MAPPM_BLOCK3,
    // The seats of a block's friends
    WIFI_MATCH_ROOM_MAPPM_FRIEND0,
    WIFI_MATCH_ROOM_MAPPM_FRIEND1,
    WIFI_MATCH_ROOM_MAPPM_FRIEND2,
    WIFI_MATCH_ROOM_MAPPM_FRIEND3,
    WIFI_MATCH_ROOM_MAPPM_FRIEND4,
    WIFI_MATCH_ROOM_MAPPM_FRIEND5,
    WIFI_MATCH_ROOM_MAPPM_FRIEND6,
    WIFI_MATCH_ROOM_MAPPM_FRIEND7,
    // Where the player comes in and leaves
    WIFI_MATCH_ROOM_MAPPM_EXIT,
};

// What WifiMatchRoom_Main returns
enum {
    WIFI_MATCH_ROOM_RET_NONE,
    // Down was held on the exit
    WIFI_MATCH_ROOM_RET_CANCEL,
    // A was pressed in front of a friend: WifiMatchRoom_PlayerSelect tells which
    WIFI_MATCH_ROOM_RET_SELECT,
    // A was pressed in front of a PC
    WIFI_MATCH_ROOM_RET_MYSELECT,
};

// How a friend's character behaves
enum {
    // Turns to a random way now and then
    WIFI_MATCH_ROOM_NPC_MOVE_NORMAL,
    // Jumps on the spot
    WIFI_MATCH_ROOM_NPC_MOVE_JUMP,
};

// What a character of the room is doing
enum {
    WIFI_MATCH_ROOM_MOVESTATE_PLAYER,
    WIFI_MATCH_ROOM_MOVESTATE_NPC_IN,
    WIFI_MATCH_ROOM_MOVESTATE_NPC_OUT,
    WIFI_MATCH_ROOM_MOVESTATE_NPC_NORMAL,
    WIFI_MATCH_ROOM_MOVESTATE_NPC_JUMP,
    WIFI_MATCH_ROOM_MOVESTATE_NPC_PAUSE,
};

typedef struct WifiMatchRoom WifiMatchRoom;
typedef struct MatchRoomMoveOBJ MatchRoomMoveOBJ;

// Returns TRUE when the character is to be deleted
typedef BOOL (*MATCH_ROOM_MOVEFUNC)(WifiMatchRoom *work, MatchRoomMoveOBJ *obj);
typedef void (*MATCH_ROOM_DRAWFUNC)(WifiMatchRoom *work, MatchRoomMoveOBJ *obj);

// A character of the room
struct MatchRoomMoveOBJ {
    Wifi2DMapOBJWork *obj;
    Wifi2DMapOBJDrawWork *draw;
    s16 moveCount;
    // The friend the player pressed A in front of, or 0
    u8 accessFriend;
    // WIFI_MCR_NPC_MOVE_*
    u8 moveId;
    // WIFI_MCR_MOVESTATE_*, and what it was before the pause
    u16 moveState;
    u16 moveStateTmp;
    MATCH_ROOM_MOVEFUNC move;
    // What move was before the pause
    MATCH_ROOM_MOVEFUNC moveTmp;
    MATCH_ROOM_DRAWFUNC drawFunction;
};

// The cell actors of the room: the arrow on the exit and the cursor over a friend
typedef struct {
    CellActorUnit *unit;
    CellActorRenderer *renderer;
    u32 chars;
    u32 palette;
    u32 cellAnims;
    CellActor *exitCursor;
    CellActor *cursor;
} MatchRoomCellActor;

// The palette animation of the PCs' screens
typedef struct {
    void *buffer;
    NNSG2dPaletteData *palette;
    // A bit per PC that nobody uses, whose screen blinks
    u8 freeBits;
    u8 frame;
    s16 wait;
    // The PC the player is using, and the step of its animation
    u8 pcNumber;
    u8 seq;
    s16 sequenceWait;
    // Set to go on from a step that waits
    u8 nextRequest;
} MatchRoomPCAnim;

struct WifiMatchRoom {
    BOOL init;
    u32 heapId;
    u32 padding8;
    // Whether the player's keys are ignored
    BOOL playerPause;
    // Never set
    void *unk10;
    MatchRoomCellActor cellActor;
    MatchRoomMoveOBJ objs[WIFI_MATCH_ROOM_OBJ_MAX];
    MatchRoomMoveOBJ *player;
    MatchRoomPCAnim pcAnim;
    Wifi2DMapMapSystem *mapSystem;
    Wifi2DMapOBJSystem *objSystem;
    Wifi2DMapOBJDrawSystem *objDrawSystem;
    Wifi2DMapScroll scroll;
    Wifi2DMapScreenDraw *screenDraw;
    Wifi2DMapRequestCommandQueue *commandQueue;
};

// heroView is the player's character (a WF_2DC_CHARA_*), friendNum the number of friends in the friend list, which
// picks the map, and arcId the archive of arc
void WifiMatchRoom_Init(WifiMatchRoom *work, u32 heapId, ArcTool *arc, u32 heroView, u32 friendNumber, u32 arcId,
                        CellActorUnit *unit, CellActorRenderer *renderer);
void WifiMatchRoom_Dest(WifiMatchRoom *work);
BOOL WifiMatchRoom_GetInitFlag(const WifiMatchRoom *work);
// Returns a WIFI_MCR_RET_*
u32 WifiMatchRoom_Main(WifiMatchRoom *work);
// The friend number the player pressed A in front of, or 0
u8 WifiMatchRoom_PlayerSelect(const WifiMatchRoom *work);
// The WIFI_MCR_MAPPM_* of the square the player stands on, and of the square below it
u32 WifiMatchRoom_GetPlayerOnMapParam(const WifiMatchRoom *work);
u32 WifiMatchRoom_GetPlayerOnUnderMapParam(const WifiMatchRoom *work);
// Shows the cursor over a character, whose shadow it hides
void WifiMatchRoom_CursorOn(WifiMatchRoom *work, const MatchRoomMoveOBJ *obj);
void WifiMatchRoom_ShadowOn(WifiMatchRoom *work, const MatchRoomMoveOBJ *obj);
void WifiMatchRoom_CursorOff(WifiMatchRoom *work);
void WifiMatchRoom_PlayerMovePause(WifiMatchRoom *work, BOOL pause);
BOOL WifiMatchRoom_PlayerMovePauseGet(const WifiMatchRoom *work);
MatchRoomMoveOBJ *WifiMatchRoom_SetPlayer(WifiMatchRoom *work, u32 view);
// friendNo is the friend's index in the friend list, plus 1. Returns NULL when the player stands on the friend's seat
MatchRoomMoveOBJ *WifiMatchRoom_SetNpc(WifiMatchRoom *work, u32 view, u32 friendNumber);
// Makes the character spin away, after which it is deleted
void WifiMatchRoom_DeletePeopleRequest(WifiMatchRoom *work, MatchRoomMoveOBJ *obj);
void WifiMatchRoom_DeletePeople(MatchRoomMoveOBJ *obj);
u8 WifiMatchRoom_GetFriendNumber(const MatchRoomMoveOBJ *obj);
// The way opposite to the one the character faces
u32 WifiMatchRoom_GetRetWay(const MatchRoomMoveOBJ *obj);
void WifiMatchRoom_NpcPauseOn(WifiMatchRoom *work, MatchRoomMoveOBJ *obj, u32 way);
void WifiMatchRoom_NpcPauseOff(WifiMatchRoom *work, MatchRoomMoveOBJ *obj);
// moveId is a WIFI_MCR_NPC_MOVE_*
void WifiMatchRoom_NpcMoveSet(WifiMatchRoom *work, MatchRoomMoveOBJ *obj, u32 moveId);
// The animation of the PC in front of the player
void WIFI_MatchRoom_PCAnimStart(WifiMatchRoom *work);
void WIFI_MatchRoom_PCAnimOff(WifiMatchRoom *work);
void WIFI_MatchRoom_PCAnimMain(WifiMatchRoom *work);

#endif // POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_P2P_MATCH_ROOM_H
