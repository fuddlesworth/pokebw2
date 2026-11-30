#include "types.h"
#include "app/spin_trade/spin_trade.h"
#include "communication/union/union_app.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/net/net_system.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nnsys/g2d.h"
#include "system/game/game_data.h"
#include "system/player/player_my_status.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/spin_trade_receipt.h"

// The Spin Trade's receipt screen, where the parent waits for the group to gather and closes it, and the others wait
// for the parent. The ROM has no name for the file; it is named after pokeplatinum's spin_trade_receipt.c, the same
// screen in Gen 4. Names are ours

// The proc's sequences
enum {
    SPIN_TRADE_RECEIPT_PROC_FADE_IN,
    SPIN_TRADE_RECEIPT_PROC_MAIN,
    SPIN_TRADE_RECEIPT_PROC_MAIN_NO_UPDATE,
    SPIN_TRADE_RECEIPT_PROC_FADE_OUT,
    SPIN_TRADE_RECEIPT_PROC_WAIT_START,
};

// The cell actor resources: a palette and the characters of each member's trainer, and the cells
enum {
    SPIN_TRADE_RECEIPT_RESOURCE_PLTT,
    SPIN_TRADE_RECEIPT_RESOURCE_CHAR = SPIN_TRADE_RECEIPT_RESOURCE_PLTT + SPIN_TRADE_MEMBER_MAX,
    SPIN_TRADE_RECEIPT_RESOURCE_CELL = SPIN_TRADE_RECEIPT_RESOURCE_CHAR + SPIN_TRADE_MEMBER_MAX,
    SPIN_TRADE_RECEIPT_RESOURCE_COUNT,
};

// What a member's trainer does next
enum {
    SPIN_TRADE_RECEIPT_ACTOR_NONE,
    SPIN_TRADE_RECEIPT_ACTOR_APPEAR,
    SPIN_TRADE_RECEIPT_ACTOR_SHOWN,
    SPIN_TRADE_RECEIPT_ACTOR_LEAVE,
};

// End marker of the trainer palette animation.
#define SPIN_TRADE_RECEIPT_PALETTE_ANIM_END 0xff

#define SPIN_TRADE_RECEIPT_COLOR_NAME PRINT_COLOR(1, 4, 0)
#define SPIN_TRADE_RECEIPT_COLOR_SELF PRINT_COLOR(2, 3, 0)

// A palette animation of the trainers, which nothing starts
typedef struct {
    BOOL active;
    int index;
    int counter;
    void *file;
    NNSG2dPaletteData *palette;
} SpinTradeReceiptPaletteAnim;

typedef struct {
    u8 wait;
    // The palette's row in the file, 0xff at the end
    u8 palette;
} SpinTradeReceiptPaletteAnimStep;

typedef struct {
    UnionAppMember *member;
    UnionAppMember *prev;
} SpinTradeReceiptMember;

typedef union {
    struct {
        u32 id;
        BOOL present;
    } parts;
    u64 value;
} SpinTradeReceiptId;

// A member's trainer ID, and what it was before the last update
typedef struct {
    SpinTradeReceiptId id;
    SpinTradeReceiptId prev;
} SpinTradeReceiptMemberId;

typedef struct {
    u16 x;
    u16 y;
} SpinTradeReceiptPosition;

struct SpinTradeReceiptWork {
    int procSequence;
    u8 padding4[4];
    BOOL receiptDone;
    SpinTradeProcWork *g2p;
    SpinTradeCommWork *g2c;
    u8 padding14[4];
    SpinTradeReceiptPaletteAnim paletteAnim;
    u8 padding2C[4];
    TCB *vblankTcb;
    ArcTool *trainerArc;
    Font *font;
    WordSet *wordSet;
    MessageData *messageData;
    StringBuf *names[SPIN_TRADE_MEMBER_MAX];
    u8 padding58[4];
    StringBuf *messageBuf;
    StringBuf *titleBuf;
    u8 padding64[4];
    CellActorUnit *actorUnit;
    u32 resources[SPIN_TRADE_RECEIPT_RESOURCE_COUNT];
    u8 padding98[4];
    CellActor *actors[SPIN_TRADE_MEMBER_MAX];
    u8 paddingB0[0x20];
    BmpWindow *nameWindow;
    BmpWindow *messageWindow;
    BmpWindow *subWindow;
    BmpWindow *titleWindow;
    u8 paddingE0[8];
    BmpMenu *yesNumber;
    PrintQueue *printQueue;
    PrintStream *stream;
    TCBExManager *tcbManager;
    BmpWindow *activeWindow; // The title window, stored as the active window
    u8 printPending;         // Whether a print is pending
    u8 paddingFD[0x13];
    void *trainerPaletteFile;
    NNSG2dPaletteData *trainerPalette;
    int seq;
    // The sequence after SPIN_TRADE_RECEIPT_SEQUENCE_MESSAGE_WAIT
    int nextSequence;
    u8 padding120[4];
    int wait;
    u8 padding128[0x10];
    SpinTradeReceiptMember members[SPIN_TRADE_MEMBER_MAX];
    int actorStates[SPIN_TRADE_MEMBER_MAX];
    u8 padding174[0x4690];
    int memberCount;
    BOOL entryClosed;
    u32 syncKey; // Key XORed with the joined bits to form the cancel sync token
    u8 cancelSent;
    u8 padding4811;
    u8 startCount;
    u8 startRequestBlocked; // Set while the start request is blocked
    u32 syncBits;
    int leftTimer;
    int leftCount;
    s16 signalTimer;
    u8 padding4822[2];
    SpinTradeReceiptMemberId ids[SPIN_TRADE_MEMBER_MAX];
};

typedef int (*SpinTradeReceiptSequenceFunction)(SpinTradeReceiptWork *work, int procSequence);

static UnionApp *SpinTradeReceipt_GetUnionApp(SpinTradeReceiptWork *work);
static void SpinTradeReceipt_OnJoin(u8 netId, UnionAppMember *member, void *work);
static void SpinTradeReceipt_OnLeave(u8 netId, UnionAppMember *member, void *work);
static void SpinTradeReceipt_UpdatePaletteAnim(TCB *tcb, SpinTradeReceiptWork *data);
static void SpinTradeReceipt_VBlank(TCB *tcb, void *data);
static void SpinTradeReceipt_UpdatePrint(SpinTradeReceiptWork *work);
static void SpinTradeReceipt_SetVRAMBanks(void);
static void SpinTradeReceipt_InitBG(void);
static void SpinTradeReceipt_InitWork(SpinTradeReceiptWork *work, ArcTool *arc);
static void SpinTradeReceipt_FreeWork(SpinTradeReceiptWork *work);
static void SpinTradeReceipt_ExitBG(void);
static void SpinTradeReceipt_LoadBG(SpinTradeReceiptWork *work, ArcTool *arc);
static void SpinTradeReceipt_InitActorSystem(SpinTradeReceiptWork *work, ArcTool *arc);
static void SpinTradeReceipt_ExitActorSystem(SpinTradeReceiptWork *work);
static void SpinTradeReceipt_CreateActors(SpinTradeReceiptWork *work);
static void SpinTradeReceipt_CreateWindows(SpinTradeReceiptWork *work);
static void SpinTradeReceipt_DrawTitle(BmpWindow *window, StringBuf *title, Font *font);
static void SpinTradeReceipt_FreeWindows(SpinTradeReceiptWork *work);
static int SpinTradeReceiptSequence_Init(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_Main(SpinTradeReceiptWork *work, int procSequence);
static void SpinTradeReceipt_CheckKeys(SpinTradeReceiptWork *work);
static void SpinTradeReceipt_SequenceEnd(SpinTradeReceiptWork *work);
static int SpinTradeReceiptSequence_Joined(SpinTradeReceiptWork *work, int procSequence);
static void SpinTradeReceipt_SetMessageWait(SpinTradeReceiptWork *work, int nextSequence);
static int SpinTradeReceiptSequence_MessageWait(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_ReopenEntry(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_CancelYesNoInit(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_CancelYesNumber(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_CancelSignalWait(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_CancelOk(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_CancelRefused(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_StartYesNoInit(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_StartYesNumber(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_StartSend(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_StartWait(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_EndMessage(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_EndWait(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_ParentCancelYesNoInit(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_ParentCancelYesNumber(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_ParentCancelMessage(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_ParentCancelWait(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_ParentCancelSync(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_ParentCancelSyncWait(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_NoMembersMessageWait(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_NoMembersEnd(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_MemberLeft(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_MemberLeftCheck(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_MemberLeftWait(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceiptSequence_Start(SpinTradeReceiptWork *work, int procSequence);
static int SpinTradeReceipt_CountMembers(SpinTradeReceiptWork *work);
static BOOL SpinTradeReceipt_DrawNames(BmpWindow *window, int unused, u16 color, SpinTradeReceiptWork *work);
static void SpinTradeReceipt_Dummy(SpinTradeReceiptWork *work);
static int SpinTradeReceipt_CountMembers2(SpinTradeReceiptWork *work);
static u32 SpinTradeReceipt_GetJoined(SpinTradeReceiptWork *work);
static BOOL SpinTradeReceipt_UpdateMembers(SpinTradeReceiptWork *work);
static void SpinTradeReceipt_PrintMessage(SpinTradeReceiptWork *work, u32 messageId, int unused);
static BOOL SpinTradeReceipt_IsMessageDone(SpinTradeReceiptWork *work);
static void SpinTradeReceipt_ClearMessage(SpinTradeReceiptWork *work);
static void SpinTradeReceipt_UpdateActors(SpinTradeReceiptWork *work);
static void SpinTradeReceipt_LoadTrainerPalette(SpinTradeReceiptWork *work, ArcTool *arc);
static void SpinTradeReceipt_FreeTrainerPalette(SpinTradeReceiptWork *work);
static void SpinTradeReceipt_SetActorLook(SpinTradeReceiptWork *work, NNSG2dPaletteData *palette, int id, int look,
                                          int gender);
static int SpinTradeReceipt_CheckMembers(SpinTradeReceiptWork *work, int unused);
static u32 SpinTradeReceipt_GetPressedKeys(void);

static const ConfirmDialogSetup sYesNoSetup = { 0, 23, 13, 13, 0xd8 };

static const SpinTradeReceiptSequenceFunction sSequenceFuncs[SPIN_TRADE_RECEIPT_SEQUENCE_COUNT] = {
    SpinTradeReceiptSequence_Init,
    SpinTradeReceiptSequence_Joined,
    SpinTradeReceiptSequence_ReopenEntry,
    SpinTradeReceiptSequence_Main,
    SpinTradeReceiptSequence_CancelYesNoInit,
    SpinTradeReceiptSequence_CancelYesNumber,
    SpinTradeReceiptSequence_CancelSignalWait,
    SpinTradeReceiptSequence_CancelOk,
    SpinTradeReceiptSequence_CancelRefused,
    SpinTradeReceiptSequence_EndMessage,
    SpinTradeReceiptSequence_EndWait,
    SpinTradeReceiptSequence_ParentCancelYesNoInit,
    SpinTradeReceiptSequence_ParentCancelYesNumber,
    SpinTradeReceiptSequence_ParentCancelMessage,
    SpinTradeReceiptSequence_ParentCancelWait,
    SpinTradeReceiptSequence_ParentCancelSync,
    SpinTradeReceiptSequence_ParentCancelSyncWait,
    SpinTradeReceiptSequence_NoMembersMessageWait,
    SpinTradeReceiptSequence_NoMembersEnd,
    SpinTradeReceiptSequence_MemberLeft,
    SpinTradeReceiptSequence_MemberLeftCheck,
    SpinTradeReceiptSequence_MemberLeftWait,
    SpinTradeReceiptSequence_StartYesNoInit,
    SpinTradeReceiptSequence_StartYesNumber,
    SpinTradeReceiptSequence_StartSend,
    SpinTradeReceiptSequence_StartWait,
    SpinTradeReceiptSequence_MessageWait,
    SpinTradeReceiptSequence_Start,
};

enum {
    STEP_LOAD,
    STEP_RESET,
};

BOOL SpinTradeReceipt_Init(GameProc *proc, u32 *state, void *param, void *data) {
    SpinTradeProcWork *g2p = param;
    SpinTradeReceiptWork *work;
    ArcTool *arc;

    switch (*state) {
    case STEP_LOAD:
        GFL_BGSystemDisableAllA();
        GFL_BGSystemDisableAllB();
        GX_SetVisiblePlane(0);
        GXS_SetVisiblePlane(0);
        GFL_HeapCreateChild(HEAPID_USER, HEAPID_SPIN_TRADE, 0x80000);
        arc = GFL_ArcSystemCreateFileHandle(ARCID_SPIN_TRADE_OBJ, HEAPID_SPIN_TRADE);
        work = GFL_ProcInitSubsystem(proc, sizeof(SpinTradeReceiptWork), HEAPID_SPIN_TRADE);
        MI_CpuFill8(work, 0, sizeof(SpinTradeReceiptWork));
        g2p->g2r = work;
        work->g2p = g2p;
        work->g2c = g2p->g2c;
        GFL_BGSystemCreate(HEAPID_SPIN_TRADE);
        work->wordSet = GFL_WordSetSystemCreateDefault(HEAPID_SPIN_TRADE);
        work->messageData =
            GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_SPIN_TRADE_RECEIPT, HEAPID_SPIN_TRADE);
        work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_SPIN_TRADE);
        SpinTradeReceipt_SetVRAMBanks();
        SpinTradeReceipt_InitBG();
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 16, 1, HEAPID_SPIN_TRADE);
        SpinTradeReceipt_LoadBG(work, arc);
        work->vblankTcb = GFL_VBlankTCBAdd(SpinTradeReceipt_VBlank, work, 1);
        work->tcbManager = GFL_TCBExManagerCreate(HEAPID_SPIN_TRADE, HEAPID_SPIN_TRADE, 32, 32);
        work->printQueue = PrintQueue_CreateDefault(HEAPID_SPIN_TRADE);
        SpinTradeReceipt_InitWork(work, arc);
        SpinTradeReceipt_InitActorSystem(work, arc);
        SpinTradeReceipt_CreateActors(work);
        SpinTradeReceipt_CreateWindows(work);
        SpinTradeComm_AddCommands(g2p->g2c);
        GFL_NetSetIconScreen(TRUE, HEAPID_SPIN_TRADE);
        GFL_ArcToolFree(arc);
        (*state)++;
        break;
    case STEP_RESET:
        *state = STEP_LOAD;
        return TRUE;
    }
    return FALSE;
}

static UnionApp *SpinTradeReceipt_GetUnionApp(SpinTradeReceiptWork *work) {
    return work->g2p->param->app;
}

static void SpinTradeReceipt_OnJoin(u8 netId, UnionAppMember *member, void *data) {
    SpinTradeReceiptWork *work = data;

    if (NetSystem_GetNetId() == 0) {
        u8 id = netId;

        SpinTradeComm_Send(work->g2c, SPIN_TRADE_NET_COMMAND_JOIN, &id, sizeof(id));
    }
}

static void SpinTradeReceipt_OnLeave(u8 netId, UnionAppMember *member, void *data) {
}

BOOL SpinTradeReceipt_Main(GameProc *proc, u32 *state, void *param, void *data) {
    SpinTradeReceiptWork *work = data;

    if (NetSystem_GetNetId() == 0 && work->g2c->leavingBits != 0) {
        work->g2c->leavingBits &= UnionApp_GetJoined(SpinTradeReceipt_GetUnionApp(work));
    }
    switch (work->procSequence) {
    case SPIN_TRADE_RECEIPT_PROC_FADE_IN:
        if (GFL_WipeIsFinished()) {
            work->procSequence = SPIN_TRADE_RECEIPT_PROC_MAIN;
            UnionApp_OpenEntry(SpinTradeReceipt_GetUnionApp(work));
            UnionApp_SetCallbacks(SpinTradeReceipt_GetUnionApp(work), SpinTradeReceipt_OnJoin, SpinTradeReceipt_OnLeave,
                                  work);
        }
        break;
    case SPIN_TRADE_RECEIPT_PROC_MAIN:
        if (sSequenceFuncs[work->seq] != NULL) {
            work->procSequence = sSequenceFuncs[work->seq](work, work->procSequence);
        }
        if (!work->g2c->started) {
            SpinTradeReceipt_DrawNames(work->nameWindow, 0, SPIN_TRADE_RECEIPT_COLOR_NAME, work);
        }
        SpinTradeReceipt_UpdateActors(work);
        if (NetSystem_GetNetId() == 0) {
            int next = SpinTradeReceipt_CheckMembers(work, 1);

            if (work->procSequence == SPIN_TRADE_RECEIPT_PROC_MAIN) {
                work->procSequence = next;
            }
        }
        break;
    case SPIN_TRADE_RECEIPT_PROC_MAIN_NO_UPDATE:
        if (sSequenceFuncs[work->seq] != NULL) {
            work->procSequence = sSequenceFuncs[work->seq](work, work->procSequence);
        }
        break;
    case SPIN_TRADE_RECEIPT_PROC_FADE_OUT:
        if (GFL_WipeIsFinished()) {
            if (work->receiptDone) {
                return TRUE;
            }
            NetCommand_RemoveTable(SPIN_TRADE_NET_COMMAND_BASE);
            UnionApp_RequestStart(SpinTradeReceipt_GetUnionApp(work));
            work->procSequence = SPIN_TRADE_RECEIPT_PROC_WAIT_START;
        }
        break;
    case SPIN_TRADE_RECEIPT_PROC_WAIT_START:
        if (UnionApp_IsStarted(SpinTradeReceipt_GetUnionApp(work))) {
            return TRUE;
        }
        break;
    }
    if (GFL_WipeIsFinished() && GFL_NetErrorCheck()) {
        return TRUE;
    }
    CellActorSystem_Draw();
    SpinTradeReceipt_UpdatePrint(work);
    return FALSE;
}

BOOL SpinTradeReceipt_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    SpinTradeReceiptWork *work = data;

    GFL_TCBExManagerFreeTasks(work->tcbManager);
    GFL_TCBExManagerFree(work->tcbManager);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    SpinTradeReceipt_ExitActorSystem(work);
    SpinTradeReceipt_FreeWindows(work);
    SpinTradeReceipt_ExitBG();
    GFL_MessageDataFree(work->messageData);
    GFL_WordSetSystemFree(work->wordSet);
    GFL_FontFree(work->font);
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GFL_TCBRemove(work->vblankTcb);
    work->g2p->receiptDone = work->receiptDone;
    work->g2p->memberCount = SpinTradeReceipt_CountMembers2(work);
    work->g2p->memberBits = SpinTradeReceipt_GetJoined(work);
    SpinTradeReceipt_FreeWork(work);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_SPIN_TRADE);
    return TRUE;
}

// clang-format off
static const SpinTradeReceiptPaletteAnimStep sPaletteAnimSteps[] = {
    { 8, 2 },
    { 8, 3 },
    { 8, 4 },
    { 24, 0 },
    { 0, SPIN_TRADE_RECEIPT_PALETTE_ANIM_END },
};

// clang-format on

static void SpinTradeReceipt_UpdatePaletteAnim(TCB *tcb, SpinTradeReceiptWork *work) {
    SpinTradeReceiptPaletteAnim *anim = &work->paletteAnim;

    if (anim->active) {
        if (anim->counter > sPaletteAnimSteps[anim->index].wait) {
            anim->counter = 0;
            anim->index++;
            if (sPaletteAnimSteps[anim->index].palette == SPIN_TRADE_RECEIPT_PALETTE_ANIM_END) {
                anim->index = 0;
            }
            GX_LoadOBJPltt((u8 *)anim->palette->pRawData + sPaletteAnimSteps[anim->index].palette * 0x20, 0, 0x20);
        } else {
            work->paletteAnim.counter++;
        }
    }
}

static void SpinTradeReceipt_VBlank(TCB *tcb, void *data) {
    SpinTradeReceipt_UpdatePaletteAnim(tcb, data);
    CellActorSystem_VBlank();
    GFL_BGSystemUpdate();
}

static void SpinTradeReceipt_UpdatePrint(SpinTradeReceiptWork *work) {
    if (work->printQueue != NULL) {
        PrintQueue_Main(work->printQueue);
    }
    GFL_TCBExManagerUpdate(work->tcbManager);
}

static const BGSystemVRAMConfig sVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static void SpinTradeReceipt_SetVRAMBanks(void) {
    GFL_BGSystemSetVRAMBanks(&sVRAMConfig);
}

static void SpinTradeReceipt_InitBG(void) {
    {
        BGSystemLCDConfig config = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

        GFL_BGSystemSetLCDConfig(&config);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x10000),
            0x4000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(4);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf800),
            GX_BG_CHARBASE(0x00000),
            0x4000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(5);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xd800),
            GX_BG_CHARBASE(0x08000),
            0x4000,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
        GFL_BGSystemClearCharCore(4, 0x20, 0, HEAPID_SPIN_TRADE);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf800),
            GX_BG_CHARBASE(0x00000),
            0x4000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(0);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x08000),
            0x4000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
        GFL_BGSystemClearCharCore(0, 0x20, 0, HEAPID_SPIN_TRADE);
    }
}

static void SpinTradeReceipt_InitWork(SpinTradeReceiptWork *work, ArcTool *arc) {
    int i;

    for (i = 0; i < SPIN_TRADE_MEMBER_MAX; i++) {
        work->names[i] = GFL_StringBufCreate(8, HEAPID_SPIN_TRADE);
        work->members[i].member = NULL;
        work->members[i].prev = NULL;
        work->actorStates[i] = SPIN_TRADE_RECEIPT_ACTOR_NONE;
    }
    work->messageBuf = GFL_StringBufCreate(180, HEAPID_SPIN_TRADE);
    work->titleBuf = GFL_StringBufCreate(40, HEAPID_SPIN_TRADE);
    work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_INIT;
    GFL_MessageDataLoadStringBuffer(work->messageData, SpinTradeReceipt_Text_SeekingSpinTrade, work->titleBuf);
    SpinTradeReceipt_LoadTrainerPalette(work, arc);
    work->paletteAnim.active = FALSE;
    work->paletteAnim.counter = 0;
    work->paletteAnim.index = 0;
    work->paletteAnim.file = GFL_G2DIOReadNCLRArc(arc, 2, &work->paletteAnim.palette, HEAPID_SPIN_TRADE);
    work->memberCount = 0;
    work->yesNumber = NULL;
    work->g2c->joinCount = 2;
}

static void SpinTradeReceipt_FreeWork(SpinTradeReceiptWork *work) {
    int i;

    SpinTradeReceipt_FreeTrainerPalette(work);
    GFL_HeapFree(work->paletteAnim.file);
    for (i = 0; i < SPIN_TRADE_MEMBER_MAX; i++) {
        GFL_StringBufFree(work->names[i]);
    }
    GFL_StringBufFree(work->titleBuf);
    GFL_StringBufFree(work->messageBuf);
}

static void SpinTradeReceipt_ExitBG(void) {
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemFree();
}

static void SpinTradeReceipt_LoadBG(SpinTradeReceiptWork *work, ArcTool *arc) {
    int gender = getTrainerGender(GetGameDataPlayerInfo(work->g2p->param->gameData));

    GFL_G2DIOLoadArcNCLRDefault(arc, 1, PALTYPE_MAIN_BG, 0, 0x200, HEAPID_SPIN_TRADE);
    GFL_BGSystemLoadArcNCGRStatic(arc, 7, 1, 0, 0x2000, FALSE, HEAPID_SPIN_TRADE);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 13, 1, 0, 0x600, FALSE, HEAPID_SPIN_TRADE);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 13 * 0x20, 0x20, HEAPID_SPIN_TRADE);
    GFL_BGSystemLoadNCLRDefault(ARCID_C_GEAR, gender % 2, PALTYPE_SUB_BG, 0, 0x160, HEAPID_SPIN_TRADE);
    GFL_BGSystemLoadNCGRStatic(ARCID_C_GEAR, 2, 6, 0, 0, FALSE, HEAPID_SPIN_TRADE);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_C_GEAR, 3, 6, 0, 0, FALSE, HEAPID_SPIN_TRADE);
    LoadSystemMessageBox(0, 1, 10, 0, HEAPID_SPIN_TRADE);
    LoadSystemMessageBox(0, 31, 11, 0, HEAPID_SPIN_TRADE);
    GFL_BGSystemSetBGEnabled(0, TRUE);
    GFL_BGSystemSetBGEnabled(1, TRUE);
    GFL_BGSystemSetBGEnabled(6, TRUE);
}

// The files of the trainers' cell actor by the player's gender: characters, palette, cells, and animations
static const u32 sActorFiles[4][2] = {
    { 20, 23 },
    { 4, 6 },
    { 18, 21 },
    { 19, 22 },
};

static void SpinTradeReceipt_InitActorSystem(SpinTradeReceiptWork *work, ArcTool *unused) {
    int gender = getTrainerGender(GetGameDataPlayerInfo(work->g2p->param->gameData));
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_2DCHAR, HEAPID_SPIN_TRADE);
    int i;

    CellActorSystem_Create(&gCellActorSystemSetupSplitScreens, &sVRAMConfig, HEAPID_SPIN_TRADE);
    work->actorUnit = CellActorUnit_Create(30, 1, HEAPID_SPIN_TRADE);
    for (i = 0; i < SPIN_TRADE_MEMBER_MAX; i++) {
        work->resources[SPIN_TRADE_RECEIPT_RESOURCE_CHAR + i] =
            CellActorSystem_LoadChars(arc, sActorFiles[0][gender], FALSE, 0, HEAPID_SPIN_TRADE);
        work->resources[SPIN_TRADE_RECEIPT_RESOURCE_PLTT + i] =
            CellActorSystem_LoadPlttRange(arc, sActorFiles[1][gender], 0, i * 0x20, 0, 1, HEAPID_SPIN_TRADE);
    }
    work->resources[SPIN_TRADE_RECEIPT_RESOURCE_CELL] =
        CellActorSystem_LoadCellAnims(arc, sActorFiles[2][gender], sActorFiles[3][gender], HEAPID_SPIN_TRADE);
    GFL_ArcToolFree(arc);
    work->trainerArc = GFL_ArcSystemCreateFileHandle(ARCID_WIFI_UNIONCHAR, HEAPID_SPIN_TRADE);
}

static void SpinTradeReceipt_ExitActorSystem(SpinTradeReceiptWork *work) {
    int i;

    GFL_ArcToolFree(work->trainerArc);
    for (i = 0; i < SPIN_TRADE_MEMBER_MAX; i++) {
        // BUG: the palettes are freed as characters and the characters as palettes. Each kind's handles count
        // from 0, so the five of one kind are the five of the other
#ifdef BUGFIX
        CellActorSystem_FreeChars(work->resources[SPIN_TRADE_RECEIPT_RESOURCE_CHAR + i]);
        CellActorSystem_FreePltt(work->resources[SPIN_TRADE_RECEIPT_RESOURCE_PLTT + i]);
#else
        CellActorSystem_FreeChars(work->resources[SPIN_TRADE_RECEIPT_RESOURCE_PLTT + i]);
        CellActorSystem_FreePltt(work->resources[SPIN_TRADE_RECEIPT_RESOURCE_CHAR + i]);
#endif
    }
    CellActorSystem_FreeCellAnims(work->resources[SPIN_TRADE_RECEIPT_RESOURCE_CELL]);
    CellActorUnit_Delete(work->actorUnit);
    CellActorSystem_Delete();
}

// Where the trainers stand: the middle, then each member's place
// clang-format off
static const SpinTradeReceiptPosition sActorPositions[1 + SPIN_TRADE_MEMBER_MAX] = {
    { 204, 84 },
    { 204, 53 },
    { 233, 72 },
    { 223, 103 },
    { 184, 103 },
    { 174, 72 },
};

// clang-format on

static void SpinTradeReceipt_CreateActors(SpinTradeReceiptWork *work) {
    CellActorSetup setup;
    int i;

    setup.bgPriority = 1;
    setup.priority = 0;
    setup.sequence = 0;
    for (i = 0; i < SPIN_TRADE_MEMBER_MAX; i++) {
        setup.x = sActorPositions[i + 1].x;
        setup.y = sActorPositions[i + 1].y;
        work->actors[i] =
            CellActor_Create(work->actorUnit, work->resources[SPIN_TRADE_RECEIPT_RESOURCE_CHAR + i],
                             work->resources[SPIN_TRADE_RECEIPT_RESOURCE_PLTT + i],
                             work->resources[SPIN_TRADE_RECEIPT_RESOURCE_CELL], &setup, 0, HEAPID_SPIN_TRADE);
        CellActor_SetAutoAnim(work->actors[i], TRUE);
        CellActor_SetSequence(work->actors[i], 0);
        CellActor_SetVisible(work->actors[i], FALSE);
    }
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, FALSE);
}

static void SpinTradeReceipt_CreateWindows(SpinTradeReceiptWork *work) {
    BmpWindow_InitAllocator(HEAPID_SPIN_TRADE);
    work->subWindow = BmpWindow_CreateDynamic(5, 26, 20, 6, 2, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->subWindow), 0);
    work->messageWindow = BmpWindow_CreateDynamic(0, 2, 19, 27, 4, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 15);
    work->titleWindow = BmpWindow_CreateDynamic(0, 3, 1, 26, 2, 15, TRUE);
    SpinTradeReceipt_DrawTitle(work->titleWindow, work->titleBuf, work->font);
    work->nameWindow = BmpWindow_CreateDynamic(0, 2, 6, 16, 11, 15, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->nameWindow), 0);
    SpinTradeReceipt_DrawNames(work->nameWindow, 0, SPIN_TRADE_RECEIPT_COLOR_NAME, work);
    work->activeWindow = work->titleWindow;
    work->printPending = 0;
}

static void SpinTradeReceipt_DrawTitle(BmpWindow *window, StringBuf *title, Font *font) {
    int width = GFL_FontGetBlockWidth(title, font, 0);

    GFL_BitmapFill(BmpWindow_GetBitmap(window), 0);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(window), (26 * 8 - width) / 2, 1, title, font,
                                   SPIN_TRADE_RECEIPT_COLOR_NAME);
    BmpWindow_TransferNow(window);
}

static void SpinTradeReceipt_FreeWindows(SpinTradeReceiptWork *work) {
    if (work->yesNumber != NULL) {
        ConfirmDialog_Free(work->yesNumber);
    }
    BmpWindow_Free(work->nameWindow);
    BmpWindow_Free(work->titleWindow);
    BmpWindow_Free(work->subWindow);
    BmpWindow_Free(work->messageWindow);
    BmpWindow_FreeAllocator();
}

static int SpinTradeReceiptSequence_Init(SpinTradeReceiptWork *work, int procSequence) {
    if (NetSystem_GetNetId() == 0) {
        GflNet_SetAutoExit(FALSE);
        if (UnionApp_CountJoined(SpinTradeReceipt_GetUnionApp(work)) >= 2) {
            SpinTradeReceipt_PrintMessage(work, SpinTradeReceipt_Text_WhenGroupReadyButton, 0);
        }
    } else {
        GflNet_SetAutoExit(TRUE);
        SpinTradeReceipt_PrintMessage(work, SpinTradeReceipt_Text_PleaseWaitBButton, 0);
    }
    SpinTradeReceipt_SetMessageWait(work, SPIN_TRADE_RECEIPT_SEQUENCE_MAIN);
    return procSequence;
}

static int SpinTradeReceiptSequence_Main(SpinTradeReceiptWork *work, int procSequence) {
    SpinTradeReceipt_CheckKeys(work);
    if (NetSystem_GetNetId() == 0) {
        if (SpinTradeReceipt_CountMembers(work) != 1) {
            SpinTradeReceipt_Dummy(work);
        }
    } else {
        SpinTradeReceipt_Dummy(work);
    }
    return procSequence;
}

static void SpinTradeReceipt_CheckKeys(SpinTradeReceiptWork *work) {
    SpinTradeCommWork *g2c;

    if (SpinTradeReceipt_GetPressedKeys() & PAD_BUTTON_A) {
        if (NetSystem_GetNetId() == 0) {
            g2c = work->g2c;
            if (g2c->joinCount == SpinTradeReceipt_CountMembers2(work) && g2c->leavingBits == 0) {
                if (UnionApp_CloseEntry(SpinTradeReceipt_GetUnionApp(work))) {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                    SpinTradeReceipt_PrintMessage(work, SpinTradeReceipt_Text_GroupOk, 0);
                    SpinTradeReceipt_SetMessageWait(work, SPIN_TRADE_RECEIPT_SEQUENCE_START_YESNO_INIT);
                }
            } else {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
        }
    } else if (SpinTradeReceipt_GetPressedKeys() & PAD_BUTTON_B) {
        if (NetSystem_GetNetId() != 0) {
            if (work->g2c->unk28 == 0) {
                SpinTradeReceipt_PrintMessage(work, SpinTradeReceipt_Text_CancelSpinTrade, 0);
                SpinTradeReceipt_SetMessageWait(work, SPIN_TRADE_RECEIPT_SEQUENCE_CANCEL_YESNO_INIT);
            } else {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
        } else {
            g2c = work->g2c;
            if (g2c->joinCount == UnionApp_CountJoined(SpinTradeReceipt_GetUnionApp(work)) && g2c->leavingBits == 0) {
                if (UnionApp_CloseEntry(SpinTradeReceipt_GetUnionApp(work))) {
                    SpinTradeReceipt_PrintMessage(work, SpinTradeReceipt_Text_CancelSpinTrade, 0);
                    SpinTradeReceipt_SetMessageWait(work, SPIN_TRADE_RECEIPT_SEQUENCE_CANCEL_YESNO_INIT);
                    GFL_SoundSEPlay(SEQ_SE_CANCEL1);
                }
            } else {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
        }
    } else {
        if (!work->entryClosed && NetSystem_GetNetId() == 0 &&
            work->g2c->joinCount == UnionApp_CountJoined(SpinTradeReceipt_GetUnionApp(work))) {
            UnionApp_OpenEntry(SpinTradeReceipt_GetUnionApp(work));
        }
    }
}

// Runs at the end of each sequence
static void SpinTradeReceipt_SequenceEnd(SpinTradeReceiptWork *work) {
}

static int SpinTradeReceiptSequence_Joined(SpinTradeReceiptWork *work, int procSequence) {
    work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_REOPEN_ENTRY;
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static void SpinTradeReceipt_SetMessageWait(SpinTradeReceiptWork *work, int nextSequence) {
    work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_MESSAGE_WAIT;
    work->nextSequence = nextSequence;
}

static int SpinTradeReceiptSequence_MessageWait(SpinTradeReceiptWork *work, int procSequence) {
    if (SpinTradeReceipt_IsMessageDone(work)) {
        work->seq = work->nextSequence;
    }
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_ReopenEntry(SpinTradeReceiptWork *work, int procSequence) {
    if (NetSystem_GetNetId() == 0) {
        UnionApp_OpenEntry(SpinTradeReceipt_GetUnionApp(work));
    }
    work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_MAIN;
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_CancelYesNoInit(SpinTradeReceiptWork *work, int procSequence) {
    work->yesNumber = ShopUI_CreateConfirmDialog(&sYesNoSetup, 31, 11, 0, HEAPID_SPIN_TRADE);
    work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_CANCEL_YESNO;
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_CancelYesNumber(SpinTradeReceiptWork *work, int procSequence) {
    u32 result;

    if (NetSystem_GetNetId() != 0) {
        if (work->g2c->unk28 != 0) {
            if (SpinTradeReceipt_GetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_KEY_UP | PAD_KEY_DOWN)) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            SpinTradeReceipt_SequenceEnd(work);
            return procSequence;
        }
    } else {
        if (work->g2c->leavingBits != 0) {
            if (SpinTradeReceipt_GetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_KEY_UP | PAD_KEY_DOWN)) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            SpinTradeReceipt_SequenceEnd(work);
            return procSequence;
        }
    }
    if (SpinTradeReceipt_CountMembers2(work) != UnionApp_CountJoined(SpinTradeReceipt_GetUnionApp(work))) {
        SpinTradeReceipt_SequenceEnd(work);
        return procSequence;
    }
    result = ConfirmDialog_Update(work->yesNumber);
    if (result != BMP_MENU_NULL) {
        if (result == BMP_MENU_CANCEL) {
            if (NetSystem_GetNetId() == 0) {
                UnionApp_OpenEntry(SpinTradeReceipt_GetUnionApp(work));
            }
            work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_INIT;
        } else {
            if (NetSystem_GetNetId() == 0) {
                SpinTradeReceipt_SetMessageWait(work, SPIN_TRADE_RECEIPT_SEQUENCE_PARENT_CANCEL_YESNO_INIT);
                SpinTradeReceipt_PrintMessage(work, SpinTradeReceipt_Text_IfLeaderDropsOut, 0);
            } else {
                SpinTradeCommSignal signal;

                MI_CpuFill8(&signal, 0, sizeof(signal));
                signal.type = SPIN_TRADE_SIGNAL_LEAVE_REQUEST;
                signal.netId = NetSystem_GetNetId();
                if (SpinTradeComm_Send(work->g2c, SPIN_TRADE_NET_COMMAND_SIGNAL, &signal, sizeof(signal))) {
                    work->cancelSent = TRUE;
                    work->signalTimer = 0;
                    work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_CANCEL_SIGNAL_WAIT;
                } else {
                    work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_INIT;
                }
            }
        }
        work->yesNumber = NULL;
    }
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_CancelSignalWait(SpinTradeReceiptWork *work, int procSequence) {
    work->signalTimer = 0;
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_CancelOk(SpinTradeReceiptWork *work, int procSequence) {
    if (work->g2c->signalCount != UnionApp_CountJoined(SpinTradeReceipt_GetUnionApp(work)) ||
        work->g2c->signalCount != SpinTradeReceipt_CountMembers2(work)) {
        work->signalTimer = 0;
        work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_CANCEL_REFUSED;
        SpinTradeReceipt_SequenceEnd(work);
        return procSequence;
    }
    work->signalTimer++;
    if (work->signalTimer > 30) {
        SpinTradeCommSignal signal;

        MI_CpuFill8(&signal, 0, sizeof(signal));
        signal.type = SPIN_TRADE_SIGNAL_LEAVE;
        signal.netId = NetSystem_GetNetId();
        SpinTradeComm_Send(work->g2c, SPIN_TRADE_NET_COMMAND_SIGNAL, &signal, sizeof(signal));
        work->signalTimer = 0;
        work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_END_MESSAGE;
    }
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_CancelRefused(SpinTradeReceiptWork *work, int procSequence) {
    work->cancelSent = FALSE;
    SpinTradeReceipt_SetMessageWait(work, SPIN_TRADE_RECEIPT_SEQUENCE_INIT);
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_StartYesNoInit(SpinTradeReceiptWork *work, int procSequence) {
    work->yesNumber = ShopUI_CreateConfirmDialog(&sYesNoSetup, 31, 11, 0, HEAPID_SPIN_TRADE);
    work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_START_YESNO;
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_StartYesNumber(SpinTradeReceiptWork *work, int procSequence) {
    SpinTradeCommWork *g2c = work->g2c;
    u32 result;

    if (g2c->joinCount != SpinTradeReceipt_CountMembers2(work) || g2c->leavingBits != 0) {
        if (SpinTradeReceipt_GetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_KEY_UP | PAD_KEY_DOWN)) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
        SpinTradeReceipt_SequenceEnd(work);
        return procSequence;
    }
    result = ConfirmDialog_Update(work->yesNumber);
    if (result != BMP_MENU_NULL) {
        if (result == BMP_MENU_CANCEL) {
            UnionApp_OpenEntry(SpinTradeReceipt_GetUnionApp(work));
            work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_INIT;
        } else if (NetSystem_GetNetId() == 0) {
            work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_START_SEND;
            work->startCount = SpinTradeReceipt_CountMembers2(work);
        }
        work->yesNumber = NULL;
    }
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_StartSend(SpinTradeReceiptWork *work, int procSequence) {
    if (work->startRequestBlocked == 0) {
        if (SpinTradeComm_Send(work->g2c, SPIN_TRADE_NET_COMMAND_START, NULL, 0) == TRUE) {
            work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_START;
            GFL_NetSetDisconnectError(TRUE);
        }
    }
    return procSequence;
}

static int SpinTradeReceiptSequence_StartWait(SpinTradeReceiptWork *work, int procSequence) {
    if (NetSystem_GetNetId() == 0) {
        UnionApp_CountJoined(SpinTradeReceipt_GetUnionApp(work));
    }
    if (work->g2c->startCount == UnionApp_CountJoined(SpinTradeReceipt_GetUnionApp(work))) {
        work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_START;
    }
    return procSequence;
}

static int SpinTradeReceiptSequence_EndMessage(SpinTradeReceiptWork *work, int procSequence) {
    SpinTradeReceipt_PrintMessage(work, SpinTradeReceipt_Text_SpinTradeWillCanceled, 0);
    SpinTradeReceipt_SetMessageWait(work, SPIN_TRADE_RECEIPT_SEQUENCE_END_WAIT);
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_EndWait(SpinTradeReceiptWork *work, int procSequence) {
    work->wait++;
    if (work->wait > 60) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 16, 1, HEAPID_SPIN_TRADE);
        procSequence = SPIN_TRADE_RECEIPT_PROC_FADE_OUT;
    }
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_ParentCancelYesNoInit(SpinTradeReceiptWork *work, int procSequence) {
    work->yesNumber = ShopUI_CreateConfirmDialog(&sYesNoSetup, 31, 11, 0, HEAPID_SPIN_TRADE);
    work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_PARENT_CANCEL_YESNO;
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_ParentCancelYesNumber(SpinTradeReceiptWork *work, int procSequence) {
    SpinTradeCommWork *g2c = work->g2c;
    u32 result;

    if (g2c->joinCount != SpinTradeReceipt_CountMembers2(work) || g2c->leavingBits != 0) {
        if (SpinTradeReceipt_GetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_KEY_UP | PAD_KEY_DOWN)) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
        SpinTradeReceipt_SequenceEnd(work);
        return procSequence;
    }
    result = ConfirmDialog_Update(work->yesNumber);
    if (result != BMP_MENU_NULL) {
        if (result == BMP_MENU_CANCEL) {
            work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_INIT;
            UnionApp_OpenEntry(SpinTradeReceipt_GetUnionApp(work));
        } else {
            work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_PARENT_CANCEL_MESSAGE;
            SpinTradeComm_Send(work->g2c, SPIN_TRADE_NET_COMMAND_CANCEL, NULL, 0);
            copyVarForText(work->wordSet, 0, &UnionApp_GetMember(SpinTradeReceipt_GetUnionApp(work), 0)->info);
        }
        work->yesNumber = NULL;
    }
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_ParentCancelMessage(SpinTradeReceiptWork *work, int procSequence) {
    if (NetSystem_GetNetId() == 0) {
        SpinTradeReceipt_PrintMessage(work, SpinTradeReceipt_Text_SpinTradeWillCanceled, 0);
    } else {
        copyVarForText(work->wordSet, 0, &UnionApp_GetMember(SpinTradeReceipt_GetUnionApp(work), 0)->info);
        SpinTradeReceipt_PrintMessage(work, SpinTradeReceipt_Text_LeaderDroppedOutGroup, 0);
    }
    SpinTradeReceipt_SetMessageWait(work, SPIN_TRADE_RECEIPT_SEQUENCE_PARENT_CANCEL_WAIT);
    work->wait = 0;
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_ParentCancelWait(SpinTradeReceiptWork *work, int procSequence) {
    work->wait++;
    if (work->wait > 45) {
        work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_PARENT_CANCEL_SYNC;
    }
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_ParentCancelSync(SpinTradeReceiptWork *work, int procSequence) {
    NetHandle_GetOwn();
    work->syncBits = work->syncKey ^ SpinTradeReceipt_GetJoined(work);
    NetHandle_SendTimingPairToMachines(NetHandle_GetOwn(), 0xcf, 40, (u16)work->syncBits);
    work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_PARENT_CANCEL_SYNC_WAIT;
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_ParentCancelSyncWait(SpinTradeReceiptWork *work, int procSequence) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0xcf, 40) ||
        work->syncBits != (SpinTradeReceipt_GetJoined(work) ^ work->syncKey)) {
        GflNet_SetAutoExit(FALSE);
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 16, 1, HEAPID_SPIN_TRADE);
        procSequence = SPIN_TRADE_RECEIPT_PROC_FADE_OUT;
    }
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_NoMembersMessageWait(SpinTradeReceiptWork *work, int procSequence) {
    if (SpinTradeReceipt_IsMessageDone(work)) {
        SpinTradeReceipt_PrintMessage(work, SpinTradeReceipt_Text_ThereNoMembersSpin, 0);
        work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_NO_MEMBERS_END;
    }
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_NoMembersEnd(SpinTradeReceiptWork *work, int procSequence) {
    if (SpinTradeReceipt_IsMessageDone(work)) {
        work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_END_WAIT;
    }
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_MemberLeft(SpinTradeReceiptWork *work, int procSequence) {
    SpinTradeReceipt_PrintMessage(work, SpinTradeReceipt_Text_HasLeft, 1);
    work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_MEMBER_LEFT_CHECK;
    NetSystem_GetNetId();
    work->leftCount = UnionApp_CountJoined(SpinTradeReceipt_GetUnionApp(work));
    work->leftTimer = 300;
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_MemberLeftCheck(SpinTradeReceiptWork *work, int procSequence) {
    if (work->leftCount != 0 && work->leftCount != UnionApp_CountJoined(SpinTradeReceipt_GetUnionApp(work))) {
        work->leftCount = 0;
    }
    work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_MEMBER_LEFT_WAIT;
    work->wait = 0;
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_MemberLeftWait(SpinTradeReceiptWork *work, int procSequence) {
    if (work->leftCount != 0 && work->leftCount != UnionApp_CountJoined(SpinTradeReceipt_GetUnionApp(work))) {
        work->leftCount = 0;
    }
    work->leftTimer--;
    if (work->leftTimer < 0) {
        work->leftCount = 0;
    }
    work->wait++;
    if (work->wait > 60 && work->leftCount == 0) {
        work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_INIT;
        NetSystem_GetNetId();
    }
    SpinTradeReceipt_SequenceEnd(work);
    return procSequence;
}

static int SpinTradeReceiptSequence_Start(SpinTradeReceiptWork *work, int procSequence) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 16, 1, HEAPID_SPIN_TRADE);
    work->receiptDone = TRUE;
    SpinTradeReceipt_SequenceEnd(work);
    return SPIN_TRADE_RECEIPT_PROC_FADE_OUT;
}

void SpinTradeReceipt_SetSequence(SpinTradeReceiptWork *work, int seq, u8 netId) {
    switch (seq) {
    case SPIN_TRADE_RECEIPT_SEQUENCE_REOPEN_ENTRY:
        SpinTradeReceipt_ClearMessage(work);
        break;
    case SPIN_TRADE_RECEIPT_SEQUENCE_PARENT_CANCEL_MESSAGE:
        if (work->yesNumber != NULL) {
            ConfirmDialog_Free(work->yesNumber);
            work->yesNumber = NULL;
        }
        break;
    case SPIN_TRADE_RECEIPT_SEQUENCE_START_WAIT:
        SpinTradeReceipt_PrintMessage(work, SpinTradeReceipt_Text_Empty_2, 0);
        if (work->yesNumber != NULL) {
            ConfirmDialog_Free(work->yesNumber);
            work->yesNumber = NULL;
        }
        break;
    case SPIN_TRADE_RECEIPT_SEQUENCE_MEMBER_LEFT:
        if (work->cancelSent == TRUE) {
            return;
        }
        copyVarForText(work->wordSet, 0, &UnionApp_GetMember(SpinTradeReceipt_GetUnionApp(work), netId)->info);
        if (netId == NetSystem_GetNetId()) {
            return;
        }
        if (work->yesNumber != NULL) {
            ConfirmDialog_Free(work->yesNumber);
            work->yesNumber = NULL;
        }
        if (NetSystem_GetNetId() == 0) {
            work->g2c->leavingBits &= 0xffff ^ netId;
        }
        break;
    case SPIN_TRADE_RECEIPT_SEQUENCE_START:
        if (!SpinTradeReceipt_IsMessageDone(work)) {
            PrintStream_Pause(work->stream);
        }
        if (work->yesNumber != NULL) {
            ConfirmDialog_Free(work->yesNumber);
            work->yesNumber = NULL;
        }
        break;
    case SPIN_TRADE_RECEIPT_SEQUENCE_CANCEL_OK:
    case SPIN_TRADE_RECEIPT_SEQUENCE_CANCEL_REFUSED:
        break;
    default:
        return;
    }
    work->seq = seq;
}

void SpinTradeReceipt_SetSequenceOnJoin(SpinTradeReceiptWork *work, int seq, u8 netId) {
    if (work->seq == SPIN_TRADE_RECEIPT_SEQUENCE_MAIN) {
        switch (seq) {
        case SPIN_TRADE_RECEIPT_SEQUENCE_JOINED: {
            UnionAppMember *member = UnionApp_GetMember(SpinTradeReceipt_GetUnionApp(work), netId);

            if (member != NULL) {
                copyVarForText(work->wordSet, 0, &member->info);
            }
            work->seq = seq;
            work->g2c->joinCount = UnionApp_CountJoined(SpinTradeReceipt_GetUnionApp(work));
            work->g2c->leavingBits = 0;
            break;
        }
        case SPIN_TRADE_RECEIPT_SEQUENCE_MEMBER_LEFT:
            copyVarForText(work->wordSet, 0, &UnionApp_GetMember(SpinTradeReceipt_GetUnionApp(work), netId)->info);
            if (netId == NetSystem_GetNetId()) {
                return;
            }
            if (NetSystem_GetNetId() == 0) {
                work->g2c->leavingBits &= 0xffff ^ netId;
            }
            work->seq = seq;
            break;
        }
    } else if (seq == SPIN_TRADE_RECEIPT_SEQUENCE_JOINED) {
        work->g2c->leavingBits = 0;
        work->g2c->joinCount = UnionApp_CountJoined(SpinTradeReceipt_GetUnionApp(work));
    }
}

static int SpinTradeReceipt_CountMembers(SpinTradeReceiptWork *work) {
    int i;
    int count = 0;

    for (i = 0; i < SPIN_TRADE_MEMBER_MAX; i++) {
        if (UnionApp_GetMember(SpinTradeReceipt_GetUnionApp(work), i) != NULL) {
            count++;
        }
    }
    return count;
}

// Draws the members' names and IDs again if the members changed, and returns whether they did
static BOOL SpinTradeReceipt_DrawNames(BmpWindow *window, int unused, u16 color, SpinTradeReceiptWork *work) {
    int self = NetSystem_GetNetId();
    int i;

    if (!SpinTradeReceipt_UpdateMembers(work)) {
        return FALSE;
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 0);
    for (i = 0; i < SPIN_TRADE_MEMBER_MAX; i++) {
        if (work->members[i].member != NULL) {
            u16 id = getTrainerID(&work->members[i].member->info);
            StringBuf *idBuf = GFL_StringBufCreate(16, HEAPID_SPIN_TRADE);
            StringBuf *format;
            u16 nameColor;

            textCopy(work->members[i].member->info.name, work->names[i]);
            WordSetNumber(work->wordSet, 0, id, 5, 2, TRUE);
            format = GFL_MessageDataLoadStringBufferNew(work->messageData, SpinTradeReceipt_Text_Id);
            GFL_WordSetFormatStringBuffer(work->wordSet, idBuf, format);
            if (self == i) {
                nameColor = SPIN_TRADE_RECEIPT_COLOR_SELF;
            } else {
                nameColor = color;
            }
            GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(window), 5, i * 18 + 1, work->names[i], work->font,
                                           nameColor);
            GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(window), 70, i * 18 + 1, idBuf, work->font, nameColor);
            GFL_StringBufFree(idBuf);
            GFL_StringBufFree(format);
        }
    }
    BmpWindow_TransferNow(window);
    return TRUE;
}

static void SpinTradeReceipt_Dummy(SpinTradeReceiptWork *work) {
}

static int SpinTradeReceipt_CountMembers2(SpinTradeReceiptWork *work) {
    int i;
    int count = 0;

    for (i = 0; i < SPIN_TRADE_MEMBER_MAX; i++) {
        if (UnionApp_GetMember(SpinTradeReceipt_GetUnionApp(work), i) != NULL) {
            count++;
        }
    }
    return count;
}

static u32 SpinTradeReceipt_GetJoined(SpinTradeReceiptWork *work) {
    return UnionApp_GetJoined(SpinTradeReceipt_GetUnionApp(work));
}

// Reads the members, sets what the trainer of each one that changed does, and returns whether any changed
static BOOL SpinTradeReceipt_UpdateMembers(SpinTradeReceiptWork *work) {
    BOOL changed = FALSE;
    int i;

    for (i = 0; i < SPIN_TRADE_MEMBER_MAX; i++) {
        work->members[i].prev = work->members[i].member;
        work->members[i].member = UnionApp_GetMember(SpinTradeReceipt_GetUnionApp(work), i);
        work->ids[i].prev.parts = work->ids[i].id.parts;
        if (work->members[i].member != NULL) {
            work->ids[i].id.parts.id = getIDAsUInt(&work->members[i].member->info);
            work->ids[i].id.parts.present = TRUE;
        } else {
            work->ids[i].id.value = 0;
        }
    }
    for (i = 0; i < SPIN_TRADE_MEMBER_MAX; i++) {
        if (work->members[i].prev != work->members[i].member) {
            changed = TRUE;
            if (work->members[i].member == NULL) {
                work->actorStates[i] = SPIN_TRADE_RECEIPT_ACTOR_LEAVE;
            } else {
                work->actorStates[i] = SPIN_TRADE_RECEIPT_ACTOR_APPEAR;
            }
        } else if (work->ids[i].id.value != work->ids[i].prev.value) {
            changed = TRUE;
            if (!work->ids[i].id.parts.present) {
                work->actorStates[i] = SPIN_TRADE_RECEIPT_ACTOR_LEAVE;
            } else {
                work->actorStates[i] = SPIN_TRADE_RECEIPT_ACTOR_APPEAR;
            }
        }
    }
    return changed;
}

static void SpinTradeReceipt_PrintMessage(SpinTradeReceiptWork *work, u32 messageId, int unused) {
    StringBuf *format = GFL_StringBufCreate(180, HEAPID_SPIN_TRADE);

    GFL_MessageDataLoadStringBuffer(work->messageData, messageId, format);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->messageBuf, format);
    GFL_StringBufFree(format);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 15);
    BmpWindow_DrawFrame(work->messageWindow, FALSE, 1, 10);
    if (work->stream != NULL) {
        PrintStream_Delete(work->stream);
    }
    work->stream = PrintStream_Create(work->messageWindow, 0, 0, work->messageBuf, work->font, 0, work->tcbManager, 0,
                                      HEAPID_SPIN_TRADE, 15);
    BmpWindow_TransferNow(work->messageWindow);
}

static BOOL SpinTradeReceipt_IsMessageDone(SpinTradeReceiptWork *work) {
    u32 state;

    if (work->stream == NULL) {
        return TRUE;
    }
    state = PrintStream_GetState(work->stream);
    if (state == PRINT_STREAM_RUNNING) {
        if (GCTX_HIDGetHeldKeys() & PAD_BUTTON_A) {
            PrintStream_SkipWait(work->stream, 0);
        }
    } else if (state == PRINT_STREAM_PAUSED) {
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            PrintStream_Continue(work->stream);
        }
    } else if (state == PRINT_STREAM_DONE) {
        PrintStream_Delete(work->stream);
        work->stream = NULL;
        return TRUE;
    }
    return FALSE;
}

static void SpinTradeReceipt_ClearMessage(SpinTradeReceiptWork *work) {
    BmpWindow_ClearFrame(work->messageWindow, FALSE);
}

static void SpinTradeReceipt_UpdateActors(SpinTradeReceiptWork *work) {
    int i;
    BOOL appeared = FALSE;

    for (i = 0; i < SPIN_TRADE_MEMBER_MAX; i++) {
        switch (work->actorStates[i]) {
        case SPIN_TRADE_RECEIPT_ACTOR_APPEAR: {
            int gender = getTrainerGender(&work->members[i].member->info);
            int look = PlayerInfo_GetUnionView(&work->members[i].member->info);

            if (i == NetSystem_GetNetId()) {
                CellActor_SetSequence(work->actors[i], 4);
            } else {
                SpinTradeReceipt_SetActorLook(work, work->trainerPalette, i, look, gender);
                CellActor_SetSequence(work->actors[i], 4);
            }
            CellActor_SetVisible(work->actors[i], TRUE);
            work->actorStates[i] = SPIN_TRADE_RECEIPT_ACTOR_SHOWN;
            appeared = TRUE;
            break;
        }
        case SPIN_TRADE_RECEIPT_ACTOR_LEAVE:
            if (i == NetSystem_GetNetId()) {
                getTrainerGender(&work->members[i].member->info);
                CellActor_SetSequence(work->actors[i], 5);
            } else {
                CellActor_SetSequence(work->actors[i], 5);
            }
            work->actorStates[i] = SPIN_TRADE_RECEIPT_ACTOR_NONE;
            break;
        case SPIN_TRADE_RECEIPT_ACTOR_NONE:
        case SPIN_TRADE_RECEIPT_ACTOR_SHOWN:
            break;
        }
    }
    if (appeared) {
        GFL_SoundSEPlay(SEQ_SE_FLD_05);
    }
}

static void SpinTradeReceipt_LoadTrainerPalette(SpinTradeReceiptWork *work, ArcTool *arc) {
    work->trainerPaletteFile = GFL_G2DIOReadNCLR(ARCID_WIFI_UNIONCHAR, 0, &work->trainerPalette, HEAPID_SPIN_TRADE);
}

static void SpinTradeReceipt_FreeTrainerPalette(SpinTradeReceiptWork *work) {
    GFL_HeapFree(work->trainerPaletteFile);
}

// The row of the trainer palette file for each appearance (PlayerInfo_GetUnionView)
static const u8 sLookPalettes[16] = { 2, 3, 6, 5, 4, 5, 2, 0, 1, 3, 6, 5, 4, 7, 7, 0 };

// Gives a member's actor the palette and characters of the member's appearance
static void SpinTradeReceipt_SetActorLook(SpinTradeReceiptWork *work, NNSG2dPaletteData *palette, int id, int look,
                                          int gender) {
    NNSG2dCharacterData *character;
    void *file;

    GX_LoadOBJPltt((u8 *)palette->pRawData + sLookPalettes[look] * 0x20, id * 0x20, 0x20);
    file = GFL_G2DIOReadOBJNCGR(ARCID_WIFI_UNIONCHAR, look + 1, FALSE, &character, HEAPID_SPIN_TRADE);
    CellActorSystem_ReplaceCharData(work->resources[SPIN_TRADE_RECEIPT_RESOURCE_CHAR + id], character);
    GFL_HeapFree(file);
}

static inline int SpinTradeReceipt_GetMemberCount(const SpinTradeReceiptWork *work) {
    return work->memberCount;
}

// The parent's check of the members each frame, which returns the proc's next sequence
static int SpinTradeReceipt_CheckMembers(SpinTradeReceiptWork *work, int unused) {
    int count = SpinTradeReceipt_CountMembers2(work);

    if (count > work->g2c->joinCount) {
        if (UnionApp_CloseEntry(SpinTradeReceipt_GetUnionApp(work))) {
            work->entryClosed = TRUE;
        }
    } else {
        work->entryClosed = FALSE;
    }
    if (count == work->memberCount) {
        return SPIN_TRADE_RECEIPT_PROC_MAIN;
    }
    switch (count) {
    case 1:
        if (UnionApp_CountJoined(SpinTradeReceipt_GetUnionApp(work)) > 1 ||
            UnionApp_GetJoined(SpinTradeReceipt_GetUnionApp(work)) > 1) {
            return SPIN_TRADE_RECEIPT_PROC_MAIN;
        }
        work->seq = SPIN_TRADE_RECEIPT_SEQUENCE_NO_MEMBERS_MESSAGE_WAIT;
        if (work->yesNumber != NULL) {
            ConfirmDialog_Free(work->yesNumber);
            work->yesNumber = NULL;
        }
        return SPIN_TRADE_RECEIPT_PROC_MAIN_NO_UPDATE;
    case 2:
    case 3:
    case 4:
        if (count < SpinTradeReceipt_GetMemberCount(work)) {
            work->g2c->joinCount = UnionApp_CountJoined(SpinTradeReceipt_GetUnionApp(work));
        }
        break;
    case 0:
    case 5:
        break;
    }
    work->memberCount = SpinTradeReceipt_CountMembers2(work);
    return SPIN_TRADE_RECEIPT_PROC_MAIN;
}

static u32 SpinTradeReceipt_GetPressedKeys(void) {
    return GCTX_HIDGetPressedKeys();
}
