// The ROM names this file ctvt_game_cam.c.
#include "communication/xtransceiver/comm/comm_game_camera.h"
#include "types.h"
#include "communication/xtransceiver/comm/comm_game.h"
#include "communication/xtransceiver/comm/comm_game_camera_graphic.h"
#include "communication/xtransceiver/comm/comm_system.h"
#include "communication/xtransceiver/xtransceiver_camera_system.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/net/net_lower_data.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fs.h"
#include "nitro/gx.h"
#include "nitro/os.h"
#include "system/game/game_dsi.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "twl/dsp.h"

// The minigames' camera: before a game, this machine takes its three pictures with the DSi's camera, or picks one of
// four characters' sets with a roulette when it has none, and swaps its pictures with the others in the call. Named
// after the file name in its allocations

typedef struct XtransceiverCommGameCameraSequence XtransceiverCommGameCameraSequence;

// A step of the sequence, with its own state, starting at 0 each time the step is set
typedef void (*XtransceiverCommGameCameraSequenceFunction)(XtransceiverCommGameCameraSequence *seq, int *state,
                                                           XtransceiverCommGameCameraTask *task);

struct XtransceiverCommGameCameraSequence {
    XtransceiverCommGameCameraSequenceFunction func;
    BOOL done;
    int state;
    XtransceiverCommGameCameraTask *task;
};

// The cell actors: the camera's frame, the shutter's countdown and the four characters of the roulette
typedef struct {
    // As CellActorSystem_LoadPlttEx, CellActorSystem_LoadChars and CellActorSystem_LoadCellAnims load them
    u32 resources[3];
    CellActor *actors[8];
} XtransceiverCommGameCameraActors;

// The camera's frames on the sub screen, and the pictures taken
typedef struct {
    // 256 by 192 direct color pixels
    void *frame;
    // Set when a frame is copied and cleared when the VBlank loads it
    BOOL frameReady;
    u8 picture;
    u16 timer;
    CameraSystem *cameraSystem;
} XtransceiverCommGameCameraCamera;

// The roulette of the characters' pictures, which this machine's pictures come from without a camera
typedef struct {
    void *pictures[4];
    u8 cursor;
    u16 wait;
    BOOL moving;
    u16 timer;
    u8 blink;
} XtransceiverCommGameCameraRoulette;

// The steps of the exchange of each picture
enum {
    EXCHANGE_RECEIVE,
    EXCHANGE_SEND_SYNC,
    EXCHANGE_WAIT_SYNC,
    EXCHANGE_DONE,
};

// The exchange of the pictures with the others in the call
typedef struct {
    HeapID heapId;
    // This machine's picture to send, with a camera
    void *buffer;
    // The members whose pictures come from their cameras, and those who can't exchange pictures
    u8 receiving;
    u8 noExchange;
    u8 received[3];
    u8 picture;
    // Until this machine's next picture is sent
    BOOL waiting;
    u8 timer;
    u8 state;
    BOOL done;
    BOOL started;
    int connections;
} XtransceiverCommGameCameraExchange;

// The message window
typedef struct {
    MessageData *messageData;
    Font *font;
    BmpWindow *printWindow;
    u8 printing;
    PrintQueue *printQueue;
    BmpWindow *window;
    WordSet *wordSet;
    StringBuf *stringBuffer;
    StringBuf *expanded;
    u16 color;
} XtransceiverCommGameCameraMessageWindow;

// The message printing in the window, and the step to go on to when it is done
typedef struct {
    PrintStream *stream;
    TCBExManager *tcbManager;
    XtransceiverCommGameCameraSequenceFunction next;
    u16 wait;
    u16 timer;
} XtransceiverCommGameCameraMessage;

struct XtransceiverCommGameCameraTask {
    HeapID heapId;
    TCB *vblankTask;
    XtransceiverCommGameCameraGraphic *graphic;
    XtransceiverCommGameCameraSequence seq;
    XtransceiverCommGameCameraActors cellActor;
    XtransceiverCommGameCameraCamera camera;
    XtransceiverCommGameCameraRoulette roulette;
    XtransceiverCommGameCameraExchange exchange;
    XtransceiverCommGameCameraMessageWindow messageWindow;
    XtransceiverCommGameCameraMessage msg;
    Font *font;
    PrintQueue *printQueue;
    MessageData *messageData;
    WordSet *wordSet;
    XtransceiverCommGameCamera *cam;
};

static void XtransceiverCommGameCamera_LoadBG(HeapID heapId);
static void XtransceiverCommGameCamera_FreeBG(void);
static void XtransceiverCommGameCameraActors_Init(XtransceiverCommGameCameraActors *cellActor, CellActorUnit *unit,
                                                  HeapID heapId);
static void XtransceiverCommGameCameraActors_Free(XtransceiverCommGameCameraActors *cellActor);
static CellActor *XtransceiverCommGameCameraActors_GetActor(XtransceiverCommGameCameraActors *cellActor, u8 index);
static void XtransceiverCommGameCameraMessageWindow_Init(XtransceiverCommGameCameraMessageWindow *win, Font *font,
                                                         MessageData *messageData, PrintQueue *printQueue,
                                                         WordSet *wordSet, HeapID heapId);
static void XtransceiverCommGameCameraMessageWindow_Free(XtransceiverCommGameCameraMessageWindow *win);
static BOOL XtransceiverCommGameCameraMessageWindow_Update(XtransceiverCommGameCameraMessageWindow *win);
static void XtransceiverCommGameCameraMessage_Init(XtransceiverCommGameCameraMessage *msg, HeapID heapId);
static void XtransceiverCommGameCameraMessage_Free(XtransceiverCommGameCameraMessage *msg);
static void XtransceiverCommGameCameraMessage_Print(XtransceiverCommGameCameraMessage *msg,
                                                    XtransceiverCommGameCameraMessageWindow *win,
                                                    XtransceiverCommGameCameraSequenceFunction next, u32 messageId,
                                                    HeapID heapId);
static void XtransceiverCommGameCameraMessage_PrintNumber(XtransceiverCommGameCameraMessage *msg,
                                                          XtransceiverCommGameCameraMessageWindow *win,
                                                          XtransceiverCommGameCameraSequenceFunction next, u8 number,
                                                          u32 messageId, HeapID heapId);
static void XtransceiverCommGameCamera_LoadMainPicture(u16 x, u16 y, u16 width, u16 height, const u16 *src);
static void XtransceiverCommGameCameraCamera_Init(XtransceiverCommGameCameraCamera *camera, CameraSystem *cameraSystem,
                                                  HeapID heapId);
static void XtransceiverCommGameCameraCamera_Free(XtransceiverCommGameCameraCamera *camera);
static void XtransceiverCommGameCameraCamera_TakePicture(XtransceiverCommGameCameraCamera *camera, void *dest,
                                                         HeapID heapId);
static void XtransceiverCommGameCameraCamera_Start(XtransceiverCommGameCameraCamera *camera);
static void XtransceiverCommGameCameraCamera_Stop(XtransceiverCommGameCameraCamera *camera);
static void XtransceiverCommGameCameraCamera_PlayShutterSound(XtransceiverCommGameCameraCamera *camera);
static BOOL XtransceiverCommGameCameraCamera_IsShutterSoundPlaying(XtransceiverCommGameCameraCamera *camera);
static void XtransceiverCommGameCameraRoulette_Init(XtransceiverCommGameCameraRoulette *roulette, HeapID heapId);
static void XtransceiverCommGameCameraRoulette_Free(XtransceiverCommGameCameraRoulette *roulette);
static void XtransceiverCommGameCameraRoulette_Update(XtransceiverCommGameCameraRoulette *roulette,
                                                      XtransceiverCommGameCameraActors *cellActor);
static void XtransceiverCommGameCamera_LoadSubPicture(u16 x, u16 y, u16 width, u16 height, const u16 *src);
static void XtransceiverCommGameCameraRoulette_Move(XtransceiverCommGameCameraRoulette *roulette, u16 wait);
static BOOL XtransceiverCommGameCameraRoulette_IsMoving(XtransceiverCommGameCameraRoulette *roulette);
static void XtransceiverCommGameCameraExchange_Init(XtransceiverCommGameCameraExchange *exchange, BOOL cameraEnabled,
                                                    HeapID heapId);
static void XtransceiverCommGameCameraExchange_Start(XtransceiverCommGameCameraExchange *exchange,
                                                     XtransceiverCommGameMember *members, BOOL cameraEnabled);
static void XtransceiverCommGameCameraExchange_Free(XtransceiverCommGameCameraExchange *exchange, BOOL cameraEnabled);
static void XtransceiverCommGameCameraExchange_Update(XtransceiverCommGameCameraExchange *exchange,
                                                      XtransceiverCommGameMember *members);
static void XtransceiverCommGameCameraExchange_Send(XtransceiverCommGameCameraExchange *exchange);
static BOOL XtransceiverCommGameCameraExchange_CanSend(XtransceiverCommGameCameraExchange *exchange);
static void *XtransceiverCommGameCameraExchange_GetBuffer(XtransceiverCommGameCameraExchange *exchange);
static BOOL XtransceiverCommGameCameraExchange_IsDone(XtransceiverCommGameCameraExchange *exchange);
static void XtransceiverCommGameCameraExchange_CopyBuffer(XtransceiverCommGameCameraExchange *exchange, void *dest);
static BOOL XtransceiverCommGameCameraExchange_IsSomeoneGone(XtransceiverCommGameCameraExchange *exchange);
static void XtransceiverCommGameCameraSequence_Init(XtransceiverCommGameCameraSequence *seq,
                                                    XtransceiverCommGameCameraTask *task,
                                                    XtransceiverCommGameCameraSequenceFunction func);
static void XtransceiverCommGameCameraSequence_Free(XtransceiverCommGameCameraSequence *seq);
static void XtransceiverCommGameCameraSequence_Update(XtransceiverCommGameCameraSequence *seq);
static BOOL XtransceiverCommGameCameraSequence_IsDone(XtransceiverCommGameCameraSequence *seq);
static void XtransceiverCommGameCameraSequence_Set(XtransceiverCommGameCameraSequence *seq,
                                                   XtransceiverCommGameCameraSequenceFunction func);
static void XtransceiverCommGameCameraSequence_End(XtransceiverCommGameCameraSequence *seq);
static void XtransceiverCommGameCamera_SequenceEnd(XtransceiverCommGameCameraSequence *seq, int *state,
                                                   XtransceiverCommGameCameraTask *task);
static void XtransceiverCommGameCamera_SequenceStart(XtransceiverCommGameCameraSequence *seq, int *state,
                                                     XtransceiverCommGameCameraTask *task);
static void XtransceiverCommGameCamera_SequenceWaitExchange(XtransceiverCommGameCameraSequence *seq, int *state,
                                                            XtransceiverCommGameCameraTask *task);
static void XtransceiverCommGameCamera_SequenceWaitMessage(XtransceiverCommGameCameraSequence *seq, int *state,
                                                           XtransceiverCommGameCameraTask *task);
static void XtransceiverCommGameCamera_SequenceCameraIntro(XtransceiverCommGameCameraSequence *seq, int *state,
                                                           XtransceiverCommGameCameraTask *task);
static void XtransceiverCommGameCamera_SequencePictureNumber(XtransceiverCommGameCameraSequence *seq, int *state,
                                                             XtransceiverCommGameCameraTask *task);
static void XtransceiverCommGameCamera_SequencePicturePrompt(XtransceiverCommGameCameraSequence *seq, int *state,
                                                             XtransceiverCommGameCameraTask *task);
static void XtransceiverCommGameCamera_SequenceTakePicture(XtransceiverCommGameCameraSequence *seq, int *state,
                                                           XtransceiverCommGameCameraTask *task);
static void XtransceiverCommGameCamera_SequenceCameraDone(XtransceiverCommGameCameraSequence *seq, int *state,
                                                          XtransceiverCommGameCameraTask *task);
static void XtransceiverCommGameCamera_OnFrame(void *frame, void *work);
static void XtransceiverCommGameCamera_SequenceRouletteIntro(XtransceiverCommGameCameraSequence *seq, int *state,
                                                             XtransceiverCommGameCameraTask *task);
static void XtransceiverCommGameCamera_SequenceDrawCharacters(XtransceiverCommGameCameraSequence *seq, int *state,
                                                              XtransceiverCommGameCameraTask *task);
static void XtransceiverCommGameCamera_SequenceRoulettePrompt(XtransceiverCommGameCameraSequence *seq, int *state,
                                                              XtransceiverCommGameCameraTask *task);
static void XtransceiverCommGameCamera_SequenceRoulette(XtransceiverCommGameCameraSequence *seq, int *state,
                                                        XtransceiverCommGameCameraTask *task);
static void XtransceiverCommGameCamera_SequenceRouletteDone(XtransceiverCommGameCameraSequence *seq, int *state,
                                                            XtransceiverCommGameCameraTask *task);
static void XtransceiverCommGameCamera_VBlank(TCB *tcb, void *work);

// The messages before each picture, by the game's type
static const u16 sXtransceiverCommGameCameraPromptMessages[2][3] = {
    { 51, 52, 53 },
    { 51, 52, 54 },
};

// Whether the DSP is scaling, which nothing here sets: perhaps a static of TwlSDK's graphics header
static BOOL sXtransceiverCommGameCameraDspBusy;

// TwlSDK's DSP_Scaling, which scales a whole image
static inline BOOL DSP_Scaling(const void *src, void *dst, u16 width, u16 height, f32 rx, f32 ry,
                               DSPGraphicsScalingMode mode) {
    if (OS_IsRunOnTwl() && !sXtransceiverCommGameCameraDspBusy) {
        return DSPi_ScalingCore(src, dst, width, height, rx, ry, mode, 0, 0, width, height, NULL, FALSE);
    }
    return FALSE;
}

XtransceiverCommGameCameraTask *XtransceiverCommGameCamera_StartTask(XtransceiverCommGameCamera *cam, HeapID heapId) {
    XtransceiverCommGameCameraTask *task =
        GFL_HeapAllocate(heapId, sizeof(XtransceiverCommGameCameraTask), TRUE, "ctvt_game_cam.c", 426);

    task->cam = cam;
    task->heapId = heapId;
    task->font = GFL_FontCreate(23, 0, 0, FALSE, heapId);
    task->printQueue = PrintQueue_Create(0x800, heapId);
    task->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_VIDEO_CHAT, heapId);
    task->wordSet = GFL_WordSetSystemCreateDefault(heapId);
    task->graphic = XtransceiverCommGameCameraGraphic_Create(1, heapId);
    XtransceiverCommGameCamera_LoadBG(heapId);
    XtransceiverCommGameCameraActors_Init(&task->cellActor,
                                          XtransceiverCommGameCameraGraphic_GetCellActorUnit(task->graphic), heapId);
    XtransceiverCommGameCameraSequence_Init(&task->seq, task, XtransceiverCommGameCamera_SequenceStart);
    XtransceiverCommGameCameraMessageWindow_Init(&task->messageWindow, task->font, task->messageData, task->printQueue,
                                                 task->wordSet, heapId);
    XtransceiverCommGameCameraMessage_Init(&task->msg, heapId);
    XtransceiverCommGameCameraExchange_Init(&task->exchange, cam->cameraEnabled, heapId);
    if (task->cam->cameraEnabled) {
        XtransceiverCommGameCameraCamera_Init(&task->camera, task->cam->cameraSystem, task->heapId);
        CameraSystem_SetFrameCallback(task->cam->cameraSystem, XtransceiverCommGameCamera_OnFrame, &task->camera);
        CameraSystem_Start(task->cam->cameraSystem);
    } else {
        XtransceiverCommGameCameraRoulette_Init(&task->roulette, task->heapId);
    }
    task->vblankTask = GFL_VBlankTCBAdd(XtransceiverCommGameCamera_VBlank, task, 1);
    if (GFL_NetIsInitialized()) {
        GFL_NetSetIconScreen(TRUE, heapId);
    }
    return task;
}

int XtransceiverCommGameCamera_UpdateTask(XtransceiverCommGameCameraTask *task) {
    if (XtransceiverCommGameCameraExchange_IsSomeoneGone(&task->exchange) == TRUE) {
        return XTRANSCEIVER_COMM_GAME_CAMERA_ERROR;
    }
    XtransceiverCommGameCameraSequence_Update(&task->seq);
    XtransceiverCommGameCameraExchange_Update(&task->exchange, task->cam->members);
    PrintQueue_Main(task->printQueue);
    if (XtransceiverCommGameCameraSequence_IsDone(&task->seq) &&
        XtransceiverCommGameCameraExchange_IsDone(&task->exchange)) {
        return XTRANSCEIVER_COMM_GAME_CAMERA_DONE;
    }
    return XTRANSCEIVER_COMM_GAME_CAMERA_RUNNING;
}

void XtransceiverCommGameCamera_EndTask(XtransceiverCommGameCameraTask *task) {
    GFL_TCBRemove(task->vblankTask);
    if (task->cam->cameraEnabled) {
        CameraSystem_Stop(task->cam->cameraSystem);
        XtransceiverCommGameCameraCamera_Free(&task->camera);
    } else {
        XtransceiverCommGameCameraRoulette_Free(&task->roulette);
    }
    XtransceiverCommGameCameraExchange_Free(&task->exchange, task->cam->cameraEnabled);
    XtransceiverCommGameCameraMessage_Free(&task->msg);
    XtransceiverCommGameCameraMessageWindow_Free(&task->messageWindow);
    XtransceiverCommGameCameraSequence_Free(&task->seq);
    XtransceiverCommGameCameraActors_Free(&task->cellActor);
    XtransceiverCommGameCamera_FreeBG();
    XtransceiverCommGameCameraGraphic_Free(task->graphic);
    GFL_WordSetSystemFree(task->wordSet);
    GFL_MessageDataFree(task->messageData);
    PrintQueue_Clear(task->printQueue);
    PrintQueue_Free(task->printQueue);
    GFL_FontFree(task->font);
    GFL_HeapFree(task);
}

XtransceiverCommGameCamera *XtransceiverCommGameCamera_Create(HeapID heapId, BOOL cameraEnabled, int type, u8 character,
                                                              XtransceiverCommGameMember *members,
                                                              CameraSystem *cameraSystem) {
    u8 i;
    u8 j;
    u32 files[4] = { 9, 12, 15, 18 };
    XtransceiverCommGameCamera *cam =
        GFL_HeapAllocate(heapId, sizeof(XtransceiverCommGameCamera), TRUE, "ctvt_game_cam.c", 600);

    cam->cameraEnabled = cameraEnabled;
    cam->type = type;
    cam->character = character;
    cam->cameraSystem = cameraSystem;
    if (cameraEnabled == TRUE) {
        for (i = 0; i < 3; i++) {
            cam->pictures[i] = allocConfigDSSoftwareFeature(heapId, 0x2000, "ctvt_game_cam.c", 615);
        }
    } else {
        u32 fileId = files[character];

        for (i = 0; i < 3; i++) {
            cam->pictures[i] = GFL_ArcSystemReadHeapNewLZ(ARCID_CTVT_GAME_CAM, i + fileId, FALSE, heapId);
        }
    }
    for (i = 0; i < 3; i++) {
        cam->members[i] = members[i];
        for (j = 0; j < 3; j++) {
            cam->members[i].pictures[j] = members[i].pictures[j];
        }
    }
    return cam;
}

void XtransceiverCommGameCamera_Delete(XtransceiverCommGameCamera *cam) {
    u8 i;

    if (cam->cameraEnabled == TRUE) {
        for (i = 0; i < 3; i++) {
            GFL_NetFreeAligned32(cam->pictures[i]);
        }
    } else {
        for (i = 0; i < 3; i++) {
            GFL_HeapFree(cam->pictures[i]);
        }
    }
    GFL_HeapFree(cam);
}

static void XtransceiverCommGameCamera_LoadBG(HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_CTVT_GAME_CAM, heapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 0, 0, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 3, 0, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 6, 0, 0, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
    arc = GFL_ArcSystemCreateFileHandle(23, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 5, 0, 0x1e0, 0x20, heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemFillChar(1, 0, 1, 0);
    LoadSystemMessageBox(1, 1, 14, 0, heapId);
    G2S_SetBG3ControlDCBmp(GX_BG_SCRSIZE_DCBMP_256x256, GX_BG_AREAOVER_XLU, GX_BG_BMPSCRBASE_0x00000);
    MI_CpuFill8(G2S_GetBG3ScrPtr(), 0, 256 * 192 * 2);
    G2_SetBG3ControlDCBmp(GX_BG_SCRSIZE_DCBMP_256x256, GX_BG_AREAOVER_XLU, GX_BG_BMPSCRBASE_0x14000);
    MI_CpuFill8(G2_GetBG3ScrPtr(), 0, 256 * 192 * 2);
}

static void XtransceiverCommGameCamera_FreeBG(void) {
    GFL_BGSystemFreeFilledChar(1, 1, 0);
}

static void XtransceiverCommGameCameraActors_Init(XtransceiverCommGameCameraActors *cellActor, CellActorUnit *unit,
                                                  HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_CTVT_GAME_CAM, heapId);
    CellActorSetup setup;

    cellActor->resources[0] = CellActorSystem_LoadPlttEx(arc, 1, 2, 0, heapId);
    cellActor->resources[1] = CellActorSystem_LoadChars(arc, 4, FALSE, 2, heapId);
    cellActor->resources[2] = CellActorSystem_LoadCellAnims(arc, 7, 8, heapId);
    GFL_ArcToolFree(arc);

    MI_CpuFill8(&setup, 0, sizeof(setup));
    setup.sequence = 0;
    setup.x = 128;
    setup.y = 96;
    setup.bgPriority = 0;
    cellActor->actors[1] = CellActor_Create(unit, cellActor->resources[0], cellActor->resources[1],
                                            cellActor->resources[2], &setup, 1, heapId);
    CellActor_SetVisible(cellActor->actors[1], FALSE);

    setup.sequence = 1;
    setup.x = 128;
    setup.y = 52;
    setup.bgPriority = 1;
    cellActor->actors[0] = CellActor_Create(unit, cellActor->resources[0], cellActor->resources[1],
                                            cellActor->resources[2], &setup, 0, heapId);
    CellActor_SetVisible(cellActor->actors[0], TRUE);

    setup.sequence = 2;
    setup.x = 128;
    setup.y = 96;
    setup.bgPriority = 0;
    cellActor->actors[2] = CellActor_Create(unit, cellActor->resources[0], cellActor->resources[1],
                                            cellActor->resources[2], &setup, 0, heapId);
    CellActor_SetVisible(cellActor->actors[2], FALSE);
    CellActor_SetAutoAnim(cellActor->actors[2], TRUE);

    setup.sequence = 3;
    setup.bgPriority = 0;
    {
        // The roulette's characters
        s16 positions[4][2] = {
            { 74, 50 },
            { 192, 50 },
            { 192, 144 },
            { 74, 144 },
        };
        int i;

        for (i = 3; i < 7; i++) {
            setup.x = positions[i - 3][0];
            setup.y = positions[i - 3][1];
            cellActor->actors[i] = CellActor_Create(unit, cellActor->resources[0], cellActor->resources[1],
                                                    cellActor->resources[2], &setup, 1, heapId);
            CellActor_SetVisible(cellActor->actors[i], FALSE);
        }
    }
}

static void XtransceiverCommGameCameraActors_Free(XtransceiverCommGameCameraActors *cellActor) {
    u8 i;

    for (i = 0; i < 8; i++) {
        if (cellActor->actors[i] != NULL) {
            CellActor_Delete(cellActor->actors[i]);
        }
    }
    CellActorSystem_FreePltt(cellActor->resources[0]);
    CellActorSystem_FreeChars(cellActor->resources[1]);
    CellActorSystem_FreeCellAnims(cellActor->resources[2]);
}

static CellActor *XtransceiverCommGameCameraActors_GetActor(XtransceiverCommGameCameraActors *cellActor, u8 index) {
    return cellActor->actors[index];
}

static void XtransceiverCommGameCameraMessageWindow_Init(XtransceiverCommGameCameraMessageWindow *win, Font *font,
                                                         MessageData *messageData, PrintQueue *printQueue,
                                                         WordSet *wordSet, HeapID heapId) {
    BmpWindow *window;

    MI_CpuFill8(win, 0, sizeof(XtransceiverCommGameCameraMessageWindow));
    win->color = 15;
    win->font = font;
    win->wordSet = wordSet;
    win->messageData = messageData;
    win->printQueue = printQueue;
    win->stringBuffer = GFL_StringBufCreate(109, heapId);
    win->expanded = GFL_StringBufCreate(109, heapId);
    win->window = BmpWindow_CreateDynamic(1, 1, 19, 30, 4, 15, TRUE);
    BmpWindow_DrawFrame(win->window, 2, 1, 14);
    win->printWindow = win->window;
    win->printing = FALSE;
    GFL_BitmapFill(BmpWindow_GetBitmap(win->printWindow), win->color);
    BmpWindow_TransferNow(win->window);
}

static void XtransceiverCommGameCameraMessageWindow_Free(XtransceiverCommGameCameraMessageWindow *win) {
    BmpWindow_Free(win->window);
    GFL_StringBufFree(win->expanded);
    GFL_StringBufFree(win->stringBuffer);
    MI_CpuFill8(win, 0, sizeof(XtransceiverCommGameCameraMessageWindow));
}

static BOOL XtransceiverCommGameCameraMessageWindow_Update(XtransceiverCommGameCameraMessageWindow *win) {
    PrintQueue *printQueue = win->printQueue;

    if (win->printing) {
        if (!PrintQueue_IsBitmapPending(printQueue, BmpWindow_GetBitmap(win->printWindow))) {
            BmpWindow_FlushChar(win->printWindow);
            win->printing = FALSE;
        }
    }
    if (!win->printing) {
        return TRUE;
    }
    return FALSE;
}

static void XtransceiverCommGameCameraMessage_Init(XtransceiverCommGameCameraMessage *msg, HeapID heapId) {
    MI_CpuFill8(msg, 0, sizeof(XtransceiverCommGameCameraMessage));
    msg->tcbManager = GFL_TCBExManagerCreate(heapId, heapId, 2, 0);
}

static void XtransceiverCommGameCameraMessage_Free(XtransceiverCommGameCameraMessage *msg) {
    if (msg->stream != NULL) {
        PrintStream_Delete(msg->stream);
    }
    GFL_TCBExManagerFree(msg->tcbManager);
    MI_CpuFill8(msg, 0, sizeof(XtransceiverCommGameCameraMessage));
}

static void XtransceiverCommGameCameraMessage_Print(XtransceiverCommGameCameraMessage *msg,
                                                    XtransceiverCommGameCameraMessageWindow *win,
                                                    XtransceiverCommGameCameraSequenceFunction next, u32 messageId,
                                                    HeapID heapId) {
    GFL_MessageDataLoadStringBuffer(win->messageData, messageId, win->stringBuffer);
    if (msg->stream != NULL) {
        PrintStream_Delete(msg->stream);
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    BmpWindow_FlushChar(win->window);
    msg->stream = PrintStream_Create(win->window, 0, 0, win->stringBuffer, win->font, TextSpeed_GetCurrentWait(),
                                     msg->tcbManager, 2, heapId, win->color);
    BmpWindow_FlushMap(win->window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(win->window));
    PrintStream_SetFastWait(msg->stream, 0);
    msg->next = next;
    msg->wait = 90;
    msg->timer = 0;
}

static void XtransceiverCommGameCameraMessage_PrintNumber(XtransceiverCommGameCameraMessage *msg,
                                                          XtransceiverCommGameCameraMessageWindow *win,
                                                          XtransceiverCommGameCameraSequenceFunction next, u8 number,
                                                          u32 messageId, HeapID heapId) {
    GFL_MessageDataLoadStringBuffer(win->messageData, messageId, win->stringBuffer);
    WordSetNumber(win->wordSet, 0, number, 1, 1, TRUE);
    GFL_WordSetFormatStringBuffer(win->wordSet, win->expanded, win->stringBuffer);
    if (msg->stream != NULL) {
        PrintStream_Delete(msg->stream);
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    BmpWindow_FlushChar(win->window);
    msg->stream = PrintStream_Create(win->window, 0, 0, win->expanded, win->font, TextSpeed_GetCurrentWait(),
                                     msg->tcbManager, 2, heapId, win->color);
    BmpWindow_FlushMap(win->window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(win->window));
    PrintStream_SetFastWait(msg->stream, 0);
    msg->next = next;
    msg->wait = 60;
    msg->timer = 0;
}

// Loads a picture to the main screen's bitmap BG
static void XtransceiverCommGameCamera_LoadMainPicture(u16 x, u16 y, u16 width, u16 height, const u16 *src) {
    u8 i;

    DC_FlushRange(src, width * height * 2);
    for (i = 0; i < height; i++) {
        GX_LoadBG3Scr(&src[width * i], (i + y) * 512 + x * 2, width * 2);
    }
}

static void XtransceiverCommGameCameraCamera_Init(XtransceiverCommGameCameraCamera *camera, CameraSystem *cameraSystem,
                                                  HeapID heapId) {
    camera->frame = allocConfigDSSoftwareFeature(heapId, 256 * 192 * 2, "ctvt_game_cam.c", 1203);
    camera->frameReady = FALSE;
    camera->picture = 0;
    camera->timer = 0;
    camera->cameraSystem = cameraSystem;
}

static void XtransceiverCommGameCameraCamera_Free(XtransceiverCommGameCameraCamera *camera) {
    GFL_NetFreeAligned32(camera->frame);
}

// Crops the middle 128 by 128 of the frame and halves it with the DSP into a 64 by 64 picture. The crop's constants
// are the first 8 bytes of the file's .rodata, though their reads fold
static void XtransceiverCommGameCameraCamera_TakePicture(XtransceiverCommGameCameraCamera *camera, void *dest,
                                                         HeapID heapId) {
    static const u16 x = 64;
    static const u16 y = 32;
    static const u16 width = 128;
    static const u16 height = 128;
    u16 *crop = allocConfigDSSoftwareFeature(heapId, width * height * 2, "ctvt_game_cam.c", 1241);
    FSFile file;
    int i;
    f32 scale;

    CameraSystem_ExitDsp(camera->cameraSystem);
    DSP_OpenStaticComponentGraphics(&file);
    if (!DSP_LoadGraphics(&file, 0xff, 0xff)) {
        OS_Terminate();
    }
    for (i = 0; i < height; i++) {
        MIi_CpuCopy32((u16 *)camera->frame + (i + y) * 256 + x, crop + i * width, width * 2);
    }
    scale = 0.5009f;
    DSP_Scaling(crop, dest, width, height, scale, scale, DSP_GRAPHICS_SCALING_MODE_BILINEAR);
    DSP_UnloadGraphics();
    CameraSystem_InitDsp(camera->cameraSystem);
    GFL_NetFreeAligned32(crop);
}

static void XtransceiverCommGameCameraCamera_Start(XtransceiverCommGameCameraCamera *camera) {
    CameraSystem_Start(camera->cameraSystem);
}

static void XtransceiverCommGameCameraCamera_Stop(XtransceiverCommGameCameraCamera *camera) {
    CameraSystem_Stop(camera->cameraSystem);
}

static void XtransceiverCommGameCameraCamera_PlayShutterSound(XtransceiverCommGameCameraCamera *camera) {
    CameraSystem_PlayShutterSound(camera->cameraSystem);
}

static BOOL XtransceiverCommGameCameraCamera_IsShutterSoundPlaying(XtransceiverCommGameCameraCamera *camera) {
    return CameraSystem_IsShutterSoundPlaying(camera->cameraSystem);
}

static void XtransceiverCommGameCameraRoulette_Init(XtransceiverCommGameCameraRoulette *roulette, HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_CTVT_GAME_CAM, heapId);

    roulette->pictures[0] = GFL_ArcToolReadHeapNewLZ(arc, 9, FALSE, heapId);
    roulette->pictures[1] = GFL_ArcToolReadHeapNewLZ(arc, 12, FALSE, heapId);
    roulette->pictures[2] = GFL_ArcToolReadHeapNewLZ(arc, 15, FALSE, heapId);
    roulette->pictures[3] = GFL_ArcToolReadHeapNewLZ(arc, 18, FALSE, heapId);
    GFL_ArcToolFree(arc);
    roulette->cursor = 0;
    roulette->wait = 0;
    roulette->moving = FALSE;
    roulette->timer = 0;
}

static void XtransceiverCommGameCameraRoulette_Free(XtransceiverCommGameCameraRoulette *roulette) {
    u8 i;

    for (i = 0; i < 4; i++) {
        GFL_HeapFree(roulette->pictures[i]);
    }
}

static void XtransceiverCommGameCameraRoulette_Update(XtransceiverCommGameCameraRoulette *roulette,
                                                      XtransceiverCommGameCameraActors *cellActor) {
    if (roulette->moving == TRUE) {
        if (roulette->wait != 0) {
            roulette->wait--;
        }
        if (roulette->wait == 0) {
            CellActor_SetPalette(XtransceiverCommGameCameraActors_GetActor(cellActor, roulette->cursor + 3), 0, TRUE);
            roulette->cursor++;
            roulette->cursor %= 4;
            CellActor_SetPalette(XtransceiverCommGameCameraActors_GetActor(cellActor, roulette->cursor + 3), 1, TRUE);
            roulette->moving = FALSE;
        }
    }
}

// Loads a picture to the sub screen's bitmap BG
static void XtransceiverCommGameCamera_LoadSubPicture(u16 x, u16 y, u16 width, u16 height, const u16 *src) {
    u8 i;

    DC_FlushRange(src, width * height * 2);
    for (i = 0; i < height; i++) {
        GXS_LoadBG3Scr(&src[width * i], (i + y) * 512 + x * 2, width * 2);
    }
}

static void XtransceiverCommGameCameraRoulette_Move(XtransceiverCommGameCameraRoulette *roulette, u16 wait) {
    roulette->wait = wait;
    roulette->moving = TRUE;
    GFL_SoundSEPlay(1355);
}

static BOOL XtransceiverCommGameCameraRoulette_IsMoving(XtransceiverCommGameCameraRoulette *roulette) {
    return roulette->moving;
}

static void XtransceiverCommGameCameraExchange_Init(XtransceiverCommGameCameraExchange *exchange, BOOL cameraEnabled,
                                                    HeapID heapId) {
    u8 i;

    MI_CpuFill8(exchange, 0, sizeof(XtransceiverCommGameCameraExchange));
    exchange->heapId = heapId;
    if (cameraEnabled == TRUE) {
        exchange->buffer = GFL_HeapAllocate(heapId, 0x2000, TRUE, "ctvt_game_cam.c", 1561);
    }
    for (i = 0; i < 3; i++) {
        exchange->received[i] = 0;
    }
    exchange->connections = GFL_NetGetNegotiatedCount();
    exchange->timer = 0;
    exchange->waiting = TRUE;
    exchange->started = FALSE;
}

static void XtransceiverCommGameCameraExchange_Start(XtransceiverCommGameCameraExchange *exchange,
                                                     XtransceiverCommGameMember *members, BOOL cameraEnabled) {
    u8 netId;
    u8 slot = 0;
    u8 selfNetId;

    NetLdata_Init(exchange->heapId, FALSE);
    selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    for (netId = 0; netId < 4; netId++) {
        if (selfNetId == netId) {
            continue;
        }
        if (GFL_NetIsNegotiated(netId) == FALSE) {
            slot++;
        } else {
            XtransceiverCommGameMember *member = &members[slot];

            if (member->hasCamera == TRUE && !canPlayerExchangePhotos()) {
                NetLdata_SetRecvBuffer(0x2000, netId, exchange->heapId, member->pictures[0]);
                exchange->receiving |= (u8)(1 << netId);
            }
            if (member->canExchangePhotos == FALSE) {
                exchange->noExchange |= (u8)(1 << netId);
            }
            slot++;
        }
    }
}

static void XtransceiverCommGameCameraExchange_Free(XtransceiverCommGameCameraExchange *exchange, BOOL cameraEnabled) {
    if (cameraEnabled == TRUE) {
        GFL_HeapFree(exchange->buffer);
    }
    NetLdata_Exit();
}

static void XtransceiverCommGameCameraExchange_Update(XtransceiverCommGameCameraExchange *exchange,
                                                      XtransceiverCommGameMember *members) {
    if (exchange->done == TRUE || exchange->started == FALSE) {
        return;
    }
    switch (exchange->state) {
    case EXCHANGE_RECEIVE: {
        u8 finished;
        u8 slot = 0;
        u8 selfNetId;
        u8 netId;

        finished = 0;
        selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());

        if (!canPlayerExchangePhotos()) {
            for (netId = 0; netId < 4; netId++) {
                if (exchange->receiving & (1 << netId)) {
                    if (exchange->picture != exchange->received[slot]) {
                        finished |= (u8)(1 << netId);
                    } else if (NetLdata_IsRecvDone(netId) == TRUE) {
                        NetLdata_FreeRecvBuffer(netId);
                        exchange->received[slot]++;
                        if (exchange->received[slot] < 3) {
                            NetLdata_SetRecvBuffer(0x2000, netId, exchange->heapId,
                                                   members[slot].pictures[exchange->received[slot]]);
                        }
                    }
                }
                if (selfNetId != netId) {
                    slot++;
                }
            }
        }
        if (finished == exchange->receiving) {
            exchange->state = EXCHANGE_SEND_SYNC;
            NetLdata_IsSendDone();
            return;
        }
        break;
    }
    case EXCHANGE_SEND_SYNC:
        if (exchange->waiting == FALSE) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), (u8)(exchange->picture + 32), 32);
            exchange->state = EXCHANGE_WAIT_SYNC;
            return;
        }
        break;
    case EXCHANGE_WAIT_SYNC:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), (u8)(exchange->picture + 32), 32) == TRUE) {
            exchange->state = EXCHANGE_RECEIVE;
            exchange->waiting = TRUE;
            exchange->picture++;
            if (exchange->picture == 3) {
                exchange->done = TRUE;
                exchange->state = EXCHANGE_DONE;
            }
        }
        break;
    case EXCHANGE_DONE:
        break;
    }
}

static void XtransceiverCommGameCameraExchange_Send(XtransceiverCommGameCameraExchange *exchange) {
    NetLdata_StartSend(exchange->buffer, 0x2000, exchange->noExchange, FALSE);
    exchange->waiting = FALSE;
}

static BOOL XtransceiverCommGameCameraExchange_CanSend(XtransceiverCommGameCameraExchange *exchange) {
    if (!NetLdata_IsSendDone()) {
        return FALSE;
    }
    if (exchange->timer < 80) {
        exchange->timer++;
        return FALSE;
    }
    return exchange->waiting;
}

static void *XtransceiverCommGameCameraExchange_GetBuffer(XtransceiverCommGameCameraExchange *exchange) {
    return exchange->buffer;
}

static BOOL XtransceiverCommGameCameraExchange_IsDone(XtransceiverCommGameCameraExchange *exchange) {
    return exchange->done;
}

static void XtransceiverCommGameCameraExchange_CopyBuffer(XtransceiverCommGameCameraExchange *exchange, void *dest) {
    MIi_CpuCopy32(exchange->buffer, dest, 0x2000);
}

// Whether someone left the call
static BOOL XtransceiverCommGameCameraExchange_IsSomeoneGone(XtransceiverCommGameCameraExchange *exchange) {
    if (exchange->connections != GFL_NetGetNegotiatedCount()) {
        return TRUE;
    }
    return FALSE;
}

static void XtransceiverCommGameCameraSequence_Init(XtransceiverCommGameCameraSequence *seq,
                                                    XtransceiverCommGameCameraTask *task,
                                                    XtransceiverCommGameCameraSequenceFunction func) {
    MI_CpuFill8(seq, 0, sizeof(XtransceiverCommGameCameraSequence));
    seq->task = task;
    XtransceiverCommGameCameraSequence_Set(seq, func);
}

static void XtransceiverCommGameCameraSequence_Free(XtransceiverCommGameCameraSequence *seq) {
    MI_CpuFill8(seq, 0, sizeof(XtransceiverCommGameCameraSequence));
}

static void XtransceiverCommGameCameraSequence_Update(XtransceiverCommGameCameraSequence *seq) {
    if (!seq->done) {
        seq->func(seq, &seq->state, seq->task);
    }
}

static BOOL XtransceiverCommGameCameraSequence_IsDone(XtransceiverCommGameCameraSequence *seq) {
    return seq->done;
}

static void XtransceiverCommGameCameraSequence_Set(XtransceiverCommGameCameraSequence *seq,
                                                   XtransceiverCommGameCameraSequenceFunction func) {
    seq->func = func;
    seq->state = 0;
}

static void XtransceiverCommGameCameraSequence_End(XtransceiverCommGameCameraSequence *seq) {
    seq->done = TRUE;
}

static void XtransceiverCommGameCamera_SequenceEnd(XtransceiverCommGameCameraSequence *seq, int *state,
                                                   XtransceiverCommGameCameraTask *task) {
    XtransceiverCommGameCameraSequence_End(seq);
}

// Waits for everyone, then starts the exchange and the camera or the roulette
static void XtransceiverCommGameCamera_SequenceStart(XtransceiverCommGameCameraSequence *seq, int *state,
                                                     XtransceiverCommGameCameraTask *task) {
    switch (*state) {
    case 0: {
        u8 netId;
        u8 selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
        BOOL ready = TRUE;

        if (!NetLdata_IsSendDone()) {
            ready = FALSE;
        }
        for (netId = 0; netId < 4; netId++) {
            if (selfNetId != netId && GFL_NetIsNegotiated(netId) && !NetLdata_IsRecvDone(netId)) {
                ready = FALSE;
                break;
            }
        }
        if (ready == TRUE) {
            *state = 1;
        }
        break;
    }
    case 1:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 30, 32);
        *state = 2;
        break;
    case 2:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 30, 32) == TRUE) {
            *state = 3;
        }
        break;
    case 3:
        NetLdata_Exit();
        XtransceiverCommGameCameraExchange_Start(&task->exchange, task->cam->members, task->cam->cameraEnabled);
        *state = 4;
        break;
    case 4:
        if (task->cam->cameraEnabled) {
            if (CommXtransceiver_IsCameraEnabled() == TRUE) {
                XtransceiverCommGameCameraSequence_Set(seq, XtransceiverCommGameCamera_SequenceCameraIntro);
            } else {
                XtransceiverCommGameCameraSequence_Set(seq, XtransceiverCommGameCamera_SequenceRouletteIntro);
            }
        } else {
            XtransceiverCommGameCameraSequence_Set(seq, XtransceiverCommGameCamera_SequenceRouletteIntro);
        }
        task->exchange.started = TRUE;
        break;
    }
}

// Waits for the exchange to end with everyone
static void XtransceiverCommGameCamera_SequenceWaitExchange(XtransceiverCommGameCameraSequence *seq, int *state,
                                                            XtransceiverCommGameCameraTask *task) {
    if (!XtransceiverCommGameCameraExchange_IsDone(&task->exchange)) {
        return;
    }
    switch (*state) {
    case 0:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 31, 32);
        *state = 1;
        break;
    case 1:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 31, 32) == TRUE) {
            *state = 2;
        }
        break;
    case 2:
        XtransceiverCommGameCameraSequence_Set(seq, XtransceiverCommGameCamera_SequenceEnd);
        break;
    }
}

// Waits for the message to finish printing, then goes on to its next step
static void XtransceiverCommGameCamera_SequenceWaitMessage(XtransceiverCommGameCameraSequence *seq, int *state,
                                                           XtransceiverCommGameCameraTask *task) {
    XtransceiverCommGameCameraMessage *msg = &task->msg;

    switch (*state) {
    case 0: {
        u32 result = PrintStream_GetState(msg->stream);

        GFL_TCBExManagerUpdate(msg->tcbManager);
        switch (result) {
        case PRINT_STREAM_RUNNING:
        case PRINT_STREAM_PAUSED:
            break;
        case PRINT_STREAM_DONE:
            *state = 1;
            break;
        }
        break;
    }
    case 1:
        if (msg->timer >= msg->wait) {
            *state = 2;
        } else {
            msg->timer++;
        }
        break;
    case 2:
        if (PrintStream_IsFast(msg->stream) == TRUE) {
            PrintStream_ClearFast(msg->stream);
        }
        PrintStream_Delete(msg->stream);
        msg->stream = NULL;
        XtransceiverCommGameCameraSequence_Set(seq, msg->next);
        break;
    }
}

static void XtransceiverCommGameCamera_SequenceCameraIntro(XtransceiverCommGameCameraSequence *seq, int *state,
                                                           XtransceiverCommGameCameraTask *task) {
    CellActor_SetVisible(XtransceiverCommGameCameraActors_GetActor(&task->cellActor, 1), TRUE);
    XtransceiverCommGameCameraMessage_Print(&task->msg, &task->messageWindow,
                                            XtransceiverCommGameCamera_SequencePictureNumber, 49, task->heapId);
    XtransceiverCommGameCameraSequence_Set(seq, XtransceiverCommGameCamera_SequenceWaitMessage);
}

static void XtransceiverCommGameCamera_SequencePictureNumber(XtransceiverCommGameCameraSequence *seq, int *state,
                                                             XtransceiverCommGameCameraTask *task) {
    XtransceiverCommGameCameraMessage_PrintNumber(&task->msg, &task->messageWindow,
                                                  XtransceiverCommGameCamera_SequencePicturePrompt,
                                                  task->camera.picture + 1, 50, task->heapId);
    XtransceiverCommGameCameraSequence_Set(seq, XtransceiverCommGameCamera_SequenceWaitMessage);
}

static void XtransceiverCommGameCamera_SequencePicturePrompt(XtransceiverCommGameCameraSequence *seq, int *state,
                                                             XtransceiverCommGameCameraTask *task) {
    XtransceiverCommGameCameraMessage_Print(
        &task->msg, &task->messageWindow, XtransceiverCommGameCamera_SequenceTakePicture,
        sXtransceiverCommGameCameraPromptMessages[task->cam->type][task->camera.picture], task->heapId);
    XtransceiverCommGameCameraSequence_Set(seq, XtransceiverCommGameCamera_SequenceWaitMessage);
}

// Counts down and takes a picture
static void XtransceiverCommGameCamera_SequenceTakePicture(XtransceiverCommGameCameraSequence *seq, int *state,
                                                           XtransceiverCommGameCameraTask *task) {
    switch (*state) {
    case 0:
        CellActor_SetVisible(XtransceiverCommGameCameraActors_GetActor(&task->cellActor, 2), TRUE);
        CellActor_RestartAnim(XtransceiverCommGameCameraActors_GetActor(&task->cellActor, 2));
        *state = 1;
        GFL_SoundSEPlay(1355);
        break;
    case 1: {
        u16 timer;

        task->camera.timer++;
        timer = task->camera.timer;
        if (timer % 60 == 0 && timer <= 180) {
            GFL_SoundSEPlay(1355);
        }
        if (CellActor_IsAnimActive(XtransceiverCommGameCameraActors_GetActor(&task->cellActor, 2))) {
            break;
        }
        task->camera.timer = 0;
        XtransceiverCommGameCameraCamera_Stop(&task->camera);
        CellActor_SetVisible(XtransceiverCommGameCameraActors_GetActor(&task->cellActor, 2), FALSE);
        GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, 6, 2, task->heapId);
        XtransceiverCommGameCameraCamera_PlayShutterSound(&task->camera);
        *state = 2;
        break;
    }
    case 2:
        if (GFL_WipeIsFinished() == TRUE && !XtransceiverCommGameCameraCamera_IsShutterSoundPlaying(&task->camera)) {
            GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0x7fff, 6, 2, task->heapId);
            *state = 3;
        }
        break;
    case 3:
        if (GFL_WipeIsFinished() == TRUE) {
            XtransceiverCommGameCameraCamera_TakePicture(
                &task->camera, XtransceiverCommGameCameraExchange_GetBuffer(&task->exchange), task->heapId);
            XtransceiverCommGameCameraExchange_CopyBuffer(&task->exchange, task->cam->pictures[task->camera.picture]);
            *state = 4;
        }
        break;
    case 4:
        XtransceiverCommGameCameraExchange_Send(&task->exchange);
        XtransceiverCommGameCamera_LoadMainPicture(task->camera.picture * 72 + 24, 20, 64, 64,
                                                   XtransceiverCommGameCameraExchange_GetBuffer(&task->exchange));
        task->camera.picture++;
        *state = 6;
        break;
    case 6:
        if (task->camera.picture == 3) {
            *state = 7;
        } else if (XtransceiverCommGameCameraExchange_CanSend(&task->exchange) == TRUE) {
            task->exchange.timer = 0;
            XtransceiverCommGameCameraCamera_Start(&task->camera);
            XtransceiverCommGameCameraSequence_Set(seq, XtransceiverCommGameCamera_SequencePictureNumber);
        }
        break;
    case 7:
        XtransceiverCommGameCameraMessage_Print(&task->msg, &task->messageWindow,
                                                XtransceiverCommGameCamera_SequenceCameraDone, 58, task->heapId);
        XtransceiverCommGameCameraSequence_Set(seq, XtransceiverCommGameCamera_SequenceWaitMessage);
        break;
    case 5:
        break;
    }
    XtransceiverCommGameCameraMessageWindow_Update(&task->messageWindow);
    CameraSystem_UpdateSound(task->cam->cameraSystem);
}

static void XtransceiverCommGameCamera_SequenceCameraDone(XtransceiverCommGameCameraSequence *seq, int *state,
                                                          XtransceiverCommGameCameraTask *task) {
    XtransceiverCommGameCameraSequence_Set(seq, XtransceiverCommGameCamera_SequenceWaitExchange);
}

static void XtransceiverCommGameCamera_OnFrame(void *frame, void *work) {
    XtransceiverCommGameCameraCamera *camera = work;

    if (camera->frameReady != TRUE) {
        MIi_CpuCopy32(frame, camera->frame, 256 * 192 * 2);
        camera->frameReady = TRUE;
    }
}

static void XtransceiverCommGameCamera_SequenceRouletteIntro(XtransceiverCommGameCameraSequence *seq, int *state,
                                                             XtransceiverCommGameCameraTask *task) {
    ArcTool *arc;
    u8 i;

    for (i = 3; i < 7; i++) {
        CellActor_SetVisible(XtransceiverCommGameCameraActors_GetActor(&task->cellActor, i), TRUE);
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_CTVT_GAME_CAM, task->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 4, 0, 0, task->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 2, 4, 0, 0, FALSE, task->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 5, 4, 0, 0, FALSE, task->heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemSetBGEnabled(4, TRUE);
    XtransceiverCommGameCameraSequence_Set(seq, XtransceiverCommGameCamera_SequenceDrawCharacters);
}

// Draws the four characters' pictures on the sub screen, one a frame
static void XtransceiverCommGameCamera_SequenceDrawCharacters(XtransceiverCommGameCameraSequence *seq, int *state,
                                                              XtransceiverCommGameCameraTask *task) {
    u16 x = task->roulette.cursor % 2 * 118 + 42;
    u16 y = task->roulette.cursor / 2 * 94 + 18;

    switch (*state) {
    case 0:
        XtransceiverCommGameCamera_LoadSubPicture(x, y, 64, 64, task->roulette.pictures[0]);
        *state = 1;
        break;
    case 1:
        XtransceiverCommGameCamera_LoadSubPicture(x, y, 64, 64, task->roulette.pictures[1]);
        *state = 3;
        break;
    case 2:
        XtransceiverCommGameCamera_LoadSubPicture(x, y, 64, 64, task->roulette.pictures[2]);
        *state = 4;
        break;
    case 3:
        XtransceiverCommGameCamera_LoadSubPicture(x, y, 64, 64, task->roulette.pictures[3]);
        *state = 2;
        break;
    case 4:
        task->roulette.cursor = 0;
        XtransceiverCommGameCameraMessage_Print(&task->msg, &task->messageWindow,
                                                XtransceiverCommGameCamera_SequenceRoulettePrompt, 55, task->heapId);
        XtransceiverCommGameCameraSequence_Set(seq, XtransceiverCommGameCamera_SequenceWaitMessage);
        return;
    }
    task->roulette.cursor++;
}

static void XtransceiverCommGameCamera_SequenceRoulettePrompt(XtransceiverCommGameCameraSequence *seq, int *state,
                                                              XtransceiverCommGameCameraTask *task) {
    XtransceiverCommGameCameraMessage_Print(&task->msg, &task->messageWindow,
                                            XtransceiverCommGameCamera_SequenceRoulette, 56, task->heapId);
    XtransceiverCommGameCameraSequence_Set(seq, XtransceiverCommGameCamera_SequenceWaitMessage);
}

// Spins the roulette, slowing down until it stops on this machine's character
static void XtransceiverCommGameCamera_SequenceRoulette(XtransceiverCommGameCameraSequence *seq, int *state,
                                                        XtransceiverCommGameCameraTask *task) {
    u16 wait;

    switch (*state) {
    case 0:
        if (!XtransceiverCommGameCameraRoulette_IsMoving(&task->roulette)) {
            XtransceiverCommGameCameraRoulette_Move(&task->roulette, 5);
        }
        task->roulette.timer++;
        if (task->roulette.timer >= 300) {
            *state = 1;
        }
        break;
    case 1:
        wait = (task->roulette.timer - 300) / 25 + 5;
        if (!XtransceiverCommGameCameraRoulette_IsMoving(&task->roulette)) {
            XtransceiverCommGameCameraRoulette_Move(&task->roulette, wait);
        }
        task->roulette.timer++;
        if (task->roulette.timer >= 720) {
            *state = 2;
        }
        break;
    case 2:
        wait = (task->roulette.timer - 300) / 25 + 5;
        if (task->roulette.cursor != task->cam->character) {
            if (!XtransceiverCommGameCameraRoulette_IsMoving(&task->roulette)) {
                XtransceiverCommGameCameraRoulette_Move(&task->roulette, wait);
            }
        } else {
            task->roulette.timer = 0;
            task->roulette.blink = 0;
            task->roulette.moving = FALSE;
            *state = 3;
            GFL_SoundSEPlay(1358);
        }
        break;
    case 3:
        if (task->roulette.timer % 6 == 0) {
            u8 actorIndex = task->roulette.cursor + 3;

            task->roulette.blink ^= 1;
            CellActor_SetPalette(XtransceiverCommGameCameraActors_GetActor(&task->cellActor, actorIndex),
                                 task->roulette.blink, TRUE);
        }
        task->roulette.timer++;
        if (task->roulette.timer > 80) {
            *state = 4;
        }
        break;
    case 4: {
        u32 files[4] = { 9, 12, 15, 18 };
        u8 i;

        for (i = 0; i < 3; i++) {
            void *picture =
                GFL_ArcSystemReadHeapNewLZ(ARCID_CTVT_GAME_CAM, i + files[task->roulette.cursor], FALSE, task->heapId);

            XtransceiverCommGameCamera_LoadMainPicture(i * 72 + 24, 20, 64, 64, picture);
            GFL_HeapFree(picture);
        }
        XtransceiverCommGameCameraMessage_Print(&task->msg, &task->messageWindow,
                                                XtransceiverCommGameCamera_SequenceRouletteDone, 57, task->heapId);
        XtransceiverCommGameCameraSequence_Set(seq, XtransceiverCommGameCamera_SequenceWaitMessage);
        break;
    }
    }
    XtransceiverCommGameCameraMessageWindow_Update(&task->messageWindow);
    XtransceiverCommGameCameraRoulette_Update(&task->roulette, &task->cellActor);
    task->exchange.waiting = FALSE;
}

static void XtransceiverCommGameCamera_SequenceRouletteDone(XtransceiverCommGameCameraSequence *seq, int *state,
                                                            XtransceiverCommGameCameraTask *task) {
    if (XtransceiverCommGameCameraExchange_IsDone(&task->exchange) == TRUE) {
        XtransceiverCommGameCameraSequence_Set(seq, XtransceiverCommGameCamera_SequenceWaitExchange);
    }
    task->exchange.waiting = FALSE;
}

static void XtransceiverCommGameCamera_VBlank(TCB *tcb, void *work) {
    XtransceiverCommGameCameraTask *task = work;

    if (task->camera.frameReady == TRUE && task->camera.frame != NULL) {
        DC_FlushRange(task->camera.frame, 256 * 192 * 2);
        GXS_LoadBG3Scr(task->camera.frame, 0, 256 * 192 * 2);
        task->camera.frameReady = FALSE;
    }
    CellActorSystem_VBlank();
}
