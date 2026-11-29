// The ROM names this file pms_input.c.
#include "app/easy_chat/easy_chat_input.h"
#include "types.h"
#include "app/easy_chat/easy_chat_input_data.h"
#include "app/easy_chat/easy_chat_input_initial_data.h"
#include "app/easy_chat/easy_chat_input_search.h"
#include "app/easy_chat/easy_chat_input_view.h"
#include "app/easy_chat/easy_chat_input_view_menu.h"
#include "app/ui/ui_scene.h"
#include "constants/sound.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_button_manager.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/easy_chat/easy_chat_input_param.h"
#include "system/sound/sound_system.h"
#include "system/system_easy_chat.h"

// The phrase input: the player writes one word, two words or a sentence, choosing each word from a group of words or
// from the words of an initial, in a window of words, with the keys or the touch screen. The names are ours, guessed

// What the cursor on the buttons is on
enum {
    BUTTON_POSITION_DECIDE,
    BUTTON_POSITION_CANCEL,
};

// The categories' cursor's places besides a category: the search, erase and back buttons, and no place
enum {
    CATEGORY_POSITION_SEARCH = 0xfc,
    CATEGORY_POSITION_ERASE,
    CATEGORY_POSITION_BACK,
    CATEGORY_POSITION_NONE,
};

// The word groups, and the sentence types the input offers
#define GROUP_COUNT 12
#define SENTENCE_TYPE_COUNT 5

// What a key or a touch on the word window does
enum {
    WORD_WINDOW_RESULT_NONE,
    WORD_WINDOW_RESULT_CURSOR,
    WORD_WINDOW_RESULT_SCROLL,
    WORD_WINDOW_RESULT_SCROLL_CURSOR,
    WORD_WINDOW_RESULT_IGNORE,
    WORD_WINDOW_RESULT_DECIDE,
};

// How many words the word window shows, two to a row
#define WORD_WINDOW_VISIBLE_WORDS 14
#define WORD_WINDOW_ROWS 6

typedef BOOL (*EasyChatInputMainProc)(EasyChatInputWork *work, u32 *seq);
typedef void (*EasyChatInputSubProc)(EasyChatInputWork *work, u32 *seq);
typedef void (*EasyChatInputKTChangeFunction)(EasyChatInputWork *work, u32 *seq);
typedef BOOL (*EasyChatInputCursorFunction)(EasyChatInputWork *work);

typedef struct {
    s16 type;
    s8 id;
    s8 count;
} EasyChatInputSentenceWork;

typedef struct {
    u16 top;
    u16 scrollMax;
    u16 wordMax;
    u8 x;
    u8 y;
    int scrollVector;
    u16 onBack;
    u16 selected;
} EasyChatInputWordWindow;

typedef struct {
    u8 pos;
    u8 max;
} EasyChatInputMenu;

struct EasyChatInputWork {
    EasyChatInputParam *param;
    u32 inputMode;
    EasyChatData sentence;
    u16 words[EASY_CHAT_SENTENCE_WORD_MAX];
    EasyChatInputView *vwk;
    EasyChatInputData *dwk;
    EasyChatInputSearch *search;
    int mainSequence;
    EasyChatInputMainProc mainProc;
    EasyChatInputMainProc nextProc;
    int subSequence;
    EasyChatInputSubProc subProc;
    u16 keyTrg;
    u16 keyCont;
    u16 keyRepeat;
    // The mode button's state: 0 while it is touched
    u32 modeButton;
    // Never read or written
    u32 padding40;
    ButtonManager *bmn;
    u16 buttonPosition;
    u16 editPosition;
    u16 categoryPosition;
    u16 categoryPositionPrevious;
    u16 categoryPositionSaved;
    EasyChatInputWordWindow wordWindow;
    EasyChatInputSentenceWork sentenceWork;
    u8 sentenceEditPositionMax;
    u8 categoryMode;
    u8 scrollBarHeld;
    EasyChatInputMenu menu;
    int keyMode;
    EasyChatInputKTChangeFunction ktChangeFunction;
    void *tcbMem;
    TCBManager *tcbManager;
};

static void EasyChatInput_ButtonCallback(u32 button, u32 event, void *work);
static EasyChatInputWork *EasyChatInput_ConstructWork(GameProc *proc, EasyChatInputParam *param);
static void EasyChatInput_SetupSentenceWork(EasyChatInputSentenceWork *swk, const EasyChatData *sentence);
static void EasyChatInput_SentenceIncrement(EasyChatInputSentenceWork *swk, EasyChatData *sentence);
static void EasyChatInput_SentenceDecrement(EasyChatInputSentenceWork *swk, EasyChatData *sentence);
static void EasyChatInput_SentenceSetDirect(EasyChatInputSentenceWork *swk, EasyChatData *sentence, int type);
static void EasyChatInput_DestructWork(EasyChatInputWork *work, GameProc *proc);
static void EasyChatInput_ChangeMainProc(EasyChatInputWork *work, EasyChatInputMainProc proc);
static BOOL EasyChatInput_KeyStatusChange(EasyChatInputWork *work, u32 *seq);
static void EasyChatInput_StartWordWindow(EasyChatInputWork *work);
static BOOL EasyChatInput_MainProcEditArea(EasyChatInputWork *work, u32 *seq);
static void EasyChatInput_EditAreaKTChange(EasyChatInputWork *work, u32 *seq);
static void EasyChatInput_CategoryKTChange(EasyChatInputWork *work, u32 *seq);
static void EasyChatInput_WordWindowKTChange(EasyChatInputWork *work, u32 *seq);
static BOOL EasyChatInput_WordKey(EasyChatInputWork *work, u32 *seq);
static s32 EasyChatInput_WordTouchSingle(EasyChatInputWork *work);
static s32 EasyChatInput_WordTouchDouble(EasyChatInputWork *work);
static s32 EasyChatInput_SentenceTouchArea(EasyChatInputWork *work);
static s32 EasyChatInput_SentenceTouchType(EasyChatInputWork *work);
static BOOL EasyChatInput_WordTouch(EasyChatInputWork *work, u32 *seq);
static BOOL EasyChatInput_MainProcWord(EasyChatInputWork *work, u32 *seq);
static BOOL EasyChatInput_DoubleWordKey(EasyChatInputWork *work, u32 *seq);
static BOOL EasyChatInput_MainProcDoubleWord(EasyChatInputWork *work, u32 *seq);
static BOOL EasyChatInput_SentenceKey(EasyChatInputWork *work, u32 *seq);
static BOOL EasyChatInput_SentenceTouch(EasyChatInputWork *work, u32 *seq);
static BOOL EasyChatInput_MainProcSentence(EasyChatInputWork *work, u32 *seq);
static BOOL EasyChatInput_MainProcCommandButton(EasyChatInputWork *work, u32 *seq);
static BOOL EasyChatInput_MainProcCategory(EasyChatInputWork *work, u32 *seq);
static void EasyChatInput_CategoryKey(EasyChatInputWork *work, u32 *seq);
static int EasyChatInput_CategoryTouchButtons(EasyChatInputWork *work);
static s32 EasyChatInput_TouchReturnButton(EasyChatInputWork *work);
static int EasyChatInput_CategoryTouchGroup(EasyChatInputWork *work);
static s32 EasyChatInput_CategoryTouchSearchButtons(EasyChatInputWork *work);
static int EasyChatInput_CategoryTouchInitial(EasyChatInputWork *work);
static void EasyChatInput_CategoryTouch(EasyChatInputWork *work, u32 *seq);
static void EasyChatInput_CategoryInput(EasyChatInputWork *work, u32 *seq);
static BOOL EasyChatInput_IsCategoryEnabled(EasyChatInputWork *work);
static BOOL EasyChatInput_CategoryMoveCursor(EasyChatInputWork *work);
static BOOL EasyChatInput_CategoryKeyGroup(EasyChatInputWork *work);
static BOOL EasyChatInput_CategoryKeyInitial(EasyChatInputWork *work);
static void EasyChatInput_SetupWordWindow(EasyChatInputWordWindow *ww, EasyChatInputWork *work);
static u32 EasyChatInput_WordWindowGetCursorPosition(const EasyChatInputWordWindow *ww);
static int EasyChatInput_WordWindowGetPosition(const EasyChatInputWordWindow *ww);
static int EasyChatInput_WordWindowGetScrollVector(const EasyChatInputWordWindow *ww);
static u16 EasyChatInput_WordWindowGetTop(const EasyChatInputWordWindow *ww);
static u16 EasyChatInput_WordWindowGetScrollMax(const EasyChatInputWordWindow *ww);
static BOOL EasyChatInput_MainProcWordWindow(EasyChatInputWork *work, u32 *seq);
static void EasyChatInput_WordWindowKey(EasyChatInputWork *work, u32 *seq);
static int EasyChatInput_WordWindowTouchWord(EasyChatInputWork *work);
static BOOL EasyChatInput_WordWindowTouchScrollBar(EasyChatInputWork *work);
static void EasyChatInput_WordWindowTouch(EasyChatInputWork *work, u32 *seq);
static void EasyChatInput_WordWindowInput(EasyChatInputWork *work, u32 *seq);
static int EasyChatInput_WordWindowCheckKey(EasyChatInputWordWindow *ww, u16 key);
static int EasyChatInput_WordWindowPageUp(EasyChatInputWordWindow *ww);
static int EasyChatInput_WordWindowPageDown(EasyChatInputWordWindow *ww);
static int EasyChatInput_WordWindowScrollBarUp(EasyChatInputView *vwk, EasyChatInputWordWindow *ww);
static int EasyChatInput_WordWindowScrollBarDown(EasyChatInputView *vwk, EasyChatInputWordWindow *ww);
static int EasyChatInput_WordWindowScrollBarMove(EasyChatInputView *vwk, EasyChatInputWordWindow *ww);
static BOOL EasyChatInput_SetSelectWord(EasyChatInputWork *work);
static BOOL EasyChatInput_MainProcQuit(EasyChatInputWork *work, u32 *seq);
static void EasyChatInput_SetSubProc(EasyChatInputWork *work, EasyChatInputSubProc proc);
static void EasyChatInput_QuitSubProc(EasyChatInputWork *work);
static void EasyChatInput_SubProcFadeIn(EasyChatInputWork *work, u32 *seq);
static void EasyChatInput_SubProcCommandOK(EasyChatInputWork *work, u32 *seq);
static void EasyChatInput_SubProcCommandCancel(EasyChatInputWork *work, u32 *seq);
static BOOL EasyChatInput_CheckInputComplete(EasyChatInputWork *work);
static void EasyChatInput_InitMenuState(EasyChatInputMenu *menu, u8 max, u8 pos);

const GameProcFunctions EASY_CHAT_INPUT_PROC_FUNCTIONS = {
    EasyChatInput_Init,
    EasyChatInput_Main,
    EasyChatInput_Exit,
};

enum {
    EASY_CHAT_INPUT_INIT_STEP_CREATE = 0,
    EASY_CHAT_INPUT_INIT_STEP_WAIT_INIT = 1,
    EASY_CHAT_INPUT_INIT_STEP_WAIT_EDIT_MODE = 2,
};

BOOL EasyChatInput_Init(GameProc *proc, u32 *state, void *param, void *data) {
    EasyChatInputWork *work;

    switch (*state) {
    case EASY_CHAT_INPUT_INIT_STEP_CREATE:
        GFL_OvlLoad(OVERLAY_APP_UI);
        GFL_HeapCreateChild(HEAPID_USER, HEAPID_EASY_CHAT_INPUT_SYSTEM, 0x18000);
        GFL_HeapCreateChild(HEAPID_USER, HEAPID_EASY_CHAT_INPUT, 0x32000);
        work = EasyChatInput_ConstructWork(proc, param);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_INIT);
        (*state)++;
        break;
    case EASY_CHAT_INPUT_INIT_STEP_WAIT_INIT:
        work = data;
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            if (work->inputMode == EASY_CHAT_INPUT_MODE_SENTENCE) {
                work->sentenceEditPositionMax = EasyChatInputView_GetSentenceEditPositionMax(work->vwk);
            } else {
                work->sentenceEditPositionMax = 0;
            }
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_KTCHANGE_EDITAREA);
            (*state)++;
        }
        break;
    case EASY_CHAT_INPUT_INIT_STEP_WAIT_EDIT_MODE:
        work = data;
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            EasyChatInput_ChangeMainProc(work, EasyChatInput_MainProcEditArea);
            GFL_NetSetIconScreen(TRUE, HEAPID_EASY_CHAT_INPUT);
            return TRUE;
        }
        break;
    }
    GFL_TCBManagerUpdate(work->tcbManager);
    return FALSE;
}

BOOL EasyChatInput_Main(GameProc *proc, u32 *state, void *param, void *data) {
    EasyChatInputWork *work = data;
    BOOL ret;

    work->keyTrg = GCTX_HIDGetPressedKeys();
    work->keyCont = GCTX_HIDGetHeldKeys();
    work->keyRepeat = GCTX_HIDGetTypedKeys();
    GFL_BMN_Main(work->bmn);
    if (work->subProc != NULL) {
        work->subProc(work, &work->subSequence);
        ret = FALSE;
    } else {
        ret = work->mainProc(work, &work->mainSequence);
    }
    GFL_TCBManagerUpdate(work->tcbManager);
    return ret;
}

enum {
    EASY_CHAT_INPUT_MODE_BUTTON_HELD = 0,
    EASY_CHAT_INPUT_MODE_BUTTON_RELEASED = 1,
};

static void EasyChatInput_ButtonCallback(u32 button, u32 event, void *data) {
    EasyChatInputWork *work = data;

    switch (event) {
    case BMN_EVENT_TOUCH:
        work->modeButton = button;
        break;
    case BMN_EVENT_RELEASE:
    case BMN_EVENT_SLIDEOUT:
        work->modeButton = EASY_CHAT_INPUT_MODE_BUTTON_RELEASED;
        break;
    case BMN_EVENT_HOLD:
        break;
    default:
        work->modeButton = EASY_CHAT_INPUT_MODE_BUTTON_RELEASED;
        break;
    }
}

BOOL EasyChatInput_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    EasyChatInput_DestructWork(data, proc);
    GFL_HeapDelete(HEAPID_EASY_CHAT_INPUT_SYSTEM);
    GFL_HeapDelete(HEAPID_EASY_CHAT_INPUT);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

static EasyChatInputWork *EasyChatInput_ConstructWork(GameProc *proc, EasyChatInputParam *param) {
    // The mode button, whose touch the button manager follows
    static const TouchRect sEasyChatInputModeButtonRects[] = {
        { 168, 192, 0, 48 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };

    EasyChatInputWork *work = GFL_ProcInitSubsystem(proc, sizeof(EasyChatInputWork), HEAPID_EASY_CHAT_INPUT_SYSTEM);

    work->param = param;
    work->inputMode = EasyChatInputParam_GetMode(param);
    work->keyMode = EasyChatInputParam_IsUsingTouch(work->param);
    EasyChatInputParam_GetResult(work->param, work->words, &work->sentence);
    if (work->inputMode == EASY_CHAT_INPUT_MODE_SENTENCE) {
        EasyChatInput_SetupSentenceWork(&work->sentenceWork, &work->sentence);
    }
    work->tcbMem = GFL_HeapAllocate(HEAPID_EASY_CHAT_INPUT_SYSTEM, GFL_TCBManagerCalculationAllocSize(5), FALSE,
                                    "pms_input.c", 595);
    work->tcbManager = GFL_TCBManagerCreate(5, work->tcbMem);
    work->dwk = EasyChatInputData_Create(HEAPID_EASY_CHAT_INPUT_SYSTEM, work->param);
    work->vwk = EasyChatInputView_Create(work, work->dwk);
    work->bmn = GFL_BMN_Create(sEasyChatInputModeButtonRects, EasyChatInput_ButtonCallback, work,
                               HEAPID_EASY_CHAT_INPUT_SYSTEM);
    work->categoryMode = EASY_CHAT_INPUT_CATEGORY_MODE_GROUP;
    work->subProc = NULL;
    work->subSequence = 0;
    work->editPosition = 0;
    work->buttonPosition = BUTTON_POSITION_DECIDE;
    work->modeButton = EASY_CHAT_INPUT_MODE_BUTTON_RELEASED;
    work->search = EasyChatInputSearch_Create(work, work->dwk, HEAPID_EASY_CHAT_INPUT_SYSTEM);
    EasyChatInput_SetSubProc(work, EasyChatInput_SubProcFadeIn);
    return work;
}

static void EasyChatInput_SetupSentenceWork(EasyChatInputSentenceWork *swk, const EasyChatData *sentence) {
    swk->type = EasyChatData_GetType(sentence);
    swk->count = EasyChatData_GetSentenceCount(swk->type);
    swk->id = EasyChatData_GetID(sentence);
}

static void EasyChatInput_SentenceIncrement(EasyChatInputSentenceWork *swk, EasyChatData *sentence) {
    swk->id++;
    if (swk->id >= swk->count) {
        swk->id = 0;
        swk->type++;
        if (swk->type >= SENTENCE_TYPE_COUNT) {
            swk->type = 0;
        }
        swk->count = EasyChatData_GetSentenceCount(swk->type);
    }
    EasyChatData_SetSentence(sentence, swk->type, swk->id);
}

static void EasyChatInput_SentenceDecrement(EasyChatInputSentenceWork *swk, EasyChatData *sentence) {
    swk->id--;
    if (swk->id < 0) {
        swk->type--;
        if (swk->type < 0) {
            swk->type = SENTENCE_TYPE_COUNT - 1;
        }
        swk->count = EasyChatData_GetSentenceCount(swk->type);
        swk->id = swk->count - 1;
    }
    EasyChatData_SetSentence(sentence, swk->type, swk->id);
}

static void EasyChatInput_SentenceSetDirect(EasyChatInputSentenceWork *swk, EasyChatData *sentence, int type) {
    swk->id = 0;
    swk->type = type;
    swk->count = EasyChatData_GetSentenceCount(swk->type);
    EasyChatData_SetSentence(sentence, swk->type, swk->id);
}

static void EasyChatInput_DestructWork(EasyChatInputWork *work, GameProc *proc) {
    EasyChatInputParam_SetUsingTouch(work->param, work->keyMode);
    GFL_BMN_Delete(work->bmn);
    EasyChatInputView_Delete(work->vwk);
    GFL_TCBManagerDelete(work->tcbManager);
    GFL_HeapFree(work->tcbMem);
    EasyChatInputData_Delete(work->dwk);
    EasyChatInputSearch_Delete(work->search);
    GFL_ProcReleaseSubsystem(proc);
}

static void EasyChatInput_ChangeMainProc(EasyChatInputWork *work, EasyChatInputMainProc proc) {
    work->mainProc = proc;
    work->mainSequence = 0;
    if (proc == EasyChatInput_MainProcEditArea) {
        EasyChatInputView_ChangeKTEditArea(work->vwk, work, work->dwk);
        work->ktChangeFunction = EasyChatInput_EditAreaKTChange;
    } else if (proc == EasyChatInput_MainProcCategory) {
        EasyChatInputView_ChangeKTCategory(work->vwk, work, work->dwk);
        work->ktChangeFunction = EasyChatInput_CategoryKTChange;
    } else if (proc == EasyChatInput_MainProcWordWindow) {
        EasyChatInputView_ChangeKTWordWindow(work->vwk, work, work->dwk);
        work->ktChangeFunction = EasyChatInput_WordWindowKTChange;
    } else {
        work->ktChangeFunction = NULL;
    }
}

static BOOL EasyChatInput_KeyStatusChange(EasyChatInputWork *work, u32 *seq) {
    if (work->keyMode == KEY_MODE_TOUCH) {
        if (GFL_HIDIsTouchHeld()) {
            return FALSE;
        }
        if (GCTX_HIDGetHeldKeys()) {
            work->keyMode = KEY_MODE_KEY;
            if (work->ktChangeFunction) {
                work->ktChangeFunction(work, seq);
            }
            return TRUE;
        }
    } else {
        if (GCTX_HIDGetHeldKeys()) {
            return FALSE;
        }
        if (GFL_HIDIsTouchHeld()) {
            work->keyMode = KEY_MODE_TOUCH;
            if (work->ktChangeFunction) {
                work->ktChangeFunction(work, seq);
            }
            return TRUE;
        }
    }
    return FALSE;
}

static void EasyChatInput_StartWordWindow(EasyChatInputWork *work) {
    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
    EasyChatInput_SetupWordWindow(&work->wordWindow, work);
    work->nextProc = EasyChatInput_MainProcWordWindow;
    EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CATEGORY_TO_WORD_WINDOW);
}

static BOOL EasyChatInput_MainProcEditArea(EasyChatInputWork *work, u32 *seq) {
    static const EasyChatInputMainProc sEasyChatInputEditAreaProcs[] = {
        EasyChatInput_MainProcWord,
        EasyChatInput_MainProcDoubleWord,
        EasyChatInput_MainProcSentence,
    };

    return sEasyChatInputEditAreaProcs[work->inputMode](work, seq);
}

static void EasyChatInput_EditAreaKTChange(EasyChatInputWork *work, u32 *seq) {
    EasyChatInputView_ChangeKTEditArea(work->vwk, work, work->dwk);
}

static void EasyChatInput_CategoryKTChange(EasyChatInputWork *work, u32 *seq) {
    EasyChatInputView_ChangeKTCategory(work->vwk, work, work->dwk);
}

static void EasyChatInput_WordWindowKTChange(EasyChatInputWork *work, u32 *seq) {
    EasyChatInputView_ChangeKTWordWindow(work->vwk, work, work->dwk);
}

enum {
    EASY_CHAT_INPUT_WORD_STEP_EDIT = 0,
    EASY_CHAT_INPUT_WORD_STEP_BUTTON = 1,
    EASY_CHAT_INPUT_WORD_STEP_START_OK = 2,
    EASY_CHAT_INPUT_WORD_STEP_START_CANCEL = 3,
    EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT = 4,
    EASY_CHAT_INPUT_WORD_STEP_WAIT_CATEGORY = 5,
    EASY_CHAT_INPUT_WORD_STEP_WAIT_COMMAND_BUTTON = 6,
};

static BOOL EasyChatInput_WordKey(EasyChatInputWork *work, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_WORD_STEP_EDIT:
        if (!EasyChatInputView_WaitCommandAll(work->vwk)) {
            break;
        }
        if (work->keyTrg & PAD_KEY_UP) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            work->buttonPosition = BUTTON_POSITION_CANCEL;
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_BUTTON);
            *seq = EASY_CHAT_INPUT_WORD_STEP_BUTTON;
        } else if (work->keyTrg & (PAD_KEY_DOWN | PAD_BUTTON_START)) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            work->buttonPosition = BUTTON_POSITION_DECIDE;
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_BUTTON);
            *seq = EASY_CHAT_INPUT_WORD_STEP_BUTTON;
        } else if (work->keyTrg & PAD_BUTTON_B) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            EasyChatInput_SetSubProc(work, EasyChatInput_SubProcCommandCancel);
        } else if (work->keyTrg & PAD_BUTTON_A) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            EasyChatInput_ResetCategoryPosition(work);
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_CATEGORY);
            *seq = EASY_CHAT_INPUT_WORD_STEP_WAIT_CATEGORY;
        }
        break;
    case EASY_CHAT_INPUT_WORD_STEP_BUTTON:
        if (!EasyChatInputView_WaitCommandAll(work->vwk)) {
            break;
        }
        if (work->keyTrg & PAD_KEY_UP) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (work->buttonPosition != BUTTON_POSITION_DECIDE) {
                work->buttonPosition ^= 1;
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
            } else {
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA_SELECT);
                *seq = EASY_CHAT_INPUT_WORD_STEP_EDIT;
            }
        } else if (work->keyTrg & PAD_KEY_DOWN) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (work->buttonPosition != BUTTON_POSITION_DECIDE) {
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA_SELECT);
                *seq = EASY_CHAT_INPUT_WORD_STEP_EDIT;
            } else {
                work->buttonPosition ^= 1;
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
            }
        } else if (work->keyTrg & PAD_BUTTON_START) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            work->buttonPosition = BUTTON_POSITION_DECIDE;
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
        } else if (work->keyTrg & PAD_BUTTON_A) {
            if (work->buttonPosition == BUTTON_POSITION_DECIDE) {
                if (EasyChatInput_CheckInputComplete(work)) {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                } else {
                    GFL_SoundSEPlay(SEQ_SE_BEEP);
                }
                *seq = EASY_CHAT_INPUT_WORD_STEP_START_OK;
            } else {
                GFL_SoundSEPlay(SEQ_SE_CANCEL1);
                *seq = EASY_CHAT_INPUT_WORD_STEP_START_CANCEL;
            }
        } else if (work->keyTrg & PAD_BUTTON_B) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            *seq = EASY_CHAT_INPUT_WORD_STEP_START_CANCEL;
        }
        break;
    case EASY_CHAT_INPUT_WORD_STEP_START_OK:
        *seq = EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT;
        EasyChatInput_SetSubProc(work, EasyChatInput_SubProcCommandOK);
        break;
    case EASY_CHAT_INPUT_WORD_STEP_START_CANCEL:
        *seq = EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT;
        EasyChatInput_SetSubProc(work, EasyChatInput_SubProcCommandCancel);
        break;
    case EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT:
        *seq = EASY_CHAT_INPUT_WORD_STEP_BUTTON;
        break;
    case EASY_CHAT_INPUT_WORD_STEP_WAIT_COMMAND_BUTTON:
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            EasyChatInput_ChangeMainProc(work, EasyChatInput_MainProcCommandButton);
        }
        break;
    case EASY_CHAT_INPUT_WORD_STEP_WAIT_CATEGORY:
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            EasyChatInput_ChangeMainProc(work, EasyChatInput_MainProcCategory);
        }
        break;
    }
    return FALSE;
}

enum {
    EASY_CHAT_INPUT_WORD_HIT_OK = 0,
    EASY_CHAT_INPUT_WORD_HIT_CANCEL = 1,
    EASY_CHAT_INPUT_WORD_HIT_FIRST_WORD = 2,
    EASY_CHAT_INPUT_WORD_HIT_SECOND_WORD = 3,
};

static s32 EasyChatInput_WordTouchSingle(EasyChatInputWork *work) {
    // The edit area's OK and quit buttons, and its words
    static const TouchRect sEasyChatInputWordSingleRects[] = {
        { 144, 168, 184, 255 },
        { 168, 192, 184, 255 },
        { 16, 32, 80, 176 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };

    return GFL_HIDGetTouchPressedRect(sEasyChatInputWordSingleRects);
}

static s32 EasyChatInput_WordTouchDouble(EasyChatInputWork *work) {
    static const TouchRect sEasyChatInputWordDoubleRects[] = {
        { 144, 168, 184, 255 }, { 168, 192, 184, 255 },      { 16, 32, 24, 120 },
        { 16, 32, 136, 232 },   { TOUCH_RECT_END, 0, 0, 0 },
    };

    return GFL_HIDGetTouchPressedRect(sEasyChatInputWordDoubleRects);
}

enum {
    EASY_CHAT_INPUT_SENTENCE_HIT_OK = 0,
    EASY_CHAT_INPUT_SENTENCE_HIT_CANCEL = 1,
    EASY_CHAT_INPUT_SENTENCE_HIT_PREVIOUS_LOWER = 2,
    EASY_CHAT_INPUT_SENTENCE_HIT_NEXT_LOWER = 3,
    EASY_CHAT_INPUT_SENTENCE_HIT_PREVIOUS_UPPER = 4,
    EASY_CHAT_INPUT_SENTENCE_HIT_NEXT_UPPER = 5,
    EASY_CHAT_INPUT_SENTENCE_HIT_FIRST_WORD = 6,
    EASY_CHAT_INPUT_SENTENCE_HIT_SECOND_WORD = 7,
};

static s32 EasyChatInput_SentenceTouchArea(EasyChatInputWork *work) {
    s32 hit;
    int count, i;
    u32 x, y;
    TouchRect rects[2] = {
        { TOUCH_RECT_END, 0, 0, 0 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };
    // The OK and quit buttons, the arrows that change the sentence on each side, and the sentence's arrows on the upper
    // screen
    static const TouchRect sEasyChatInputSentenceRects[] = {
        { 144, 168, 184, 255 }, { 168, 192, 184, 255 }, { 168, 192, 0, 24 },         { 168, 192, 144, 168 },
        { 8, 39, 0, 19 },       { 8, 39, 236, 255 },    { TOUCH_RECT_END, 0, 0, 0 },
    };

    if (!GFL_HIDIsTouchPressed()) {
        return -1;
    }
    hit = GFL_HIDGetTouchPressedRect(sEasyChatInputSentenceRects);
    if (hit != -1) {
        if (EasyChatInputParam_HasStartSentence(work->param)) {
            if (hit == EASY_CHAT_INPUT_SENTENCE_HIT_PREVIOUS_LOWER || hit == EASY_CHAT_INPUT_SENTENCE_HIT_NEXT_LOWER ||
                hit == EASY_CHAT_INPUT_SENTENCE_HIT_PREVIOUS_UPPER || hit == EASY_CHAT_INPUT_SENTENCE_HIT_NEXT_UPPER) {
                hit = -1;
            }
            return hit;
        }
        return hit;
    }
    count = EasyChatInputView_GetSentenceEditPositionMax(work->vwk);
    GFL_HIDGetTouchPressedPoint(&x, &y);
    for (i = 0; i < count; i++) {
        EasyChatInputView_GetSentenceWordArea(work->vwk, rects, i);
        if (GFL_HIDGetTouchRectAt(rects, x, y) != -1) {
            return i + EASY_CHAT_INPUT_SENTENCE_HIT_FIRST_WORD;
        }
    }
    return -1;
}

static s32 EasyChatInput_SentenceTouchType(EasyChatInputWork *work) {
    u32 x, y;
    s32 type;

    if (EasyChatInputParam_HasStartSentence(work->param)) {
        return -1;
    }
    if (!GFL_HIDGetTouchPressedPoint(&x, &y)) {
        return -1;
    }
    if (y <= 168 || (type = x / 24 - 1) < 0 || type >= SENTENCE_TYPE_COUNT) {
        type = -1;
    }
    return type;
}

static BOOL EasyChatInput_WordTouch(EasyChatInputWork *work, u32 *seq) {
    s32 hit;

    switch (*seq) {
    case EASY_CHAT_INPUT_WORD_STEP_EDIT:
    case EASY_CHAT_INPUT_WORD_STEP_BUTTON:
        if (work->inputMode == EASY_CHAT_INPUT_MODE_WORD) {
            hit = EasyChatInput_WordTouchSingle(work);
        } else {
            hit = EasyChatInput_WordTouchDouble(work);
        }
        switch (hit) {
        case EASY_CHAT_INPUT_WORD_HIT_OK:
            if (EasyChatInput_CheckInputComplete(work)) {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            } else {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
            }
            *seq = EASY_CHAT_INPUT_WORD_STEP_START_OK;
            break;
        case EASY_CHAT_INPUT_WORD_HIT_CANCEL:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            *seq = EASY_CHAT_INPUT_WORD_STEP_START_CANCEL;
            break;
        case EASY_CHAT_INPUT_WORD_HIT_FIRST_WORD:
        case EASY_CHAT_INPUT_WORD_HIT_SECOND_WORD:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            EasyChatInput_ResetCategoryPosition(work);
            work->editPosition = hit - EASY_CHAT_INPUT_WORD_HIT_FIRST_WORD;
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_CATEGORY);
            *seq = EASY_CHAT_INPUT_WORD_STEP_WAIT_CATEGORY;
            break;
        }
        break;
    case EASY_CHAT_INPUT_WORD_STEP_START_OK:
        *seq = EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT;
        EasyChatInput_SetSubProc(work, EasyChatInput_SubProcCommandOK);
        break;
    case EASY_CHAT_INPUT_WORD_STEP_START_CANCEL:
        *seq = EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT;
        EasyChatInput_SetSubProc(work, EasyChatInput_SubProcCommandCancel);
        break;
    case EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT:
        *seq = EASY_CHAT_INPUT_WORD_STEP_EDIT;
        break;
    case EASY_CHAT_INPUT_WORD_STEP_WAIT_CATEGORY:
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            EasyChatInput_ChangeMainProc(work, EasyChatInput_MainProcCategory);
        }
        break;
    }
    return FALSE;
}

static BOOL EasyChatInput_MainProcWord(EasyChatInputWork *work, u32 *seq) {
    if (*seq <= EASY_CHAT_INPUT_WORD_STEP_BUTTON && EasyChatInput_KeyStatusChange(work, seq) &&
        work->keyMode == KEY_MODE_KEY) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return FALSE;
    }
    if (work->keyMode == KEY_MODE_KEY) {
        return EasyChatInput_WordKey(work, seq);
    }
    return EasyChatInput_WordTouch(work, seq);
}

static BOOL EasyChatInput_DoubleWordKey(EasyChatInputWork *work, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_WORD_STEP_EDIT:
        if (!EasyChatInputView_WaitCommandAll(work->vwk)) {
            break;
        }
        if (work->keyTrg & PAD_KEY_UP) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            work->buttonPosition = BUTTON_POSITION_CANCEL;
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_BUTTON);
            *seq = EASY_CHAT_INPUT_WORD_STEP_BUTTON;
        } else if (work->keyTrg & (PAD_KEY_DOWN | PAD_BUTTON_START)) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            work->buttonPosition = BUTTON_POSITION_DECIDE;
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_BUTTON);
            *seq = EASY_CHAT_INPUT_WORD_STEP_BUTTON;
        } else if (work->keyTrg & PAD_KEY_LEFT) {
            if (work->editPosition != 0) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                work->editPosition = 0;
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_EDITAREA_CURSOR);
            }
        } else if (work->keyTrg & PAD_KEY_RIGHT) {
            if (work->editPosition == 0) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                work->editPosition = 1;
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_EDITAREA_CURSOR);
            }
        } else if (work->keyTrg & PAD_BUTTON_B) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            EasyChatInput_SetSubProc(work, EasyChatInput_SubProcCommandCancel);
        } else if (work->keyTrg & PAD_BUTTON_A) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            EasyChatInput_ResetCategoryPosition(work);
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_CATEGORY);
            *seq = EASY_CHAT_INPUT_WORD_STEP_WAIT_CATEGORY;
        }
        break;
    case EASY_CHAT_INPUT_WORD_STEP_BUTTON:
        if (!EasyChatInputView_WaitCommandAll(work->vwk)) {
            break;
        }
        if (work->keyTrg & PAD_KEY_UP) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (work->buttonPosition != BUTTON_POSITION_DECIDE) {
                work->buttonPosition ^= 1;
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
            } else {
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA_SELECT);
                *seq = EASY_CHAT_INPUT_WORD_STEP_EDIT;
            }
        } else if (work->keyTrg & PAD_KEY_DOWN) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (work->buttonPosition != BUTTON_POSITION_DECIDE) {
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA_SELECT);
                *seq = EASY_CHAT_INPUT_WORD_STEP_EDIT;
            } else {
                work->buttonPosition ^= 1;
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
            }
        } else if (work->keyTrg & PAD_BUTTON_START) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            work->buttonPosition = BUTTON_POSITION_DECIDE;
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
        } else if (work->keyTrg & PAD_BUTTON_A) {
            if (work->buttonPosition == BUTTON_POSITION_DECIDE) {
                if (EasyChatInput_CheckInputComplete(work)) {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                } else {
                    GFL_SoundSEPlay(SEQ_SE_BEEP);
                }
                *seq = EASY_CHAT_INPUT_WORD_STEP_START_OK;
            } else {
                GFL_SoundSEPlay(SEQ_SE_CANCEL1);
                *seq = EASY_CHAT_INPUT_WORD_STEP_START_CANCEL;
            }
        } else if (work->keyTrg & PAD_BUTTON_B) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            *seq = EASY_CHAT_INPUT_WORD_STEP_START_CANCEL;
        }
        break;
    case EASY_CHAT_INPUT_WORD_STEP_START_OK:
        *seq = EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT;
        EasyChatInput_SetSubProc(work, EasyChatInput_SubProcCommandOK);
        break;
    case EASY_CHAT_INPUT_WORD_STEP_START_CANCEL:
        *seq = EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT;
        EasyChatInput_SetSubProc(work, EasyChatInput_SubProcCommandCancel);
        break;
    case EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT:
        *seq = EASY_CHAT_INPUT_WORD_STEP_BUTTON;
        break;
    case EASY_CHAT_INPUT_WORD_STEP_WAIT_COMMAND_BUTTON:
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            EasyChatInput_ChangeMainProc(work, EasyChatInput_MainProcCommandButton);
        }
        break;
    case EASY_CHAT_INPUT_WORD_STEP_WAIT_CATEGORY:
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            EasyChatInput_ChangeMainProc(work, EasyChatInput_MainProcCategory);
        }
        break;
    }
    return FALSE;
}

static BOOL EasyChatInput_MainProcDoubleWord(EasyChatInputWork *work, u32 *seq) {
    if (*seq <= EASY_CHAT_INPUT_WORD_STEP_BUTTON && EasyChatInput_KeyStatusChange(work, seq) &&
        work->keyMode == KEY_MODE_KEY) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return FALSE;
    }
    if (work->keyMode == KEY_MODE_KEY) {
        return EasyChatInput_DoubleWordKey(work, seq);
    }
    return EasyChatInput_WordTouch(work, seq);
}

enum {
    EASY_CHAT_INPUT_SENTENCE_STEP_INIT = 0,
    EASY_CHAT_INPUT_SENTENCE_STEP_EDIT = 1,
    EASY_CHAT_INPUT_SENTENCE_STEP_BUTTON = 2,
    EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_UPDATE = 3,
    EASY_CHAT_INPUT_SENTENCE_STEP_START_OK = 4,
    EASY_CHAT_INPUT_SENTENCE_STEP_START_CANCEL = 5,
    EASY_CHAT_INPUT_SENTENCE_STEP_RESUME_BUTTON = 6,
    EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_COMMAND_BUTTON = 7,
    EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_CATEGORY = 8,
};

static BOOL EasyChatInput_SentenceKey(EasyChatInputWork *work, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_SENTENCE_STEP_INIT:
        work->sentenceEditPositionMax = EasyChatInputView_GetSentenceEditPositionMax(work->vwk);
        *seq = EASY_CHAT_INPUT_SENTENCE_STEP_EDIT;
        // fallthrough
    case EASY_CHAT_INPUT_SENTENCE_STEP_EDIT:
        if (EasyChatInputParam_HasStartSentence(work->param)) {
            if (work->keyRepeat & PAD_KEY_LEFT) {
                break;
            }
            if (work->keyRepeat & PAD_KEY_RIGHT) {
                break;
            }
        }
        if (work->keyTrg & PAD_KEY_UP) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (work->editPosition == 0) {
                work->buttonPosition = BUTTON_POSITION_CANCEL;
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_BUTTON);
                *seq = EASY_CHAT_INPUT_SENTENCE_STEP_BUTTON;
            } else if (work->sentenceEditPositionMax > 1 && work->editPosition != 0) {
                work->editPosition--;
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_EDITAREA_CURSOR);
            }
        } else if (work->keyTrg & PAD_KEY_DOWN) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (work->sentenceEditPositionMax > 1 && work->editPosition < work->sentenceEditPositionMax - 1) {
                work->editPosition++;
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_EDITAREA_CURSOR);
            } else {
                work->buttonPosition = BUTTON_POSITION_DECIDE;
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_BUTTON);
                *seq = EASY_CHAT_INPUT_SENTENCE_STEP_BUTTON;
            }
        } else if ((work->keyTrg & PAD_BUTTON_START) ||
                   ((work->keyTrg & PAD_BUTTON_A) && work->sentenceEditPositionMax == 0)) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            work->buttonPosition = BUTTON_POSITION_DECIDE;
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_BUTTON);
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_BUTTON;
        } else if (work->keyRepeat & PAD_KEY_LEFT) {
            GFL_SoundSEPlay(SEQ_SE_SYS_37);
            work->editPosition = 0;
            EasyChatInput_SentenceDecrement(&work->sentenceWork, &work->sentence);
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA);
            EasyChatInputView_SetSentenceArrow(work->vwk, EASY_CHAT_INPUT_VIEW_SENTENCE_ARROW_PREVIOUS);
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_UPDATE;
        } else if (work->keyRepeat & PAD_KEY_RIGHT) {
            GFL_SoundSEPlay(SEQ_SE_SYS_37);
            work->editPosition = 0;
            EasyChatInput_SentenceIncrement(&work->sentenceWork, &work->sentence);
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA);
            EasyChatInputView_SetSentenceArrow(work->vwk, EASY_CHAT_INPUT_VIEW_SENTENCE_ARROW_NEXT);
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_UPDATE;
        } else if (work->keyTrg & PAD_BUTTON_B) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            EasyChatInput_SetSubProc(work, EasyChatInput_SubProcCommandCancel);
        } else if (work->keyTrg & PAD_BUTTON_A) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            EasyChatInput_ResetCategoryPosition(work);
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_CATEGORY);
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_CATEGORY;
        }
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_UPDATE:
        if (EasyChatInputView_WaitCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA)) {
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_INIT;
        }
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_BUTTON:
        if (!EasyChatInputView_WaitCommandAll(work->vwk)) {
            break;
        }
        if (work->keyTrg & PAD_KEY_UP) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (work->buttonPosition != BUTTON_POSITION_DECIDE) {
                work->buttonPosition ^= 1;
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
            } else {
                work->editPosition = work->sentenceEditPositionMax != 0 ? work->sentenceEditPositionMax - 1 : 0;
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA_SELECT);
                *seq = EASY_CHAT_INPUT_SENTENCE_STEP_INIT;
            }
        } else if (work->keyTrg & PAD_KEY_DOWN) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (work->buttonPosition != BUTTON_POSITION_DECIDE) {
                work->editPosition = 0;
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA_SELECT);
                *seq = EASY_CHAT_INPUT_SENTENCE_STEP_INIT;
            } else {
                work->buttonPosition ^= 1;
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
            }
        } else if (work->keyTrg & PAD_BUTTON_START) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            work->buttonPosition = BUTTON_POSITION_DECIDE;
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
        } else if (work->keyTrg & PAD_BUTTON_A) {
            if (work->buttonPosition == BUTTON_POSITION_DECIDE) {
                if (EasyChatInput_CheckInputComplete(work)) {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                } else {
                    GFL_SoundSEPlay(SEQ_SE_BEEP);
                }
                *seq = EASY_CHAT_INPUT_SENTENCE_STEP_START_OK;
            } else {
                GFL_SoundSEPlay(SEQ_SE_CANCEL1);
                *seq = EASY_CHAT_INPUT_SENTENCE_STEP_START_CANCEL;
            }
        } else if (work->keyTrg & PAD_BUTTON_B) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_START_CANCEL;
        }
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_START_OK:
        *seq = EASY_CHAT_INPUT_SENTENCE_STEP_RESUME_BUTTON;
        EasyChatInput_SetSubProc(work, EasyChatInput_SubProcCommandOK);
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_START_CANCEL:
        *seq = EASY_CHAT_INPUT_SENTENCE_STEP_RESUME_BUTTON;
        EasyChatInput_SetSubProc(work, EasyChatInput_SubProcCommandCancel);
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_RESUME_BUTTON:
        *seq = EASY_CHAT_INPUT_SENTENCE_STEP_BUTTON;
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_COMMAND_BUTTON:
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            EasyChatInput_ChangeMainProc(work, EasyChatInput_MainProcCommandButton);
        }
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_CATEGORY:
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            EasyChatInput_ChangeMainProc(work, EasyChatInput_MainProcCategory);
        }
        break;
    }
    return FALSE;
}

static BOOL EasyChatInput_SentenceTouch(EasyChatInputWork *work, u32 *seq) {
    s32 hit;

    switch (*seq) {
    case EASY_CHAT_INPUT_SENTENCE_STEP_INIT:
        work->sentenceEditPositionMax = EasyChatInputView_GetSentenceEditPositionMax(work->vwk);
        *seq = EASY_CHAT_INPUT_SENTENCE_STEP_EDIT;
        // fallthrough
    case EASY_CHAT_INPUT_SENTENCE_STEP_EDIT:
    case EASY_CHAT_INPUT_SENTENCE_STEP_BUTTON:
        hit = EasyChatInput_SentenceTouchType(work);
        if (hit > -1) {
            work->editPosition = 0;
            EasyChatInput_SentenceSetDirect(&work->sentenceWork, &work->sentence, hit);
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_UPDATE;
            break;
        }
        hit = EasyChatInput_SentenceTouchArea(work);
        switch (hit) {
        case EASY_CHAT_INPUT_SENTENCE_HIT_OK:
            if (EasyChatInput_CheckInputComplete(work)) {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            } else {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
            }
            work->buttonPosition = BUTTON_POSITION_DECIDE;
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA);
            *seq = hit + EASY_CHAT_INPUT_SENTENCE_STEP_START_OK;
            break;
        case EASY_CHAT_INPUT_SENTENCE_HIT_CANCEL:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            work->buttonPosition = BUTTON_POSITION_CANCEL;
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA);
            *seq = hit + EASY_CHAT_INPUT_SENTENCE_STEP_START_OK;
            break;
        case EASY_CHAT_INPUT_SENTENCE_HIT_PREVIOUS_LOWER:
        case EASY_CHAT_INPUT_SENTENCE_HIT_PREVIOUS_UPPER:
            GFL_SoundSEPlay(SEQ_SE_SYS_37);
            work->editPosition = 0;
            EasyChatInput_SentenceDecrement(&work->sentenceWork, &work->sentence);
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA);
            EasyChatInputView_SetSentenceArrow(work->vwk, EASY_CHAT_INPUT_VIEW_SENTENCE_ARROW_PREVIOUS);
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_UPDATE;
            break;
        case EASY_CHAT_INPUT_SENTENCE_HIT_NEXT_LOWER:
        case EASY_CHAT_INPUT_SENTENCE_HIT_NEXT_UPPER:
            GFL_SoundSEPlay(SEQ_SE_SYS_37);
            work->editPosition = 0;
            EasyChatInput_SentenceIncrement(&work->sentenceWork, &work->sentence);
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA);
            EasyChatInputView_SetSentenceArrow(work->vwk, EASY_CHAT_INPUT_VIEW_SENTENCE_ARROW_NEXT);
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_UPDATE;
            break;
        case EASY_CHAT_INPUT_SENTENCE_HIT_FIRST_WORD:
        case EASY_CHAT_INPUT_SENTENCE_HIT_SECOND_WORD:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            EasyChatInput_ResetCategoryPosition(work);
            work->editPosition = hit - EASY_CHAT_INPUT_SENTENCE_HIT_FIRST_WORD;
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_CATEGORY);
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_CATEGORY;
            break;
        }
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_UPDATE:
        if (EasyChatInputView_WaitCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA)) {
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_INIT;
        }
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_START_OK:
        *seq = EASY_CHAT_INPUT_SENTENCE_STEP_RESUME_BUTTON;
        EasyChatInput_SetSubProc(work, EasyChatInput_SubProcCommandOK);
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_START_CANCEL:
        *seq = EASY_CHAT_INPUT_SENTENCE_STEP_RESUME_BUTTON;
        EasyChatInput_SetSubProc(work, EasyChatInput_SubProcCommandCancel);
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_RESUME_BUTTON:
        *seq = EASY_CHAT_INPUT_SENTENCE_STEP_BUTTON;
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_COMMAND_BUTTON:
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            EasyChatInput_ChangeMainProc(work, EasyChatInput_MainProcCommandButton);
        }
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_CATEGORY:
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            EasyChatInput_ChangeMainProc(work, EasyChatInput_MainProcCategory);
        }
        break;
    }
    return FALSE;
}

static BOOL EasyChatInput_MainProcSentence(EasyChatInputWork *work, u32 *seq) {
    if (*seq <= EASY_CHAT_INPUT_SENTENCE_STEP_BUTTON && EasyChatInput_KeyStatusChange(work, seq) &&
        work->keyMode == KEY_MODE_KEY) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return FALSE;
    }
    if (work->keyMode == KEY_MODE_KEY) {
        return EasyChatInput_SentenceKey(work, seq);
    }
    return EasyChatInput_SentenceTouch(work, seq);
}

enum {
    EASY_CHAT_INPUT_COMMAND_STEP_INPUT = 0,
    EASY_CHAT_INPUT_COMMAND_STEP_START_OK = 1,
    EASY_CHAT_INPUT_COMMAND_STEP_START_CANCEL = 2,
    EASY_CHAT_INPUT_COMMAND_STEP_RESUME_OK = 3,
    EASY_CHAT_INPUT_COMMAND_STEP_RESUME_CANCEL = 4,
    EASY_CHAT_INPUT_COMMAND_STEP_WAIT_EDIT = 5,
};

static BOOL EasyChatInput_MainProcCommandButton(EasyChatInputWork *work, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_COMMAND_STEP_INPUT:
        if (!EasyChatInputView_WaitCommandAll(work->vwk)) {
            break;
        }
        if (work->keyTrg & PAD_KEY_UP) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (work->buttonPosition != BUTTON_POSITION_DECIDE) {
                work->buttonPosition ^= 1;
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
            } else {
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA_SELECT);
                *seq = EASY_CHAT_INPUT_COMMAND_STEP_INPUT;
            }
        } else if (work->keyTrg & PAD_KEY_DOWN) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (work->buttonPosition != BUTTON_POSITION_DECIDE) {
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA_SELECT);
                *seq = EASY_CHAT_INPUT_COMMAND_STEP_INPUT;
            } else {
                work->buttonPosition ^= 1;
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
            }
        } else if (work->keyTrg & PAD_BUTTON_START) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            work->buttonPosition = BUTTON_POSITION_DECIDE;
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
        } else if (work->keyTrg & PAD_BUTTON_A) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            if (work->buttonPosition == BUTTON_POSITION_DECIDE) {
                *seq = EASY_CHAT_INPUT_COMMAND_STEP_START_OK;
            } else {
                *seq = EASY_CHAT_INPUT_COMMAND_STEP_START_CANCEL;
            }
        } else if (work->keyTrg & PAD_BUTTON_B) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            *seq = EASY_CHAT_INPUT_COMMAND_STEP_START_CANCEL;
        }
        break;
    case EASY_CHAT_INPUT_COMMAND_STEP_START_OK:
        *seq = EASY_CHAT_INPUT_COMMAND_STEP_RESUME_OK;
        EasyChatInput_SetSubProc(work, EasyChatInput_SubProcCommandOK);
        break;
    case EASY_CHAT_INPUT_COMMAND_STEP_START_CANCEL:
        *seq = EASY_CHAT_INPUT_COMMAND_STEP_RESUME_CANCEL;
        EasyChatInput_SetSubProc(work, EasyChatInput_SubProcCommandCancel);
        break;
    case EASY_CHAT_INPUT_COMMAND_STEP_RESUME_OK:
    case EASY_CHAT_INPUT_COMMAND_STEP_RESUME_CANCEL:
        *seq = EASY_CHAT_INPUT_COMMAND_STEP_INPUT;
        break;
    case EASY_CHAT_INPUT_COMMAND_STEP_WAIT_EDIT:
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            EasyChatInput_ChangeMainProc(work, EasyChatInput_MainProcEditArea);
        }
        break;
    }
    return FALSE;
}

enum {
    EASY_CHAT_INPUT_CATEGORY_STEP_INPUT = 0,
    EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_ERASE_FLASH = 1,
    EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION = 2,
    EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_NEXT_PROC = 3,
    EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_MODE_ENABLE = 4,
};

static BOOL EasyChatInput_MainProcCategory(EasyChatInputWork *work, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_CATEGORY_STEP_INPUT:
        if (EasyChatInputView_WaitCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY_CURSOR) &&
            EasyChatInputView_WaitCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY) &&
            EasyChatInputView_WaitCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_FLASH_SEARCH_ERASE)) {
            EasyChatInput_CategoryInput(work, seq);
        }
        break;
    case EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_ERASE_FLASH:
        if (EasyChatInputView_WaitCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_FLASH_SEARCH_ERASE)) {
            if (work->categoryPositionSaved != CATEGORY_POSITION_ERASE) {
                work->categoryPosition = work->categoryPositionSaved;
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY_CURSOR);
            }
            *seq = EASY_CHAT_INPUT_CATEGORY_STEP_INPUT;
        }
        break;
    case EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION:
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            if (work->nextProc == EasyChatInput_MainProcEditArea) {
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_KTCHANGE_EDITAREA);
            }
            *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_NEXT_PROC;
        }
        break;
    case EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_NEXT_PROC:
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            EasyChatInput_ChangeMainProc(work, work->nextProc);
        }
        break;
    case EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_MODE_ENABLE:
        if (EasyChatInputView_WaitCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE_ENABLE)) {
            *seq = EASY_CHAT_INPUT_CATEGORY_STEP_INPUT;
        }
        break;
    }
    return FALSE;
}

static void EasyChatInput_CategoryKey(EasyChatInputWork *work, u32 *seq) {
    if ((work->keyTrg & PAD_BUTTON_START) && work->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
        work->categoryPosition = CATEGORY_POSITION_SEARCH;
        if (EasyChatInputSearch_Search(work->search)) {
            EasyChatInput_StartWordWindow(work);
            *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION;
        } else {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY_CURSOR);
        }
        return;
    }
    if (work->modeButton == EASY_CHAT_INPUT_MODE_BUTTON_HELD || (work->keyTrg & PAD_BUTTON_SELECT)) {
        GFL_SoundSEPlay(SEQ_SE_SELECT4);
        work->categoryMode ^= 1;
        EasyChatInput_ResetCategoryPosition(work);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE_ENABLE);
        *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_MODE_ENABLE;
        return;
    }
    if (work->keyTrg & PAD_BUTTON_B) {
        if (work->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL && EasyChatInputSearch_DelChar(work->search)) {
            work->categoryPositionSaved = work->categoryPosition;
            *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_ERASE_FLASH;
            if (work->categoryPosition != CATEGORY_POSITION_ERASE) {
                work->categoryPosition = CATEGORY_POSITION_ERASE;
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY_CURSOR);
            }
            GFL_SoundSEPlay(SEQ_SE_CANCEL3);
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_FLASH_SEARCH_ERASE);
            EasyChatInputSearch_Search(work->search);
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE);
            return;
        }
        if (work->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL &&
            work->categoryPosition != CATEGORY_POSITION_BACK) {
            work->categoryPosition = CATEGORY_POSITION_BACK;
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY_CURSOR);
        }
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CATEGORY_TO_EDITAREA);
        work->nextProc = EasyChatInput_MainProcEditArea;
        *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION;
        return;
    }
    if (work->keyTrg & PAD_BUTTON_A) {
        if (work->categoryPosition == CATEGORY_POSITION_SEARCH) {
            if (EasyChatInputSearch_Search(work->search)) {
                EasyChatInput_StartWordWindow(work);
                *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION;
            } else {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
            }
        } else if (work->categoryPosition == CATEGORY_POSITION_ERASE) {
            if (work->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL &&
                EasyChatInputSearch_DelChar(work->search)) {
                work->categoryPositionSaved = work->categoryPosition;
                *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_ERASE_FLASH;
                GFL_SoundSEPlay(SEQ_SE_CANCEL3);
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_FLASH_SEARCH_ERASE);
                EasyChatInputSearch_Search(work->search);
                EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE);
            } else {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
            }
        } else if (work->categoryPosition == CATEGORY_POSITION_BACK) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CATEGORY_TO_EDITAREA);
            work->nextProc = EasyChatInput_MainProcEditArea;
            *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION;
        } else if (work->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY);
            if (EasyChatInput_IsCategoryEnabled(work)) {
                EasyChatInput_StartWordWindow(work);
                *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION;
            } else {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
            }
        } else {
            EasyChatInputSearch_AddChar(work->search, work->categoryPosition);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            EasyChatInputSearch_Search(work->search);
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE);
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY);
        }
        return;
    }
    if (EasyChatInput_CategoryMoveCursor(work)) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY_CURSOR);
    }
}

enum {
    EASY_CHAT_INPUT_CATEGORY_BUTTON_NONE = 0,
    EASY_CHAT_INPUT_CATEGORY_BUTTON_BACK = 1,
    EASY_CHAT_INPUT_CATEGORY_BUTTON_MODE = 2,
};

enum {
    EASY_CHAT_INPUT_CATEGORY_HIT_BACK = 0,
    EASY_CHAT_INPUT_CATEGORY_HIT_MODE = 1,
};

static int EasyChatInput_CategoryTouchButtons(EasyChatInputWork *work) {
    // The categories' back and mode buttons
    static const TouchRect sEasyChatInputCategoryButtonRects[] = {
        { 168, 192, 232, 0 },
        { 168, 192, 0, 40 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };

    s32 hit = GFL_HIDGetTouchPressedRect(sEasyChatInputCategoryButtonRects);

    if (hit == -1) {
        return EASY_CHAT_INPUT_CATEGORY_BUTTON_NONE;
    }
    switch (hit) {
    case EASY_CHAT_INPUT_CATEGORY_HIT_BACK:
        return EASY_CHAT_INPUT_CATEGORY_BUTTON_BACK;
    case EASY_CHAT_INPUT_CATEGORY_HIT_MODE:
        if (work->modeButton == EASY_CHAT_INPUT_MODE_BUTTON_HELD) {
            return EASY_CHAT_INPUT_CATEGORY_BUTTON_MODE;
        }
        break;
    }
    return EASY_CHAT_INPUT_CATEGORY_BUTTON_NONE;
}

static s32 EasyChatInput_TouchReturnButton(EasyChatInputWork *work) {
    static const TouchRect sEasyChatInputReturnButtonRects[] = {
        { 168, 191, 232, 255 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };

    return GFL_HIDGetTouchPressedRect(sEasyChatInputReturnButtonRects);
}

static int EasyChatInput_CategoryTouchGroup(EasyChatInputWork *work) {
    u32 x, y;
    int row, col;
    TouchRect rects[2] = {
        { TOUCH_RECT_END, 0, 0, 0 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };

    if (!GFL_HIDIsTouchPressed()) {
        return -1;
    }
    GFL_HIDGetTouchPressedPoint(&x, &y);
    for (row = 0; row < 4; row++) {
        rects[0].top = row * 24 + 56;
        rects[0].bottom = rects[0].top + 16;
        for (col = 0; col < 3; col++) {
            rects[0].left = col * 80 + 12;
            rects[0].right = rects[0].left + 72;
            if (GFL_HIDGetTouchRectAt(rects, x, y) != -1) {
                return row * 3 + col;
            }
        }
    }
    return -1;
}

static s32 EasyChatInput_CategoryTouchSearchButtons(EasyChatInputWork *work) {
    TouchRect rects[4] = {
        { 168, 192, 40, 112 },
        { 168, 192, 112, 184 },
        { 168, 192, 184, 0 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };

    return GFL_HIDGetTouchPressedRect(rects);
}

static int EasyChatInput_CategoryTouchInitial(EasyChatInputWork *work) {
    int count = EasyChatInputInitial_GetCount();
    int i;

    for (i = 0; i < count; i++) {
        TouchRect rects[2] = {
            { 0, 0, 0, 0 },
            { TOUCH_RECT_END, 0, 0, 0 },
        };
        u32 x, y;

        EasyChatInputInitial_GetPosition(i, &x, &y);
        rects[0].top = y + 48;
        rects[0].bottom = y + 64;
        rects[0].left = x + 8;
        rects[0].right = x + 24;
        if (GFL_HIDGetTouchPressedRect(rects) != -1) {
            return i;
        }
    }
    return -1;
}

static void EasyChatInput_CategoryTouch(EasyChatInputWork *work, u32 *seq) {
    int pos;

    switch (EasyChatInput_CategoryTouchButtons(work)) {
    case EASY_CHAT_INPUT_CATEGORY_BUTTON_BACK:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CATEGORY_TO_EDITAREA);
        work->nextProc = EasyChatInput_MainProcEditArea;
        *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION;
        return;
    case EASY_CHAT_INPUT_CATEGORY_BUTTON_MODE:
        GFL_SoundSEPlay(SEQ_SE_SELECT4);
        work->categoryMode ^= 1;
        EasyChatInput_ResetCategoryPosition(work);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE_ENABLE);
        *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_MODE_ENABLE;
        return;
    }
    if (work->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
        pos = EasyChatInput_CategoryTouchGroup(work);
        if (pos < 0) {
            return;
        }
        work->categoryPosition = pos;
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY);
        if (pos >= GROUP_COUNT || EasyChatInputData_GetCategoryWordCount(work->dwk, work->categoryPosition) == 0) {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
            return;
        }
        EasyChatInput_StartWordWindow(work);
        *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION;
        return;
    }
    pos = EasyChatInput_CategoryTouchInitial(work);
    if (pos > -1) {
        work->categoryPosition = pos;
        EasyChatInputSearch_AddChar(work->search, work->categoryPosition);
        EasyChatInputSearch_Search(work->search);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY);
        return;
    }
    switch (EasyChatInput_CategoryTouchSearchButtons(work)) {
    case TOUCH_RECT_NONE:
        break;
    case EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_SUBMIT:
        work->categoryPosition = CATEGORY_POSITION_SEARCH;
        if (EasyChatInputSearch_Search(work->search)) {
            EasyChatInput_StartWordWindow(work);
            *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION;
        } else {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
        break;
    case EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE:
        work->categoryPosition = CATEGORY_POSITION_ERASE;
        if (EasyChatInputSearch_DelChar(work->search)) {
            work->categoryPositionSaved = work->categoryPosition;
            *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_ERASE_FLASH;
            GFL_SoundSEPlay(SEQ_SE_CANCEL3);
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_FLASH_SEARCH_ERASE);
            EasyChatInputSearch_Search(work->search);
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE);
        } else {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
        break;
    case EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_BACK:
        work->categoryPosition = CATEGORY_POSITION_BACK;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CATEGORY_TO_EDITAREA);
        work->nextProc = EasyChatInput_MainProcEditArea;
        *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION;
        break;
    }
}

static void EasyChatInput_CategoryInput(EasyChatInputWork *work, u32 *seq) {
    if (EasyChatInput_KeyStatusChange(work, seq)) {
        if (work->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
            if (work->keyMode == KEY_MODE_KEY && !(GCTX_HIDGetPressedKeys() & PAD_BUTTON_B)) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                return;
            }
        } else if (work->keyMode == KEY_MODE_KEY) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return;
        }
    }
    if (EasyChatInputView_WaitCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE)) {
        if (work->keyMode == KEY_MODE_KEY) {
            EasyChatInput_CategoryKey(work, seq);
        } else {
            EasyChatInput_CategoryTouch(work, seq);
        }
    }
}

static BOOL EasyChatInput_IsCategoryEnabled(EasyChatInputWork *work) {
    if (EasyChatInputData_GetCategoryWordCount(work->dwk, work->categoryPosition)) {
        return TRUE;
    }
    return FALSE;
}

static BOOL EasyChatInput_CategoryMoveCursor(EasyChatInputWork *work) {
    static const EasyChatInputCursorFunction sEasyChatInputCategoryCursorFuncs[] = {
        EasyChatInput_CategoryKeyGroup,
        EasyChatInput_CategoryKeyInitial,
    };

    return sEasyChatInputCategoryCursorFuncs[work->categoryMode](work);
}

static BOOL EasyChatInput_CategoryKeyGroup(EasyChatInputWork *work) {
    // Where the cursor goes from each group, up, down, left and right
    static const u8 sEasyChatInputGroupCursorMoves[GROUP_COUNT][4] = {
        { 9, 3, 2, 1 }, { 10, 4, 0, 2 }, { 11, 5, 1, 0 }, { 0, 6, 5, 4 },   { 1, 7, 3, 5 },  { 2, 8, 4, 3 },
        { 3, 9, 8, 7 }, { 4, 10, 6, 8 }, { 5, 11, 7, 6 }, { 6, 0, 11, 10 }, { 7, 1, 9, 11 }, { 8, 2, 10, 9 },
    };

    u16 pos = work->categoryPosition;
    u32 idx = pos;

    if (pos == CATEGORY_POSITION_BACK) {
        idx = GROUP_COUNT;
    }
    if (pos != CATEGORY_POSITION_BACK) {
        work->categoryPositionPrevious = pos;
        if (work->keyRepeat & PAD_KEY_UP) {
            work->categoryPosition = sEasyChatInputGroupCursorMoves[idx][0];
            return TRUE;
        }
        if (work->keyRepeat & PAD_KEY_DOWN) {
            work->categoryPosition = sEasyChatInputGroupCursorMoves[idx][1];
            return TRUE;
        }
        if (work->keyRepeat & PAD_KEY_LEFT) {
            work->categoryPosition = sEasyChatInputGroupCursorMoves[idx][2];
            return TRUE;
        }
        if (work->keyRepeat & PAD_KEY_RIGHT) {
            work->categoryPosition = sEasyChatInputGroupCursorMoves[idx][3];
            return TRUE;
        }
    } else {
        work->categoryPositionPrevious = CATEGORY_POSITION_BACK;
        if (work->keyRepeat & PAD_KEY_UP) {
            work->categoryPosition = 11;
            return TRUE;
        }
        if (work->keyRepeat & PAD_KEY_DOWN) {
            work->categoryPosition = 2;
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL EasyChatInput_CategoryKeyInitial(EasyChatInputWork *work) {
    u16 pos = work->categoryPosition;
    int next;

    if (pos != CATEGORY_POSITION_BACK && pos != CATEGORY_POSITION_SEARCH && pos != CATEGORY_POSITION_ERASE) {
        next = CATEGORY_POSITION_NONE;
        if (work->keyRepeat & PAD_KEY_UP) {
            next = EasyChatInputInitial_GetUp(pos);
        } else if (work->keyRepeat & PAD_KEY_DOWN) {
            next = EasyChatInputInitial_GetDown(pos);
        } else if (work->keyRepeat & PAD_KEY_RIGHT) {
            next = EasyChatInputInitial_GetRight(pos);
        } else if (work->keyRepeat & PAD_KEY_LEFT) {
            next = EasyChatInputInitial_GetLeft(pos);
        }
        if (next != CATEGORY_POSITION_NONE) {
            work->categoryPositionPrevious = work->categoryPosition;
            work->categoryPosition = next;
            return TRUE;
        }
    } else if (work->keyRepeat & PAD_KEY_UP) {
        next = work->categoryPositionPrevious <= EASY_CHAT_INPUT_INITIAL_COUNT - 1
                   ? EasyChatInputInitial_GetBottom(work->categoryPositionPrevious)
                   : CATEGORY_POSITION_NONE;
        if (work->categoryPosition == CATEGORY_POSITION_SEARCH) {
            if (next >= 20 && next <= 23) {
                work->categoryPosition = next;
            } else {
                work->categoryPosition = 22;
            }
        } else if (work->categoryPosition == CATEGORY_POSITION_ERASE) {
            if (next == 24 || next == 25 || next == 16) {
                work->categoryPosition = next;
            } else {
                work->categoryPosition = 25;
            }
        } else {
            if (next == 17 || next == 18 || next == 26) {
                work->categoryPosition = next;
            } else {
                work->categoryPosition = 26;
            }
        }
        return TRUE;
    } else if (work->keyRepeat & PAD_KEY_DOWN) {
        next = work->categoryPositionPrevious <= EASY_CHAT_INPUT_INITIAL_COUNT - 1
                   ? EasyChatInputInitial_GetBottom(work->categoryPositionPrevious)
                   : CATEGORY_POSITION_NONE;
        if (work->categoryPosition == CATEGORY_POSITION_SEARCH) {
            if (next >= 0 && next <= 3) {
                work->categoryPosition = next;
            } else {
                work->categoryPosition = 2;
            }
        } else if (work->categoryPosition == CATEGORY_POSITION_ERASE) {
            if (next >= 4 && next <= 6) {
                work->categoryPosition = next;
            } else {
                work->categoryPosition = 5;
            }
        } else {
            if (next >= 7 && next <= 9) {
                work->categoryPosition = next;
            } else {
                work->categoryPosition = 8;
            }
        }
        return TRUE;
    } else if (work->keyRepeat & PAD_KEY_LEFT) {
        switch (pos) {
        case CATEGORY_POSITION_BACK:
            work->categoryPosition = CATEGORY_POSITION_ERASE;
            break;
        case CATEGORY_POSITION_ERASE:
            work->categoryPosition = CATEGORY_POSITION_SEARCH;
            break;
        case CATEGORY_POSITION_SEARCH:
            work->categoryPosition = CATEGORY_POSITION_BACK;
            break;
        }
        return TRUE;
    } else if (work->keyRepeat & PAD_KEY_RIGHT) {
        switch (pos) {
        case CATEGORY_POSITION_BACK:
            work->categoryPosition = CATEGORY_POSITION_SEARCH;
            break;
        case CATEGORY_POSITION_ERASE:
            work->categoryPosition = CATEGORY_POSITION_BACK;
            break;
        case CATEGORY_POSITION_SEARCH:
            work->categoryPosition = CATEGORY_POSITION_ERASE;
            break;
        }
        return TRUE;
    }
    return FALSE;
}

static void EasyChatInput_SetupWordWindow(EasyChatInputWordWindow *ww, EasyChatInputWork *work) {
    ww->top = 0;
    ww->x = 0;
    ww->y = 0;
    ww->wordMax = EasyChatInput_GetCategoryWordMax(work);
    ww->scrollVector = 0;
    ww->onBack = 0;
    ww->selected = EASY_CHAT_WORD_NULL;
    if (ww->wordMax > WORD_WINDOW_VISIBLE_WORDS) {
        ww->scrollMax = (ww->wordMax - WORD_WINDOW_VISIBLE_WORDS) / 2 + (ww->wordMax & 1);
    } else {
        ww->scrollMax = 0;
    }
}

static u32 EasyChatInput_WordWindowGetCursorPosition(const EasyChatInputWordWindow *ww) {
    return ww->x + ww->y * 2;
}

static int EasyChatInput_WordWindowGetPosition(const EasyChatInputWordWindow *ww) {
    return ww->top * 2 + EasyChatInput_WordWindowGetCursorPosition(ww);
}

static int EasyChatInput_WordWindowGetScrollVector(const EasyChatInputWordWindow *ww) {
    return ww->scrollVector;
}

static u16 EasyChatInput_WordWindowGetTop(const EasyChatInputWordWindow *ww) {
    return ww->top;
}

static u16 EasyChatInput_WordWindowGetScrollMax(const EasyChatInputWordWindow *ww) {
    return ww->scrollMax;
}

enum {
    EASY_CHAT_INPUT_WORD_WINDOW_STEP_INPUT = 0,
    EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_SCROLL = 1,
    EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_SCROLL_CURSOR = 2,
    EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_REDRAW = 3,
    EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_NEXT_PROC = 4,
};

static BOOL EasyChatInput_MainProcWordWindow(EasyChatInputWork *work, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_WORD_WINDOW_STEP_INPUT:
        EasyChatInput_WordWindowInput(work, seq);
        break;
    case EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_SCROLL:
        if (EasyChatInputView_WaitCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_SCROLL_WORD_WINDOW)) {
            *seq = EASY_CHAT_INPUT_WORD_WINDOW_STEP_INPUT;
        }
        break;
    case EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_SCROLL_CURSOR:
        if (EasyChatInputView_WaitCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_SCROLL_WORD_WINDOW)) {
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_WORD_WINDOW_CURSOR);
            *seq = EASY_CHAT_INPUT_WORD_WINDOW_STEP_INPUT;
        }
        break;
    case EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_REDRAW:
        if (EasyChatInputView_WaitCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_REDRAW_WORD_WINDOW)) {
            *seq = EASY_CHAT_INPUT_WORD_WINDOW_STEP_INPUT;
        }
        break;
    case EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_NEXT_PROC:
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            EasyChatInput_ChangeMainProc(work, work->nextProc);
            *seq = 0;
        }
        break;
    }
    return FALSE;
}

static void EasyChatInput_WordWindowKey(EasyChatInputWork *work, u32 *seq) {
    switch (EasyChatInput_WordWindowCheckKey(&work->wordWindow, work->keyRepeat)) {
    case WORD_WINDOW_RESULT_CURSOR:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_WORD_WINDOW_CURSOR);
        return;
    case WORD_WINDOW_RESULT_SCROLL:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_SCROLL_WORD_WINDOW);
        *seq = EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_SCROLL;
        return;
    case WORD_WINDOW_RESULT_SCROLL_CURSOR:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_SCROLL_WORD_WINDOW);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_WORD_WINDOW_CURSOR);
        *seq = EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_SCROLL_CURSOR;
        return;
    }
    if (work->keyTrg & PAD_BUTTON_B) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_WORD_WINDOW_TO_CATEGORY);
        work->nextProc = EasyChatInput_MainProcCategory;
        *seq = EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_NEXT_PROC;
        return;
    }
    if (work->keyTrg & PAD_BUTTON_A) {
        if (work->wordWindow.onBack) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_WORD_WINDOW_TO_CATEGORY);
            work->nextProc = EasyChatInput_MainProcCategory;
            *seq = EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_NEXT_PROC;
            return;
        }
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        work->wordWindow.selected = EASY_CHAT_WORD_NULL;
        EasyChatInput_SetSelectWord(work);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_WORD_WINDOW);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_WORD_WINDOW_TO_EDITAREA);
        work->nextProc = EasyChatInput_MainProcEditArea;
        *seq = EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_NEXT_PROC;
    }
}

static int EasyChatInput_WordWindowTouchWord(EasyChatInputWork *work) {
    u32 x, y;
    int row, col;
    u16 pos;
    BOOL done;
    TouchRect rects[2] = {
        { TOUCH_RECT_END, 0, 0, 0 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };
    // The scroll bar of the word window
    static const TouchRect sEasyChatInputWordWindowScrollBarRects[] = {
        { 4, 163, 236, 251 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };

    if (GFL_HIDGetTouchPressedRect(sEasyChatInputWordWindowScrollBarRects) == 0) {
        GFL_HIDGetTouchPressedPoint(&x, &y);
        switch (EasyChatInputView_GetWordWindowScrollDirection(work->vwk, x, y)) {
        case EASY_CHAT_INPUT_VIEW_SCROLL_Y_EQUAL:
            work->scrollBarHeld = TRUE;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return WORD_WINDOW_RESULT_NONE;
        case EASY_CHAT_INPUT_VIEW_SCROLL_Y_ABOVE:
            work->scrollBarHeld = TRUE;
            EasyChatInputView_SetWordWindowScrollBarY(work->vwk, y);
            return EasyChatInput_WordWindowScrollBarUp(work->vwk, &work->wordWindow);
        case EASY_CHAT_INPUT_VIEW_SCROLL_Y_BELOW:
            work->scrollBarHeld = TRUE;
            EasyChatInputView_SetWordWindowScrollBarY(work->vwk, y);
            return EasyChatInput_WordWindowScrollBarDown(work->vwk, &work->wordWindow);
        case EASY_CHAT_INPUT_VIEW_SCROLL_Y_UNAVAILABLE:
            break;
        }
    }
    GFL_HIDGetTouchPressedPoint(&x, &y);
    pos = work->wordWindow.top * 2;
    done = FALSE;
    for (row = 0; row < WORD_WINDOW_ROWS; row++) {
        rects[0].top = row * 24 + 13;
        rects[0].bottom = rects[0].top + 22;
        for (col = 0; col < 2; col++) {
            rects[0].left = col * 112 + 16;
            rects[0].right = rects[0].left + 102;
            if (GFL_HIDGetTouchRectAt(rects, x, y) != -1) {
                work->wordWindow.selected = pos;
                work->wordWindow.x = col;
                work->wordWindow.y = row;
                return WORD_WINDOW_RESULT_DECIDE;
            }
            pos++;
            if (pos >= work->wordWindow.wordMax - 2) {
                done = TRUE;
                break;
            }
        }
        if (done) {
            break;
        }
    }
    return WORD_WINDOW_RESULT_NONE;
}

static BOOL EasyChatInput_WordWindowTouchScrollBar(EasyChatInputWork *work) {
    u32 x, y;

    if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE && work->scrollBarHeld == TRUE) {
        EasyChatInputView_SetWordWindowScrollBarY(work->vwk, y);
        return TRUE;
    }
    work->scrollBarHeld = FALSE;
    return FALSE;
}

static void EasyChatInput_WordWindowTouch(EasyChatInputWork *work, u32 *seq) {
    if (EasyChatInput_TouchReturnButton(work) == 0) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_WORD_WINDOW_TO_CATEGORY);
        work->nextProc = EasyChatInput_MainProcCategory;
        *seq = EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_NEXT_PROC;
        return;
    }
    if (EasyChatInput_WordWindowTouchScrollBar(work) == TRUE) {
        switch (EasyChatInput_WordWindowScrollBarMove(work->vwk, &work->wordWindow)) {
        case WORD_WINDOW_RESULT_SCROLL:
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_REDRAW_WORD_WINDOW);
            *seq = EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_REDRAW;
            return;
        case WORD_WINDOW_RESULT_SCROLL_CURSOR:
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_REDRAW_WORD_WINDOW);
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_WORD_WINDOW_CURSOR);
            *seq = EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_REDRAW;
            return;
        }
        return;
    }
    switch (EasyChatInput_WordWindowTouchWord(work)) {
    case WORD_WINDOW_RESULT_DECIDE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        EasyChatInput_SetSelectWord(work);
        work->nextProc = EasyChatInput_MainProcEditArea;
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_WORD_WINDOW);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_WORD_WINDOW_TO_EDITAREA);
        *seq = EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_NEXT_PROC;
        break;
    case WORD_WINDOW_RESULT_CURSOR:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_WORD_WINDOW_CURSOR);
        break;
    case WORD_WINDOW_RESULT_SCROLL:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_REDRAW_WORD_WINDOW);
        *seq = EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_REDRAW;
        break;
    case WORD_WINDOW_RESULT_SCROLL_CURSOR:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_SCROLL_WORD_WINDOW);
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_WORD_WINDOW_CURSOR);
        *seq = EASY_CHAT_INPUT_WORD_WINDOW_STEP_WAIT_SCROLL_CURSOR;
        break;
    }
}

static void EasyChatInput_WordWindowInput(EasyChatInputWork *work, u32 *seq) {
    if (EasyChatInput_KeyStatusChange(work, seq) && work->keyMode == KEY_MODE_KEY &&
        !(GCTX_HIDGetPressedKeys() & PAD_BUTTON_B)) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return;
    }
    if (work->keyMode == KEY_MODE_KEY) {
        EasyChatInput_WordWindowKey(work, seq);
    } else {
        EasyChatInput_WordWindowTouch(work, seq);
    }
}

static int EasyChatInput_WordWindowCheckKey(EasyChatInputWordWindow *ww, u16 key) {
    u32 pos;

    if (key & PAD_KEY_DOWN) {
        if (ww->onBack) {
            return WORD_WINDOW_RESULT_IGNORE;
        }
        if (ww->y < WORD_WINDOW_ROWS - 1) {
            ww->y++;
            pos = EasyChatInput_WordWindowGetPosition(ww);
            if (pos < ww->wordMax - 2) {
                return WORD_WINDOW_RESULT_CURSOR;
            }
            if (pos == ww->wordMax - 2) {
                if (pos & 1) {
                    ww->x = 0;
                    return WORD_WINDOW_RESULT_CURSOR;
                }
                ww->y--;
                return WORD_WINDOW_RESULT_IGNORE;
            }
            ww->y--;
            return WORD_WINDOW_RESULT_IGNORE;
        }
        if (ww->top < ww->scrollMax) {
            ww->scrollVector = 1;
            ww->top++;
            pos = EasyChatInput_WordWindowGetPosition(ww);
            if (pos < ww->wordMax - 2) {
                return WORD_WINDOW_RESULT_SCROLL;
            }
            ww->x = 0;
            return WORD_WINDOW_RESULT_SCROLL_CURSOR;
        }
        return WORD_WINDOW_RESULT_IGNORE;
    }
    if (key & PAD_KEY_UP) {
        if (ww->onBack) {
            ww->onBack = 0;
            return WORD_WINDOW_RESULT_CURSOR;
        }
        if (ww->y != 0) {
            ww->y--;
            return WORD_WINDOW_RESULT_CURSOR;
        }
        if (ww->top != 0) {
            ww->scrollVector = -1;
            ww->top--;
            return WORD_WINDOW_RESULT_SCROLL;
        }
        return WORD_WINDOW_RESULT_IGNORE;
    }
    if (key & PAD_KEY_LEFT) {
        if (ww->x == 1) {
            ww->x ^= 1;
            pos = EasyChatInput_WordWindowGetPosition(ww);
            if (pos < ww->wordMax - 2) {
                return WORD_WINDOW_RESULT_CURSOR;
            }
            ww->x ^= 1;
        }
        return WORD_WINDOW_RESULT_IGNORE;
    }
    if (key & PAD_KEY_RIGHT) {
        if (ww->x == 0) {
            ww->x ^= 1;
            pos = EasyChatInput_WordWindowGetPosition(ww);
            if (pos < ww->wordMax - 2) {
                return WORD_WINDOW_RESULT_CURSOR;
            }
            ww->x ^= 1;
        }
        return WORD_WINDOW_RESULT_IGNORE;
    }
    if (key & PAD_BUTTON_L) {
        return EasyChatInput_WordWindowPageUp(ww);
    }
    if (key & PAD_BUTTON_R) {
        return EasyChatInput_WordWindowPageDown(ww);
    }
    return WORD_WINDOW_RESULT_NONE;
}

static int EasyChatInput_WordWindowPageUp(EasyChatInputWordWindow *ww) {
    if (ww->top != 0) {
        if (ww->top >= WORD_WINDOW_ROWS) {
            ww->top -= WORD_WINDOW_ROWS;
            ww->scrollVector = -WORD_WINDOW_ROWS;
        } else {
            ww->scrollVector = -ww->top;
            ww->top = 0;
        }
        return WORD_WINDOW_RESULT_SCROLL;
    }
    return WORD_WINDOW_RESULT_IGNORE;
}

static int EasyChatInput_WordWindowPageDown(EasyChatInputWordWindow *ww) {
    if (ww->top < ww->scrollMax) {
        int next = ww->top + WORD_WINDOW_ROWS;

        if (next <= ww->scrollMax) {
            ww->scrollVector = WORD_WINDOW_ROWS;
            ww->top = next;
        } else {
            ww->scrollVector = ww->scrollMax - ww->top;
            ww->top = ww->scrollMax;
        }
        if (EasyChatInput_WordWindowGetPosition(ww) < ww->wordMax - 2) {
            return WORD_WINDOW_RESULT_SCROLL;
        }
        ww->x = 0;
        return WORD_WINDOW_RESULT_SCROLL_CURSOR;
    }
    return WORD_WINDOW_RESULT_IGNORE;
}

static int EasyChatInput_WordWindowScrollBarUp(EasyChatInputView *vwk, EasyChatInputWordWindow *ww) {
    if (ww->top != 0) {
        ww->top = EasyChatInputView_GetWordWindowScrollBarPosition(vwk, ww->scrollMax);
        ww->scrollVector = 0;
        if (EasyChatInput_WordWindowGetPosition(ww) < ww->wordMax - 2) {
            return WORD_WINDOW_RESULT_SCROLL;
        }
        ww->x = 0;
        return WORD_WINDOW_RESULT_SCROLL_CURSOR;
    }
    return WORD_WINDOW_RESULT_IGNORE;
}

static int EasyChatInput_WordWindowScrollBarDown(EasyChatInputView *vwk, EasyChatInputWordWindow *ww) {
    if (ww->top < ww->scrollMax) {
        ww->top = EasyChatInputView_GetWordWindowScrollBarPosition(vwk, ww->scrollMax);
        ww->scrollVector = 0;
        if (EasyChatInput_WordWindowGetPosition(ww) < ww->wordMax - 2) {
            return WORD_WINDOW_RESULT_SCROLL;
        }
        ww->x = 0;
        return WORD_WINDOW_RESULT_SCROLL_CURSOR;
    }
    return WORD_WINDOW_RESULT_IGNORE;
}

static int EasyChatInput_WordWindowScrollBarMove(EasyChatInputView *vwk, EasyChatInputWordWindow *ww) {
    u16 top = ww->top;

    ww->top = EasyChatInputView_GetWordWindowScrollBarPosition(vwk, ww->scrollMax);
    ww->scrollVector = 0;
    if (top != ww->top) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
    }
    if (EasyChatInput_WordWindowGetPosition(ww) < ww->wordMax - 2) {
        return WORD_WINDOW_RESULT_SCROLL;
    }
    ww->x = 0;
    return WORD_WINDOW_RESULT_SCROLL_CURSOR;
}

static BOOL EasyChatInput_SetSelectWord(EasyChatInputWork *work) {
    u32 pos = work->wordWindow.selected;
    u16 word;

    if (pos == EASY_CHAT_WORD_NULL) {
        pos = EasyChatInput_WordWindowGetPosition(&work->wordWindow);
    }
    if (work->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
        word = EasyChatInputData_GetCategoryWordCode(work->dwk, work->categoryPosition, pos);
    } else {
        word = EasyChatInputSearch_GetResultWord(work->search, pos);
    }
    switch (work->inputMode) {
    case EASY_CHAT_INPUT_MODE_WORD:
        work->words[0] = word;
        break;
    case EASY_CHAT_INPUT_MODE_DOUBLE_WORD:
        work->words[work->editPosition] = word;
        break;
    case EASY_CHAT_INPUT_MODE_SENTENCE:
        EasyChatData_SetWord(&work->sentence, EasyChatInputView_GetSentenceWord(work->vwk, work->editPosition), word);
        break;
    }
    return EasyChatInput_CheckInputComplete(work);
}

enum {
    EASY_CHAT_INPUT_QUIT_STEP_START = 0,
    EASY_CHAT_INPUT_QUIT_STEP_WAIT = 1,
};

static BOOL EasyChatInput_MainProcQuit(EasyChatInputWork *work, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_QUIT_STEP_START:
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_QUIT);
        (*seq)++;
        break;
    case EASY_CHAT_INPUT_QUIT_STEP_WAIT:
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void EasyChatInput_SetSubProc(EasyChatInputWork *work, EasyChatInputSubProc proc) {
    work->subProc = proc;
    work->subSequence = 0;
}

static void EasyChatInput_QuitSubProc(EasyChatInputWork *work) {
    work->subProc = NULL;
}

enum {
    EASY_CHAT_INPUT_FADEIN_STEP_START = 0,
    EASY_CHAT_INPUT_FADEIN_STEP_WAIT = 1,
};

static void EasyChatInput_SubProcFadeIn(EasyChatInputWork *work, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_FADEIN_STEP_START:
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_FADEIN);
        (*seq)++;
        break;
    case EASY_CHAT_INPUT_FADEIN_STEP_WAIT:
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            EasyChatInput_QuitSubProc(work);
        }
        break;
    }
}

enum {
    EASY_CHAT_INPUT_OK_STEP_START = 0,
    EASY_CHAT_INPUT_OK_STEP_WAIT_FLASH = 1,
    EASY_CHAT_INPUT_OK_STEP_WAIT_KEY = 2,
    EASY_CHAT_INPUT_OK_STEP_WAIT_COMMANDS = 3,
};

static void EasyChatInput_SubProcCommandOK(EasyChatInputWork *work, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_OK_STEP_START:
        if (!EasyChatInputView_WaitCommandAll(work->vwk)) {
            break;
        }
        if (EasyChatInput_CheckInputComplete(work)) {
            EasyChatInput_InitMenuState(&work->menu, 1, 0);
            work->buttonPosition = BUTTON_POSITION_DECIDE;
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_PUSH_BUTTON);
            *seq = EASY_CHAT_INPUT_OK_STEP_WAIT_FLASH;
        } else {
            *seq = EASY_CHAT_INPUT_OK_STEP_WAIT_COMMANDS;
        }
        break;
    case EASY_CHAT_INPUT_OK_STEP_WAIT_FLASH:
        switch (EasyChatInputView_GetButtonFlashResult(work->vwk)) {
        case 0:
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA_CURSOR);
            *seq = EASY_CHAT_INPUT_OK_STEP_WAIT_COMMANDS;
            break;
        case EASY_CHAT_INPUT_VIEW_BUTTON_FLASH_DONE:
            if (work->inputMode == EASY_CHAT_INPUT_MODE_SENTENCE) {
                EasyChatData_ClearUnusedWords(&work->sentence, HEAPID_EASY_CHAT_INPUT);
            }
            EasyChatInputParam_SetResult(work->param, work->words, &work->sentence);
            EasyChatInput_ChangeMainProc(work, EasyChatInput_MainProcQuit);
            *seq = EASY_CHAT_INPUT_OK_STEP_WAIT_COMMANDS;
            break;
        }
        break;
    case EASY_CHAT_INPUT_OK_STEP_WAIT_KEY:
        if (work->keyTrg & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_PLUS_KEY_MASK)) {
            *seq = EASY_CHAT_INPUT_OK_STEP_WAIT_COMMANDS;
        }
        break;
    case EASY_CHAT_INPUT_OK_STEP_WAIT_COMMANDS:
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            EasyChatInput_QuitSubProc(work);
        }
        break;
    }
}

enum {
    EASY_CHAT_INPUT_CANCEL_STEP_START = 0,
    EASY_CHAT_INPUT_CANCEL_STEP_WAIT_FLASH = 1,
    EASY_CHAT_INPUT_CANCEL_STEP_WAIT_COMMANDS = 2,
};

static void EasyChatInput_SubProcCommandCancel(EasyChatInputWork *work, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_CANCEL_STEP_START:
        EasyChatInput_InitMenuState(&work->menu, 1, 1);
        work->buttonPosition = BUTTON_POSITION_CANCEL;
        EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_PUSH_BUTTON);
        *seq = EASY_CHAT_INPUT_CANCEL_STEP_WAIT_FLASH;
        break;
    case EASY_CHAT_INPUT_CANCEL_STEP_WAIT_FLASH:
        switch (EasyChatInputView_GetButtonFlashResult(work->vwk)) {
        case 0:
            EasyChatInputView_SetCommand(work->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA_CURSOR);
            *seq = EASY_CHAT_INPUT_CANCEL_STEP_WAIT_COMMANDS;
            break;
        case EASY_CHAT_INPUT_VIEW_BUTTON_FLASH_DONE:
            EasyChatInput_ChangeMainProc(work, EasyChatInput_MainProcQuit);
            *seq = EASY_CHAT_INPUT_CANCEL_STEP_WAIT_COMMANDS;
            break;
        }
        break;
    case EASY_CHAT_INPUT_CANCEL_STEP_WAIT_COMMANDS:
        if (EasyChatInputView_WaitCommandAll(work->vwk)) {
            EasyChatInput_QuitSubProc(work);
        }
        break;
    }
}

static BOOL EasyChatInput_CheckInputComplete(EasyChatInputWork *work) {
    switch (work->inputMode) {
    case EASY_CHAT_INPUT_MODE_WORD:
        if (work->words[0] != EASY_CHAT_WORD_NULL) {
            return TRUE;
        }
        return FALSE;
    case EASY_CHAT_INPUT_MODE_DOUBLE_WORD:
        if (work->words[0] != EASY_CHAT_WORD_NULL && work->words[1] != EASY_CHAT_WORD_NULL) {
            return TRUE;
        }
        return FALSE;
    case EASY_CHAT_INPUT_MODE_SENTENCE:
        return EasyChatData_IsComplete(&work->sentence, HEAPID_EASY_CHAT_INPUT);
    }
    return FALSE;
}

static void EasyChatInput_InitMenuState(EasyChatInputMenu *menu, u8 max, u8 pos) {
    menu->pos = pos;
    menu->max = max;
}

int *EasyChatInput_GetKeyModePtr(const EasyChatInputWork *work) {
    return (int *)&work->keyMode;
}

u32 EasyChatInput_GetInputMode(const EasyChatInputWork *work) {
    return work->inputMode;
}

u32 EasyChatInput_GetCategoryMode(const EasyChatInputWork *work) {
    return work->categoryMode;
}

u16 EasyChatInput_GetSentenceType(const EasyChatInputWork *work) {
    return EasyChatData_GetType(&work->sentence);
}

u16 EasyChatInput_GetEditWord(const EasyChatInputWork *work, u32 index) {
    if (work->inputMode == EASY_CHAT_INPUT_MODE_SENTENCE) {
        return EasyChatData_GetWord(&work->sentence, index);
    }
    return work->words[index];
}

StringBuf *EasyChatInput_GetEditSourceString(const EasyChatInputWork *work, HeapID heapId) {
    return EasyChatData_GetSentenceString(&work->sentence, heapId);
}

u32 EasyChatInput_GetEditAreaCursorPosition(const EasyChatInputWork *work) {
    return work->editPosition;
}

u32 EasyChatInput_GetButtonCursorPosition(const EasyChatInputWork *work) {
    return work->buttonPosition;
}

u32 EasyChatInput_GetCategoryCursorPosition(const EasyChatInputWork *work) {
    return work->categoryPosition;
}

u32 EasyChatInput_GetCategoryPositionSaved(const EasyChatInputWork *work) {
    return work->categoryPositionSaved;
}

u32 EasyChatInput_GetCategoryWordMax(const EasyChatInputWork *work) {
    if (work->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
        return EasyChatInputData_GetCategoryWordCount(work->dwk, work->categoryPosition) + 2;
    }
    return EasyChatInputSearch_GetResultCount(work->search) + 2;
}

void EasyChatInput_GetCategoryWord(const EasyChatInputWork *work, u32 index, StringBuf *buf) {
    if (work->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
        EasyChatInputData_GetCategoryWord(work->dwk, work->categoryPosition, index, buf);
    } else {
        EasyChatInputSearch_GetResultString(work->search, index, buf);
    }
}

u32 EasyChatInput_GetWordWindowCursorPosition(const EasyChatInputWork *work) {
    if (work->wordWindow.onBack) {
        return -1;
    }
    return EasyChatInput_WordWindowGetCursorPosition(&work->wordWindow);
}

int EasyChatInput_GetWordWindowScrollVector(const EasyChatInputWork *work) {
    return EasyChatInput_WordWindowGetScrollVector(&work->wordWindow);
}

BOOL EasyChatInput_GetWordWindowTopLine(const EasyChatInputWork *work) {
    return EasyChatInput_WordWindowGetTop(&work->wordWindow);
}

BOOL EasyChatInput_GetWordWinScrollMax(const EasyChatInputWork *work) {
    return EasyChatInput_WordWindowGetScrollMax(&work->wordWindow);
}

BOOL EasyChatInput_HasStartSentence(const EasyChatInputWork *work) {
    return EasyChatInputParam_HasStartSentence(work->param);
}

TCBManager *EasyChatInput_GetTCBManager(const EasyChatInputWork *work) {
    return work->tcbManager;
}

void EasyChatInput_GetSearchInputString(const EasyChatInputWork *work, StringBuf *buf) {
    EasyChatInputSearch_GetInputString(work->search, buf);
}

void EasyChatInput_ResetSearch(const EasyChatInputWork *work) {
    EasyChatInputSearch_Reset(work->search);
}

void EasyChatInput_GetWordWindowScroll(const EasyChatInputWork *work, u16 *top, u16 *scrollMax) {
    *top = work->wordWindow.top;
    *scrollMax = work->wordWindow.scrollMax;
}

u32 EasyChatInput_GetSearchResultCount(const EasyChatInputWork *work) {
    return EasyChatInputSearch_GetResultCount(work->search);
}

u32 EasyChatInput_GetSearchInputLen(const EasyChatInputWork *work) {
    return EasyChatInputSearch_GetInputLen(work->search);
}

void EasyChatInput_GetSearchResultString(const EasyChatInputWork *work, u32 index, StringBuf *buf) {
    EasyChatInputSearch_GetResultString(work->search, index, buf);
}

BOOL EasyChatInput_IsEditComplete(const EasyChatInputWork *work) {
    return EasyChatInput_CheckInputComplete((EasyChatInputWork *)work);
}

void EasyChatInput_ResetCategoryPosition(EasyChatInputWork *work) {
    work->categoryPosition = 0;
    work->categoryPositionPrevious = CATEGORY_POSITION_NONE;
    work->categoryPositionSaved = CATEGORY_POSITION_ERASE;
}
