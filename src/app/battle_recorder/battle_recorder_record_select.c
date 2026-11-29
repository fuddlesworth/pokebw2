// The ROM names this file btl_rec_sel.c.
#include "types.h"
#include "app/battle_recorder/battle_recorder_record_select.h"
#include "app/battle_recorder/battle_recorder_record_select_graphic.h"
#include "app/ui/ui_scene.h"
#include "constants/arc.h"
#include "constants/items.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "pml/pml_pokemon_icon.h"
#include "system/battle/battle_record.h"
#include "system/game/game_data.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_word_set.h"
#include "text/system/battle_recorder_select.h"

// The screen that asks whether to save the last battle as the Battle Video, named after the ROM's "btl_rec_sel.c".
// With a video saved already it shows that one's battle mode and parties before asking whether to overwrite it.
//
// The file ends before BattleRecordSelectGraphic_G3DInit: the three palette fade functions after
// BattleRecordSelect_InitPaletteFade, which the survey gave to btl_rec_sel_graphic.c, use this file's work, and that
// file's siblings of the same template all start at the 3D system's callback

#define TEXT_WINDOW_COUNT 4
#define SIDE_COUNT 2
#define PARTY_SIZE 6

// The time to choose in when the other player is choosing too, in seconds
#define TIME_LIMIT 60
// How long the result of the save stays, in frames
#define RESULT_WAIT 120

// What BattleRec_FinishAndSaveSlot returns when it ends
enum {
    SAVE_RESULT_SUCCESS = 2,
    SAVE_RESULT_FAILED,
};

// The palettes of BG1's windows, and that of the window frame
#define PALETTE_TEXT 9
#define PALETTE_FRAME 10
#define PALETTE_YESNO 11
#define PALETTE_MESSAGE 12

#define COLOR_TEXT PRINT_COLOR(1, 2, 0)
#define COLOR_TIME_LOW PRINT_COLOR(3, 4, 0)

// The steps of BattleRecordSelectProc_Main
enum {
    SEQUENCE_FADE,
    SEQUENCE_FADE_WAIT,
    SEQUENCE_QUESTION,
    SEQUENCE_QUESTION_WAIT,
    SEQ_MESSAGE,
    SEQUENCE_SAVE_YESNO,
    SEQUENCE_NO_SAVE_YESNO,
    SEQUENCE_OVERWRITE_YESNO,
    SEQUENCE_SHOW_PREVIOUS,
    SEQUENCE_HIDE_PREVIOUS,
    SEQUENCE_SAVE_MESSAGE,
    SEQUENCE_SAVE_MESSAGE_WAIT,
    SEQUENCE_SAVE,
    SEQUENCE_SAVED_WAIT,
    SEQUENCE_SAVE_FAILED_WAIT,
    SEQUENCE_END_MESSAGE,
    SEQUENCE_END_MESSAGE_WAIT,
    SEQUENCE_END_SYNC,
    SEQ_END,
};

// What BattleRecordSelect_UpdatePaletteFade is asked to do, and where it is
enum {
    FADE_REQUEST_NONE,
    FADE_REQUEST_IN,
    FADE_REQUEST_OUT,
};

enum {
    FADE_STATE_OUT,
    FADE_STATE_FADING_IN,
    FADE_STATE_IN,
    FADE_STATE_FADING_OUT,
};

// The text windows other than the message's: the title and the battle mode of the saved video, and the time limit
enum {
    TEXT_WINDOW_TITLE,
    TEXT_WINDOW_MODE,
    TEXT_WINDOW_TIME_LABEL,
    TEXT_WINDOW_TIME,
};

// A Pokémon of the saved video and its icon
typedef struct {
    u32 species;
    u32 form;
    u32 sex;
    BOOL egg;
    UIObjRes res;
    CellActor *actor;
    u8 x;
    u8 y;
    u8 anim;
    u8 priority;
} BattleRecordSelectIcon;

typedef struct {
    u16 heapId;
    BattleRecordSelectGraphic *graphic;
    Font *font;
    // The queues of the message window, the saved video's windows and the two windows of the time limit
    PrintQueue *messageQueue;
    PrintQueue *titleQueue;
    PrintQueue *timeLabelQueue;
    PrintQueue *timeQueue;
    // The fade SEQUENCE_FADE starts and the step after it. With paletteFade the palettes fade instead of the
    // brightness, which leaves the sub screen as it is
    u32 fadeNextSequence;
    u32 fadeMode;
    s32 fadeStart;
    s32 fadeEnd;
    s32 fadeWait;
    BOOL paletteFade;
    // The question SEQUENCE_QUESTION asks and the step that reads its answer
    u32 yesNoSeq;
    u32 questionMessage;
    // Whether stopping the time limit clears BG2
    BOOL clearBGOnStop;
    // The message SEQ_MESSAGE prints and the step after it
    u32 messageNextSeq;
    u32 message;
    // Where SEQUENCE_HIDE_PREVIOUS goes on to
    u32 hideNextSequence;
    TCB *vblankTask;
    BOOL hasVsRecorder;
    // Set when there is nothing to show: no Vs. Recorder and no other player to wait for
    BOOL skip;
    MsgData *msgData;
    PrintStream *stream;
    // Whether the message waits for a button once it is printed
    BOOL waitKey;
    u32 waitTimer;
    TCBExManager *tcbExManager;
    BmpWin *messageWindow;
    BmpWin *blankWindow;
    u32 frameChars;
    StrBuf *messageStr;
    BOOL messagePrinted;
    ConfirmDialogSetup yesNoSetup;
    BmpMenu *yesNo;
    BmpWin *textWindows[TEXT_WINDOW_COUNT];
    BOOL textPrinted[TEXT_WINDOW_COUNT];
    // The time limit in frames, on top of a second that the last number stays for, and the frames left after it
    u32 timer;
    u32 timerEnd;
    BOOL timerStopped;
    BOOL timeUp;
    // The color and the seconds the time limit was last printed with
    u32 timeColor;
    u16 timeSeconds;
    BattleRecordSelectIcon icons[SIDE_COUNT][PARTY_SIZE];
    // The saved video's battle mode as a message, and whether each side is one Trainer's party
    u32 modeMessage;
    BOOL oneTrainerPerSide;
    BattleRecVideo *video;
    u32 mode;
    u32 unk2B4;
    u16 saveSeq;
    u16 saveSubSequence;
    u32 saveResult;
    u32 bgChars;
    // An icon that is loaded and freed again at the start
    UIObjRes dummyResource;
    CellActor *dummyActor;
    TCBManager *tcbManager;
    void *tcbManagerWork;
    PaletteFade *fade;
    u32 fadeRequest;
    u32 fadeState;
    WaitIcon *waitIcon;
} BattleRecordSelectWork;

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} BattleRecordSelectBGSetup;

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 fromEnd;
} BattleRecordSelectWindowSetup;

// A battle mode's name, and whether two Trainers share each side
typedef struct {
    u8 message;
    u8 multi;
} BattleRecordSelectMode;

static BOOL BattleRecordSelectProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecordSelectProc_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecordSelectProc_Main(GameProc *proc, u32 *state, void *param, void *work);
static void BattleRecordSelect_SetFade(u32 *state, BtlRecSelParam *param, BattleRecordSelectWork *work, u32 nextSeq,
                                       u32 mode, s32 start, s32 end, s32 wait, BOOL paletteFade);
static void BattleRecordSelect_AskQuestion(u32 *state, BtlRecSelParam *param, BattleRecordSelectWork *work,
                                           u32 yesNoSeq, u32 message, BOOL clearBGOnStop);
static void BattleRecordSelect_SetQuestion(BtlRecSelParam *param, BattleRecordSelectWork *work, u32 yesNoSeq,
                                           u32 message, BOOL clearBGOnStop);
static void BattleRecordSelect_ShowMessage(u32 *state, BtlRecSelParam *param, BattleRecordSelectWork *work, u32 nextSeq,
                                           u32 message);
static void BattleRecordSelect_SetMessage(BtlRecSelParam *param, BattleRecordSelectWork *work, u32 nextSeq,
                                          u32 message);
static void BattleRecordSelect_VBlank(TCB *tcb, void *data);
static void BattleRecordSelect_InitMessage(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_FreeMessage(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_UpdateMessage(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_ShowMessageWindow(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_HideMessageFrame(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_ClearMessageWindow(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_EraseMessageWindow(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_StartStream(BtlRecSelParam *param, BattleRecordSelectWork *work, u32 message,
                                           BOOL waitKey);
static BOOL BattleRecordSelect_WaitStream(BtlRecSelParam *param, BattleRecordSelectWork *work);
static BOOL BattleRecordSelect_UpdateStream(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_PrintMessage(BtlRecSelParam *param, BattleRecordSelectWork *work, u32 message);
static BOOL BattleRecordSelect_IsMessagePrinted(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_InitYesNumber(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_FreeYesNumber(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_CreateYesNumber(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_InitTextWindows(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_FreeTextWindows(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_UpdateTimer(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_FlushTextWindows(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_PrintPrevious(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_ClearPrevious(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_StartTimer(BtlRecSelParam *param, BattleRecordSelectWork *work, u16 seconds);
static void BattleRecordSelect_StopTimer(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_PrintTimer(BtlRecSelParam *param, BattleRecordSelectWork *work, u16 seconds);
static void BattleRecordSelect_CreateIcons(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_FreeIcons(BtlRecSelParam *param, BattleRecordSelectWork *work);
static CellActor *BattleRecordSelect_CreateIcon(CellActorUnit *unit, HeapID heapId, u32 vramType, u8 paletteOffset,
                                                u32 species, u32 form, u32 sex, BOOL egg, UIObjRes *res, u8 x, u8 y,
                                                u8 anim, u8 bgPriority, u8 priority);
static void BattleRecordSelect_FreeIcon(UIObjRes *res, CellActor *actor);
static void BattleRecordSelect_SetMode(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_LoadBG(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_FreeBG(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_ShowTimerBG(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_ShowPartiesBG(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_ShowMultiPartiesBG(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_ClearBG(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_InitSubBG(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_FreeSubBG(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_CreateDummyIcon(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_FreeDummyIcon(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_InitPaletteFade(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_FreePaletteFade(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_UpdatePaletteFade(BtlRecSelParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_TransferPaletteFade(BattleRecordSelectWork *work);

const GameProcFunctions BtlRecSelProcFunctions = { BattleRecordSelectProc_Init, BattleRecordSelectProc_Main,
                                                   BattleRecordSelectProc_Exit };

// BG0 of the sub screen
static const BattleRecordSelectBGSetup sBattleRecordSelectSubBGSetups[1] = {
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x8000), GX_BG_CHARBASE(0x0000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

// By battle mode, as the video's header has it
static const BattleRecordSelectMode sModes[] = {
    { BattleRecorderSelect_Text_ColosseumSingleNoRestrictions, FALSE },
    { BattleRecorderSelect_Text_ColosseumSingleFlat, FALSE },
    { BattleRecorderSelect_Text_ColosseumSingleNoRestrictions_2, FALSE },
    { BattleRecorderSelect_Text_ColosseumSingleFlatLauncher, FALSE },
    { BattleRecorderSelect_Text_ColosseumDoubleNoRestrictions, FALSE },
    { BattleRecorderSelect_Text_ColosseumDoubleFlat, FALSE },
    { BattleRecorderSelect_Text_ColosseumDoubleNoRestrictions_2, FALSE },
    { BattleRecorderSelect_Text_ColosseumDoubleFlatLauncher, FALSE },
    { BattleRecorderSelect_Text_ColosseumTripleNoRestrictions, FALSE },
    { BattleRecorderSelect_Text_ColosseumTripleFlat, FALSE },
    { BattleRecorderSelect_Text_ColosseumTripleNoRestrictions_2, FALSE },
    { BattleRecorderSelect_Text_ColosseumTripleFlatLauncher, FALSE },
    { BattleRecorderSelect_Text_ColosseumRotationNoRestrictions, FALSE },
    { BattleRecorderSelect_Text_ColosseumRotationFlat, FALSE },
    { BattleRecorderSelect_Text_ColosseumRotationNoRestrictions_2, FALSE },
    { BattleRecorderSelect_Text_ColosseumRotationFlatLauncher, FALSE },
    { BattleRecorderSelect_Text_ColosseumMultiNoRestrictions, TRUE },
    { BattleRecorderSelect_Text_ColosseumMultiFlat, TRUE },
    { BattleRecorderSelect_Text_ColosseumMultiNoRestrictions_2, TRUE },
    { BattleRecorderSelect_Text_ColosseumMultiFlatLauncher, TRUE },
    { BattleRecorderSelect_Text_BattleSubwaySingle, FALSE },
    { BattleRecorderSelect_Text_BattleSubwayDouble, FALSE },
    { BattleRecorderSelect_Text_BattleSubwayMulti, TRUE },
    { BattleRecorderSelect_Text_RandomMatchupFreeSingle, FALSE },
    { BattleRecorderSelect_Text_RandomMatchupFreeDouble, FALSE },
    { BattleRecorderSelect_Text_RandomMatchupFreeTriple, FALSE },
    { BattleRecorderSelect_Text_RandomMatchupFreeRotation, FALSE },
    { BattleRecorderSelect_Text_RandomMatchupFreeLauncher, FALSE },
    { BattleRecorderSelect_Text_RandomMatchupRatingSingle, FALSE },
    { BattleRecorderSelect_Text_RandomMatchupRatingDouble, FALSE },
    { BattleRecorderSelect_Text_RandomMatchupRatingTriple, FALSE },
    { BattleRecorderSelect_Text_RandomMatchupRatingRotation, FALSE },
    { BattleRecorderSelect_Text_RandomMatchupRatingLauncher, FALSE },
    { BattleRecorderSelect_Text_CompetitionSingleLauncherOff, FALSE },
    { BattleRecorderSelect_Text_CompetitionSingleLauncher, FALSE },
    { BattleRecorderSelect_Text_CompetitionDoubleLauncherOff, FALSE },
    { BattleRecorderSelect_Text_CompetitionDoubleLauncher, FALSE },
    { BattleRecorderSelect_Text_CompetitionTripleLauncherOff, FALSE },
    { BattleRecorderSelect_Text_CompetitionTripleLauncher, FALSE },
    { BattleRecorderSelect_Text_CompetitionRotationLauncherOff, FALSE },
    { BattleRecorderSelect_Text_CompetitionRotationLauncher, FALSE },
};

static BOOL BattleRecordSelectProc_Init(GameProc *proc, u32 *state, void *param, void *work) {
    BtlRecSelParam *prm = param;
    BattleRecordSelectWork *wk;
    u8 i;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_BATTLE_RECORD_SELECT, 0x50000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(BattleRecordSelectWork), HEAPID_BATTLE_RECORD_SELECT);
    MI_CpuFill8(wk, 0, sizeof(BattleRecordSelectWork));
    wk->heapId = HEAPID_BATTLE_RECORD_SELECT;
    for (i = 0; i <= BGSYS_BG_COUNT - 1; i++) {
        GFL_BGSysSetBGEnabled(i, FALSE);
    }
    wk->graphic = BattleRecordSelectGraphic_Create(GX_DISP_SELECT_MAIN_SUB, wk->heapId);
    wk->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, wk->heapId);
    wk->messageQueue = PrintQueue_CreateDefault(wk->heapId);
    wk->titleQueue = PrintQueue_CreateDefault(wk->heapId);
    wk->timeLabelQueue = PrintQueue_CreateDefault(wk->heapId);
    wk->timeQueue = PrintQueue_CreateDefault(wk->heapId);
    wk->hasVsRecorder = BagSave_CheckAmount(GameData_GetBag(prm->gameData), ITEM_VS_RECORDER, 1, wk->heapId);
    wk->skip = FALSE;
    wk->vblankTask = GFL_VBlankTCBAdd(BattleRecordSelect_VBlank, wk, 1);
    wk->msgData = GFL_MsgSysLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BATTLE_RECORDER_SELECT, wk->heapId);
    BattleRecordSelect_LoadBG(prm, wk);
    BattleRecordSelect_ClearBG(prm, wk);
    BattleRecordSelect_InitSubBG(prm, wk);
    BattleRecordSelect_InitMessage(prm, wk);
    BattleRecordSelect_ShowMessageWindow(prm, wk);
    BattleRecordSelect_InitYesNumber(prm, wk);
    BattleRecordSelect_InitTextWindows(prm, wk);
    GFL_BGSysSetBGPriority(2, 2);
    GFL_BGSysSetBGPriority(3, 1);
    GFL_BGSysSetBGPriority(1, 0);
    GFL_BGSysSetBGEnabled(2, TRUE);
    GFL_BGSysSetBGEnabled(3, TRUE);
    GFL_BGSysSetBGEnabled(1, TRUE);
    GFL_BGSysResetStdPalette(0, GX_RGB(0, 0, 0));
    GFL_BGSysResetStdPalette(4, GX_RGB(0, 0, 0));
    GFL_FadeSet(3, 16, 16, 0);
    if (wk->hasVsRecorder) {
        if (prm->recorded) {
            if (prm->compatible) {
                BattleRecordSelect_SetFade(state, prm, wk, SEQUENCE_QUESTION, 3, 16, 0, 2, FALSE);
                BattleRecordSelect_SetQuestion(prm, wk, SEQUENCE_SAVE_YESNO,
                                               BattleRecorderSelect_Text_WouldLikeSaveLast, TRUE);
                BattleRecordSelect_StartTimer(prm, wk, TIME_LIMIT);
                if (prm->comm) {
                    BattleRecordSelect_ShowTimerBG(prm, wk);
                }
                wk->timerStopped = TRUE;
            } else {
                BattleRecordSelect_SetFade(state, prm, wk, SEQUENCE_END_MESSAGE, 3, 16, 0, 2, FALSE);
            }
        } else {
            BattleRecordSelect_SetFade(state, prm, wk, SEQUENCE_END_MESSAGE, 3, 16, 0, 2, FALSE);
        }
    } else {
        if (prm->comm) {
            BattleRecordSelect_SetFade(state, prm, wk, SEQUENCE_END_MESSAGE, 3, 16, 0, 2, FALSE);
        } else {
            wk->skip = TRUE;
        }
    }
    BattleRecordSelect_CreateDummyIcon(prm, wk);
    BattleRecordSelect_InitPaletteFade(prm, wk);
    BattleRecordSelect_FreeDummyIcon(prm, wk);
    GFL_NetSetIconScreen(TRUE, wk->heapId);
    return TRUE;
}

static BOOL BattleRecordSelectProc_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    BtlRecSelParam *prm = param;
    BattleRecordSelectWork *wk = work;

    BattleRecordSelect_FreePaletteFade(prm, wk);
    BattleRecordSelect_FreeTextWindows(prm, wk);
    BattleRecordSelect_FreeYesNumber(prm, wk);
    BattleRecordSelect_FreeMessage(prm, wk);
    BattleRecordSelect_FreeSubBG(prm, wk);
    BattleRecordSelect_FreeBG(prm, wk);
    GFL_MsgDataFree(wk->msgData);
    GFL_TCBRemove(wk->vblankTask);
    PrintQueue_Clear(wk->timeQueue);
    PrintQueue_Free(wk->timeQueue);
    PrintQueue_Clear(wk->timeLabelQueue);
    PrintQueue_Free(wk->timeLabelQueue);
    PrintQueue_Clear(wk->titleQueue);
    PrintQueue_Free(wk->titleQueue);
    PrintQueue_Clear(wk->messageQueue);
    PrintQueue_Free(wk->messageQueue);
    GFL_FontFree(wk->font);
    BattleRecordSelectGraphic_Free(wk->graphic);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_BATTLE_RECORD_SELECT);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

static BOOL BattleRecordSelectProc_Main(GameProc *proc, u32 *state, void *param, void *work) {
    BtlRecSelParam *prm = param;
    BattleRecordSelectWork *wk = work;
    SaveControl *save = GameData_GetSaveControl(prm->gameData);
    u32 saved;
    u32 result;
    BOOL done;
    u32 message;

    GCTX_HIDGetPressedKeys();
    switch (*state) {
    case SEQUENCE_FADE:
        if (wk->skip) {
            *state = SEQ_END;
            break;
        }
        if (wk->paletteFade == TRUE) {
            if (wk->fadeStart == 0) {
                wk->fadeRequest = FADE_REQUEST_OUT;
            } else {
                wk->fadeRequest = FADE_REQUEST_IN;
            }
        } else {
            GFL_FadeSet(wk->fadeMode, wk->fadeStart, wk->fadeEnd, wk->fadeWait);
        }
        *state = SEQUENCE_FADE_WAIT;
        break;
    case SEQUENCE_FADE_WAIT:
        done = FALSE;
        if (wk->paletteFade == TRUE) {
            if (wk->fadeState == FADE_STATE_OUT || wk->fadeState == FADE_STATE_IN) {
                done = TRUE;
            }
        } else if (!GFL_FadeIsRunning()) {
            done = TRUE;
        }
        if (done) {
            wk->timerStopped = FALSE;
            *state = wk->fadeNextSequence;
        }
        break;
    case SEQUENCE_QUESTION:
        BattleRecordSelect_StartStream(prm, wk, wk->questionMessage, FALSE);
        *state = SEQUENCE_QUESTION_WAIT;
        break;
    case SEQUENCE_QUESTION_WAIT:
        if (BattleRecordSelect_WaitStream(prm, wk)) {
            BattleRecordSelect_CreateYesNumber(prm, wk);
            *state = wk->yesNoSeq;
        }
        break;
    case SEQ_MESSAGE:
        BattleRecordSelect_StartStream(prm, wk, wk->message, FALSE);
        *state = wk->messageNextSeq;
        break;
    case SEQUENCE_SAVE_YESNO: {
        u32 choice = ConfirmDialog_Update(wk->yesNo);

        if (choice != BMPMENU_NULL) {
            GCTX_HIDSetUsingTouch(FALSE);
            if (choice == CONFIRM_DIALOG_RESULT_YES) {
                // With a video saved already, show it and ask whether to overwrite it
                if (BattleRec_IsSlotValid(save, wk->heapId, &saved, 0)) {
                    wk->timerStopped = TRUE;
                    BattleRecordSelect_SetFade(state, prm, wk, SEQUENCE_SHOW_PREVIOUS, 1, 0, 16, -2, TRUE);
                } else {
                    BattleRecordSelect_StopTimer(prm, wk);
                    *state = SEQUENCE_SAVE_MESSAGE;
                }
            } else {
                BattleRecordSelect_AskQuestion(state, prm, wk, SEQUENCE_NO_SAVE_YESNO,
                                               BattleRecorderSelect_Text_LastBattleWillNot, TRUE);
            }
        } else if (wk->timeUp) {
            ConfirmDialog_Free(wk->yesNo);
            *state = SEQUENCE_END_MESSAGE;
        }
        break;
    }
    case SEQUENCE_NO_SAVE_YESNO: {
        u32 choice = ConfirmDialog_Update(wk->yesNo);

        if (choice != BMPMENU_NULL) {
            GCTX_HIDSetUsingTouch(FALSE);
            if (choice == CONFIRM_DIALOG_RESULT_YES) {
                BattleRecordSelect_StopTimer(prm, wk);
                *state = SEQUENCE_END_MESSAGE;
            } else {
                BattleRecordSelect_AskQuestion(state, prm, wk, SEQUENCE_SAVE_YESNO,
                                               BattleRecorderSelect_Text_WouldLikeSaveLast, TRUE);
            }
        } else if (wk->timeUp) {
            ConfirmDialog_Free(wk->yesNo);
            *state = SEQUENCE_END_MESSAGE;
        }
        break;
    }
    case SEQUENCE_OVERWRITE_YESNO: {
        u32 choice = ConfirmDialog_Update(wk->yesNo);

        if (choice != BMPMENU_NULL) {
            GCTX_HIDSetUsingTouch(FALSE);
            if (choice == CONFIRM_DIALOG_RESULT_YES) {
                wk->hideNextSequence = SEQUENCE_SAVE_MESSAGE;
            } else {
                wk->hideNextSequence = SEQUENCE_END_MESSAGE;
            }
            BattleRecordSelect_StopTimer(prm, wk);
            BattleRecordSelect_SetFade(state, prm, wk, SEQUENCE_HIDE_PREVIOUS, 1, 0, 16, -2, TRUE);
        } else if (wk->timeUp) {
            ConfirmDialog_Free(wk->yesNo);
            wk->hideNextSequence = SEQUENCE_END_MESSAGE;
            BattleRecordSelect_SetFade(state, prm, wk, SEQUENCE_HIDE_PREVIOUS, 1, 0, 16, -2, TRUE);
        }
        break;
    }
    case SEQUENCE_SHOW_PREVIOUS: {
        s32 i = 0;

        wk->video = BattleRec_LoadVideo(save, wk->heapId, &result, 0);
        BattleRecordSelect_ClearBG(prm, wk);
        BattleRecordSelect_ClearMessageWindow(prm, wk);
        if (result == BATTLE_REC_LOAD_RESULT_VALID) {
            BattleRecHeader *header = BattleRec_GetVideoHeader(wk->video);

            wk->mode = BattleRec_GetHeaderValue(header, BATTLE_REC_HEADER_MODE, 0);
            BattleRecordSelect_SetMode(prm, wk);
            for (i = 0; i < SIDE_COUNT * PARTY_SIZE; i++) {
                u32 species;
                u32 form = 0;
                u32 sex = 0;

                species = BattleRec_GetHeaderValue(header, BATTLE_REC_HEADER_SPECIES, i);
                if (species != 0) {
                    form = BattleRec_GetHeaderValue(header, BATTLE_REC_HEADER_FORM, i);
                    sex = BattleRec_GetHeaderValue(header, BATTLE_REC_HEADER_GENDER, i);
                }
                if (wk->oneTrainerPerSide) {
                    if (i < PARTY_SIZE) {
                        wk->icons[1][i % PARTY_SIZE].species = species;
                        wk->icons[1][i % PARTY_SIZE].form = form;
                        wk->icons[1][i % PARTY_SIZE].sex = sex;
                    } else {
                        wk->icons[0][i % PARTY_SIZE].species = species;
                        wk->icons[0][i % PARTY_SIZE].form = form;
                        wk->icons[0][i % PARTY_SIZE].sex = sex;
                    }
                } else {
                    // Three of each Trainer, the partners in the second half of a side
                    u32 side;
                    u32 index;

                    if (i < 3) {
                        side = 1;
                        index = i;
                    } else if (i < 6) {
                        side = 0;
                        index = i - 3;
                    } else if (i < 9) {
                        side = 1;
                        index = i - 3;
                    } else {
                        side = 0;
                        index = i - 6;
                    }
                    wk->icons[side][index].species = species;
                    wk->icons[side][index].form = form;
                    wk->icons[side][index].sex = sex;
                }
            }
            BattleRecordSelect_PrintPrevious(prm, wk);
            BattleRecordSelect_CreateIcons(prm, wk);
            if (wk->oneTrainerPerSide) {
                BattleRecordSelect_ShowPartiesBG(prm, wk);
            } else {
                BattleRecordSelect_ShowMultiPartiesBG(prm, wk);
            }
            BattleRecordSelect_SetFade(state, prm, wk, SEQUENCE_QUESTION, 1, 16, 0, -2, TRUE);
            BattleRecordSelect_SetQuestion(prm, wk, SEQUENCE_OVERWRITE_YESNO,
                                           BattleRecorderSelect_Text_OkOverwriteExistingBattle, FALSE);
        } else {
            BattleRecordSelect_SetFade(state, prm, wk, SEQUENCE_SAVE_MESSAGE, 1, 16, 0, -2, TRUE);
        }
        BattleRec_FreeVideo(wk->video);
        break;
    }
    case SEQUENCE_HIDE_PREVIOUS:
        BattleRecordSelect_ClearPrevious(prm, wk);
        BattleRecordSelect_FreeIcons(prm, wk);
        BattleRecordSelect_ClearBG(prm, wk);
        BattleRecordSelect_SetFade(state, prm, wk, wk->hideNextSequence, 1, 16, 0, -2, TRUE);
        BattleRecordSelect_ClearMessageWindow(prm, wk);
        if (wk->hideNextSequence == SEQUENCE_END_MESSAGE && wk->hasVsRecorder && prm->compatible && !prm->comm) {
            BattleRecordSelect_EraseMessageWindow(prm, wk);
            BattleRecordSelect_HideMessageFrame(prm, wk);
        }
        BattleRecordSelect_StopTimer(prm, wk);
        break;
    case SEQUENCE_SAVE_MESSAGE:
        BattleRecordSelect_PrintMessage(prm, wk, BattleRecorderSelect_Text_SavingBattleVideoDont);
        *state = SEQUENCE_SAVE_MESSAGE_WAIT;
        break;
    case SEQUENCE_SAVE_MESSAGE_WAIT:
        if (BattleRecordSelect_IsMessagePrinted(prm, wk)) {
            wk->waitIcon = WaitIcon_Create(GFL_VBlankGetTCBMgr(), wk->messageWindow, 15, 16, wk->heapId);
            wk->unk2B4 = 0;
            wk->saveSeq = 0;
            wk->saveSubSequence = 0;
            wk->saveResult = 0;
            *state = SEQUENCE_SAVE;
        }
        break;
    case SEQUENCE_SAVE:
        if (wk->saveResult != SAVE_RESULT_SUCCESS && wk->saveResult != SAVE_RESULT_FAILED) {
            wk->saveResult = BattleRec_FinishAndSaveSlot(prm->gameData, wk->heapId, prm->mode, prm->counter, 0,
                                                         &wk->saveSeq, &wk->saveSubSequence);
        }
        if (wk->saveResult == SAVE_RESULT_SUCCESS || wk->saveResult == SAVE_RESULT_FAILED) {
            BattleRec_DecryptBody();
            WaitIcon_Free(wk->waitIcon);
            if (wk->saveResult == SAVE_RESULT_SUCCESS) {
                GFL_SndSEPlay(SEQ_SE_SAVE);
                BattleRecordSelect_ShowMessage(state, prm, wk, SEQUENCE_SAVED_WAIT,
                                               BattleRecorderSelect_Text_BattleVideoHasBeen);
                wk->waitTimer = RESULT_WAIT;
            } else if (wk->saveResult == SAVE_RESULT_FAILED) {
                BattleRecordSelect_ShowMessage(state, prm, wk, SEQUENCE_SAVE_FAILED_WAIT,
                                               BattleRecorderSelect_Text_ThereErrorBattleVideo);
                wk->waitTimer = RESULT_WAIT;
            }
        }
        break;
    case SEQUENCE_SAVED_WAIT:
        if (BattleRecordSelect_WaitStream(prm, wk)) {
            *state = SEQUENCE_END_MESSAGE;
        }
        break;
    case SEQUENCE_SAVE_FAILED_WAIT:
        if (BattleRecordSelect_WaitStream(prm, wk)) {
            *state = SEQUENCE_END_MESSAGE;
        }
        break;
    case SEQUENCE_END_MESSAGE:
        if (wk->hasVsRecorder) {
            if (prm->recorded) {
                if (prm->compatible) {
                    if (prm->comm) {
                        message = BattleRecorderSelect_Text_AwaitingFriendsDecisionPlease;
                    } else {
                        BattleRecordSelect_SetFade(state, prm, wk, SEQ_END, 3, 0, 16, 2, FALSE);
                        break;
                    }
                } else {
                    if (prm->comm) {
                        message = BattleRecorderSelect_Text_CannotRecordVideosTrainer;
                    } else {
                        message = BattleRecorderSelect_Text_CannotRecordVideosTrainer_2;
                    }
                }
            } else {
                message = BattleRecorderSelect_Text_LastBattleCannotRecorded;
            }
        } else {
            if (prm->comm) {
                message = BattleRecorderSelect_Text_AwaitingFriendsDecisionPlease;
            } else {
                *state = SEQ_END;
                break;
            }
        }
        if (prm->comm) {
            BattleRecordSelect_PrintMessage(prm, wk, message);
        } else {
            BattleRecordSelect_StartStream(prm, wk, message, TRUE);
        }
        *state = SEQUENCE_END_MESSAGE_WAIT;
        break;
    case SEQUENCE_END_MESSAGE_WAIT:
        done = FALSE;
        if (prm->comm) {
            if (BattleRecordSelect_IsMessagePrinted(prm, wk)) {
                done = TRUE;
            }
        } else if (BattleRecordSelect_WaitStream(prm, wk)) {
            done = TRUE;
        }
        if (done) {
            if (prm->comm) {
                NetHandle_SendTimingPair(NetHandle_GetOwn(), 150, 43);
                wk->waitIcon = WaitIcon_Create(GFL_VBlankGetTCBMgr(), wk->messageWindow, 15, 16, wk->heapId);
            }
            *state = SEQUENCE_END_SYNC;
        }
        break;
    case SEQUENCE_END_SYNC:
        // Until the other player is done too
        done = TRUE;
        if (prm->comm) {
            if (!GFL_NetErrCheck()) {
                done = NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 150, 43);
            }
            if (done) {
                WaitIcon_Free(wk->waitIcon);
            }
        }
        if (done) {
            BattleRecordSelect_SetFade(state, prm, wk, SEQ_END, 3, 0, 16, 2, FALSE);
        }
        break;
    case SEQ_END:
        return TRUE;
    }
    BattleRecordSelect_UpdateMessage(prm, wk);
    BattleRecordSelect_UpdateTimer(prm, wk);
    BattleRecordSelect_FlushTextWindows(prm, wk);
    BattleRecordSelect_UpdatePaletteFade(prm, wk);
    PrintQueue_Main(wk->messageQueue);
    PrintQueue_Main(wk->titleQueue);
    PrintQueue_Main(wk->timeLabelQueue);
    PrintQueue_Main(wk->timeQueue);
    BattleRecordSelectGraphic_Update(wk->graphic);
    BattleRecordSelectGraphic_Begin3D(wk->graphic);
    BattleRecordSelectGraphic_End3D(wk->graphic);
    return FALSE;
}

// Sets the fade SEQUENCE_FADE starts, and the step after it
static void BattleRecordSelect_SetFade(u32 *state, BtlRecSelParam *param, BattleRecordSelectWork *work, u32 nextSeq,
                                       u32 mode, s32 start, s32 end, s32 wait, BOOL paletteFade) {
    *state = SEQUENCE_FADE;
    work->fadeNextSequence = nextSeq;
    work->fadeMode = mode;
    work->fadeStart = start;
    work->fadeEnd = end;
    work->fadeWait = wait;
    work->paletteFade = paletteFade;
}

static void BattleRecordSelect_AskQuestion(u32 *state, BtlRecSelParam *param, BattleRecordSelectWork *work,
                                           u32 yesNoSeq, u32 message, BOOL clearBGOnStop) {
    *state = SEQUENCE_QUESTION;
    BattleRecordSelect_SetQuestion(param, work, yesNoSeq, message, clearBGOnStop);
}

static void BattleRecordSelect_SetQuestion(BtlRecSelParam *param, BattleRecordSelectWork *work, u32 yesNoSeq,
                                           u32 message, BOOL clearBGOnStop) {
    work->yesNoSeq = yesNoSeq;
    work->questionMessage = message;
    work->clearBGOnStop = clearBGOnStop;
}

static void BattleRecordSelect_ShowMessage(u32 *state, BtlRecSelParam *param, BattleRecordSelectWork *work, u32 nextSeq,
                                           u32 message) {
    *state = SEQ_MESSAGE;
    BattleRecordSelect_SetMessage(param, work, nextSeq, message);
}

static void BattleRecordSelect_SetMessage(BtlRecSelParam *param, BattleRecordSelectWork *work, u32 nextSeq,
                                          u32 message) {
    work->messageNextSeq = nextSeq;
    work->message = message;
}

static void BattleRecordSelect_VBlank(TCB *tcb, void *data) {
    BattleRecordSelect_TransferPaletteFade(data);
}

static void BattleRecordSelect_InitMessage(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    u16 *palette = GFL_HeapAllocate(work->heapId, 3 * sizeof(u16), TRUE, "btl_rec_sel.c", 1513);

    // The text colors of the windows' palette
    palette[0] = GX_RGB(11, 10, 10);
    palette[1] = GX_RGB(20, 20, 21);
    palette[2] = GX_RGB(31, 31, 31);
    GFL_BGSysUploadStdPalette(2, palette, 3 * sizeof(u16), (PALETTE_TEXT * 16 + 13) * sizeof(u16));
    GFL_HeapFree(palette);
    GFL_BGSysLoadNCLRDefault(ARCID_FONT, 5, 0, PALETTE_MESSAGE * 0x20, 0x20, work->heapId);
    work->blankWindow = BmpWin_CreateDynamic(1, 0, 0, 1, 1, PALETTE_TEXT, FALSE);
    GFL_BitmapFill(BmpWin_GetBitmap(work->blankWindow), 0);
    BmpWin_FlushChar(work->blankWindow);
    work->messageWindow = BmpWin_CreateDynamic(1, 1, 19, 30, 4, PALETTE_MESSAGE, FALSE);
    GFL_BitmapFill(BmpWin_GetBitmap(work->messageWindow), 15);
    BmpWin_FlushChar(work->messageWindow);
    work->frameChars = LoadCursorImageEndOfHeap(1, PALETTE_FRAME, 0, work->heapId);
    work->tcbExManager = GFL_TCBExMgrCreate(work->heapId, work->heapId, 1, 0);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    GFL_BGSysQueueScrLoad(1);
    work->stream = NULL;
    work->waitKey = FALSE;
    work->waitTimer = 0;
    work->messageStr = NULL;
}

static void BattleRecordSelect_FreeMessage(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    if (work->stream != NULL) {
        PrintStream_Delete(work->stream);
    }
    if (work->messageStr != NULL) {
        GFL_StrBufFree(work->messageStr);
    }
    GFL_TCBExMgrFree(work->tcbExManager);
    GFL_BGSysFreeCharMemory(1, CHAR_POS(work->frameChars), CHAR_SIZE(work->frameChars));
    BmpWin_Free(work->messageWindow);
    BmpWin_Free(work->blankWindow);
}

static void BattleRecordSelect_UpdateMessage(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    GFL_TCBExMgrUpdate(work->tcbExManager);
    if (GCTX_HIDGetUpdateRate() == 30) {
        GFL_TCBExMgrUpdate(work->tcbExManager);
    }
}

static void BattleRecordSelect_ShowMessageWindow(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    BmpWin_DrawFrame(work->messageWindow, TRUE, CHAR_POS(work->frameChars), PALETTE_FRAME);
    BmpWin_Transfer(work->messageWindow);
}

static void BattleRecordSelect_HideMessageFrame(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    BmpWin_ClearFrame(work->messageWindow, TRUE);
}

static void BattleRecordSelect_ClearMessageWindow(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    GFL_BitmapFill(BmpWin_GetBitmap(work->messageWindow), 15);
    BmpWin_Transfer(work->messageWindow);
}

static void BattleRecordSelect_EraseMessageWindow(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    GFL_BitmapFill(BmpWin_GetBitmap(work->messageWindow), 0);
    BmpWin_Transfer(work->messageWindow);
}

// Prints a message a character at a time. With waitKey it stays until a button or the touch screen is pressed
static void BattleRecordSelect_StartStream(BtlRecSelParam *param, BattleRecordSelectWork *work, u32 message,
                                           BOOL waitKey) {
    GFL_BitmapFill(BmpWin_GetBitmap(work->messageWindow), 15);
    if (work->stream != NULL) {
        PrintStream_Delete(work->stream);
    }
    if (work->messageStr != NULL) {
        GFL_StrBufFree(work->messageStr);
    }
    work->messageStr = GFL_MsgDataLoadStrbufNew(work->msgData, message);
    work->stream = PrintStream_Create(work->messageWindow, 0, 0, work->messageStr, work->font,
                                      TextSpeed_GetCurrentWait(), work->tcbExManager, 2, work->heapId, 15);
    work->waitKey = waitKey;
}

// Twice a frame at 30 frames a second
static BOOL BattleRecordSelect_WaitStream(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    BOOL done = BattleRecordSelect_UpdateStream(param, work);

    if (!done && GCTX_HIDGetUpdateRate() == 30) {
        done = BattleRecordSelect_UpdateStream(param, work);
    }
    return done;
}

static BOOL BattleRecordSelect_UpdateStream(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    BOOL done = FALSE;

    switch (PrintStream_GetState(work->stream)) {
    case PRINT_STREAM_RUNNING:
        if ((GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchHeld()) {
            PrintStream_SkipWait(work->stream, 0);
            if (GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
                GCTX_HIDSetUsingTouch(FALSE);
            } else {
                GCTX_HIDSetUsingTouch(TRUE);
            }
        }
        break;
    case PRINT_STREAM_PAUSED:
        if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
            GFL_SndSEPlay(SEQ_SE_MESSAGE);
            PrintStream_Continue(work->stream);
            if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
                GCTX_HIDSetUsingTouch(FALSE);
            } else {
                GCTX_HIDSetUsingTouch(TRUE);
            }
        }
        break;
    case PRINT_STREAM_DONE:
        if (work->waitTimer != 0) {
            work->waitTimer--;
        } else {
            if (work->waitKey) {
                if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
                    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
                        GCTX_HIDSetUsingTouch(FALSE);
                    } else {
                        GCTX_HIDSetUsingTouch(TRUE);
                    }
                    work->waitKey = FALSE;
                    done = TRUE;
                }
            } else {
                done = TRUE;
            }
        }
        break;
    }
    return done;
}

// Prints a message at once, through the queue
static void BattleRecordSelect_PrintMessage(BtlRecSelParam *param, BattleRecordSelectWork *work, u32 message) {
    GFL_BitmapFill(BmpWin_GetBitmap(work->messageWindow), 15);
    if (work->stream != NULL) {
        PrintStream_Delete(work->stream);
    }
    work->stream = NULL;
    if (work->messageStr != NULL) {
        GFL_StrBufFree(work->messageStr);
    }
    work->messageStr = GFL_MsgDataLoadStrbufNew(work->msgData, message);
    work->messagePrinted = FALSE;
    PrintQueue_Print(work->messageQueue, BmpWin_GetBitmap(work->messageWindow), 0, 0, work->messageStr, work->font);
    BattleRecordSelect_IsMessagePrinted(param, work);
}

static BOOL BattleRecordSelect_IsMessagePrinted(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    if (!work->messagePrinted &&
        !PrintQueue_IsBitmapPending(work->messageQueue, BmpWin_GetBitmap(work->messageWindow))) {
        BmpWin_Transfer(work->messageWindow);
        work->messagePrinted = TRUE;
    }
    return work->messagePrinted;
}

static void BattleRecordSelect_InitYesNumber(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    // Where the menu's window will be, at the end of BG1's characters
    u32 chars = GFL_BGSysAllocChar(1, 0x500, TRUE);
    u16 *palette;

    GFL_BGSysFreeCharMemory(1, chars, 0x500);
    GFL_BGSysLoadNCLRDefault(ARCID_FONT, 5, 0, PALETTE_YESNO * 0x20, 0x20, work->heapId);
    palette = GFL_HeapAllocate(work->heapId, 3 * sizeof(u16), TRUE, "btl_rec_sel.c", 1785);
    palette[0] = GX_RGB(11, 10, 10);
    palette[1] = GX_RGB(20, 20, 21);
    palette[2] = GX_RGB(31, 31, 31);
    GFL_BGSysUploadStdPalette(2, palette, 3 * sizeof(u16), (PALETTE_YESNO * 16 + 13) * sizeof(u16));
    GFL_HeapFree(palette);
    work->yesNoSetup.bg = 1;
    work->yesNoSetup.x = 24;
    work->yesNoSetup.y = 13;
    work->yesNoSetup.palette = PALETTE_YESNO;
    work->yesNoSetup.frameChar = chars;
}

static void BattleRecordSelect_FreeYesNumber(BtlRecSelParam *param, BattleRecordSelectWork *work) {
}

static void BattleRecordSelect_CreateYesNumber(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    work->yesNo =
        ShopUI_CreateConfirmDialog(&work->yesNoSetup, CHAR_POS(work->frameChars), PALETTE_FRAME, 0, work->heapId);
}

static void BattleRecordSelect_InitTextWindows(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    // The title and the battle mode, and the time limit's label and number
    BattleRecordSelectWindowSetup setups[TEXT_WINDOW_COUNT] = {
        { 1, 2, 1, 13, 2, FALSE },
        { 1, 3, 3, 26, 4, FALSE },
        { 3, 2, 15, 11, 2, TRUE },
        { 3, 13, 15, 5, 3, TRUE },
    };
    u8 i;

    for (i = 0; i < TEXT_WINDOW_COUNT; i++) {
        work->textWindows[i] = BmpWin_CreateDynamic(setups[i].bg, setups[i].x, setups[i].y, setups[i].width,
                                                    setups[i].height, PALETTE_TEXT, setups[i].fromEnd);
        GFL_BitmapFill(BmpWin_GetBitmap(work->textWindows[i]), 0);
        work->textPrinted[i] = TRUE;
    }
    work->timeColor = 0;
    work->timeSeconds = 0;
}

static void BattleRecordSelect_FreeTextWindows(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    u8 i;

    for (i = 0; i < TEXT_WINDOW_COUNT; i++) {
        BmpWin_Free(work->textWindows[i]);
    }
}

// Counts the time limit down while the other player is choosing too. timeUp is set when it reaches 0; the number
// stays for half a second more
static void BattleRecordSelect_UpdateTimer(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    u32 fps;

    if (GCTX_HIDGetUpdateRate() == 30) {
        fps = 30;
    } else {
        fps = 60;
    }
    if (param->comm && !work->timerStopped) {
        if (work->timer >= fps || work->timerEnd != 0) {
            BattleRecordSelect_PrintTimer(param, work, work->timer / fps);
            if (work->timer >= fps) {
                work->timer--;
                if (work->timer == fps - 1) {
                    work->timeUp = TRUE;
                }
            } else {
                work->timerEnd--;
                if (work->timerEnd == 0) {
                    BattleRecordSelect_StopTimer(param, work);
                }
            }
        }
    }
}

static void BattleRecordSelect_FlushTextWindows(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    u8 i;

    for (i = TEXT_WINDOW_TITLE; i <= TEXT_WINDOW_MODE; i++) {
        if (!work->textPrinted[i] &&
            !PrintQueue_IsBitmapPending(work->titleQueue, BmpWin_GetBitmap(work->textWindows[i]))) {
            BmpWin_Transfer(work->textWindows[i]);
            work->textPrinted[i] = TRUE;
        }
    }
    if (!work->textPrinted[TEXT_WINDOW_TIME_LABEL] &&
        !PrintQueue_IsBitmapPending(work->timeLabelQueue,
                                    BmpWin_GetBitmap(work->textWindows[TEXT_WINDOW_TIME_LABEL]))) {
        BmpWin_Transfer(work->textWindows[TEXT_WINDOW_TIME_LABEL]);
        work->textPrinted[TEXT_WINDOW_TIME_LABEL] = TRUE;
    }
    if (!work->textPrinted[TEXT_WINDOW_TIME] &&
        !PrintQueue_IsBitmapPending(work->timeQueue, BmpWin_GetBitmap(work->textWindows[TEXT_WINDOW_TIME]))) {
        BmpWin_Transfer(work->textWindows[TEXT_WINDOW_TIME]);
        work->textPrinted[TEXT_WINDOW_TIME] = TRUE;
    }
}

// Prints "PREVIOUS RECORD" and the saved video's battle mode
static void BattleRecordSelect_PrintPrevious(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    StrBuf *str = GFL_MsgDataLoadStrbufNew(work->msgData, BattleRecorderSelect_Text_PreviousRecord);

    PrintQueue_PrintColor(work->titleQueue, BmpWin_GetBitmap(work->textWindows[TEXT_WINDOW_TITLE]), 4, 1, str,
                          work->font, COLOR_TEXT);
    GFL_StrBufFree(str);
    work->textPrinted[TEXT_WINDOW_TITLE] = FALSE;
    str = GFL_MsgDataLoadStrbufNew(work->msgData, work->modeMessage);
    PrintQueue_PrintColor(work->titleQueue, BmpWin_GetBitmap(work->textWindows[TEXT_WINDOW_MODE]), 4, 1, str,
                          work->font, COLOR_TEXT);
    GFL_StrBufFree(str);
    work->textPrinted[TEXT_WINDOW_MODE] = FALSE;
    BattleRecordSelect_FlushTextWindows(param, work);
}

static void BattleRecordSelect_ClearPrevious(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    u8 i;

    for (i = TEXT_WINDOW_TITLE; i <= TEXT_WINDOW_MODE; i++) {
        PrintQueue_Clear(work->titleQueue);
        GFL_BitmapFill(BmpWin_GetBitmap(work->textWindows[i]), 0);
        BmpWin_Transfer(work->textWindows[i]);
        work->textPrinted[i] = TRUE;
    }
}

static void BattleRecordSelect_StartTimer(BtlRecSelParam *param, BattleRecordSelectWork *work, u16 seconds) {
    u32 fps;

    if (GCTX_HIDGetUpdateRate() == 30) {
        fps = 30;
    } else {
        fps = 60;
    }
    work->timer = fps * (seconds + 1) - 1;
    work->timerEnd = fps / 2;
    work->timerStopped = FALSE;
    work->timeUp = FALSE;
    work->timeColor = 0;
    work->timeSeconds = 0;
    BattleRecordSelect_PrintTimer(param, work, seconds);
}

static void BattleRecordSelect_StopTimer(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    work->timer = 0;
    work->timerEnd = 0;
    PrintQueue_Clear(work->timeLabelQueue);
    GFL_BitmapFill(BmpWin_GetBitmap(work->textWindows[TEXT_WINDOW_TIME_LABEL]), 0);
    BmpWin_Transfer(work->textWindows[TEXT_WINDOW_TIME_LABEL]);
    work->textPrinted[TEXT_WINDOW_TIME_LABEL] = TRUE;
    PrintQueue_Clear(work->timeQueue);
    GFL_BitmapFill(BmpWin_GetBitmap(work->textWindows[TEXT_WINDOW_TIME]), 0);
    BmpWin_Transfer(work->textWindows[TEXT_WINDOW_TIME]);
    work->textPrinted[TEXT_WINDOW_TIME] = TRUE;
    if (work->clearBGOnStop) {
        BattleRecordSelect_ClearBG(param, work);
    }
    work->timeColor = 0;
    work->timeSeconds = 0;
}

// Prints the time limit, in another color for the last 10 seconds
static void BattleRecordSelect_PrintTimer(BtlRecSelParam *param, BattleRecordSelectWork *work, u16 seconds) {
    u16 color;
    u32 colorType;

    if (!param->comm) {
        return;
    }
    if (seconds > 10) {
        color = COLOR_TEXT;
        colorType = 1;
    } else {
        color = COLOR_TIME_LOW;
        colorType = 2;
    }
    if (colorType != work->timeColor) {
        GFL_BitmapFill(BmpWin_GetBitmap(work->textWindows[TEXT_WINDOW_TIME_LABEL]), 0);
        GFL_BitmapFill(BmpWin_GetBitmap(work->textWindows[TEXT_WINDOW_TIME]), 0);
    } else if (seconds != work->timeSeconds) {
        GFL_BitmapFill(BmpWin_GetBitmap(work->textWindows[TEXT_WINDOW_TIME]), 0);
    }
    if (colorType != work->timeColor) {
        StrBuf *str;

        PrintQueue_Clear(work->timeLabelQueue);
        str = GFL_MsgDataLoadStrbufNew(work->msgData, BattleRecorderSelect_Text_TimeLimit);
        PrintQueue_PrintColor(work->timeLabelQueue, BmpWin_GetBitmap(work->textWindows[TEXT_WINDOW_TIME_LABEL]), 4, 1,
                              str, work->font, color);
        work->textPrinted[TEXT_WINDOW_TIME_LABEL] = FALSE;
        GFL_StrBufFree(str);
    }
    if (colorType != work->timeColor || seconds != work->timeSeconds) {
        WordSet *wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
        StrBuf *format = GFL_MsgDataLoadStrbufNew(work->msgData, BattleRecorderSelect_Text_Empty_8);
        StrBuf *str = GFL_StrBufCreate(8, work->heapId);

        PrintQueue_Clear(work->timeQueue);
        WordSetNumber(wordSet, 1, seconds, 2, 2, TRUE);
        GFL_WordSetFormatStrbuf(wordSet, str, format);
        PrintQueue_PrintColor(work->timeQueue, BmpWin_GetBitmap(work->textWindows[TEXT_WINDOW_TIME]), 2, 2, str,
                              work->font, color);
        work->textPrinted[TEXT_WINDOW_TIME] = FALSE;
        GFL_StrBufFree(str);
        GFL_StrBufFree(format);
        GFL_WordSetSystemFree(wordSet);
    }
    work->timeColor = colorType;
    work->timeSeconds = seconds;
    BattleRecordSelect_FlushTextWindows(param, work);
}

// Creates the icons of the saved video's Pokémon: a row for each side, or two rows of three with two Trainers a side
static void BattleRecordSelect_CreateIcons(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    CellActorUnit *unit = BattleRecordSelectGraphic_GetCellActorUnit(work->graphic);
    u8 side;
    u8 i;

    for (side = 0; side < SIDE_COUNT; side++) {
        for (i = 0; i < PARTY_SIZE; i++) {
            work->icons[side][i].egg = FALSE;
            work->icons[side][i].anim = 1;
        }
    }
    for (side = 0; side < SIDE_COUNT; side++) {
        for (i = 0; i < PARTY_SIZE; i++) {
            if (work->oneTrainerPerSide) {
                if (side == 0) {
                    work->icons[side][i].x = i * 24 + 100;
                    work->icons[side][i].y = 64;
                    work->icons[side][i].priority = PARTY_SIZE - i;
                } else {
                    work->icons[side][i].x = i * 24 + 36;
                    work->icons[side][i].y = 112;
                    work->icons[side][i].priority = PARTY_SIZE - i;
                }
            } else {
                if (side == 0) {
                    if (i < 3) {
                        work->icons[side][i].x = i * 24 + 172;
                        work->icons[side][i].y = 64;
                        work->icons[side][i].priority = PARTY_SIZE - i;
                    } else {
                        work->icons[side][i].x = (i - 3) * 24 + 172;
                        work->icons[side][i].y = 88;
                        work->icons[side][i].priority = PARTY_SIZE - i;
                    }
                } else {
                    if (i < 3) {
                        work->icons[side][i].x = i * 24 + 36;
                        work->icons[side][i].y = 88;
                        work->icons[side][i].priority = PARTY_SIZE - i;
                    } else {
                        work->icons[side][i].x = (i - 3) * 24 + 36;
                        work->icons[side][i].y = 112;
                        work->icons[side][i].priority = PARTY_SIZE - i;
                    }
                }
            }
        }
    }
    for (side = 0; side < SIDE_COUNT; side++) {
        for (i = 0; i < PARTY_SIZE; i++) {
            if (work->icons[side][i].species != 0) {
                work->icons[side][i].actor = BattleRecordSelect_CreateIcon(
                    unit, work->heapId, CLACT_VRAM_MAIN, 0, work->icons[side][i].species, work->icons[side][i].form,
                    work->icons[side][i].sex, work->icons[side][i].egg, &work->icons[side][i].res,
                    work->icons[side][i].x, work->icons[side][i].y, work->icons[side][i].anim, 1,
                    work->icons[side][i].priority);
            }
        }
    }
}

static void BattleRecordSelect_FreeIcons(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    u8 side;
    u8 i;

    for (side = 0; side < SIDE_COUNT; side++) {
        for (i = 0; i < PARTY_SIZE; i++) {
            if (work->icons[side][i].species != 0) {
                BattleRecordSelect_FreeIcon(&work->icons[side][i].res, work->icons[side][i].actor);
            }
        }
    }
}

// Loads a Pokémon's icon and creates its actor
static CellActor *BattleRecordSelect_CreateIcon(CellActorUnit *unit, HeapID heapId, u32 vramType, u8 paletteOffset,
                                                u32 species, u32 form, u32 sex, BOOL egg, UIObjRes *res, u8 x, u8 y,
                                                u8 anim, u8 bgPriority, u8 priority) {
    UIObjResSetup setup;
    CellActor *actor;

    setup.vramType = vramType;
    setup.flags = 1;
    setup.arcId = ARCID_POKEICON;
    setup.paletteFile = PokeIcon_GetPaletteFile();
    setup.charFile = PokeParty_GetIconIndex(species, form, sex, egg);
    setup.cellFile = PokeIcon_GetCellFile_Main();
    setup.animFile = getOBJTileMapping_MainEng();
    setup.paletteOffset = paletteOffset;
    setup.paletteStart = 0;
    setup.paletteCount = 3;
    UIObjRes_Load(res, &setup, unit, heapId);
    actor = UIObjRes_CreateActor(res, unit, x, y, anim, heapId);
    ClActor_SetBgPriority(actor, bgPriority);
    ClActor_SetPriority(actor, priority);
    ClActor_SetAutoAnim(actor, TRUE);
    ClActor_SetPalette(actor, PokeIcon_GetPalette(species, form, sex, egg), 0);
    return actor;
}

static void BattleRecordSelect_FreeIcon(UIObjRes *res, CellActor *actor) {
    ClActor_Delete(actor);
    UIObjRes_Free(res);
}

// Sets the saved video's battle mode message and party layout from its mode
static void BattleRecordSelect_SetMode(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    u8 mode = work->mode;

    if (mode >= NELEMS(sModes)) {
        mode = 0;
    }
    work->modeMessage = sModes[mode].message;
    if (!sModes[mode].multi) {
        work->oneTrainerPerSide = TRUE;
    } else {
        work->oneTrainerPerSide = FALSE;
    }
}

static void BattleRecordSelect_LoadBG(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    ArcTool *arc = GFL_ArcSysCreateFileHandle(ARCID_BTL_REC_SEL, work->heapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 0, 0, 0x140, work->heapId);
    work->bgChars = GFL_BGSysLoadArcNCGRDynamic(arc, 1, 2, 0, FALSE, work->heapId);
    GFL_ArcToolFree(arc);
}

static void BattleRecordSelect_FreeBG(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    GFL_BGSysFreeCharMemory(2, CHAR_POS(work->bgChars), CHAR_SIZE(work->bgChars));
}

// BG2's screens: the time limit's frame, and the frames of the saved video's parties
static void BattleRecordSelect_ShowTimerBG(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    loadBGScrToVramByNarcNoReserveNegAlign(ARCID_BTL_REC_SEL, 2, 2, CHAR_POS(work->bgChars), 0, FALSE, work->heapId);
    GFL_BGSysQueueScrLoad(2);
    GFL_BGSysMoveBGReq(3, BG_MOVE_SET_Y, 0);
}

static void BattleRecordSelect_ShowPartiesBG(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    loadBGScrToVramByNarcNoReserveNegAlign(ARCID_BTL_REC_SEL, 3, 2, CHAR_POS(work->bgChars), 0, FALSE, work->heapId);
    GFL_BGSysQueueScrLoad(2);
    GFL_BGSysMoveBG(3, BG_MOVE_SET_Y, -8);
}

static void BattleRecordSelect_ShowMultiPartiesBG(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    loadBGScrToVramByNarcNoReserveNegAlign(ARCID_BTL_REC_SEL, 4, 2, CHAR_POS(work->bgChars), 0, FALSE, work->heapId);
    GFL_BGSysQueueScrLoad(2);
    GFL_BGSysMoveBG(3, BG_MOVE_SET_Y, -8);
}

static void BattleRecordSelect_ClearBG(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    GFL_BGSysFillScrAsync(2, 0);
}

// The sub screen's background, in the player's color
static void BattleRecordSelect_InitSubBG(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    u8 gender = getTrainerGender(GetGameDataPlayerInfo(param->gameData));
    int i;
    HeapID heapId;
    u32 palette;
    ArcTool *arc;

    G2S_BlendNone();
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_DispOn();
    GFL_BGSysDisableAllB();
    GXS_SetGraphicsMode(GX_BGMODE_0);
    GFL_BGSysDisableBGsB();
    for (i = 0; i < NELEMS(sBattleRecordSelectSubBGSetups); i++) {
        GFL_BGSysCreateBG(sBattleRecordSelectSubBGSetups[i].bg, &sBattleRecordSelectSubBGSetups[i].setup,
                          sBattleRecordSelectSubBGSetups[i].mode);
        GFL_BGSysClearBG(sBattleRecordSelectSubBGSetups[i].bg);
        GFL_BGSysSetBGEnabled(sBattleRecordSelectSubBGSetups[i].bg, sBattleRecordSelectSubBGSetups[i].enabled);
    }
    GFL_BGSysSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    heapId = work->heapId;
    palette = 1;
    if (gender != 1) {
        palette = 0;
    }
    arc = GFL_ArcSysCreateFileHandle(ARCID_C_GEAR, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, palette, 4, 0, 0, heapId);
    GFL_BGSysLoadArcNCGRStatic(arc, 2, 4, 0, 0, FALSE, heapId);
    loadBGScrToVramByFileNoReserveNegAlign(arc, 3, 4, 0, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSysLoadScr(4);
}

static void BattleRecordSelect_FreeSubBG(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    int i;

    for (i = 0; i < NELEMS(sBattleRecordSelectSubBGSetups); i++) {
        GFL_BGSysReleaseBG(sBattleRecordSelectSubBGSetups[i].bg);
    }
    G2S_BlendNone();
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
}

// Loads an icon, which BattleRecordSelect_FreeDummyIcon frees once the palettes are copied for the fade
static void BattleRecordSelect_CreateDummyIcon(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    CellActorUnit *unit = BattleRecordSelectGraphic_GetCellActorUnit(work->graphic);

    work->dummyActor = BattleRecordSelect_CreateIcon(unit, work->heapId, CLACT_VRAM_MAIN, 0, 1, 0, 0, FALSE,
                                                     &work->dummyResource, 0, 0, 0, 1, 1);
}

static void BattleRecordSelect_FreeDummyIcon(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    BattleRecordSelect_FreeIcon(&work->dummyResource, work->dummyActor);
}

// The fade of the main screen's BG and OBJ palettes, other than the last two of each
static void BattleRecordSelect_InitPaletteFade(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    work->tcbManagerWork = GFL_HeapAllocate(work->heapId, GFL_TCBMgrCalcAllocSize(2), TRUE, "btl_rec_sel.c", 2403);
    work->tcbManager = GFL_TCBMgrCreate(2, work->tcbManagerWork);
    work->fade = PaletteFade_Create(work->heapId);
    PaletteFade_SetTransferAll(work->fade, TRUE);
    PaletteFade_AllocBuffer(work->fade, 0, 14 * 0x20, work->heapId);
    PaletteFade_AllocBuffer(work->fade, 2, 14 * 0x20, work->heapId);
    PaletteFade_LoadFromVRAM(work->fade, 0, 0, 14 * 0x20);
    PaletteFade_LoadFromVRAM(work->fade, 2, 0, 14 * 0x20);
    work->fadeState = FADE_STATE_IN;
    work->fadeRequest = FADE_REQUEST_NONE;
}

static void BattleRecordSelect_FreePaletteFade(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    PaletteFade_FreeBuffer(work->fade, 0);
    PaletteFade_FreeBuffer(work->fade, 2);
    PaletteFade_Free(work->fade);
    GFL_TCBMgrDelete(work->tcbManager);
    GFL_HeapFree(work->tcbManagerWork);
}

static void BattleRecordSelect_UpdatePaletteFade(BtlRecSelParam *param, BattleRecordSelectWork *work) {
    u16 mask;
    u8 i;

    GFL_TCBMgrUpdate(work->tcbManager);
    if (PaletteFade_GetActiveMask(work->fade) == 0) {
        switch (work->fadeState) {
        case FADE_STATE_FADING_IN:
            work->fadeState = FADE_STATE_IN;
            break;
        case FADE_STATE_FADING_OUT:
            work->fadeState = FADE_STATE_OUT;
            break;
        }
        switch (work->fadeRequest) {
        case FADE_REQUEST_IN:
            if (work->fadeState != FADE_STATE_FADING_IN) {
                mask = 0;
                for (i = 0; i < 14; i++) {
                    mask |= 1 << i;
                }
                PaletteFade_StartFade(work->fade, 1 << 0, mask, -2, 16, 0, GX_RGB(0, 0, 0), work->tcbManager);
                mask = 0;
                for (i = 0; i < 14; i++) {
                    mask |= 1 << i;
                }
                PaletteFade_StartFade(work->fade, 1 << 2, mask, -2, 16, 0, GX_RGB(0, 0, 0), work->tcbManager);
                work->fadeState = FADE_STATE_FADING_IN;
                work->fadeRequest = FADE_REQUEST_NONE;
            }
            break;
        case FADE_REQUEST_OUT:
            if (work->fadeState != FADE_STATE_FADING_OUT) {
                mask = 0;
                for (i = 0; i < 14; i++) {
                    mask |= 1 << i;
                }
                PaletteFade_StartFade(work->fade, 1 << 0, mask, -2, 0, 16, GX_RGB(0, 0, 0), work->tcbManager);
                mask = 0;
                for (i = 0; i < 14; i++) {
                    mask |= 1 << i;
                }
                PaletteFade_StartFade(work->fade, 1 << 2, mask, -2, 0, 16, GX_RGB(0, 0, 0), work->tcbManager);
                work->fadeState = FADE_STATE_FADING_OUT;
                work->fadeRequest = FADE_REQUEST_NONE;
            }
            break;
        }
    }
}

static void BattleRecordSelect_TransferPaletteFade(BattleRecordSelectWork *work) {
    PaletteFade_Transfer(work->fade);
}
