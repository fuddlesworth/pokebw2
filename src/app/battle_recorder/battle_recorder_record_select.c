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
#include "pml/pml_pokemon_party.h"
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

// The time to choose in when the other player is choosing too, in seconds
#define TIME_LIMIT 60
// How long the result of the save stays, in frames
#define RESULT_WAIT 120

// What BattleRecord_FinishAndSaveSlot returns when it ends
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
    SEQUENCE_MESSAGE,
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
    SEQUENCE_END,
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
    UIObjResource res;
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
    u32 yesNoSequence;
    u32 questionMessage;
    // Whether stopping the time limit clears BG2
    BOOL clearBGOnStop;
    // The message SEQUENCE_MESSAGE prints and the step after it
    u32 messageNextSequence;
    u32 message;
    // Where SEQUENCE_HIDE_PREVIOUS goes on to
    u32 hideNextSequence;
    TCB *vblankTask;
    BOOL hasVsRecorder;
    // Set when there is nothing to show: no Vs. Recorder and no other player to wait for
    BOOL skip;
    MessageData *messageData;
    PrintStream *stream;
    // Whether the message waits for a button once it is printed
    BOOL waitKey;
    u32 waitTimer;
    TCBExManager *tcbExManager;
    BmpWindow *messageWindow;
    BmpWindow *blankWindow;
    u32 frameChars;
    StringBuf *messageString;
    BOOL messagePrinted;
    ConfirmDialogSetup yesNoSetup;
    BmpMenu *yesNumber;
    BmpWindow *textWindows[TEXT_WINDOW_COUNT];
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
    u16 saveSequence;
    u16 saveSubSequence;
    u32 saveResult;
    u32 bgChars;
    // An icon that is loaded and freed again at the start
    UIObjResource dummyResource;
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
static void BattleRecordSelect_SetFade(u32 *state, BattleRecordSelectParam *param, BattleRecordSelectWork *work,
                                       u32 nextSequence, u32 mode, s32 start, s32 end, s32 wait, BOOL paletteFade);
static void BattleRecordSelect_AskQuestion(u32 *state, BattleRecordSelectParam *param, BattleRecordSelectWork *work,
                                           u32 yesNoSequence, u32 message, BOOL clearBGOnStop);
static void BattleRecordSelect_SetQuestion(BattleRecordSelectParam *param, BattleRecordSelectWork *work,
                                           u32 yesNoSequence, u32 message, BOOL clearBGOnStop);
static void BattleRecordSelect_ShowMessage(u32 *state, BattleRecordSelectParam *param, BattleRecordSelectWork *work,
                                           u32 nextSequence, u32 message);
static void BattleRecordSelect_SetMessage(BattleRecordSelectParam *param, BattleRecordSelectWork *work,
                                          u32 nextSequence, u32 message);
static void BattleRecordSelect_VBlank(TCB *tcb, void *data);
static void BattleRecordSelect_InitMessage(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_FreeMessage(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_UpdateMessage(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_ShowMessageWindow(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_HideMessageFrame(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_ClearMessageWindow(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_EraseMessageWindow(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_StartStream(BattleRecordSelectParam *param, BattleRecordSelectWork *work, u32 message,
                                           BOOL waitKey);
static BOOL BattleRecordSelect_WaitStream(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static BOOL BattleRecordSelect_UpdateStream(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_PrintMessage(BattleRecordSelectParam *param, BattleRecordSelectWork *work, u32 message);
static BOOL BattleRecordSelect_IsMessagePrinted(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_InitYesNumber(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_FreeYesNumber(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_CreateYesNumber(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_InitTextWindows(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_FreeTextWindows(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_UpdateTimer(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_FlushTextWindows(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_PrintPrevious(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_ClearPrevious(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_StartTimer(BattleRecordSelectParam *param, BattleRecordSelectWork *work, u16 seconds);
static void BattleRecordSelect_StopTimer(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_PrintTimer(BattleRecordSelectParam *param, BattleRecordSelectWork *work, u16 seconds);
static void BattleRecordSelect_CreateIcons(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_FreeIcons(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static CellActor *BattleRecordSelect_CreateIcon(CellActorUnit *unit, HeapID heapId, u32 vramType, u8 paletteOffset,
                                                u32 species, u32 form, u32 sex, BOOL egg, UIObjResource *res, u8 x,
                                                u8 y, u8 anim, u8 bgPriority, u8 priority);
static void BattleRecordSelect_FreeIcon(UIObjResource *res, CellActor *actor);
static void BattleRecordSelect_SetMode(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_LoadBG(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_FreeBG(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_ShowTimerBG(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_ShowPartiesBG(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_ShowMultiPartiesBG(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_ClearBG(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_InitSubBG(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_FreeSubBG(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_CreateDummyIcon(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_FreeDummyIcon(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_InitPaletteFade(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_FreePaletteFade(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_UpdatePaletteFade(BattleRecordSelectParam *param, BattleRecordSelectWork *work);
static void BattleRecordSelect_TransferPaletteFade(BattleRecordSelectWork *work);

const GameProcFunctions BattleRecordSelectProcFunctions = { BattleRecordSelectProc_Init, BattleRecordSelectProc_Main,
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

static BOOL BattleRecordSelectProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecordSelectParam *prm = param;
    BattleRecordSelectWork *work;
    u8 i;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_BATTLE_RECORD_SELECT, 0x50000);
    work = GFL_ProcInitSubsystem(proc, sizeof(BattleRecordSelectWork), HEAPID_BATTLE_RECORD_SELECT);
    MI_CpuFill8(work, 0, sizeof(BattleRecordSelectWork));
    work->heapId = HEAPID_BATTLE_RECORD_SELECT;
    for (i = 0; i <= BGSYS_BG_COUNT - 1; i++) {
        GFL_BGSystemSetBGEnabled(i, FALSE);
    }
    work->graphic = BattleRecordSelectGraphic_Create(GX_DISP_SELECT_MAIN_SUB, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->messageQueue = PrintQueue_CreateDefault(work->heapId);
    work->titleQueue = PrintQueue_CreateDefault(work->heapId);
    work->timeLabelQueue = PrintQueue_CreateDefault(work->heapId);
    work->timeQueue = PrintQueue_CreateDefault(work->heapId);
    work->hasVsRecorder = BagSave_CheckAmount(GameData_GetBag(prm->gameData), ITEM_VS_RECORDER, 1, work->heapId);
    work->skip = FALSE;
    work->vblankTask = GFL_VBlankTCBAdd(BattleRecordSelect_VBlank, work, 1);
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BATTLE_RECORDER_SELECT, work->heapId);
    BattleRecordSelect_LoadBG(prm, work);
    BattleRecordSelect_ClearBG(prm, work);
    BattleRecordSelect_InitSubBG(prm, work);
    BattleRecordSelect_InitMessage(prm, work);
    BattleRecordSelect_ShowMessageWindow(prm, work);
    BattleRecordSelect_InitYesNumber(prm, work);
    BattleRecordSelect_InitTextWindows(prm, work);
    GFL_BGSystemSetBGPriority(2, 2);
    GFL_BGSystemSetBGPriority(3, 1);
    GFL_BGSystemSetBGPriority(1, 0);
    GFL_BGSystemSetBGEnabled(2, TRUE);
    GFL_BGSystemSetBGEnabled(3, TRUE);
    GFL_BGSystemSetBGEnabled(1, TRUE);
    GFL_BGSystemResetStdPalette(0, GX_RGB(0, 0, 0));
    GFL_BGSystemResetStdPalette(4, GX_RGB(0, 0, 0));
    GFL_FadeSet(3, 16, 16, 0);
    if (work->hasVsRecorder) {
        if (prm->recorded) {
            if (prm->compatible) {
                BattleRecordSelect_SetFade(state, prm, work, SEQUENCE_QUESTION, 3, 16, 0, 2, FALSE);
                BattleRecordSelect_SetQuestion(prm, work, SEQUENCE_SAVE_YESNO,
                                               BattleRecorderSelect_Text_WouldLikeSaveLast, TRUE);
                BattleRecordSelect_StartTimer(prm, work, TIME_LIMIT);
                if (prm->comm) {
                    BattleRecordSelect_ShowTimerBG(prm, work);
                }
                work->timerStopped = TRUE;
            } else {
                BattleRecordSelect_SetFade(state, prm, work, SEQUENCE_END_MESSAGE, 3, 16, 0, 2, FALSE);
            }
        } else {
            BattleRecordSelect_SetFade(state, prm, work, SEQUENCE_END_MESSAGE, 3, 16, 0, 2, FALSE);
        }
    } else {
        if (prm->comm) {
            BattleRecordSelect_SetFade(state, prm, work, SEQUENCE_END_MESSAGE, 3, 16, 0, 2, FALSE);
        } else {
            work->skip = TRUE;
        }
    }
    BattleRecordSelect_CreateDummyIcon(prm, work);
    BattleRecordSelect_InitPaletteFade(prm, work);
    BattleRecordSelect_FreeDummyIcon(prm, work);
    GFL_NetSetIconScreen(TRUE, work->heapId);
    return TRUE;
}

static BOOL BattleRecordSelectProc_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecordSelectParam *prm = param;
    BattleRecordSelectWork *work = data;

    BattleRecordSelect_FreePaletteFade(prm, work);
    BattleRecordSelect_FreeTextWindows(prm, work);
    BattleRecordSelect_FreeYesNumber(prm, work);
    BattleRecordSelect_FreeMessage(prm, work);
    BattleRecordSelect_FreeSubBG(prm, work);
    BattleRecordSelect_FreeBG(prm, work);
    GFL_MessageDataFree(work->messageData);
    GFL_TCBRemove(work->vblankTask);
    PrintQueue_Clear(work->timeQueue);
    PrintQueue_Free(work->timeQueue);
    PrintQueue_Clear(work->timeLabelQueue);
    PrintQueue_Free(work->timeLabelQueue);
    PrintQueue_Clear(work->titleQueue);
    PrintQueue_Free(work->titleQueue);
    PrintQueue_Clear(work->messageQueue);
    PrintQueue_Free(work->messageQueue);
    GFL_FontFree(work->font);
    BattleRecordSelectGraphic_Free(work->graphic);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_BATTLE_RECORD_SELECT);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

static BOOL BattleRecordSelectProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecordSelectParam *prm = param;
    BattleRecordSelectWork *work = data;
    SaveControl *save = GameData_GetSaveControl(prm->gameData);
    u32 saved;
    u32 result;
    BOOL done;
    u32 message;

    GCTX_HIDGetPressedKeys();
    switch (*state) {
    case SEQUENCE_FADE:
        if (work->skip) {
            *state = SEQUENCE_END;
            break;
        }
        if (work->paletteFade == TRUE) {
            if (work->fadeStart == 0) {
                work->fadeRequest = FADE_REQUEST_OUT;
            } else {
                work->fadeRequest = FADE_REQUEST_IN;
            }
        } else {
            GFL_FadeSet(work->fadeMode, work->fadeStart, work->fadeEnd, work->fadeWait);
        }
        *state = SEQUENCE_FADE_WAIT;
        break;
    case SEQUENCE_FADE_WAIT:
        done = FALSE;
        if (work->paletteFade == TRUE) {
            if (work->fadeState == FADE_STATE_OUT || work->fadeState == FADE_STATE_IN) {
                done = TRUE;
            }
        } else if (!GFL_FadeIsRunning()) {
            done = TRUE;
        }
        if (done) {
            work->timerStopped = FALSE;
            *state = work->fadeNextSequence;
        }
        break;
    case SEQUENCE_QUESTION:
        BattleRecordSelect_StartStream(prm, work, work->questionMessage, FALSE);
        *state = SEQUENCE_QUESTION_WAIT;
        break;
    case SEQUENCE_QUESTION_WAIT:
        if (BattleRecordSelect_WaitStream(prm, work)) {
            BattleRecordSelect_CreateYesNumber(prm, work);
            *state = work->yesNoSequence;
        }
        break;
    case SEQUENCE_MESSAGE:
        BattleRecordSelect_StartStream(prm, work, work->message, FALSE);
        *state = work->messageNextSequence;
        break;
    case SEQUENCE_SAVE_YESNO: {
        u32 choice = ConfirmDialog_Update(work->yesNumber);

        if (choice != BMPMENU_NULL) {
            GCTX_HIDSetUsingTouch(FALSE);
            if (choice == CONFIRM_DIALOG_RESULT_YES) {
                // With a video saved already, show it and ask whether to overwrite it
                if (BattleRecord_IsSlotValid(save, work->heapId, &saved, 0)) {
                    work->timerStopped = TRUE;
                    BattleRecordSelect_SetFade(state, prm, work, SEQUENCE_SHOW_PREVIOUS, 1, 0, 16, -2, TRUE);
                } else {
                    BattleRecordSelect_StopTimer(prm, work);
                    *state = SEQUENCE_SAVE_MESSAGE;
                }
            } else {
                BattleRecordSelect_AskQuestion(state, prm, work, SEQUENCE_NO_SAVE_YESNO,
                                               BattleRecorderSelect_Text_LastBattleWillNot, TRUE);
            }
        } else if (work->timeUp) {
            ConfirmDialog_Free(work->yesNumber);
            *state = SEQUENCE_END_MESSAGE;
        }
        break;
    }
    case SEQUENCE_NO_SAVE_YESNO: {
        u32 choice = ConfirmDialog_Update(work->yesNumber);

        if (choice != BMPMENU_NULL) {
            GCTX_HIDSetUsingTouch(FALSE);
            if (choice == CONFIRM_DIALOG_RESULT_YES) {
                BattleRecordSelect_StopTimer(prm, work);
                *state = SEQUENCE_END_MESSAGE;
            } else {
                BattleRecordSelect_AskQuestion(state, prm, work, SEQUENCE_SAVE_YESNO,
                                               BattleRecorderSelect_Text_WouldLikeSaveLast, TRUE);
            }
        } else if (work->timeUp) {
            ConfirmDialog_Free(work->yesNumber);
            *state = SEQUENCE_END_MESSAGE;
        }
        break;
    }
    case SEQUENCE_OVERWRITE_YESNO: {
        u32 choice = ConfirmDialog_Update(work->yesNumber);

        if (choice != BMPMENU_NULL) {
            GCTX_HIDSetUsingTouch(FALSE);
            if (choice == CONFIRM_DIALOG_RESULT_YES) {
                work->hideNextSequence = SEQUENCE_SAVE_MESSAGE;
            } else {
                work->hideNextSequence = SEQUENCE_END_MESSAGE;
            }
            BattleRecordSelect_StopTimer(prm, work);
            BattleRecordSelect_SetFade(state, prm, work, SEQUENCE_HIDE_PREVIOUS, 1, 0, 16, -2, TRUE);
        } else if (work->timeUp) {
            ConfirmDialog_Free(work->yesNumber);
            work->hideNextSequence = SEQUENCE_END_MESSAGE;
            BattleRecordSelect_SetFade(state, prm, work, SEQUENCE_HIDE_PREVIOUS, 1, 0, 16, -2, TRUE);
        }
        break;
    }
    case SEQUENCE_SHOW_PREVIOUS: {
        s32 i = 0;

        work->video = BattleRecord_LoadVideo(save, work->heapId, &result, 0);
        BattleRecordSelect_ClearBG(prm, work);
        BattleRecordSelect_ClearMessageWindow(prm, work);
        if (result == BATTLE_RECORD_LOAD_RESULT_VALID) {
            BattleRecHeader *header = BattleRecord_GetVideoHeader(work->video);

            work->mode = BattleRecord_GetHeaderValue(header, BATTLE_RECORD_HEADER_MODE, 0);
            BattleRecordSelect_SetMode(prm, work);
            for (i = 0; i < SIDE_COUNT * PARTY_SIZE; i++) {
                u32 species;
                u32 form = 0;
                u32 sex = 0;

                species = BattleRecord_GetHeaderValue(header, BATTLE_RECORD_HEADER_SPECIES, i);
                if (species != 0) {
                    form = BattleRecord_GetHeaderValue(header, BATTLE_RECORD_HEADER_FORM, i);
                    sex = BattleRecord_GetHeaderValue(header, BATTLE_RECORD_HEADER_GENDER, i);
                }
                if (work->oneTrainerPerSide) {
                    if (i < PARTY_SIZE) {
                        work->icons[1][i % PARTY_SIZE].species = species;
                        work->icons[1][i % PARTY_SIZE].form = form;
                        work->icons[1][i % PARTY_SIZE].sex = sex;
                    } else {
                        work->icons[0][i % PARTY_SIZE].species = species;
                        work->icons[0][i % PARTY_SIZE].form = form;
                        work->icons[0][i % PARTY_SIZE].sex = sex;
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
                    work->icons[side][index].species = species;
                    work->icons[side][index].form = form;
                    work->icons[side][index].sex = sex;
                }
            }
            BattleRecordSelect_PrintPrevious(prm, work);
            BattleRecordSelect_CreateIcons(prm, work);
            if (work->oneTrainerPerSide) {
                BattleRecordSelect_ShowPartiesBG(prm, work);
            } else {
                BattleRecordSelect_ShowMultiPartiesBG(prm, work);
            }
            BattleRecordSelect_SetFade(state, prm, work, SEQUENCE_QUESTION, 1, 16, 0, -2, TRUE);
            BattleRecordSelect_SetQuestion(prm, work, SEQUENCE_OVERWRITE_YESNO,
                                           BattleRecorderSelect_Text_OkOverwriteExistingBattle, FALSE);
        } else {
            BattleRecordSelect_SetFade(state, prm, work, SEQUENCE_SAVE_MESSAGE, 1, 16, 0, -2, TRUE);
        }
        BattleRecord_FreeVideo(work->video);
        break;
    }
    case SEQUENCE_HIDE_PREVIOUS:
        BattleRecordSelect_ClearPrevious(prm, work);
        BattleRecordSelect_FreeIcons(prm, work);
        BattleRecordSelect_ClearBG(prm, work);
        BattleRecordSelect_SetFade(state, prm, work, work->hideNextSequence, 1, 16, 0, -2, TRUE);
        BattleRecordSelect_ClearMessageWindow(prm, work);
        if (work->hideNextSequence == SEQUENCE_END_MESSAGE && work->hasVsRecorder && prm->compatible && !prm->comm) {
            BattleRecordSelect_EraseMessageWindow(prm, work);
            BattleRecordSelect_HideMessageFrame(prm, work);
        }
        BattleRecordSelect_StopTimer(prm, work);
        break;
    case SEQUENCE_SAVE_MESSAGE:
        BattleRecordSelect_PrintMessage(prm, work, BattleRecorderSelect_Text_SavingBattleVideoDont);
        *state = SEQUENCE_SAVE_MESSAGE_WAIT;
        break;
    case SEQUENCE_SAVE_MESSAGE_WAIT:
        if (BattleRecordSelect_IsMessagePrinted(prm, work)) {
            work->waitIcon = WaitIcon_Create(GFL_VBlankGetTCBManager(), work->messageWindow, 15, 16, work->heapId);
            work->unk2B4 = 0;
            work->saveSequence = 0;
            work->saveSubSequence = 0;
            work->saveResult = 0;
            *state = SEQUENCE_SAVE;
        }
        break;
    case SEQUENCE_SAVE:
        if (work->saveResult != SAVE_RESULT_SUCCESS && work->saveResult != SAVE_RESULT_FAILED) {
            work->saveResult = BattleRecord_FinishAndSaveSlot(prm->gameData, work->heapId, prm->mode, prm->counter, 0,
                                                              &work->saveSequence, &work->saveSubSequence);
        }
        if (work->saveResult == SAVE_RESULT_SUCCESS || work->saveResult == SAVE_RESULT_FAILED) {
            BattleRecord_DecryptBody();
            WaitIcon_Free(work->waitIcon);
            if (work->saveResult == SAVE_RESULT_SUCCESS) {
                GFL_SoundSEPlay(SEQ_SE_SAVE);
                BattleRecordSelect_ShowMessage(state, prm, work, SEQUENCE_SAVED_WAIT,
                                               BattleRecorderSelect_Text_BattleVideoHasBeen);
                work->waitTimer = RESULT_WAIT;
            } else if (work->saveResult == SAVE_RESULT_FAILED) {
                BattleRecordSelect_ShowMessage(state, prm, work, SEQUENCE_SAVE_FAILED_WAIT,
                                               BattleRecorderSelect_Text_ThereErrorBattleVideo);
                work->waitTimer = RESULT_WAIT;
            }
        }
        break;
    case SEQUENCE_SAVED_WAIT:
        if (BattleRecordSelect_WaitStream(prm, work)) {
            *state = SEQUENCE_END_MESSAGE;
        }
        break;
    case SEQUENCE_SAVE_FAILED_WAIT:
        if (BattleRecordSelect_WaitStream(prm, work)) {
            *state = SEQUENCE_END_MESSAGE;
        }
        break;
    case SEQUENCE_END_MESSAGE:
        if (work->hasVsRecorder) {
            if (prm->recorded) {
                if (prm->compatible) {
                    if (prm->comm) {
                        message = BattleRecorderSelect_Text_AwaitingFriendsDecisionPlease;
                    } else {
                        BattleRecordSelect_SetFade(state, prm, work, SEQUENCE_END, 3, 0, 16, 2, FALSE);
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
                *state = SEQUENCE_END;
                break;
            }
        }
        if (prm->comm) {
            BattleRecordSelect_PrintMessage(prm, work, message);
        } else {
            BattleRecordSelect_StartStream(prm, work, message, TRUE);
        }
        *state = SEQUENCE_END_MESSAGE_WAIT;
        break;
    case SEQUENCE_END_MESSAGE_WAIT:
        done = FALSE;
        if (prm->comm) {
            if (BattleRecordSelect_IsMessagePrinted(prm, work)) {
                done = TRUE;
            }
        } else if (BattleRecordSelect_WaitStream(prm, work)) {
            done = TRUE;
        }
        if (done) {
            if (prm->comm) {
                NetHandle_SendTimingPair(NetHandle_GetOwn(), 150, 43);
                work->waitIcon = WaitIcon_Create(GFL_VBlankGetTCBManager(), work->messageWindow, 15, 16, work->heapId);
            }
            *state = SEQUENCE_END_SYNC;
        }
        break;
    case SEQUENCE_END_SYNC:
        // Until the other player is done too
        done = TRUE;
        if (prm->comm) {
            if (!GFL_NetErrorCheck()) {
                done = NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 150, 43);
            }
            if (done) {
                WaitIcon_Free(work->waitIcon);
            }
        }
        if (done) {
            BattleRecordSelect_SetFade(state, prm, work, SEQUENCE_END, 3, 0, 16, 2, FALSE);
        }
        break;
    case SEQUENCE_END:
        return TRUE;
    }
    BattleRecordSelect_UpdateMessage(prm, work);
    BattleRecordSelect_UpdateTimer(prm, work);
    BattleRecordSelect_FlushTextWindows(prm, work);
    BattleRecordSelect_UpdatePaletteFade(prm, work);
    PrintQueue_Main(work->messageQueue);
    PrintQueue_Main(work->titleQueue);
    PrintQueue_Main(work->timeLabelQueue);
    PrintQueue_Main(work->timeQueue);
    BattleRecordSelectGraphic_Update(work->graphic);
    BattleRecordSelectGraphic_Begin3D(work->graphic);
    BattleRecordSelectGraphic_End3D(work->graphic);
    return FALSE;
}

// Sets the fade SEQUENCE_FADE starts, and the step after it
static void BattleRecordSelect_SetFade(u32 *state, BattleRecordSelectParam *param, BattleRecordSelectWork *data,
                                       u32 nextSequence, u32 mode, s32 start, s32 end, s32 wait, BOOL paletteFade) {
    *state = SEQUENCE_FADE;
    data->fadeNextSequence = nextSequence;
    data->fadeMode = mode;
    data->fadeStart = start;
    data->fadeEnd = end;
    data->fadeWait = wait;
    data->paletteFade = paletteFade;
}

static void BattleRecordSelect_AskQuestion(u32 *state, BattleRecordSelectParam *param, BattleRecordSelectWork *data,
                                           u32 yesNoSequence, u32 message, BOOL clearBGOnStop) {
    *state = SEQUENCE_QUESTION;
    BattleRecordSelect_SetQuestion(param, data, yesNoSequence, message, clearBGOnStop);
}

static void BattleRecordSelect_SetQuestion(BattleRecordSelectParam *param, BattleRecordSelectWork *data,
                                           u32 yesNoSequence, u32 message, BOOL clearBGOnStop) {
    data->yesNoSequence = yesNoSequence;
    data->questionMessage = message;
    data->clearBGOnStop = clearBGOnStop;
}

static void BattleRecordSelect_ShowMessage(u32 *state, BattleRecordSelectParam *param, BattleRecordSelectWork *data,
                                           u32 nextSequence, u32 message) {
    *state = SEQUENCE_MESSAGE;
    BattleRecordSelect_SetMessage(param, data, nextSequence, message);
}

static void BattleRecordSelect_SetMessage(BattleRecordSelectParam *param, BattleRecordSelectWork *data,
                                          u32 nextSequence, u32 message) {
    data->messageNextSequence = nextSequence;
    data->message = message;
}

static void BattleRecordSelect_VBlank(TCB *tcb, void *data) {
    BattleRecordSelect_TransferPaletteFade(data);
}

static void BattleRecordSelect_InitMessage(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    u16 *palette = GFL_HeapAllocate(data->heapId, 3 * sizeof(u16), TRUE, "btl_rec_sel.c", 1513);

    // The text colors of the windows' palette
    palette[0] = GX_RGB(11, 10, 10);
    palette[1] = GX_RGB(20, 20, 21);
    palette[2] = GX_RGB(31, 31, 31);
    GFL_BGSystemUploadStdPalette(2, palette, 3 * sizeof(u16), (PALETTE_TEXT * 16 + 13) * sizeof(u16));
    GFL_HeapFree(palette);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, PALETTE_MESSAGE * 0x20, 0x20, data->heapId);
    data->blankWindow = BmpWindow_CreateDynamic(1, 0, 0, 1, 1, PALETTE_TEXT, FALSE);
    GFL_BitmapFill(BmpWindow_GetBitmap(data->blankWindow), 0);
    BmpWindow_FlushChar(data->blankWindow);
    data->messageWindow = BmpWindow_CreateDynamic(1, 1, 19, 30, 4, PALETTE_MESSAGE, FALSE);
    GFL_BitmapFill(BmpWindow_GetBitmap(data->messageWindow), 15);
    BmpWindow_FlushChar(data->messageWindow);
    data->frameChars = LoadCursorImageEndOfHeap(1, PALETTE_FRAME, 0, data->heapId);
    data->tcbExManager = GFL_TCBExManagerCreate(data->heapId, data->heapId, 1, 0);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    GFL_BGSystemQueueScriptLoad(1);
    data->stream = NULL;
    data->waitKey = FALSE;
    data->waitTimer = 0;
    data->messageString = NULL;
}

static void BattleRecordSelect_FreeMessage(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    if (data->stream != NULL) {
        PrintStream_Delete(data->stream);
    }
    if (data->messageString != NULL) {
        GFL_StringBufFree(data->messageString);
    }
    GFL_TCBExManagerFree(data->tcbExManager);
    GFL_BGSystemFreeCharMemory(1, CHAR_POSITION(data->frameChars), CHAR_SIZE(data->frameChars));
    BmpWindow_Free(data->messageWindow);
    BmpWindow_Free(data->blankWindow);
}

static void BattleRecordSelect_UpdateMessage(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    GFL_TCBExManagerUpdate(data->tcbExManager);
    if (GCTX_HIDGetUpdateRate() == 30) {
        GFL_TCBExManagerUpdate(data->tcbExManager);
    }
}

static void BattleRecordSelect_ShowMessageWindow(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    BmpWindow_DrawFrame(data->messageWindow, TRUE, CHAR_POSITION(data->frameChars), PALETTE_FRAME);
    BmpWindow_Transfer(data->messageWindow);
}

static void BattleRecordSelect_HideMessageFrame(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    BmpWindow_ClearFrame(data->messageWindow, TRUE);
}

static void BattleRecordSelect_ClearMessageWindow(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    GFL_BitmapFill(BmpWindow_GetBitmap(data->messageWindow), 15);
    BmpWindow_Transfer(data->messageWindow);
}

static void BattleRecordSelect_EraseMessageWindow(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    GFL_BitmapFill(BmpWindow_GetBitmap(data->messageWindow), 0);
    BmpWindow_Transfer(data->messageWindow);
}

// Prints a message a character at a time. With waitKey it stays until a button or the touch screen is pressed
static void BattleRecordSelect_StartStream(BattleRecordSelectParam *param, BattleRecordSelectWork *data, u32 message,
                                           BOOL waitKey) {
    GFL_BitmapFill(BmpWindow_GetBitmap(data->messageWindow), 15);
    if (data->stream != NULL) {
        PrintStream_Delete(data->stream);
    }
    if (data->messageString != NULL) {
        GFL_StringBufFree(data->messageString);
    }
    data->messageString = GFL_MessageDataLoadStringBufferNew(data->messageData, message);
    data->stream = PrintStream_Create(data->messageWindow, 0, 0, data->messageString, data->font,
                                      TextSpeed_GetCurrentWait(), data->tcbExManager, 2, data->heapId, 15);
    data->waitKey = waitKey;
}

// Twice a frame at 30 frames a second
static BOOL BattleRecordSelect_WaitStream(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    BOOL done = BattleRecordSelect_UpdateStream(param, data);

    if (!done && GCTX_HIDGetUpdateRate() == 30) {
        done = BattleRecordSelect_UpdateStream(param, data);
    }
    return done;
}

static BOOL BattleRecordSelect_UpdateStream(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    BOOL done = FALSE;

    switch (PrintStream_GetState(data->stream)) {
    case PRINT_STREAM_RUNNING:
        if ((GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchHeld()) {
            PrintStream_SkipWait(data->stream, 0);
            if (GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
                GCTX_HIDSetUsingTouch(FALSE);
            } else {
                GCTX_HIDSetUsingTouch(TRUE);
            }
        }
        break;
    case PRINT_STREAM_PAUSED:
        if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
            GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            PrintStream_Continue(data->stream);
            if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
                GCTX_HIDSetUsingTouch(FALSE);
            } else {
                GCTX_HIDSetUsingTouch(TRUE);
            }
        }
        break;
    case PRINT_STREAM_DONE:
        if (data->waitTimer != 0) {
            data->waitTimer--;
        } else {
            if (data->waitKey) {
                if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
                    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
                        GCTX_HIDSetUsingTouch(FALSE);
                    } else {
                        GCTX_HIDSetUsingTouch(TRUE);
                    }
                    data->waitKey = FALSE;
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
static void BattleRecordSelect_PrintMessage(BattleRecordSelectParam *param, BattleRecordSelectWork *data, u32 message) {
    GFL_BitmapFill(BmpWindow_GetBitmap(data->messageWindow), 15);
    if (data->stream != NULL) {
        PrintStream_Delete(data->stream);
    }
    data->stream = NULL;
    if (data->messageString != NULL) {
        GFL_StringBufFree(data->messageString);
    }
    data->messageString = GFL_MessageDataLoadStringBufferNew(data->messageData, message);
    data->messagePrinted = FALSE;
    PrintQueue_Print(data->messageQueue, BmpWindow_GetBitmap(data->messageWindow), 0, 0, data->messageString,
                     data->font);
    BattleRecordSelect_IsMessagePrinted(param, data);
}

static BOOL BattleRecordSelect_IsMessagePrinted(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    if (!data->messagePrinted &&
        !PrintQueue_IsBitmapPending(data->messageQueue, BmpWindow_GetBitmap(data->messageWindow))) {
        BmpWindow_Transfer(data->messageWindow);
        data->messagePrinted = TRUE;
    }
    return data->messagePrinted;
}

static void BattleRecordSelect_InitYesNumber(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    // Where the menu's window will be, at the end of BG1's characters
    u32 chars = GFL_BGSystemAllocChar(1, 0x500, TRUE);
    u16 *palette;

    GFL_BGSystemFreeCharMemory(1, chars, 0x500);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, PALETTE_YESNO * 0x20, 0x20, data->heapId);
    palette = GFL_HeapAllocate(data->heapId, 3 * sizeof(u16), TRUE, "btl_rec_sel.c", 1785);
    palette[0] = GX_RGB(11, 10, 10);
    palette[1] = GX_RGB(20, 20, 21);
    palette[2] = GX_RGB(31, 31, 31);
    GFL_BGSystemUploadStdPalette(2, palette, 3 * sizeof(u16), (PALETTE_YESNO * 16 + 13) * sizeof(u16));
    GFL_HeapFree(palette);
    data->yesNoSetup.bg = 1;
    data->yesNoSetup.x = 24;
    data->yesNoSetup.y = 13;
    data->yesNoSetup.palette = PALETTE_YESNO;
    data->yesNoSetup.frameChar = chars;
}

static void BattleRecordSelect_FreeYesNumber(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
}

static void BattleRecordSelect_CreateYesNumber(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    data->yesNumber =
        ShopUI_CreateConfirmDialog(&data->yesNoSetup, CHAR_POSITION(data->frameChars), PALETTE_FRAME, 0, data->heapId);
}

static void BattleRecordSelect_InitTextWindows(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    // The title and the battle mode, and the time limit's label and number
    BattleRecordSelectWindowSetup setups[TEXT_WINDOW_COUNT] = {
        { 1, 2, 1, 13, 2, FALSE },
        { 1, 3, 3, 26, 4, FALSE },
        { 3, 2, 15, 11, 2, TRUE },
        { 3, 13, 15, 5, 3, TRUE },
    };
    u8 i;

    for (i = 0; i < TEXT_WINDOW_COUNT; i++) {
        data->textWindows[i] = BmpWindow_CreateDynamic(setups[i].bg, setups[i].x, setups[i].y, setups[i].width,
                                                       setups[i].height, PALETTE_TEXT, setups[i].fromEnd);
        GFL_BitmapFill(BmpWindow_GetBitmap(data->textWindows[i]), 0);
        data->textPrinted[i] = TRUE;
    }
    data->timeColor = 0;
    data->timeSeconds = 0;
}

static void BattleRecordSelect_FreeTextWindows(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    u8 i;

    for (i = 0; i < TEXT_WINDOW_COUNT; i++) {
        BmpWindow_Free(data->textWindows[i]);
    }
}

// Counts the time limit down while the other player is choosing too. timeUp is set when it reaches 0; the number
// stays for half a second more
static void BattleRecordSelect_UpdateTimer(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    u32 fps;

    if (GCTX_HIDGetUpdateRate() == 30) {
        fps = 30;
    } else {
        fps = 60;
    }
    if (param->comm && !data->timerStopped) {
        if (data->timer >= fps || data->timerEnd != 0) {
            BattleRecordSelect_PrintTimer(param, data, data->timer / fps);
            if (data->timer >= fps) {
                data->timer--;
                if (data->timer == fps - 1) {
                    data->timeUp = TRUE;
                }
            } else {
                data->timerEnd--;
                if (data->timerEnd == 0) {
                    BattleRecordSelect_StopTimer(param, data);
                }
            }
        }
    }
}

static void BattleRecordSelect_FlushTextWindows(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    u8 i;

    for (i = TEXT_WINDOW_TITLE; i <= TEXT_WINDOW_MODE; i++) {
        if (!data->textPrinted[i] &&
            !PrintQueue_IsBitmapPending(data->titleQueue, BmpWindow_GetBitmap(data->textWindows[i]))) {
            BmpWindow_Transfer(data->textWindows[i]);
            data->textPrinted[i] = TRUE;
        }
    }
    if (!data->textPrinted[TEXT_WINDOW_TIME_LABEL] &&
        !PrintQueue_IsBitmapPending(data->timeLabelQueue,
                                    BmpWindow_GetBitmap(data->textWindows[TEXT_WINDOW_TIME_LABEL]))) {
        BmpWindow_Transfer(data->textWindows[TEXT_WINDOW_TIME_LABEL]);
        data->textPrinted[TEXT_WINDOW_TIME_LABEL] = TRUE;
    }
    if (!data->textPrinted[TEXT_WINDOW_TIME] &&
        !PrintQueue_IsBitmapPending(data->timeQueue, BmpWindow_GetBitmap(data->textWindows[TEXT_WINDOW_TIME]))) {
        BmpWindow_Transfer(data->textWindows[TEXT_WINDOW_TIME]);
        data->textPrinted[TEXT_WINDOW_TIME] = TRUE;
    }
}

// Prints "PREVIOUS RECORD" and the saved video's battle mode
static void BattleRecordSelect_PrintPrevious(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(data->messageData, BattleRecorderSelect_Text_PreviousRecord);

    PrintQueue_PrintColor(data->titleQueue, BmpWindow_GetBitmap(data->textWindows[TEXT_WINDOW_TITLE]), 4, 1, str,
                          data->font, COLOR_TEXT);
    GFL_StringBufFree(str);
    data->textPrinted[TEXT_WINDOW_TITLE] = FALSE;
    str = GFL_MessageDataLoadStringBufferNew(data->messageData, data->modeMessage);
    PrintQueue_PrintColor(data->titleQueue, BmpWindow_GetBitmap(data->textWindows[TEXT_WINDOW_MODE]), 4, 1, str,
                          data->font, COLOR_TEXT);
    GFL_StringBufFree(str);
    data->textPrinted[TEXT_WINDOW_MODE] = FALSE;
    BattleRecordSelect_FlushTextWindows(param, data);
}

static void BattleRecordSelect_ClearPrevious(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    u8 i;

    for (i = TEXT_WINDOW_TITLE; i <= TEXT_WINDOW_MODE; i++) {
        PrintQueue_Clear(data->titleQueue);
        GFL_BitmapFill(BmpWindow_GetBitmap(data->textWindows[i]), 0);
        BmpWindow_Transfer(data->textWindows[i]);
        data->textPrinted[i] = TRUE;
    }
}

static void BattleRecordSelect_StartTimer(BattleRecordSelectParam *param, BattleRecordSelectWork *data, u16 seconds) {
    u32 fps;

    if (GCTX_HIDGetUpdateRate() == 30) {
        fps = 30;
    } else {
        fps = 60;
    }
    data->timer = fps * (seconds + 1) - 1;
    data->timerEnd = fps / 2;
    data->timerStopped = FALSE;
    data->timeUp = FALSE;
    data->timeColor = 0;
    data->timeSeconds = 0;
    BattleRecordSelect_PrintTimer(param, data, seconds);
}

static void BattleRecordSelect_StopTimer(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    data->timer = 0;
    data->timerEnd = 0;
    PrintQueue_Clear(data->timeLabelQueue);
    GFL_BitmapFill(BmpWindow_GetBitmap(data->textWindows[TEXT_WINDOW_TIME_LABEL]), 0);
    BmpWindow_Transfer(data->textWindows[TEXT_WINDOW_TIME_LABEL]);
    data->textPrinted[TEXT_WINDOW_TIME_LABEL] = TRUE;
    PrintQueue_Clear(data->timeQueue);
    GFL_BitmapFill(BmpWindow_GetBitmap(data->textWindows[TEXT_WINDOW_TIME]), 0);
    BmpWindow_Transfer(data->textWindows[TEXT_WINDOW_TIME]);
    data->textPrinted[TEXT_WINDOW_TIME] = TRUE;
    if (data->clearBGOnStop) {
        BattleRecordSelect_ClearBG(param, data);
    }
    data->timeColor = 0;
    data->timeSeconds = 0;
}

// Prints the time limit, in another color for the last 10 seconds
static void BattleRecordSelect_PrintTimer(BattleRecordSelectParam *param, BattleRecordSelectWork *data, u16 seconds) {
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
    if (colorType != data->timeColor) {
        GFL_BitmapFill(BmpWindow_GetBitmap(data->textWindows[TEXT_WINDOW_TIME_LABEL]), 0);
        GFL_BitmapFill(BmpWindow_GetBitmap(data->textWindows[TEXT_WINDOW_TIME]), 0);
    } else if (seconds != data->timeSeconds) {
        GFL_BitmapFill(BmpWindow_GetBitmap(data->textWindows[TEXT_WINDOW_TIME]), 0);
    }
    if (colorType != data->timeColor) {
        StringBuf *str;

        PrintQueue_Clear(data->timeLabelQueue);
        str = GFL_MessageDataLoadStringBufferNew(data->messageData, BattleRecorderSelect_Text_TimeLimit);
        PrintQueue_PrintColor(data->timeLabelQueue, BmpWindow_GetBitmap(data->textWindows[TEXT_WINDOW_TIME_LABEL]), 4,
                              1, str, data->font, color);
        data->textPrinted[TEXT_WINDOW_TIME_LABEL] = FALSE;
        GFL_StringBufFree(str);
    }
    if (colorType != data->timeColor || seconds != data->timeSeconds) {
        WordSet *wordSet = GFL_WordSetSystemCreateDefault(data->heapId);
        StringBuf *format = GFL_MessageDataLoadStringBufferNew(data->messageData, BattleRecorderSelect_Text_Empty_8);
        StringBuf *str = GFL_StringBufCreate(8, data->heapId);

        PrintQueue_Clear(data->timeQueue);
        WordSetNumber(wordSet, 1, seconds, 2, 2, TRUE);
        GFL_WordSetFormatStringBuffer(wordSet, str, format);
        PrintQueue_PrintColor(data->timeQueue, BmpWindow_GetBitmap(data->textWindows[TEXT_WINDOW_TIME]), 2, 2, str,
                              data->font, color);
        data->textPrinted[TEXT_WINDOW_TIME] = FALSE;
        GFL_StringBufFree(str);
        GFL_StringBufFree(format);
        GFL_WordSetSystemFree(wordSet);
    }
    data->timeColor = colorType;
    data->timeSeconds = seconds;
    BattleRecordSelect_FlushTextWindows(param, data);
}

// Creates the icons of the saved video's Pokémon: a row for each side, or two rows of three with two Trainers a side
static void BattleRecordSelect_CreateIcons(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    CellActorUnit *unit = BattleRecordSelectGraphic_GetCellActorUnit(data->graphic);
    u8 side;
    u8 i;

    for (side = 0; side < SIDE_COUNT; side++) {
        for (i = 0; i < PARTY_SIZE; i++) {
            data->icons[side][i].egg = FALSE;
            data->icons[side][i].anim = 1;
        }
    }
    for (side = 0; side < SIDE_COUNT; side++) {
        for (i = 0; i < PARTY_SIZE; i++) {
            if (data->oneTrainerPerSide) {
                if (side == 0) {
                    data->icons[side][i].x = i * 24 + 100;
                    data->icons[side][i].y = 64;
                    data->icons[side][i].priority = PARTY_SIZE - i;
                } else {
                    data->icons[side][i].x = i * 24 + 36;
                    data->icons[side][i].y = 112;
                    data->icons[side][i].priority = PARTY_SIZE - i;
                }
            } else {
                if (side == 0) {
                    if (i < 3) {
                        data->icons[side][i].x = i * 24 + 172;
                        data->icons[side][i].y = 64;
                        data->icons[side][i].priority = PARTY_SIZE - i;
                    } else {
                        data->icons[side][i].x = (i - 3) * 24 + 172;
                        data->icons[side][i].y = 88;
                        data->icons[side][i].priority = PARTY_SIZE - i;
                    }
                } else {
                    if (i < 3) {
                        data->icons[side][i].x = i * 24 + 36;
                        data->icons[side][i].y = 88;
                        data->icons[side][i].priority = PARTY_SIZE - i;
                    } else {
                        data->icons[side][i].x = (i - 3) * 24 + 36;
                        data->icons[side][i].y = 112;
                        data->icons[side][i].priority = PARTY_SIZE - i;
                    }
                }
            }
        }
    }
    for (side = 0; side < SIDE_COUNT; side++) {
        for (i = 0; i < PARTY_SIZE; i++) {
            if (data->icons[side][i].species != 0) {
                data->icons[side][i].actor = BattleRecordSelect_CreateIcon(
                    unit, data->heapId, CELL_ACTOR_VRAM_MAIN, 0, data->icons[side][i].species,
                    data->icons[side][i].form, data->icons[side][i].sex, data->icons[side][i].egg,
                    &data->icons[side][i].res, data->icons[side][i].x, data->icons[side][i].y,
                    data->icons[side][i].anim, 1, data->icons[side][i].priority);
            }
        }
    }
}

static void BattleRecordSelect_FreeIcons(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    u8 side;
    u8 i;

    for (side = 0; side < SIDE_COUNT; side++) {
        for (i = 0; i < PARTY_SIZE; i++) {
            if (data->icons[side][i].species != 0) {
                BattleRecordSelect_FreeIcon(&data->icons[side][i].res, data->icons[side][i].actor);
            }
        }
    }
}

// Loads a Pokémon's icon and creates its actor
static CellActor *BattleRecordSelect_CreateIcon(CellActorUnit *unit, HeapID heapId, u32 vramType, u8 paletteOffset,
                                                u32 species, u32 form, u32 sex, BOOL egg, UIObjResource *res, u8 x,
                                                u8 y, u8 anim, u8 bgPriority, u8 priority) {
    UIObjResourceSetup setup;
    CellActor *actor;

    setup.vramType = vramType;
    setup.flags = 1;
    setup.arcId = ARCID_POKEICON;
    setup.paletteFile = PokemonIcon_GetPaletteFile();
    setup.charFile = PokemonParty_GetIconIndex(species, form, sex, egg);
    setup.cellFile = PokemonIcon_GetCellFile_Main();
    setup.animFile = getOBJTileMapping_MainEng();
    setup.paletteOffset = paletteOffset;
    setup.paletteStart = 0;
    setup.paletteCount = 3;
    UIObjResource_Load(res, &setup, unit, heapId);
    actor = UIObjResource_CreateActor(res, unit, x, y, anim, heapId);
    CellActor_SetBgPriority(actor, bgPriority);
    CellActor_SetPriority(actor, priority);
    CellActor_SetAutoAnim(actor, TRUE);
    CellActor_SetPalette(actor, PokemonIcon_GetPalette(species, form, sex, egg), 0);
    return actor;
}

static void BattleRecordSelect_FreeIcon(UIObjResource *res, CellActor *actor) {
    CellActor_Delete(actor);
    UIObjResource_Free(res);
}

// Sets the saved video's battle mode message and party layout from its mode
static void BattleRecordSelect_SetMode(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    u8 mode = data->mode;

    if (mode >= NELEMS(sModes)) {
        mode = 0;
    }
    data->modeMessage = sModes[mode].message;
    if (!sModes[mode].multi) {
        data->oneTrainerPerSide = TRUE;
    } else {
        data->oneTrainerPerSide = FALSE;
    }
}

static void BattleRecordSelect_LoadBG(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_BTL_REC_SEL, data->heapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 0, 0, 0x140, data->heapId);
    data->bgChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 1, 2, 0, FALSE, data->heapId);
    GFL_ArcToolFree(arc);
}

static void BattleRecordSelect_FreeBG(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    GFL_BGSystemFreeCharMemory(2, CHAR_POSITION(data->bgChars), CHAR_SIZE(data->bgChars));
}

// BG2's screens: the time limit's frame, and the frames of the saved video's parties
static void BattleRecordSelect_ShowTimerBG(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_BTL_REC_SEL, 2, 2, CHAR_POSITION(data->bgChars), 0, FALSE,
                                              data->heapId);
    GFL_BGSystemQueueScriptLoad(2);
    GFL_BGSystemMoveBGRequest(3, BG_MOVE_SET_Y, 0);
}

static void BattleRecordSelect_ShowPartiesBG(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_BTL_REC_SEL, 3, 2, CHAR_POSITION(data->bgChars), 0, FALSE,
                                              data->heapId);
    GFL_BGSystemQueueScriptLoad(2);
    GFL_BGSystemMoveBG(3, BG_MOVE_SET_Y, -8);
}

static void BattleRecordSelect_ShowMultiPartiesBG(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_BTL_REC_SEL, 4, 2, CHAR_POSITION(data->bgChars), 0, FALSE,
                                              data->heapId);
    GFL_BGSystemQueueScriptLoad(2);
    GFL_BGSystemMoveBG(3, BG_MOVE_SET_Y, -8);
}

static void BattleRecordSelect_ClearBG(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    GFL_BGSystemFillScriptAsync(2, 0);
}

// The sub screen's background, in the player's color
static void BattleRecordSelect_InitSubBG(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    u8 gender = getTrainerGender(GetGameDataPlayerInfo(param->gameData));
    int i;
    HeapID heapId;
    u32 palette;
    ArcTool *arc;

    G2S_BlendNone();
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_DispOn();
    GFL_BGSystemDisableAllB();
    GXS_SetGraphicsMode(GX_BGMODE_0);
    GFL_BGSystemDisableBGsB();
    for (i = 0; i < NELEMS(sBattleRecordSelectSubBGSetups); i++) {
        GFL_BGSystemCreateBG(sBattleRecordSelectSubBGSetups[i].bg, &sBattleRecordSelectSubBGSetups[i].setup,
                             sBattleRecordSelectSubBGSetups[i].mode);
        GFL_BGSystemClearBG(sBattleRecordSelectSubBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sBattleRecordSelectSubBGSetups[i].bg, sBattleRecordSelectSubBGSetups[i].enabled);
    }
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    heapId = data->heapId;
    palette = 1;
    if (gender != 1) {
        palette = 0;
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_C_GEAR, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, palette, 4, 0, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 2, 4, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 3, 4, 0, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadScript(4);
}

static void BattleRecordSelect_FreeSubBG(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    int i;

    for (i = 0; i < NELEMS(sBattleRecordSelectSubBGSetups); i++) {
        GFL_BGSystemReleaseBG(sBattleRecordSelectSubBGSetups[i].bg);
    }
    G2S_BlendNone();
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
}

// Loads an icon, which BattleRecordSelect_FreeDummyIcon frees once the palettes are copied for the fade
static void BattleRecordSelect_CreateDummyIcon(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    CellActorUnit *unit = BattleRecordSelectGraphic_GetCellActorUnit(data->graphic);

    data->dummyActor = BattleRecordSelect_CreateIcon(unit, data->heapId, CELL_ACTOR_VRAM_MAIN, 0, 1, 0, 0, FALSE,
                                                     &data->dummyResource, 0, 0, 0, 1, 1);
}

static void BattleRecordSelect_FreeDummyIcon(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    BattleRecordSelect_FreeIcon(&data->dummyResource, data->dummyActor);
}

// The fade of the main screen's BG and OBJ palettes, other than the last two of each
static void BattleRecordSelect_InitPaletteFade(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    data->tcbManagerWork =
        GFL_HeapAllocate(data->heapId, GFL_TCBManagerCalculationAllocSize(2), TRUE, "btl_rec_sel.c", 2403);
    data->tcbManager = GFL_TCBManagerCreate(2, data->tcbManagerWork);
    data->fade = PaletteFade_Create(data->heapId);
    PaletteFade_SetTransferAll(data->fade, TRUE);
    PaletteFade_AllocBuffer(data->fade, 0, 14 * 0x20, data->heapId);
    PaletteFade_AllocBuffer(data->fade, 2, 14 * 0x20, data->heapId);
    PaletteFade_LoadFromVRAM(data->fade, 0, 0, 14 * 0x20);
    PaletteFade_LoadFromVRAM(data->fade, 2, 0, 14 * 0x20);
    data->fadeState = FADE_STATE_IN;
    data->fadeRequest = FADE_REQUEST_NONE;
}

static void BattleRecordSelect_FreePaletteFade(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    PaletteFade_FreeBuffer(data->fade, 0);
    PaletteFade_FreeBuffer(data->fade, 2);
    PaletteFade_Free(data->fade);
    GFL_TCBManagerDelete(data->tcbManager);
    GFL_HeapFree(data->tcbManagerWork);
}

static void BattleRecordSelect_UpdatePaletteFade(BattleRecordSelectParam *param, BattleRecordSelectWork *data) {
    u16 mask;
    u8 i;

    GFL_TCBManagerUpdate(data->tcbManager);
    if (PaletteFade_GetActiveMask(data->fade) == 0) {
        switch (data->fadeState) {
        case FADE_STATE_FADING_IN:
            data->fadeState = FADE_STATE_IN;
            break;
        case FADE_STATE_FADING_OUT:
            data->fadeState = FADE_STATE_OUT;
            break;
        }
        switch (data->fadeRequest) {
        case FADE_REQUEST_IN:
            if (data->fadeState != FADE_STATE_FADING_IN) {
                mask = 0;
                for (i = 0; i < 14; i++) {
                    mask |= 1 << i;
                }
                PaletteFade_StartFade(data->fade, 1 << 0, mask, -2, 16, 0, GX_RGB(0, 0, 0), data->tcbManager);
                mask = 0;
                for (i = 0; i < 14; i++) {
                    mask |= 1 << i;
                }
                PaletteFade_StartFade(data->fade, 1 << 2, mask, -2, 16, 0, GX_RGB(0, 0, 0), data->tcbManager);
                data->fadeState = FADE_STATE_FADING_IN;
                data->fadeRequest = FADE_REQUEST_NONE;
            }
            break;
        case FADE_REQUEST_OUT:
            if (data->fadeState != FADE_STATE_FADING_OUT) {
                mask = 0;
                for (i = 0; i < 14; i++) {
                    mask |= 1 << i;
                }
                PaletteFade_StartFade(data->fade, 1 << 0, mask, -2, 0, 16, GX_RGB(0, 0, 0), data->tcbManager);
                mask = 0;
                for (i = 0; i < 14; i++) {
                    mask |= 1 << i;
                }
                PaletteFade_StartFade(data->fade, 1 << 2, mask, -2, 0, 16, GX_RGB(0, 0, 0), data->tcbManager);
                data->fadeState = FADE_STATE_FADING_OUT;
                data->fadeRequest = FADE_REQUEST_NONE;
            }
            break;
        }
    }
}

static void BattleRecordSelect_TransferPaletteFade(BattleRecordSelectWork *data) {
    PaletteFade_Transfer(data->fade);
}
