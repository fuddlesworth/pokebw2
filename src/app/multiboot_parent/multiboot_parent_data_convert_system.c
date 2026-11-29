// The ROM names this file mb_parent_dataconv_sys.c.
#include "types.h"
#include "app/multiboot_parent/multiboot_parent.h"
#include "app/multiboot_parent/multiboot_parent_data_convert_system.h"
#include "app/multiboot_parent/multiboot_parent_multiboot_comm_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_wm_icon.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/mb.h"
#include "nitro/os.h"
#include "nitro/wm.h"
#include "system/ui/ui_text_speed.h"
#include "wifi/device/device_wireless_scan.h"

// The DS Download Play parent of Unova Link's Memory Link (mb_parent_dataconv_sys.c): it sends a program to a system
// with Black or White in it and receives that game's save data. It has no screens of its own: Unova Link's network
// code starts its steps with MBDataConv_Request and polls it each frame

#define MB_DATACONV_GGID 0x1380

// The steps of MBDataConv_Distribute: the wireless, the measure of the channels, DS Download Play's entry and the
// wireless's end
enum {
    MB_DATACONV_DIST_SEQ_START_WIRELESS,
    MB_DATACONV_DIST_SEQ_MEASURE_CHANNEL,
    MB_DATACONV_DIST_SEQ_WAIT_MEASURE,
    MB_DATACONV_DIST_SEQ_START_MBP,
    MB_DATACONV_DIST_SEQ_ENTRY,
    MB_DATACONV_DIST_SEQ_END_WIRELESS,
    MB_DATACONV_DIST_SEQ_WAIT_WIRELESS_END,
    MB_DATACONV_DIST_SEQ_DONE,
};

// The steps of MBDataConv_Connect: the net, the connection to the child, the parent's info, the data the child sends,
// and the end
enum {
    MB_DATACONV_CONNECT_SEQ_START_NET,
    MB_DATACONV_CONNECT_SEQ_WAIT_NET,
    MB_DATACONV_CONNECT_SEQ_CONNECT,
    MB_DATACONV_CONNECT_SEQ_WAIT_CONNECT,
    MB_DATACONV_CONNECT_SEQ_SEND_PARENT_INFO,
    MB_DATACONV_CONNECT_SEQ_WAIT_DATA,
    MB_DATACONV_CONNECT_SEQ_SEND_END,
    MB_DATACONV_CONNECT_SEQ_WAIT_DISCONNECT,
    MB_DATACONV_CONNECT_SEQ_WAIT_NET_END,
    MB_DATACONV_CONNECT_SEQ_DONE,
};

// What MBDataConv_UpdateEntry returns: the entry goes on, the children have booted the program, or the distribution
// has stopped
enum {
    MB_DATACONV_ENTRY_RUNNING,
    MB_DATACONV_ENTRY_BOOTED,
    MB_DATACONV_ENTRY_STOPPED,
};

// A step: returns TRUE once done
typedef BOOL (*MBDataConvStep)(MBDataConv *conv, u32 *seq);

struct MBDataConv {
    HeapID heapId;
    MBCommSys *comm;
    MBGameRegistry *registry;
    u32 connectFrames;
    u32 seq;
    // Keeps the children from rebooting into the program, and cancels the distribution
    BOOL holdReboot;
    BOOL cancel;
    BOOL distributed;
    BOOL wirelessStarted;
    MBCommParentInfo parentInfo;
    MBDataConvStep step;
    u32 result;
};

static BOOL MBDataConv_Distribute(MBDataConv *conv, u32 *seq);
static BOOL MBDataConv_Connect(MBDataConv *conv, u32 *seq);
static MBGameRegistry *MBDataConv_CreateRegistry(StringBuf *name, StringBuf *intro, HeapID heapId);
static void MBDataConv_FreeRegistry(MBGameRegistry *registry);
static int MBDataConv_UpdateEntry(MBDataConv *conv);
static BOOL MBDataConv_OnWirelessDone(BOOL success);
static void MBDataConv_SoftResetCallback(void *work);

static BOOL sMailboxDataConvWirelessDone;

MBDataConv *MBDataConv_Create(HeapID heapId) {
    MBDataConv *conv = GFL_HeapAllocate(heapId, sizeof(MBDataConv), TRUE, "mb_parent_dataconv_sys.c", 116);

    conv->heapId = heapId;
    conv->comm = MBComm_Create(heapId);
    GCTX_HIDBlockSleep(0x10);
    return conv;
}

void MBDataConv_Delete(MBDataConv *conv) {
    GCTX_HIDUnblockSleep(0x10);
    WmIcon_Delete();
    if (conv->registry != NULL) {
        MBDataConv_FreeRegistry(conv->registry);
        conv->registry = NULL;
    }
    MBComm_Delete(conv->comm);
    GFL_HeapFree(conv);
}

void MBDataConv_Update(MBDataConv *conv) {
    MBComm_Update(conv->comm);
    if (conv->step != NULL && conv->step(conv, &conv->seq)) {
        conv->step = NULL;
        conv->seq = 0;
    }
}

BOOL MBDataConv_Request(MBDataConv *conv, u32 request) {
    switch (request) {
    case MB_DATACONV_REQUEST_DISTRIBUTE:
        conv->step = MBDataConv_Distribute;
        break;
    case MB_DATACONV_REQUEST_HOLD_REBOOT:
        if (conv->step == MBDataConv_Distribute) {
            conv->holdReboot = TRUE;
        }
        break;
    case MB_DATACONV_REQUEST_CANCEL:
        if (conv->step == MBDataConv_Distribute) {
            conv->cancel = TRUE;
        }
        break;
    case MB_DATACONV_REQUEST_CONNECT:
        conv->step = MBDataConv_Connect;
        break;
    }
    return TRUE;
}

BOOL MBDataConv_IsIdle(MBDataConv *conv) {
    if (conv->step == NULL) {
        return TRUE;
    }
    return FALSE;
}

void MBDataConv_SetGameInfo(MBDataConv *conv, StringBuf *name, StringBuf *intro) {
    conv->registry = MBDataConv_CreateRegistry(name, intro, conv->heapId);
}

u32 MBDataConv_GetResult(MBDataConv *conv) {
    return conv->result;
}

void *MBDataConv_GetReceivedData(MBDataConv *conv) {
    return MBComm_GetData(conv->comm);
}

static BOOL MBDataConv_Distribute(MBDataConv *conv, u32 *seq) {
    if (conv->wirelessStarted &&
        (WH_GetSystemState() == WH_SYSSTATE_ERROR || WH_GetSystemState() == WH_SYSSTATE_FATAL)) {
        conv->distributed = FALSE;
        if (WH_Finalize() == TRUE) {
            MultibootParent_FreeBuffers();
            WH_Release();
            return TRUE;
        }
        return FALSE;
    }
    switch (*seq) {
    case MB_DATACONV_DIST_SEQ_START_WIRELESS:
        conv->wirelessStarted = TRUE;
        conv->cancel = FALSE;
        conv->holdReboot = FALSE;
        conv->distributed = FALSE;
        GFL_OvlLoad(OVERLAY_ID(30));
        sMailboxDataConvWirelessDone = FALSE;
        WH_Initialize(conv->heapId, MBDataConv_OnWirelessDone, 0);
        WmIcon_Create(240, 0, 0, conv->heapId);
        WmIcon_SetScreen(TRUE, conv->heapId);
        GCTX_HIDSetSoftResetCallback(MBDataConv_SoftResetCallback, conv);
        (*seq)++;
        break;
    case MB_DATACONV_DIST_SEQ_MEASURE_CHANNEL:
        if (WH_GetSystemState() == WH_SYSSTATE_IDLE && WH_StartMeasureChannel() == TRUE) {
            (*seq)++;
        }
        break;
    case MB_DATACONV_DIST_SEQ_WAIT_MEASURE:
        if (WH_GetSystemState() == WH_SYSSTATE_MEASURECHANNEL) {
            (*seq)++;
        }
        break;
    case MB_DATACONV_DIST_SEQ_START_MBP:
        MultibootParent_Init(conv->heapId, MB_DATACONV_GGID, MB_TGID_AUTO);
        MultibootParent_Start(conv->registry, WH_GetMeasureChannel());
        (*seq)++;
        break;
    case MB_DATACONV_DIST_SEQ_ENTRY:
        switch (MBDataConv_UpdateEntry(conv)) {
        case MB_DATACONV_ENTRY_RUNNING:
            break;
        case MB_DATACONV_ENTRY_BOOTED:
            conv->distributed = TRUE;
            (*seq)++;
            break;
        case MB_DATACONV_ENTRY_STOPPED:
            (*seq)++;
            break;
        }
        break;
    case MB_DATACONV_DIST_SEQ_END_WIRELESS:
        WH_End(MBDataConv_OnWirelessDone);
        (*seq)++;
        break;
    case MB_DATACONV_DIST_SEQ_WAIT_WIRELESS_END:
        if (sMailboxDataConvWirelessDone == TRUE) {
            GCTX_HIDSetSoftResetCallback(NULL, NULL);
            WH_Release();
            (*seq)++;
        }
        break;
    case MB_DATACONV_DIST_SEQ_DONE:
        GFL_OvlUnload(OVERLAY_ID(30));
        conv->wirelessStarted = FALSE;
        return TRUE;
    }
    WmIcon_SetStrength(WM_LINK_LEVEL_3 - WM_GetLinkLevel());
    WmIcon_Update();
    return FALSE;
}

static BOOL MBDataConv_Connect(MBDataConv *conv, u32 *seq) {
    switch (*seq) {
    case MB_DATACONV_CONNECT_SEQ_START_NET:
        MBComm_StartNet(conv->comm);
        GFL_NetSetIconScreen(TRUE, conv->heapId);
        (*seq)++;
        break;
    case MB_DATACONV_CONNECT_SEQ_WAIT_NET:
        if (MBComm_IsNetReady(conv->comm)) {
            (*seq)++;
        }
        break;
    case MB_DATACONV_CONNECT_SEQ_CONNECT:
        MBComm_Connect(conv->comm);
        (*seq)++;
        break;
    case MB_DATACONV_CONNECT_SEQ_WAIT_CONNECT:
        if (conv->connectFrames++ >= 1800) {
            conv->result = MB_DATACONV_RESULT_TIMEOUT;
            MBComm_EndNet(conv->comm);
            *seq = MB_DATACONV_CONNECT_SEQ_DONE;
        } else if (MBComm_IsConnected(conv->comm)) {
            (*seq)++;
        }
        break;
    case MB_DATACONV_CONNECT_SEQ_SEND_PARENT_INFO:
        conv->parentInfo.textSpeed = TextSpeed_GetCurrentWait();
        conv->parentInfo.language = GFL_MessageDataGetDefaultLangID();
        if (MBComm_SendParentInfo(conv->comm, &conv->parentInfo)) {
            (*seq)++;
        }
        break;
    case MB_DATACONV_CONNECT_SEQ_WAIT_DATA:
        if (MBComm_GetState(conv->comm) == MB_COMM_STATE_ERROR_1) {
            conv->result = MB_DATACONV_RESULT_CHILD_ERROR_1;
            MBComm_StartDisconnect(conv->comm);
            *seq = MB_DATACONV_CONNECT_SEQ_WAIT_DISCONNECT;
        } else if (MBComm_GetState(conv->comm) == MB_COMM_STATE_ERROR_2) {
            conv->result = MB_DATACONV_RESULT_CHILD_ERROR_2;
            MBComm_StartDisconnect(conv->comm);
            *seq = MB_DATACONV_CONNECT_SEQ_WAIT_DISCONNECT;
        } else if (MBComm_GetState(conv->comm) == MB_COMM_STATE_ERROR_3) {
            conv->result = MB_DATACONV_RESULT_CHILD_ERROR_3;
            MBComm_StartDisconnect(conv->comm);
            *seq = MB_DATACONV_CONNECT_SEQ_WAIT_DISCONNECT;
        } else if (MBComm_IsDataReceived(conv->comm) && MBComm_SendCommand(conv->comm, MB_COMM_CMD_CLOSE, 0) == TRUE) {
            (*seq)++;
        }
        break;
    case MB_DATACONV_CONNECT_SEQ_SEND_END:
        if (MBComm_SendCommand(conv->comm, MB_COMM_CMD_END, 0) == TRUE) {
            MBComm_StartDisconnect(conv->comm);
            (*seq)++;
        }
        break;
    case MB_DATACONV_CONNECT_SEQ_WAIT_DISCONNECT:
        if (MBComm_IsDisconnected(conv->comm)) {
            MBComm_EndNet(conv->comm);
            (*seq)++;
        }
        break;
    case MB_DATACONV_CONNECT_SEQ_WAIT_NET_END:
        if (MBComm_IsNetEnded(conv->comm)) {
            (*seq)++;
        }
        break;
    case MB_DATACONV_CONNECT_SEQ_DONE:
        return TRUE;
    }
    return FALSE;
}

static MBGameRegistry *MBDataConv_CreateRegistry(StringBuf *name, StringBuf *intro, HeapID heapId) {
    MBGameRegistry *registry = GFL_HeapAllocate(heapId, sizeof(MBGameRegistry), FALSE, "mb_parent_dataconv_sys.c", 530);
    u16 length;
    int i;

    registry->romFilePathp = "/dl_rom/child2_r_eng.srl";
    registry->gameNamep = GFL_HeapAllocate(heapId, 0x60, TRUE, "mb_parent_dataconv_sys.c", 537);
    length = GFL_StringBufGetCharCount(name);
    MI_CpuCopy16(GFL_StringBufGetStringPtr(name), registry->gameNamep, length * 2);
    registry->gameNamep[length] = 0;
    registry->gameIntroductionp = GFL_HeapAllocate(heapId, 0xc0, TRUE, "mb_parent_dataconv_sys.c", 545);
    length = GFL_StringBufGetCharCount(intro);
    MI_CpuCopy16(GFL_StringBufGetStringPtr(intro), registry->gameIntroductionp, length * 2);
    registry->gameIntroductionp[length] = 0;
    // The child's font has the characters of the game's charset at other codes
    for (i = 0; i < 0x60; i++) {
        if (registry->gameIntroductionp[i] == 0xfffe) {
            registry->gameIntroductionp[i] = 0xa;
        } else if (registry->gameIntroductionp[i] >= 0xff10 && registry->gameIntroductionp[i] <= 0xff19) {
            registry->gameIntroductionp[i] -= 0xfee0;
        }
    }
    for (i = 0; i < 0x30; i++) {
        if (registry->gameNamep[i] == 0xff29) {
            registry->gameNamep[i] = 0x49;
        } else if (registry->gameNamep[i] == 0xff24) {
            registry->gameNamep[i] = 0x44;
        } else if (registry->gameNamep[i] >= 0xff10 && registry->gameNamep[i] <= 0xff19) {
            registry->gameNamep[i] -= 0xfee0;
        }
    }
#ifdef BLACK2
    registry->iconCharPathp = "/dl_rom/icon_b.char";
    registry->iconPalettePathp = "/dl_rom/icon_b.plt";
#else
    registry->iconCharPathp = "/dl_rom/icon_w.char";
    registry->iconPalettePathp = "/dl_rom/icon_w.plt";
#endif
    registry->ggid = MB_DATACONV_GGID;
    registry->maxPlayerNum = 2;
    return registry;
}

static void MBDataConv_FreeRegistry(MBGameRegistry *registry) {
    GFL_HeapFree(registry->gameIntroductionp);
    GFL_HeapFree(registry->gameNamep);
    GFL_HeapFree(registry);
}

// Returns MB_DATACONV_ENTRY_*
static int MBDataConv_UpdateEntry(MBDataConv *conv) {
    switch (MultibootParent_GetState()) {
    case MULTIBOOT_PARENT_STATE_ENTRY:
        if (conv->cancel == TRUE) {
            MultibootParent_Cancel();
        } else if (conv->holdReboot == FALSE && MultibootParent_IsBootableAll()) {
            MultibootParent_StartRebootAll();
        }
        break;
    case MULTIBOOT_PARENT_STATE_COMPLETE:
        return MB_DATACONV_ENTRY_BOOTED;
    case MULTIBOOT_PARENT_STATE_ERROR:
        MultibootParent_Cancel();
        break;
    case MULTIBOOT_PARENT_STATE_STOP:
        return MB_DATACONV_ENTRY_STOPPED;
    }
    return MB_DATACONV_ENTRY_RUNNING;
}

static BOOL MBDataConv_OnWirelessDone(BOOL success) {
    sMailboxDataConvWirelessDone = TRUE;
    return TRUE;
}

static void MBDataConv_SoftResetCallback(void *work) {
    MBDataConv *conv = work;

    if (MultibootParent_IsStarted() == TRUE) {
        MultibootParent_Cancel();
    }
    while (MultibootParent_GetState() != MULTIBOOT_PARENT_STATE_STOP &&
           MultibootParent_GetState() != MULTIBOOT_PARENT_STATE_COMPLETE) {
        OS_WaitIrq(TRUE, OS_IE_V_BLANK);
    }
    if (conv->wirelessStarted == TRUE) {
        sMailboxDataConvWirelessDone = FALSE;
        while (WH_End(MBDataConv_OnWirelessDone)) {
            OS_WaitIrq(TRUE, OS_IE_V_BLANK);
        }
        while (sMailboxDataConvWirelessDone == FALSE) {
            OS_WaitIrq(TRUE, OS_IE_V_BLANK);
        }
    }
}
