#ifndef POKEBW2_WIFI_2D_MAP_2D_MAP_OBJ_H
#define POKEBW2_WIFI_2D_MAP_2D_MAP_OBJ_H

// The objects of the Wi-Fi Club's 2D map (overlay 203), named after the ROM's "wf2dmap_obj.c"

#include "types.h"
#include "wifi/2d_map/2d_map_common.h"

// The values of an object that Wifi2DMap_OBJWorkDataGet and Wifi2DMap_OBJWorkDataSet reach
enum {
    WIFI_2D_MAP_OBJPM_X,
    WIFI_2D_MAP_OBJPM_Y,
    // Where it was before its last move
    WIFI_2D_MAP_OBJPM_LX,
    WIFI_2D_MAP_OBJPM_LY,
    WIFI_2D_MAP_OBJPM_PLID,
    // WF2DMAP_OBJST_*
    WIFI_2D_MAP_OBJPM_ST,
    WIFI_2D_MAP_OBJPM_WAY,
    WIFI_2D_MAP_OBJPM_CHARACTER,
    // The frame of its state and the frame the state ends at
    WIFI_2D_MAP_OBJPM_FRAME,
    WIFI_2D_MAP_OBJPM_ENDFRAME,
    // How many frames it has been in its state
    WIFI_2D_MAP_OBJPM_STFRAME,
    WIFI_2D_MAP_OBJPM_NUMBER,
};

typedef struct {
    s16 x;
    s16 y;
    u16 playId;
    u16 status;
    u16 way;
    u16 characterId;
} WIFI_2D_MAP_OBJDATA;

typedef struct WIFI_2D_MAP_OBJSYS WIFI_2D_MAP_OBJSYS;
typedef struct WIFI_2D_MAP_OBJWK WIFI_2D_MAP_OBJWK;

WIFI_2D_MAP_OBJSYS *Wifi2DMap_OBJSystemInit(u32 objNumber, u32 heapId);
void Wifi2DMap_OBJSystemExit(WIFI_2D_MAP_OBJSYS *sys);
void Wifi2DMap_OBJSystemCommandSet(WIFI_2D_MAP_OBJSYS *sys, const WIFI_2D_MAP_ACTCMD *actor);
void Wifi2DMap_OBJSystemMain(WIFI_2D_MAP_OBJSYS *sys);
u32 Wifi2DMap_OBJSystemObjNumberGet(const WIFI_2D_MAP_OBJSYS *sys);
WIFI_2D_MAP_OBJWK *Wifi2DMap_OBJWorkNew(WIFI_2D_MAP_OBJSYS *sys, const WIFI_2D_MAP_OBJDATA *data);
void Wifi2DMap_OBJWorkDel(WIFI_2D_MAP_OBJWK *work);
// The object of a player, or NULL
WIFI_2D_MAP_OBJWK *Wifi2DMap_OBJWorkGet(WIFI_2D_MAP_OBJSYS *sys, u16 playId);
// The object in a slot, or NULL when the slot is free
WIFI_2D_MAP_OBJWK *Wifi2DMap_OBJWorkIdxGet(WIFI_2D_MAP_OBJSYS *sys, u16 index);
const WIFI_2D_MAP_OBJWK *Wifi2DMap_OBJWorkConstGet(const WIFI_2D_MAP_OBJSYS *sys, u16 playId);
const WIFI_2D_MAP_OBJWK *Wifi2DMap_OBJWorkConstIdxGet(const WIFI_2D_MAP_OBJSYS *sys, u16 index);
s32 Wifi2DMap_OBJWorkDataGet(const WIFI_2D_MAP_OBJWK *work, u32 id);
void Wifi2DMap_OBJWorkDataSet(WIFI_2D_MAP_OBJWK *work, u32 id, s32 data);
// The position one square from pos
WIFI_2D_MAP_POSITION Wifi2DMap_OBJToolWayPositionGet(WIFI_2D_MAP_POSITION pos, u32 way);
// The opposite way
u32 Wifi2DMap_OBJToolRetWayGet(u32 way);
WIFI_2D_MAP_POSITION Wifi2DMap_OBJWorkMatrixGet(const WIFI_2D_MAP_OBJWK *work);
WIFI_2D_MAP_POSITION Wifi2DMap_OBJWorkLastMatrixGet(const WIFI_2D_MAP_OBJWK *work);
// Where it is between its last position and its position at this frame of its move
WIFI_2D_MAP_POSITION Wifi2DMap_OBJWorkFrameMatrixGet(const WIFI_2D_MAP_OBJWK *work);
void Wifi2DMap_OBJWorkMatrixSet(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos);
void Wifi2DMap_OBJWorkLastMatrixSet(WIFI_2D_MAP_OBJWK *work, WIFI_2D_MAP_POSITION pos);
// Another object on, or leaving, the square in front of wk, or NULL
const WIFI_2D_MAP_OBJWK *Wifi2DMap_OBJSystemHitCheck(const WIFI_2D_MAP_OBJWK *work, const WIFI_2D_MAP_OBJSYS *sys,
                                                     u32 way);

#endif // POKEBW2_WIFI_2D_MAP_2D_MAP_OBJ_H
