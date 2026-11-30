#ifndef POKEBW2_WIFI_DEVICE_DEVICE_DWC_WRAPPER_COMMON_H
#define POKEBW2_WIFI_DEVICE_DEVICE_DWC_WRAPPER_COMMON_H

#include "types.h"
#include "dwc/account.h"
#include "dwc/memfunc.h"
#include "gfl/heap/heap.h"

// dwc_rapcommon.c, in overlay 11: what the Wi-Fi connection shares with the applications that use it

// Starts the DWC library with a heap of its own in heapId, and shows the user info warning if that returns
// DWC_INIT_RESULT_DESTROY_OTHER_SETTING
void DWCWrapperCommon_StartLibrary(u32 heapId);
// Gives the library a second heap of size bytes in heapId, which allocations named name and larger than minSize use
void DWCWrapperCommon_SetSubHeap(u32 name, u32 size, HeapID heapId);
void DWCWrapperCommon_SetSubHeapEx(u32 name, u32 size, u32 minSize, HeapID heapId);
// Ends the second heap, now or once its blocks are freed
void DWCWrapperCommon_EndSubHeap(void);
// The heap to delete with the second heap
void DWCWrapperCommon_SetSubHeapOwner(HeapID heapId);
// The library's allocator and deallocator
void *DWCWrapperCommon_Alloc(DWCAllocType name, u32 size, int align);
void DWCWrapperCommon_Free(DWCAllocType name, void *ptr, u32 size);
// Creates and destroys the work and the library's heap
void DWCWrapperCommon_Create(HeapID heapId, u32 size);
void DWCWrapperCommon_Delete(void);
// Clears the user data and creates it if it is not valid
void DWCWrapperCommon_ResetUserData(DWCUserData *userData);
// How DWCWrapperCommon_CheckError found the connection, which WifiBattleMatchNetResult follows: no error, or one it
// cleared; DWC shut down and the error screen shown (an error with hasSession FALSE); the error recorded for the
// caller to end on; the Wi-Fi error screen shown; and, with keepError TRUE, the connection to the other player lost
// (error types 0x3f0 and 0x3f1), Wi-Fi disconnected and the error screen shown
enum {
    DWC_WRAPPER_RESULT_OK,
    DWC_WRAPPER_RESULT_DISCONNECTED,
    DWC_WRAPPER_RESULT_FAILED,
    DWC_WRAPPER_RESULT_NET_ERROR,
    DWC_WRAPPER_RESULT_TIMEOUT,
};

// Checks the network's error and handles it, returning a DWC_WRAPPER_RESULT_*; hasSession defers the error screen to
// the caller's session end, and keepError records the timeout and returns it rather than clearing it
int DWCWrapperCommon_CheckError(u32 hasSession, u32 keepError);

#endif // POKEBW2_WIFI_DEVICE_DEVICE_DWC_WRAPPER_COMMON_H
