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
} Wifi2DMapOBJData;

typedef struct Wifi2DMapOBJSystem Wifi2DMapOBJSystem;
typedef struct Wifi2DMapOBJWork Wifi2DMapOBJWork;

Wifi2DMapOBJSystem *Wifi2DMap_OBJSystemInit(u32 objNumber, u32 heapId);
void Wifi2DMap_OBJSystemExit(Wifi2DMapOBJSystem *sys);
void Wifi2DMap_OBJSystemCommandSet(Wifi2DMapOBJSystem *sys, const Wifi2DMapActionCommand *actor);
void Wifi2DMap_OBJSystemMain(Wifi2DMapOBJSystem *sys);
u32 Wifi2DMap_OBJSystemObjNumberGet(const Wifi2DMapOBJSystem *sys);
Wifi2DMapOBJWork *Wifi2DMap_OBJWorkNew(Wifi2DMapOBJSystem *sys, const Wifi2DMapOBJData *data);
void Wifi2DMap_OBJWorkDel(Wifi2DMapOBJWork *work);
// The object of a player, or NULL
Wifi2DMapOBJWork *Wifi2DMap_OBJWorkGet(Wifi2DMapOBJSystem *sys, u16 playId);
// The object in a slot, or NULL when the slot is free
Wifi2DMapOBJWork *Wifi2DMap_OBJWorkIdxGet(Wifi2DMapOBJSystem *sys, u16 index);
const Wifi2DMapOBJWork *Wifi2DMap_OBJWorkConstGet(const Wifi2DMapOBJSystem *sys, u16 playId);
const Wifi2DMapOBJWork *Wifi2DMap_OBJWorkConstIdxGet(const Wifi2DMapOBJSystem *sys, u16 index);
s32 Wifi2DMap_OBJWorkDataGet(const Wifi2DMapOBJWork *work, u32 id);
void Wifi2DMap_OBJWorkDataSet(Wifi2DMapOBJWork *work, u32 id, s32 data);
// The position one square from pos
Wifi2DMapPosition Wifi2DMap_OBJToolWayPositionGet(Wifi2DMapPosition pos, u32 way);
// The opposite way
u32 Wifi2DMap_OBJToolRetWayGet(u32 way);
Wifi2DMapPosition Wifi2DMap_OBJWorkMatrixGet(const Wifi2DMapOBJWork *work);
Wifi2DMapPosition Wifi2DMap_OBJWorkLastMatrixGet(const Wifi2DMapOBJWork *work);
// Where it is between its last position and its position at this frame of its move
Wifi2DMapPosition Wifi2DMap_OBJWorkFrameMatrixGet(const Wifi2DMapOBJWork *work);
void Wifi2DMap_OBJWorkMatrixSet(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos);
void Wifi2DMap_OBJWorkLastMatrixSet(Wifi2DMapOBJWork *work, Wifi2DMapPosition pos);
// Another object on, or leaving, the square in front of wk, or NULL
const Wifi2DMapOBJWork *Wifi2DMap_OBJSystemHitCheck(const Wifi2DMapOBJWork *work, const Wifi2DMapOBJSystem *sys,
                                                    u32 way);

#endif // POKEBW2_WIFI_2D_MAP_2D_MAP_OBJ_H
