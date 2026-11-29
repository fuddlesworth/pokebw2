// The ROM names this file ctvt_game.c.
#include "communication/xtransceiver/comm/comm_game.h"
#include "types.h"
#include "communication/xtransceiver/comm/comm.h"
#include "communication/xtransceiver/comm/comm_camera.h"
#include "communication/xtransceiver/comm/comm_game_balloon.h"
#include "communication/xtransceiver/comm/comm_game_camera.h"
#include "communication/xtransceiver/comm/comm_game_target.h"
#include "communication/xtransceiver/comm/comm_system.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_calculation_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_rtc_cache.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/hw.h"
#include "nitro/math.h"
#include "nnsys/snd.h"
#include "system/game/game_data.h"
#include "system/game/game_dsi.h"
#include "system/game/game_record.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"

// The Xtransceiver's minigames, which the host starts from the talk mode for everyone in the call. Each member first
// takes pictures of themselves (ctvt_game_cam.c), which go on the 3D faces or balloons, then they play for 60 seconds:
// in the target game the members' faces float up the top screen and are scored by touching them, the host checking
// each touch; in the balloon game each member pumps their own balloon, which pops at the fourth stage. The sub screen
// shows everyone's score, ranked, and the results end with a menu to play again

// The steps of XtransceiverCommGame_Main
enum {
    XTRANSCEIVER_COMM_GAME_STATE_FADE_OUT_EXIT,
    XTRANSCEIVER_COMM_GAME_STATE_EXIT,
    XTRANSCEIVER_COMM_GAME_STATE_UNUSED,
    XTRANSCEIVER_COMM_GAME_STATE_FREE_CAMERA,
    XTRANSCEIVER_COMM_GAME_STATE_START_CAMERA,
    XTRANSCEIVER_COMM_GAME_STATE_CAMERA,
    XTRANSCEIVER_COMM_GAME_STATE_FADE_OUT_CAMERA,
    XTRANSCEIVER_COMM_GAME_STATE_INIT_PLAY,
    XTRANSCEIVER_COMM_GAME_STATE_PLAY,
    XTRANSCEIVER_COMM_GAME_STATE_FREE_PLAY,
};

// The steps of a game, XtransceiverCommGame_UpdatePlay's. The members wait for each other through the net's timing
// numbers
enum {
    XTRANSCEIVER_COMM_GAME_PLAY_SEND_SEED,
    XTRANSCEIVER_COMM_GAME_PLAY_SYNC_SEED,
    XTRANSCEIVER_COMM_GAME_PLAY_WAIT_SEED,
    XTRANSCEIVER_COMM_GAME_PLAY_INIT,
    XTRANSCEIVER_COMM_GAME_PLAY_FADE_IN,
    XTRANSCEIVER_COMM_GAME_PLAY_INTRO,
    XTRANSCEIVER_COMM_GAME_PLAY_WAIT_FADE_IN,
    XTRANSCEIVER_COMM_GAME_PLAY_WAIT_INTRO_FADE_OUT,
    XTRANSCEIVER_COMM_GAME_PLAY_WAIT_SYNC_START,
    XTRANSCEIVER_COMM_GAME_PLAY_TARGETS,
    XTRANSCEIVER_COMM_GAME_PLAY_TARGETS_END,
    XTRANSCEIVER_COMM_GAME_PLAY_BALLOON_START,
    XTRANSCEIVER_COMM_GAME_PLAY_BALLOONS,
    XTRANSCEIVER_COMM_GAME_PLAY_SYNC_END,
    XTRANSCEIVER_COMM_GAME_PLAY_WAIT_SYNC_END,
    XTRANSCEIVER_COMM_GAME_PLAY_FADE_OUT,
    XTRANSCEIVER_COMM_GAME_PLAY_WAIT_FADE_OUT,
    XTRANSCEIVER_COMM_GAME_PLAY_INIT_RESULTS,
    XTRANSCEIVER_COMM_GAME_PLAY_FADE_IN_RESULTS,
    XTRANSCEIVER_COMM_GAME_PLAY_WAIT_FADE_IN_RESULTS,
    XTRANSCEIVER_COMM_GAME_PLAY_RESULTS,
    XTRANSCEIVER_COMM_GAME_PLAY_ASK_REPLAY,
    XTRANSCEIVER_COMM_GAME_PLAY_FADE_OUT_MENU,
    XTRANSCEIVER_COMM_GAME_PLAY_WAIT_FADE_OUT_MENU,
    XTRANSCEIVER_COMM_GAME_PLAY_REPLAY_MENU,
    XTRANSCEIVER_COMM_GAME_PLAY_HOST_WAIT_JOINED,
    XTRANSCEIVER_COMM_GAME_PLAY_HOST_WAIT_READY,
    XTRANSCEIVER_COMM_GAME_PLAY_HOST_EXIT,
    XTRANSCEIVER_COMM_GAME_PLAY_CHILD_WAIT_JOINED,
    XTRANSCEIVER_COMM_GAME_PLAY_CHILD_READY,
    XTRANSCEIVER_COMM_GAME_PLAY_CHILD_EXIT,
    XTRANSCEIVER_COMM_GAME_PLAY_SYNC_FREE,
    XTRANSCEIVER_COMM_GAME_PLAY_WAIT_SYNC_FREE,
    XTRANSCEIVER_COMM_GAME_PLAY_FREE,
};

// The steps of the results, XtransceiverCommGame_UpdateResults's: the scores come in, then the own rank is shown, with
// a crown for the winner and a "try again" for a rank under second
enum {
    XTRANSCEIVER_COMM_GAME_RESULT_SHOW_SCORES,
    XTRANSCEIVER_COMM_GAME_RESULT_FANFARE,
    XTRANSCEIVER_COMM_GAME_RESULT_RANK,
    XTRANSCEIVER_COMM_GAME_RESULT_WINDOW_FLASH,
    XTRANSCEIVER_COMM_GAME_RESULT_SECOND,
    XTRANSCEIVER_COMM_GAME_RESULT_LOWER,
    XTRANSCEIVER_COMM_GAME_RESULT_CROWN,
    XTRANSCEIVER_COMM_GAME_RESULT_WAIT,
    XTRANSCEIVER_COMM_GAME_RESULT_DONE,
};

// A member's score on the sub screen, or a slot of the call that nobody is in
typedef struct {
    TCB *tcb;
    u16 heapId;
    u8 state;
    u8 rank;
    u8 pos;
    u8 netId;
    u16 score;
    BOOL absent;
    BOOL isSelf;
    BOOL shaking;
    s8 shakeFrame;
    u8 shakeWait;
    Font *font;
    MessageData *messageData;
    PrintQueue *queue;
    BmpWindow *nameWindow;
    BmpWindow *scoreWindow;
    BOOL namePending;
    BOOL scorePending;
    StringBuf *name;
    StringBuf *scoreFormat;
    StringBuf *scoreString;
    u8 slideWait;
    int unk48;
    BOOL sliding;
    CellActor *icon;
    CellActor *digits[3];
    CellActor *frame;
} XtransceiverCommGamePlayer;

struct XtransceiverCommGame {
    u16 heapId;
    int type;
    GameRecords *records;
    int state;
    u8 playState;
    u8 resultState;
    // Whether everyone agreed to play again
    BOOL replay;
    // The others in the call
    XtransceiverCommGameMember members[3];
    XtransceiverCommGameCamera *cam;
    XtransceiverCommGameCameraTask *cameraTask;
    TCBManager *tcbManager;
    void *tcbBuffer;
    XtransceiverCommGameTarget targets[8];
    // What the last target was launched with, which the next avoids
    u8 lastColumn;
    u8 lastAngle;
    u8 nextDepth;
    // Which of XtransceiverCommGame_NextFace's orders the faces come up in, and where in it
    u8 faceOrder;
    u8 faceOrderPosition;
    XtransceiverCommGameBalloon *balloons[4];
    u8 pumps[4];
    u8 stages[4];
    u8 wobbleCooldown;
    u8 rightPuff;
    u8 leftPuff;
    u16 pumpSequence;
    // In seconds
    u16 timeLeft;
    u32 lastTick;
    BmpWindow *timeWindow;
    BmpWindow *titleWindow;
    BOOL titlePending;
    BmpWindow *infoWindow;
    BOOL infoPending;
    u16 introFrame;
    TCBManager *playerTcbManager;
    void *playerTcbBuffer;
    XtransceiverCommGamePlayer *players[4];
    // Whether the scores slide out and back in their new order
    BOOL sorting;
    XtransceiverCommGameShot *shots[4];
    void *paletteFile;
    NNSG2dPaletteData *palette;
    u8 paletteFrame;
    u16 resultTimer;
    BmpWindow *messageWindow;
    BOOL messagePending;
    u16 exitWait;
    u16 menuFrame;
    AppTaskMenuResource *menuResource;
    AppTaskMenu *menu;
    AppTaskMenu *yesNoMenu;
    // What the others said in the menu to play again: the host sees a child quit, the children see the host quit,
    // everyone join and the game start again
    BOOL childQuit;
    BOOL hostQuit;
    BOOL allJoined;
    BOOL replayStarted;
    u8 joinedMask;
    u8 readyMask;
    u32 seed;
    // The host's frame, which every machine moves the game by
    u16 frame;
    BOOL frameReceived;
    BOOL playing;
    u16 hostFrame;
    s16 spawnWait;
    u8 spawnNow;
    int scores[4];
    BOOL g3dActive;
    u32 unk524;
    // The palettes, characters and cells of the sub screen, then the main screen
    u32 cellActorResource[6];
    CellActorUnit *cellActorUnit;
    CellActor *introActors[3];
    CellActor *targetSigns[2];
    CellActor *scoreFrame;
    CellActor *hurrySign;
    CellActor *pump;
    CellActor *pumpBase;
    CellActor *pumpAir;
    CellActor *startSign;
    CellActor *rightPuffs[3];
    CellActor *leftPuffs[3];
    CellActor *resultFrame;
    CellActor *crown;
    CellActor *crownSparkles[6];
    CellActor *windowBursts[2];
    CellActor *windowFlashes[2];
    CellActor *windowBanner;
    CellActor *windowGlow;
    CellActor *rankSign;
    CellActor *tryAgainSign;
    G3DManager *g3d;
    u16 scenes[5];
    G3DCamera *camera;
    TCB *vblankTcb;
};

static BOOL XtransceiverCommGame_AreAllJoined(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static BOOL XtransceiverCommGame_AreAllReady(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static void XtransceiverCommGame_InitPlay(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static void XtransceiverCommGame_FreePlay(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static void XtransceiverCommGame_Abort(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static BOOL XtransceiverCommGame_UpdatePlay(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static void XtransceiverCommGame_InitCommon(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static void XtransceiverCommGame_InitTargets(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static void XtransceiverCommGame_InitBalloons(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static BOOL XtransceiverCommGame_UpdateIntro(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static void XtransceiverCommGame_StartTargets(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static void XtransceiverCommGame_StartBalloons(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static BOOL XtransceiverCommGame_UpdateTargets(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static BOOL XtransceiverCommGame_UpdateBalloonStart(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static BOOL XtransceiverCommGame_UpdateBalloons(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static void XtransceiverCommGame_InitResults(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static BOOL XtransceiverCommGame_UpdateResults(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static void XtransceiverCommGame_FreeCommon(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static void XtransceiverCommGame_FreeTargets(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static void XtransceiverCommGame_FreeBalloons(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static BOOL XtransceiverCommGame_CheckError(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static u32 XtransceiverCommGame_Rand(u32 max);
static void XtransceiverCommGame_InitGraphics(XtransceiverCommGame *game, HeapID heapId);
static void XtransceiverCommGame_FreeGraphics(XtransceiverCommGame *game);
static void XtransceiverCommGame_DrawTargets3D(XtransceiverCommGame *game);
static void XtransceiverCommGame_Draw3D(XtransceiverCommGame *game);
static void XtransceiverCommGame_VBlank(TCB *tcb, void *data);
static void XtransceiverCommGame_DeleteActor(CellActor *actor);
static void XtransceiverCommGame_InitBGs(XtransceiverCommGame *game, HeapID heapId);
static void XtransceiverCommGame_FreeBGs(XtransceiverCommGame *game);
static void XtransceiverCommGame_InitBG(const BGSetup *setup, u8 bg, u8 mode);
static void XtransceiverCommGame_Init3D(XtransceiverCommGame *game, HeapID heapId);
static void XtransceiverCommGame_Free3D(XtransceiverCommGame *game);
static void XtransceiverCommGame_LoadTargetResources(XtransceiverCommGame *game, HeapID heapId, ArcTool *arc);
static void XtransceiverCommGame_FreeTargetResources(XtransceiverCommGame *game);
static void XtransceiverCommGame_LoadBalloonResources(XtransceiverCommGame *game, HeapID heapId, ArcTool *arc);
static void XtransceiverCommGame_FreeBalloonResources(XtransceiverCommGame *game);
static void XtransceiverCommGame_LoadResultScenes(XtransceiverCommGame *game, HeapID heapId);
static void XtransceiverCommGame_PrintMessage(CommXtransceiverWork *sys, XtransceiverCommGame *game, u32 messageId);
static void XtransceiverCommGame_DrawTimeBar(XtransceiverCommGame *game);
static BOOL XtransceiverCommGame_CheckQuit(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static AppTaskMenu *XtransceiverCommGame_CreateReplayMenu(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static AppTaskMenu *XtransceiverCommGame_CreateCancelMenu(CommXtransceiverWork *sys, XtransceiverCommGame *game);
static void XtransceiverCommGame_LaunchTarget(XtransceiverCommGame *game, XtransceiverCommGameTarget *target,
                                              u16 scene);
static BOOL XtransceiverCommGame_AreTargetsGone(XtransceiverCommGame *game);
static u8 XtransceiverCommGame_NextFace(XtransceiverCommGame *game);
static BOOL XtransceiverCommGame_FindFreeTarget(XtransceiverCommGame *game, u8 *index);
static void XtransceiverCommGame_TargetTask(TCB *tcb, void *data);
static void XtransceiverCommGame_BalloonTask(TCB *tcb, void *data);
static void XtransceiverCommGame_ShotTask(TCB *tcb, void *data);
static BOOL XtransceiverCommGame_FindTouchedTarget(XtransceiverCommGame *game, u16 frame, int x, int y, u16 *index);
static void XtransceiverCommGame_SeparateTargets(XtransceiverCommGame *game);
static void XtransceiverCommGame_Separate(fx32 *x0, fx32 *y0, fx32 *x1, fx32 *y1, fx32 minDistance, u8 mode);
static void XtransceiverCommGame_DrawResults3D(XtransceiverCommGame *game);
static XtransceiverCommGamePlayer *XtransceiverCommGamePlayer_Create(CommXtransceiverWork *sys,
                                                                     XtransceiverCommGame *game, u8 netId, u8 pos);
static XtransceiverCommGamePlayer *XtransceiverCommGamePlayer_CreateAbsent(CommXtransceiverWork *sys,
                                                                           XtransceiverCommGame *game, u8 netId);
static void XtransceiverCommGamePlayer_Delete(XtransceiverCommGamePlayer *player);
static void XtransceiverCommGame_UpdatePlayers(XtransceiverCommGame *game);
static void XtransceiverCommGamePlayer_Show(CommXtransceiverWork *sys, XtransceiverCommGamePlayer *player);
#ifdef BUGFIX
static void XtransceiverCommGame_SetScore(XtransceiverCommGame *game, u8 netId, u16 score);
#else
static void XtransceiverCommGame_SetScore(XtransceiverCommGame *game, u8 netId, u8 score);
#endif
static void XtransceiverCommGame_StartSort(XtransceiverCommGame *game, BOOL hurry);
static void XtransceiverCommGame_Rank(XtransceiverCommGame *game);
static BOOL XtransceiverCommGamePlayer_Slide(XtransceiverCommGamePlayer *player, int dx);
static void XtransceiverCommGamePlayer_PlaceAtRank(XtransceiverCommGamePlayer *player);
static void XtransceiverCommGamePlayer_Task(TCB *tcb, void *data);
static void XtransceiverCommGamePlayer_InitResult(CommXtransceiverWork *sys, XtransceiverCommGamePlayer *player);
static void XtransceiverCommGamePlayer_ResultTask(TCB *tcb, void *data);

static MATHRandContext32 sXtransceiverCommGameRand;

// The tables down to sHitSizes are declared in the order that gives the game's .rodata and .data: MWCC lays them
// out sorted by size, and where each is declared decides the order of those of equal size, which puts some
// numbered ones out of order
static const G3DSceneAnimationSetup sFaceAnimations[] = { { 3, 0 }, { 4, 0 }, { 5, 0 } };

static const G3DSceneResourceSetup sFaceResources3[] = { { 233, 33, 0 }, { 233, 33, 0 }, { 233, 33, 0 },
                                                         { 233, 47, 0 }, { 233, 58, 0 }, { 233, 48, 0 } };
static const G3DSceneResourceSetup sFaceResources0[] = { { 233, 30, 0 }, { 233, 30, 0 }, { 233, 30, 0 },
                                                         { 233, 44, 0 }, { 233, 55, 0 }, { 233, 48, 0 } };
static const G3DSceneResourceSetup sFaceResources1[] = { { 233, 31, 0 }, { 233, 31, 0 }, { 233, 31, 0 },
                                                         { 233, 45, 0 }, { 233, 56, 0 }, { 233, 48, 0 } };
static const G3DSceneResourceSetup sFaceResources2[] = { { 233, 32, 0 }, { 233, 32, 0 }, { 233, 32, 0 },
                                                         { 233, 46, 0 }, { 233, 57, 0 }, { 233, 48, 0 } };

static const G3DSceneActorSetup sFaceActors[] = {
    { 0, 0, 0, 0, sFaceAnimations, NELEMS(sFaceAnimations) },
    { 1, 0, 1, 0, sFaceAnimations, NELEMS(sFaceAnimations) },
    { 2, 0, 2, 0, sFaceAnimations, NELEMS(sFaceAnimations) },
};

static const G3DSceneAnimationSetup sTargetAnimations6[] = { { 7, 0 }, { 8, 0 } };
static const G3DSceneAnimationSetup sTargetAnimations3[] = { { 4, 0 }, { 5, 0 } };
static const G3DSceneAnimationSetup sTargetAnimations0[] = { { 1, 0 }, { 2, 0 } };
static const G3DSceneAnimationSetup sTargetAnimations9[] = { { 10, 0 }, { 11, 0 } };

static const G3DSceneActorSetup sTargetActors[] = {
    { 0, 0, 0, 0, sTargetAnimations0, NELEMS(sTargetAnimations0) },
    { 3, 0, 3, 0, sTargetAnimations3, NELEMS(sTargetAnimations3) },
    { 6, 0, 6, 0, sTargetAnimations6, NELEMS(sTargetAnimations6) },
    { 9, 0, 9, 0, sTargetAnimations9, NELEMS(sTargetAnimations9) },
};

static const G3DSceneResourceSetup sTargetResources[] = {
    { 233, 41, 0 }, { 233, 52, 0 }, { 233, 61, 0 }, { 233, 42, 0 }, { 233, 53, 0 }, { 233, 62, 0 },
    { 233, 39, 0 }, { 233, 50, 0 }, { 233, 59, 0 }, { 233, 40, 0 }, { 233, 51, 0 }, { 233, 60, 0 },
};

static const G3DSceneSetup sTargetScenes[] = {
    { sFaceResources0, NELEMS(sFaceResources0), sFaceActors, NELEMS(sFaceActors) },
    { sFaceResources1, NELEMS(sFaceResources1), sFaceActors, NELEMS(sFaceActors) },
    { sFaceResources2, NELEMS(sFaceResources2), sFaceActors, NELEMS(sFaceActors) },
    { sFaceResources3, NELEMS(sFaceResources3), sFaceActors, NELEMS(sFaceActors) },
    { sTargetResources, NELEMS(sTargetResources), sTargetActors, NELEMS(sTargetActors) },
};

// How many pumps a balloon takes to reach each stage after the first
static const u8 sPumpThresholds[] = { 10, 20, 30 };

// Where each member's results go on the top screen, by their place in the call
static const u8 sResultPositions[4][2] = { { 32, 176 }, { 96, 176 }, { 160, 176 }, { 224, 176 } };

// Where each member's score goes on the sub screen during the game, by their rank
static const u8 sPlayerPositions[4][2] = { { 112, 25 }, { 120, 59 }, { 128, 93 }, { 136, 127 } };

static const G3DSceneAnimationSetup sBalloonPopAnimations[] = { { 1, 0 }, { 2, 0 } };

static const G3DSceneActorSetup sBalloonPopActors[] = {
    { 0, 0, 0, 0, sBalloonPopAnimations, NELEMS(sBalloonPopAnimations) },
};

static const G3DSceneResourceSetup sBalloonResources0[] = { { 233, 34, 0 }, { 233, 34, 0 }, { 233, 34, 0 } };
static const G3DSceneResourceSetup sBalloonResources1[] = { { 233, 35, 0 }, { 233, 35, 0 }, { 233, 35, 0 } };
static const G3DSceneResourceSetup sBalloonResources2[] = { { 233, 36, 0 }, { 233, 36, 0 }, { 233, 36, 0 } };
static const G3DSceneResourceSetup sBalloonResources3[] = { { 233, 37, 0 }, { 233, 37, 0 }, { 233, 37, 0 } };

static const G3DSceneActorSetup sBalloonActors[] = {
    { 0, 0, 0, 0, NULL, 0 },
    { 1, 0, 1, 0, NULL, 0 },
    { 2, 0, 2, 0, NULL, 0 },
};

static const G3DSceneResourceSetup sBalloonPopResources[] = { { 233, 43, 0 }, { 233, 54, 0 }, { 233, 63, 0 } };

static const G3DSceneSetup sBalloonScenes[] = {
    { sBalloonResources0, NELEMS(sBalloonResources0), sBalloonActors, NELEMS(sBalloonActors) },
    { sBalloonResources1, NELEMS(sBalloonResources1), sBalloonActors, NELEMS(sBalloonActors) },
    { sBalloonResources2, NELEMS(sBalloonResources2), sBalloonActors, NELEMS(sBalloonActors) },
    { sBalloonResources3, NELEMS(sBalloonResources3), sBalloonActors, NELEMS(sBalloonActors) },
    { sBalloonPopResources, NELEMS(sBalloonPopResources), sBalloonPopActors, NELEMS(sBalloonPopActors) },
};

static const G3DSceneResourceSetup sResultPopResources[] = { { 233, 38, 0 }, { 233, 49, 0 } };

static const G3DSceneAnimationSetup sResultPopAnimations[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sResultAnimations[] = { { 2, 0 }, { 3, 0 } };

static const G3DSceneActorSetup sResultActors[] = {
    { 0, 0, 0, 0, sResultAnimations, NELEMS(sResultAnimations) },
    { 1, 0, 1, 0, sResultAnimations, NELEMS(sResultAnimations) },
};

static const G3DSceneActorSetup sResultPopActors[] = {
    { 0, 0, 0, 0, sResultPopAnimations, NELEMS(sResultPopAnimations) },
};

static const G3DSceneResourceSetup sResultResources0[] = {
    { 233, 30, 0 }, { 233, 30, 0 }, { 233, 44, 0 }, { 233, 55, 0 }
};
static const G3DSceneResourceSetup sResultResources3[] = {
    { 233, 33, 0 }, { 233, 33, 0 }, { 233, 47, 0 }, { 233, 58, 0 }
};
static const G3DSceneResourceSetup sResultResources1[] = {
    { 233, 31, 0 }, { 233, 31, 0 }, { 233, 45, 0 }, { 233, 56, 0 }
};
static const G3DSceneResourceSetup sResultResources2[] = {
    { 233, 32, 0 }, { 233, 32, 0 }, { 233, 46, 0 }, { 233, 57, 0 }
};

static const G3DSceneSetup sResultScenes[] = {
    { sResultResources0, NELEMS(sResultResources0), sResultActors, NELEMS(sResultActors) },
    { sResultResources1, NELEMS(sResultResources1), sResultActors, NELEMS(sResultActors) },
    { sResultResources2, NELEMS(sResultResources2), sResultActors, NELEMS(sResultActors) },
    { sResultResources3, NELEMS(sResultResources3), sResultActors, NELEMS(sResultActors) },
    { sResultPopResources, NELEMS(sResultPopResources), sResultPopActors, NELEMS(sResultPopActors) },
};

// How high the results' puffs rise, by rank
static fx32 sShotTopYs[] = { FX32_CONST(60), FX32_CONST(30), 0, FX32_CONST(-30) };

static const BGSetup sXtransceiverCommGameBG1Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x0000),
    GX_BG_CHARBASE(0x04000),
    0x8000,
    GX_BG_EXTPLTT_23,
    3,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup sXtransceiverCommGameBG2Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x1000),
    GX_BG_CHARBASE(0x0c000),
    0x8000,
    GX_BG_EXTPLTT_23,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup sXtransceiverCommGameBG3Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x2800),
    GX_BG_CHARBASE(0x10000),
    0x8000,
    GX_BG_EXTPLTT_23,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup sXtransceiverCommGameBG5Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x1000),
    GX_BG_CHARBASE(0x0c000),
    0x8000,
    GX_BG_EXTPLTT_23,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup sXtransceiverCommGameBG4Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x0000),
    GX_BG_CHARBASE(0x04000),
    0x8000,
    GX_BG_EXTPLTT_23,
    3,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup sXtransceiverCommGameBG6Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x2000),
    GX_BG_CHARBASE(0x10000),
    0x8000,
    GX_BG_EXTPLTT_23,
    1,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup sXtransceiverCommGameBG7Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x3000),
    GX_BG_CHARBASE(0x14000),
    0x8000,
    GX_BG_EXTPLTT_23,
    2,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

// The width and height of the targets that a touch hits, by their depth
static const u8 sHitSizes[3][2] = { { 15, 23 }, { 18, 28 }, { 26, 39 } };

XtransceiverCommGame *XtransceiverCommGame_Create(CommXtransceiverWork *sys, HeapID heapId) {
    XtransceiverCommGame *game = GFL_HeapAllocate(heapId, sizeof(XtransceiverCommGame), TRUE, "ctvt_game.c", 697);

    game->heapId = heapId;
    game->records = GameData_GetRecords(CommXtransceiver_GetParam(sys)->gameData);
    return game;
}

void XtransceiverCommGame_Delete(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    GFL_HeapFree(game);
}

void XtransceiverCommGame_Enter(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    HeapID heapId = game->heapId;
    u8 selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    XtransceiverCommComm *comm = CommXtransceiver_GetComm(sys);
    u8 memberCount = GFL_NetGetNegotiatedCount();
    u8 slot = 0;
    u8 netId;
    u8 i;
    u8 j;
    u32 fileId;
    u32 files[4] = { 9, 12, 15, 18 };

    for (i = 0; i < 3; i++) {
        MI_CpuFill8(&game->members[i], 0, sizeof(XtransceiverCommGameMember));
    }
    for (netId = 0; netId < 4; netId++) {
        if (selfNetId == netId) {
            continue;
        }
        game->members[slot].hasCamera = XtransceiverCommComm_HasMemberCamera(sys, comm, netId);
        game->members[slot].canExchangePhotos = XtransceiverCommComm_CanMemberExchangePhotos(sys, comm, netId);
        game->members[slot].netId = netId;
        if (game->members[slot].hasCamera == TRUE && !canPlayerExchangePhotos()) {
            for (i = 0; i < 3; i++) {
                game->members[slot].pictures[i] = allocConfigDSSoftwareFeature(heapId, 0x2000, "ctvt_game.c", 773);
            }
        } else {
            fileId = files[XtransceiverCommComm_GetGameCharacter(sys, comm, netId)];
            for (i = 0; i < 3; i++) {
                game->members[slot].pictures[i] =
                    GFL_ArcSystemReadHeapNewLZ(ARCID_CTVT_GAME_CAM, i + fileId, FALSE, heapId);
            }
        }
        slot++;
    }
    {
        BOOL cameraEnabled = CommXtransceiver_IsCameraEnabled();
        CameraSystem *cameraSystem = XtransceiverCommCamera_GetCameraSystem(sys, CommXtransceiver_GetCamera(sys));
        u8 character = XtransceiverCommComm_GetGameCharacter(sys, comm, selfNetId);

        game->cam = XtransceiverCommGameCamera_Create(heapId, cameraEnabled, XtransceiverCommGame_GetType(game),
                                                      character, game->members, cameraSystem);
    }
    game->state = XTRANSCEIVER_COMM_GAME_STATE_START_CAMERA;
    game->replay = FALSE;
    CommXtransceiver_HideSlotMarker(sys);
    GFL_NetSetIconScreen(TRUE, heapId);
}

void XtransceiverCommGame_Leave(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    u8 i;
    u8 j;

    PrintQueue_Clear(CommXtransceiver_GetPrintQueue(sys));
    XtransceiverCommGameCamera_Delete(game->cam);
    for (i = 0; i < 3; i++) {
        if (game->members[i].hasCamera == TRUE && !canPlayerExchangePhotos()) {
            for (j = 0; j < 3; j++) {
                GFL_NetFreeAligned32(game->members[i].pictures[j]);
            }
        } else {
            for (j = 0; j < 3; j++) {
                GFL_HeapFree(game->members[i].pictures[j]);
            }
        }
    }
    if (CommXtransceiver_GetNextMode(sys) == COMM_XTRANSCEIVER_MODE_EXIT_ERROR) {
        XtransceiverCommGame_Abort(sys, game);
    }
}

int XtransceiverCommGame_Main(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    HeapID heapId = game->heapId;

    switch (game->state) {
    case XTRANSCEIVER_COMM_GAME_STATE_FADE_OUT_EXIT:
        CommXtransceiver_GetCamera(sys);
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, heapId);
        game->state = XTRANSCEIVER_COMM_GAME_STATE_EXIT;
        break;
    case XTRANSCEIVER_COMM_GAME_STATE_EXIT:
        if (GFL_WipeIsFinished() == TRUE) {
            return COMM_XTRANSCEIVER_MODE_EXIT;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_STATE_START_CAMERA:
        game->cameraTask = XtransceiverCommGameCamera_StartTask(game->cam, heapId);
        game->state = XTRANSCEIVER_COMM_GAME_STATE_CAMERA;
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, heapId);
        break;
    case XTRANSCEIVER_COMM_GAME_STATE_CAMERA:
        if (GFL_WipeIsFinished() == TRUE) {
            if (!XtransceiverCommGame_CheckError(sys, game)) {
                switch (XtransceiverCommGameCamera_UpdateTask(game->cameraTask)) {
                case XTRANSCEIVER_COMM_GAME_CAMERA_RUNNING:
                    break;
                case XTRANSCEIVER_COMM_GAME_CAMERA_DONE:
                    game->state = XTRANSCEIVER_COMM_GAME_STATE_FADE_OUT_CAMERA;
                    break;
                case XTRANSCEIVER_COMM_GAME_CAMERA_ERROR:
                    return COMM_XTRANSCEIVER_MODE_EXIT_ERROR;
                }
            } else {
                return COMM_XTRANSCEIVER_MODE_EXIT_ERROR;
            }
        }
        break;
    case XTRANSCEIVER_COMM_GAME_STATE_FADE_OUT_CAMERA:
        game->state = XTRANSCEIVER_COMM_GAME_STATE_FREE_CAMERA;
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, heapId);
        break;
    case XTRANSCEIVER_COMM_GAME_STATE_FREE_CAMERA:
        XtransceiverCommGameCamera_EndTask(game->cameraTask);
        game->state = XTRANSCEIVER_COMM_GAME_STATE_INIT_PLAY;
        break;
    case XTRANSCEIVER_COMM_GAME_STATE_INIT_PLAY:
        if (GFL_WipeIsFinished() == TRUE) {
            XtransceiverCommGame_InitPlay(sys, game);
            game->state = XTRANSCEIVER_COMM_GAME_STATE_PLAY;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_STATE_PLAY:
        if (!XtransceiverCommGame_CheckError(sys, game)) {
            if (XtransceiverCommGame_UpdatePlay(sys, game) == TRUE) {
                game->state = XTRANSCEIVER_COMM_GAME_STATE_FREE_PLAY;
            }
        } else {
            return COMM_XTRANSCEIVER_MODE_EXIT_ERROR;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_STATE_FREE_PLAY:
        XtransceiverCommGame_FreePlay(sys, game);
        if (game->replay == TRUE) {
            game->state = XTRANSCEIVER_COMM_GAME_STATE_INIT_PLAY;
            break;
        }
        return COMM_XTRANSCEIVER_MODE_TALK;
    }
    if (game->messagePending == TRUE) {
        PrintQueue *queue = CommXtransceiver_GetPrintQueue(sys);

        if (!PrintQueue_IsBitmapPending(queue, BmpWindow_GetBitmap(game->messageWindow))) {
            BmpWindow_FlushChar(game->messageWindow);
            BmpWindow_FlushMap(game->messageWindow);
            GFL_BGSystemLoadScript(2);
            game->messagePending = FALSE;
        }
    }
    if (game->titlePending == TRUE) {
        PrintQueue *queue = CommXtransceiver_GetPrintQueue(sys);

        if (!PrintQueue_IsBitmapPending(queue, BmpWindow_GetBitmap(game->titleWindow))) {
            BmpWindow_FlushChar(game->titleWindow);
            BmpWindow_FlushMap(game->titleWindow);
            GFL_BGSystemLoadScript(3);
            game->titlePending = FALSE;
        }
    }
    if (game->infoPending == TRUE) {
        PrintQueue *queue = CommXtransceiver_GetPrintQueue(sys);

        if (!PrintQueue_IsBitmapPending(queue, BmpWindow_GetBitmap(game->infoWindow))) {
            BmpWindow_FlushChar(game->infoWindow);
            BmpWindow_FlushMap(game->infoWindow);
            GFL_BGSystemLoadScript(3);
            game->infoPending = FALSE;
        }
    }
    CellActorSystem_Draw();
    PrintQueue_Main(CommXtransceiver_GetPrintQueue(sys));
    return COMM_XTRANSCEIVER_MODE_GAME;
}

void XtransceiverCommGame_SetType(XtransceiverCommGame *game, int type) {
    game->type = type;
}

int XtransceiverCommGame_GetType(XtransceiverCommGame *game) {
    return game->type;
}

G3DManager *XtransceiverCommGame_GetG3DManager(XtransceiverCommGame *game) {
    return game->g3d;
}

BOOL XtransceiverCommGame_IsPlaying(XtransceiverCommGame *game) {
    return game->playing;
}

void XtransceiverCommGame_SetChildQuit(XtransceiverCommGame *game, BOOL value) {
    game->childQuit = value;
}

void XtransceiverCommGame_SetHostQuit(XtransceiverCommGame *game, BOOL value) {
    game->hostQuit = value;
}

void XtransceiverCommGame_SetAllJoined(XtransceiverCommGame *game, BOOL value) {
    game->allJoined = value;
}

void XtransceiverCommGame_SetReplayStarted(XtransceiverCommGame *game, BOOL value) {
    game->replayStarted = value;
}

void XtransceiverCommGame_SetJoined(XtransceiverCommGame *game, u8 netId) {
    game->joinedMask |= 1 << netId;
}

void XtransceiverCommGame_SetReady(XtransceiverCommGame *game, u8 netId) {
    game->readyMask |= 1 << netId;
}

static BOOL XtransceiverCommGame_AreAllJoined(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    u8 memberCount = CommXtransceiver_GetMemberCount(sys);
    u8 i;
    u8 count = 0;

    for (i = 1; i < 4; i++) {
        if (game->joinedMask & (1 << i)) {
            count++;
        }
    }
    if (memberCount == (u8)(count + 1)) {
        return TRUE;
    }
    return FALSE;
}

static BOOL XtransceiverCommGame_AreAllReady(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    u8 memberCount = CommXtransceiver_GetMemberCount(sys);
    u8 i;
    u8 count = 0;

    for (i = 1; i < 4; i++) {
        if (game->readyMask & (1 << i)) {
            count++;
        }
    }
    if (memberCount == (u8)(count + 1)) {
        return TRUE;
    }
    return FALSE;
}

void XtransceiverCommGame_LoadBalloonPictures(XtransceiverCommGame *game, u8 netId, u8 color) {
    u8 selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    u8 slot = 0;
    u8 i;
    void *src;
    u32 dest;

    for (i = 0; i < color; i++) {
        if (selfNetId != i) {
            slot++;
        }
    }
    for (i = 0; i < 3; i++) {
        u16 count = GFL_G3DManagerGetSceneResourceCount(game->g3d, game->scenes[netId]);
        G3DResource *resource = GFL_G3DManagerGetResource(game->g3d, i + count * netId);

        dest = NNS_GfdGetTexKeyAddr(GFL_G3DResourceGetTexVRAMHandle(resource)) + 0x2000 / 32;
        if (selfNetId == color) {
            src = game->cam->pictures[i];
        } else {
            src = game->members[slot].pictures[i];
        }
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_3D_TEX_VRAM, dest, src, 0x2000);
    }
}

BOOL XtransceiverCommGame_SpawnTarget(XtransceiverCommGame *game, u8 index) {
    u8 i;
    u8 rand;
    u8 scene;

    if (game->targets[index].tcb == NULL) {
        game->targets[index].tcb =
            GFL_TCBManagerAddTask(game->tcbManager, XtransceiverCommGame_TargetTask, &game->targets[index], 0);
        if (game->targets[index].tcb != NULL) {
            scene = XtransceiverCommGame_NextFace(game);
            for (i = 0; i < 10; i++) {
                rand = XtransceiverCommGame_Rand(4);
                if (rand != game->lastColumn) {
                    break;
                }
            }
            game->lastColumn = rand;
            for (i = 0; i < 10; i++) {
                rand = XtransceiverCommGame_Rand(3);
                if (rand != game->lastAngle) {
                    break;
                }
            }
            game->lastAngle = rand;
            game->nextDepth++;
            game->nextDepth %= 3;
            XtransceiverCommGame_LaunchTarget(game, &game->targets[index], game->scenes[scene]);
            game->targets[index].g3d = game->g3d;
            game->targets[index].actor = 0;
            for (i = 0; i < 8; i++) {
                if (i != index && game->targets[index].depth == game->targets[i].depth &&
                    game->targets[i].active == TRUE) {
                    XtransceiverCommGame_Separate(
                        &game->targets[index].srt.translation.x, &game->targets[index].srt.translation.y,
                        &game->targets[i].srt.translation.x, &game->targets[i].srt.translation.y,
                        game->targets[index].srt.scale.x * 0x8c, TRUE);
                }
            }
            return TRUE;
        }
    }
    return FALSE;
}

void XtransceiverCommGame_SetSeed(XtransceiverCommGame *game, u32 seed) {
    game->seed = seed;
}

void XtransceiverCommGame_SetFrame(XtransceiverCommGame *game, u16 frame) {
    game->frame = frame;
    game->frameReceived = TRUE;
}

u16 XtransceiverCommGame_GetFrame(XtransceiverCommGame *game) {
    return game->frame;
}

u16 XtransceiverCommGame_GetHostFrame(XtransceiverCommGame *game) {
    return game->hostFrame;
}

void XtransceiverCommGame_CheckTouch(XtransceiverCommComm *comm, XtransceiverCommGame *game,
                                     const XtransceiverCommGamePacket *packet, int netId) {
    u16 index;

    if (XtransceiverCommGame_FindTouchedTarget(game, packet->frame, packet->touchX, packet->touchY, &index) == TRUE) {
        XtransceiverCommGamePacket reply = { 0 };

        reply.values[netId] = index;
        reply.mask = 1 << netId;
        reply.frame = game->frame;
        XtransceiverCommComm_QueueGamePacket(comm, reply, XTRANSCEIVER_COMM_GAME_PACKET_HITS);
        game->targets[index].hitPending = TRUE;
    }
}

void XtransceiverCommGame_ApplyHits(XtransceiverCommGame *game, const XtransceiverCommGamePacket *packet, u8 mask) {
    u8 selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    u8 i;
    u8 index;

    for (i = 0; i < 4; i++) {
        if (!(mask & (1 << i))) {
            continue;
        }
        index = packet->values[i];
        if (game->targets[index].tcb == NULL) {
            continue;
        }
        if (i == game->targets[index].scene) {
            if (game->timeLeft <= 20) {
                game->scores[i] += 4;
                game->targets[index].hitKind = XTRANSCEIVER_COMM_TARGET_HIT_OWN_HURRY;
            } else {
                game->scores[i] += 2;
                game->targets[index].hitKind = XTRANSCEIVER_COMM_TARGET_HIT_OWN;
            }
            if (game->scores[i] > 999) {
                game->scores[i] = 999;
            }
            if (selfNetId == i) {
                GFL_SoundSEPlay(SEQ_SE_LCG_05);
            }
        } else {
            if (game->timeLeft <= 20) {
                game->scores[i] -= 2;
                game->targets[index].hitKind = XTRANSCEIVER_COMM_TARGET_HIT_OTHER_HURRY;
            } else {
                game->scores[i] -= 1;
                game->targets[index].hitKind = XTRANSCEIVER_COMM_TARGET_HIT_OTHER;
            }
            if (game->scores[i] < 0) {
                game->scores[i] = 0;
            }
            if (selfNetId == i) {
                GFL_SoundSEPlay(SEQ_SE_LCG_02);
            }
        }
        XtransceiverCommGame_SetScore(game, i, game->scores[i]);
        if (i == game->targets[index].scene) {
            game->targets[index].actor = 1;
        } else {
            game->targets[index].actor = 2;
        }
        if (selfNetId == i) {
            game->targets[index].hitAnimating = TRUE;
        }
    }
}

void XtransceiverCommGame_SetScores(XtransceiverCommGame *game, const XtransceiverCommGameData *data) {
    u8 i;

    for (i = 0; i < 4; i++) {
        game->scores[i] = data->data[i];
    }
}

void XtransceiverCommGame_CountPump(XtransceiverCommComm *comm, XtransceiverCommGame *game, BOOL big, int netId) {
    // The pumps that pop a balloon at its last stage, read as an immediate. It is the 30 among the time bar's
    // constants at the head of the file's .rodata; which function holds it is a guess from the value, since
    // XtransceiverCommGame_InitCommon and XtransceiverCommGame_InitResults use 30 too
    static const u8 popPumps = 30;
    BOOL popped = FALSE;
    u8 amount = 1;

    if (big == TRUE) {
        amount = 2;
    }
    if (game->timeLeft <= 20) {
        amount *= 2;
    }
    game->pumps[netId] += amount;
    if (game->stages[netId] < 3) {
        if (game->pumps[netId] >= sPumpThresholds[game->stages[netId]] &&
            !XtransceiverCommGameBalloon_IsBusy(game->balloons[netId])) {
            game->stages[netId]++;
            popped = TRUE;
        }
    } else if (game->pumps[netId] >= popPumps && !XtransceiverCommGameBalloon_IsBusy(game->balloons[netId])) {
        game->pumps[netId] = 0;
        game->stages[netId] = 0;
        popped = TRUE;
    }
    if (popped == TRUE) {
        XtransceiverCommGamePacket packet = { 0 };

        packet.mask = 1 << netId;
        XtransceiverCommComm_QueueGamePacket(comm, packet, XTRANSCEIVER_COMM_GAME_PACKET_GROW_BALLOONS);
    }
}

void XtransceiverCommGame_PumpBalloons(XtransceiverCommGame *game, u8 mask) {
    u8 selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    u8 i;

    for (i = 0; i < 4; i++) {
        if (mask & (1 << i)) {
            BOOL popped = XtransceiverCommGameBalloon_Pump(game->balloons[i]);

            if (popped == TRUE) {
                game->scores[i] += 5;
                if (game->scores[i] > 999) {
                    game->scores[i] = 999;
                }
                XtransceiverCommGame_SetScore(game, i, game->scores[i]);
            }
            if (selfNetId == i) {
                if (popped == TRUE) {
                    GFL_SoundSEPlay(SEQ_SE_LCG_01);
                } else {
                    GFL_SoundSEPlay(SEQ_SE_LCG_09);
                }
            }
        }
    }
}

static void XtransceiverCommGame_InitPlay(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    HeapID heapId = game->heapId;
    ArcTool *arc;
    u8 i;

    XtransceiverCommGame_InitGraphics(game, heapId);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_CTVT_GAME, heapId);
    switch (XtransceiverCommGame_GetType(game)) {
    case XTRANSCEIVER_COMM_GAME_TYPE_TARGETS:
        XtransceiverCommGame_LoadTargetResources(game, heapId, arc);
        break;
    case XTRANSCEIVER_COMM_GAME_TYPE_BALLOONS:
        XtransceiverCommGame_LoadBalloonResources(game, heapId, arc);
        break;
    }
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadNCLRDefault(23, 5, 0, 0x1e0, 0x20, heapId);
    GFL_BGSystemLoadNCLRDefault(23, 5, 4, 0x1e0, 0x20, heapId);
    LoadSystemMessageBox(2, 1, 14, 0, heapId);
    for (i = 0; i < 4; i++) {
        game->shots[i] = NULL;
    }
    for (i = 0; i < 3; i++) {
        game->introActors[i] = NULL;
    }
    for (i = 0; i < 2; i++) {
        game->targetSigns[i] = NULL;
    }
    game->scoreFrame = NULL;
    game->hurrySign = NULL;
    game->pump = NULL;
    game->pumpBase = NULL;
    game->pumpAir = NULL;
    game->startSign = NULL;
    for (i = 0; i < 3; i++) {
        game->rightPuffs[i] = NULL;
        game->leftPuffs[i] = NULL;
    }
    game->resultFrame = NULL;
    game->crown = NULL;
    for (i = 0; i < 6; i++) {
        game->crownSparkles[i] = NULL;
    }
    for (i = 0; i < 2; i++) {
        game->windowBursts[i] = NULL;
        game->windowFlashes[i] = NULL;
    }
    game->windowBanner = NULL;
    game->windowGlow = NULL;
    game->rankSign = NULL;
    game->tryAgainSign = NULL;
    GFL_BGSystemSetBGPriority(0, 2);
    GFL_NetSetIconScreen(TRUE, heapId);
}

static void XtransceiverCommGame_FreePlay(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    switch (XtransceiverCommGame_GetType(game)) {
    case XTRANSCEIVER_COMM_GAME_TYPE_TARGETS:
        XtransceiverCommGame_FreeTargetResources(game);
        break;
    case XTRANSCEIVER_COMM_GAME_TYPE_BALLOONS:
        XtransceiverCommGame_FreeBalloonResources(game);
        break;
    }
    XtransceiverCommGame_FreeGraphics(game);
}

static void XtransceiverCommGame_Abort(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    int type;

    switch (game->state) {
    case XTRANSCEIVER_COMM_GAME_STATE_CAMERA:
    case XTRANSCEIVER_COMM_GAME_STATE_FADE_OUT_CAMERA:
        XtransceiverCommGameCamera_EndTask(game->cameraTask);
        break;
    case XTRANSCEIVER_COMM_GAME_STATE_PLAY:
        type = XtransceiverCommGame_GetType(game);
        XtransceiverCommGame_FreeCommon(sys, game);
        switch (type) {
        case XTRANSCEIVER_COMM_GAME_TYPE_TARGETS:
            XtransceiverCommGame_FreeTargets(sys, game);
            break;
        case XTRANSCEIVER_COMM_GAME_TYPE_BALLOONS:
            XtransceiverCommGame_FreeBalloons(sys, game);
            break;
        }
        XtransceiverCommGame_FreePlay(sys, game);
        break;
    }
}

static inline void XtransceiverCommGame_ClearWindow(BmpWindow *window) {
    BmpWindow_ClearScreen(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
}

static BOOL XtransceiverCommGame_UpdatePlay(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    XtransceiverCommComm *comm;
    u8 selfNetId;
    int type;
    u8 i;

    CommXtransceiver_GetCamera(sys);
    comm = CommXtransceiver_GetComm(sys);
    selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    switch (game->playState) {
    case XTRANSCEIVER_COMM_GAME_PLAY_SEND_SEED:
        if (selfNetId == 0) {
            XtransceiverCommGamePacket packet = { 0 };
            RTCDate date;
            RTCTime time;

            RTC_GetCachedDateTime(&date, &time);
            packet.value = date.year + date.month * 0x100 + date.day * 0x10000 + time.hour * 0x100000 +
                           (time.minute + time.second) * 0x1000000;
            XtransceiverCommComm_QueueGamePacket(comm, packet, XTRANSCEIVER_COMM_GAME_PACKET_SEED);
        }
        game->playState = XTRANSCEIVER_COMM_GAME_PLAY_SYNC_SEED;
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_SYNC_SEED:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 22, 32);
        game->playState = XTRANSCEIVER_COMM_GAME_PLAY_WAIT_SEED;
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_WAIT_SEED:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 22, 32) == TRUE) {
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_INIT;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_INIT:
        type = XtransceiverCommGame_GetType(game);
        XtransceiverCommGame_InitCommon(sys, game);
        switch (type) {
        case XTRANSCEIVER_COMM_GAME_TYPE_TARGETS:
            XtransceiverCommGame_InitTargets(sys, game);
            break;
        case XTRANSCEIVER_COMM_GAME_TYPE_BALLOONS:
            XtransceiverCommGame_InitBalloons(sys, game);
            break;
        }
        GFL_SoundBGMPlay(SEQ_ME_LCG_01, SND_CHANNEL_MASK_ALL);
        game->playState = XTRANSCEIVER_COMM_GAME_PLAY_FADE_IN;
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, game->heapId);
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_FADE_IN:
        if (GFL_WipeIsFinished() == TRUE) {
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_INTRO;
            reg_G2S_DB_BLDCNT = 0;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_INTRO:
        if (XtransceiverCommGame_UpdateIntro(sys, game)) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, game->heapId);
            GFL_SoundBGMStopImmediate();
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_WAIT_INTRO_FADE_OUT;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_WAIT_INTRO_FADE_OUT:
        if (GFL_WipeIsFinished() == TRUE) {
            CellActor_SetVisible(game->scoreFrame, TRUE);
            for (i = 0; i < 4; i++) {
                XtransceiverCommGamePlayer_Show(sys, game->players[i]);
            }
            GFL_BitmapFill(BmpWindow_GetBitmap(game->titleWindow), 0);
            XtransceiverCommGame_ClearWindow(game->titleWindow);
            BmpWindow_ClearFrame(game->infoWindow, 1);
            GFL_BitmapFill(BmpWindow_GetBitmap(game->infoWindow), 0);
            XtransceiverCommGame_ClearWindow(game->infoWindow);
            GFL_BGSystemLoadScript(2);
            GFL_BGSystemSetBGEnabled(7, FALSE);
            XtransceiverCommGame_DrawTimeBar(game);
            switch (XtransceiverCommGame_GetType(game)) {
            case XTRANSCEIVER_COMM_GAME_TYPE_TARGETS:
                XtransceiverCommGame_StartTargets(sys, game);
                break;
            case XTRANSCEIVER_COMM_GAME_TYPE_BALLOONS:
                XtransceiverCommGame_StartBalloons(sys, game);
                break;
            }
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 23, 32);
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_WAIT_SYNC_START;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_WAIT_SYNC_START:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 23, 32) == TRUE) {
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_WAIT_FADE_IN;
            GFL_SoundBGMPlay(SEQ_BGM_LCG_01, SND_CHANNEL_MASK_ALL);
            GFL_BGSystemMoveBG(4, BG_MOVE_SET_Y, 0);
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, game->heapId);
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_WAIT_FADE_IN:
        if (GFL_WipeIsFinished() == TRUE) {
            G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, 1, -8);
            game->playing = TRUE;
            switch (XtransceiverCommGame_GetType(game)) {
            case XTRANSCEIVER_COMM_GAME_TYPE_TARGETS:
                game->playState = XTRANSCEIVER_COMM_GAME_PLAY_TARGETS;
                GFL_SoundSEPlay(SEQ_SE_LCG_03);
                break;
            case XTRANSCEIVER_COMM_GAME_TYPE_BALLOONS:
                game->playState = XTRANSCEIVER_COMM_GAME_PLAY_BALLOON_START;
                CellActor_SetVisible(game->startSign, TRUE);
                CellActor_SetAutoAnim(game->startSign, TRUE);
                CellActor_RestartAnim(game->startSign);
                break;
            }
            RecordAddOne(game->records, 0x81);
            JoinAvenue_RecordActivity(25);
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_TARGETS:
        if (XtransceiverCommGame_UpdateTargets(sys, game)) {
            game->playing = FALSE;
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_TARGETS_END;
            GFL_SoundBGMStopImmediate();
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_TARGETS_END:
        game->frame++;
        XtransceiverCommGame_DrawTargets3D(game);
        if (XtransceiverCommGame_AreTargetsGone(game) == TRUE) {
            if (selfNetId == 0) {
                XtransceiverCommGameData data;

                for (i = 0; i < 4; i++) {
                    data.data[i] = game->scores[i];
                }
                XtransceiverCommComm_QueueGameData(comm, data);
            }
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_SYNC_END;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_BALLOON_START:
        if (XtransceiverCommGame_UpdateBalloonStart(sys, game)) {
            GFL_SoundSEPlay(SEQ_SE_LCG_03);
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_BALLOONS;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_BALLOONS:
        if (XtransceiverCommGame_UpdateBalloons(sys, game)) {
            game->playing = FALSE;
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_SYNC_END;
            GFL_SoundBGMStopImmediate();
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_SYNC_END:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 24, 32);
        game->hostFrame = 0;
        game->playState = XTRANSCEIVER_COMM_GAME_PLAY_WAIT_SYNC_END;
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_WAIT_SYNC_END:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 24, 32) == TRUE) {
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_FADE_OUT;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_FADE_OUT:
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, game->heapId);
        game->playState = XTRANSCEIVER_COMM_GAME_PLAY_WAIT_FADE_OUT;
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_WAIT_FADE_OUT:
        if (GFL_WipeIsFinished() == TRUE) {
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_INIT_RESULTS;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_INIT_RESULTS:
        XtransceiverCommGame_InitResults(sys, game);
        game->playState = XTRANSCEIVER_COMM_GAME_PLAY_FADE_IN_RESULTS;
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_FADE_IN_RESULTS:
        GFL_WipeSet(WIPE_MODE_MAIN, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, game->heapId);
        game->playState = XTRANSCEIVER_COMM_GAME_PLAY_WAIT_FADE_IN_RESULTS;
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_WAIT_FADE_IN_RESULTS:
        if (GFL_WipeIsFinished() == TRUE) {
            GFL_SoundBGMPlay(SEQ_ME_LCG_03, SND_CHANNEL_MASK_ALL);
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_RESULTS;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_RESULTS:
        if (XtransceiverCommGame_UpdateResults(sys, game) == TRUE) {
            RecordAdd(game->records, 0x32, game->players[GFL_NetGetHandleNetId(NetHandle_GetOwn())]->score);
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_ASK_REPLAY;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_ASK_REPLAY:
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, 27, -8);
        LoadSystemMessageBox(2, 1, 14, 0, game->heapId);
        XtransceiverCommGame_PrintMessage(sys, game, 61);
        game->menuResource = AppTaskMenuResource_Create(2, 12, CommXtransceiver_GetFont(sys),
                                                        CommXtransceiver_GetPrintQueue(sys), game->heapId);
        game->menu = XtransceiverCommGame_CreateReplayMenu(sys, game);
        game->replay = FALSE;
        game->exitWait = 0;
        game->menuFrame = 0;
        game->childQuit = FALSE;
        game->hostQuit = FALSE;
        game->allJoined = FALSE;
        game->replayStarted = FALSE;
        game->joinedMask = 0;
        game->readyMask = 0;
        game->playState = XTRANSCEIVER_COMM_GAME_PLAY_REPLAY_MENU;
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_FADE_OUT_MENU:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, game->heapId);
        game->playState = XTRANSCEIVER_COMM_GAME_PLAY_WAIT_FADE_OUT_MENU;
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_WAIT_FADE_OUT_MENU:
        if (GFL_WipeIsFinished() == TRUE) {
            if (game->menu != NULL) {
                AppTaskMenu_Free(game->menu);
            }
            if (game->yesNoMenu != NULL) {
                AppTaskMenu_Free(game->yesNoMenu);
                game->yesNoMenu = NULL;
            }
            if (game->menuResource != NULL) {
                AppTaskMenuResource_Free(game->menuResource);
                game->menuResource = NULL;
            }
            game->messagePending = FALSE;
            BmpWindow_ClearFrame(game->messageWindow, 1);
            GFL_BitmapFill(BmpWindow_GetBitmap(game->messageWindow), 0);
            XtransceiverCommGame_ClearWindow(game->messageWindow);
            GFL_BGSystemLoadScript(2);
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_SYNC_FREE;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_REPLAY_MENU:
        if (!XtransceiverCommGame_CheckQuit(sys, game)) {
            game->menuFrame++;
            AppTaskMenu_Update(game->menu);
            if (AppTaskMenu_IsFlashFinished(game->menu) == TRUE) {
                if (AppTaskMenu_GetCursorPosition(game->menu) == 0) {
                    XtransceiverCommGame_PrintMessage(sys, game, 45);
                    game->yesNoMenu = XtransceiverCommGame_CreateCancelMenu(sys, game);
                    if (selfNetId == 0) {
                        game->playState = XTRANSCEIVER_COMM_GAME_PLAY_HOST_WAIT_JOINED;
                    } else {
                        game->playState = XTRANSCEIVER_COMM_GAME_PLAY_CHILD_WAIT_JOINED;
                    }
                } else {
                    XtransceiverCommGame_PrintMessage(sys, game, 46);
                    game->exitWait = 150;
                    if (selfNetId == 0) {
                        game->playState = XTRANSCEIVER_COMM_GAME_PLAY_HOST_EXIT;
                    } else {
                        game->playState = XTRANSCEIVER_COMM_GAME_PLAY_CHILD_EXIT;
                    }
                }
                AppTaskMenu_Free(game->menu);
                game->menu = NULL;
            } else if (game->menuFrame > 1800) {
                XtransceiverCommGame_PrintMessage(sys, game, 46);
                game->exitWait = 150;
                if (selfNetId == 0) {
                    game->playState = XTRANSCEIVER_COMM_GAME_PLAY_HOST_EXIT;
                } else {
                    game->playState = XTRANSCEIVER_COMM_GAME_PLAY_CHILD_EXIT;
                }
                AppTaskMenu_Free(game->menu);
                game->menu = NULL;
            }
        } else if (selfNetId == 0) {
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_HOST_EXIT;
        } else {
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_CHILD_EXIT;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_HOST_WAIT_JOINED:
        if (!XtransceiverCommGame_CheckQuit(sys, game)) {
            AppTaskMenu_Update(game->yesNoMenu);
            if (AppTaskMenu_IsFlashFinished(game->yesNoMenu) == TRUE) {
                if (AppTaskMenu_GetCursorPosition(game->yesNoMenu) == 0) {
                    XtransceiverCommGame_PrintMessage(sys, game, 46);
                    game->exitWait = 150;
                    game->playState = XTRANSCEIVER_COMM_GAME_PLAY_HOST_EXIT;
                }
                AppTaskMenu_Free(game->yesNoMenu);
                game->yesNoMenu = NULL;
            } else if (!AppTaskMenu_IsDecided(game->yesNoMenu) && XtransceiverCommGame_AreAllJoined(sys, game)) {
                XtransceiverCommComm_QueueGameCommand(sys, CommXtransceiver_GetComm(sys),
                                                      XTRANSCEIVER_COMM_GAME_COMMAND_ALL_JOINED);
                game->playState = XTRANSCEIVER_COMM_GAME_PLAY_HOST_WAIT_READY;
            }
        } else {
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_HOST_EXIT;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_HOST_WAIT_READY:
        if (!XtransceiverCommGame_CheckQuit(sys, game)) {
            if (XtransceiverCommGame_AreAllReady(sys, game)) {
                XtransceiverCommComm_QueueGameCommand(sys, CommXtransceiver_GetComm(sys),
                                                      XTRANSCEIVER_COMM_GAME_COMMAND_REPLAY);
                game->replay = TRUE;
                game->playState = XTRANSCEIVER_COMM_GAME_PLAY_FADE_OUT_MENU;
            }
        } else {
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_HOST_EXIT;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_HOST_EXIT:
        CommXtransceiver_GetComm(sys);
        if (game->exitWait != 0) {
            game->exitWait--;
        }
        if (game->exitWait == 0) {
            XtransceiverCommComm_QueueGameCommand(sys, CommXtransceiver_GetComm(sys),
                                                  XTRANSCEIVER_COMM_GAME_COMMAND_HOST_QUIT);
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_FADE_OUT_MENU;
            if (game->yesNoMenu != NULL) {
                AppTaskMenu_Free(game->yesNoMenu);
                game->yesNoMenu = NULL;
            }
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_CHILD_WAIT_JOINED:
        if (!XtransceiverCommGame_CheckQuit(sys, game)) {
            AppTaskMenu_Update(game->yesNoMenu);
            if (AppTaskMenu_IsFlashFinished(game->yesNoMenu) == TRUE) {
                if (AppTaskMenu_GetCursorPosition(game->yesNoMenu) == 0) {
                    XtransceiverCommGame_PrintMessage(sys, game, 46);
                    game->playState = XTRANSCEIVER_COMM_GAME_PLAY_CHILD_EXIT;
                    game->exitWait = 150;
                }
                AppTaskMenu_Free(game->yesNoMenu);
                game->yesNoMenu = NULL;
            } else if (!AppTaskMenu_IsDecided(game->yesNoMenu)) {
                XtransceiverCommComm_QueueGameCommand(sys, comm, XTRANSCEIVER_COMM_GAME_COMMAND_JOIN);
                if (game->allJoined == TRUE) {
                    game->allJoined = FALSE;
                    game->playState = XTRANSCEIVER_COMM_GAME_PLAY_CHILD_READY;
                }
            }
        } else {
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_CHILD_EXIT;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_CHILD_READY:
        if (!XtransceiverCommGame_CheckQuit(sys, game)) {
            XtransceiverCommComm_QueueGameCommand(sys, comm, XTRANSCEIVER_COMM_GAME_COMMAND_READY);
            if (game->replayStarted == TRUE) {
                game->replay = TRUE;
                game->replayStarted = FALSE;
                game->playState = XTRANSCEIVER_COMM_GAME_PLAY_FADE_OUT_MENU;
            }
        } else {
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_CHILD_EXIT;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_CHILD_EXIT:
        if (game->exitWait != 0) {
            game->exitWait--;
        }
        if (game->exitWait == 0) {
            if (!XtransceiverCommGame_CheckQuit(sys, game)) {
                XtransceiverCommComm_QueueGameCommand(sys, CommXtransceiver_GetComm(sys),
                                                      XTRANSCEIVER_COMM_GAME_COMMAND_CHILD_QUIT);
            } else {
                game->playState = XTRANSCEIVER_COMM_GAME_PLAY_FADE_OUT_MENU;
            }
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_SYNC_FREE:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 25, 32);
        game->playState = XTRANSCEIVER_COMM_GAME_PLAY_WAIT_SYNC_FREE;
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_WAIT_SYNC_FREE:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 25, 32) == TRUE) {
            game->playState = XTRANSCEIVER_COMM_GAME_PLAY_FREE;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PLAY_FREE:
        type = XtransceiverCommGame_GetType(game);
        XtransceiverCommGame_FreeCommon(sys, game);
        switch (type) {
        case XTRANSCEIVER_COMM_GAME_TYPE_TARGETS:
            XtransceiverCommGame_FreeTargets(sys, game);
            break;
        case XTRANSCEIVER_COMM_GAME_TYPE_BALLOONS:
            XtransceiverCommGame_FreeBalloons(sys, game);
            break;
        }
        game->playState = XTRANSCEIVER_COMM_GAME_PLAY_SEND_SEED;
        return TRUE;
    }
    if (game->playState >= XTRANSCEIVER_COMM_GAME_PLAY_RESULTS &&
        game->playState <= XTRANSCEIVER_COMM_GAME_PLAY_WAIT_SYNC_FREE) {
        XtransceiverCommGame_DrawResults3D(game);
    }
    return FALSE;
}

static void XtransceiverCommGame_InitCommon(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    HeapID heapId = game->heapId;
    u8 selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    u8 memberCount = CommXtransceiver_GetMemberCount(sys);
    u8 pos = 0;
    u8 i;
    CellActorSetup setup;

    MATH_InitRand32(&sXtransceiverCommGameRand, game->seed);
    setup.x = 128;
    setup.y = 168;
    setup.sequence = 0;
    setup.bgPriority = 1;
    game->scoreFrame = CellActor_Create(game->cellActorUnit, game->cellActorResource[0], game->cellActorResource[2],
                                        game->cellActorResource[4], &setup, CELL_ACTOR_SURFACE_SUB, heapId);
    CellActor_SetVisible(game->scoreFrame, FALSE);
    setup.x = 128;
    setup.y = 96;
    setup.sequence = 2;
    setup.bgPriority = 1;
    game->hurrySign = CellActor_Create(game->cellActorUnit, game->cellActorResource[0], game->cellActorResource[2],
                                       game->cellActorResource[4], &setup, CELL_ACTOR_SURFACE_SUB, heapId);
    CellActor_SetVisible(game->hurrySign, FALSE);
    game->playerTcbBuffer =
        GFL_HeapAllocate(game->heapId, GFL_TCBManagerCalculationAllocSize(4), FALSE, "ctvt_game.c", 2733);
    game->playerTcbManager = GFL_TCBManagerCreate(4, game->playerTcbBuffer);
    for (i = 0; i < 4; i++) {
        if (GFL_NetIsNegotiated(i) == TRUE) {
            game->players[i] = XtransceiverCommGamePlayer_Create(sys, game, i, pos);
            pos++;
        } else {
            game->players[i] = XtransceiverCommGamePlayer_CreateAbsent(sys, game, i);
        }
        game->players[i]->tcb =
            GFL_TCBManagerAddTask(game->playerTcbManager, XtransceiverCommGamePlayer_Task, game->players[i], 1);
    }
    game->sorting = FALSE;
    game->timeWindow = BmpWindow_CreateDynamic(6, 7, 20, 23, 3, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(game->timeWindow), 0);
    game->titleWindow = BmpWindow_CreateDynamic(3, 8, 0, 16, 4, 15, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(game->titleWindow), 0);
    game->infoWindow = BmpWindow_CreateDynamic(2, 1, 18, 30, 6, 15, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(game->infoWindow), 0);
    game->messageWindow = BmpWindow_CreateDynamic(2, 1, 8, 30, 6, 15, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(game->messageWindow), 0);
    for (i = 0; i < 4; i++) {
        game->scores[i] = 0;
    }
    game->lastColumn = 5;
    game->lastAngle = 4;
    game->nextDepth = 0;
    game->spawnNow = FALSE;
    game->spawnWait = 0;
    game->faceOrder = 0;
    game->faceOrderPosition = 0;
    game->timeLeft = 60;
    game->lastTick = 0;
    game->seed = 0;
    game->frame = 0;
    game->hostFrame = 0;
    game->playing = FALSE;
    game->frameReceived = FALSE;
    game->introFrame = 0;
}

static void XtransceiverCommGame_InitTargets(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    HeapID heapId = game->heapId;
    u8 selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    u8 memberCount = CommXtransceiver_GetMemberCount(sys);
    u8 i;
    Font *font;
    MessageData *messageData;
    PrintQueue *queue;
    StringBuf *str;
    StringBuf *format;
    StringBuf *name;
    WordSet *wordSet;
    u8 width;
    NNSSndHeapHandle soundHeap;
    CellActorSetup setup;
    CellActorSetupEx setupEx;

    for (i = 0; i < 4; i++) {
        XtransceiverCommGame_LoadBalloonPictures(game, i, i);
    }
    GFL_BGSystemLoadNCLRDefault(ARCID_CTVT_GAME, 3, 0, 0, 0x60, heapId);
    GFL_BGSystemLoadNCGRStatic(ARCID_CTVT_GAME, 12, 1, 0, 0, FALSE, heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_CTVT_GAME, 19, 1, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_CTVT_GAME, 7, 4, 0, 0xa0, heapId);
    GFL_BGSystemLoadNCGRStatic(ARCID_CTVT_GAME, 16, 4, 0, 0, FALSE, heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_CTVT_GAME, 23, 4, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadNCGRStatic(ARCID_CTVT_GAME, 17, 7, 0, 0, FALSE, heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_CTVT_GAME, 24, 7, 0, 0, FALSE, heapId);
    GFL_BGSystemSetScriptPaletteNumber(7, 0, 0, 32, 24, 3);
    GFL_BGSystemLoadScript(7);
    GFL_BGSystemLoadNCLRDefault(ARCID_CTVT_GAME, 2, 4, 0x1a0, 0x20, heapId);
    setup.x = 128;
    setup.y = 96;
    setup.priority = 0;
    setup.bgPriority = 1;
    for (i = 0; i < 3; i++) {
        setup.sequence = i + 4;
        setup.priority = i;
        game->introActors[i] =
            CellActor_Create(game->cellActorUnit, game->cellActorResource[0], game->cellActorResource[2],
                             game->cellActorResource[4], &setup, CELL_ACTOR_SURFACE_SUB, heapId);
        CellActor_SetVisible(game->introActors[i], TRUE);
        CellActor_SetAutoAnim(game->introActors[i], TRUE);
    }
    MI_CpuFill8(&setupEx, 0, sizeof(CellActorSetupEx));
    setupEx.base.x = 60;
    setupEx.base.y = 50;
    setupEx.base.sequence = 13;
    setupEx.base.priority = 0;
    setupEx.base.bgPriority = 3;
    setupEx.affineCenter.x = 0;
    setupEx.affineCenter.y = 0;
    setupEx.scaleX = FX32_ONE;
    setupEx.scaleY = FX32_ONE;
    setupEx.rotation = 0;
    setupEx.affineMode = 2;
    game->targetSigns[0] =
        CellActor_CreateEx(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                           game->cellActorResource[5], &setupEx, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetVisible(game->targetSigns[0], FALSE);
    CellActor_SetAutoAnim(game->targetSigns[0], TRUE);
    setupEx.base.x = 200;
    setupEx.base.y = 90;
    setupEx.base.sequence = 14;
    setupEx.base.bgPriority = 3;
    game->targetSigns[1] =
        CellActor_CreateEx(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                           game->cellActorResource[5], &setupEx, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetVisible(game->targetSigns[1], FALSE);
    CellActor_SetAutoAnim(game->targetSigns[1], TRUE);
    game->tcbBuffer = GFL_HeapAllocate(game->heapId, GFL_TCBManagerCalculationAllocSize(8), FALSE, "ctvt_game.c", 2945);
    game->tcbManager = GFL_TCBManagerCreate(8, game->tcbBuffer);
    for (i = 0; i < 8; i++) {
        XtransceiverCommGameTarget_Init(&game->targets[i]);
    }
    font = CommXtransceiver_GetFont(sys);
    messageData = CommXtransceiver_GetMessageData(sys);
    queue = CommXtransceiver_GetPrintQueue(sys);
    str = GFL_MessageDataLoadStringBufferNew(messageData, 64);
    width = GFL_FontGetBlockWidth(str, font, 0);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(game->titleWindow), 64 - width / 2, 12, str, font, 0x440);
    GFL_StringBufFree(str);
    BmpWindow_FlushChar(game->titleWindow);
    BmpWindow_FlushMap(game->titleWindow);
    game->titlePending = TRUE;
    wordSet = GFL_WordSetSystemCreateDefault(game->heapId);
    str = GFL_StringBufCreate(128, game->heapId);
    GFL_BitmapFill(BmpWindow_GetBitmap(game->infoWindow), 15);
    format = GFL_MessageDataLoadStringBufferNew(messageData, 59);
    name = GFL_MessageDataLoadStringBufferNew(messageData, 67 + selfNetId);
    GFL_WordSetSetStringBuffer(wordSet, 0, name, 0, 1, 2);
    GFL_StringBufFree(name);
    GFL_WordSetFormatStringBuffer(wordSet, str, format);
    GFL_StringBufFree(format);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(game->infoWindow), 0, 0, str, font, 0x440);
    GFL_StringBufFree(str);
    GFL_WordSetSystemFree(wordSet);
    BmpWindow_FlushChar(game->infoWindow);
    BmpWindow_FlushMap(game->infoWindow);
    BmpWindow_DrawFrame(game->infoWindow, 1, 1, 14);
    game->infoPending = TRUE;
    soundHeap = GFL_SoundGetHeap();
    NNS_SndHeapSaveState(soundHeap);
    NNS_SndArcLoadGroup(1, soundHeap);
}

static void XtransceiverCommGame_InitBalloons(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    u8 selfNetId;
    HeapID heapId = game->heapId;
    u8 memberCount;

    selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    memberCount = CommXtransceiver_GetMemberCount(sys);
    u8 i;
    u8 pos;
    Font *font;
    MessageData *messageData;
    PrintQueue *queue;
    StringBuf *str;
    u8 width;
    NNSSndHeapHandle soundHeap;
    CellActorSetup setup;

    for (i = 0; i < 4; i++) {
        XtransceiverCommGame_LoadBalloonPictures(game, i, 0);
    }
    GFL_BGSystemLoadNCLRDefault(ARCID_CTVT_GAME, 4, 0, 0, 0xc0, heapId);
    GFL_BGSystemLoadNCGRStatic(ARCID_CTVT_GAME, 13, 1, 0, 0, FALSE, heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_CTVT_GAME, 20, 1, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_CTVT_GAME, 7, 4, 0, 0xa0, heapId);
    GFL_BGSystemLoadNCGRStatic(ARCID_CTVT_GAME, 16, 4, 0, 0, FALSE, heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_CTVT_GAME, 23, 4, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadNCGRStatic(ARCID_CTVT_GAME, 17, 7, 0, 0, FALSE, heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_CTVT_GAME, 24, 7, 0, 0, FALSE, heapId);
    GFL_BGSystemSetScriptPaletteNumber(7, 0, 0, 32, 24, 4);
    GFL_BGSystemLoadScript(7);
    game->paletteFrame = 0;
    game->paletteFile = GFL_G2DIOReadNCLR(ARCID_CTVT_GAME, 7, &game->palette, game->heapId);
    GFL_BGSystemUploadStdPalette(4, (u8 *)game->palette->pRawData + 0x20, 0x20, 0);
    GFL_BGSystemLoadNCLRDefault(ARCID_CTVT_GAME, 2, 4, 0x1a0, 0x20, heapId);
    setup.x = 128;
    setup.y = 96;
    setup.priority = 4;
    setup.bgPriority = 1;
    for (i = 0; i < 3; i++) {
        setup.sequence = i + 7;
        setup.priority = i;
        game->introActors[i] =
            CellActor_Create(game->cellActorUnit, game->cellActorResource[0], game->cellActorResource[2],
                             game->cellActorResource[4], &setup, CELL_ACTOR_SURFACE_SUB, heapId);
        CellActor_SetVisible(game->introActors[i], TRUE);
        CellActor_SetAutoAnim(game->introActors[i], TRUE);
    }
    setup.x = 128;
    setup.y = 96;
    setup.priority = 4;
    setup.bgPriority = 1;
    setup.sequence = 41;
    game->pump = CellActor_Create(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                                  game->cellActorResource[5], &setup, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetVisible(game->pump, FALSE);
    setup.x = 128;
    setup.y = 96;
    setup.priority = 5;
    setup.bgPriority = 1;
    setup.sequence = 38;
    game->pumpBase = CellActor_Create(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                                      game->cellActorResource[5], &setup, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetVisible(game->pumpBase, FALSE);
    setup.x = 128;
    setup.y = 96;
    setup.priority = 6;
    setup.bgPriority = 1;
    setup.sequence = 39;
    game->pumpAir = CellActor_Create(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                                     game->cellActorResource[5], &setup, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetVisible(game->pumpAir, FALSE);
    CellActor_SetAutoAnim(game->pumpAir, TRUE);
    setup.x = 65;
    setup.y = 122;
    setup.priority = 3;
    setup.bgPriority = 1;
    setup.sequence = 47;
    game->startSign = CellActor_Create(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                                       game->cellActorResource[5], &setup, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetVisible(game->startSign, FALSE);
    setup.x = 234;
    setup.y = 170;
    setup.priority = 0;
    setup.bgPriority = 1;
    setup.sequence = 50;
    for (i = 0; i < 3; i++) {
        game->rightPuffs[i] =
            CellActor_Create(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                             game->cellActorResource[5], &setup, CELL_ACTOR_SURFACE_MAIN, heapId);
        CellActor_SetVisible(game->rightPuffs[i], FALSE);
        CellActor_SetAutoAnim(game->rightPuffs[i], TRUE);
    }
    setup.x = 20;
    setup.y = 170;
    setup.sequence = 49;
    for (i = 0; i < 3; i++) {
        game->leftPuffs[i] =
            CellActor_Create(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                             game->cellActorResource[5], &setup, CELL_ACTOR_SURFACE_MAIN, heapId);
        CellActor_SetVisible(game->leftPuffs[i], FALSE);
        CellActor_SetAutoAnim(game->leftPuffs[i], TRUE);
    }
    game->tcbBuffer = GFL_HeapAllocate(game->heapId, GFL_TCBManagerCalculationAllocSize(8), FALSE, "ctvt_game.c", 3214);
    game->tcbManager = GFL_TCBManagerCreate(8, game->tcbBuffer);
    pos = 0;
    for (i = 0; i < 4; i++) {
        if (selfNetId == i) {
            game->balloons[i] = XtransceiverCommGameBalloon_Create(game, i, pos, TRUE, game->heapId);
        } else if (!GFL_NetIsNegotiated(i)) {
            game->balloons[i] = XtransceiverCommGameBalloon_Create(game, i, pos, FALSE, game->heapId);
        } else {
            game->balloons[i] = XtransceiverCommGameBalloon_Create(game, i, pos, TRUE, game->heapId);
            pos++;
        }
        game->balloons[i]->tcb =
            GFL_TCBManagerAddTask(game->tcbManager, XtransceiverCommGame_BalloonTask, game->balloons[i], 1);
    }
    font = CommXtransceiver_GetFont(sys);
    messageData = CommXtransceiver_GetMessageData(sys);
    queue = CommXtransceiver_GetPrintQueue(sys);
    str = GFL_MessageDataLoadStringBufferNew(messageData, 64);
    width = GFL_FontGetBlockWidth(str, font, 0);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(game->titleWindow), 64 - width / 2, 12, str, font, 0x440);
    GFL_StringBufFree(str);
    BmpWindow_FlushChar(game->titleWindow);
    BmpWindow_FlushMap(game->titleWindow);
    game->titlePending = TRUE;
    GFL_BitmapFill(BmpWindow_GetBitmap(game->infoWindow), 15);
    str = GFL_MessageDataLoadStringBufferNew(messageData, 60);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(game->infoWindow), 0, 0, str, font, 0x440);
    GFL_StringBufFree(str);
    BmpWindow_FlushChar(game->infoWindow);
    BmpWindow_FlushMap(game->infoWindow);
    BmpWindow_DrawFrame(game->infoWindow, 1, 1, 14);
    game->infoPending = TRUE;
    MI_CpuFill8(game->pumps, 0, sizeof(game->pumps));
    MI_CpuFill8(game->stages, 0, sizeof(game->stages));
    game->wobbleCooldown = 0;
    game->leftPuff = 0;
    game->rightPuff = 0;
    game->pumpSequence = 41;
    soundHeap = GFL_SoundGetHeap();
    NNS_SndHeapSaveState(soundHeap);
    NNS_SndArcLoadGroup(2, soundHeap);
}

static BOOL XtransceiverCommGame_UpdateIntro(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    u8 frame;

    game->introFrame++;
    if (game->introFrame > 360) {
        return TRUE;
    }
    switch (XtransceiverCommGame_GetType(game)) {
    case XTRANSCEIVER_COMM_GAME_TYPE_TARGETS:
        game->paletteFrame++;
        if (game->paletteFrame % 5 == 0) {
            game->paletteFrame = 0;
            GFL_BGSystemMoveBG(4, BG_MOVE_DOWN, 1);
        }
        break;
    case XTRANSCEIVER_COMM_GAME_TYPE_BALLOONS:
        game->paletteFrame++;
        game->paletteFrame %= 20;
        frame = game->paletteFrame;
        if (frame % 10 == 0) {
            GFL_BGSystemUploadStdPalette(4, (u8 *)game->palette->pRawData + (u8)(frame / 10 + 1) * 0x20, 0x20, 0);
        }
        break;
    }
    return FALSE;
}

static void XtransceiverCommGame_StartTargets(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    u8 i;

    for (i = 0; i < 3; i++) {
        CellActor_SetVisible(game->introActors[i], FALSE);
    }
    for (i = 0; i < 2; i++) {
        CellActor_SetVisible(game->targetSigns[i], TRUE);
        CellActor_RestartAnim(game->targetSigns[i]);
    }
    GFL_BGSystemLoadNCLRDefault(ARCID_CTVT_GAME, 5, 0, 0, 0x20, game->heapId);
    GFL_BGSystemLoadNCGRStatic(ARCID_CTVT_GAME, 14, 1, 0, 0, FALSE, game->heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_CTVT_GAME, 21, 1, 0, 0, FALSE, game->heapId);
}

static void XtransceiverCommGame_StartBalloons(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    u8 i;

    for (i = 0; i < 3; i++) {
        CellActor_SetVisible(game->introActors[i], FALSE);
    }
    CellActor_SetVisible(game->pump, TRUE);
    CellActor_SetAutoAnim(game->pump, TRUE);
    CellActor_SetVisible(game->pumpBase, TRUE);
    CellActor_SetVisible(game->pumpAir, TRUE);
    GFL_BGSystemLoadNCLRDefault(ARCID_CTVT_GAME, 6, 0, 0, 0xe0, game->heapId);
    GFL_BGSystemLoadNCGRStatic(ARCID_CTVT_GAME, 15, 1, 0, 0, FALSE, game->heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_CTVT_GAME, 22, 1, 0, 0, FALSE, game->heapId);
}

static BOOL XtransceiverCommGame_UpdateTargets(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    XtransceiverCommComm *comm = CommXtransceiver_GetComm(sys);
    u8 selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    u32 x;
    u32 y;
    u8 index;

    if (GFL_HIDGetTouchPressedPoint(&x, &y) == TRUE) {
        XtransceiverCommGamePacket packet = { 0 };

        packet.touchX = x;
        packet.touchY = y;
        packet.frame = game->frame;
        XtransceiverCommComm_QueueGamePacket(comm, packet, XTRANSCEIVER_COMM_GAME_PACKET_TOUCH);
    }
    if (!game->frameReceived) {
        return FALSE;
    }
    game->frameReceived = FALSE;
    if (selfNetId == 0) {
        if (game->spawnWait <= 0) {
            game->spawnNow = TRUE;
        }
        if (game->spawnNow == TRUE) {
            index = 0;
            if (XtransceiverCommGame_FindFreeTarget(game, &index) == TRUE) {
                XtransceiverCommGamePacket packet = { 0 };

                packet.target = index;
                XtransceiverCommComm_QueueGamePacket(comm, packet, XTRANSCEIVER_COMM_GAME_PACKET_SPAWN_TARGET);
            }
            game->spawnNow = FALSE;
            game->spawnWait = 15;
        } else {
            game->spawnWait--;
        }
    }
    if (selfNetId == 0) {
        game->hostFrame++;
    }
    if (game->timeLeft != 0) {
        if (game->frame - game->lastTick > 60) {
            game->lastTick = game->frame;
            game->timeLeft--;
            XtransceiverCommGame_DrawTimeBar(game);
        }
        if (game->timeLeft == 0) {
            GFL_SoundSEPlay(SEQ_SE_LCG_04);
            return TRUE;
        }
    }
    if (game->timeLeft == 40 && !game->sorting) {
        game->sorting = TRUE;
        XtransceiverCommGame_StartSort(game, FALSE);
    }
    if (game->timeLeft == 20 && !game->sorting) {
        game->sorting = TRUE;
        XtransceiverCommGame_StartSort(game, TRUE);
    }
    if (game->timeLeft < 20 && !game->sorting) {
        CellActor_SetVisible(game->hurrySign, TRUE);
    }
    if (game->timeLeft == 20) {
        GFL_SoundBGMSetParams(SND_CHANNEL_MASK_ALL, 285, 85, -1);
    }
    XtransceiverCommGame_UpdatePlayers(game);
    XtransceiverCommGame_DrawTargets3D(game);
    return FALSE;
}

static BOOL XtransceiverCommGame_UpdateBalloonStart(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    CellActorPosition pos;

    if (CellActor_GetSequence(game->startSign) == 47) {
        if (!CellActor_IsAnimActive(game->startSign)) {
            CellActor_GetSurfacePosition(game->startSign, &pos, CELL_ACTOR_SURFACE_SUB);
            pos.x += 128;
            CellActor_SetSequence(game->startSign, 48);
            CellActor_SetSurfacePosition(game->startSign, &pos, CELL_ACTOR_SURFACE_SUB);
            CellActor_SetAutoAnim(game->startSign, TRUE);
            CellActor_RestartAnim(game->startSign);
            CellActor_SetSequence(game->pump, 40);
        }
    } else if (CellActor_GetSequence(game->startSign) == 48 && !CellActor_IsAnimActive(game->startSign)) {
        CellActor_SetVisible(game->startSign, FALSE);
        return TRUE;
    }
    XtransceiverCommGame_UpdatePlayers(game);
    return FALSE;
}

static BOOL XtransceiverCommGame_UpdateBalloons(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    // Where the pump's handle is touched: the first four while it is up, the last four while it is down. The first of
    // each, its knob, makes a big pump
    static const TouchRect sPumpRects[] = {
        { 168, 172, 16, 20 },   { 142, 192, 0, 47 },    { 129, 141, 0, 37 },
        { 155, 192, 48, 64 },   { 168, 172, 232, 236 }, { 142, 192, 208, 255 },
        { 155, 192, 192, 207 }, { 129, 144, 217, 255 }, { TOUCH_RECT_END, 0, 0, 0 },
    };
    XtransceiverCommComm *comm = CommXtransceiver_GetComm(sys);
    u8 selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    u16 pullSequence;
    u16 pushSequence;
    u16 idleSequence;
    s32 hit;
    BOOL pumped;
    u8 i;

    if (!game->frameReceived) {
        return FALSE;
    }
    game->frameReceived = FALSE;
    if (game->timeLeft != 0 && game->frame - game->lastTick > 60) {
        game->lastTick = game->frame;
        game->timeLeft--;
        XtransceiverCommGame_DrawTimeBar(game);
    }
    if (game->timeLeft < 20) {
        pullSequence = 44;
        pushSequence = 43;
        idleSequence = 45;
        if (CellActor_GetSequence(game->pump) == 40) {
            game->pumpSequence = 43;
        }
        if (CellActor_GetSequence(game->pump) == 41) {
            game->pumpSequence = 44;
        }
    } else {
        pushSequence = 40;
        pullSequence = 41;
        idleSequence = 42;
    }
    if (XtransceiverCommGameBalloon_IsIdle(game->balloons[selfNetId]) == TRUE && game->timeLeft != 0) {
        pumped = FALSE;
        hit = GFL_HIDGetTouchPressedRect(sPumpRects);
        if (pullSequence == CellActor_GetSequence(game->pump) && hit >= 0 && hit <= 3) {
            pumped = TRUE;
        }
        if (pushSequence == CellActor_GetSequence(game->pump) && hit >= 4 && hit <= 7) {
            pumped = TRUE;
        }
        if (pumped == TRUE) {
            XtransceiverCommGamePacket packet = { 0 };

            if (hit == 0 || hit == 4) {
                XtransceiverCommComm_QueueGamePacket(comm, packet, XTRANSCEIVER_COMM_GAME_PACKET_PUMP_BIG);
                GFL_SoundSEPlay(SEQ_SE_LCG_10);
            } else {
                XtransceiverCommComm_QueueGamePacket(comm, packet, XTRANSCEIVER_COMM_GAME_PACKET_PUMP);
                GFL_SoundSEPlay(SEQ_SE_LCG_11);
            }
            if (game->wobbleCooldown == 0) {
                game->wobbleCooldown = 80;
                XtransceiverCommGameBalloon_Wobble(game->balloons[selfNetId]);
            }
            if (!CellActor_IsAnimActive(game->pumpAir)) {
                CellActor_RestartAnim(game->pumpAir);
                if (!GFL_SoundPlayerIsActive(GFL_SoundSequenceGetPlayerIndex(SEQ_SE_LCG_06))) {
                    GFL_SoundSEPlay(SEQ_SE_LCG_06);
                }
            }
            if (pushSequence == CellActor_GetSequence(game->pump)) {
                game->pumpSequence = pullSequence;
                if (hit == 4) {
                    CellActor_SetVisible(game->rightPuffs[game->rightPuff], TRUE);
                    CellActor_RestartAnim(game->rightPuffs[game->rightPuff]);
                    CellActor_SetPriority(game->rightPuffs[game->rightPuff], 0);
                    CellActor_SetPriority(game->rightPuffs[(game->rightPuff + 1) % 3], 1);
                    CellActor_SetPriority(game->rightPuffs[(game->rightPuff + 2) % 3], 2);
                    game->rightPuff++;
                    if (game->rightPuff >= 3) {
                        game->rightPuff = 0;
                    }
                }
            } else {
                game->pumpSequence = pushSequence;
                if (hit == 0) {
                    CellActor_SetVisible(game->leftPuffs[game->leftPuff], TRUE);
                    CellActor_RestartAnim(game->leftPuffs[game->leftPuff]);
                    CellActor_SetPriority(game->leftPuffs[game->leftPuff], 0);
                    CellActor_SetPriority(game->leftPuffs[(game->leftPuff + 1) % 3], 1);
                    CellActor_SetPriority(game->leftPuffs[(game->leftPuff + 2) % 3], 2);
                    game->leftPuff++;
                    if (game->leftPuff >= 3) {
                        game->leftPuff = 0;
                    }
                }
            }
            CellActor_SetAutoAnim(game->pump, TRUE);
            CellActor_RestartAnim(game->pump);
        }
        if (!CellActor_IsAnimActive(game->pump)) {
            CellActor_SetSequence(game->pump, game->pumpSequence);
            CellActor_StopAnim(game->pump);
        }
    } else {
        CellActor_SetSequence(game->pump, idleSequence);
    }
    if (game->wobbleCooldown != 0) {
        game->wobbleCooldown--;
    }
    if (selfNetId == 0) {
        game->hostFrame++;
    }
    if (game->timeLeft == 0) {
        game->frame++;
        GFL_SoundSEPlay(SEQ_SE_LCG_04);
        for (i = 0; i < 4; i++) {
            game->balloons[i]->active = FALSE;
        }
        XtransceiverCommGame_Draw3D(game);
        if (selfNetId == 0) {
            XtransceiverCommGameData data;

            for (i = 0; i < 4; i++) {
                data.data[i] = game->scores[i];
            }
            XtransceiverCommComm_QueueGameData(comm, data);
        }
        return TRUE;
    }
    if (game->timeLeft == 40 && !game->sorting) {
        game->sorting = TRUE;
        XtransceiverCommGame_StartSort(game, FALSE);
    }
    if (game->timeLeft == 20 && !game->sorting) {
        game->sorting = TRUE;
        XtransceiverCommGame_StartSort(game, TRUE);
    }
    if (game->timeLeft < 20 && !game->sorting) {
        CellActor_SetVisible(game->hurrySign, TRUE);
    }
    if (game->timeLeft == 20) {
        GFL_SoundBGMSetParams(SND_CHANNEL_MASK_ALL, 285, 85, -1);
    }
    XtransceiverCommGame_UpdatePlayers(game);
    XtransceiverCommGame_Draw3D(game);
    return FALSE;
}

static void XtransceiverCommGame_InitResults(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    HeapID heapId = game->heapId;
    int type = XtransceiverCommGame_GetType(game);
    NNSSndHeapHandle soundHeap;
    u8 slot;
    BmpWindow *window;
    u8 selfNetId;
    u8 netId;
    u8 i;
    u8 j;
    u8 picture;
    u32 dest;
    void *src;
    CellActorSetup setup;
    CellActorSetupEx setupEx;

    soundHeap = GFL_SoundGetHeap();
    NNS_SndHeapLoadState(soundHeap, NNS_SndHeapGetCurrentLevel(soundHeap));
    CellActor_SetVisible(game->scoreFrame, FALSE);
    CellActor_SetVisible(game->hurrySign, FALSE);
    window = game->timeWindow;
    BmpWindow_ClearScreen(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
    if (type == XTRANSCEIVER_COMM_GAME_TYPE_TARGETS) {
        for (i = 0; i < 2; i++) {
            CellActor_SetVisible(game->targetSigns[i], FALSE);
        }
    } else if (type == XTRANSCEIVER_COMM_GAME_TYPE_BALLOONS) {
        CellActor_SetVisible(game->pump, FALSE);
        CellActor_SetVisible(game->pumpBase, FALSE);
        CellActor_SetVisible(game->pumpAir, FALSE);
        for (i = 0; i < 3; i++) {
            CellActor_SetVisible(game->rightPuffs[i], FALSE);
            CellActor_SetVisible(game->leftPuffs[i], FALSE);
        }
    }
    for (i = 0; i < 4; i++) {
        game->players[i]->score = game->scores[i];
    }
    for (i = 0; i < 4; i++) {
        XtransceiverCommGamePlayer_InitResult(sys, game->players[i]);
        GFL_TCBSetCallbackFunction(game->players[i]->tcb, XtransceiverCommGamePlayer_ResultTask);
        if (!game->players[i]->absent) {
            game->players[i]->state = 0;
        }
    }
    {
        u8 fileId = XtransceiverCommGame_GetType(game);

        GFL_BGSystemLoadNCLRDefault(ARCID_CTVT_GAME, fileId + 8, 0, 0, 0x80, game->heapId);
    }
    GFL_BGSystemLoadNCGRStatic(ARCID_CTVT_GAME, 18, 1, 0, 0, FALSE, game->heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_CTVT_GAME, 25, 1, 0, 0, FALSE, game->heapId);
    setup.x = 128;
    setup.y = 96;
    setup.priority = 0;
    setup.bgPriority = 1;
    setup.sequence = 3;
    game->resultFrame = CellActor_Create(game->cellActorUnit, game->cellActorResource[0], game->cellActorResource[2],
                                         game->cellActorResource[4], &setup, CELL_ACTOR_SURFACE_SUB, heapId);
    CellActor_SetVisible(game->resultFrame, TRUE);
    setup.priority = 1;
    setup.bgPriority = 3;
    for (i = 0; i < 2; i++) {
        if (type == XTRANSCEIVER_COMM_GAME_TYPE_TARGETS) {
            setup.sequence = i + 24;
        } else if (type == XTRANSCEIVER_COMM_GAME_TYPE_BALLOONS) {
            setup.sequence = 32;
        }
        game->windowFlashes[i] =
            CellActor_Create(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                             game->cellActorResource[5], &setup, CELL_ACTOR_SURFACE_MAIN, heapId);
        CellActor_SetVisible(game->windowFlashes[i], FALSE);
    }
    setup.priority = 2;
    setup.bgPriority = 3;
    setup.sequence = type + 26;
    game->windowBanner = CellActor_Create(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                                          game->cellActorResource[5], &setup, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetVisible(game->windowBanner, FALSE);
    setup.priority = 0;
    setup.bgPriority = 3;
    setup.sequence = type + 28;
    game->windowGlow = CellActor_Create(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                                        game->cellActorResource[5], &setup, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetVisible(game->windowGlow, FALSE);
    setup.priority = 1;
    setup.bgPriority = 1;
    setup.sequence = 33;
    game->rankSign = CellActor_Create(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                                      game->cellActorResource[5], &setup, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetVisible(game->rankSign, FALSE);
    setup.priority = 1;
    setup.bgPriority = 1;
    setup.sequence = 37;
    game->tryAgainSign = CellActor_Create(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                                          game->cellActorResource[5], &setup, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetVisible(game->tryAgainSign, FALSE);
    MI_CpuFill8(&setupEx, 0, sizeof(CellActorSetupEx));
    setupEx.base.x = 128;
    setupEx.base.y = 96;
    setupEx.base.sequence = 15;
    setupEx.base.priority = 1;
    setupEx.base.bgPriority = 1;
    setupEx.affineCenter.x = 0;
    setupEx.affineCenter.y = 0;
    setupEx.scaleX = FX32_ONE;
    setupEx.scaleY = FX32_ONE;
    setupEx.rotation = 0;
    setupEx.affineMode = 2;
    game->crown = CellActor_CreateEx(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                                     game->cellActorResource[5], &setupEx, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetVisible(game->crown, FALSE);
    setupEx.base.x = 59;
    setupEx.base.y = 80;
    setupEx.base.sequence = 16;
    setupEx.base.priority = 2;
    setupEx.base.bgPriority = 1;
    game->crownSparkles[0] =
        CellActor_CreateEx(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                           game->cellActorResource[5], &setupEx, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetVisible(game->crownSparkles[0], FALSE);
    setupEx.base.x = 90;
    setupEx.base.y = 80;
    setupEx.base.sequence = 17;
    setupEx.base.priority = 3;
    setupEx.base.bgPriority = 1;
    game->crownSparkles[1] =
        CellActor_CreateEx(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                           game->cellActorResource[5], &setupEx, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetVisible(game->crownSparkles[1], FALSE);
    setupEx.base.x = 120;
    setupEx.base.y = 80;
    setupEx.base.sequence = 18;
    setupEx.base.priority = 4;
    setupEx.base.bgPriority = 1;
    game->crownSparkles[2] =
        CellActor_CreateEx(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                           game->cellActorResource[5], &setupEx, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetVisible(game->crownSparkles[2], FALSE);
    setupEx.base.x = 150;
    setupEx.base.y = 80;
    setupEx.base.sequence = 19;
    setupEx.base.priority = 5;
    setupEx.base.bgPriority = 1;
    game->crownSparkles[3] =
        CellActor_CreateEx(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                           game->cellActorResource[5], &setupEx, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetVisible(game->crownSparkles[3], FALSE);
    setupEx.base.x = 177;
    setupEx.base.y = 80;
    setupEx.base.sequence = 20;
    setupEx.base.priority = 6;
    setupEx.base.bgPriority = 1;
    game->crownSparkles[4] =
        CellActor_CreateEx(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                           game->cellActorResource[5], &setupEx, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetVisible(game->crownSparkles[4], FALSE);
    setupEx.base.x = 200;
    setupEx.base.y = 80;
    setupEx.base.sequence = 21;
    setupEx.base.priority = 6;
    setupEx.base.bgPriority = 1;
    game->crownSparkles[5] =
        CellActor_CreateEx(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                           game->cellActorResource[5], &setupEx, CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetVisible(game->crownSparkles[5], FALSE);
    setupEx.base.x = 128;
    setupEx.base.y = 96;
    setupEx.base.priority = 3;
    for (i = 0; i < 2; i++) {
        if (type == XTRANSCEIVER_COMM_GAME_TYPE_TARGETS) {
            setupEx.base.sequence = i + 22;
        } else if (type == XTRANSCEIVER_COMM_GAME_TYPE_BALLOONS) {
            setupEx.base.sequence = i + 30;
        }
        game->windowBursts[i] =
            CellActor_CreateEx(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                               game->cellActorResource[5], &setupEx, CELL_ACTOR_SURFACE_MAIN, heapId);
        CellActor_SetVisible(game->windowBursts[i], FALSE);
    }
    {
        u8 ranks[4] = { 1, 1, 1, 1 };

        for (i = 1; i < 4; i++) {
            for (j = 0; j < i; j++) {
                if (game->players[j]->score < game->players[i]->score) {
                    ranks[j]++;
                }
                if (game->players[j]->score > game->players[i]->score) {
                    ranks[i]++;
                }
            }
        }
        for (i = 0; i < 4; i++) {
            game->players[i]->rank = ranks[i];
        }
    }
    for (i = 0; i < 4; i++) {
        if (!game->players[i]->absent) {
            game->shots[i] = XtransceiverCommGameShot_Create(game, game->players[i]->netId, game->players[i]->pos,
                                                             game->players[i]->rank,
                                                             sShotTopYs[game->players[i]->rank - 1], game->heapId);
            game->shots[i]->tcb =
                GFL_TCBManagerAddTask(game->tcbManager, XtransceiverCommGame_ShotTask, game->shots[i], 2);
        }
    }
    selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    for (i = 0; i < 5; i++) {
        GFL_G3DManagerDeleteScene(game->g3d, game->scenes[i]);
    }
    XtransceiverCommGame_LoadResultScenes(game, heapId);
    slot = 0;
    for (netId = 0; netId < 4; netId++) {
        for (j = 0; j < 2; j++) {
            u16 count = GFL_G3DManagerGetSceneResourceCount(game->g3d, game->scenes[netId]);
            G3DResource *resource = GFL_G3DManagerGetResource(game->g3d, j + count * netId);

            NNSGfdTexKey key = GFL_G3DResourceGetTexVRAMHandle(resource);

            picture = 0;
            dest = NNS_GfdGetTexKeyAddr(key) + 0x2000 / 32;
            if (j == 0) {
                picture = 0;
            } else if (j == 1) {
                picture = 2;
            }
            if (selfNetId == netId) {
                src = game->cam->pictures[picture];
            } else {
                src = game->members[slot].pictures[picture];
            }
            NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_3D_TEX_VRAM, dest, src, 0x2000);
        }
        if (selfNetId != netId) {
            slot++;
        }
    }
    game->resultState = XTRANSCEIVER_COMM_GAME_RESULT_SHOW_SCORES;
    game->resultTimer = 0;
}

static BOOL XtransceiverCommGame_UpdateResults(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    u8 selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    u8 memberCount = CommXtransceiver_GetMemberCount(sys);
    u8 i;

    switch (game->resultState) {
    case XTRANSCEIVER_COMM_GAME_RESULT_SHOW_SCORES:
        for (i = 0; i < 4; i++) {
            if (!game->players[i]->absent && !game->shots[i]->active && game->players[i]->state == 0) {
                game->players[i]->state = 1;
            }
        }
        game->resultTimer++;
        if (game->resultTimer > 462) {
            game->resultState = XTRANSCEIVER_COMM_GAME_RESULT_FANFARE;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_RESULT_FANFARE:
        for (i = 0; i < 4; i++) {
            game->players[i]->state = 1;
        }
        if (game->players[selfNetId]->rank == 1) {
            GFL_SoundBGMPlay(SEQ_ME_LCG_02, SND_CHANNEL_MASK_ALL);
        } else {
            GFL_SoundBGMPlay(SEQ_ME_LCG_04, SND_CHANNEL_MASK_ALL);
        }
        game->resultState = XTRANSCEIVER_COMM_GAME_RESULT_RANK;
        break;
    case XTRANSCEIVER_COMM_GAME_RESULT_RANK:
        if (game->players[selfNetId]->rank == 1) {
            CellActor_SetVisible(game->windowBanner, TRUE);
            CellActor_SetVisible(game->windowBursts[0], TRUE);
            CellActor_SetVisible(game->windowBursts[1], TRUE);
            CellActor_SetAutoAnim(game->windowBursts[0], TRUE);
            CellActor_SetAutoAnim(game->windowBursts[1], TRUE);
            CellActor_RestartAnim(game->windowBursts[0]);
            CellActor_RestartAnim(game->windowBursts[1]);
            CellActor_SetVisible(game->windowFlashes[0], TRUE);
            CellActor_SetVisible(game->windowFlashes[1], TRUE);
            CellActor_SetAutoAnim(game->windowFlashes[0], TRUE);
            CellActor_SetAutoAnim(game->windowFlashes[1], TRUE);
            CellActor_RestartAnim(game->windowFlashes[0]);
            CellActor_RestartAnim(game->windowFlashes[1]);
            CellActor_SetVisible(game->windowGlow, TRUE);
            CellActor_SetAutoAnim(game->windowGlow, TRUE);
            CellActor_RestartAnim(game->windowGlow);
            game->resultState = XTRANSCEIVER_COMM_GAME_RESULT_WINDOW_FLASH;
        } else if (game->players[selfNetId]->rank == 2) {
            game->resultState = XTRANSCEIVER_COMM_GAME_RESULT_SECOND;
        } else {
            game->resultState = XTRANSCEIVER_COMM_GAME_RESULT_LOWER;
        }
        CellActor_SetSequence(game->rankSign, game->players[selfNetId]->rank + 32);
        CellActor_SetVisible(game->rankSign, FALSE);
        break;
    case XTRANSCEIVER_COMM_GAME_RESULT_WINDOW_FLASH:
        if (!CellActor_IsAnimActive(game->windowFlashes[0])) {
            CellActor_SetVisible(game->windowFlashes[0], FALSE);
            CellActor_SetVisible(game->windowFlashes[1], FALSE);
            CellActor_SetVisible(game->crown, TRUE);
            CellActor_SetAutoAnim(game->crown, TRUE);
            CellActor_RestartAnim(game->crown);
            game->resultState = XTRANSCEIVER_COMM_GAME_RESULT_CROWN;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_RESULT_SECOND:
        CellActor_SetVisible(game->rankSign, TRUE);
        CellActor_SetAutoAnim(game->rankSign, TRUE);
        CellActor_RestartAnim(game->rankSign);
        game->resultTimer = 0;
        game->resultState = XTRANSCEIVER_COMM_GAME_RESULT_WAIT;
        break;
    case XTRANSCEIVER_COMM_GAME_RESULT_LOWER:
        CellActor_SetVisible(game->rankSign, TRUE);
        CellActor_SetAutoAnim(game->rankSign, TRUE);
        CellActor_RestartAnim(game->rankSign);
        CellActor_SetVisible(game->tryAgainSign, TRUE);
        CellActor_SetAutoAnim(game->tryAgainSign, TRUE);
        CellActor_RestartAnim(game->tryAgainSign);
        game->resultTimer = 0;
        game->resultState = XTRANSCEIVER_COMM_GAME_RESULT_WAIT;
        break;
    case XTRANSCEIVER_COMM_GAME_RESULT_CROWN:
        if (!CellActor_IsAnimActive(game->crown)) {
            CellActor_SetVisible(game->crown, FALSE);
            for (i = 0; i < 6; i++) {
                CellActor_SetVisible(game->crownSparkles[i], TRUE);
                CellActor_SetAutoAnim(game->crownSparkles[i], TRUE);
                CellActor_RestartAnim(game->crownSparkles[i]);
            }
            CellActor_SetVisible(game->rankSign, TRUE);
            CellActor_SetAutoAnim(game->rankSign, TRUE);
            CellActor_RestartAnim(game->rankSign);
            game->resultTimer = 0;
            game->resultState = XTRANSCEIVER_COMM_GAME_RESULT_WAIT;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_RESULT_WAIT:
        game->resultTimer++;
        if (game->resultTimer > 300) {
            game->resultState = XTRANSCEIVER_COMM_GAME_RESULT_DONE;
        }
        break;
    case XTRANSCEIVER_COMM_GAME_RESULT_DONE:
        return TRUE;
    }
    XtransceiverCommGame_UpdatePlayers(game);
    return FALSE;
}

static void XtransceiverCommGame_FreeCommon(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    u8 selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    NNSSndHeapHandle soundHeap = GFL_SoundGetHeap();
    int level = NNS_SndHeapGetCurrentLevel(soundHeap);
    u8 i;

    if (level == 1) {
        NNS_SndHeapLoadState(soundHeap, level);
    }
    for (i = 0; i < 4; i++) {
        if (game->shots[i] != NULL) {
            XtransceiverCommGameShot_Delete(game->shots[i]);
        }
        game->shots[i] = NULL;
    }
    for (i = 0; i < 4; i++) {
        if (game->players[i] != NULL) {
            XtransceiverCommGamePlayer_Delete(game->players[i]);
            game->players[i] = NULL;
        }
    }
    GFL_TCBManagerDelete(game->playerTcbManager);
    if (game->playerTcbManager != NULL) {
        GFL_HeapFree(game->playerTcbManager);
        game->playerTcbManager = NULL;
    }
    if (game->playerTcbBuffer != NULL) {
        GFL_HeapFree(game->playerTcbBuffer);
        game->playerTcbBuffer = NULL;
    }
    GFL_TCBManagerDelete(game->tcbManager);
    if (game->tcbManager != NULL) {
        GFL_HeapFree(game->tcbManager);
        game->tcbManager = NULL;
    }
    if (game->tcbBuffer != NULL) {
        GFL_HeapFree(game->tcbBuffer);
        game->tcbBuffer = NULL;
    }
    for (i = 0; i < 3; i++) {
        XtransceiverCommGame_DeleteActor(game->introActors[i]);
        game->introActors[i] = NULL;
    }
    for (i = 0; i < 2; i++) {
        XtransceiverCommGame_DeleteActor(game->targetSigns[i]);
        game->targetSigns[i] = NULL;
    }
    XtransceiverCommGame_DeleteActor(game->scoreFrame);
    game->scoreFrame = NULL;
    XtransceiverCommGame_DeleteActor(game->hurrySign);
    game->hurrySign = NULL;
    XtransceiverCommGame_DeleteActor(game->pump);
    game->pump = NULL;
    XtransceiverCommGame_DeleteActor(game->pumpBase);
    game->pumpBase = NULL;
    XtransceiverCommGame_DeleteActor(game->pumpAir);
    game->pumpAir = NULL;
    XtransceiverCommGame_DeleteActor(game->startSign);
    game->startSign = NULL;
    for (i = 0; i < 3; i++) {
        XtransceiverCommGame_DeleteActor(game->rightPuffs[i]);
        game->rightPuffs[i] = NULL;
        XtransceiverCommGame_DeleteActor(game->leftPuffs[i]);
        game->leftPuffs[i] = NULL;
    }
    XtransceiverCommGame_DeleteActor(game->resultFrame);
    game->resultFrame = NULL;
    XtransceiverCommGame_DeleteActor(game->crown);
    game->crown = NULL;
    XtransceiverCommGame_DeleteActor(game->windowBanner);
    game->windowBanner = NULL;
    XtransceiverCommGame_DeleteActor(game->rankSign);
    game->rankSign = NULL;
    XtransceiverCommGame_DeleteActor(game->tryAgainSign);
    game->tryAgainSign = NULL;
    for (i = 0; i < 6; i++) {
        XtransceiverCommGame_DeleteActor(game->crownSparkles[i]);
        game->crownSparkles[i] = NULL;
    }
    for (i = 0; i < 2; i++) {
        XtransceiverCommGame_DeleteActor(game->windowFlashes[i]);
    }
    for (i = 0; i < 2; i++) {
        XtransceiverCommGame_DeleteActor(game->windowBursts[i]);
    }
    if (game->timeWindow != NULL) {
        BmpWindow_Free(game->timeWindow);
        game->timeWindow = NULL;
    }
    if (game->titleWindow != NULL) {
        BmpWindow_Free(game->titleWindow);
        game->titleWindow = NULL;
    }
    if (game->infoWindow != NULL) {
        BmpWindow_Free(game->infoWindow);
        game->infoWindow = NULL;
    }
    if (game->messageWindow != NULL) {
        BmpWindow_Free(game->messageWindow);
        game->messageWindow = NULL;
    }
    if (game->menu != NULL) {
        AppTaskMenu_Free(game->menu);
    }
    if (game->yesNoMenu != NULL) {
        AppTaskMenu_Free(game->yesNoMenu);
        game->yesNoMenu = NULL;
    }
    if (game->menuResource != NULL) {
        AppTaskMenuResource_Free(game->menuResource);
        game->menuResource = NULL;
    }
}

static void XtransceiverCommGame_FreeTargets(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    u8 i;

    for (i = 0; i < 8; i++) {
        XtransceiverCommGameTarget_Delete(&game->targets[i]);
    }
}

static void XtransceiverCommGame_FreeBalloons(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    u8 i;

    for (i = 0; i < 4; i++) {
        if (game->balloons[i] != NULL) {
            XtransceiverCommGameBalloon_Delete(game->balloons[i]);
        }
    }
    if (game->paletteFile != NULL) {
        GFL_HeapFree(game->paletteFile);
        game->paletteFile = NULL;
    }
}

static BOOL XtransceiverCommGame_CheckError(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    CommXtransceiver_GetComm(sys);
    if (CommXtransceiver_IsErrorShown(sys) == TRUE) {
        GFL_NetErrorRecordWifi(14);
        return TRUE;
    }
    if (CommXtransceiver_GetMemberCount(sys) <= 1) {
        GFL_NetErrorRecordWifi(14);
        return TRUE;
    }
    return FALSE;
}

static u32 XtransceiverCommGame_Rand(u32 max) {
    return MATH_Rand32(&sXtransceiverCommGameRand, max);
}

static void XtransceiverCommGame_InitGraphics(XtransceiverCommGame *game, HeapID heapId) {
    static const BGSystemVRAMConfig sXtransceiverCommGameVRAMConfig = {
        GX_VRAM_BG_128_A, GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
        GX_VRAM_OBJ_64_E, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
        GX_VRAM_TEX_0_B,  GX_VRAM_TEXPLTT_0_G,     GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
    };
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sXtransceiverCommGameVRAMConfig);
    GFL_BGSystemSetDisplayLayout(0);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    XtransceiverCommGame_InitBGs(game, heapId);
    XtransceiverCommGame_Init3D(game, heapId);
    {
        CellActorSystemSetup setup = gCellActorSystemSetupSplitScreens;

        CellActorSystem_Create(&setup, &sXtransceiverCommGameVRAMConfig, heapId);
    }
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    game->cellActorUnit = CellActorUnit_Create(64, 0, heapId);
    CellActorUnit_UseSystemRenderer(game->cellActorUnit);
    game->vblankTcb = GFL_VBlankTCBAdd(XtransceiverCommGame_VBlank, game, 1);
    game->g3dActive = TRUE;
}

static void XtransceiverCommGame_FreeGraphics(XtransceiverCommGame *game) {
    GFL_TCBRemove(game->vblankTcb);
    CellActorUnit_Delete(game->cellActorUnit);
    CellActorSystem_Delete();
    XtransceiverCommGame_Free3D(game);
    XtransceiverCommGame_FreeBGs(game);
    game->g3dActive = FALSE;
}

static void XtransceiverCommGame_DrawTargets3D(XtransceiverCommGame *game) {
    u8 i;
    int j;
    u16 first;

    if (game->g3dActive) {
        GFL_G3DSystemReset();
        GFL_G3DCameraFlush(game->camera);
        GFL_G3DSystemMtxViewFlush();
        NNS_G3dGlbLightVector(0, 0, 0, FX16_ONE);
        NNS_G3dGlbLightColor(0, GX_RGB(31, 31, 31));
        NNS_G3dGlbMaterialColorDiffAmb(GX_RGB(31, 31, 31), GX_RGB(31, 31, 31), FALSE);
        NNS_G3dGlbMaterialColorSpecEmi(GX_RGB(31, 31, 31), GX_RGB(31, 31, 31), FALSE);
        for (i = 0; i < 4; i++) {
            first = GFL_G3DManagerGetSceneFirstActorIdx(game->g3d, game->scenes[i]);
            for (j = 0; j < 3; j++) {
                G3DActor *actor = GFL_G3DManagerGetActor(game->g3d, first + j);

                GFL_G3DActorStepAnimFrameLoop(actor, 0, FX32_ONE);
                GFL_G3DActorStepAnimFrameLoop(actor, 1, FX32_ONE);
            }
        }
        GFL_TCBManagerUpdate(game->tcbManager);
        XtransceiverCommGame_SeparateTargets(game);
        G3X_SetClearColor(GX_RGB(18, 29, 31), 0, GX_RGB(31, 31, 31), 63, FALSE);
        GFL_G3DSystemRequestSwapBuffers();
    }
}

static void XtransceiverCommGame_Draw3D(XtransceiverCommGame *game) {
    if (game->g3dActive) {
        GFL_G3DSystemReset();
        GFL_G3DCameraFlush(game->camera);
        GFL_G3DSystemMtxViewFlush();
        NNS_G3dGlbLightVector(0, 0, 0, FX16_ONE);
        NNS_G3dGlbLightColor(0, GX_RGB(31, 31, 31));
        NNS_G3dGlbMaterialColorDiffAmb(GX_RGB(31, 31, 31), GX_RGB(31, 31, 31), FALSE);
        NNS_G3dGlbMaterialColorSpecEmi(GX_RGB(31, 31, 31), GX_RGB(31, 31, 31), FALSE);
        GFL_TCBManagerUpdate(game->tcbManager);
        GFL_G3DSystemRequestSwapBuffers();
    }
}

static void XtransceiverCommGame_VBlank(TCB *tcb, void *data) {
    GFL_BGSystemUpdate();
    CellActorSystem_VBlank();
}

static void XtransceiverCommGame_DeleteActor(CellActor *actor) {
    if (actor != NULL) {
        CellActor_Delete(actor);
    }
}

static void XtransceiverCommGame_InitBGs(XtransceiverCommGame *game, HeapID heapId) {
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    {
        BGSystemLCDConfig lcdConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_3D };

        GFL_BGSystemSetLCDConfig(&lcdConfig);
    }
    XtransceiverCommGame_InitBG(&sXtransceiverCommGameBG1Setup, 1, 0);
    XtransceiverCommGame_InitBG(&sXtransceiverCommGameBG2Setup, 2, 0);
    XtransceiverCommGame_InitBG(&sXtransceiverCommGameBG3Setup, 3, 0);
    XtransceiverCommGame_InitBG(&sXtransceiverCommGameBG4Setup, 4, 0);
    XtransceiverCommGame_InitBG(&sXtransceiverCommGameBG5Setup, 5, 0);
    XtransceiverCommGame_InitBG(&sXtransceiverCommGameBG6Setup, 6, 0);
    XtransceiverCommGame_InitBG(&sXtransceiverCommGameBG7Setup, 7, 0);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 1, 0x3f, 0, 16);
    GFL_BGSystemSetBGPriority(0, 2);
    GFL_BGSystemSetBGPriority(2, 0);
    GFL_BGSystemSetBGPriority(1, 3);
    GFL_BGSystemSetBGPriority(3, 0);
    GFL_BGSystemSetBGPriority(4, 3);
    GFL_BGSystemSetBGPriority(5, 0);
    GFL_BGSystemSetBGPriority(6, 1);
    GFL_BGSystemSetBGPriority(7, 2);
    GFL_BGSystemSetBGEnabled(0, TRUE);
    GFL_BGSystemSetBGEnabled(2, TRUE);
    GFL_BGSystemSetBGEnabled(1, TRUE);
    GFL_BGSystemSetBGEnabled(3, TRUE);
    GFL_BGSystemSetBGEnabled(4, TRUE);
    GFL_BGSystemSetBGEnabled(5, TRUE);
    GFL_BGSystemSetBGEnabled(6, TRUE);
    GFL_BGSystemSetBGEnabled(7, TRUE);
}

static void XtransceiverCommGame_FreeBGs(XtransceiverCommGame *game) {
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(3);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(7);
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
}

static void XtransceiverCommGame_InitBG(const BGSetup *setup, u8 bg, u8 mode) {
    GFL_BGSystemCreateBG(bg, setup, mode);
    GFL_BGSystemSetBGEnabled(bg, TRUE);
    GFL_BGSystemClearBG(bg);
    GFL_BGSystemLoadScript(bg);
}

static void XtransceiverCommGame_Init3D(XtransceiverCommGame *game, HeapID heapId) {
    static const VecFx32 sXtransceiverCommGameCameraPosition = { 0, 0, FX32_CONST(250) };
    static const VecFx32 sXtransceiverCommGameCameraTarget = { 0, 0, 0 };
    GFL_G3DSystemCreate(FALSE, 1, FALSE, 1, 0, heapId, NULL);
    GFL_G3DSystemSetSwapBufferParams(0, 0);
    G3X_SetClearColor(GX_RGB(31, 31, 31), 0, GX_RGB(31, 31, 31), 63, FALSE);
    G3X_AlphaBlend(TRUE);
    G3X_EdgeMarking(FALSE);
    G3X_AntiAlias(TRUE);
    G3X_SetFog(FALSE, 0, 0, 0);
    {
        VecFx32 up = { 0, FX32_ONE, 0 };

        game->camera =
            GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, FX_SinIdx(DEG_TO_IDX(20)), FX_CosIdx(DEG_TO_IDX(20)),
                                FX32_CONST(4.0 / 3.0), 0, FX32_ONE, FX32_CONST(1024), 0,
                                &sXtransceiverCommGameCameraPosition, &up, &sXtransceiverCommGameCameraTarget, heapId);
    }
    GFL_G3DCameraFlush(game->camera);
}

static void XtransceiverCommGame_Free3D(XtransceiverCommGame *game) {
    GFL_G3DCameraFree(game->camera);
    GFL_G3DSystemFree();
}

static void XtransceiverCommGame_LoadTargetResources(XtransceiverCommGame *game, HeapID heapId, ArcTool *arc) {
    u8 i;
    u8 scene;
    int j;
    u16 first;
    G3DActor *actor;

    game->cellActorResource[0] = CellActorSystem_LoadPlttEx(arc, 1, CELL_ACTOR_VRAM_SUB, 0, heapId);
    game->cellActorResource[2] = CellActorSystem_LoadChars(arc, 11, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
    game->cellActorResource[4] = CellActorSystem_LoadCellAnims(arc, 27, 29, heapId);
    game->cellActorResource[1] = CellActorSystem_LoadPlttEx(arc, 0, CELL_ACTOR_VRAM_MAIN, 0, heapId);
    game->cellActorResource[3] = CellActorSystem_LoadChars(arc, 10, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
    game->cellActorResource[5] = CellActorSystem_LoadCellAnims(arc, 26, 28, heapId);
    game->g3d = GFL_G3DManagerCreate(36, 16, heapId);
    for (i = 0; i < 5; i++) {
        game->scenes[i] = GFL_G3DManagerNewScene(game->g3d, &sTargetScenes[i]);
    }
    for (i = 0; i < 4; i++) {
        first = GFL_G3DManagerGetSceneFirstActorIdx(game->g3d, game->scenes[i]);
        for (j = 0; j < 3; j++) {
            actor = GFL_G3DManagerGetActor(game->g3d, first + j);
            GFL_G3DActorBindAnim(actor, 0);
            GFL_G3DActorBindAnim(actor, 1);
            GFL_G3DActorBindAnim(actor, 2);
        }
    }
    first = GFL_G3DManagerGetSceneFirstActorIdx(game->g3d, 4);
    for (scene = 0; scene < 4; scene++) {
        actor = GFL_G3DManagerGetActor(game->g3d, first + scene);
        GFL_G3DActorBindAnim(actor, 0);
        GFL_G3DActorBindAnim(actor, 1);
    }
}

static void XtransceiverCommGame_FreeTargetResources(XtransceiverCommGame *game) {
    u8 i;

    for (i = 0; i < 2; i++) {
        CellActorSystem_FreePltt(game->cellActorResource[i]);
    }
    for (i = 2; i < 4; i++) {
        CellActorSystem_FreeChars(game->cellActorResource[i]);
    }
    for (i = 4; i < 6; i++) {
        CellActorSystem_FreeCellAnims(game->cellActorResource[i]);
    }
    for (i = 0; i < 5; i++) {
        GFL_G3DManagerDeleteScene(game->g3d, game->scenes[i]);
    }
    GFL_G3DManagerFree(game->g3d);
}

static void XtransceiverCommGame_LoadBalloonResources(XtransceiverCommGame *game, HeapID heapId, ArcTool *arc) {
    u8 i;
    G3DActor *actor;

    game->cellActorResource[0] = CellActorSystem_LoadPlttEx(arc, 1, CELL_ACTOR_VRAM_SUB, 0, heapId);
    game->cellActorResource[2] = CellActorSystem_LoadChars(arc, 11, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
    game->cellActorResource[4] = CellActorSystem_LoadCellAnims(arc, 27, 29, heapId);
    game->cellActorResource[1] = CellActorSystem_LoadPlttEx(arc, 0, CELL_ACTOR_VRAM_MAIN, 0, heapId);
    game->cellActorResource[3] = CellActorSystem_LoadChars(arc, 10, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
    game->cellActorResource[5] = CellActorSystem_LoadCellAnims(arc, 26, 28, heapId);
    game->g3d = GFL_G3DManagerCreate(36, 16, heapId);
    for (i = 0; i < 5; i++) {
        game->scenes[i] = GFL_G3DManagerNewScene(game->g3d, &sBalloonScenes[i]);
    }
    actor = GFL_G3DManagerGetActor(game->g3d, GFL_G3DManagerGetSceneFirstActorIdx(game->g3d, 4));
    GFL_G3DActorBindAnim(actor, 0);
    GFL_G3DActorBindAnim(actor, 1);
}

static void XtransceiverCommGame_FreeBalloonResources(XtransceiverCommGame *game) {
    u8 i;

    for (i = 0; i < 2; i++) {
        CellActorSystem_FreePltt(game->cellActorResource[i]);
    }
    for (i = 2; i < 4; i++) {
        CellActorSystem_FreeChars(game->cellActorResource[i]);
    }
    for (i = 4; i < 6; i++) {
        CellActorSystem_FreeCellAnims(game->cellActorResource[i]);
    }
    for (i = 0; i < 5; i++) {
        GFL_G3DManagerDeleteScene(game->g3d, game->scenes[i]);
    }
    GFL_G3DManagerFree(game->g3d);
}

static void XtransceiverCommGame_LoadResultScenes(XtransceiverCommGame *game, HeapID heapId) {
    u8 i;
    G3DActor *actor;

    for (i = 0; i < 5; i++) {
        game->scenes[i] = GFL_G3DManagerNewScene(game->g3d, &sResultScenes[i]);
    }
    for (i = 0; i < 4; i++) {
        actor = GFL_G3DManagerGetActor(game->g3d, GFL_G3DManagerGetSceneFirstActorIdx(game->g3d, game->scenes[i]));
        GFL_G3DActorBindAnim(actor, 0);
        GFL_G3DActorBindAnim(actor, 1);
    }
    actor = GFL_G3DManagerGetActor(game->g3d, GFL_G3DManagerGetSceneFirstActorIdx(game->g3d, 4));
    GFL_G3DActorBindAnim(actor, 0);
}

static void XtransceiverCommGame_PrintMessage(CommXtransceiverWork *sys, XtransceiverCommGame *game, u32 messageId) {
    HeapID heapId = CommXtransceiver_GetHeapId(sys);
    Font *font = CommXtransceiver_GetFont(sys);
    MessageData *messageData = CommXtransceiver_GetMessageData(sys);
    PrintQueue *queue = CommXtransceiver_GetPrintQueue(sys);
    WordSet *wordSet = GFL_WordSetSystemCreateDefault(heapId);
    StringBuf *str = GFL_StringBufCreate(128, heapId);
    StringBuf *format;
    StringBuf *name;

    PrintQueue_Clear(queue);
    GFL_BitmapFill(BmpWindow_GetBitmap(game->messageWindow), 15);
    format = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
    name = GFL_MessageDataLoadStringBufferNew(messageData, XtransceiverCommGame_GetType(game) + 62);
    GFL_WordSetSetStringBuffer(wordSet, 0, name, 0, 1, 2);
    GFL_StringBufFree(name);
    GFL_WordSetFormatStringBuffer(wordSet, str, format);
    GFL_StringBufFree(format);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(game->messageWindow), 0, 0, str, font, 0x440);
    GFL_StringBufFree(str);
    GFL_WordSetSystemFree(wordSet);
    BmpWindow_FlushChar(game->messageWindow);
    BmpWindow_FlushMap(game->messageWindow);
    BmpWindow_DrawFrame(game->messageWindow, 1, 1, 14);
    game->messagePending = TRUE;
}

static void XtransceiverCommGame_DrawTimeBar(XtransceiverCommGame *game) {
    // The bar's frame, read as immediates. A function-local static const is emitted even when its reads fold:
    // these four and XtransceiverCommGame_CountPump's 30 are the bytes b1 1e 0c 01 00 at the head of the file's
    // .rodata, in the order these declarations sort to. That they are this call's is inferred from its arguments
    static const u8 barHeight = 12;
    static const u8 barY = 1;
    static const u8 barX = 0;
    static const u8 barWidth = 177;
    GFLBitmap *bitmap = BmpWindow_GetBitmap(game->timeWindow);
    u8 width = game->timeLeft * 3;
    u8 color;

    if (game->timeLeft < 20) {
        color = 1;
    } else if (game->timeLeft < 40) {
        color = 2;
    } else {
        color = 3;
    }
    GFL_BitmapFillArea(bitmap, barX, barY, barWidth, barHeight, 4);
    GFL_BitmapFillArea(bitmap, barX, barY, width, barHeight, color);
    BmpWindow_TransferNow(game->timeWindow);
}

static BOOL XtransceiverCommGame_CheckQuit(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    BOOL cancelled = FALSE;

    if (game->childQuit == TRUE && CommXtransceiver_GetSelfIndex(sys) == 0) {
        cancelled = TRUE;
    }
    if (game->hostQuit == TRUE && CommXtransceiver_GetSelfIndex(sys) != 0) {
        cancelled = TRUE;
    }
    if (cancelled == TRUE) {
        if (game->menu != NULL) {
            AppTaskMenu_Free(game->menu);
            game->menu = NULL;
        }
        if (game->yesNoMenu != NULL) {
            AppTaskMenu_Free(game->yesNoMenu);
            game->yesNoMenu = NULL;
        }
        XtransceiverCommGame_PrintMessage(sys, game, 46);
        game->exitWait = 90;
        game->replay = FALSE;
    }
    return cancelled;
}

static AppTaskMenu *XtransceiverCommGame_CreateReplayMenu(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    AppTaskMenuInit init = { 0 };
    AppTaskMenuItem items[2] = { 0 };
    MessageData *messageData = CommXtransceiver_GetMessageData(sys);
    AppTaskMenu *menu;

    items[0].str = GFL_MessageDataLoadStringBufferNew(messageData, 34);
    items[1].str = GFL_MessageDataLoadStringBufferNew(messageData, 35);
    items[0].color = 0x39e3;
    items[1].color = 0x39e3;
    items[0].type = 0;
    items[1].type = 0;
    init.heapId = game->heapId;
    init.itemCount = 2;
    init.items = items;
    init.x = 24;
    init.y = 15;
    init.width = 8;
    init.height = 3;
    init.positionType = APP_TASKMENU_POSITION_TOP_LEFT;
    menu = AppTaskMenu_Create(&init, game->menuResource);
    GFL_StringBufFree(items[0].str);
    GFL_StringBufFree(items[1].str);
    return menu;
}

static AppTaskMenu *XtransceiverCommGame_CreateCancelMenu(CommXtransceiverWork *sys, XtransceiverCommGame *game) {
    AppTaskMenuInit init = { 0 };
    AppTaskMenuItem items[1] = { 0 };
    AppTaskMenu *menu;

    items[0].str = GFL_MessageDataLoadStringBufferNew(CommXtransceiver_GetMessageData(sys), 65);
    items[0].color = 0x39e3;
    items[0].type = 0;
    init.heapId = game->heapId;
    init.itemCount = 1;
    init.items = items;
    init.positionType = APP_TASKMENU_POSITION_TOP_LEFT;
    init.x = 24;
    init.y = 15;
    init.width = 8;
    init.height = 3;
    menu = AppTaskMenu_Create(&init, game->menuResource);
    GFL_StringBufFree(items[0].str);
    return menu;
}

static void XtransceiverCommGame_LaunchTarget(XtransceiverCommGame *game, XtransceiverCommGameTarget *target,
                                              u16 scene) {
    u16 x;
    fx32 speed;
    u16 angle;
    VecFx32 dir;
    MtxFx33 rotation;

    target->game = game;
    target->depth = game->nextDepth + 1;
    target->active = TRUE;
    target->alpha = 31;
    target->scene = scene;
    target->frame = game->frame;
    x = game->lastColumn * 64 + XtransceiverCommGame_Rand(64);
    VEC_Set(&target->srt.translation, x * FX32_ONE - FX32_CONST(128), FX32_CONST(-240),
            FX32_CONST(-80) * (4 - target->depth));
    target->srt.scale.z = target->srt.scale.y = target->srt.scale.x = (target->depth << 9) + 0x700;
    speed = (XtransceiverCommGame_Rand(2) + 1) * 0xa00;
    dir.x = 0;
    dir.y = FX32_ONE;
    dir.z = 0;
    angle = game->lastAngle * 20 + XtransceiverCommGame_Rand(20) + 330;
    angle %= 360;
    MAT3_RotationEulerZYX(0, 0, angle * 182, &rotation);
    MTX_MultVec33(&dir, &rotation, &target->velocity);
    VEC_Normalize(&target->velocity, &target->velocity);
    if (game->timeLeft <= 20) {
        speed += FX32_CONST(2);
    }
    vecfx_mul(&target->velocity, speed, &target->velocity);
    target->velocity.y += FX32_CONST(0.75);
}

static BOOL XtransceiverCommGame_AreTargetsGone(XtransceiverCommGame *game) {
    u8 i;

    for (i = 0; i < 8; i++) {
        if (game->targets[i].active == TRUE) {
            return FALSE;
        }
    }
    return TRUE;
}

static u8 XtransceiverCommGame_NextFace(XtransceiverCommGame *game) {
    // The orders that the members' faces come up in: every permutation of the four in order, except that the
    // last two rows are swapped
    static const u8 sFaceOrders[24][4] = {
        { 0, 1, 2, 3 }, { 0, 1, 3, 2 }, { 0, 2, 1, 3 }, { 0, 2, 3, 1 }, { 0, 3, 1, 2 }, { 0, 3, 2, 1 },
        { 1, 0, 2, 3 }, { 1, 0, 3, 2 }, { 1, 2, 0, 3 }, { 1, 2, 3, 0 }, { 1, 3, 0, 2 }, { 1, 3, 2, 0 },
        { 2, 0, 1, 3 }, { 2, 0, 3, 1 }, { 2, 1, 0, 3 }, { 2, 1, 3, 0 }, { 2, 3, 0, 1 }, { 2, 3, 1, 0 },
        { 3, 0, 1, 2 }, { 3, 0, 2, 1 }, { 3, 1, 0, 2 }, { 3, 1, 2, 0 }, { 3, 2, 1, 0 }, { 3, 2, 0, 1 },
    };
    u8 scene = sFaceOrders[game->faceOrder][game->faceOrderPosition];

    game->faceOrderPosition++;
    if (game->faceOrderPosition >= 4) {
        game->faceOrderPosition = 0;
        game->faceOrder = XtransceiverCommGame_Rand(24);
    }
    return scene;
}

static BOOL XtransceiverCommGame_FindFreeTarget(XtransceiverCommGame *game, u8 *index) {
    u8 i;

    for (i = 0; i < 8; i++) {
        if (game->targets[i].tcb == NULL) {
            *index = i;
            return TRUE;
        }
    }
    return FALSE;
}

static void XtransceiverCommGame_TargetTask(TCB *tcb, void *data) {
    XtransceiverCommGameTarget *target = data;

    XtransceiverCommGameTarget_Update(target);
    if (target->active == TRUE) {
        XtransceiverCommGameTarget_Draw(target);
    }
}

static void XtransceiverCommGame_BalloonTask(TCB *tcb, void *data) {
    XtransceiverCommGameBalloon *balloon = data;

    if (balloon->active == TRUE) {
        XtransceiverCommGameBalloon_Update(balloon);
        XtransceiverCommGameBalloon_Draw(balloon);
    }
}

static void XtransceiverCommGame_ShotTask(TCB *tcb, void *data) {
    XtransceiverCommGameShot *shot = data;

    XtransceiverCommGameShot_Update(shot);
    XtransceiverCommGameShot_Draw(shot);
}

static BOOL XtransceiverCommGame_FindTouchedTarget(XtransceiverCommGame *game, u16 frame, int x, int y, u16 *index) {
    BOOL hit = FALSE;
    u8 bestDepth = 0;
    u8 i;
    BOOL inside;
    int width;
    int height;
    int screenX;
    int screenY;
    int dx;
    int dy;

    for (i = 0; i < 8; i++) {
        inside = FALSE;
        if (game->targets[i].active && game->targets[i].actor == 0 && game->targets[i].hitPending != TRUE) {
            width = sHitSizes[game->targets[i].depth - 1][0];
            height = sHitSizes[game->targets[i].depth - 1][1];
            NNS_G3dWorldPosToScrPos(&game->targets[i].srt.translation, &screenX, &screenY);
            dx = x - screenX;
            dy = (y - screenY) * ((f32)width / height);
            if (dx * dx + dy * dy <= width * height) {
                inside = TRUE;
            }
            if (inside == TRUE) {
                hit = TRUE;
                if (game->targets[i].depth == 3) {
                    *index = i;
                    return TRUE;
                }
                if (game->targets[i].depth > bestDepth) {
                    *index = i;
                    bestDepth = game->targets[i].depth;
                }
            }
        }
    }
    return hit;
}

static void XtransceiverCommGame_SeparateTargets(XtransceiverCommGame *game) {
    u8 i;
    u8 j;

    for (i = 0; i < 7; i++) {
        if (game->targets[i].active) {
            for (j = i + 1; j < 8; j++) {
                if (game->targets[i].depth == game->targets[j].depth && game->targets[j].active == TRUE) {
                    XtransceiverCommGame_Separate(
                        &game->targets[i].srt.translation.x, &game->targets[i].srt.translation.y,
                        &game->targets[j].srt.translation.x, &game->targets[j].srt.translation.y,
                        game->targets[i].srt.scale.x * 0x8c, 0);
                }
            }
        }
    }
}

static void XtransceiverCommGame_Separate(fx32 *x0, fx32 *y0, fx32 *x1, fx32 *y1, fx32 minDistance, u8 mode) {
    VecFx32 a;
    VecFx32 b;
    fx32 distance;
    fx32 overlap;
    fx32 *right;
    fx32 *left;

    VEC_Set(&a, *x0, *y0, 0);
    VEC_Set(&b, *x1, *y1, 0);
    distance = VEC_Distance(&a, &b);
    if (distance < minDistance) {
        overlap = minDistance - distance;
        if (*x0 < *x1) {
            left = x0;
            right = x1;
        } else {
            left = x1;
            right = x0;
        }
        switch (mode) {
        case 0:
            *right += FX_Div(overlap, FX32_CONST(4.5));
            *left -= FX_Div(overlap, FX32_CONST(4.5));
            break;
        case 1:
            if (right == x0) {
                *x0 += overlap;
            } else if (left == x0) {
                *x0 -= overlap;
            }
            *y0 -= overlap;
            break;
        case 2:
            if (right == x1) {
                *x1 += overlap;
            } else if (left == x1) {
                *x1 -= overlap;
            }
            break;
        }
    }
}

static void XtransceiverCommGame_DrawResults3D(XtransceiverCommGame *game) {
    int i;

    GFL_G3DSystemReset();
    GFL_G3DCameraFlush(game->camera);
    GFL_G3DSystemMtxViewFlush();
    for (i = 0; i < 4; i++) {
        G3DActor *actor =
            GFL_G3DManagerGetActor(game->g3d, GFL_G3DManagerGetSceneFirstActorIdx(game->g3d, game->scenes[i]));

        GFL_G3DActorStepAnimFrameLoop(actor, 0, FX32_ONE);
        GFL_G3DActorStepAnimFrameLoop(actor, 1, FX32_ONE);
    }
    GFL_TCBManagerUpdate(game->tcbManager);
    GFL_G3DSystemRequestSwapBuffers();
}

static XtransceiverCommGamePlayer *XtransceiverCommGamePlayer_Create(CommXtransceiverWork *sys,
                                                                     XtransceiverCommGame *game, u8 netId, u8 pos) {
    CellActorSetup setup;
    u8 selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    u8 x;
    int tileX;
    BOOL isSelf;
    u8 y;
    int tileY;
    XtransceiverCommGamePlayer *player;

    x = sPlayerPositions[pos][0];
    y = sPlayerPositions[pos][1];
    player = GFL_HeapAllocate(game->heapId, sizeof(XtransceiverCommGamePlayer), TRUE, "ctvt_game.c", 6999);

    isSelf = TRUE;
    player->heapId = game->heapId;
    player->pos = pos;
    player->rank = pos + 1;
    player->netId = netId;
    player->absent = FALSE;
    if (netId != selfNetId) {
        isSelf = FALSE;
    }
    player->isSelf = isSelf;
    player->shakeFrame = 0;
    player->shakeWait = 0;
    player->shaking = FALSE;
    setup.x = x;
    setup.y = y;
    setup.sequence = 1;
    setup.priority = 3;
    setup.bgPriority = 1;
    player->icon = CellActor_Create(game->cellActorUnit, game->cellActorResource[0], game->cellActorResource[2],
                                    game->cellActorResource[4], &setup, CELL_ACTOR_SURFACE_SUB, game->heapId);
    CellActor_SetVisible(player->icon, FALSE);
    CellActor_SetPalette(player->icon, netId, 1);
    setup.x = x + 56;
    setup.y = y;
    setup.sequence = 10;
    setup.priority = 1;
    setup.bgPriority = 1;
    player->frame = CellActor_Create(game->cellActorUnit, game->cellActorResource[0], game->cellActorResource[2],
                                     game->cellActorResource[4], &setup, CELL_ACTOR_SURFACE_SUB, game->heapId);
    CellActor_SetVisible(player->frame, FALSE);
    tileX = x / 8;
    tileY = y / 8 - 2;
    player->nameWindow = BmpWindow_CreateDynamic(5, tileX - 8, tileY, 14, 4, 15, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(player->nameWindow), 0);
    player->scoreWindow = BmpWindow_CreateDynamic(5, tileX + 4, tileY, 6, 4, 15, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(player->scoreWindow), 0);
    player->font = CommXtransceiver_GetFont(sys);
    player->messageData = CommXtransceiver_GetMessageData(sys);
    player->queue = CommXtransceiver_GetPrintQueue(sys);
    player->scoreFormat = GFL_StringBufCreate(11, game->heapId);
    player->scoreString = GFL_StringBufCreate(11, game->heapId);
    player->name = GFL_StringBufCreate(32, game->heapId);
    return player;
}

static XtransceiverCommGamePlayer *XtransceiverCommGamePlayer_CreateAbsent(CommXtransceiverWork *sys,
                                                                           XtransceiverCommGame *game, u8 netId) {
    XtransceiverCommGamePlayer *player =
        GFL_HeapAllocate(game->heapId, sizeof(XtransceiverCommGamePlayer), TRUE, "ctvt_game.c", 7094);

    player->heapId = game->heapId;
    player->rank = 0;
    player->pos = 0;
    player->netId = netId;
    player->namePending = FALSE;
    player->scorePending = FALSE;
    player->absent = TRUE;
    return player;
}

static void XtransceiverCommGamePlayer_Delete(XtransceiverCommGamePlayer *player) {
    u8 i;

    if (!player->absent) {
        BmpWindow_Free(player->nameWindow);
        BmpWindow_Free(player->scoreWindow);
        GFL_StringBufFree(player->scoreString);
        GFL_StringBufFree(player->scoreFormat);
        GFL_StringBufFree(player->name);
        XtransceiverCommGame_DeleteActor(player->icon);
        XtransceiverCommGame_DeleteActor(player->frame);
        for (i = 0; i < 3; i++) {
            XtransceiverCommGame_DeleteActor(player->digits[i]);
        }
    }
    if (player != NULL) {
        GFL_HeapFree(player);
    }
}

static void XtransceiverCommGame_UpdatePlayers(XtransceiverCommGame *game) {
    u8 i;
    u8 done = 0;
    u8 count = 0;
    BOOL stopped = TRUE;

    if (game->sorting == TRUE) {
        for (i = 0; i < 4; i++) {
            if (game->players[i]->state == 2) {
                done++;
            }
            if (!game->players[i]->absent) {
                count++;
            }
            if (game->players[i]->sliding == TRUE) {
                stopped = FALSE;
            }
        }
        if (stopped == TRUE) {
            game->sorting = FALSE;
        }
        if (done == count) {
            XtransceiverCommGame_Rank(game);
            for (i = 0; i < 4; i++) {
                if (!game->players[i]->absent) {
                    XtransceiverCommGamePlayer_PlaceAtRank(game->players[i]);
                    game->players[i]->state = 3;
                    game->players[i]->slideWait = (count - game->players[i]->rank) * 40;
                }
            }
        }
    }
    GFL_TCBManagerUpdate(game->playerTcbManager);
}

static void XtransceiverCommGamePlayer_Show(CommXtransceiverWork *sys, XtransceiverCommGamePlayer *player) {
    Font *font;
    MessageData *messageData;
    PrintQueue *queue;
    u8 y;
    WordSet *wordSet;

    if (player->absent) {
        return;
    }
    CellActor_SetVisible(player->icon, TRUE);
    CellActor_SetVisible(player->frame, TRUE);
    messageData = player->messageData;
    font = player->font;
    queue = player->queue;
    y = (player->pos + 1) * 2 + 8;
    textCopy(
        (const u16 *)XtransceiverCommComm_GetMemberInfo(sys, CommXtransceiver_GetComm(sys), player->netId)->playerInfo,
        player->name);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(player->nameWindow), 0, y, player->name, font, 0x440);
    BmpWindow_FlushChar(player->nameWindow);
    BmpWindow_FlushMap(player->nameWindow);
    player->namePending = TRUE;
    wordSet = GFL_WordSetSystemCreateDefault(player->heapId);
    GFL_MessageDataLoadStringBuffer(messageData, 66, player->scoreFormat);
    WordSetNumber(wordSet, 0, player->score, 3, 2, TRUE);
    GFL_WordSetFormatStringBuffer(wordSet, player->scoreString, player->scoreFormat);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(player->scoreWindow), 0, y, player->scoreString, font, 0x440);
    GFL_WordSetSystemFree(wordSet);
    BmpWindow_FlushChar(player->scoreWindow);
    BmpWindow_FlushMap(player->scoreWindow);
    player->scorePending = TRUE;
}

// BUG: the scores go up to 999 and a target can come every 16 frames of the 60-second game, at 2 or 4 points a hit,
// so a player who hits the targets with their own face can pass 255. The u8 then shows the score modulo 256 until
// the results, which take the scores as they are
#ifdef BUGFIX
static void XtransceiverCommGame_SetScore(XtransceiverCommGame *game, u8 netId, u16 score) {
#else
static void XtransceiverCommGame_SetScore(XtransceiverCommGame *game, u8 netId, u8 score) {
#endif
    XtransceiverCommGamePlayer *player = NULL;
    u8 i;
    PrintQueue *queue;
    Font *font;
    MessageData *messageData;
    u8 y;
    WordSet *wordSet;

    for (i = 0; i < 4; i++) {
        if (netId == game->players[i]->netId) {
            player = game->players[i];
            break;
        }
    }
    player->score = score;
    if (player->absent) {
        return;
    }
    queue = player->queue;
    font = player->font;
    messageData = player->messageData;
    y = player->rank * 2 + 8;
    GFL_BitmapFill(BmpWindow_GetBitmap(player->scoreWindow), 0);
    wordSet = GFL_WordSetSystemCreateDefault(player->heapId);
    GFL_MessageDataLoadStringBuffer(messageData, 66, player->scoreFormat);
    WordSetNumber(wordSet, 0, score, 3, 2, TRUE);
    GFL_WordSetFormatStringBuffer(wordSet, player->scoreString, player->scoreFormat);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(player->scoreWindow), 0, y, player->scoreString, font, 0x440);
    GFL_WordSetSystemFree(wordSet);
    player->scorePending = TRUE;
}

static void XtransceiverCommGame_StartSort(XtransceiverCommGame *game, BOOL hurry) {
    u8 count = 0;
    u8 i;

    for (i = 0; i < 4; i++) {
        if (!game->players[i]->absent) {
            count++;
        }
    }
    for (i = 0; i < 4; i++) {
        XtransceiverCommGamePlayer *player = game->players[i];

        if (!player->absent) {
            if (game->timeLeft == 40) {
                player->slideWait = player->pos * 40;
            } else {
                player->slideWait = (count - player->rank) * 40;
            }
            player->sliding = TRUE;
            player->unk48 = 0;
            if (!hurry) {
                player->state = 0;
            } else {
                player->state = 1;
            }
        }
    }
}

static void XtransceiverCommGame_Rank(XtransceiverCommGame *game) {
    u8 ranks[4] = { 1, 2, 3, 4 };
    u8 scores[4] = { 0 };
    u8 i;
    u8 rank = 1;
    u8 j;
    u8 tmp;

    for (i = 0; i < 4; i++) {
        if (!game->players[i]->absent) {
            scores[i] = game->players[i]->score;
            ranks[i] = rank++;
        }
    }
    for (i = 0; i < 3; i++) {
        if (game->players[i]->absent != TRUE) {
            for (j = i; j < 4; j++) {
                if (scores[j] > scores[i]) {
                    tmp = scores[i];
                    scores[i] = scores[j];
                    scores[j] = tmp;
                    tmp = ranks[i];
                    ranks[i] = ranks[j];
                    ranks[j] = tmp;
                }
            }
        }
    }
    for (i = 0; i < 4; i++) {
        if (!game->players[i]->absent) {
            game->players[i]->rank = ranks[i];
        }
    }
}

static BOOL XtransceiverCommGamePlayer_Slide(XtransceiverCommGamePlayer *player, int dx) {
    CellActorPosition pos;
    s16 x;

    CellActor_GetSurfacePosition(player->icon, &pos, CELL_ACTOR_SURFACE_SUB);
    pos.x += (s16)(dx * 8);
    CellActor_SetSurfacePosition(player->icon, &pos, CELL_ACTOR_SURFACE_SUB);
    x = pos.x;
    pos.x = x + 56;
    CellActor_SetSurfacePosition(player->frame, &pos, CELL_ACTOR_SURFACE_SUB);
    BmpWindow_ClearScreen(player->nameWindow);
    BmpWindow_SetPositionX(player->nameWindow, x / 8 - 8);
    BmpWindow_FlushMap(player->nameWindow);
    BmpWindow_ClearScreen(player->scoreWindow);
    BmpWindow_SetPositionX(player->scoreWindow, x / 8 + 4);
    BmpWindow_FlushMap(player->scoreWindow);
    GFL_BGSystemQueueScriptLoad(5);
    if (player->state <= 1) {
        if (x < -384) {
            return TRUE;
        }
    } else if (player->state == 3) {
        if (x <= sPlayerPositions[player->rank - 1][0]) {
            return TRUE;
        }
    }
    return FALSE;
}

static void XtransceiverCommGamePlayer_PlaceAtRank(XtransceiverCommGamePlayer *player) {
    CellActorPosition pos;
    s16 x;
    Font *font;
    MessageData *messageData;
    PrintQueue *queue;
    u8 y;
    WordSet *wordSet;

    pos.x = 384;
    pos.y = sPlayerPositions[player->rank - 1][1];
    CellActor_SetSurfacePosition(player->icon, &pos, CELL_ACTOR_SURFACE_SUB);
    x = pos.x;
    pos.x = x + 56;
    CellActor_SetSurfacePosition(player->frame, &pos, CELL_ACTOR_SURFACE_SUB);
    BmpWindow_SetPositionX(player->nameWindow, x / 8 - 8);
    BmpWindow_SetPositionY(player->nameWindow, pos.y / 8 - 2);
    BmpWindow_SetPositionX(player->scoreWindow, x / 8 + 4);
    BmpWindow_SetPositionY(player->scoreWindow, pos.y / 8 - 2);
    messageData = player->messageData;
    font = player->font;
    queue = player->queue;
    y = player->rank * 2 + 8;
    GFL_BitmapFill(BmpWindow_GetBitmap(player->nameWindow), 0);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(player->nameWindow), 0, y, player->name, font, 0x440);
    BmpWindow_FlushChar(player->nameWindow);
    BmpWindow_FlushMap(player->nameWindow);
    player->namePending = TRUE;
    wordSet = GFL_WordSetSystemCreateDefault(player->heapId);
    GFL_MessageDataLoadStringBuffer(messageData, 66, player->scoreFormat);
    WordSetNumber(wordSet, 0, player->score, 3, 2, TRUE);
    GFL_WordSetFormatStringBuffer(wordSet, player->scoreString, player->scoreFormat);
    GFL_BitmapFill(BmpWindow_GetBitmap(player->scoreWindow), 0);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(player->scoreWindow), 0, y, player->scoreString, font, 0x440);
    GFL_WordSetSystemFree(wordSet);
    BmpWindow_FlushChar(player->scoreWindow);
    BmpWindow_FlushMap(player->scoreWindow);
    player->scorePending = TRUE;
    GFL_BGSystemQueueScriptLoad(5);
}

static void XtransceiverCommGamePlayer_Task(TCB *tcb, void *data) {
    XtransceiverCommGamePlayer *player = data;

    if (player->namePending == TRUE &&
        !PrintQueue_IsBitmapPending(player->queue, BmpWindow_GetBitmap(player->nameWindow))) {
        player->namePending = FALSE;
        BmpWindow_Transfer(player->nameWindow);
    }
    if (player->scorePending == TRUE &&
        !PrintQueue_IsBitmapPending(player->queue, BmpWindow_GetBitmap(player->scoreWindow))) {
        player->scorePending = FALSE;
        BmpWindow_TransferNow(player->scoreWindow);
    }
    if (player->sliding == TRUE) {
        if (player->slideWait != 0) {
            player->slideWait--;
        }
        if (player->slideWait == 0) {
            switch (player->state) {
            case 0:
                if (XtransceiverCommGamePlayer_Slide(player, -1) == TRUE) {
                    player->state = 2;
                }
                break;
            case 1:
                if (XtransceiverCommGamePlayer_Slide(player, -1) == TRUE) {
                    player->sliding = FALSE;
                }
                break;
            case 2:
                break;
            case 3:
                if (XtransceiverCommGamePlayer_Slide(player, -1) == TRUE) {
                    player->state = 0;
                    player->sliding = FALSE;
                    player->shaking = FALSE;
                }
                break;
            }
        }
    } else if (player->isSelf == TRUE) {
        if (player->shaking == FALSE) {
            player->shakeWait++;
            if (player->shakeWait >= 180) {
                player->shaking = TRUE;
                player->shakeWait = 0;
            }
        }
        if (player->shaking == TRUE) {
            if (player->shakeFrame > 14) {
                player->shakeFrame = 0;
                player->shaking = FALSE;
                return;
            }
            switch (player->shakeFrame) {
            case 0:
            case 6:
            case 8:
            case 14:
                XtransceiverCommGamePlayer_Slide(player, -1);
                break;
            case 2:
            case 4:
            case 10:
            case 12:
                XtransceiverCommGamePlayer_Slide(player, 1);
                break;
            }
            player->shakeFrame++;
        }
    }
}

static void XtransceiverCommGamePlayer_InitResult(CommXtransceiverWork *sys, XtransceiverCommGamePlayer *player) {
    u8 i;
    XtransceiverCommGame *game = CommXtransceiver_GetGame(sys);
    u8 x;
    u8 y;
    Font *font;
    PrintQueue *queue;
    StringBuf *name;
    u8 width;
    BmpWindow *window;
    CellActorSetup setup;
    CellActorSetup digitSetup;

    if (!player->absent) {
        x = sResultPositions[player->pos][0];
        y = sResultPositions[player->pos][1];
        XtransceiverCommGame_DeleteActor(player->icon);
        XtransceiverCommGame_DeleteActor(player->frame);
        setup.x = x;
        setup.y = y;
        setup.sequence = 12;
        setup.priority = 3;
        setup.bgPriority = 1;
        player->icon = CellActor_Create(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                                        game->cellActorResource[5], &setup, CELL_ACTOR_SURFACE_MAIN, game->heapId);
        CellActor_SetVisible(player->icon, TRUE);
        CellActor_SetPalette(player->icon, player->netId, 1);
        setup.x = x + 12;
        setup.y = y + 8;
        setup.sequence = 10;
        setup.priority = 1;
        setup.bgPriority = 1;
        player->frame = CellActor_Create(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                                         game->cellActorResource[5], &setup, CELL_ACTOR_SURFACE_MAIN, game->heapId);
        CellActor_SetVisible(player->frame, TRUE);
        for (i = 0; i < 3; i++) {
            digitSetup.x = x + i * 9 - 16;
            digitSetup.y = y + 8;
            digitSetup.sequence = 11;
            digitSetup.priority = 0;
            digitSetup.bgPriority = 1;
            player->digits[i] =
                CellActor_Create(game->cellActorUnit, game->cellActorResource[1], game->cellActorResource[3],
                                 game->cellActorResource[5], &digitSetup, CELL_ACTOR_SURFACE_MAIN, game->heapId);
            CellActor_SetAutoAnim(player->digits[i], TRUE);
            CellActor_SetAnimFrame(player->digits[i], i * 3);
        }
    }
    if (!player->absent) {
        font = CommXtransceiver_GetFont(sys);
        CommXtransceiver_GetMessageData(sys);
        queue = CommXtransceiver_GetPrintQueue(sys);
        name = copyTrainerNameToNewStringBuffer(
            (const u16 *)XtransceiverCommComm_GetMemberInfo(sys, CommXtransceiver_GetComm(sys), player->netId)
                ->playerInfo,
            game->heapId);
        width = GFL_FontGetBlockWidth(name, font, 0);
        XtransceiverCommGame_ClearWindow(player->nameWindow);
        BmpWindow_Free(player->nameWindow);
        GFL_BGSystemSetBGEnabled(5, FALSE);
        player->nameWindow = BmpWindow_CreateDynamic(3, player->pos * 8, 20, 14, 4, 15, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(player->nameWindow), 0);
        PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(player->nameWindow), 32 - width / 2, 0, name, font, 0x440);
        GFL_StringBufFree(name);
        BmpWindow_FlushChar(player->nameWindow);
        BmpWindow_FlushMap(player->nameWindow);
        player->namePending = TRUE;
    }
}

static void XtransceiverCommGamePlayer_ResultTask(TCB *tcb, void *data) {
    XtransceiverCommGamePlayer *player = data;

    if (player->absent == TRUE) {
        return;
    }
    if (player->namePending == TRUE &&
        !PrintQueue_IsBitmapPending(player->queue, BmpWindow_GetBitmap(player->nameWindow))) {
        player->namePending = FALSE;
        BmpWindow_Transfer(player->nameWindow);
    }
    if (player->scorePending == TRUE &&
        !PrintQueue_IsBitmapPending(player->queue, BmpWindow_GetBitmap(player->scoreWindow))) {
        player->scorePending = FALSE;
        BmpWindow_TransferNow(player->scoreWindow);
    }
    switch (player->state) {
    case 0:
        break;
    case 1:
        CellActor_SetSequence(player->digits[0], player->score / 100);
        CellActor_SetSequence(player->digits[1], player->score % 100 / 10);
        CellActor_SetSequence(player->digits[2], player->score % 10);
        player->state = 2;
        break;
    case 2:
        break;
    }
}
