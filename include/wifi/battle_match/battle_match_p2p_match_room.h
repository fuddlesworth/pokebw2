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
#define WIFI_MCR_OBJ_MAX 48
// How many friends a block of the room seats, and so how many each of the room's maps adds
#define WIFI_MCR_BLOCK_FRIEND_NUMBER 8
// The PCs of the room, one per block
#define WIFI_MCR_PC_NUMBER 4

// What a square of the room's maps is (its WIFI_2D_MAP_MAP param)
enum {
    WIFI_MCR_MAPPM_NONE,
    WIFI_MCR_MAPPM_WALL,
    WIFI_MCR_MAPPM_PC,
    // The square under a friend's seat tells the block it belongs to
    WIFI_MCR_MAPPM_BLOCK0,
    WIFI_MCR_MAPPM_BLOCK1,
    WIFI_MCR_MAPPM_BLOCK2,
    WIFI_MCR_MAPPM_BLOCK3,
    // The seats of a block's friends
    WIFI_MCR_MAPPM_FRIEND0,
    WIFI_MCR_MAPPM_FRIEND1,
    WIFI_MCR_MAPPM_FRIEND2,
    WIFI_MCR_MAPPM_FRIEND3,
    WIFI_MCR_MAPPM_FRIEND4,
    WIFI_MCR_MAPPM_FRIEND5,
    WIFI_MCR_MAPPM_FRIEND6,
    WIFI_MCR_MAPPM_FRIEND7,
    // Where the player comes in and leaves
    WIFI_MCR_MAPPM_EXIT,
};

// What WIFI_MCR_Main returns
enum {
    WIFI_MCR_RET_NONE,
    // Down was held on the exit
    WIFI_MCR_RET_CANCEL,
    // A was pressed in front of a friend: WIFI_MCR_PlayerSelect tells which
    WIFI_MCR_RET_SELECT,
    // A was pressed in front of a PC
    WIFI_MCR_RET_MYSELECT,
};

// How a friend's character behaves
enum {
    // Turns to a random way now and then
    WIFI_MCR_NPC_MOVE_NORMAL,
    // Jumps on the spot
    WIFI_MCR_NPC_MOVE_JUMP,
};

// What a character of the room is doing
enum {
    WIFI_MCR_MOVESTATE_PLAYER,
    WIFI_MCR_MOVESTATE_NPC_IN,
    WIFI_MCR_MOVESTATE_NPC_OUT,
    WIFI_MCR_MOVESTATE_NPC_NORMAL,
    WIFI_MCR_MOVESTATE_NPC_JUMP,
    WIFI_MCR_MOVESTATE_NPC_PAUSE,
};

typedef struct WIFI_MATCHROOM WIFI_MATCHROOM;
typedef struct MCR_MOVEOBJ MCR_MOVEOBJ;

// Returns TRUE when the character is to be deleted
typedef BOOL (*MCR_MOVEFUNC)(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj);
typedef void (*MCR_DRAWFUNC)(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj);

// A character of the room
struct MCR_MOVEOBJ {
    WIFI_2D_MAP_OBJWK *obj;
    WIFI_2D_MAP_OBJDRAWWK *draw;
    s16 moveCount;
    // The friend the player pressed A in front of, or 0
    u8 accessFriend;
    // WIFI_MCR_NPC_MOVE_*
    u8 moveId;
    // WIFI_MCR_MOVESTATE_*, and what it was before the pause
    u16 moveState;
    u16 moveStateTmp;
    MCR_MOVEFUNC move;
    // What move was before the pause
    MCR_MOVEFUNC moveTmp;
    MCR_DRAWFUNC drawFunction;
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
} MCR_CELL_ACTOR;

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
} MCR_PCANM;

struct WIFI_MATCHROOM {
    BOOL init;
    u32 heapId;
    u32 padding8;
    // Whether the player's keys are ignored
    BOOL playerPause;
    // Never set
    void *unk10;
    MCR_CELL_ACTOR cellActor;
    MCR_MOVEOBJ objs[WIFI_MCR_OBJ_MAX];
    MCR_MOVEOBJ *player;
    MCR_PCANM pcAnim;
    WIFI_2D_MAP_MAPSYS *mapSystem;
    WIFI_2D_MAP_OBJSYS *objSystem;
    WIFI_2D_MAP_OBJDRAWSYS *objDrawSystem;
    WIFI_2D_MAP_SCROLL scroll;
    WIFI_2D_MAP_SCRDRAW *screenDraw;
    WIFI_2D_MAP_REQCMDQ *commandQueue;
};

// heroView is the player's character (a WF_2DC_CHARA_*), friendNum the number of friends in the friend list, which
// picks the map, and arcId the archive of arc
void WIFI_MCR_Init(WIFI_MATCHROOM *work, u32 heapId, ArcTool *arc, u32 heroView, u32 friendNumber, u32 arcId,
                   CellActorUnit *unit, CellActorRenderer *renderer);
void WIFI_MCR_Dest(WIFI_MATCHROOM *work);
BOOL WIFI_MCR_GetInitFlag(const WIFI_MATCHROOM *work);
// Returns a WIFI_MCR_RET_*
u32 WIFI_MCR_Main(WIFI_MATCHROOM *work);
// The friend number the player pressed A in front of, or 0
u8 WIFI_MCR_PlayerSelect(const WIFI_MATCHROOM *work);
// The WIFI_MCR_MAPPM_* of the square the player stands on, and of the square below it
u32 WIFI_MCR_GetPlayerOnMapParam(const WIFI_MATCHROOM *work);
u32 WIFI_MCR_GetPlayerOnUnderMapParam(const WIFI_MATCHROOM *work);
// Shows the cursor over a character, whose shadow it hides
void WIFI_MCR_CursorOn(WIFI_MATCHROOM *work, const MCR_MOVEOBJ *obj);
void WIFI_MCR_ShadowOn(WIFI_MATCHROOM *work, const MCR_MOVEOBJ *obj);
void WIFI_MCR_CursorOff(WIFI_MATCHROOM *work);
void WIFI_MCR_PlayerMovePause(WIFI_MATCHROOM *work, BOOL pause);
BOOL WIFI_MCR_PlayerMovePauseGet(const WIFI_MATCHROOM *work);
MCR_MOVEOBJ *WIFI_MCR_SetPlayer(WIFI_MATCHROOM *work, u32 view);
// friendNo is the friend's index in the friend list, plus 1. Returns NULL when the player stands on the friend's seat
MCR_MOVEOBJ *WIFI_MCR_SetNpc(WIFI_MATCHROOM *work, u32 view, u32 friendNumber);
// Makes the character spin away, after which it is deleted
void WIFI_MCR_DelPeopleRequest(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj);
void WIFI_MCR_DelPeople(MCR_MOVEOBJ *obj);
u8 WIFI_MCR_GetFriendNumber(const MCR_MOVEOBJ *obj);
// The way opposite to the one the character faces
u32 WIFI_MCR_GetRetWay(const MCR_MOVEOBJ *obj);
void WIFI_MCR_NpcPauseOn(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj, u32 way);
void WIFI_MCR_NpcPauseOff(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj);
// moveId is a WIFI_MCR_NPC_MOVE_*
void WIFI_MCR_NpcMoveSet(WIFI_MATCHROOM *work, MCR_MOVEOBJ *obj, u32 moveId);
// The animation of the PC in front of the player
void WIFI_MCR_PCAnimStart(WIFI_MATCHROOM *work);
void WIFI_MCR_PCAnimOff(WIFI_MATCHROOM *work);
void WIFI_MCR_PCAnimMain(WIFI_MATCHROOM *work);

#endif // POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_P2P_MATCH_ROOM_H
