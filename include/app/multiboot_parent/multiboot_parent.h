#ifndef POKEBW2_APP_MULTIBOOT_PARENT_MULTIBOOT_PARENT_H
#define POKEBW2_APP_MULTIBOOT_PARENT_MULTIBOOT_PARENT_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/mb.h"

// The DS Download Play parent of NitroSDK's demos (mbp.c), as Game Freak adapted it. The names are the demo's, except
// MultibootParent_FreeBuffers and MultibootParent_IsStarted, which are ours

// The parent's states
enum {
    MULTIBOOT_PARENT_STATE_STOP,
    MULTIBOOT_PARENT_STATE_IDLE,
    MULTIBOOT_PARENT_STATE_ENTRY,
    MULTIBOOT_PARENT_STATE_DATASENDING,
    MULTIBOOT_PARENT_STATE_REBOOTING,
    MULTIBOOT_PARENT_STATE_COMPLETE,
    MULTIBOOT_PARENT_STATE_CANCEL,
    MULTIBOOT_PARENT_STATE_ERROR,
};

void MultibootParent_Init(HeapID heapId, u32 ggid, u32 tgid);
void MultibootParent_Start(const MBGameRegistry *gameInfo, u16 channel);
BOOL MultibootParent_IsBootableAll(void);
void MultibootParent_StartRebootAll(void);
void MultibootParent_Cancel(void);
u16 MultibootParent_GetState(void);
// Frees the file buffer and the library's work
void MultibootParent_FreeBuffers(void);
// Whether the library runs, from MultibootParent_Start until it is ended
BOOL MultibootParent_IsStarted(void);

#endif // POKEBW2_APP_MULTIBOOT_PARENT_MULTIBOOT_PARENT_H
