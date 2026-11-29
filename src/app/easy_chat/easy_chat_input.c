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
    WORDWIN_RESULT_NONE,
    WORDWIN_RESULT_CURSOR,
    WORDWIN_RESULT_SCROLL,
    WORDWIN_RESULT_SCROLL_CURSOR,
    WORDWIN_RESULT_IGNORE,
    WORDWIN_RESULT_DECIDE,
};

// How many words the word window shows, two to a row
#define WORDWIN_VISIBLE_WORDS 14
#define WORDWIN_ROWS 6

typedef BOOL (*EasyChatInputMainProc)(PMSInputWork *wk, u32 *seq);
typedef void (*EasyChatInputSubProc)(PMSInputWork *wk, u32 *seq);
typedef void (*EasyChatInputKTChangeFunction)(PMSInputWork *wk, u32 *seq);
typedef BOOL (*EasyChatInputCursorFunction)(PMSInputWork *wk);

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

struct PMSInputWork {
    PMSIParam *param;
    u32 inputMode;
    PMSData sentence;
    u16 words[EASY_CHAT_SENTENCE_WORD_MAX];
    PMSInputView *vwk;
    PMSInputData *dwk;
    PMSISearch *search;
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
    ButtonMan *bmn;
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
    TCBManager *tcbMgr;
};

static void EasyChatInput_ButtonCallback(u32 button, u32 event, void *work);
static PMSInputWork *EasyChatInput_ConstructWork(GameProc *proc, PMSIParam *param);
static void EasyChatInput_SetupSentenceWork(EasyChatInputSentenceWork *swk, const PMSData *sentence);
static void EasyChatInput_SentenceIncrement(EasyChatInputSentenceWork *swk, PMSData *sentence);
static void EasyChatInput_SentenceDecrement(EasyChatInputSentenceWork *swk, PMSData *sentence);
static void EasyChatInput_SentenceSetDirect(EasyChatInputSentenceWork *swk, PMSData *sentence, int type);
static void EasyChatInput_DestructWork(PMSInputWork *wk, GameProc *proc);
static void EasyChatInput_ChangeMainProc(PMSInputWork *wk, EasyChatInputMainProc proc);
static BOOL EasyChatInput_KeyStatusChange(PMSInputWork *wk, u32 *seq);
static void EasyChatInput_StartWordWindow(PMSInputWork *wk);
static BOOL EasyChatInput_MainProcEditArea(PMSInputWork *wk, u32 *seq);
static void EasyChatInput_EditAreaKTChange(PMSInputWork *wk, u32 *seq);
static void EasyChatInput_CategoryKTChange(PMSInputWork *wk, u32 *seq);
static void EasyChatInput_WordWindowKTChange(PMSInputWork *wk, u32 *seq);
static BOOL EasyChatInput_WordKey(PMSInputWork *wk, u32 *seq);
static s32 EasyChatInput_WordTouchSingle(PMSInputWork *wk);
static s32 EasyChatInput_WordTouchDouble(PMSInputWork *wk);
static s32 EasyChatInput_SentenceTouchArea(PMSInputWork *wk);
static s32 EasyChatInput_SentenceTouchType(PMSInputWork *wk);
static BOOL EasyChatInput_WordTouch(PMSInputWork *wk, u32 *seq);
static BOOL EasyChatInput_MainProcWord(PMSInputWork *wk, u32 *seq);
static BOOL EasyChatInput_DoubleWordKey(PMSInputWork *wk, u32 *seq);
static BOOL EasyChatInput_MainProcDoubleWord(PMSInputWork *wk, u32 *seq);
static BOOL EasyChatInput_SentenceKey(PMSInputWork *wk, u32 *seq);
static BOOL EasyChatInput_SentenceTouch(PMSInputWork *wk, u32 *seq);
static BOOL EasyChatInput_MainProcSentence(PMSInputWork *wk, u32 *seq);
static BOOL EasyChatInput_MainProcCommandButton(PMSInputWork *wk, u32 *seq);
static BOOL EasyChatInput_MainProcCategory(PMSInputWork *wk, u32 *seq);
static void EasyChatInput_CategoryKey(PMSInputWork *wk, u32 *seq);
static int EasyChatInput_CategoryTouchButtons(PMSInputWork *wk);
static s32 EasyChatInput_TouchReturnButton(PMSInputWork *wk);
static int EasyChatInput_CategoryTouchGroup(PMSInputWork *wk);
static s32 EasyChatInput_CategoryTouchSearchButtons(PMSInputWork *wk);
static int EasyChatInput_CategoryTouchInitial(PMSInputWork *wk);
static void EasyChatInput_CategoryTouch(PMSInputWork *wk, u32 *seq);
static void EasyChatInput_CategoryInput(PMSInputWork *wk, u32 *seq);
static BOOL EasyChatInput_IsCategoryEnabled(PMSInputWork *wk);
static BOOL EasyChatInput_CategoryMoveCursor(PMSInputWork *wk);
static BOOL EasyChatInput_CategoryKeyGroup(PMSInputWork *wk);
static BOOL EasyChatInput_CategoryKeyInitial(PMSInputWork *wk);
static void EasyChatInput_SetupWordWindow(EasyChatInputWordWindow *ww, PMSInputWork *wk);
static u32 EasyChatInput_WordWindowGetCursorPosition(const EasyChatInputWordWindow *ww);
static int EasyChatInput_WordWindowGetPosition(const EasyChatInputWordWindow *ww);
static int EasyChatInput_WordWindowGetScrollVector(const EasyChatInputWordWindow *ww);
static u16 EasyChatInput_WordWindowGetTop(const EasyChatInputWordWindow *ww);
static u16 EasyChatInput_WordWindowGetScrollMax(const EasyChatInputWordWindow *ww);
static BOOL EasyChatInput_MainProcWordWindow(PMSInputWork *wk, u32 *seq);
static void EasyChatInput_WordWindowKey(PMSInputWork *wk, u32 *seq);
static int EasyChatInput_WordWindowTouchWord(PMSInputWork *wk);
static BOOL EasyChatInput_WordWindowTouchScrollBar(PMSInputWork *wk);
static void EasyChatInput_WordWindowTouch(PMSInputWork *wk, u32 *seq);
static void EasyChatInput_WordWindowInput(PMSInputWork *wk, u32 *seq);
static int EasyChatInput_WordWindowCheckKey(EasyChatInputWordWindow *ww, u16 key);
static int EasyChatInput_WordWindowPageUp(EasyChatInputWordWindow *ww);
static int EasyChatInput_WordWindowPageDown(EasyChatInputWordWindow *ww);
static int EasyChatInput_WordWindowScrollBarUp(PMSInputView *vwk, EasyChatInputWordWindow *ww);
static int EasyChatInput_WordWindowScrollBarDown(PMSInputView *vwk, EasyChatInputWordWindow *ww);
static int EasyChatInput_WordWindowScrollBarMove(PMSInputView *vwk, EasyChatInputWordWindow *ww);
static BOOL EasyChatInput_SetSelectWord(PMSInputWork *wk);
static BOOL EasyChatInput_MainProcQuit(PMSInputWork *wk, u32 *seq);
static void EasyChatInput_SetSubProc(PMSInputWork *wk, EasyChatInputSubProc proc);
static void EasyChatInput_QuitSubProc(PMSInputWork *wk);
static void EasyChatInput_SubProcFadeIn(PMSInputWork *wk, u32 *seq);
static void EasyChatInput_SubProcCommandOK(PMSInputWork *wk, u32 *seq);
static void EasyChatInput_SubProcCommandCancel(PMSInputWork *wk, u32 *seq);
static BOOL EasyChatInput_CheckInputComplete(PMSInputWork *wk);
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

BOOL EasyChatInput_Init(GameProc *proc, u32 *state, void *param, void *work) {
    PMSInputWork *wk;

    switch (*state) {
    case EASY_CHAT_INPUT_INIT_STEP_CREATE:
        GFL_OvlLoad(OVERLAY_APP_UI);
        GFL_HeapCreateChild(HEAPID_USER, HEAPID_EASY_CHAT_INPUT_SYSTEM, 0x18000);
        GFL_HeapCreateChild(HEAPID_USER, HEAPID_EASY_CHAT_INPUT, 0x32000);
        wk = EasyChatInput_ConstructWork(proc, param);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_INIT);
        (*state)++;
        break;
    case EASY_CHAT_INPUT_INIT_STEP_WAIT_INIT:
        wk = work;
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            if (wk->inputMode == EASY_CHAT_INPUT_MODE_SENTENCE) {
                wk->sentenceEditPositionMax = EasyChatInputView_GetSentenceEditPositionMax(wk->vwk);
            } else {
                wk->sentenceEditPositionMax = 0;
            }
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_KTCHANGE_EDITAREA);
            (*state)++;
        }
        break;
    case EASY_CHAT_INPUT_INIT_STEP_WAIT_EDIT_MODE:
        wk = work;
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            EasyChatInput_ChangeMainProc(wk, EasyChatInput_MainProcEditArea);
            GFL_NetSetIconScreen(TRUE, HEAPID_EASY_CHAT_INPUT);
            return TRUE;
        }
        break;
    }
    GFL_TCBManagerUpdate(wk->tcbMgr);
    return FALSE;
}

BOOL EasyChatInput_Main(GameProc *proc, u32 *state, void *param, void *work) {
    PMSInputWork *wk = work;
    BOOL ret;

    wk->keyTrg = GCTX_HIDGetPressedKeys();
    wk->keyCont = GCTX_HIDGetHeldKeys();
    wk->keyRepeat = GCTX_HIDGetTypedKeys();
    GFL_BMN_Main(wk->bmn);
    if (wk->subProc != NULL) {
        wk->subProc(wk, &wk->subSequence);
        ret = FALSE;
    } else {
        ret = wk->mainProc(wk, &wk->mainSequence);
    }
    GFL_TCBManagerUpdate(wk->tcbMgr);
    return ret;
}

enum {
    EASY_CHAT_INPUT_MODE_BUTTON_HELD = 0,
    EASY_CHAT_INPUT_MODE_BUTTON_RELEASED = 1,
};

static void EasyChatInput_ButtonCallback(u32 button, u32 event, void *work) {
    PMSInputWork *wk = work;

    switch (event) {
    case BMN_EVENT_TOUCH:
        wk->modeButton = button;
        break;
    case BMN_EVENT_RELEASE:
    case BMN_EVENT_SLIDEOUT:
        wk->modeButton = EASY_CHAT_INPUT_MODE_BUTTON_RELEASED;
        break;
    case BMN_EVENT_HOLD:
        break;
    default:
        wk->modeButton = EASY_CHAT_INPUT_MODE_BUTTON_RELEASED;
        break;
    }
}

BOOL EasyChatInput_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    EasyChatInput_DestructWork(work, proc);
    GFL_HeapDelete(HEAPID_EASY_CHAT_INPUT_SYSTEM);
    GFL_HeapDelete(HEAPID_EASY_CHAT_INPUT);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

static PMSInputWork *EasyChatInput_ConstructWork(GameProc *proc, PMSIParam *param) {
    // The mode button, whose touch the button manager follows
    static const TouchRect sEasyChatInputModeButtonRects[] = {
        { 168, 192, 0, 48 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };

    PMSInputWork *wk = GFL_ProcInitSubsystem(proc, sizeof(PMSInputWork), HEAPID_EASY_CHAT_INPUT_SYSTEM);

    wk->param = param;
    wk->inputMode = EasyChatInputParam_GetMode(param);
    wk->keyMode = EasyChatInputParam_IsUsingTouch(wk->param);
    EasyChatInputParam_GetResult(wk->param, wk->words, &wk->sentence);
    if (wk->inputMode == EASY_CHAT_INPUT_MODE_SENTENCE) {
        EasyChatInput_SetupSentenceWork(&wk->sentenceWork, &wk->sentence);
    }
    wk->tcbMem = GFL_HeapAllocate(HEAPID_EASY_CHAT_INPUT_SYSTEM, GFL_TCBManagerCalculationAllocSize(5), FALSE,
                                  "pms_input.c", 595);
    wk->tcbMgr = GFL_TCBManagerCreate(5, wk->tcbMem);
    wk->dwk = EasyChatInputData_Create(HEAPID_EASY_CHAT_INPUT_SYSTEM, wk->param);
    wk->vwk = EasyChatInputView_Create(wk, wk->dwk);
    wk->bmn =
        GFL_BMN_Create(sEasyChatInputModeButtonRects, EasyChatInput_ButtonCallback, wk, HEAPID_EASY_CHAT_INPUT_SYSTEM);
    wk->categoryMode = EASY_CHAT_INPUT_CATEGORY_MODE_GROUP;
    wk->subProc = NULL;
    wk->subSequence = 0;
    wk->editPosition = 0;
    wk->buttonPosition = BUTTON_POSITION_DECIDE;
    wk->modeButton = EASY_CHAT_INPUT_MODE_BUTTON_RELEASED;
    wk->search = EasyChatInputSearch_Create(wk, wk->dwk, HEAPID_EASY_CHAT_INPUT_SYSTEM);
    EasyChatInput_SetSubProc(wk, EasyChatInput_SubProcFadeIn);
    return wk;
}

static void EasyChatInput_SetupSentenceWork(EasyChatInputSentenceWork *swk, const PMSData *sentence) {
    swk->type = EasyChatData_GetType(sentence);
    swk->count = EasyChatData_GetSentenceCount(swk->type);
    swk->id = EasyChatData_GetID(sentence);
}

static void EasyChatInput_SentenceIncrement(EasyChatInputSentenceWork *swk, PMSData *sentence) {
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

static void EasyChatInput_SentenceDecrement(EasyChatInputSentenceWork *swk, PMSData *sentence) {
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

static void EasyChatInput_SentenceSetDirect(EasyChatInputSentenceWork *swk, PMSData *sentence, int type) {
    swk->id = 0;
    swk->type = type;
    swk->count = EasyChatData_GetSentenceCount(swk->type);
    EasyChatData_SetSentence(sentence, swk->type, swk->id);
}

static void EasyChatInput_DestructWork(PMSInputWork *wk, GameProc *proc) {
    EasyChatInputParam_SetUsingTouch(wk->param, wk->keyMode);
    GFL_BMN_Delete(wk->bmn);
    EasyChatInputView_Delete(wk->vwk);
    GFL_TCBManagerDelete(wk->tcbMgr);
    GFL_HeapFree(wk->tcbMem);
    EasyChatInputData_Delete(wk->dwk);
    EasyChatInputSearch_Delete(wk->search);
    GFL_ProcReleaseSubsystem(proc);
}

static void EasyChatInput_ChangeMainProc(PMSInputWork *wk, EasyChatInputMainProc proc) {
    wk->mainProc = proc;
    wk->mainSequence = 0;
    if (proc == EasyChatInput_MainProcEditArea) {
        EasyChatInputView_ChangeKTEditArea(wk->vwk, wk, wk->dwk);
        wk->ktChangeFunction = EasyChatInput_EditAreaKTChange;
    } else if (proc == EasyChatInput_MainProcCategory) {
        EasyChatInputView_ChangeKTCategory(wk->vwk, wk, wk->dwk);
        wk->ktChangeFunction = EasyChatInput_CategoryKTChange;
    } else if (proc == EasyChatInput_MainProcWordWindow) {
        EasyChatInputView_ChangeKTWordWindow(wk->vwk, wk, wk->dwk);
        wk->ktChangeFunction = EasyChatInput_WordWindowKTChange;
    } else {
        wk->ktChangeFunction = NULL;
    }
}

static BOOL EasyChatInput_KeyStatusChange(PMSInputWork *wk, u32 *seq) {
    if (wk->keyMode == KEY_MODE_TOUCH) {
        if (GFL_HIDIsTouchHeld()) {
            return FALSE;
        }
        if (GCTX_HIDGetHeldKeys()) {
            wk->keyMode = KEY_MODE_KEY;
            if (wk->ktChangeFunction) {
                wk->ktChangeFunction(wk, seq);
            }
            return TRUE;
        }
    } else {
        if (GCTX_HIDGetHeldKeys()) {
            return FALSE;
        }
        if (GFL_HIDIsTouchHeld()) {
            wk->keyMode = KEY_MODE_TOUCH;
            if (wk->ktChangeFunction) {
                wk->ktChangeFunction(wk, seq);
            }
            return TRUE;
        }
    }
    return FALSE;
}

static void EasyChatInput_StartWordWindow(PMSInputWork *wk) {
    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
    EasyChatInput_SetupWordWindow(&wk->wordWindow, wk);
    wk->nextProc = EasyChatInput_MainProcWordWindow;
    EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CATEGORY_TO_WORDWIN);
}

static BOOL EasyChatInput_MainProcEditArea(PMSInputWork *wk, u32 *seq) {
    static const EasyChatInputMainProc sEasyChatInputEditAreaProcs[] = {
        EasyChatInput_MainProcWord,
        EasyChatInput_MainProcDoubleWord,
        EasyChatInput_MainProcSentence,
    };

    return sEasyChatInputEditAreaProcs[wk->inputMode](wk, seq);
}

static void EasyChatInput_EditAreaKTChange(PMSInputWork *wk, u32 *seq) {
    EasyChatInputView_ChangeKTEditArea(wk->vwk, wk, wk->dwk);
}

static void EasyChatInput_CategoryKTChange(PMSInputWork *wk, u32 *seq) {
    EasyChatInputView_ChangeKTCategory(wk->vwk, wk, wk->dwk);
}

static void EasyChatInput_WordWindowKTChange(PMSInputWork *wk, u32 *seq) {
    EasyChatInputView_ChangeKTWordWindow(wk->vwk, wk, wk->dwk);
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

static BOOL EasyChatInput_WordKey(PMSInputWork *wk, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_WORD_STEP_EDIT:
        if (!EasyChatInputView_WaitCommandAll(wk->vwk)) {
            break;
        }
        if (wk->keyTrg & PAD_KEY_UP) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            wk->buttonPosition = BUTTON_POSITION_CANCEL;
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_BUTTON);
            *seq = EASY_CHAT_INPUT_WORD_STEP_BUTTON;
        } else if (wk->keyTrg & (PAD_KEY_DOWN | PAD_BUTTON_START)) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            wk->buttonPosition = BUTTON_POSITION_DECIDE;
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_BUTTON);
            *seq = EASY_CHAT_INPUT_WORD_STEP_BUTTON;
        } else if (wk->keyTrg & PAD_BUTTON_B) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            EasyChatInput_SetSubProc(wk, EasyChatInput_SubProcCommandCancel);
        } else if (wk->keyTrg & PAD_BUTTON_A) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            EasyChatInput_ResetCategoryPosition(wk);
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_CATEGORY);
            *seq = EASY_CHAT_INPUT_WORD_STEP_WAIT_CATEGORY;
        }
        break;
    case EASY_CHAT_INPUT_WORD_STEP_BUTTON:
        if (!EasyChatInputView_WaitCommandAll(wk->vwk)) {
            break;
        }
        if (wk->keyTrg & PAD_KEY_UP) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (wk->buttonPosition != BUTTON_POSITION_DECIDE) {
                wk->buttonPosition ^= 1;
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
            } else {
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA_SELECT);
                *seq = EASY_CHAT_INPUT_WORD_STEP_EDIT;
            }
        } else if (wk->keyTrg & PAD_KEY_DOWN) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (wk->buttonPosition != BUTTON_POSITION_DECIDE) {
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA_SELECT);
                *seq = EASY_CHAT_INPUT_WORD_STEP_EDIT;
            } else {
                wk->buttonPosition ^= 1;
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
            }
        } else if (wk->keyTrg & PAD_BUTTON_START) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            wk->buttonPosition = BUTTON_POSITION_DECIDE;
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
        } else if (wk->keyTrg & PAD_BUTTON_A) {
            if (wk->buttonPosition == BUTTON_POSITION_DECIDE) {
                if (EasyChatInput_CheckInputComplete(wk)) {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                } else {
                    GFL_SoundSEPlay(SEQ_SE_BEEP);
                }
                *seq = EASY_CHAT_INPUT_WORD_STEP_START_OK;
            } else {
                GFL_SoundSEPlay(SEQ_SE_CANCEL1);
                *seq = EASY_CHAT_INPUT_WORD_STEP_START_CANCEL;
            }
        } else if (wk->keyTrg & PAD_BUTTON_B) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            *seq = EASY_CHAT_INPUT_WORD_STEP_START_CANCEL;
        }
        break;
    case EASY_CHAT_INPUT_WORD_STEP_START_OK:
        *seq = EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT;
        EasyChatInput_SetSubProc(wk, EasyChatInput_SubProcCommandOK);
        break;
    case EASY_CHAT_INPUT_WORD_STEP_START_CANCEL:
        *seq = EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT;
        EasyChatInput_SetSubProc(wk, EasyChatInput_SubProcCommandCancel);
        break;
    case EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT:
        *seq = EASY_CHAT_INPUT_WORD_STEP_BUTTON;
        break;
    case EASY_CHAT_INPUT_WORD_STEP_WAIT_COMMAND_BUTTON:
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            EasyChatInput_ChangeMainProc(wk, EasyChatInput_MainProcCommandButton);
        }
        break;
    case EASY_CHAT_INPUT_WORD_STEP_WAIT_CATEGORY:
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            EasyChatInput_ChangeMainProc(wk, EasyChatInput_MainProcCategory);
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

static s32 EasyChatInput_WordTouchSingle(PMSInputWork *wk) {
    // The edit area's OK and quit buttons, and its words
    static const TouchRect sEasyChatInputWordSingleRects[] = {
        { 144, 168, 184, 255 },
        { 168, 192, 184, 255 },
        { 16, 32, 80, 176 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };

    return GFL_HIDGetTouchPressedRect(sEasyChatInputWordSingleRects);
}

static s32 EasyChatInput_WordTouchDouble(PMSInputWork *wk) {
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

static s32 EasyChatInput_SentenceTouchArea(PMSInputWork *wk) {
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
        if (EasyChatInputParam_HasStartSentence(wk->param)) {
            if (hit == EASY_CHAT_INPUT_SENTENCE_HIT_PREVIOUS_LOWER || hit == EASY_CHAT_INPUT_SENTENCE_HIT_NEXT_LOWER ||
                hit == EASY_CHAT_INPUT_SENTENCE_HIT_PREVIOUS_UPPER || hit == EASY_CHAT_INPUT_SENTENCE_HIT_NEXT_UPPER) {
                hit = -1;
            }
            return hit;
        }
        return hit;
    }
    count = EasyChatInputView_GetSentenceEditPositionMax(wk->vwk);
    GFL_HIDGetTouchPressedPoint(&x, &y);
    for (i = 0; i < count; i++) {
        EasyChatInputView_GetSentenceWordArea(wk->vwk, rects, i);
        if (GFL_HIDGetTouchRectAt(rects, x, y) != -1) {
            return i + EASY_CHAT_INPUT_SENTENCE_HIT_FIRST_WORD;
        }
    }
    return -1;
}

static s32 EasyChatInput_SentenceTouchType(PMSInputWork *wk) {
    u32 x, y;
    s32 type;

    if (EasyChatInputParam_HasStartSentence(wk->param)) {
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

static BOOL EasyChatInput_WordTouch(PMSInputWork *wk, u32 *seq) {
    s32 hit;

    switch (*seq) {
    case EASY_CHAT_INPUT_WORD_STEP_EDIT:
    case EASY_CHAT_INPUT_WORD_STEP_BUTTON:
        if (wk->inputMode == EASY_CHAT_INPUT_MODE_WORD) {
            hit = EasyChatInput_WordTouchSingle(wk);
        } else {
            hit = EasyChatInput_WordTouchDouble(wk);
        }
        switch (hit) {
        case EASY_CHAT_INPUT_WORD_HIT_OK:
            if (EasyChatInput_CheckInputComplete(wk)) {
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
            EasyChatInput_ResetCategoryPosition(wk);
            wk->editPosition = hit - EASY_CHAT_INPUT_WORD_HIT_FIRST_WORD;
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_CATEGORY);
            *seq = EASY_CHAT_INPUT_WORD_STEP_WAIT_CATEGORY;
            break;
        }
        break;
    case EASY_CHAT_INPUT_WORD_STEP_START_OK:
        *seq = EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT;
        EasyChatInput_SetSubProc(wk, EasyChatInput_SubProcCommandOK);
        break;
    case EASY_CHAT_INPUT_WORD_STEP_START_CANCEL:
        *seq = EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT;
        EasyChatInput_SetSubProc(wk, EasyChatInput_SubProcCommandCancel);
        break;
    case EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT:
        *seq = EASY_CHAT_INPUT_WORD_STEP_EDIT;
        break;
    case EASY_CHAT_INPUT_WORD_STEP_WAIT_CATEGORY:
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            EasyChatInput_ChangeMainProc(wk, EasyChatInput_MainProcCategory);
        }
        break;
    }
    return FALSE;
}

static BOOL EasyChatInput_MainProcWord(PMSInputWork *wk, u32 *seq) {
    if (*seq <= EASY_CHAT_INPUT_WORD_STEP_BUTTON && EasyChatInput_KeyStatusChange(wk, seq) &&
        wk->keyMode == KEY_MODE_KEY) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return FALSE;
    }
    if (wk->keyMode == KEY_MODE_KEY) {
        return EasyChatInput_WordKey(wk, seq);
    }
    return EasyChatInput_WordTouch(wk, seq);
}

static BOOL EasyChatInput_DoubleWordKey(PMSInputWork *wk, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_WORD_STEP_EDIT:
        if (!EasyChatInputView_WaitCommandAll(wk->vwk)) {
            break;
        }
        if (wk->keyTrg & PAD_KEY_UP) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            wk->buttonPosition = BUTTON_POSITION_CANCEL;
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_BUTTON);
            *seq = EASY_CHAT_INPUT_WORD_STEP_BUTTON;
        } else if (wk->keyTrg & (PAD_KEY_DOWN | PAD_BUTTON_START)) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            wk->buttonPosition = BUTTON_POSITION_DECIDE;
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_BUTTON);
            *seq = EASY_CHAT_INPUT_WORD_STEP_BUTTON;
        } else if (wk->keyTrg & PAD_KEY_LEFT) {
            if (wk->editPosition != 0) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                wk->editPosition = 0;
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_EDITAREA_CURSOR);
            }
        } else if (wk->keyTrg & PAD_KEY_RIGHT) {
            if (wk->editPosition == 0) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                wk->editPosition = 1;
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_EDITAREA_CURSOR);
            }
        } else if (wk->keyTrg & PAD_BUTTON_B) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            EasyChatInput_SetSubProc(wk, EasyChatInput_SubProcCommandCancel);
        } else if (wk->keyTrg & PAD_BUTTON_A) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            EasyChatInput_ResetCategoryPosition(wk);
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_CATEGORY);
            *seq = EASY_CHAT_INPUT_WORD_STEP_WAIT_CATEGORY;
        }
        break;
    case EASY_CHAT_INPUT_WORD_STEP_BUTTON:
        if (!EasyChatInputView_WaitCommandAll(wk->vwk)) {
            break;
        }
        if (wk->keyTrg & PAD_KEY_UP) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (wk->buttonPosition != BUTTON_POSITION_DECIDE) {
                wk->buttonPosition ^= 1;
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
            } else {
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA_SELECT);
                *seq = EASY_CHAT_INPUT_WORD_STEP_EDIT;
            }
        } else if (wk->keyTrg & PAD_KEY_DOWN) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (wk->buttonPosition != BUTTON_POSITION_DECIDE) {
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA_SELECT);
                *seq = EASY_CHAT_INPUT_WORD_STEP_EDIT;
            } else {
                wk->buttonPosition ^= 1;
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
            }
        } else if (wk->keyTrg & PAD_BUTTON_START) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            wk->buttonPosition = BUTTON_POSITION_DECIDE;
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
        } else if (wk->keyTrg & PAD_BUTTON_A) {
            if (wk->buttonPosition == BUTTON_POSITION_DECIDE) {
                if (EasyChatInput_CheckInputComplete(wk)) {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                } else {
                    GFL_SoundSEPlay(SEQ_SE_BEEP);
                }
                *seq = EASY_CHAT_INPUT_WORD_STEP_START_OK;
            } else {
                GFL_SoundSEPlay(SEQ_SE_CANCEL1);
                *seq = EASY_CHAT_INPUT_WORD_STEP_START_CANCEL;
            }
        } else if (wk->keyTrg & PAD_BUTTON_B) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            *seq = EASY_CHAT_INPUT_WORD_STEP_START_CANCEL;
        }
        break;
    case EASY_CHAT_INPUT_WORD_STEP_START_OK:
        *seq = EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT;
        EasyChatInput_SetSubProc(wk, EasyChatInput_SubProcCommandOK);
        break;
    case EASY_CHAT_INPUT_WORD_STEP_START_CANCEL:
        *seq = EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT;
        EasyChatInput_SetSubProc(wk, EasyChatInput_SubProcCommandCancel);
        break;
    case EASY_CHAT_INPUT_WORD_STEP_RESUME_INPUT:
        *seq = EASY_CHAT_INPUT_WORD_STEP_BUTTON;
        break;
    case EASY_CHAT_INPUT_WORD_STEP_WAIT_COMMAND_BUTTON:
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            EasyChatInput_ChangeMainProc(wk, EasyChatInput_MainProcCommandButton);
        }
        break;
    case EASY_CHAT_INPUT_WORD_STEP_WAIT_CATEGORY:
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            EasyChatInput_ChangeMainProc(wk, EasyChatInput_MainProcCategory);
        }
        break;
    }
    return FALSE;
}

static BOOL EasyChatInput_MainProcDoubleWord(PMSInputWork *wk, u32 *seq) {
    if (*seq <= EASY_CHAT_INPUT_WORD_STEP_BUTTON && EasyChatInput_KeyStatusChange(wk, seq) &&
        wk->keyMode == KEY_MODE_KEY) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return FALSE;
    }
    if (wk->keyMode == KEY_MODE_KEY) {
        return EasyChatInput_DoubleWordKey(wk, seq);
    }
    return EasyChatInput_WordTouch(wk, seq);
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

static BOOL EasyChatInput_SentenceKey(PMSInputWork *wk, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_SENTENCE_STEP_INIT:
        wk->sentenceEditPositionMax = EasyChatInputView_GetSentenceEditPositionMax(wk->vwk);
        *seq = EASY_CHAT_INPUT_SENTENCE_STEP_EDIT;
        // fallthrough
    case EASY_CHAT_INPUT_SENTENCE_STEP_EDIT:
        if (EasyChatInputParam_HasStartSentence(wk->param)) {
            if (wk->keyRepeat & PAD_KEY_LEFT) {
                break;
            }
            if (wk->keyRepeat & PAD_KEY_RIGHT) {
                break;
            }
        }
        if (wk->keyTrg & PAD_KEY_UP) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (wk->editPosition == 0) {
                wk->buttonPosition = BUTTON_POSITION_CANCEL;
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_BUTTON);
                *seq = EASY_CHAT_INPUT_SENTENCE_STEP_BUTTON;
            } else if (wk->sentenceEditPositionMax > 1 && wk->editPosition != 0) {
                wk->editPosition--;
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_EDITAREA_CURSOR);
            }
        } else if (wk->keyTrg & PAD_KEY_DOWN) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (wk->sentenceEditPositionMax > 1 && wk->editPosition < wk->sentenceEditPositionMax - 1) {
                wk->editPosition++;
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_EDITAREA_CURSOR);
            } else {
                wk->buttonPosition = BUTTON_POSITION_DECIDE;
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_BUTTON);
                *seq = EASY_CHAT_INPUT_SENTENCE_STEP_BUTTON;
            }
        } else if ((wk->keyTrg & PAD_BUTTON_START) ||
                   ((wk->keyTrg & PAD_BUTTON_A) && wk->sentenceEditPositionMax == 0)) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            wk->buttonPosition = BUTTON_POSITION_DECIDE;
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_BUTTON);
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_BUTTON;
        } else if (wk->keyRepeat & PAD_KEY_LEFT) {
            GFL_SoundSEPlay(SEQ_SE_SYS_37);
            wk->editPosition = 0;
            EasyChatInput_SentenceDecrement(&wk->sentenceWork, &wk->sentence);
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA);
            EasyChatInputView_SetSentenceArrow(wk->vwk, EASY_CHAT_INPUT_VIEW_SENTENCE_ARROW_PREVIOUS);
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_UPDATE;
        } else if (wk->keyRepeat & PAD_KEY_RIGHT) {
            GFL_SoundSEPlay(SEQ_SE_SYS_37);
            wk->editPosition = 0;
            EasyChatInput_SentenceIncrement(&wk->sentenceWork, &wk->sentence);
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA);
            EasyChatInputView_SetSentenceArrow(wk->vwk, EASY_CHAT_INPUT_VIEW_SENTENCE_ARROW_NEXT);
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_UPDATE;
        } else if (wk->keyTrg & PAD_BUTTON_B) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            EasyChatInput_SetSubProc(wk, EasyChatInput_SubProcCommandCancel);
        } else if (wk->keyTrg & PAD_BUTTON_A) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            EasyChatInput_ResetCategoryPosition(wk);
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_CATEGORY);
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_CATEGORY;
        }
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_UPDATE:
        if (EasyChatInputView_WaitCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA)) {
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_INIT;
        }
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_BUTTON:
        if (!EasyChatInputView_WaitCommandAll(wk->vwk)) {
            break;
        }
        if (wk->keyTrg & PAD_KEY_UP) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (wk->buttonPosition != BUTTON_POSITION_DECIDE) {
                wk->buttonPosition ^= 1;
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
            } else {
                wk->editPosition = wk->sentenceEditPositionMax != 0 ? wk->sentenceEditPositionMax - 1 : 0;
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA_SELECT);
                *seq = EASY_CHAT_INPUT_SENTENCE_STEP_INIT;
            }
        } else if (wk->keyTrg & PAD_KEY_DOWN) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (wk->buttonPosition != BUTTON_POSITION_DECIDE) {
                wk->editPosition = 0;
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA_SELECT);
                *seq = EASY_CHAT_INPUT_SENTENCE_STEP_INIT;
            } else {
                wk->buttonPosition ^= 1;
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
            }
        } else if (wk->keyTrg & PAD_BUTTON_START) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            wk->buttonPosition = BUTTON_POSITION_DECIDE;
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
        } else if (wk->keyTrg & PAD_BUTTON_A) {
            if (wk->buttonPosition == BUTTON_POSITION_DECIDE) {
                if (EasyChatInput_CheckInputComplete(wk)) {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                } else {
                    GFL_SoundSEPlay(SEQ_SE_BEEP);
                }
                *seq = EASY_CHAT_INPUT_SENTENCE_STEP_START_OK;
            } else {
                GFL_SoundSEPlay(SEQ_SE_CANCEL1);
                *seq = EASY_CHAT_INPUT_SENTENCE_STEP_START_CANCEL;
            }
        } else if (wk->keyTrg & PAD_BUTTON_B) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_START_CANCEL;
        }
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_START_OK:
        *seq = EASY_CHAT_INPUT_SENTENCE_STEP_RESUME_BUTTON;
        EasyChatInput_SetSubProc(wk, EasyChatInput_SubProcCommandOK);
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_START_CANCEL:
        *seq = EASY_CHAT_INPUT_SENTENCE_STEP_RESUME_BUTTON;
        EasyChatInput_SetSubProc(wk, EasyChatInput_SubProcCommandCancel);
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_RESUME_BUTTON:
        *seq = EASY_CHAT_INPUT_SENTENCE_STEP_BUTTON;
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_COMMAND_BUTTON:
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            EasyChatInput_ChangeMainProc(wk, EasyChatInput_MainProcCommandButton);
        }
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_CATEGORY:
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            EasyChatInput_ChangeMainProc(wk, EasyChatInput_MainProcCategory);
        }
        break;
    }
    return FALSE;
}

static BOOL EasyChatInput_SentenceTouch(PMSInputWork *wk, u32 *seq) {
    s32 hit;

    switch (*seq) {
    case EASY_CHAT_INPUT_SENTENCE_STEP_INIT:
        wk->sentenceEditPositionMax = EasyChatInputView_GetSentenceEditPositionMax(wk->vwk);
        *seq = EASY_CHAT_INPUT_SENTENCE_STEP_EDIT;
        // fallthrough
    case EASY_CHAT_INPUT_SENTENCE_STEP_EDIT:
    case EASY_CHAT_INPUT_SENTENCE_STEP_BUTTON:
        hit = EasyChatInput_SentenceTouchType(wk);
        if (hit > -1) {
            wk->editPosition = 0;
            EasyChatInput_SentenceSetDirect(&wk->sentenceWork, &wk->sentence, hit);
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_UPDATE;
            break;
        }
        hit = EasyChatInput_SentenceTouchArea(wk);
        switch (hit) {
        case EASY_CHAT_INPUT_SENTENCE_HIT_OK:
            if (EasyChatInput_CheckInputComplete(wk)) {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            } else {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
            }
            wk->buttonPosition = BUTTON_POSITION_DECIDE;
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA);
            *seq = hit + EASY_CHAT_INPUT_SENTENCE_STEP_START_OK;
            break;
        case EASY_CHAT_INPUT_SENTENCE_HIT_CANCEL:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            wk->buttonPosition = BUTTON_POSITION_CANCEL;
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA);
            *seq = hit + EASY_CHAT_INPUT_SENTENCE_STEP_START_OK;
            break;
        case EASY_CHAT_INPUT_SENTENCE_HIT_PREVIOUS_LOWER:
        case EASY_CHAT_INPUT_SENTENCE_HIT_PREVIOUS_UPPER:
            GFL_SoundSEPlay(SEQ_SE_SYS_37);
            wk->editPosition = 0;
            EasyChatInput_SentenceDecrement(&wk->sentenceWork, &wk->sentence);
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA);
            EasyChatInputView_SetSentenceArrow(wk->vwk, EASY_CHAT_INPUT_VIEW_SENTENCE_ARROW_PREVIOUS);
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_UPDATE;
            break;
        case EASY_CHAT_INPUT_SENTENCE_HIT_NEXT_LOWER:
        case EASY_CHAT_INPUT_SENTENCE_HIT_NEXT_UPPER:
            GFL_SoundSEPlay(SEQ_SE_SYS_37);
            wk->editPosition = 0;
            EasyChatInput_SentenceIncrement(&wk->sentenceWork, &wk->sentence);
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA);
            EasyChatInputView_SetSentenceArrow(wk->vwk, EASY_CHAT_INPUT_VIEW_SENTENCE_ARROW_NEXT);
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_UPDATE;
            break;
        case EASY_CHAT_INPUT_SENTENCE_HIT_FIRST_WORD:
        case EASY_CHAT_INPUT_SENTENCE_HIT_SECOND_WORD:
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            EasyChatInput_ResetCategoryPosition(wk);
            wk->editPosition = hit - EASY_CHAT_INPUT_SENTENCE_HIT_FIRST_WORD;
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_EDITAREA_TO_CATEGORY);
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_CATEGORY;
            break;
        }
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_UPDATE:
        if (EasyChatInputView_WaitCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA)) {
            *seq = EASY_CHAT_INPUT_SENTENCE_STEP_INIT;
        }
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_START_OK:
        *seq = EASY_CHAT_INPUT_SENTENCE_STEP_RESUME_BUTTON;
        EasyChatInput_SetSubProc(wk, EasyChatInput_SubProcCommandOK);
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_START_CANCEL:
        *seq = EASY_CHAT_INPUT_SENTENCE_STEP_RESUME_BUTTON;
        EasyChatInput_SetSubProc(wk, EasyChatInput_SubProcCommandCancel);
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_RESUME_BUTTON:
        *seq = EASY_CHAT_INPUT_SENTENCE_STEP_BUTTON;
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_COMMAND_BUTTON:
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            EasyChatInput_ChangeMainProc(wk, EasyChatInput_MainProcCommandButton);
        }
        break;
    case EASY_CHAT_INPUT_SENTENCE_STEP_WAIT_CATEGORY:
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            EasyChatInput_ChangeMainProc(wk, EasyChatInput_MainProcCategory);
        }
        break;
    }
    return FALSE;
}

static BOOL EasyChatInput_MainProcSentence(PMSInputWork *wk, u32 *seq) {
    if (*seq <= EASY_CHAT_INPUT_SENTENCE_STEP_BUTTON && EasyChatInput_KeyStatusChange(wk, seq) &&
        wk->keyMode == KEY_MODE_KEY) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return FALSE;
    }
    if (wk->keyMode == KEY_MODE_KEY) {
        return EasyChatInput_SentenceKey(wk, seq);
    }
    return EasyChatInput_SentenceTouch(wk, seq);
}

enum {
    EASY_CHAT_INPUT_COMMAND_STEP_INPUT = 0,
    EASY_CHAT_INPUT_COMMAND_STEP_START_OK = 1,
    EASY_CHAT_INPUT_COMMAND_STEP_START_CANCEL = 2,
    EASY_CHAT_INPUT_COMMAND_STEP_RESUME_OK = 3,
    EASY_CHAT_INPUT_COMMAND_STEP_RESUME_CANCEL = 4,
    EASY_CHAT_INPUT_COMMAND_STEP_WAIT_EDIT = 5,
};

static BOOL EasyChatInput_MainProcCommandButton(PMSInputWork *wk, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_COMMAND_STEP_INPUT:
        if (!EasyChatInputView_WaitCommandAll(wk->vwk)) {
            break;
        }
        if (wk->keyTrg & PAD_KEY_UP) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (wk->buttonPosition != BUTTON_POSITION_DECIDE) {
                wk->buttonPosition ^= 1;
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
            } else {
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA_SELECT);
                *seq = EASY_CHAT_INPUT_COMMAND_STEP_INPUT;
            }
        } else if (wk->keyTrg & PAD_KEY_DOWN) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            if (wk->buttonPosition != BUTTON_POSITION_DECIDE) {
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_BUTTON_TO_EDITAREA_SELECT);
                *seq = EASY_CHAT_INPUT_COMMAND_STEP_INPUT;
            } else {
                wk->buttonPosition ^= 1;
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
            }
        } else if (wk->keyTrg & PAD_BUTTON_START) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            wk->buttonPosition = BUTTON_POSITION_DECIDE;
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_BUTTON_CURSOR);
        } else if (wk->keyTrg & PAD_BUTTON_A) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            if (wk->buttonPosition == BUTTON_POSITION_DECIDE) {
                *seq = EASY_CHAT_INPUT_COMMAND_STEP_START_OK;
            } else {
                *seq = EASY_CHAT_INPUT_COMMAND_STEP_START_CANCEL;
            }
        } else if (wk->keyTrg & PAD_BUTTON_B) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            *seq = EASY_CHAT_INPUT_COMMAND_STEP_START_CANCEL;
        }
        break;
    case EASY_CHAT_INPUT_COMMAND_STEP_START_OK:
        *seq = EASY_CHAT_INPUT_COMMAND_STEP_RESUME_OK;
        EasyChatInput_SetSubProc(wk, EasyChatInput_SubProcCommandOK);
        break;
    case EASY_CHAT_INPUT_COMMAND_STEP_START_CANCEL:
        *seq = EASY_CHAT_INPUT_COMMAND_STEP_RESUME_CANCEL;
        EasyChatInput_SetSubProc(wk, EasyChatInput_SubProcCommandCancel);
        break;
    case EASY_CHAT_INPUT_COMMAND_STEP_RESUME_OK:
    case EASY_CHAT_INPUT_COMMAND_STEP_RESUME_CANCEL:
        *seq = EASY_CHAT_INPUT_COMMAND_STEP_INPUT;
        break;
    case EASY_CHAT_INPUT_COMMAND_STEP_WAIT_EDIT:
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            EasyChatInput_ChangeMainProc(wk, EasyChatInput_MainProcEditArea);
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

static BOOL EasyChatInput_MainProcCategory(PMSInputWork *wk, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_CATEGORY_STEP_INPUT:
        if (EasyChatInputView_WaitCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY_CURSOR) &&
            EasyChatInputView_WaitCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY) &&
            EasyChatInputView_WaitCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_FLASH_SEARCH_ERASE)) {
            EasyChatInput_CategoryInput(wk, seq);
        }
        break;
    case EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_ERASE_FLASH:
        if (EasyChatInputView_WaitCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_FLASH_SEARCH_ERASE)) {
            if (wk->categoryPositionSaved != CATEGORY_POSITION_ERASE) {
                wk->categoryPosition = wk->categoryPositionSaved;
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY_CURSOR);
            }
            *seq = EASY_CHAT_INPUT_CATEGORY_STEP_INPUT;
        }
        break;
    case EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION:
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            if (wk->nextProc == EasyChatInput_MainProcEditArea) {
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_KTCHANGE_EDITAREA);
            }
            *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_NEXT_PROC;
        }
        break;
    case EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_NEXT_PROC:
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            EasyChatInput_ChangeMainProc(wk, wk->nextProc);
        }
        break;
    case EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_MODE_ENABLE:
        if (EasyChatInputView_WaitCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE_ENABLE)) {
            *seq = EASY_CHAT_INPUT_CATEGORY_STEP_INPUT;
        }
        break;
    }
    return FALSE;
}

static void EasyChatInput_CategoryKey(PMSInputWork *wk, u32 *seq) {
    if ((wk->keyTrg & PAD_BUTTON_START) && wk->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
        wk->categoryPosition = CATEGORY_POSITION_SEARCH;
        if (EasyChatInputSearch_Search(wk->search)) {
            EasyChatInput_StartWordWindow(wk);
            *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION;
        } else {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY_CURSOR);
        }
        return;
    }
    if (wk->modeButton == EASY_CHAT_INPUT_MODE_BUTTON_HELD || (wk->keyTrg & PAD_BUTTON_SELECT)) {
        GFL_SoundSEPlay(SEQ_SE_SELECT4);
        wk->categoryMode ^= 1;
        EasyChatInput_ResetCategoryPosition(wk);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE_ENABLE);
        *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_MODE_ENABLE;
        return;
    }
    if (wk->keyTrg & PAD_BUTTON_B) {
        if (wk->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL && EasyChatInputSearch_DelChar(wk->search)) {
            wk->categoryPositionSaved = wk->categoryPosition;
            *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_ERASE_FLASH;
            if (wk->categoryPosition != CATEGORY_POSITION_ERASE) {
                wk->categoryPosition = CATEGORY_POSITION_ERASE;
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY_CURSOR);
            }
            GFL_SoundSEPlay(SEQ_SE_CANCEL3);
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_FLASH_SEARCH_ERASE);
            EasyChatInputSearch_Search(wk->search);
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE);
            return;
        }
        if (wk->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL &&
            wk->categoryPosition != CATEGORY_POSITION_BACK) {
            wk->categoryPosition = CATEGORY_POSITION_BACK;
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY_CURSOR);
        }
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CATEGORY_TO_EDITAREA);
        wk->nextProc = EasyChatInput_MainProcEditArea;
        *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION;
        return;
    }
    if (wk->keyTrg & PAD_BUTTON_A) {
        if (wk->categoryPosition == CATEGORY_POSITION_SEARCH) {
            if (EasyChatInputSearch_Search(wk->search)) {
                EasyChatInput_StartWordWindow(wk);
                *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION;
            } else {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
            }
        } else if (wk->categoryPosition == CATEGORY_POSITION_ERASE) {
            if (wk->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL && EasyChatInputSearch_DelChar(wk->search)) {
                wk->categoryPositionSaved = wk->categoryPosition;
                *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_ERASE_FLASH;
                GFL_SoundSEPlay(SEQ_SE_CANCEL3);
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_FLASH_SEARCH_ERASE);
                EasyChatInputSearch_Search(wk->search);
                EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE);
            } else {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
            }
        } else if (wk->categoryPosition == CATEGORY_POSITION_BACK) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CATEGORY_TO_EDITAREA);
            wk->nextProc = EasyChatInput_MainProcEditArea;
            *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION;
        } else if (wk->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY);
            if (EasyChatInput_IsCategoryEnabled(wk)) {
                EasyChatInput_StartWordWindow(wk);
                *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION;
            } else {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
            }
        } else {
            EasyChatInputSearch_AddChar(wk->search, wk->categoryPosition);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            EasyChatInputSearch_Search(wk->search);
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE);
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY);
        }
        return;
    }
    if (EasyChatInput_CategoryMoveCursor(wk)) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY_CURSOR);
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

static int EasyChatInput_CategoryTouchButtons(PMSInputWork *wk) {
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
        if (wk->modeButton == EASY_CHAT_INPUT_MODE_BUTTON_HELD) {
            return EASY_CHAT_INPUT_CATEGORY_BUTTON_MODE;
        }
        break;
    }
    return EASY_CHAT_INPUT_CATEGORY_BUTTON_NONE;
}

static s32 EasyChatInput_TouchReturnButton(PMSInputWork *wk) {
    static const TouchRect sEasyChatInputReturnButtonRects[] = {
        { 168, 191, 232, 255 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };

    return GFL_HIDGetTouchPressedRect(sEasyChatInputReturnButtonRects);
}

static int EasyChatInput_CategoryTouchGroup(PMSInputWork *wk) {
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

static s32 EasyChatInput_CategoryTouchSearchButtons(PMSInputWork *wk) {
    TouchRect rects[4] = {
        { 168, 192, 40, 112 },
        { 168, 192, 112, 184 },
        { 168, 192, 184, 0 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };

    return GFL_HIDGetTouchPressedRect(rects);
}

static int EasyChatInput_CategoryTouchInitial(PMSInputWork *wk) {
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

static void EasyChatInput_CategoryTouch(PMSInputWork *wk, u32 *seq) {
    int pos;

    switch (EasyChatInput_CategoryTouchButtons(wk)) {
    case EASY_CHAT_INPUT_CATEGORY_BUTTON_BACK:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CATEGORY_TO_EDITAREA);
        wk->nextProc = EasyChatInput_MainProcEditArea;
        *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION;
        return;
    case EASY_CHAT_INPUT_CATEGORY_BUTTON_MODE:
        GFL_SoundSEPlay(SEQ_SE_SELECT4);
        wk->categoryMode ^= 1;
        EasyChatInput_ResetCategoryPosition(wk);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE_ENABLE);
        *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_MODE_ENABLE;
        return;
    }
    if (wk->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
        pos = EasyChatInput_CategoryTouchGroup(wk);
        if (pos < 0) {
            return;
        }
        wk->categoryPosition = pos;
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY);
        if (pos >= GROUP_COUNT || EasyChatInputData_GetCategoryWordCount(wk->dwk, wk->categoryPosition) == 0) {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
            return;
        }
        EasyChatInput_StartWordWindow(wk);
        *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION;
        return;
    }
    pos = EasyChatInput_CategoryTouchInitial(wk);
    if (pos > -1) {
        wk->categoryPosition = pos;
        EasyChatInputSearch_AddChar(wk->search, wk->categoryPosition);
        EasyChatInputSearch_Search(wk->search);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_CATEGORY);
        return;
    }
    switch (EasyChatInput_CategoryTouchSearchButtons(wk)) {
    case TOUCH_RECT_NONE:
        break;
    case EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_SUBMIT:
        wk->categoryPosition = CATEGORY_POSITION_SEARCH;
        if (EasyChatInputSearch_Search(wk->search)) {
            EasyChatInput_StartWordWindow(wk);
            *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION;
        } else {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
        break;
    case EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE:
        wk->categoryPosition = CATEGORY_POSITION_ERASE;
        if (EasyChatInputSearch_DelChar(wk->search)) {
            wk->categoryPositionSaved = wk->categoryPosition;
            *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_ERASE_FLASH;
            GFL_SoundSEPlay(SEQ_SE_CANCEL3);
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_FLASH_SEARCH_ERASE);
            EasyChatInputSearch_Search(wk->search);
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE);
        } else {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
        break;
    case EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_BACK:
        wk->categoryPosition = CATEGORY_POSITION_BACK;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CATEGORY_TO_EDITAREA);
        wk->nextProc = EasyChatInput_MainProcEditArea;
        *seq = EASY_CHAT_INPUT_CATEGORY_STEP_WAIT_TRANSITION;
        break;
    }
}

static void EasyChatInput_CategoryInput(PMSInputWork *wk, u32 *seq) {
    if (EasyChatInput_KeyStatusChange(wk, seq)) {
        if (wk->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
            if (wk->keyMode == KEY_MODE_KEY && !(GCTX_HIDGetPressedKeys() & PAD_BUTTON_B)) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                return;
            }
        } else if (wk->keyMode == KEY_MODE_KEY) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return;
        }
    }
    if (EasyChatInputView_WaitCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_CHANGE_CATEGORY_MODE)) {
        if (wk->keyMode == KEY_MODE_KEY) {
            EasyChatInput_CategoryKey(wk, seq);
        } else {
            EasyChatInput_CategoryTouch(wk, seq);
        }
    }
}

static BOOL EasyChatInput_IsCategoryEnabled(PMSInputWork *wk) {
    if (EasyChatInputData_GetCategoryWordCount(wk->dwk, wk->categoryPosition)) {
        return TRUE;
    }
    return FALSE;
}

static BOOL EasyChatInput_CategoryMoveCursor(PMSInputWork *wk) {
    static const EasyChatInputCursorFunction sEasyChatInputCategoryCursorFuncs[] = {
        EasyChatInput_CategoryKeyGroup,
        EasyChatInput_CategoryKeyInitial,
    };

    return sEasyChatInputCategoryCursorFuncs[wk->categoryMode](wk);
}

static BOOL EasyChatInput_CategoryKeyGroup(PMSInputWork *wk) {
    // Where the cursor goes from each group, up, down, left and right
    static const u8 sEasyChatInputGroupCursorMoves[GROUP_COUNT][4] = {
        { 9, 3, 2, 1 }, { 10, 4, 0, 2 }, { 11, 5, 1, 0 }, { 0, 6, 5, 4 },   { 1, 7, 3, 5 },  { 2, 8, 4, 3 },
        { 3, 9, 8, 7 }, { 4, 10, 6, 8 }, { 5, 11, 7, 6 }, { 6, 0, 11, 10 }, { 7, 1, 9, 11 }, { 8, 2, 10, 9 },
    };

    u16 pos = wk->categoryPosition;
    u32 idx = pos;

    if (pos == CATEGORY_POSITION_BACK) {
        idx = GROUP_COUNT;
    }
    if (pos != CATEGORY_POSITION_BACK) {
        wk->categoryPositionPrevious = pos;
        if (wk->keyRepeat & PAD_KEY_UP) {
            wk->categoryPosition = sEasyChatInputGroupCursorMoves[idx][0];
            return TRUE;
        }
        if (wk->keyRepeat & PAD_KEY_DOWN) {
            wk->categoryPosition = sEasyChatInputGroupCursorMoves[idx][1];
            return TRUE;
        }
        if (wk->keyRepeat & PAD_KEY_LEFT) {
            wk->categoryPosition = sEasyChatInputGroupCursorMoves[idx][2];
            return TRUE;
        }
        if (wk->keyRepeat & PAD_KEY_RIGHT) {
            wk->categoryPosition = sEasyChatInputGroupCursorMoves[idx][3];
            return TRUE;
        }
    } else {
        wk->categoryPositionPrevious = CATEGORY_POSITION_BACK;
        if (wk->keyRepeat & PAD_KEY_UP) {
            wk->categoryPosition = 11;
            return TRUE;
        }
        if (wk->keyRepeat & PAD_KEY_DOWN) {
            wk->categoryPosition = 2;
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL EasyChatInput_CategoryKeyInitial(PMSInputWork *wk) {
    u16 pos = wk->categoryPosition;
    int next;

    if (pos != CATEGORY_POSITION_BACK && pos != CATEGORY_POSITION_SEARCH && pos != CATEGORY_POSITION_ERASE) {
        next = CATEGORY_POSITION_NONE;
        if (wk->keyRepeat & PAD_KEY_UP) {
            next = EasyChatInputInitial_GetUp(pos);
        } else if (wk->keyRepeat & PAD_KEY_DOWN) {
            next = EasyChatInputInitial_GetDown(pos);
        } else if (wk->keyRepeat & PAD_KEY_RIGHT) {
            next = EasyChatInputInitial_GetRight(pos);
        } else if (wk->keyRepeat & PAD_KEY_LEFT) {
            next = EasyChatInputInitial_GetLeft(pos);
        }
        if (next != CATEGORY_POSITION_NONE) {
            wk->categoryPositionPrevious = wk->categoryPosition;
            wk->categoryPosition = next;
            return TRUE;
        }
    } else if (wk->keyRepeat & PAD_KEY_UP) {
        next = wk->categoryPositionPrevious <= EASY_CHAT_INPUT_INITIAL_COUNT - 1
                   ? EasyChatInputInitial_GetBottom(wk->categoryPositionPrevious)
                   : CATEGORY_POSITION_NONE;
        if (wk->categoryPosition == CATEGORY_POSITION_SEARCH) {
            if (next >= 20 && next <= 23) {
                wk->categoryPosition = next;
            } else {
                wk->categoryPosition = 22;
            }
        } else if (wk->categoryPosition == CATEGORY_POSITION_ERASE) {
            if (next == 24 || next == 25 || next == 16) {
                wk->categoryPosition = next;
            } else {
                wk->categoryPosition = 25;
            }
        } else {
            if (next == 17 || next == 18 || next == 26) {
                wk->categoryPosition = next;
            } else {
                wk->categoryPosition = 26;
            }
        }
        return TRUE;
    } else if (wk->keyRepeat & PAD_KEY_DOWN) {
        next = wk->categoryPositionPrevious <= EASY_CHAT_INPUT_INITIAL_COUNT - 1
                   ? EasyChatInputInitial_GetBottom(wk->categoryPositionPrevious)
                   : CATEGORY_POSITION_NONE;
        if (wk->categoryPosition == CATEGORY_POSITION_SEARCH) {
            if (next >= 0 && next <= 3) {
                wk->categoryPosition = next;
            } else {
                wk->categoryPosition = 2;
            }
        } else if (wk->categoryPosition == CATEGORY_POSITION_ERASE) {
            if (next >= 4 && next <= 6) {
                wk->categoryPosition = next;
            } else {
                wk->categoryPosition = 5;
            }
        } else {
            if (next >= 7 && next <= 9) {
                wk->categoryPosition = next;
            } else {
                wk->categoryPosition = 8;
            }
        }
        return TRUE;
    } else if (wk->keyRepeat & PAD_KEY_LEFT) {
        switch (pos) {
        case CATEGORY_POSITION_BACK:
            wk->categoryPosition = CATEGORY_POSITION_ERASE;
            break;
        case CATEGORY_POSITION_ERASE:
            wk->categoryPosition = CATEGORY_POSITION_SEARCH;
            break;
        case CATEGORY_POSITION_SEARCH:
            wk->categoryPosition = CATEGORY_POSITION_BACK;
            break;
        }
        return TRUE;
    } else if (wk->keyRepeat & PAD_KEY_RIGHT) {
        switch (pos) {
        case CATEGORY_POSITION_BACK:
            wk->categoryPosition = CATEGORY_POSITION_SEARCH;
            break;
        case CATEGORY_POSITION_ERASE:
            wk->categoryPosition = CATEGORY_POSITION_BACK;
            break;
        case CATEGORY_POSITION_SEARCH:
            wk->categoryPosition = CATEGORY_POSITION_ERASE;
            break;
        }
        return TRUE;
    }
    return FALSE;
}

static void EasyChatInput_SetupWordWindow(EasyChatInputWordWindow *ww, PMSInputWork *wk) {
    ww->top = 0;
    ww->x = 0;
    ww->y = 0;
    ww->wordMax = EasyChatInput_GetCategoryWordMax(wk);
    ww->scrollVector = 0;
    ww->onBack = 0;
    ww->selected = EASY_CHAT_WORD_NULL;
    if (ww->wordMax > WORDWIN_VISIBLE_WORDS) {
        ww->scrollMax = (ww->wordMax - WORDWIN_VISIBLE_WORDS) / 2 + (ww->wordMax & 1);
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
    EASY_CHAT_INPUT_WORDWIN_STEP_INPUT = 0,
    EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_SCROLL = 1,
    EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_SCROLL_CURSOR = 2,
    EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_REDRAW = 3,
    EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_NEXT_PROC = 4,
};

static BOOL EasyChatInput_MainProcWordWindow(PMSInputWork *wk, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_WORDWIN_STEP_INPUT:
        EasyChatInput_WordWindowInput(wk, seq);
        break;
    case EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_SCROLL:
        if (EasyChatInputView_WaitCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_SCROLL_WORDWIN)) {
            *seq = EASY_CHAT_INPUT_WORDWIN_STEP_INPUT;
        }
        break;
    case EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_SCROLL_CURSOR:
        if (EasyChatInputView_WaitCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_SCROLL_WORDWIN)) {
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_WORDWIN_CURSOR);
            *seq = EASY_CHAT_INPUT_WORDWIN_STEP_INPUT;
        }
        break;
    case EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_REDRAW:
        if (EasyChatInputView_WaitCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_REDRAW_WORDWIN)) {
            *seq = EASY_CHAT_INPUT_WORDWIN_STEP_INPUT;
        }
        break;
    case EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_NEXT_PROC:
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            EasyChatInput_ChangeMainProc(wk, wk->nextProc);
            *seq = 0;
        }
        break;
    }
    return FALSE;
}

static void EasyChatInput_WordWindowKey(PMSInputWork *wk, u32 *seq) {
    switch (EasyChatInput_WordWindowCheckKey(&wk->wordWindow, wk->keyRepeat)) {
    case WORDWIN_RESULT_CURSOR:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_WORDWIN_CURSOR);
        return;
    case WORDWIN_RESULT_SCROLL:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_SCROLL_WORDWIN);
        *seq = EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_SCROLL;
        return;
    case WORDWIN_RESULT_SCROLL_CURSOR:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_SCROLL_WORDWIN);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_WORDWIN_CURSOR);
        *seq = EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_SCROLL_CURSOR;
        return;
    }
    if (wk->keyTrg & PAD_BUTTON_B) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_WORDWIN_TO_CATEGORY);
        wk->nextProc = EasyChatInput_MainProcCategory;
        *seq = EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_NEXT_PROC;
        return;
    }
    if (wk->keyTrg & PAD_BUTTON_A) {
        if (wk->wordWindow.onBack) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_WORDWIN_TO_CATEGORY);
            wk->nextProc = EasyChatInput_MainProcCategory;
            *seq = EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_NEXT_PROC;
            return;
        }
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        wk->wordWindow.selected = EASY_CHAT_WORD_NULL;
        EasyChatInput_SetSelectWord(wk);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_WORDWIN);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_WORDWIN_TO_EDITAREA);
        wk->nextProc = EasyChatInput_MainProcEditArea;
        *seq = EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_NEXT_PROC;
    }
}

static int EasyChatInput_WordWindowTouchWord(PMSInputWork *wk) {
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
        switch (EasyChatInputView_GetWordWindowScrollDirection(wk->vwk, x, y)) {
        case EASY_CHAT_INPUT_VIEW_SCROLL_Y_EQUAL:
            wk->scrollBarHeld = TRUE;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return WORDWIN_RESULT_NONE;
        case EASY_CHAT_INPUT_VIEW_SCROLL_Y_ABOVE:
            wk->scrollBarHeld = TRUE;
            EasyChatInputView_SetWordWindowScrollBarY(wk->vwk, y);
            return EasyChatInput_WordWindowScrollBarUp(wk->vwk, &wk->wordWindow);
        case EASY_CHAT_INPUT_VIEW_SCROLL_Y_BELOW:
            wk->scrollBarHeld = TRUE;
            EasyChatInputView_SetWordWindowScrollBarY(wk->vwk, y);
            return EasyChatInput_WordWindowScrollBarDown(wk->vwk, &wk->wordWindow);
        case EASY_CHAT_INPUT_VIEW_SCROLL_Y_UNAVAILABLE:
            break;
        }
    }
    GFL_HIDGetTouchPressedPoint(&x, &y);
    pos = wk->wordWindow.top * 2;
    done = FALSE;
    for (row = 0; row < WORDWIN_ROWS; row++) {
        rects[0].top = row * 24 + 13;
        rects[0].bottom = rects[0].top + 22;
        for (col = 0; col < 2; col++) {
            rects[0].left = col * 112 + 16;
            rects[0].right = rects[0].left + 102;
            if (GFL_HIDGetTouchRectAt(rects, x, y) != -1) {
                wk->wordWindow.selected = pos;
                wk->wordWindow.x = col;
                wk->wordWindow.y = row;
                return WORDWIN_RESULT_DECIDE;
            }
            pos++;
            if (pos >= wk->wordWindow.wordMax - 2) {
                done = TRUE;
                break;
            }
        }
        if (done) {
            break;
        }
    }
    return WORDWIN_RESULT_NONE;
}

static BOOL EasyChatInput_WordWindowTouchScrollBar(PMSInputWork *wk) {
    u32 x, y;

    if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE && wk->scrollBarHeld == TRUE) {
        EasyChatInputView_SetWordWindowScrollBarY(wk->vwk, y);
        return TRUE;
    }
    wk->scrollBarHeld = FALSE;
    return FALSE;
}

static void EasyChatInput_WordWindowTouch(PMSInputWork *wk, u32 *seq) {
    if (EasyChatInput_TouchReturnButton(wk) == 0) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_WORDWIN_TO_CATEGORY);
        wk->nextProc = EasyChatInput_MainProcCategory;
        *seq = EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_NEXT_PROC;
        return;
    }
    if (EasyChatInput_WordWindowTouchScrollBar(wk) == TRUE) {
        switch (EasyChatInput_WordWindowScrollBarMove(wk->vwk, &wk->wordWindow)) {
        case WORDWIN_RESULT_SCROLL:
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_REDRAW_WORDWIN);
            *seq = EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_REDRAW;
            return;
        case WORDWIN_RESULT_SCROLL_CURSOR:
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_REDRAW_WORDWIN);
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_WORDWIN_CURSOR);
            *seq = EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_REDRAW;
            return;
        }
        return;
    }
    switch (EasyChatInput_WordWindowTouchWord(wk)) {
    case WORDWIN_RESULT_DECIDE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        EasyChatInput_SetSelectWord(wk);
        wk->nextProc = EasyChatInput_MainProcEditArea;
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_WORDWIN);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_WORDWIN_TO_EDITAREA);
        *seq = EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_NEXT_PROC;
        break;
    case WORDWIN_RESULT_CURSOR:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_WORDWIN_CURSOR);
        break;
    case WORDWIN_RESULT_SCROLL:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_REDRAW_WORDWIN);
        *seq = EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_REDRAW;
        break;
    case WORDWIN_RESULT_SCROLL_CURSOR:
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_SCROLL_WORDWIN);
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_MOVE_WORDWIN_CURSOR);
        *seq = EASY_CHAT_INPUT_WORDWIN_STEP_WAIT_SCROLL_CURSOR;
        break;
    }
}

static void EasyChatInput_WordWindowInput(PMSInputWork *wk, u32 *seq) {
    if (EasyChatInput_KeyStatusChange(wk, seq) && wk->keyMode == KEY_MODE_KEY &&
        !(GCTX_HIDGetPressedKeys() & PAD_BUTTON_B)) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        return;
    }
    if (wk->keyMode == KEY_MODE_KEY) {
        EasyChatInput_WordWindowKey(wk, seq);
    } else {
        EasyChatInput_WordWindowTouch(wk, seq);
    }
}

static int EasyChatInput_WordWindowCheckKey(EasyChatInputWordWindow *ww, u16 key) {
    u32 pos;

    if (key & PAD_KEY_DOWN) {
        if (ww->onBack) {
            return WORDWIN_RESULT_IGNORE;
        }
        if (ww->y < WORDWIN_ROWS - 1) {
            ww->y++;
            pos = EasyChatInput_WordWindowGetPosition(ww);
            if (pos < ww->wordMax - 2) {
                return WORDWIN_RESULT_CURSOR;
            }
            if (pos == ww->wordMax - 2) {
                if (pos & 1) {
                    ww->x = 0;
                    return WORDWIN_RESULT_CURSOR;
                }
                ww->y--;
                return WORDWIN_RESULT_IGNORE;
            }
            ww->y--;
            return WORDWIN_RESULT_IGNORE;
        }
        if (ww->top < ww->scrollMax) {
            ww->scrollVector = 1;
            ww->top++;
            pos = EasyChatInput_WordWindowGetPosition(ww);
            if (pos < ww->wordMax - 2) {
                return WORDWIN_RESULT_SCROLL;
            }
            ww->x = 0;
            return WORDWIN_RESULT_SCROLL_CURSOR;
        }
        return WORDWIN_RESULT_IGNORE;
    }
    if (key & PAD_KEY_UP) {
        if (ww->onBack) {
            ww->onBack = 0;
            return WORDWIN_RESULT_CURSOR;
        }
        if (ww->y != 0) {
            ww->y--;
            return WORDWIN_RESULT_CURSOR;
        }
        if (ww->top != 0) {
            ww->scrollVector = -1;
            ww->top--;
            return WORDWIN_RESULT_SCROLL;
        }
        return WORDWIN_RESULT_IGNORE;
    }
    if (key & PAD_KEY_LEFT) {
        if (ww->x == 1) {
            ww->x ^= 1;
            pos = EasyChatInput_WordWindowGetPosition(ww);
            if (pos < ww->wordMax - 2) {
                return WORDWIN_RESULT_CURSOR;
            }
            ww->x ^= 1;
        }
        return WORDWIN_RESULT_IGNORE;
    }
    if (key & PAD_KEY_RIGHT) {
        if (ww->x == 0) {
            ww->x ^= 1;
            pos = EasyChatInput_WordWindowGetPosition(ww);
            if (pos < ww->wordMax - 2) {
                return WORDWIN_RESULT_CURSOR;
            }
            ww->x ^= 1;
        }
        return WORDWIN_RESULT_IGNORE;
    }
    if (key & PAD_BUTTON_L) {
        return EasyChatInput_WordWindowPageUp(ww);
    }
    if (key & PAD_BUTTON_R) {
        return EasyChatInput_WordWindowPageDown(ww);
    }
    return WORDWIN_RESULT_NONE;
}

static int EasyChatInput_WordWindowPageUp(EasyChatInputWordWindow *ww) {
    if (ww->top != 0) {
        if (ww->top >= WORDWIN_ROWS) {
            ww->top -= WORDWIN_ROWS;
            ww->scrollVector = -WORDWIN_ROWS;
        } else {
            ww->scrollVector = -ww->top;
            ww->top = 0;
        }
        return WORDWIN_RESULT_SCROLL;
    }
    return WORDWIN_RESULT_IGNORE;
}

static int EasyChatInput_WordWindowPageDown(EasyChatInputWordWindow *ww) {
    if (ww->top < ww->scrollMax) {
        int next = ww->top + WORDWIN_ROWS;

        if (next <= ww->scrollMax) {
            ww->scrollVector = WORDWIN_ROWS;
            ww->top = next;
        } else {
            ww->scrollVector = ww->scrollMax - ww->top;
            ww->top = ww->scrollMax;
        }
        if (EasyChatInput_WordWindowGetPosition(ww) < ww->wordMax - 2) {
            return WORDWIN_RESULT_SCROLL;
        }
        ww->x = 0;
        return WORDWIN_RESULT_SCROLL_CURSOR;
    }
    return WORDWIN_RESULT_IGNORE;
}

static int EasyChatInput_WordWindowScrollBarUp(PMSInputView *vwk, EasyChatInputWordWindow *ww) {
    if (ww->top != 0) {
        ww->top = EasyChatInputView_GetWordWindowScrollBarPosition(vwk, ww->scrollMax);
        ww->scrollVector = 0;
        if (EasyChatInput_WordWindowGetPosition(ww) < ww->wordMax - 2) {
            return WORDWIN_RESULT_SCROLL;
        }
        ww->x = 0;
        return WORDWIN_RESULT_SCROLL_CURSOR;
    }
    return WORDWIN_RESULT_IGNORE;
}

static int EasyChatInput_WordWindowScrollBarDown(PMSInputView *vwk, EasyChatInputWordWindow *ww) {
    if (ww->top < ww->scrollMax) {
        ww->top = EasyChatInputView_GetWordWindowScrollBarPosition(vwk, ww->scrollMax);
        ww->scrollVector = 0;
        if (EasyChatInput_WordWindowGetPosition(ww) < ww->wordMax - 2) {
            return WORDWIN_RESULT_SCROLL;
        }
        ww->x = 0;
        return WORDWIN_RESULT_SCROLL_CURSOR;
    }
    return WORDWIN_RESULT_IGNORE;
}

static int EasyChatInput_WordWindowScrollBarMove(PMSInputView *vwk, EasyChatInputWordWindow *ww) {
    u16 top = ww->top;

    ww->top = EasyChatInputView_GetWordWindowScrollBarPosition(vwk, ww->scrollMax);
    ww->scrollVector = 0;
    if (top != ww->top) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
    }
    if (EasyChatInput_WordWindowGetPosition(ww) < ww->wordMax - 2) {
        return WORDWIN_RESULT_SCROLL;
    }
    ww->x = 0;
    return WORDWIN_RESULT_SCROLL_CURSOR;
}

static BOOL EasyChatInput_SetSelectWord(PMSInputWork *wk) {
    u32 pos = wk->wordWindow.selected;
    u16 word;

    if (pos == EASY_CHAT_WORD_NULL) {
        pos = EasyChatInput_WordWindowGetPosition(&wk->wordWindow);
    }
    if (wk->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
        word = EasyChatInputData_GetCategoryWordCode(wk->dwk, wk->categoryPosition, pos);
    } else {
        word = EasyChatInputSearch_GetResultWord(wk->search, pos);
    }
    switch (wk->inputMode) {
    case EASY_CHAT_INPUT_MODE_WORD:
        wk->words[0] = word;
        break;
    case EASY_CHAT_INPUT_MODE_DOUBLE_WORD:
        wk->words[wk->editPosition] = word;
        break;
    case EASY_CHAT_INPUT_MODE_SENTENCE:
        EasyChatData_SetWord(&wk->sentence, EasyChatInputView_GetSentenceWord(wk->vwk, wk->editPosition), word);
        break;
    }
    return EasyChatInput_CheckInputComplete(wk);
}

enum {
    EASY_CHAT_INPUT_QUIT_STEP_START = 0,
    EASY_CHAT_INPUT_QUIT_STEP_WAIT = 1,
};

static BOOL EasyChatInput_MainProcQuit(PMSInputWork *wk, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_QUIT_STEP_START:
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_QUIT);
        (*seq)++;
        break;
    case EASY_CHAT_INPUT_QUIT_STEP_WAIT:
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void EasyChatInput_SetSubProc(PMSInputWork *wk, EasyChatInputSubProc proc) {
    wk->subProc = proc;
    wk->subSequence = 0;
}

static void EasyChatInput_QuitSubProc(PMSInputWork *wk) {
    wk->subProc = NULL;
}

enum {
    EASY_CHAT_INPUT_FADEIN_STEP_START = 0,
    EASY_CHAT_INPUT_FADEIN_STEP_WAIT = 1,
};

static void EasyChatInput_SubProcFadeIn(PMSInputWork *wk, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_FADEIN_STEP_START:
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_FADEIN);
        (*seq)++;
        break;
    case EASY_CHAT_INPUT_FADEIN_STEP_WAIT:
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            EasyChatInput_QuitSubProc(wk);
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

static void EasyChatInput_SubProcCommandOK(PMSInputWork *wk, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_OK_STEP_START:
        if (!EasyChatInputView_WaitCommandAll(wk->vwk)) {
            break;
        }
        if (EasyChatInput_CheckInputComplete(wk)) {
            EasyChatInput_InitMenuState(&wk->menu, 1, 0);
            wk->buttonPosition = BUTTON_POSITION_DECIDE;
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_PUSH_BUTTON);
            *seq = EASY_CHAT_INPUT_OK_STEP_WAIT_FLASH;
        } else {
            *seq = EASY_CHAT_INPUT_OK_STEP_WAIT_COMMANDS;
        }
        break;
    case EASY_CHAT_INPUT_OK_STEP_WAIT_FLASH:
        switch (EasyChatInputView_GetButtonFlashResult(wk->vwk)) {
        case 0:
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA_CURSOR);
            *seq = EASY_CHAT_INPUT_OK_STEP_WAIT_COMMANDS;
            break;
        case EASY_CHAT_INPUT_VIEW_BUTTON_FLASH_DONE:
            if (wk->inputMode == EASY_CHAT_INPUT_MODE_SENTENCE) {
                EasyChatData_ClearUnusedWords(&wk->sentence, HEAPID_EASY_CHAT_INPUT);
            }
            EasyChatInputParam_SetResult(wk->param, wk->words, &wk->sentence);
            EasyChatInput_ChangeMainProc(wk, EasyChatInput_MainProcQuit);
            *seq = EASY_CHAT_INPUT_OK_STEP_WAIT_COMMANDS;
            break;
        }
        break;
    case EASY_CHAT_INPUT_OK_STEP_WAIT_KEY:
        if (wk->keyTrg & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_PLUS_KEY_MASK)) {
            *seq = EASY_CHAT_INPUT_OK_STEP_WAIT_COMMANDS;
        }
        break;
    case EASY_CHAT_INPUT_OK_STEP_WAIT_COMMANDS:
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            EasyChatInput_QuitSubProc(wk);
        }
        break;
    }
}

enum {
    EASY_CHAT_INPUT_CANCEL_STEP_START = 0,
    EASY_CHAT_INPUT_CANCEL_STEP_WAIT_FLASH = 1,
    EASY_CHAT_INPUT_CANCEL_STEP_WAIT_COMMANDS = 2,
};

static void EasyChatInput_SubProcCommandCancel(PMSInputWork *wk, u32 *seq) {
    switch (*seq) {
    case EASY_CHAT_INPUT_CANCEL_STEP_START:
        EasyChatInput_InitMenuState(&wk->menu, 1, 1);
        wk->buttonPosition = BUTTON_POSITION_CANCEL;
        EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_PUSH_BUTTON);
        *seq = EASY_CHAT_INPUT_CANCEL_STEP_WAIT_FLASH;
        break;
    case EASY_CHAT_INPUT_CANCEL_STEP_WAIT_FLASH:
        switch (EasyChatInputView_GetButtonFlashResult(wk->vwk)) {
        case 0:
            EasyChatInputView_SetCommand(wk->vwk, EASY_CHAT_INPUT_VIEW_COMMAND_UPDATE_EDITAREA_CURSOR);
            *seq = EASY_CHAT_INPUT_CANCEL_STEP_WAIT_COMMANDS;
            break;
        case EASY_CHAT_INPUT_VIEW_BUTTON_FLASH_DONE:
            EasyChatInput_ChangeMainProc(wk, EasyChatInput_MainProcQuit);
            *seq = EASY_CHAT_INPUT_CANCEL_STEP_WAIT_COMMANDS;
            break;
        }
        break;
    case EASY_CHAT_INPUT_CANCEL_STEP_WAIT_COMMANDS:
        if (EasyChatInputView_WaitCommandAll(wk->vwk)) {
            EasyChatInput_QuitSubProc(wk);
        }
        break;
    }
}

static BOOL EasyChatInput_CheckInputComplete(PMSInputWork *wk) {
    switch (wk->inputMode) {
    case EASY_CHAT_INPUT_MODE_WORD:
        if (wk->words[0] != EASY_CHAT_WORD_NULL) {
            return TRUE;
        }
        return FALSE;
    case EASY_CHAT_INPUT_MODE_DOUBLE_WORD:
        if (wk->words[0] != EASY_CHAT_WORD_NULL && wk->words[1] != EASY_CHAT_WORD_NULL) {
            return TRUE;
        }
        return FALSE;
    case EASY_CHAT_INPUT_MODE_SENTENCE:
        return EasyChatData_IsComplete(&wk->sentence, HEAPID_EASY_CHAT_INPUT);
    }
    return FALSE;
}

static void EasyChatInput_InitMenuState(EasyChatInputMenu *menu, u8 max, u8 pos) {
    menu->pos = pos;
    menu->max = max;
}

int *EasyChatInput_GetKeyModePtr(const PMSInputWork *wk) {
    return (int *)&wk->keyMode;
}

u32 EasyChatInput_GetInputMode(const PMSInputWork *wk) {
    return wk->inputMode;
}

u32 EasyChatInput_GetCategoryMode(const PMSInputWork *wk) {
    return wk->categoryMode;
}

u16 EasyChatInput_GetSentenceType(const PMSInputWork *wk) {
    return EasyChatData_GetType(&wk->sentence);
}

u16 EasyChatInput_GetEditWord(const PMSInputWork *wk, u32 index) {
    if (wk->inputMode == EASY_CHAT_INPUT_MODE_SENTENCE) {
        return EasyChatData_GetWord(&wk->sentence, index);
    }
    return wk->words[index];
}

StrBuf *EasyChatInput_GetEditSourceString(const PMSInputWork *wk, HeapID heapId) {
    return EasyChatData_GetSentenceString(&wk->sentence, heapId);
}

u32 EasyChatInput_GetEditAreaCursorPosition(const PMSInputWork *wk) {
    return wk->editPosition;
}

u32 EasyChatInput_GetButtonCursorPosition(const PMSInputWork *wk) {
    return wk->buttonPosition;
}

u32 EasyChatInput_GetCategoryCursorPosition(const PMSInputWork *wk) {
    return wk->categoryPosition;
}

u32 EasyChatInput_GetCategoryPositionSaved(const PMSInputWork *wk) {
    return wk->categoryPositionSaved;
}

u32 EasyChatInput_GetCategoryWordMax(const PMSInputWork *wk) {
    if (wk->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
        return EasyChatInputData_GetCategoryWordCount(wk->dwk, wk->categoryPosition) + 2;
    }
    return EasyChatInputSearch_GetResultCount(wk->search) + 2;
}

void EasyChatInput_GetCategoryWord(const PMSInputWork *wk, u32 index, StrBuf *buf) {
    if (wk->categoryMode == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
        EasyChatInputData_GetCategoryWord(wk->dwk, wk->categoryPosition, index, buf);
    } else {
        EasyChatInputSearch_GetResultString(wk->search, index, buf);
    }
}

u32 EasyChatInput_GetWordWindowCursorPosition(const PMSInputWork *wk) {
    if (wk->wordWindow.onBack) {
        return -1;
    }
    return EasyChatInput_WordWindowGetCursorPosition(&wk->wordWindow);
}

int EasyChatInput_GetWordWindowScrollVector(const PMSInputWork *wk) {
    return EasyChatInput_WordWindowGetScrollVector(&wk->wordWindow);
}

BOOL EasyChatInput_GetWordWindowTopLine(const PMSInputWork *wk) {
    return EasyChatInput_WordWindowGetTop(&wk->wordWindow);
}

BOOL EasyChatInput_GetWordWinScrollMax(const PMSInputWork *wk) {
    return EasyChatInput_WordWindowGetScrollMax(&wk->wordWindow);
}

BOOL EasyChatInput_HasStartSentence(const PMSInputWork *wk) {
    return EasyChatInputParam_HasStartSentence(wk->param);
}

TCBManager *EasyChatInput_GetTCBManager(const PMSInputWork *wk) {
    return wk->tcbMgr;
}

void EasyChatInput_GetSearchInputString(const PMSInputWork *wk, StrBuf *buf) {
    EasyChatInputSearch_GetInputString(wk->search, buf);
}

void EasyChatInput_ResetSearch(const PMSInputWork *wk) {
    EasyChatInputSearch_Reset(wk->search);
}

void EasyChatInput_GetWordWindowScroll(const PMSInputWork *wk, u16 *top, u16 *scrollMax) {
    *top = wk->wordWindow.top;
    *scrollMax = wk->wordWindow.scrollMax;
}

u32 EasyChatInput_GetSearchResultCount(const PMSInputWork *wk) {
    return EasyChatInputSearch_GetResultCount(wk->search);
}

u32 EasyChatInput_GetSearchInputLen(const PMSInputWork *wk) {
    return EasyChatInputSearch_GetInputLen(wk->search);
}

void EasyChatInput_GetSearchResultString(const PMSInputWork *wk, u32 index, StrBuf *buf) {
    EasyChatInputSearch_GetResultString(wk->search, index, buf);
}

BOOL EasyChatInput_IsEditComplete(const PMSInputWork *wk) {
    return EasyChatInput_CheckInputComplete((PMSInputWork *)wk);
}

void EasyChatInput_ResetCategoryPosition(PMSInputWork *wk) {
    wk->categoryPosition = 0;
    wk->categoryPositionPrevious = CATEGORY_POSITION_NONE;
    wk->categoryPositionSaved = CATEGORY_POSITION_ERASE;
}
