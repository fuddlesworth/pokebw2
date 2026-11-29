// The ROM names this file mbp.c.
#include "types.h"
#include "app/multiboot_parent/multiboot_parent.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "nitro/fs.h"
#include "nitro/mb.h"
#include "nitro/os.h"
#include "nitro/rtc.h"
#include "nitro/wm.h"

// The DS Download Play parent of NitroSDK's demos (mbp.c), which Game Freak took over with its heap, its asserts and
// a fixed-size file buffer. It hands the child program to the library and tracks each child's state in bitmaps by AID

// How many children may connect
#define MULTIBOOT_PARENT_CHILD_MAX 1
// The size of the file buffer, which holds the child program's segment
#define MULTIBOOT_PARENT_FILE_BUF_SIZE 0x10000
#define MULTIBOOT_PARENT_DMA_NUMBER 1

// The state of each child
enum {
    MULTIBOOT_PARENT_CHILDSTATE_NONE,
    MULTIBOOT_PARENT_CHILDSTATE_CONNECTING,
    MULTIBOOT_PARENT_CHILDSTATE_REQUEST,
    MULTIBOOT_PARENT_CHILDSTATE_ENTRY,
    MULTIBOOT_PARENT_CHILDSTATE_DOWNLOADING,
    MULTIBOOT_PARENT_CHILDSTATE_BOOTABLE,
    MULTIBOOT_PARENT_CHILDSTATE_REBOOT,
};

typedef struct {
    u16 state;
    // The children in each state, by AID
    u16 connectChildBmp;
    u16 requestChildBmp;
    u16 entryChildBmp;
    u16 downloadChildBmp;
    u16 bootableChildBmp;
    u16 rebootChildBmp;
    // Whether the library runs
    BOOL started;
} MultibootParentState;

typedef struct {
    MBUserInfo user;
    u8 macAddress[6];
    u16 playerNo;
} MultibootParentChildInfo;

static BOOL MultibootParent_RegistFile(const MBGameRegistry *gameInfo);
static void MultibootParent_AcceptChild(u16 childAid);
static void MultibootParent_KickChild(u16 childAid);
static void MultibootParent_StartDownload(u16 childAid);
static void MultibootParent_CheckRebootEnd(void);
static void MultibootParent_ParentStateCallback(u16 childAid, u32 status, void *arg);
static void MultibootParent_ChangeState(u16 state);
static int MultibootParent_GetChildState(u16 childAid);
static u16 MultibootParent_GetChildBmp(int bmpType);
static const char *MultibootParent_GetStateName(u16 state);
static const char *MultibootParent_GetCallbackName(u32 status);

static HeapID sHeapId = 0xffff;
static u8 *sFilebuf;
static MultibootParentState multibootParentState;
static MultibootParentChildInfo childInfo[MULTIBOOT_PARENT_CHILD_MAX];
// The library's work
static void *sCWork;

// The bitmaps of the children by state, and the names of the states and of the callback's statuses for debug output.
// Only the demo's functions that the game doesn't call read them. The names of these and of the file's statics are
// ours, except multibootParentState and childInfo, which are the demo's
u16 *MultibootParent_ChildBmps[] = {
    &multibootParentState.connectChildBmp,  &multibootParentState.requestChildBmp,
    &multibootParentState.entryChildBmp,    &multibootParentState.downloadChildBmp,
    &multibootParentState.bootableChildBmp, &multibootParentState.rebootChildBmp,
};

const char *MultibootParent_CallbackNames[] = {
    "MB_COMM_PSTATE_NONE",         "MB_COMM_PSTATE_INIT_COMPLETE",
    "MB_COMM_PSTATE_CONNECTED",    "MB_COMM_PSTATE_DISCONNECTED",
    "MB_COMM_PSTATE_KICKED",       "MB_COMM_PSTATE_REQ_ACCEPTED",
    "MB_COMM_PSTATE_SEND_PROCEED", "MB_COMM_PSTATE_SEND_COMPLETE",
    "MB_COMM_PSTATE_BOOT_REQUEST", "MB_COMM_PSTATE_BOOT_STARTABLE",
    "MB_COMM_PSTATE_REQUESTED",    "MB_COMM_PSTATE_MEMBER_FULL",
    "MB_COMM_PSTATE_END",          "MB_COMM_PSTATE_ERROR",
    "MB_COMM_PSTATE_WAIT_TO_SEND",
};

const char *MultibootParent_StateNames[] = {
    "MBP_STATE_STOP",      "MBP_STATE_IDLE",     "MBP_STATE_ENTRY",  "MBP_STATE_DATASENDING",
    "MBP_STATE_REBOOTING", "MBP_STATE_COMPLETE", "MBP_STATE_CANCEL", "MBP_STATE_ERROR",
};

// Accessors of the tables, which nothing calls, so MWCC doesn't emit them. They stand for the demo's functions that
// the linker dropped from the ROM: reading the tables keeps them in the file's shared .data, as the ROM has them.
// Their bodies are guesses
static u16 MultibootParent_GetChildBmp(int bmpType) {
    return *MultibootParent_ChildBmps[bmpType];
}

static const char *MultibootParent_GetStateName(u16 state) {
    return MultibootParent_StateNames[state];
}

static const char *MultibootParent_GetCallbackName(u32 status) {
    return MultibootParent_CallbackNames[status];
}

static inline void MultibootParent_DisconnectChildFromBmp(u16 aid) {
    u16 aidMask = ~(1 << aid);
    u32 enabled = OS_DisableInterrupts();

    multibootParentState.connectChildBmp &= aidMask;
    multibootParentState.requestChildBmp &= aidMask;
    multibootParentState.entryChildBmp &= aidMask;
    multibootParentState.downloadChildBmp &= aidMask;
    multibootParentState.bootableChildBmp &= aidMask;
    multibootParentState.rebootChildBmp &= aidMask;
    OS_RestoreInterrupts(enabled);
}

static inline void MultibootParent_DisconnectChild(u16 aid) {
    MultibootParent_DisconnectChildFromBmp(aid);
    MB_DisconnectChild(aid);
}

void MultibootParent_Init(HeapID heapId, u32 ggid, u32 tgid) {
    MBUserInfo myUser;
    OSOwnerInfoEx info;

    OS_GetOwnerInfoEx(&info);
    myUser.favoriteColor = info.favoriteColor;
    myUser.nameLength = info.nickNameLength;
    MI_CpuCopy8(info.nickName, myUser.name, info.nickNameLength * 2);
    sHeapId = heapId;
    // The parent is player 0
    myUser.playerNo = 0;
    multibootParentState = (const MultibootParentState){ MULTIBOOT_PARENT_STATE_STOP, 0, 0, 0, 0, 0, 0 };
    sCWork = allocConfigDSSoftwareFeature(sHeapId, MB_SYSTEM_BUF_SIZE, "mbp.c", 160);
    if (MB_Init(sCWork, &myUser, ggid, tgid, MULTIBOOT_PARENT_DMA_NUMBER) != MB_ERRCODE_SUCCESS) {
        GFL_ASSERT_MESSAGE(0, "ERROR in MB_Init\n");
    }
    MB_SetParentCommParam(MB_COMM_PARENT_SEND_MIN, MULTIBOOT_PARENT_CHILD_MAX);
    MB_CommSetParentStateCallback(MultibootParent_ParentStateCallback);
    MultibootParent_ChangeState(MULTIBOOT_PARENT_STATE_IDLE);
}

void MultibootParent_Start(const MBGameRegistry *gameInfo, u16 channel) {
    MultibootParent_ChangeState(MULTIBOOT_PARENT_STATE_ENTRY);
    if (MB_StartParent(channel) != MB_ERRCODE_SUCCESS) {
        MultibootParent_ChangeState(MULTIBOOT_PARENT_STATE_ERROR);
        return;
    }
    multibootParentState.started = TRUE;
    if (!MultibootParent_RegistFile(gameInfo)) {
        GFL_ASSERT_MESSAGE(0, "Illegal multiboot gameInfo\n");
    }
}

static BOOL MultibootParent_RegistFile(const MBGameRegistry *gameInfo) {
    FSFile file;
    FSFile *p_file;
    BOOL ret = FALSE;

    if (gameInfo->romFilePathp == NULL) {
        p_file = NULL;
    } else {
        p_file = &file;
        FS_InitFile(p_file);
        if (!FS_OpenFile(p_file, gameInfo->romFilePathp)) {
            return ret;
        }
    }
    if (MB_GetSegmentLength(p_file) != 0) {
        sFilebuf = GFL_HeapAllocate(sHeapId, MULTIBOOT_PARENT_FILE_BUF_SIZE, TRUE, "mbp.c", 289);
        if (sFilebuf != NULL) {
            if (MB_ReadSegment(p_file, sFilebuf, MULTIBOOT_PARENT_FILE_BUF_SIZE) &&
                MB_RegisterFile(gameInfo, sFilebuf)) {
                ret = TRUE;
            }
            if (!ret) {
                GFL_HeapFree(sFilebuf);
                // BUG: The buffer is freed but kept, so MultibootParent_FreeBuffers or the end of the library frees it
                // again
#ifdef BUGFIX
                sFilebuf = NULL;
#endif
            }
        }
    }
    if (p_file == &file) {
        FS_CloseFile(&file);
    }
    return ret;
}

static void MultibootParent_AcceptChild(u16 childAid) {
    if (!MB_CommResponseRequest(childAid, MB_COMM_RESPONSE_REQUEST_ACCEPT)) {
        MultibootParent_DisconnectChild(childAid);
    }
}

static void MultibootParent_KickChild(u16 childAid) {
    if (!MB_CommResponseRequest(childAid, MB_COMM_RESPONSE_REQUEST_KICK)) {
        MultibootParent_DisconnectChild(childAid);
        return;
    }
    {
        u32 enabled = OS_DisableInterrupts();

        multibootParentState.requestChildBmp &= ~(1 << childAid);
        multibootParentState.connectChildBmp &= ~(1 << childAid);
        OS_RestoreInterrupts(enabled);
    }
}

static void MultibootParent_StartDownload(u16 childAid) {
    if (!MB_CommResponseRequest(childAid, MB_COMM_RESPONSE_REQUEST_DOWNLOAD)) {
        MultibootParent_DisconnectChild(childAid);
        return;
    }
    {
        u32 enabled = OS_DisableInterrupts();

        multibootParentState.entryChildBmp &= ~(1 << childAid);
        multibootParentState.downloadChildBmp |= 1 << childAid;
        OS_RestoreInterrupts(enabled);
    }
}

BOOL MultibootParent_IsBootableAll(void) {
    u16 aid;

    if (multibootParentState.connectChildBmp == 0) {
        return FALSE;
    }
    for (aid = 1; aid < 16; aid++) {
        if (!(multibootParentState.connectChildBmp & (1 << aid))) {
            continue;
        }
        if (!MB_CommIsBootable(aid)) {
            return FALSE;
        }
    }
    return TRUE;
}

void MultibootParent_StartRebootAll(void) {
    u16 aid;
    u16 sentChild = 0;

    for (aid = 1; aid < 16; aid++) {
        if (!(multibootParentState.bootableChildBmp & (1 << aid))) {
            continue;
        }
        if (!MB_CommBootRequest(aid)) {
            MultibootParent_DisconnectChild(aid);
            continue;
        }
        sentChild |= 1 << aid;
    }
    if (sentChild == 0) {
        MultibootParent_ChangeState(MULTIBOOT_PARENT_STATE_ERROR);
        return;
    }
    MultibootParent_ChangeState(MULTIBOOT_PARENT_STATE_REBOOTING);
}

void MultibootParent_Cancel(void) {
    MultibootParent_ChangeState(MULTIBOOT_PARENT_STATE_CANCEL);
    if (multibootParentState.started == TRUE) {
        multibootParentState.started = FALSE;
        MB_End();
    }
}

// Ends the library once every child has rebooted into the downloaded program
static void MultibootParent_CheckRebootEnd(void) {
    if (multibootParentState.state == MULTIBOOT_PARENT_STATE_REBOOTING &&
        multibootParentState.connectChildBmp == multibootParentState.rebootChildBmp &&
        multibootParentState.started == TRUE) {
        multibootParentState.started = FALSE;
        MB_End();
    }
}

static void MultibootParent_ParentStateCallback(u16 childAid, u32 status, void *arg) {
    switch (status) {
    case MB_COMM_PSTATE_INIT_COMPLETE:
        break;
    case MB_COMM_PSTATE_CONNECTED: {
        WMStartParentCallback *p = arg;

        if (MultibootParent_GetState() != MULTIBOOT_PARENT_STATE_ENTRY) {
            break;
        }
        {
            u32 enabled = OS_DisableInterrupts();

            multibootParentState.connectChildBmp |= 1 << childAid;
            OS_RestoreInterrupts(enabled);
        }
        childInfo[childAid - 1].macAddress[0] = p->macAddress[0];
        childInfo[childAid - 1].macAddress[1] = p->macAddress[1];
        childInfo[childAid - 1].macAddress[2] = p->macAddress[2];
        childInfo[childAid - 1].macAddress[3] = p->macAddress[3];
        childInfo[childAid - 1].macAddress[4] = p->macAddress[4];
        childInfo[childAid - 1].macAddress[5] = p->macAddress[5];
        childInfo[childAid - 1].playerNo = childAid;
        break;
    }
    case MB_COMM_PSTATE_DISCONNECTED:
        if (MultibootParent_GetChildState(childAid) != MULTIBOOT_PARENT_CHILDSTATE_REBOOT) {
            MultibootParent_DisconnectChildFromBmp(childAid);
            MultibootParent_CheckRebootEnd();
        }
        break;
    case MB_COMM_PSTATE_KICKED:
        break;
    case MB_COMM_PSTATE_REQUESTED: {
        const MBUserInfo *userInfo;

        if (MultibootParent_GetState() != MULTIBOOT_PARENT_STATE_ENTRY) {
            MultibootParent_KickChild(childAid);
            break;
        }
        multibootParentState.requestChildBmp |= 1 << childAid;
        MultibootParent_AcceptChild(childAid);
        userInfo = MB_CommGetChildUser(childAid);
        if (userInfo != NULL) {
            MI_CpuCopy8(userInfo, &childInfo[childAid - 1].user, sizeof(MBUserInfo));
        }
        break;
    }
    case MB_COMM_PSTATE_REQ_ACCEPTED:
        break;
    case MB_COMM_PSTATE_WAIT_TO_SEND:
        multibootParentState.requestChildBmp &= ~(1 << childAid);
        multibootParentState.entryChildBmp |= 1 << childAid;
        MultibootParent_StartDownload(childAid);
        break;
    case MB_COMM_PSTATE_SEND_PROCEED:
        break;
    case MB_COMM_PSTATE_SEND_COMPLETE:
        multibootParentState.downloadChildBmp &= ~(1 << childAid);
        multibootParentState.bootableChildBmp |= 1 << childAid;
        break;
    case MB_COMM_PSTATE_BOOT_REQUEST:
        break;
    case MB_COMM_PSTATE_BOOT_STARTABLE:
        multibootParentState.bootableChildBmp &= ~(1 << childAid);
        multibootParentState.rebootChildBmp |= 1 << childAid;
        MultibootParent_CheckRebootEnd();
        break;
    case MB_COMM_PSTATE_MEMBER_FULL:
        break;
    case MB_COMM_PSTATE_END:
        if (MultibootParent_GetState() == MULTIBOOT_PARENT_STATE_REBOOTING) {
            MultibootParent_ChangeState(MULTIBOOT_PARENT_STATE_COMPLETE);
        } else {
            MultibootParent_ChangeState(MULTIBOOT_PARENT_STATE_STOP);
        }
        if (sFilebuf != NULL) {
            GFL_HeapFree(sFilebuf);
            sFilebuf = NULL;
        }
        if (sCWork != NULL) {
            GFL_NetFreeAligned32(sCWork);
            sCWork = NULL;
        }
        break;
    case MB_COMM_PSTATE_ERROR: {
        MBErrorStatus *cb = arg;

        switch (cb->errcode) {
        case MB_ERRCODE_WM_FAILURE:
            break;
        case MB_ERRCODE_INVALID_PARAM:
        case MB_ERRCODE_INVALID_STATE:
        case MB_ERRCODE_FATAL:
            MultibootParent_ChangeState(MULTIBOOT_PARENT_STATE_ERROR);
            break;
        }
        break;
    }
    default:
        GFL_ASSERT_MESSAGE(0, "Get illegal parent state.\n");
    }
}

static void MultibootParent_ChangeState(u16 state) {
    multibootParentState.state = state;
}

u16 MultibootParent_GetState(void) {
    return multibootParentState.state;
}

static int MultibootParent_GetChildState(u16 childAid) {
    MultibootParentState tmpState;
    u16 bitmap = 1 << childAid;
    u32 enabled = OS_DisableInterrupts();

    if ((multibootParentState.connectChildBmp & bitmap) == 0) {
        OS_RestoreInterrupts(enabled);
        return MULTIBOOT_PARENT_CHILDSTATE_NONE;
    }
    MI_CpuCopy8(&multibootParentState, &tmpState, sizeof(MultibootParentState));
    OS_RestoreInterrupts(enabled);
    if (tmpState.requestChildBmp & bitmap) {
        return MULTIBOOT_PARENT_CHILDSTATE_REQUEST;
    }
    if (tmpState.entryChildBmp & bitmap) {
        return MULTIBOOT_PARENT_CHILDSTATE_ENTRY;
    }
    if (tmpState.downloadChildBmp & bitmap) {
        return MULTIBOOT_PARENT_CHILDSTATE_DOWNLOADING;
    }
    if (tmpState.bootableChildBmp & bitmap) {
        return MULTIBOOT_PARENT_CHILDSTATE_BOOTABLE;
    }
    if (tmpState.rebootChildBmp & bitmap) {
        return MULTIBOOT_PARENT_CHILDSTATE_REBOOT;
    }
    return MULTIBOOT_PARENT_CHILDSTATE_CONNECTING;
}

void MultibootParent_FreeBuffers(void) {
    if (sFilebuf != NULL) {
        GFL_HeapFree(sFilebuf);
        sFilebuf = NULL;
    }
    if (sCWork != NULL) {
        GFL_NetFreeAligned32(sCWork);
        sCWork = NULL;
    }
}

BOOL MultibootParent_IsStarted(void) {
    return multibootParentState.started;
}
