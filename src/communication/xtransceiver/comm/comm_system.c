// The ROM names this file comm_tvt_sys.c.
#include "communication/xtransceiver/comm/comm_system.h"
#include "types.h"
#include "communication/xtransceiver/comm/comm.h"
#include "communication/xtransceiver/comm/comm_call.h"
#include "communication/xtransceiver/comm/comm_camera.h"
#include "communication/xtransceiver/comm/comm_draw.h"
#include "communication/xtransceiver/comm/comm_game.h"
#include "communication/xtransceiver/comm/comm_talk.h"
#include "communication/xtransceiver/xtransceiver_camera_system.h"
#include "communication/xtransceiver/xtransceiver_comm_xtransceiver.h"
#include "communication/xtransceiver/xtransceiver_draw_system.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_lower_data.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "system/game/game_data.h"
#include "system/game/game_dsi.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_field_sound.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_wipe.h"
#include "text/system/video_chat.h"

// The Xtransceiver's system: the proc, the screens and resources the modes share, and the switch between the modes.
// The names of the members are printed over their video on the top screen, and a cursor points at the talker

#define COMM_XTRANSCEIVER_MEMBERS 4
// The frames of the palette animation of the top screen's frame
#define COMM_XTRANSCEIVER_PALETTE_FRAMES 10
#define COMM_XTRANSCEIVER_OBJ_RESOURCES 11

struct CommXtransceiverWork {
    HeapID heapId;
    TCB *vblankTask;
    u32 mode;
    u32 nextMode;
    // Whether the next mode fades in both screens or only the sub screen
    BOOL fadeInBoth;
    BOOL errorShown;
    u8 memberCount;
    u8 selfIndex;
    BOOL zoomed;
    // Set when the call ends, by leaving or being left; the own picture is no longer copied or sent
    BOOL ending;
    BOOL viewSwapped;
    // Nothing sets it, only clears it
    BOOL inputLocked;
    // The parent asked everyone to leave, with XTRANSCEIVER_COMM_PACKET_EXIT
    BOOL endRequested;
    BOOL canExchangePhotos;
    // Held while the own picture is copied into the screen or read to be sent
    BOOL pictureLocked;
    u16 paletteAngle;
    u16 paletteFrame;
    u16 palettes[COMM_XTRANSCEIVER_PALETTE_FRAMES][16];
    ArcTool *arc;
    // Palettes, then characters, then cells and animations
    u32 objResources[COMM_XTRANSCEIVER_OBJ_RESOURCES];
    CellActorUnit *cellActorUnit;
    CellActor *talkerCursor;
    // A bit for each member whose name is printed, and for each window that is to be copied
    u8 namesPrinted;
    u8 namesPending;
    BmpWindow *nameWindows[COMM_XTRANSCEIVER_MEMBERS];
    Font *font;
    MessageData *messageData;
    PrintQueue *printQueue;
    AppTaskMenuResource *taskMenuResource;
    TCBExManager *tcbEx;
    WaitIcon *waitIcon;
    XtransceiverCommCamera *camera;
    XtransceiverCommComm *comm;
    XtransceiverCommTalk *talk;
    XtransceiverCommDraw *draw;
    XtransceiverCommCall *call;
    XtransceiverCommGame *game;
    // The game frees the rest of the system while it runs
    BOOL inGame;
    DrawSystem *drawSystem;
    CommXtransceiverParam *param;
};

static void CommXtransceiver_Init(CommXtransceiverWork *sys);
static void CommXtransceiver_Resume(CommXtransceiverWork *sys);
static void CommXtransceiver_Free(CommXtransceiverWork *sys);
static void CommXtransceiver_Suspend(CommXtransceiverWork *sys);
static void CommXtransceiver_FreeSuspended(CommXtransceiverWork *sys);
static BOOL CommXtransceiver_Main(CommXtransceiverWork *sys);
static void CommXtransceiver_VBlank(TCB *tcb, void *data);
static void CommXtransceiver_InitGraphics(CommXtransceiverWork *sys);
static void CommXtransceiver_FreeGraphics(CommXtransceiverWork *sys);
static void CommXtransceiver_CreateBG(const BGSetup *setup, u8 bg, u8 mode);
static void CommXtransceiver_LoadResources(CommXtransceiverWork *sys);
static void CommXtransceiver_FreeResources(CommXtransceiverWork *sys);
static void CommXtransceiver_InitMessages(CommXtransceiverWork *sys);
static void CommXtransceiver_FreeMessages(CommXtransceiverWork *sys);
static void CommXtransceiver_ChangeMode(CommXtransceiverWork *sys);
static void CommXtransceiver_UpdateNames(CommXtransceiverWork *sys);
static void CommXtransceiver_PrintName(CommXtransceiverWork *sys, const XtransceiverCommCommMemberInfo *info,
                                       BmpWindow *window);
static BOOL CommXtransceiver_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL CommXtransceiver_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL CommXtransceiver_ProcExit(GameProc *proc, u32 *state, void *param, void *work);

// Where the talker's cursor goes, by name window
static const u8 sTalkerCursorX[COMM_XTRANSCEIVER_MEMBERS] = { 88, 88, 184, 184 };
static const u8 sTalkerCursorY[COMM_XTRANSCEIVER_MEMBERS] = { 72, 200, 72, 200 };

// Declared in an order that gives the original layout of the data (tools/decomp/rodata_order.py)
static const BGSystemVRAMConfig sCommXtransceiverVRAMConfig = {
    GX_VRAM_BG_256_AB, GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_16_F,  GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static const BGSystemLCDConfig sCommXtransceiverLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_5, GX_BGMODE_0,
                                                              GX_BG0_AS_2D };

// The video's bitmaps (BG 2 and BG 3) are made in CommXtransceiver_InitGraphics
static const BGSetup sCommXtransceiverBG4Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x5000),
    GX_BG_CHARBASE(0x18000),
    0x8000,
    GX_BG_EXTPLTT_23,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup sCommXtransceiverBG5Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x6000),
    GX_BG_CHARBASE(0x00000),
    0x5000,
    GX_BG_EXTPLTT_23,
    1,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup sCommXtransceiverBG6Setup = {
    0,
    0,
    0x1000,
    0,
    BGRES_256x512,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x6800),
    GX_BG_CHARBASE(0x10000),
    0x8000,
    GX_BG_EXTPLTT_23,
    2,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup sCommXtransceiverBG7Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x7800),
    GX_BG_CHARBASE(0x08000),
    0x8000,
    GX_BG_EXTPLTT_23,
    3,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup sCommXtransceiverBG0Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x7000),
    GX_BG_CHARBASE(0x00000),
    0x7000,
    GX_BG_EXTPLTT_23,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup sCommXtransceiverBG1Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x7800),
    GX_BG_CHARBASE(0x08000),
    0x8000,
    GX_BG_EXTPLTT_23,
    3,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static inline void CommXtransceiver_CreateNameWindows(CommXtransceiverWork *sys) {
    u8 i;

    sys->nameWindows[0] = BmpWindow_CreateDynamic(0, 2, 10, 12, 2, 10, TRUE);
    sys->nameWindows[1] = BmpWindow_CreateDynamic(0, 18, 10, 12, 2, 10, TRUE);
    sys->nameWindows[2] = BmpWindow_CreateDynamic(0, 2, 22, 12, 2, 10, TRUE);
    sys->nameWindows[3] = BmpWindow_CreateDynamic(0, 18, 22, 12, 2, 10, TRUE);
    for (i = 0; i < COMM_XTRANSCEIVER_MEMBERS; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(sys->nameWindows[i]), 0);
    }
    sys->namesPrinted = 0;
    sys->namesPending = 0;
}

static void CommXtransceiver_Init(CommXtransceiverWork *sys) {
    DrawSystemParam drawParam;

    sys->memberCount = 1;
    sys->selfIndex = 0;
    sys->zoomed = FALSE;
    CommXtransceiver_InitGraphics(sys);
    CommXtransceiver_LoadResources(sys);
    CommXtransceiver_InitMessages(sys);
    sys->taskMenuResource = AppTaskMenuResource_Create(4, 7, sys->font, sys->printQueue, sys->heapId);
    sys->camera = XtransceiverCommCamera_Create(sys, sys->heapId);
    sys->comm = XtransceiverCommComm_Create(sys, sys->heapId);
    sys->talk = XtransceiverCommTalk_Create(sys, sys->heapId);
    sys->draw = XtransceiverCommDraw_Create(sys, sys->heapId);
    sys->call = XtransceiverCommCall_Create(sys, sys->heapId);
    sys->game = XtransceiverCommGame_Create(sys, sys->heapId);
    drawParam.heapId = sys->heapId;
    drawParam.kind = 2;
    drawParam.numberCommands = 100;
    drawParam.clipLeft = 0;
    drawParam.clipRight = 256;
    drawParam.clipTop = 0;
    drawParam.clipBottom = 192;
    sys->drawSystem = DrawSystem_Create(&drawParam);
    sys->vblankTask = GFL_VBlankTCBAdd(CommXtransceiver_VBlank, sys, 8);
    sys->mode = COMM_XTRANSCEIVER_MODE_NONE;
    sys->paletteAngle = 0;
    sys->paletteFrame = 0;
    sys->fadeInBoth = TRUE;
    sys->ending = FALSE;
    sys->viewSwapped = FALSE;
    sys->inputLocked = FALSE;
    sys->endRequested = FALSE;
    sys->canExchangePhotos = FALSE;
    sys->pictureLocked = FALSE;
    sys->inGame = FALSE;
    if (canPlayerExchangePhotos() == TRUE) {
        sys->canExchangePhotos = TRUE;
    }
    GFL_NetSetIconScreen(FALSE, sys->heapId);

    switch (sys->param->startMode) {
    case COMM_XTRANSCEIVER_START_WAIT:
        XtransceiverCommComm_SetNextConnectType(sys, sys->comm, XTRANSCEIVER_COMM_CONNECT_SCAN);
        sys->nextMode = COMM_XTRANSCEIVER_MODE_TALK;
        break;
    case COMM_XTRANSCEIVER_START_CALL:
        XtransceiverCommComm_SetNextConnectType(sys, sys->comm, XTRANSCEIVER_COMM_CONNECT_PARENT);
        sys->nextMode = COMM_XTRANSCEIVER_MODE_CALL;
        break;
    case COMM_XTRANSCEIVER_START_ANSWER:
        XtransceiverCommComm_SetNextConnectType(sys, sys->comm, XTRANSCEIVER_COMM_CONNECT_MAC);
        XtransceiverCommComm_SetParentMac(sys, sys->comm, sys->param->parentMac);
        sys->nextMode = COMM_XTRANSCEIVER_MODE_CALL;
        FieldSound_StopRingtone(GameData_GetFieldSoundSystem(sys->param->gameData));
        break;
    case COMM_XTRANSCEIVER_START_EXISTING:
        XtransceiverCommComm_SetNextConnectType(sys, sys->comm, XTRANSCEIVER_COMM_CONNECT_EXISTING);
        sys->nextMode = COMM_XTRANSCEIVER_MODE_CALL;
        break;
    }

    CommXtransceiver_CreateNameWindows(sys);
    GFL_SoundBGMPlay(SEQ_BGM_SILENCE_FIELD, 0xffff);
}

// Makes again what CommXtransceiver_Suspend freed for the game
static void CommXtransceiver_Resume(CommXtransceiverWork *sys) {
    HeapID heapId = CommXtransceiver_GetHeapId(sys);

    sys->zoomed = FALSE;
    CommXtransceiver_InitGraphics(sys);
    CommXtransceiver_LoadResources(sys);
    sys->waitIcon = NULL;
    sys->vblankTask = GFL_VBlankTCBAdd(CommXtransceiver_VBlank, sys, 8);
    sys->paletteAngle = 0;
    sys->paletteFrame = 0;
    sys->fadeInBoth = TRUE;
    sys->ending = FALSE;
    sys->viewSwapped = FALSE;
    sys->inputLocked = FALSE;
    sys->endRequested = FALSE;
    sys->pictureLocked = FALSE;
    CommXtransceiver_CreateNameWindows(sys);
    GFL_BGSystemLoadNCLRDefault(23, 5, 0, 0x140, 0x20, sys->heapId);
    GFL_BGSystemLoadNCLRDefault(23, 5, 4, 0x140, 0x20, sys->heapId);
    GFL_TextRndResetColorIndexLUT();
    LoadSystemMessageBox(4, 0x140, 9, 0, sys->heapId);
    LoadSystemMessageBox(0, 0x200, 9, 0, sys->heapId);
    sys->taskMenuResource = AppTaskMenuResource_Create(4, 7, sys->font, sys->printQueue, sys->heapId);
    XtransceiverCommCamera_Restart(sys, sys->camera);
    NetLdata_Init(heapId, FALSE);
    XtransceiverCommComm_ResetSession(sys, sys->comm);
    GFL_NetSetIconScreen(FALSE, sys->heapId);
    GFL_SoundBGMPlay(SEQ_BGM_SILENCE_FIELD, 0xffff);
}

static void CommXtransceiver_Free(CommXtransceiverWork *sys) {
    u8 i;

    for (i = 0; i < COMM_XTRANSCEIVER_MEMBERS; i++) {
        BmpWindow_Free(sys->nameWindows[i]);
    }
    GFL_TCBRemove(sys->vblankTask);
    DrawSystem_Delete(sys->drawSystem);
    XtransceiverCommCall_Delete(sys, sys->call);
    XtransceiverCommDraw_Delete(sys, sys->draw);
    XtransceiverCommTalk_Delete(sys, sys->talk);
    XtransceiverCommGame_Delete(sys, sys->game);
    NetLdata_Exit();
    XtransceiverCommComm_Delete(sys, sys->comm);
    XtransceiverCommCamera_Delete(sys, sys->camera);
    AppTaskMenuResource_Free(sys->taskMenuResource);
    CommXtransceiver_FreeMessages(sys);
    CommXtransceiver_FreeResources(sys);
    CommXtransceiver_FreeGraphics(sys);
}

// Frees the screens and resources for the game, which has its own
static void CommXtransceiver_Suspend(CommXtransceiverWork *sys) {
    u8 i;

    for (i = 0; i < COMM_XTRANSCEIVER_MEMBERS; i++) {
        BmpWindow_Free(sys->nameWindows[i]);
    }
    GFL_TCBRemove(sys->vblankTask);
    if (sys->waitIcon != NULL) {
        WaitIcon_Free(sys->waitIcon);
        sys->waitIcon = NULL;
    }
    AppTaskMenuResource_Free(sys->taskMenuResource);
    CommXtransceiver_FreeResources(sys);
    CommXtransceiver_FreeGraphics(sys);
    XtransceiverCommComm_ScanNone(sys, sys->comm);
    XtransceiverCommCamera_StopCamera(sys, sys->camera);
}

// CommXtransceiver_Free for an exit during the game
static void CommXtransceiver_FreeSuspended(CommXtransceiverWork *sys) {
    DrawSystem_Delete(sys->drawSystem);
    XtransceiverCommCall_Delete(sys, sys->call);
    XtransceiverCommDraw_Delete(sys, sys->draw);
    XtransceiverCommTalk_Delete(sys, sys->talk);
    XtransceiverCommGame_Delete(sys, sys->game);
    XtransceiverCommComm_Delete(sys, sys->comm);
    XtransceiverCommCamera_Delete(sys, sys->camera);
    CommXtransceiver_FreeMessages(sys);
}

static BOOL CommXtransceiver_Main(CommXtransceiverWork *sys) {
    XtransceiverCommComm_Update(sys, sys->comm);
    switch (sys->mode) {
    case COMM_XTRANSCEIVER_MODE_NONE:
        break;
    case COMM_XTRANSCEIVER_MODE_TALK:
        sys->nextMode = XtransceiverCommTalk_Main(sys, sys->talk);
        break;
    case COMM_XTRANSCEIVER_MODE_CALL:
        sys->nextMode = XtransceiverCommCall_Main(sys, sys->call);
        break;
    case COMM_XTRANSCEIVER_MODE_DRAW:
        sys->nextMode = XtransceiverCommDraw_Main(sys, sys->draw);
        break;
    case COMM_XTRANSCEIVER_MODE_GAME:
        sys->nextMode = XtransceiverCommGame_Main(sys, sys->game);
        break;
    case COMM_XTRANSCEIVER_MODE_EXIT:
        if (XtransceiverCommComm_IsDone(sys, sys->comm) == TRUE &&
            XtransceiverCommCamera_IsSoundDone(sys, sys->camera) == TRUE) {
            return TRUE;
        }
        return FALSE;
    case COMM_XTRANSCEIVER_MODE_EXIT_ERROR:
        if (XtransceiverCommComm_IsDone(sys, sys->comm) == TRUE &&
            XtransceiverCommCamera_IsSoundDone(sys, sys->camera) == TRUE && GFL_WipeIsFinished() == TRUE) {
            return TRUE;
        }
        break;
    }

    if (sys->errorShown == TRUE && GFL_WipeIsFinished() == TRUE) {
        sys->nextMode = COMM_XTRANSCEIVER_MODE_EXIT_ERROR;
    }
    if (sys->mode != sys->nextMode) {
        CommXtransceiver_ChangeMode(sys);
    }
    if (sys->mode == COMM_XTRANSCEIVER_MODE_GAME || sys->inGame == TRUE) {
        if ((sys->mode == COMM_XTRANSCEIVER_MODE_EXIT || sys->mode == COMM_XTRANSCEIVER_MODE_EXIT_ERROR) &&
            CommXtransceiver_IsCameraEnabled() == TRUE) {
            CameraSystem_UpdateSound(XtransceiverCommCamera_GetCameraSystem(sys, CommXtransceiver_GetCamera(sys)));
        }
        return FALSE;
    }

    XtransceiverCommCamera_Update(sys, sys->camera);
    DrawSystem_Update(sys->drawSystem);
    CellActorSystem_Draw();
    PrintQueue_Main(sys->printQueue);
    CommXtransceiver_UpdateNames(sys);
    {
        u8 frame;

        sys->paletteAngle += 0x200;
        frame = FX_FX32_TO_F32((FX_SinIdx(sys->paletteAngle) + FX32_ONE) / 2 * COMM_XTRANSCEIVER_PALETTE_FRAMES);
        if (frame >= COMM_XTRANSCEIVER_PALETTE_FRAMES) {
            frame = COMM_XTRANSCEIVER_PALETTE_FRAMES - 1;
        }
        if (frame != sys->paletteFrame) {
            sys->paletteFrame = frame;
            NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, 0x40, sys->palettes[frame],
                                               sizeof(sys->palettes[0]));
        }
    }
    GFL_TCBExManagerUpdate(sys->tcbEx);
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_X, GFL_RandomLCAlt(256));
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_Y, GFL_RandomLCAlt(256));
    return FALSE;
}

static void CommXtransceiver_VBlank(TCB *tcb, void *data) {
    CommXtransceiverWork *sys = data;

    if (sys->mode != COMM_XTRANSCEIVER_MODE_GAME) {
        XtransceiverCommCamera_Draw(sys, sys->camera);
        CellActorSystem_VBlank();
        DrawSystem_Draw(sys->drawSystem);
        XtransceiverCommTalk_Draw(sys, sys->talk);
    }
}

static void CommXtransceiver_InitGraphics(CommXtransceiverWork *sys) {
    CellActorSystemSetup cellActorSetup;

    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    Wipe_SetScreenCovered(0, 0);
    Wipe_SetScreenCovered(1, 0);
    Wipe_HideWindows(0);
    Wipe_HideWindows(1);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GFL_BGSystemSetVRAMBanks(&sCommXtransceiverVRAMConfig);
    GFL_BGSystemCreate(sys->heapId);
    BmpWindow_InitAllocator(sys->heapId);
    GFL_BGSystemSetLCDConfig(&sCommXtransceiverLCDConfig);
    CommXtransceiver_CreateBG(&sCommXtransceiverBG0Setup, 0, BGMODE_TEXT);
    CommXtransceiver_CreateBG(&sCommXtransceiverBG1Setup, 1, BGMODE_TEXT);
    CommXtransceiver_CreateBG(&sCommXtransceiverBG4Setup, 4, BGMODE_TEXT);
    CommXtransceiver_CreateBG(&sCommXtransceiverBG5Setup, 5, BGMODE_TEXT);
    CommXtransceiver_CreateBG(&sCommXtransceiverBG6Setup, 6, BGMODE_TEXT);
    CommXtransceiver_CreateBG(&sCommXtransceiverBG7Setup, 7, BGMODE_TEXT);
    G2_SetBG2ControlDCBmp(GX_BG_SCRSIZE_DCBMP_256x256, GX_BG_AREAOVER_XLU, GX_BG_BMPSCRBASE_0x10000);
    G2_SetBG3ControlDCBmp(GX_BG_SCRSIZE_DCBMP_256x256, GX_BG_AREAOVER_XLU, GX_BG_BMPSCRBASE_0x28000);
    MI_CpuFill8(G2_GetBG2ScrPtr(), 0, 256 * 192 * 2);
    MI_CpuFill8(G2_GetBG3ScrPtr(), 0, 256 * 192 * 2);
    G2_SetBG2Priority(1);
    G2_SetBG3Priority(2);
    GFL_BGSystemSetBGEnabled(2, TRUE);
    GFL_BGSystemSetBGEnabled(3, TRUE);
    cellActorSetup = gCellActorSystemSetupSplitScreens;
    CellActorSystem_Create(&cellActorSetup, &sCommXtransceiverVRAMConfig, sys->heapId);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    sys->cellActorUnit = CellActorUnit_Create(64, 0, sys->heapId);
    CellActorUnit_UseSystemRenderer(sys->cellActorUnit);
    // The video's windows: window 0 covers the screen, window 1 its right half
    GX_SetVisibleWnd(GX_WNDMASK_W0 | GX_WNDMASK_W1);
    G2_SetWnd0InsidePlane(0x1f, TRUE);
    G2_SetWnd1InsidePlane(0x1f, TRUE);
    G2_SetWndOutsidePlane(0x13, TRUE);
    G2_SetWnd0Position(0, 0, 255, 192);
    G2_SetWnd1Position(128, 0, 0, 192);
}

static void CommXtransceiver_FreeGraphics(CommXtransceiverWork *sys) {
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    CellActorUnit_Delete(sys->cellActorUnit);
    CellActorSystem_Delete();
    GFL_BGSystemReleaseBG(7);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
}

static void CommXtransceiver_CreateBG(const BGSetup *setup, u8 bg, u8 mode) {
    GFL_BGSystemCreateBG(bg, setup, mode);
    GFL_BGSystemSetBGEnabled(bg, TRUE);
    GFL_BGSystemClearBG(bg);
    GFL_BGSystemLoadScript(bg);
}

static void CommXtransceiver_LoadResources(CommXtransceiverWork *sys) {
    PlayerInfo *player = GetGameDataPlayerInfo(sys->param->gameData);
    ArcTool *arc;
    CellActorSetup setup;
    NNSG2dPaletteData *palette;
    void *file;

    sys->arc = GFL_ArcSystemCreateFileHandle(ARCID_TVT, sys->heapId);
    if (getTrainerGender(player) == GENDER_MALE) {
        GFL_G2DIOLoadArcNCLRDefault(sys->arc, 7, 4, 0, 0xc0, sys->heapId);
    } else {
        GFL_G2DIOLoadArcNCLRDefault(sys->arc, 6, 4, 0, 0xc0, sys->heapId);
    }
    GFL_BGSystemLoadArcNCGRStatic(sys->arc, 12, 7, 0, 0, FALSE, sys->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(sys->arc, 14, 7, 0, 0, FALSE, sys->heapId);
    GFL_BGSystemLoadScript(7);
    GFL_G2DIOLoadArcNCLRDefault(sys->arc, 0, 0, 0x20, 0x20, sys->heapId);
    GFL_BGSystemLoadArcNCGRStatic(sys->arc, 8, 1, 0, 0, FALSE, sys->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(sys->arc, 13, 1, 0, 0, FALSE, sys->heapId);
    GFL_BGSystemLoadScript(1);
    sys->objResources[0] = CellActorSystem_LoadPlttEx(sys->arc, 3, 0, 0, sys->heapId);
    sys->objResources[4] = CellActorSystem_LoadChars(sys->arc, 27, FALSE, 0, sys->heapId);
    sys->objResources[8] = CellActorSystem_LoadCellAnims(sys->arc, 21, 24, sys->heapId);
    sys->objResources[1] = CellActorSystem_LoadPlttEx(sys->arc, 3, 1, 0, sys->heapId);
    sys->objResources[5] = CellActorSystem_LoadChars(sys->arc, 26, FALSE, 1, sys->heapId);
    sys->objResources[9] = CellActorSystem_LoadCellAnims(sys->arc, 20, 23, sys->heapId);

    arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), sys->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, AppMenuCommon_GetBarBgPaletteFile(), 0, 0, 0x20, sys->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, AppMenuCommon_GetBarBgCharFile(), 0, 0, 0, FALSE, sys->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, AppMenuCommon_GetBarBgPaletteFile(), 4, 0xc0, 0x20, sys->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, AppMenuCommon_GetBarBgCharFile(), 5, 0, 0, FALSE, sys->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, AppMenuCommon_GetBarScreenFile(), 5, 0, 0, FALSE, sys->heapId);
    GFL_BGSystemSetScriptPaletteNumber(5, 0, 21, 32, 3, 6);
    GFL_BGSystemLoadScript(5);
    sys->objResources[3] =
        CellActorSystem_LoadPlttRange(arc, AppMenuCommon_GetTouchBarPaletteFile(), 0, 0xe0, 0, 3, sys->heapId);
    sys->objResources[7] = CellActorSystem_LoadChars(arc, AppMenuCommon_GetTouchBarCharFile(), FALSE, 0, sys->heapId);
    sys->objResources[2] =
        CellActorSystem_LoadPlttRange(arc, AppMenuCommon_GetTouchBarPaletteFile(), 1, 0xe0, 0, 3, sys->heapId);
    sys->objResources[6] = CellActorSystem_LoadChars(arc, AppMenuCommon_GetTouchBarCharFile(), FALSE, 1, sys->heapId);
    sys->objResources[10] = CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetTouchBarCellFile(2),
                                                          AppMenuCommon_GetTouchBarAnimFile(2), sys->heapId);
    GFL_ArcToolFree(arc);

    setup.x = 0;
    setup.y = 0;
    setup.sequence = 0;
    setup.priority = 0;
    setup.bgPriority = 0;
    sys->talkerCursor = CellActor_Create(
        CommXtransceiver_GetCellActorUnit(sys), CommXtransceiver_GetObjResource(sys, 4),
        CommXtransceiver_GetObjResource(sys, 0), CommXtransceiver_GetObjResource(sys, 8), &setup, 0, sys->heapId);
    CellActor_SetVisible(sys->talkerCursor, FALSE);
    CellActor_SetAutoAnim(sys->talkerCursor, TRUE);

    if (getTrainerGender(player) == GENDER_MALE) {
        file = GFL_G2DIOReadNCLRArc(sys->arc, 7, &palette, sys->heapId);
    } else {
        file = GFL_G2DIOReadNCLRArc(sys->arc, 6, &palette, sys->heapId);
    }
    MIi_CpuCopy32((u8 *)palette->pRawData + 0xc0, sys->palettes, sizeof(sys->palettes));
    GFL_HeapFree(file);
}

static void CommXtransceiver_FreeResources(CommXtransceiverWork *sys) {
    u8 i;

    CellActor_Delete(sys->talkerCursor);
    for (i = 0; i < 4; i++) {
        CellActorSystem_FreePltt(sys->objResources[i]);
    }
    for (i = 4; i < 8; i++) {
        CellActorSystem_FreeChars(sys->objResources[i]);
    }
    for (i = 8; i < COMM_XTRANSCEIVER_OBJ_RESOURCES; i++) {
        CellActorSystem_FreeCellAnims(sys->objResources[i]);
    }
    GFL_ArcToolFree(sys->arc);
}

static void CommXtransceiver_InitMessages(CommXtransceiverWork *sys) {
    sys->font = GFL_FontCreate(23, 0, 0, FALSE, sys->heapId);
    sys->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_VIDEO_CHAT, sys->heapId);
    sys->printQueue = PrintQueue_Create(0x800, sys->heapId);
    GFL_BGSystemLoadNCLRDefault(23, 5, 0, 0x140, 0x20, sys->heapId);
    GFL_BGSystemLoadNCLRDefault(23, 5, 4, 0x140, 0x20, sys->heapId);
    GFL_TextRndResetColorIndexLUT();
    LoadSystemMessageBox(4, 0x140, 9, 0, sys->heapId);
    LoadSystemMessageBox(0, 0x200, 9, 0, sys->heapId);
    sys->tcbEx = GFL_TCBExManagerCreate(sys->heapId, sys->heapId, 1, 0);
    sys->waitIcon = NULL;
}

static void CommXtransceiver_FreeMessages(CommXtransceiverWork *sys) {
    if (sys->waitIcon != NULL) {
        WaitIcon_Free(sys->waitIcon);
        sys->waitIcon = NULL;
    }
    GFL_TCBExManagerFreeTasks(sys->tcbEx);
    GFL_TCBExManagerFree(sys->tcbEx);
    PrintQueue_Clear(sys->printQueue);
    PrintQueue_Free(sys->printQueue);
    GFL_MessageDataFree(sys->messageData);
    GFL_FontFree(sys->font);
}

static void CommXtransceiver_ChangeMode(CommXtransceiverWork *sys) {
    switch (sys->mode) {
    case COMM_XTRANSCEIVER_MODE_NONE:
        break;
    case COMM_XTRANSCEIVER_MODE_TALK:
        XtransceiverCommTalk_Leave(sys, sys->talk);
        break;
    case COMM_XTRANSCEIVER_MODE_CALL:
        XtransceiverCommCall_Leave(sys, sys->call);
        break;
    case COMM_XTRANSCEIVER_MODE_DRAW:
        XtransceiverCommDraw_Leave(sys, sys->draw);
        break;
    case COMM_XTRANSCEIVER_MODE_GAME:
        XtransceiverCommGame_Leave(sys, sys->game);
        if (sys->inGame == TRUE && sys->nextMode == COMM_XTRANSCEIVER_MODE_TALK) {
            CommXtransceiver_Resume(sys);
            sys->inGame = FALSE;
        }
        break;
    }

    sys->mode = sys->nextMode;
    switch (sys->mode) {
    case COMM_XTRANSCEIVER_MODE_NONE:
        break;
    case COMM_XTRANSCEIVER_MODE_TALK:
        XtransceiverCommTalk_Enter(sys, sys->talk);
        break;
    case COMM_XTRANSCEIVER_MODE_CALL:
        XtransceiverCommCall_Enter(sys, sys->call);
        break;
    case COMM_XTRANSCEIVER_MODE_DRAW:
        XtransceiverCommDraw_Enter(sys, sys->draw);
        break;
    case COMM_XTRANSCEIVER_MODE_GAME:
        CommXtransceiver_Suspend(sys);
        XtransceiverCommGame_Enter(sys, sys->game);
        sys->inGame = TRUE;
        break;
    case COMM_XTRANSCEIVER_MODE_EXIT_ERROR:
        Wipe_SetScreenCovered(0, 0);
        Wipe_SetScreenCovered(1, 0);
        // fallthrough
    case COMM_XTRANSCEIVER_MODE_EXIT:
        XtransceiverCommComm_Disconnect(sys, sys->comm);
        XtransceiverCommCamera_StopCamera(sys, sys->camera);
        XtransceiverCommCamera_EndRecording(sys, sys->camera);
        break;
    }
}

static void CommXtransceiver_UpdateNames(CommXtransceiverWork *sys) {
    BOOL copied = FALSE;
    u8 i;

    if (sys->mode == COMM_XTRANSCEIVER_MODE_DRAW || sys->mode == COMM_XTRANSCEIVER_MODE_GAME) {
        return;
    }
    {
        int displayMode = CommXtransceiver_GetDisplayMode(sys);

        for (i = 0; i < COMM_XTRANSCEIVER_MEMBERS; i++) {
            if (XtransceiverCommComm_IsMemberActive(sys, sys->comm, i) == TRUE &&
                XtransceiverCommComm_IsMemberInfoReceived(sys, sys->comm, i) == TRUE &&
                XtransceiverCommCamera_IsWindowMoving(sys, sys->camera, i) == FALSE) {
                int bit = 1 << i;

                if (!(sys->namesPrinted & bit)) {
                    const XtransceiverCommCommMemberInfo *info = XtransceiverCommComm_GetMemberInfo(sys, sys->comm, i);
                    u8 window;

                    // With two members, the video is split across the top and bottom halves
                    if (displayMode == CTDM_DOUBLE) {
                        if (i == 0) {
                            window = 2;
                        } else {
                            window = 3;
                        }
                    } else {
                        window = i;
                    }
                    CommXtransceiver_PrintName(sys, info, sys->nameWindows[window]);
                    sys->namesPrinted += (u8)bit;
                    sys->namesPending += (u8)(1 << window);
                }
            }
        }
    }
    for (i = 0; i < COMM_XTRANSCEIVER_MEMBERS; i++) {
        int bit = 1 << i;

        if ((sys->namesPending & bit) &&
            !PrintQueue_IsBitmapPending(sys->printQueue, BmpWindow_GetBitmap(sys->nameWindows[i]))) {
            BmpWindow_Transfer(sys->nameWindows[i]);
            sys->namesPending -= (u8)bit;
            copied = TRUE;
        }
    }
    if (copied == TRUE) {
        u8 talker = XtransceiverCommComm_GetTalker(sys, sys->comm);

        if (talker != XTRANSCEIVER_COMM_COMM_NONE) {
            CommXtransceiver_PlaceSlotMarker(sys, talker);
        }
    }
}

// Prints the name centered, with a border of the shadow's color
static void CommXtransceiver_PrintName(CommXtransceiverWork *sys, const XtransceiverCommCommMemberInfo *info,
                                       BmpWindow *window) {
    StringBuf *name = copyTrainerNameToNewStringBuffer((const u16 *)info->playerInfo, sys->heapId);
    int x = (96 - (u8)GFL_FontGetBlockWidth(name, sys->font, 0)) / 2;

    PrintQueue_PrintColor(sys->printQueue, BmpWindow_GetBitmap(window), x + 1, 1, name, sys->font, 0x400);
    PrintQueue_PrintColor(sys->printQueue, BmpWindow_GetBitmap(window), x - 1, 1, name, sys->font, 0x400);
    PrintQueue_PrintColor(sys->printQueue, BmpWindow_GetBitmap(window), x, 2, name, sys->font, 0x400);
    PrintQueue_PrintColor(sys->printQueue, BmpWindow_GetBitmap(window), x, 0, name, sys->font, 0x400);
    PrintQueue_PrintColor(sys->printQueue, BmpWindow_GetBitmap(window), x, 1, name, sys->font, 0x3c00);
    GFL_StringBufFree(name);
}

XtransceiverCommCamera *CommXtransceiver_GetCamera(CommXtransceiverWork *sys) {
    return sys->camera;
}

XtransceiverCommComm *CommXtransceiver_GetComm(CommXtransceiverWork *sys) {
    return sys->comm;
}

XtransceiverCommTalk *CommXtransceiver_GetTalk(CommXtransceiverWork *sys) {
    return sys->talk;
}

XtransceiverCommMicrophone *CommXtransceiver_GetMicrophone(CommXtransceiverWork *sys) {
    return XtransceiverCommTalk_GetMicrophone(sys, sys->talk);
}

DrawSystem *CommXtransceiver_GetDrawSystem(CommXtransceiverWork *sys) {
    return sys->drawSystem;
}

XtransceiverCommGame *CommXtransceiver_GetGame(CommXtransceiverWork *sys) {
    return sys->game;
}

XtransceiverCommCall *CommXtransceiver_GetCall(CommXtransceiverWork *sys) {
    return sys->call;
}

CommXtransceiverParam *CommXtransceiver_GetParam(CommXtransceiverWork *sys) {
    return sys->param;
}

HeapID CommXtransceiver_GetHeapId(CommXtransceiverWork *sys) {
    return sys->heapId;
}

ArcTool *CommXtransceiver_GetArc(CommXtransceiverWork *sys) {
    return sys->arc;
}

u32 CommXtransceiver_GetObjResource(CommXtransceiverWork *sys, int index) {
    return sys->objResources[index];
}

CellActorUnit *CommXtransceiver_GetCellActorUnit(CommXtransceiverWork *sys) {
    return sys->cellActorUnit;
}

BOOL CommXtransceiver_GetFadeInBoth(CommXtransceiverWork *sys) {
    return sys->fadeInBoth;
}

void CommXtransceiver_SetFadeInBoth(CommXtransceiverWork *sys, BOOL value) {
    sys->fadeInBoth = value;
}

Font *CommXtransceiver_GetFont(CommXtransceiverWork *sys) {
    return sys->font;
}

MessageData *CommXtransceiver_GetMessageData(CommXtransceiverWork *sys) {
    return sys->messageData;
}

PrintQueue *CommXtransceiver_GetPrintQueue(CommXtransceiverWork *sys) {
    return sys->printQueue;
}

AppTaskMenuResource *CommXtransceiver_GetTaskMenuResource(CommXtransceiverWork *sys) {
    return sys->taskMenuResource;
}

u8 CommXtransceiver_GetMode(CommXtransceiverWork *sys) {
    return sys->mode;
}

u8 CommXtransceiver_GetNextMode(CommXtransceiverWork *sys) {
    return sys->nextMode;
}

void CommXtransceiver_SetErrorShown(CommXtransceiverWork *sys) {
    sys->errorShown = TRUE;
}

BOOL CommXtransceiver_IsErrorShown(CommXtransceiverWork *sys) {
    return sys->errorShown;
}

u8 CommXtransceiver_GetMemberCount(CommXtransceiverWork *sys) {
    return sys->memberCount;
}

void CommXtransceiver_SetMemberCount(CommXtransceiverWork *sys, u8 count) {
    sys->memberCount = count;
}

int CommXtransceiver_GetDisplayMode(CommXtransceiverWork *sys) {
    u8 count = CommXtransceiver_GetMemberCount(sys);

    if (count == 1) {
        return CTDM_DOUBLE;
    }
    if (count == 2) {
        return CTDM_DOUBLE;
    }
    return CTDM_QUAD;
}

BOOL CommXtransceiver_IsZoomed(CommXtransceiverWork *sys) {
    return sys->zoomed;
}

void CommXtransceiver_SendZoom(CommXtransceiverWork *sys, BOOL zoomed) {
    XtransceiverCommComm_SendZoom(sys, sys->comm, zoomed);
}

void CommXtransceiver_ToggleZoom(CommXtransceiverWork *sys) {
    CommXtransceiver_SendZoom(sys, sys->zoomed == FALSE ? TRUE : FALSE);
}

void CommXtransceiver_SetZoomed(CommXtransceiverWork *sys, BOOL zoomed) {
    sys->zoomed = zoomed;
}

u8 CommXtransceiver_GetSelfIndex(CommXtransceiverWork *sys) {
    return sys->selfIndex;
}

void CommXtransceiver_SetSelfIndex(CommXtransceiverWork *sys, u8 index) {
    sys->selfIndex = index;
}

BOOL CommXtransceiver_IsEnding(CommXtransceiverWork *sys) {
    return sys->ending;
}

void CommXtransceiver_SetEnding(CommXtransceiverWork *sys, BOOL value) {
    sys->ending = value;
}

BOOL CommXtransceiver_GetViewSwapped(CommXtransceiverWork *sys) {
    return sys->viewSwapped;
}

void CommXtransceiver_ToggleViewSwapped(CommXtransceiverWork *sys) {
    sys->viewSwapped = sys->viewSwapped == FALSE ? TRUE : FALSE;
}

BOOL CommXtransceiver_GetInputLocked(CommXtransceiverWork *sys) {
    return sys->inputLocked;
}

void CommXtransceiver_SetInputLocked(CommXtransceiverWork *sys, BOOL value) {
    sys->inputLocked = value;
}

BOOL CommXtransceiver_GetEndRequested(CommXtransceiverWork *sys) {
    return sys->endRequested;
}

void CommXtransceiver_SetEndRequested(CommXtransceiverWork *sys, BOOL value) {
    sys->endRequested = value;
}

BOOL CommXtransceiver_IsLaunchModeCall(CommXtransceiverWork *sys) {
    if (sys->param->startMode == COMM_XTRANSCEIVER_START_EXISTING) {
        return TRUE;
    }
    return FALSE;
}

BOOL CommXtransceiver_CanExchangePhotos(CommXtransceiverWork *sys) {
    return sys->canExchangePhotos;
}

void CommXtransceiver_ClearCanExchangePhotos(CommXtransceiverWork *sys) {
    sys->canExchangePhotos = FALSE;
}

BOOL CommXtransceiver_IsPictureLocked(CommXtransceiverWork *sys) {
    return sys->pictureLocked;
}

void CommXtransceiver_SetPictureLocked(CommXtransceiverWork *sys, BOOL value) {
    sys->pictureLocked = value;
}

BOOL CommXtransceiver_IsCameraEnabled(void) {
    if (isRunningOnDSi() == TRUE && canPlayerExchangePhotos() == FALSE) {
        return TRUE;
    }
    return FALSE;
}

AppTaskMenu *CommXtransceiver_OpenConfirmMenu(CommXtransceiverWork *sys) {
    AppTaskMenuInit init = { 0 };
    AppTaskMenuItem items[2] = { 0 };
    AppTaskMenu *menu;

    items[0].str = GFL_MessageDataLoadStringBufferNew(sys->messageData, VideoChat_Text_Yes);
    items[1].str = GFL_MessageDataLoadStringBufferNew(sys->messageData, VideoChat_Text_No);
    items[0].color = 0x39e3;
    items[1].color = 0x39e3;
    items[0].type = 0;
    items[1].type = 0;
    init.heapId = sys->heapId;
    init.itemCount = 2;
    init.items = items;
    init.x = 24;
    init.y = 6;
    init.width = 8;
    init.height = 3;
    init.positionType = APP_TASKMENU_POSITION_TOP_LEFT;
    menu = AppTaskMenu_Create(&init, sys->taskMenuResource);
    GFL_StringBufFree(items[0].str);
    GFL_StringBufFree(items[1].str);
    return menu;
}

AppTaskMenu *CommXtransceiver_OpenConfirmMenuAt(CommXtransceiverWork *sys, u8 right, u8 bottom) {
    AppTaskMenuInit init = { 0 };
    AppTaskMenuItem items[2] = { 0 };
    AppTaskMenu *menu;

    items[0].str = GFL_MessageDataLoadStringBufferNew(sys->messageData, VideoChat_Text_Yes);
    items[1].str = GFL_MessageDataLoadStringBufferNew(sys->messageData, VideoChat_Text_No);
    items[0].color = 0x39e3;
    items[1].color = 0x39e3;
    items[0].type = 0;
    items[1].type = 0;
    init.heapId = sys->heapId;
    init.itemCount = 2;
    init.items = items;
    init.positionType = APP_TASKMENU_POSITION_TOP_LEFT;
    init.x = right;
    init.y = bottom;
    init.width = 8;
    init.height = 3;
    menu = AppTaskMenu_Create(&init, sys->taskMenuResource);
    GFL_StringBufFree(items[0].str);
    GFL_StringBufFree(items[1].str);
    return menu;
}

AppTaskMenu *CommXtransceiver_OpenCancelMenu(CommXtransceiverWork *sys, u8 right, u8 bottom) {
    AppTaskMenuInit init = { 0 };
    AppTaskMenuItem item = { 0 };
    AppTaskMenu *menu;

    item.str = GFL_MessageDataLoadStringBufferNew(sys->messageData, VideoChat_Text_Cancel);
    item.color = 0x39e3;
    item.type = 0;
    init.heapId = sys->heapId;
    init.itemCount = 1;
    init.items = &item;
    init.positionType = APP_TASKMENU_POSITION_TOP_LEFT;
    init.x = right;
    init.y = bottom;
    init.width = 8;
    init.height = 3;
    menu = AppTaskMenu_Create(&init, sys->taskMenuResource);
    GFL_StringBufFree(item.str);
    return menu;
}

void CommXtransceiver_ClearNameWindows(CommXtransceiverWork *sys) {
    u8 i;

    sys->namesPrinted = 0;
    sys->namesPending = 0;
    for (i = 0; i < COMM_XTRANSCEIVER_MEMBERS; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(sys->nameWindows[i]), 0);
        if (sys->mode != COMM_XTRANSCEIVER_MODE_DRAW) {
            BmpWindow_ClearScreen(sys->nameWindows[i]);
        }
    }
}

void CommXtransceiver_ClearAndTransferNameWindows(CommXtransceiverWork *sys) {
    u8 i;

    for (i = 0; i < COMM_XTRANSCEIVER_MEMBERS; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(sys->nameWindows[i]), 0);
        BmpWindow_FlushChar(sys->nameWindows[i]);
    }
}

// Points the cursor at the talker's name
void CommXtransceiver_PlaceSlotMarker(CommXtransceiverWork *sys, u8 talker) {
    int displayMode = CommXtransceiver_GetDisplayMode(sys);
    u8 window = talker;

    if (sys->mode == COMM_XTRANSCEIVER_MODE_DRAW) {
        return;
    }
    if (displayMode == CTDM_DOUBLE) {
        if (talker == 0) {
            window = 2;
        } else {
            window = 3;
        }
    }
    if (XtransceiverCommComm_IsMemberActive(sys, sys->comm, talker) == TRUE &&
        XtransceiverCommComm_IsMemberInfoReceived(sys, sys->comm, talker) == TRUE) {
        u8 cursorX[COMM_XTRANSCEIVER_MEMBERS] = { 72, 200, 72, 200 };
        u8 cursorY[COMM_XTRANSCEIVER_MEMBERS] = { 88, 88, 184, 184 };
        CellActorPosition pos;
        StringBuf *name = copyTrainerNameToNewStringBuffer(
            (const u16 *)XtransceiverCommComm_GetMemberInfo(sys, sys->comm, talker)->playerInfo, sys->heapId);
        u8 width = GFL_FontGetBlockWidth(name, sys->font, 0);

        GFL_StringBufFree(name);
        pos.x = cursorX[window] + width / 2;
        pos.y = cursorY[window];
        CellActor_SetSurfacePosition(sys->talkerCursor, &pos, 0);
        CellActor_SetVisible(sys->talkerCursor, TRUE);
        CellActor_RestartAnim(sys->talkerCursor);
    }
}

void CommXtransceiver_HideSlotMarker(CommXtransceiverWork *sys) {
    CellActor_SetVisible(sys->talkerCursor, FALSE);
}

void CommXtransceiver_SavePeerRecord(CommXtransceiverWork *sys, const XtransceiverCommCommMemberInfo *info) {
    Misc_AddMetTrainer(getHollow_RivalData(GameData_GetSaveControl(sys->param->gameData)),
                       getIDAsUInt((PlayerInfo *)info->playerInfo));
}

void CommXtransceiver_CreateTimeIcon(CommXtransceiverWork *sys, BmpWindow *window) {
    if (sys->waitIcon != NULL) {
        CommXtransceiver_DeleteTimeIcon(sys);
    }
    sys->waitIcon = WaitIcon_CreateTCBEx(sys->tcbEx, window, 15, 16, sys->heapId);
}

void CommXtransceiver_DeleteTimeIcon(CommXtransceiverWork *sys) {
    if (sys->waitIcon != NULL) {
        WaitIcon_Free(sys->waitIcon);
        sys->waitIcon = NULL;
    }
}

static BOOL CommXtransceiver_ProcInit(GameProc *proc, u32 *state, void *param, void *work) {
    CommXtransceiverWork *sys;

    if (param != NULL && ((CommXtransceiverParam *)param)->startMode == COMM_XTRANSCEIVER_START_EXISTING) {
        GFL_HeapCreateChild(HEAPID_USER, HEAPID_COMM_XTRANSCEIVER, 0xd0000);
    } else {
        GFL_HeapCreateChild(HEAPID_USER, HEAPID_COMM_XTRANSCEIVER, 0x130000);
    }
    sys = GFL_ProcInitSubsystem(proc, sizeof(CommXtransceiverWork), HEAPID_COMM_XTRANSCEIVER);
    sys->heapId = HEAPID_COMM_XTRANSCEIVER;
    if (param == NULL) {
        // Started on its own, for debugging: R calls, X answers
        sys->param = GFL_HeapAllocate(HEAPID_USER, sizeof(CommXtransceiverParam), TRUE, "comm_tvt_sys.c", 1656);
        sys->param->gameData = GameData_Create(HEAPID_USER);
        sys->param->startMode = COMM_XTRANSCEIVER_START_WAIT;
        if (GCTX_HIDGetHeldKeys() & PAD_BUTTON_R) {
            sys->param->startMode = COMM_XTRANSCEIVER_START_CALL;
        }
        if (GCTX_HIDGetHeldKeys() & PAD_BUTTON_X) {
            sys->param->startMode = COMM_XTRANSCEIVER_START_ANSWER;
        }
    } else {
        sys->param = param;
    }
    sys->errorShown = FALSE;
    CommXtransceiver_Init(sys);
    return TRUE;
}

static BOOL CommXtransceiver_ProcExit(GameProc *proc, u32 *state, void *param, void *work) {
    CommXtransceiverWork *sys = work;

    if (sys->inGame == FALSE) {
        CommXtransceiver_Free(sys);
    } else {
        CommXtransceiver_FreeSuspended(sys);
    }
    if (param == NULL) {
        GFL_HeapFree(sys->param);
    }
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_COMM_XTRANSCEIVER);
    return TRUE;
}

static BOOL CommXtransceiver_ProcMain(GameProc *proc, u32 *state, void *param, void *work) {
    CommXtransceiverWork *sys = work;

    if (GFL_NetErrorCheck() && sys->errorShown == FALSE) {
        GFL_NetErrorMarkShown();
        sys->errorShown = TRUE;
    }
    if (CommXtransceiver_Main(sys) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

GameProcFunctions COMM_XTRANSCEIVER_PROC_FUNCTIONS = {
    CommXtransceiver_ProcInit,
    CommXtransceiver_ProcMain,
    CommXtransceiver_ProcExit,
};
