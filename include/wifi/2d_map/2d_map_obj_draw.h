#ifndef POKEBW2_WIFI_2D_MAP_2D_MAP_OBJ_DRAW_H
#define POKEBW2_WIFI_2D_MAP_2D_MAP_OBJ_DRAW_H

// Draws the objects of the Wi-Fi Club's 2D map (overlay 203) with wifi_2dchar.c's characters, named after the ROM's
// "wf2dmap_objdraw.c"

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "wifi/2d_map/2d_map_common.h"
#include "wifi/2d_map/2d_map_obj.h"

typedef struct Wifi2DMapOBJDrawSystem Wifi2DMapOBJDrawSystem;
typedef struct Wifi2DMapOBJDrawWork Wifi2DMapOBJDrawWork;

// Loads the player's character (characterId, a WF_2DC_CHARA_*) and the shadow. unused is never read
Wifi2DMapOBJDrawSystem *Wifi2DMap_OBJDrawSystemInit(CellActorUnit *unit, void *unused, u32 objNumber, u32 characterId,
                                                    u32 moveType, u32 vramType, u32 heapId);
void Wifi2DMap_OBJDrawSystemExit(Wifi2DMapOBJDrawSystem *sys);
void Wifi2DMap_OBJDrawSystemAllResourceDel(Wifi2DMapOBJDrawSystem *sys);
void Wifi2DMap_OBJDrawSystemUnionResourceSet(Wifi2DMapOBJDrawSystem *sys, u32 moveType, u32 heapId);
Wifi2DMapOBJDrawWork *Wifi2DMap_OBJDrawWorkNew(Wifi2DMapOBJDrawSystem *sys, const Wifi2DMapOBJWork *objWork, BOOL hero,
                                               u32 heapId);
void Wifi2DMap_OBJDrawWorkDel(Wifi2DMapOBJDrawWork *work);
void Wifi2DMap_OBJDrawSystemUpdata(Wifi2DMapOBJDrawSystem *sys);
// Follows its object: animation, position and priority
void Wifi2DMap_OBJDrawWorkUpdata(Wifi2DMapOBJDrawWork *work);
// Whether Wifi2DMap_OBJDrawWorkUpdata does anything
void Wifi2DMap_OBJDrawWorkUpdataFlagSet(Wifi2DMapOBJDrawWork *work, BOOL flag);
// Plays the spinning animation
void Wifi2DMap_OBJDrawWorkSpinAnimStart(Wifi2DMapOBJDrawWork *work);
void Wifi2DMap_OBJDrawWorkSpinAnimMain(Wifi2DMapOBJDrawWork *work);
void Wifi2DMap_OBJDrawWorkSpinAnimEnd(Wifi2DMapOBJDrawWork *work);
void Wifi2DMap_OBJDrawWorkMatrixSet(Wifi2DMapOBJDrawWork *work, Wifi2DMapPosition pos);
BOOL Wifi2DMap_OBJDrawWorkDrawFlagGet(const Wifi2DMapOBJDrawWork *work);
void Wifi2DMap_OBJDrawWorkDrawFlagSet(Wifi2DMapOBJDrawWork *work, BOOL flag);
void Wifi2DMap_OBJDrawWorkShadowDrawFlagSet(Wifi2DMapOBJDrawWork *work, BOOL flag);
u32 Wifi2DMap_OBJDrawWorkDrawPriGet(const Wifi2DMapOBJDrawWork *work);
// Stands it facing way
void Wifi2DMap_OBJDrawWorkWaySet(Wifi2DMapOBJDrawWork *work, u32 way);
void Wifi2DMap_OBJDrawWorkShadowMatrixSet(Wifi2DMapOBJDrawWork *work, Wifi2DMapPosition pos);

#endif // POKEBW2_WIFI_2D_MAP_2D_MAP_OBJ_DRAW_H
