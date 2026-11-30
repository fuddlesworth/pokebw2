#ifndef POKEBW2_WIFI_2D_MAP_2D_MAP_COMMAND_QUEUE_H
#define POKEBW2_WIFI_2D_MAP_2D_MAP_COMMAND_QUEUE_H

// A queue of the requests of the Wi-Fi Club's 2D map (overlay 203), named after the ROM's "wf2dmap_cmdq.c"

#include "types.h"
#include "wifi/2d_map/2d_map_common.h"

typedef struct Wifi2DMapRequestCommandQueue Wifi2DMapRequestCommandQueue;

// A queue that holds num requests
Wifi2DMapRequestCommandQueue *Wifi2DMap_REQCMDQSystemInit(u32 num, u32 heapId);
void Wifi2DMap_REQCMDQSystemExit(Wifi2DMapRequestCommandQueue *queue);
// Drops the oldest request when the queue is full
void Wifi2DMap_REQCMDQSystemCommandPush(Wifi2DMapRequestCommandQueue *queue, const Wifi2DMapRequestCommand *cmd);
// Returns FALSE when the queue is empty
BOOL Wifi2DMap_REQCMDQSystemCommandPop(Wifi2DMapRequestCommandQueue *queue, Wifi2DMapRequestCommand *cmd);

#endif // POKEBW2_WIFI_2D_MAP_2D_MAP_COMMAND_QUEUE_H
