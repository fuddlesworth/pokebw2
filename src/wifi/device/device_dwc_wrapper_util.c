// The ROM names this file dwc_raputil.c.
#include "types.h"
#include "dwc/utility.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "system/net/net_wireless_scan_dwc.h"
#include "wifi/device/device_dwc_utility.h"

// The game's procs around NitroDWC's Wi-Fi Connection settings (dwc_raputil.c, from the string of its allocation),
// which the start menu and the Game Sync event open. The rest of the overlay is the library's

static void DwcWrapperUtil_StartUtility(HeapID heapId);
static BOOL DwcWrapperUtil_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL DwcWrapperUtil_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL DwcWrapperUtil_ResetProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL DwcWrapperUtil_ProcExit(GameProc *proc, u32 *state, void *param, void *work);

const GameProcFunctions DWC_UTILITY_RESET_PROC_FUNCTIONS = {
    DwcWrapperUtil_ProcInit,
    DwcWrapperUtil_ProcMain,
    DwcWrapperUtil_ResetProcExit,
};

const GameProcFunctions DWC_UTILITY_PROC_FUNCTIONS = {
    DwcWrapperUtil_ProcInit,
    DwcWrapperUtil_ProcMain,
    DwcWrapperUtil_ProcExit,
};

// Runs the settings with interrupts off, which a DSi skips
static void DwcWrapperUtil_StartUtility(HeapID heapId) {
    u32 mask = OS_DisableInterrupts();
    void *work = GFL_HeapAllocate(heapId, DWC_UTILITY_WORK_SIZE, TRUE, "dwc_raputil.c", 61);

    if (!OS_IsRunOnTwl()) {
        DWC_StartUtility(work, DWC_LANGUAGE_ENGLISH, DWC_UTILITY_TOP_MENU_FOR_USA);
    }
    GFL_HeapFree(work);
    OS_RestoreInterrupts(mask);
    OS_EnableIrq();
}

static BOOL DwcWrapperUtil_ProcInit(GameProc *proc, u32 *state, void *param, void *work) {
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_DWC_UTILITY, 0x40100);
    NetDefine_LoadDevice(GFL_NET_TYPE_WIFI);
    GFL_OvlLoad(OVERLAY_ID(181));
    return TRUE;
}

static BOOL DwcWrapperUtil_ProcMain(GameProc *proc, u32 *state, void *param, void *work) {
    DwcWrapperUtil_StartUtility(HEAPID_DWC_UTILITY);
    return TRUE;
}

// Restarts the game, for the start menu
static BOOL DwcWrapperUtil_ResetProcExit(GameProc *proc, u32 *state, void *param, void *work) {
    OS_ResetSystem(0);
    return TRUE;
}

static BOOL DwcWrapperUtil_ProcExit(GameProc *proc, u32 *state, void *param, void *work) {
    NetDefine_UnloadDevice(GFL_NET_TYPE_WIFI);
    GFL_OvlUnload(OVERLAY_ID(181));
    GFL_HeapDelete(HEAPID_DWC_UTILITY);
    downloadPlayConfigForWifi();
    return TRUE;
}
