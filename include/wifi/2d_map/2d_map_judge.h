#ifndef POKEBW2_WIFI_2D_MAP_2D_MAP_JUDGE_H
#define POKEBW2_WIFI_2D_MAP_2D_MAP_JUDGE_H

// Decides whether an object of the Wi-Fi Club's 2D map (overlay 203) can do what its player asks. The ROM has no name
// for this file: it is named after the older games' wf2dmap_judge.c, whose place in the library it has

#include "types.h"
#include "wifi/2d_map/2d_map_common.h"
#include "wifi/2d_map/2d_map_map.h"
#include "wifi/2d_map/2d_map_obj.h"

// Fills act and returns TRUE when the request is granted
BOOL Wifi2DMap_JUDGESystemCommandJudge(const Wifi2DMapMapSystem *mapSystem, const Wifi2DMapOBJSystem *objSystem,
                                       const Wifi2DMapRequestCommand *req, Wifi2DMapActionCommand *actor);

#endif // POKEBW2_WIFI_2D_MAP_2D_MAP_JUDGE_H
