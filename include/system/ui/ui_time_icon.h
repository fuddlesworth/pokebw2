#ifndef POKEBW2_SYSTEM_UI_UI_TIME_ICON_H
#define POKEBW2_SYSTEM_UI_UI_TIME_ICON_H

#include "types.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"

typedef struct WaitIcon WaitIcon;

// The hourglass (time_icon.c) that turns in the bottom right corner of a window while the game is busy. It clears its
// corner with clearColor when it goes, and shows each of its frames for interval frames. Our names

// Created with its bitmap only, and shown and stepped by a task of the manager once started
WaitIcon *WaitIcon_Alloc(HeapID heapId);
void WaitIcon_Start(WaitIcon *icon, TCBManager *tcbManager, BmpWindow *window, u8 clearColor, u8 interval);
void WaitIcon_Free(WaitIcon *icon);
// Created shown, stepped by a task of the manager, or by its owner through WaitIcon_Main if the manager is NULL
WaitIcon *WaitIcon_Create(TCBManager *tcbManager, BmpWindow *window, u8 clearColor, u8 interval, HeapID heapId);
void WaitIcon_Main(WaitIcon *icon);
// Created shown, as the data of a task of the manager
WaitIcon *WaitIcon_CreateTCBEx(TCBExManager *tcbManager, BmpWindow *window, u8 clearColor, u8 interval, HeapID heapId);

#endif // POKEBW2_SYSTEM_UI_UI_TIME_ICON_H
