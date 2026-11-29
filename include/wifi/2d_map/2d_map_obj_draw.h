#ifndef POKEBW2_WIFI_2D_MAP_2D_MAP_OBJ_DRAW_H
#define POKEBW2_WIFI_2D_MAP_2D_MAP_OBJ_DRAW_H

// Draws the objects of the Wi-Fi Club's 2D map (overlay 203) with wifi_2dchar.c's characters, named after the ROM's
// "wf2dmap_objdraw.c"

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "wifi/2d_map/2d_map_common.h"
#include "wifi/2d_map/2d_map_obj.h"

typedef struct WIFI_2D_MAP_OBJDRAWSYS WIFI_2D_MAP_OBJDRAWSYS;
typedef struct WIFI_2D_MAP_OBJDRAWWK WIFI_2D_MAP_OBJDRAWWK;

// Loads the player's character (characterId, a WF_2DC_CHARA_*) and the shadow. unused is never read
WIFI_2D_MAP_OBJDRAWSYS *Wifi2DMap_OBJDrawSystemInit(CellActorUnit *unit, void *unused, u32 objNumber, u32 characterId,
                                                    u32 moveType, u32 vramType, u32 heapId);
void Wifi2DMap_OBJDrawSystemExit(WIFI_2D_MAP_OBJDRAWSYS *sys);
void Wifi2DMap_OBJDrawSystemAllResourceDel(WIFI_2D_MAP_OBJDRAWSYS *sys);
void Wifi2DMap_OBJDrawSystemUnionResourceSet(WIFI_2D_MAP_OBJDRAWSYS *sys, u32 moveType, u32 heapId);
WIFI_2D_MAP_OBJDRAWWK *Wifi2DMap_OBJDrawWorkNew(WIFI_2D_MAP_OBJDRAWSYS *sys, const WIFI_2D_MAP_OBJWK *objWork,
                                                BOOL hero, u32 heapId);
void Wifi2DMap_OBJDrawWorkDel(WIFI_2D_MAP_OBJDRAWWK *work);
void Wifi2DMap_OBJDrawSystemUpdata(WIFI_2D_MAP_OBJDRAWSYS *sys);
// Follows its object: animation, position and priority
void Wifi2DMap_OBJDrawWorkUpdata(WIFI_2D_MAP_OBJDRAWWK *work);
// Whether Wifi2DMap_OBJDrawWorkUpdata does anything
void Wifi2DMap_OBJDrawWorkUpdataFlagSet(WIFI_2D_MAP_OBJDRAWWK *work, BOOL flag);
// Plays the spinning animation
void Wifi2DMap_OBJDrawWorkSpinAnimStart(WIFI_2D_MAP_OBJDRAWWK *work);
void Wifi2DMap_OBJDrawWorkSpinAnimMain(WIFI_2D_MAP_OBJDRAWWK *work);
void Wifi2DMap_OBJDrawWorkSpinAnimEnd(WIFI_2D_MAP_OBJDRAWWK *work);
void Wifi2DMap_OBJDrawWorkMatrixSet(WIFI_2D_MAP_OBJDRAWWK *work, WIFI_2D_MAP_POSITION pos);
BOOL Wifi2DMap_OBJDrawWorkDrawFlagGet(const WIFI_2D_MAP_OBJDRAWWK *work);
void Wifi2DMap_OBJDrawWorkDrawFlagSet(WIFI_2D_MAP_OBJDRAWWK *work, BOOL flag);
void Wifi2DMap_OBJDrawWorkShadowDrawFlagSet(WIFI_2D_MAP_OBJDRAWWK *work, BOOL flag);
u32 Wifi2DMap_OBJDrawWorkDrawPriGet(const WIFI_2D_MAP_OBJDRAWWK *work);
// Stands it facing way
void Wifi2DMap_OBJDrawWorkWaySet(WIFI_2D_MAP_OBJDRAWWK *work, u32 way);
void Wifi2DMap_OBJDrawWorkShadowMatrixSet(WIFI_2D_MAP_OBJDRAWWK *work, WIFI_2D_MAP_POSITION pos);

#endif // POKEBW2_WIFI_2D_MAP_2D_MAP_OBJ_DRAW_H
