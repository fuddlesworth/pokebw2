// The ROM names this file wf2dmap_cmdq.c.
#include "types.h"
#include "gfl/heap/heap.h"
#include "wifi/2d_map/2d_map_command_queue.h"
#include "wifi/2d_map/2d_map_common.h"

// A queue of the requests of the Wi-Fi Club's 2D map, named after the ROM's "wf2dmap_cmdq.c"

// A ring buffer with one free slot, so num is one more than the queue holds
struct Wifi2DMapRequestCommandQueue {
    Wifi2DMapRequestCommand *buff;
    u32 num;
    u16 top;
    u16 tail;
};

Wifi2DMapRequestCommandQueue *Wifi2DMap_REQCMDQSystemInit(u32 num, u32 heapId) {
    Wifi2DMapRequestCommandQueue *queue;

    queue = GFL_HeapAllocate(heapId, sizeof(Wifi2DMapRequestCommandQueue), TRUE, "wf2dmap_cmdq.c", 211);
    queue->num = num + 1;
    queue->buff = GFL_HeapAllocate(heapId, sizeof(Wifi2DMapRequestCommand) * queue->num, TRUE, "wf2dmap_cmdq.c", 216);
    queue->top = 0;
    queue->tail = 0;
    return queue;
}

void Wifi2DMap_REQCMDQSystemExit(Wifi2DMapRequestCommandQueue *queue) {
    GFL_HeapFree(queue->buff);
    GFL_HeapFree(queue);
}

void Wifi2DMap_REQCMDQSystemCommandPush(Wifi2DMapRequestCommandQueue *queue, const Wifi2DMapRequestCommand *cmd) {
    Wifi2DMapRequestCommand dropped;

    if (queue->top == (queue->tail + 1) % queue->num) {
        Wifi2DMap_REQCMDQSystemCommandPop(queue, &dropped);
    }
    queue->buff[queue->tail] = *cmd;
    queue->tail = (queue->tail + 1) % queue->num;
}

BOOL Wifi2DMap_REQCMDQSystemCommandPop(Wifi2DMapRequestCommandQueue *queue, Wifi2DMapRequestCommand *cmd) {
    if (queue->tail == queue->top) {
        return FALSE;
    }
    *cmd = queue->buff[queue->top];
    queue->top = (queue->top + 1) % queue->num;
    return TRUE;
}
