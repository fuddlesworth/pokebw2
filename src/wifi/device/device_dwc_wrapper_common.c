// dwc_rapcommon.c: the memory the Wi-Fi connection's DWC library allocates from, its start-up, and what an
// application does with the connection's error. The names are ours

#include "types.h"
#include "dwc/dwc.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_state.h"
#include "gfl/task/task_gf_overlay.h"
#include "nitro/os.h"
#include "nnsys/fnd.h"
#include "text/system/wifi_error.h"
#include "wifi/device/device_dwc_wrapper_common.h"
#include "wifi/net/net_wfc_user_info_warning.h"

// The group ID of the second heap's blocks, which tells DWCWrapperCommon_Free which heap a block is from
#define DWC_WRAPPER_SUB_HEAP_GROUP_ID 0xea

typedef struct DWCWrapperCommonWork {
    NNSFndHeapHandle heap;
    void *heapPtr;
    // A second heap for an application, which the library allocates from while it is set
    NNSFndHeapHandle headHandleSub;
    void *heapPtrSub;
    u32 subName;
    int subCount;
    u32 subMinSize;
    int destroySub;
    u16 subHeapId;
} DWCWrapperCommonWork;

static DWCWrapperCommonWork *pDwcWrapperWork;

static void DWCWrapperCommon_DestroySubHeap(void);
static int DWCWrapperCommon_Init(HeapID heapId);
static void DWCWrapperCommon_ShutdownLibrary(void);

void DWCWrapperCommon_StartLibrary(u32 heapId) {
    if (DWCWrapperCommon_Init(heapId) == DWC_INIT_RESULT_DESTROY_OTHER_SETTING) {
        GFL_OvlLoad(OVERLAY_WFC_USER_INFO_WARNING);
        WFCUserInfoWarning_Show();
        GFL_OvlUnload(OVERLAY_WFC_USER_INFO_WARNING);
    }
}

void DWCWrapperCommon_SetSubHeap(u32 name, u32 size, HeapID heapId) {
    DWCWrapperCommon_SetSubHeapEx(name, size, 0, heapId);
}

void DWCWrapperCommon_SetSubHeapEx(u32 name, u32 size, u32 minSize, HeapID heapId) {
    // GFL_ASSERT written out: the game prints the names this code had before, for pDwcWrapperWork (pDwcRapWork)
    if (!(pDwcWrapperWork != NULL)) {
        GFL_DebugAssertFail("", 0, "pDwcRapWork != NULL");
    }
    // GFL_ASSERT written out: the game prints the names this code had before, for pDwcWrapperWork (pDwcRapWork)
    if (!(pDwcWrapperWork->heapPtrSub == NULL)) {
        GFL_DebugAssertFail("", 0, "pDwcRapWork->heapPtrSub == NULL");
    }
    // GFL_ASSERT written out: the game prints the names this code had before, for pDwcWrapperWork (pDwcRapWork)
    if (!(pDwcWrapperWork->headHandleSub == NULL)) {
        GFL_DebugAssertFail("", 0, "pDwcRapWork->headHandleSub == NULL");
    }

    pDwcWrapperWork->heapPtrSub = GFL_HeapAllocate(heapId, size - 0x80, FALSE, "dwc_rapcommon.c", 98);
    pDwcWrapperWork->headHandleSub =
        NNS_FndCreateExpHeapEx((void *)(((u32)pDwcWrapperWork->heapPtrSub + 0x1f) & ~0x1f), size - 0xc0, 0);
    pDwcWrapperWork->subName = name;
    NNS_FndSetAllocModeForExpHeap(pDwcWrapperWork->headHandleSub, 1);
    NNS_FndSetGroupIDForExpHeap(pDwcWrapperWork->headHandleSub, DWC_WRAPPER_SUB_HEAP_GROUP_ID);
    pDwcWrapperWork->subMinSize = minSize;
}

void DWCWrapperCommon_EndSubHeap(void) {
    // GFL_ASSERT written out: the game prints the names this code had before, for pDwcWrapperWork (pDwcRapWork)
    if (!(pDwcWrapperWork)) {
        GFL_DebugAssertFail("", 0, "pDwcRapWork");
    }

    if (pDwcWrapperWork->subCount != 0) {
        // Blocks of the second heap are still allocated
        NetState_RecordError(0, 0, 0, GFL_NET_DEVICE_STATUS_FATAL);
        pDwcWrapperWork->destroySub = TRUE;
    } else {
        DWCWrapperCommon_DestroySubHeap();
    }
}

static void DWCWrapperCommon_DestroySubHeap(void) {
    if (pDwcWrapperWork->heapPtrSub != NULL) {
        NNS_FndDestroyExpHeap(pDwcWrapperWork->headHandleSub);
        GFL_HeapFree(pDwcWrapperWork->heapPtrSub);
        pDwcWrapperWork->headHandleSub = NULL;
        pDwcWrapperWork->heapPtrSub = NULL;
        if (pDwcWrapperWork->subHeapId != 0) {
            GFL_HeapDelete(pDwcWrapperWork->subHeapId);
            pDwcWrapperWork->subHeapId = 0;
        }
    }
}

void DWCWrapperCommon_SetSubHeapOwner(HeapID heapId) {
    pDwcWrapperWork->subHeapId = heapId;
}

void *DWCWrapperCommon_Alloc(DWCAllocType name, u32 size, int align) {
    void *ptr;
    u32 mask;

    if (pDwcWrapperWork->headHandleSub != NULL && name == pDwcWrapperWork->subName &&
        size > pDwcWrapperWork->subMinSize) {
        mask = OS_DisableInterrupts();
        ptr = NNS_FndAllocFromExpHeapEx(pDwcWrapperWork->headHandleSub, size, align);
        OS_RestoreInterrupts(mask);
        pDwcWrapperWork->subCount++;
    } else {
        mask = OS_DisableInterrupts();
        ptr = NNS_FndAllocFromExpHeapEx(pDwcWrapperWork->heap, size, align);
        OS_RestoreInterrupts(mask);
    }

    if (ptr == NULL) {
        AssertFailErrorDisplay();
        NetState_RecordError(0, 0, 0, GFL_NET_DEVICE_STATUS_FATAL);
        return NULL;
    }
    return ptr;
}

void DWCWrapperCommon_Free(DWCAllocType name, void *ptr, u32 size) {
    u32 mask;

    if (ptr != NULL) {
        if (NNS_FndGetGroupIDForMBlockExpHeap(ptr) == DWC_WRAPPER_SUB_HEAP_GROUP_ID) {
            if (pDwcWrapperWork->headHandleSub != NULL) {
                mask = OS_DisableInterrupts();
                NNS_FndFreeToExpHeap(pDwcWrapperWork->headHandleSub, ptr);
                OS_RestoreInterrupts(mask);
                pDwcWrapperWork->subCount--;
            } else {
                NetState_RecordError(0, 0, 0, GFL_NET_DEVICE_STATUS_FATAL);
            }
        } else {
            mask = OS_DisableInterrupts();
            NNS_FndFreeToExpHeap(pDwcWrapperWork->heap, ptr);
            OS_RestoreInterrupts(mask);
        }
    }
}

void DWCWrapperCommon_Create(HeapID heapId, u32 size) {
    // clang-format off
    // GFL_ASSERT written out: the game prints the names this code had before, for pDwcWrapperWork (pDwcRapWork)
    if (!(pDwcWrapperWork==NULL)) {
        GFL_DebugAssertFail("", 0, "pDwcRapWork==NULL");
    }
    // clang-format on

    pDwcWrapperWork = GFL_HeapAllocate(HEAPID_SYSTEM, sizeof(DWCWrapperCommonWork), TRUE, "dwc_rapcommon.c", 332);
    pDwcWrapperWork->heapPtr = GFL_HeapAllocate(heapId, size - 0x80, FALSE, "dwc_rapcommon.c", 333);
    pDwcWrapperWork->heap =
        NNS_FndCreateExpHeapEx((void *)(((u32)pDwcWrapperWork->heapPtr + 0x1f) & ~0x1f), size - 0xc0, 0);
    pDwcWrapperWork->subHeapId = 0;
}

void DWCWrapperCommon_Delete(void) {
    // GFL_ASSERT written out: the game prints the names this code had before, for pDwcWrapperWork (pDwcRapWork)
    if (!(pDwcWrapperWork)) {
        GFL_DebugAssertFail("", 0, "pDwcRapWork");
    }

    if (pDwcWrapperWork->destroySub == TRUE || pDwcWrapperWork->heapPtrSub != NULL) {
        DWCWrapperCommon_DestroySubHeap();
    }
    NNS_FndDestroyExpHeap(pDwcWrapperWork->heap);
    GFL_HeapFree(pDwcWrapperWork->heapPtr);
    GFL_HeapFree(pDwcWrapperWork);
    pDwcWrapperWork = NULL;
}

static int DWCWrapperCommon_Init(HeapID heapId) {
    int result;

    DWCWrapperCommon_Create(heapId, 0x40000);
    result = DWC_InitForProduction("syachi2ds", 0x4952414a, DWCWrapperCommon_Alloc, DWCWrapperCommon_Free);
    DWCWrapperCommon_Delete();
    return result;
}

void DWCWrapperCommon_ResetUserData(DWCUserData *userData) {
    MIi_CpuClearFast(0, userData, sizeof(DWCUserData));
    if (!DWC_CheckUserData(userData)) {
        DWC_CreateUserData(userData);
        DWC_ClearDirtyFlag(userData);
    }
}

static void DWCWrapperCommon_ShutdownLibrary(void) {
    NetState_ClearWifiError();
    NetState_ClearError();
    DWC_ClearError();
}

int DWCWrapperCommon_CheckError(u32 hasSession, u32 keepError) {
    GFLNetErrorInfo *error;
    int type;

    if (GFL_NetIsInitialized()) {
        error = NetState_GetErrorInfo();
        if (GFL_NetErrorCheck()) {
            switch (error->errorType) {
            case DWC_ETYPE_LIGHT:
            case DWC_ETYPE_SHOW_ERROR:
                if (hasSession == 0) {
                    DWCWrapperCommon_ShutdownLibrary();
                    GFL_NetErrorShowScreen();
                    GFL_NetErrorClear();
                    return DWC_WRAPPER_RESULT_DISCONNECTED;
                }
                DWC_ClearError();
                // fall through
            case DWC_ETYPE_SHUTDOWN_FM:
            case DWC_ETYPE_SHUTDOWN_GHTTP:
            case DWC_ETYPE_SHUTDOWN_ND:
                GFL_NetErrorMarkShown();
                GFL_NetErrorRecordWifi(WifiError_Text_CommunicationErrorHaveBeen_2);
                return DWC_WRAPPER_RESULT_FAILED;
            case DWC_ETYPE_DISCONNECT:
                GFL_NetErrorMarkShown();
                return DWC_WRAPPER_RESULT_FAILED;
            case DWC_ETYPE_FATAL:
                GFL_NetErrorShowWifi(WifiError_Text_NintendoWiFiConnection_3);
                return DWC_WRAPPER_RESULT_NET_ERROR;
            }
        }

        type = error->type;
        if (type == 0x3f0 || type == 0x3f1) {
            if (keepError != 0) {
                GFL_NetErrorRecord();
                DWCWrapperCommon_ShutdownLibrary();
                NetState_WifiDisconnect(TRUE);
                GFL_NetErrorShowScreen();
                GFL_NetErrorClear();
                return DWC_WRAPPER_RESULT_TIMEOUT;
            }
            NetState_ClearWifiError();
            GFL_NetErrorClear();
            NetState_ClearError();
            NetState_WifiDisconnect(TRUE);
            return DWC_WRAPPER_RESULT_OK;
        }
        if (type == 0x3f2 || type == 0x3f3 || type == 0x3f4 || type == 0x3f6) {
            if (hasSession == 0) {
                DWCWrapperCommon_ShutdownLibrary();
                GFL_NetErrorShowScreen();
                GFL_NetErrorClear();
                return DWC_WRAPPER_RESULT_DISCONNECTED;
            }
            GFL_NetErrorMarkShown();
            GFL_NetErrorRecordWifi(WifiError_Text_CommunicationErrorHaveBeen_2);
            return DWC_WRAPPER_RESULT_FAILED;
        }
        if (type == GFL_NET_DEVICE_STATUS_FATAL || type == 0x3f7 || type == 0x3f5) {
            GFL_NetErrorMarkShown();
            GFL_NetErrorRecordWifi(WifiError_Text_CommunicationErrorHaveBeen_2);
            return DWC_WRAPPER_RESULT_FAILED;
        }
    }
    return DWC_WRAPPER_RESULT_OK;
}
