#include "types.h"
#include "app/pokedex/pokedex_area_list.h"
#include "app/pokedex/pokedex_area_list_view.h"
#include "app/pokedex/pokedex_common.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/hw.h"
#include "system/game/game_data.h"
#include "system/player/player_medal_box.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/pokedex_habitat.h"

// The Pokédex's list of areas: its process and its states. The ROM doesn't name this file; pokedex_area_list.c is a
// guess after what the screen lists

// How far the touch bar and the heading slide in from, and by how much a frame
#define SLIDE_DISTANCE 48
#define SLIDE_SPEED 8

// The frames a color of the chosen row's blink lasts for
#define BLINK_FRAMES 4

#define KIND_NONE 3

// 8 only fills the state tables' empty slots
enum {
    STATE_INIT,
    STATE_FADE_IN,
    STATE_FADE_OUT,
    STATE_LIST,
    STATE_BUTTON,
    STATE_JUMP,
    STATE_DECIDE,
    STATE_END,
    STATE_COUNT = 9,
};

// The steps of the process's init, of the states that fade in and out, of a button and of the decision
enum {
    INIT_CREATE,
    INIT_SETUP,
    INIT_DRAW,
};

enum {
    FADE_IN_WAIT_PRINT,
    FADE_IN_WAIT_FADE,
    FADE_IN_SLIDE,
};

enum {
    FADE_OUT_WAIT_PRINT,
    FADE_OUT_SLIDE,
};

enum {
    BUTTON_START,
    BUTTON_WAIT,
};

enum {
    DECIDE_START,
    DECIDE_RESTORE_1,
    DECIDE_FLASH_2,
    DECIDE_RESTORE_2,
    DECIDE_FADE,
};

// What the next state of a button is given
#define STATE_PARAM_NORMAL 8
#define STATE_PARAM_NO_WAIT 9

// The rectangles of the lower screen
enum {
    TOUCH_NONE = -1,
    TOUCH_DECIDE,
    // The places of a row's marks, from the right
    TOUCH_MARK_RIGHT,
    TOUCH_MARK_MIDDLE = TOUCH_MARK_RIGHT + POKEDEX_AREA_LIST_ROWS,
    TOUCH_MARK_LEFT = TOUCH_MARK_MIDDLE + POKEDEX_AREA_LIST_ROWS,
    TOUCH_MODE = TOUCH_MARK_LEFT + POKEDEX_AREA_LIST_ROWS,
    TOUCH_SHORTCUT,
    TOUCH_EXIT,
    TOUCH_RETURN,
    TOUCH_MODE_UPPER,
    TOUCH_MODE_LOWER,
    TOUCH_MODE_HABITAT,
};

typedef void (*PokedexAreaListStateFunction)(PokedexAreaListWork *work);

static BOOL PokedexAreaList_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokedexAreaList_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL PokedexAreaList_ProcEnd(GameProc *proc, u32 *state, void *param, void *work);
static void PokedexAreaList_InitVBlank(PokedexAreaListWork *work);
static void PokedexAreaList_ExitVBlank(PokedexAreaListWork *work);
static void PokedexAreaList_VBlankTask(TCB *tcb, void *data);
static void PokedexAreaList_InitHBlank(PokedexAreaListWork *work);
static void PokedexAreaList_ExitHBlank(PokedexAreaListWork *work);
static void PokedexAreaList_HBlankTask(TCB *tcb, void *data);
static PokedexAreaListWork *PokedexAreaList_CreateWork(GameProc *proc, PokedexHabitatSummaryParam *param);
static void PokedexAreaList_FreeWork(GameProc *proc, PokedexAreaListWork *work);
static void PokedexAreaList_InitList(PokedexAreaListWork *work);
static void PokedexAreaList_ExitList(PokedexAreaListWork *work);
static BOOL PokedexAreaList_Main(PokedexAreaListWork *work);
static void PokedexAreaList_SetState(PokedexAreaListWork *work, u32 state, u32 param);
static void PokedexAreaList_StateFadeIn(PokedexAreaListWork *work);
static void PokedexAreaList_StateFadeOut(PokedexAreaListWork *work);
static void PokedexAreaList_StateInit(PokedexAreaListWork *work);
static void PokedexAreaList_StateEnd(PokedexAreaListWork *work);
static void PokedexAreaList_StateList(PokedexAreaListWork *work);
static void PokedexAreaList_StateButton(PokedexAreaListWork *work);
static BOOL PokedexAreaList_Input(PokedexAreaListWork *work);
static void PokedexAreaList_StateJump(PokedexAreaListWork *work);
static void PokedexAreaList_StateDecide(PokedexAreaListWork *work);
static void PokedexAreaList_SetListResult(PokedexAreaListWork *work, s32 result);
static void PokedexAreaList_PrintHeading(PokedexAreaListWork *work);
static void PokedexAreaList_PrintModes(PokedexAreaListWork *work);
static void PokedexAreaList_LoadNationalObtained(PokedexAreaListWork *work);
static void PokedexAreaList_InitModes(PokedexAreaListWork *work);
static u32 PokedexAreaList_GetMarkKind(PokedexHabitatSummary *area, u32 place);
static void PokedexAreaList_StartButton(PokedexAreaListWork *work, u8 actor, u8 anim, u32 nextState, u32 param,
                                        u32 nextParam);
static void PokedexAreaList_SetResult(PokedexAreaListWork *work, u32 result);
static void PokedexAreaList_ToggleShortcut(PokedexAreaListWork *work);
static void PokedexAreaList_UpdateShortcut(PokedexAreaListWork *work);

const GameProcFunctions PokedexAreaList_ProcFunctions = {
    PokedexAreaList_ProcInit,
    PokedexAreaList_ProcMain,
    PokedexAreaList_ProcEnd,
};

static const PokedexAreaListStateFunction sPokedexAreaListStates[STATE_COUNT] = {
    PokedexAreaList_StateInit,   PokedexAreaList_StateFadeIn, PokedexAreaList_StateFadeOut,
    PokedexAreaList_StateList,   PokedexAreaList_StateButton, PokedexAreaList_StateJump,
    PokedexAreaList_StateDecide, PokedexAreaList_StateEnd,    NULL,
};

// Whether a state runs the list
static const BOOL sPokedexAreaListStateRunsList[STATE_COUNT] = {
    FALSE, FALSE, FALSE, TRUE, FALSE, FALSE, FALSE, FALSE, FALSE,
};

// clang-format off
static const TouchRect sPokedexAreaListTouchRects[] = {
    { 0, 64, 0, 64 },       { 0, 23, 96, 127 },     { 24, 47, 96, 127 },    { 48, 71, 96, 127 },
    { 72, 95, 96, 127 },    { 96, 119, 96, 127 },   { 120, 143, 96, 127 },  { 144, 167, 96, 127 },
    { 0, 23, 80, 111 },     { 24, 47, 80, 111 },    { 48, 71, 80, 111 },    { 72, 95, 80, 111 },
    { 96, 119, 80, 111 },   { 120, 143, 80, 111 },  { 144, 167, 80, 111 },  { 0, 23, 64, 95 },
    { 24, 47, 64, 95 },     { 48, 71, 64, 95 },     { 72, 95, 64, 95 },     { 96, 119, 64, 95 },
    { 120, 143, 64, 95 },   { 144, 167, 64, 95 },   { 168, 191, 0, 71 },    { 168, 191, 184, 207 },
    { 168, 191, 208, 231 }, { 168, 191, 232, 255 }, { 98, 122, 0, 64 },     { 121, 145, 0, 64 },
    { 144, 168, 0, 64 },    { TOUCH_RECT_END, 0, 0, 0 },
};

// clang-format on

static BOOL PokedexAreaList_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    PokedexAreaListWork *work = data;

    switch (*state) {
    case INIT_CREATE:
        GFL_HeapCreateChild(HEAPID_USER, HEAPID_POKEDEX_AREA_LIST, 0x60000);
        PokedexAreaList_CreateWork(proc, param);
        (*state)++;
        break;
    case INIT_SETUP:
        PokedexAreaListView_Init(&work->view, work->param->gameData);
        PokedexAreaList_InitVBlank(work);
        PokedexAreaList_InitHBlank(work);
        PokedexAreaList_InitList(work);
        (*state)++;
        break;
    case INIT_DRAW:
        if (PokedexAreaListView_Draw(&work->view) == TRUE) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static BOOL PokedexAreaList_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    PokedexAreaListWork *work = data;

    if (PokedexAreaList_Main(work)) {
        PokedexAreaListView_Main(&work->view);
        return FALSE;
    }
    return TRUE;
}

static BOOL PokedexAreaList_ProcEnd(GameProc *proc, u32 *state, void *param, void *data) {
    PokedexAreaListWork *work = data;

    PokedexAreaList_ExitList(work);
    PokedexAreaList_ExitVBlank(work);
    PokedexAreaList_ExitHBlank(work);
    PokedexAreaListView_Exit(&work->view);
    PokedexAreaList_FreeWork(proc, work);
    GFL_HeapDelete(HEAPID_POKEDEX_AREA_LIST);
    return TRUE;
}

static void PokedexAreaList_InitVBlank(PokedexAreaListWork *work) {
    work->vblankTask = GFL_VBlankTCBAdd(PokedexAreaList_VBlankTask, work, 0);
}

static void PokedexAreaList_ExitVBlank(PokedexAreaListWork *work) {
    GFL_TCBRemove(work->vblankTask);
}

static void PokedexAreaList_VBlankTask(TCB *tcb, void *data) {
    PokedexAreaListWork *work = data;

    PokedexAreaListView_VBlank(&work->view);
}

static void PokedexAreaList_InitHBlank(PokedexAreaListWork *work) {
    work->hblankTask = GFL_HBlankTCBAdd(PokedexAreaList_HBlankTask, work, 0);
}

static void PokedexAreaList_ExitHBlank(PokedexAreaListWork *work) {
    GFL_TCBRemove(work->hblankTask);
}

static void PokedexAreaList_HBlankTask(TCB *tcb, void *data) {
    PokedexAreaListWork *work = data;

    PokedexAreaListView_HBlank(&work->view);
}

static PokedexAreaListWork *PokedexAreaList_CreateWork(GameProc *proc, PokedexHabitatSummaryParam *param) {
    PokedexAreaListWork *work = GFL_ProcInitSubsystem(proc, sizeof(PokedexAreaListWork), HEAPID_POKEDEX_AREA_LIST);

    MI_CpuFill8(work, 0, sizeof(PokedexAreaListWork));
    work->param = param;
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEDEX_HABITAT, HEAPID_POKEDEX_AREA_LIST);
    work->habitatSave = SaveControl_GetPokedexHabitatSave(GameData_GetSaveControl(param->gameData));
    work->wordSet = GFL_WordSetSystemCreateDefault(HEAPID_POKEDEX_AREA_LIST);
    return work;
}

static void PokedexAreaList_FreeWork(GameProc *proc, PokedexAreaListWork *work) {
    GFL_WordSetSystemFree(work->wordSet);
    GFL_MessageDataFree(work->messageData);
    GFL_ProcReleaseSubsystem(proc);
}

static void PokedexAreaList_InitList(PokedexAreaListWork *work) {
    PokedexHabitatSummaryParam *param = work->param;
    u8 count = param->count;

    PokedexAreaListView_InitList(&work->view, count, param->areas, PokedexHabitatSave_GetZone(work->habitatSave), 0);
}

static void PokedexAreaList_ExitList(PokedexAreaListWork *work) {
    PokedexAreaListView_ExitList(&work->view);
}

// Returns FALSE once the screen has ended
static BOOL PokedexAreaList_Main(PokedexAreaListWork *work) {
    PokedexAreaListStateFunction func = sPokedexAreaListStates[work->state];

    if (sPokedexAreaListStateRunsList[work->state] == TRUE) {
        PokedexAreaList_SetListResult(work, PokedexAreaListView_ListMain(&work->view));
    }
    if (func != NULL) {
        func(work);
    }
    if (work->end) {
        return FALSE;
    }
    return TRUE;
}

static void PokedexAreaList_SetState(PokedexAreaListWork *work, u32 state, u32 param) {
    work->state = state;
    work->stateParam = param;
    work->step = 0;
}

// Fades in while the touch bar and the heading slide into place
static void PokedexAreaList_StateFadeIn(PokedexAreaListWork *work) {
    switch (work->step) {
    case FADE_IN_WAIT_PRINT:
        if (PokedexAreaListView_IsPrinted(&work->view)) {
            work->touchbarOffset = SLIDE_DISTANCE;
            work->headingOffset = -SLIDE_DISTANCE;
            PokedexAreaListView_StartFade(&work->view, 16, 16);
            PokedexAreaListView_Slide(&work->view, work->touchbarOffset, TRUE);
            PokedexAreaListView_Slide(&work->view, work->headingOffset, FALSE);
            work->step++;
        }
        break;
    case FADE_IN_WAIT_FADE:
        if (!PokedexAreaListView_IsFading(&work->view)) {
            GX_SetMasterBrightness(0);
            GXS_SetMasterBrightness(0);
            PokedexAreaListView_StartFade(&work->view, 16, 0);
            work->step++;
        }
        break;
    case FADE_IN_SLIDE:
        if (work->touchbarOffset <= 0) {
            if (!PokedexAreaListView_IsFading(&work->view)) {
                PokedexAreaListView_SetBlinkPaused(&work->view, FALSE);
                PokedexAreaList_SetState(work, STATE_LIST, STATE_PARAM_NORMAL);
            }
        } else {
            PokedexAreaListView_Slide(&work->view, -SLIDE_SPEED, TRUE);
            PokedexAreaListView_Slide(&work->view, SLIDE_SPEED, FALSE);
            work->touchbarOffset -= SLIDE_SPEED;
            work->headingOffset += SLIDE_SPEED;
        }
        break;
    }
}

static void PokedexAreaList_StateFadeOut(PokedexAreaListWork *work) {
    switch (work->step) {
    case FADE_OUT_WAIT_PRINT:
        if (PokedexAreaListView_IsPrinted(&work->view)) {
            PokedexAreaListView_SetBlinkPaused(&work->view, TRUE);
            work->touchbarOffset = 0;
            work->headingOffset = 0;
            PokedexAreaListView_StartFade(&work->view, 0, 16);
            work->step++;
        }
        break;
    case FADE_OUT_SLIDE:
        if (!PokedexAreaListView_IsFading(&work->view)) {
            if (work->touchbarOffset >= SLIDE_DISTANCE) {
                GX_SetMasterBrightness(-16);
                GXS_SetMasterBrightness(-16);
                PokedexAreaList_SetState(work, STATE_END, STATE_PARAM_NORMAL);
            } else {
                PokedexAreaListView_Slide(&work->view, SLIDE_SPEED, TRUE);
                PokedexAreaListView_Slide(&work->view, -SLIDE_SPEED, FALSE);
                work->touchbarOffset += SLIDE_SPEED;
                work->headingOffset -= SLIDE_SPEED;
            }
        }
        break;
    }
}

static void PokedexAreaList_StateInit(PokedexAreaListWork *work) {
    PokedexAreaListView_FillWindow(POKEDEX_AREA_LIST_WINDOW_MAIN, 0, &work->view);
    PokedexAreaListView_FillWindow(POKEDEX_AREA_LIST_WINDOW_SUB, 0, &work->view);
    GFL_NetSetIconScreen(TRUE, HEAPID_POKEDEX_AREA_LIST);
    PokedexAreaList_LoadNationalObtained(work);
    PokedexAreaList_PrintHeading(work);
    PokedexAreaList_InitModes(work);
    PokedexAreaList_UpdateShortcut(work);
    PokedexAreaList_SetState(work, STATE_FADE_IN, STATE_PARAM_NORMAL);
    work->end = FALSE;
}

// Saves the zone of the area under the cursor, for the cursor to start on and for the screen of its habitats
static void PokedexAreaList_StateEnd(PokedexAreaListWork *work) {
    int scroll = PokedexAreaListView_GetListScroll(&work->view);
    s16 cursor = PokedexAreaListView_GetListCursor(&work->view);
    PokedexHabitatSummary *area = PokedexAreaListView_GetArea(&work->view, scroll + cursor);

    PokedexHabitatSave_SetZone(work->habitatSave, area->zone);
    work->end = TRUE;
}

// Acts on what the list did: an item chosen, or one of FrameList_Main's other results
static void PokedexAreaList_StateList(PokedexAreaListWork *work) {
    switch (work->listResult) {
    case FRAMELIST_NONE:
        PokedexAreaList_Input(work);
        break;
    case FRAMELIST_PAGE_UP:
        PokedexAreaList_StartButton(work, POKEDEX_AREA_LIST_OBJ_PAGE_UP, POKEDEX_AREA_LIST_ANIM_PAGE_UP_PRESSED,
                                    STATE_LIST, STATE_PARAM_NO_WAIT, STATE_PARAM_NORMAL);
        break;
    case FRAMELIST_PAGE_DOWN:
        PokedexAreaList_StartButton(work, POKEDEX_AREA_LIST_OBJ_PAGE_DOWN, POKEDEX_AREA_LIST_ANIM_PAGE_DOWN_PRESSED,
                                    STATE_LIST, STATE_PARAM_NO_WAIT, STATE_PARAM_NORMAL);
        break;
    case FRAMELIST_CURSOR_TOP:
        PokedexAreaListView_SetActorAnim(&work->view, POKEDEX_AREA_LIST_OBJ_PAGE_UP, 18);
        break;
    case FRAMELIST_CURSOR_BOTTOM:
        PokedexAreaListView_SetActorAnim(&work->view, POKEDEX_AREA_LIST_OBJ_PAGE_DOWN, 19);
        break;
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        PokedexAreaListView_HideUndrawnMarks(&work->view);
        PokedexAreaList_SetState(work, STATE_JUMP, STATE_PARAM_NORMAL);
        break;
    default:
        PokedexAreaListView_GetListSelected(&work->view);
        PokedexAreaList_SetResult(work, POKEDEX_AREA_LIST_RESULT_AREA);
        PokedexAreaList_SetState(work, STATE_DECIDE, STATE_PARAM_NORMAL);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        break;
    case FRAMELIST_CURSOR_SHOWN:
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
    case FRAMELIST_BAR:
    case FRAMELIST_DRAG:
        break;
    }
}

// Plays the animation of the button that was pressed, then goes on to the state it leads to
static void PokedexAreaList_StateButton(PokedexAreaListWork *work) {
    switch (work->step) {
    case BUTTON_START:
        PokedexAreaListView_SetActorAnim(&work->view, work->buttonActor, work->buttonAnim);
        work->step++;
    case BUTTON_WAIT:
        if (!CellActor_IsAnimActive(PokedexAreaListView_GetActor(&work->view, work->buttonActor)) ||
            work->stateParam == STATE_PARAM_NO_WAIT) {
            PokedexAreaList_SetState(work, work->nextState, work->nextStateParam);
        }
        break;
    }
}

// The touches and keys that the list leaves
static BOOL PokedexAreaList_Input(PokedexAreaListWork *work) {
    u32 keys = GCTX_HIDGetPressedKeys();
    s32 touch = GFL_HIDGetTouchPressedRect(sPokedexAreaListTouchRects);
    int scroll;
    int row;

    switch (touch) {
    case TOUCH_DECIDE:
        PokedexAreaListView_GetListSelected(&work->view);
        PokedexAreaList_SetResult(work, POKEDEX_AREA_LIST_RESULT_AREA);
        PokedexAreaList_SetState(work, STATE_DECIDE, STATE_PARAM_NORMAL);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        break;
    case TOUCH_MARK_RIGHT:
    case TOUCH_MARK_RIGHT + 1:
    case TOUCH_MARK_RIGHT + 2:
    case TOUCH_MARK_RIGHT + 3:
    case TOUCH_MARK_RIGHT + 4:
    case TOUCH_MARK_RIGHT + 5:
    case TOUCH_MARK_RIGHT + 6:
        scroll = PokedexAreaListView_GetListScroll(&work->view);
        row = touch - TOUCH_MARK_RIGHT;
        if (PokedexAreaList_GetMarkKind(PokedexAreaListView_GetArea(&work->view, scroll + row), 2) != KIND_NONE) {
            PokedexAreaList_SetResult(work, POKEDEX_AREA_LIST_RESULT_AREA);
            PokedexAreaListView_SetListCursor(&work->view, row);
            PokedexAreaList_SetState(work, STATE_DECIDE, STATE_PARAM_NORMAL);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
        break;
    case TOUCH_MARK_MIDDLE:
    case TOUCH_MARK_MIDDLE + 1:
    case TOUCH_MARK_MIDDLE + 2:
    case TOUCH_MARK_MIDDLE + 3:
    case TOUCH_MARK_MIDDLE + 4:
    case TOUCH_MARK_MIDDLE + 5:
    case TOUCH_MARK_MIDDLE + 6:
        scroll = PokedexAreaListView_GetListScroll(&work->view);
        row = touch - TOUCH_MARK_MIDDLE;
        if (PokedexAreaList_GetMarkKind(PokedexAreaListView_GetArea(&work->view, scroll + row), 1) != KIND_NONE) {
            PokedexAreaList_SetResult(work, POKEDEX_AREA_LIST_RESULT_AREA);
            PokedexAreaListView_SetListCursor(&work->view, row);
            PokedexAreaList_SetState(work, STATE_DECIDE, STATE_PARAM_NORMAL);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
        break;
    case TOUCH_MARK_LEFT:
    case TOUCH_MARK_LEFT + 1:
    case TOUCH_MARK_LEFT + 2:
    case TOUCH_MARK_LEFT + 3:
    case TOUCH_MARK_LEFT + 4:
    case TOUCH_MARK_LEFT + 5:
    case TOUCH_MARK_LEFT + 6:
        scroll = PokedexAreaListView_GetListScroll(&work->view);
        row = touch - TOUCH_MARK_LEFT;
        if (PokedexAreaList_GetMarkKind(PokedexAreaListView_GetArea(&work->view, scroll + row), 0) != KIND_NONE) {
            PokedexAreaList_SetResult(work, POKEDEX_AREA_LIST_RESULT_AREA);
            PokedexAreaListView_SetListCursor(&work->view, row);
            PokedexAreaList_SetState(work, STATE_DECIDE, STATE_PARAM_NORMAL);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
        break;
    case TOUCH_MODE:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        PokedexAreaList_SetResult(work, POKEDEX_AREA_LIST_RESULT_REGIONAL);
        PokedexAreaListView_SetActorAnim(&work->view, POKEDEX_AREA_LIST_OBJ_MODE_HABITAT, 13);
        if (work->nationalObtained == TRUE) {
            PokedexAreaListView_SetActorAnim(&work->view, POKEDEX_AREA_LIST_OBJ_MODE_UPPER, 14);
        } else {
            PokedexAreaListView_SetActorAnim(&work->view, POKEDEX_AREA_LIST_OBJ_MODE_LOWER, 14);
        }
        PokedexAreaList_StartButton(work, POKEDEX_AREA_LIST_OBJ_MODE, 5, STATE_FADE_OUT, STATE_PARAM_NORMAL,
                                    STATE_PARAM_NORMAL);
        break;
    case TOUCH_EXIT:
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        PokedexAreaList_SetResult(work, POKEDEX_AREA_LIST_RESULT_EXIT);
        PokedexAreaList_StartButton(work, POKEDEX_AREA_LIST_OBJ_EXIT, 8, STATE_FADE_OUT, STATE_PARAM_NORMAL,
                                    STATE_PARAM_NORMAL);
        break;
    case TOUCH_SHORTCUT:
        GFL_SoundSEPlay(SEQ_SE_SYS_07);
        PokedexAreaList_ToggleShortcut(work);
        break;
    case TOUCH_RETURN:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        PokedexAreaList_SetResult(work, POKEDEX_AREA_LIST_RESULT_RETURN);
        PokedexAreaList_StartButton(work, POKEDEX_AREA_LIST_OBJ_RETURN, 9, STATE_FADE_OUT, STATE_PARAM_NORMAL,
                                    STATE_PARAM_NORMAL);
        break;
    case TOUCH_MODE_UPPER:
        if (work->nationalObtained == TRUE) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexAreaList_SetResult(work, POKEDEX_AREA_LIST_RESULT_REGIONAL);
            PokedexAreaListView_SetActorAnim(&work->view, POKEDEX_AREA_LIST_OBJ_MODE_HABITAT, 13);
            PokedexAreaList_StartButton(work, POKEDEX_AREA_LIST_OBJ_MODE_UPPER, 42, STATE_FADE_OUT, STATE_PARAM_NORMAL,
                                        STATE_PARAM_NORMAL);
        }
        break;
    case TOUCH_MODE_LOWER:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (work->nationalObtained == TRUE) {
            PokedexAreaList_SetResult(work, POKEDEX_AREA_LIST_RESULT_NATIONAL);
        } else {
            PokedexAreaList_SetResult(work, POKEDEX_AREA_LIST_RESULT_REGIONAL);
        }
        PokedexAreaListView_SetActorAnim(&work->view, POKEDEX_AREA_LIST_OBJ_MODE_HABITAT, 13);
        PokedexAreaList_StartButton(work, POKEDEX_AREA_LIST_OBJ_MODE_LOWER, 42, STATE_FADE_OUT, STATE_PARAM_NORMAL,
                                    STATE_PARAM_NORMAL);
        break;
    case TOUCH_MODE_HABITAT:
        break;
    case TOUCH_NONE:
        if (keys & PAD_BUTTON_X) {
            GFL_SoundSEPlay(SEQ_SE_CLOSE1);
            PokedexAreaList_SetResult(work, POKEDEX_AREA_LIST_RESULT_EXIT);
            PokedexAreaList_StartButton(work, POKEDEX_AREA_LIST_OBJ_EXIT, 8, STATE_FADE_OUT, STATE_PARAM_NORMAL,
                                        STATE_PARAM_NORMAL);
        } else if (keys & PAD_BUTTON_B) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            PokedexAreaList_SetResult(work, POKEDEX_AREA_LIST_RESULT_RETURN);
            PokedexAreaList_StartButton(work, POKEDEX_AREA_LIST_OBJ_RETURN, 9, STATE_FADE_OUT, STATE_PARAM_NORMAL,
                                        STATE_PARAM_NORMAL);
        } else if (keys & PAD_BUTTON_Y) {
            GFL_SoundSEPlay(SEQ_SE_SYS_07);
            PokedexAreaList_ToggleShortcut(work);
        } else if (keys & PAD_BUTTON_SELECT) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokedexAreaList_SetResult(work, POKEDEX_AREA_LIST_RESULT_REGIONAL);
            if (work->nationalObtained == TRUE) {
                PokedexAreaListView_SetActorAnim(&work->view, POKEDEX_AREA_LIST_OBJ_MODE_UPPER, 14);
            } else {
                PokedexAreaListView_SetActorAnim(&work->view, POKEDEX_AREA_LIST_OBJ_MODE_LOWER, 14);
            }
            PokedexAreaListView_SetActorAnim(&work->view, POKEDEX_AREA_LIST_OBJ_MODE_HABITAT, 13);
            PokedexAreaList_StartButton(work, POKEDEX_AREA_LIST_OBJ_MODE, 5, STATE_FADE_OUT, STATE_PARAM_NORMAL,
                                        STATE_PARAM_NORMAL);
        }
        break;
    }
    return FALSE;
}

// After the list jumped to its top or bottom
static void PokedexAreaList_StateJump(PokedexAreaListWork *work) {
    PokedexAreaList_SetState(work, STATE_LIST, STATE_PARAM_NORMAL);
}

// Blinks the chosen area's row twice, in another color if every habitat of the area is complete, then fades out
static void PokedexAreaList_StateDecide(PokedexAreaListWork *work) {
    BOOL complete = TRUE;
    int i;
    int scroll = PokedexAreaListView_GetListScroll(&work->view);
    s16 cursor = PokedexAreaListView_GetListCursor(&work->view);
    PokedexHabitatSummary *area = PokedexAreaListView_GetArea(&work->view, scroll + cursor);

    for (i = 0; i < POKEDEX_AREA_LIST_KINDS; i++) {
        if (area->conditions[i] == 1 && area->conditionsMet[i] == 1 &&
            area->states[i] != POKEDEX_HABITAT_STATE_CAUGHT) {
            complete = FALSE;
        }
    }
    switch (work->step) {
    case DECIDE_START: {
        CellActor *frame = PokedexAreaListView_GetActor(&work->view, POKEDEX_AREA_LIST_OBJ_MARK_FRAME);

        CellActor_SetSequence(frame, CellActor_GetSequence(frame) + 1);
        CellActor_SetAutoAnim(frame, TRUE);
        PokedexAreaListView_SetActorAnim(&work->view, POKEDEX_AREA_LIST_OBJ_DECIDE, 40);
    }
    case DECIDE_FLASH_2:
        if (work->blinkTimer == 0) {
            if (complete == TRUE) {
                PokedexAreaListView_SetCursorPalette(&work->view, 6);
            } else {
                PokedexAreaListView_SetCursorPalette(&work->view, 5);
            }
            work->blinkTimer = BLINK_FRAMES;
            work->step++;
        } else {
            work->blinkTimer--;
        }
        break;
    case DECIDE_RESTORE_1:
    case DECIDE_RESTORE_2:
        if (work->blinkTimer == 0) {
            PokedexAreaListView_SetCursorPalette(&work->view, 7);
            work->blinkTimer = BLINK_FRAMES;
            work->step++;
        } else {
            work->blinkTimer--;
        }
        break;
    case DECIDE_FADE:
        if (work->blinkTimer == 0) {
            PokedexAreaList_SetState(work, STATE_FADE_OUT, STATE_PARAM_NORMAL);
        } else {
            work->blinkTimer--;
        }
        break;
    }
}

static void PokedexAreaList_SetListResult(PokedexAreaListWork *work, s32 result) {
    work->listResult = result;
}

static void PokedexAreaList_PrintHeading(PokedexAreaListWork *work) {
    StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, PokedexHabitat_Text_HabitatList);

    PokedexAreaListView_Print(POKEDEX_AREA_LIST_WINDOW_SUB, stringBuffer, &work->view, 8, 4, 256, 16,
                              PRINT_COLOR(14, 15, 0));
    GFL_StringBufFree(stringBuffer);
}

// Prints the names of the buttons at the left: the habitats' at the bottom, and above it the Pokédex's lists
static void PokedexAreaList_PrintModes(PokedexAreaListWork *work) {
    StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, PokedexHabitat_Text_Habitat);

    PokedexAreaListView_Print(POKEDEX_AREA_LIST_WINDOW_MAIN, stringBuffer, &work->view, 2, 149, 40, 16,
                              PRINT_COLOR(15, 2, 1));
    GFL_StringBufFree(stringBuffer);
    if (work->nationalObtained == TRUE) {
        stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, PokedexHabitat_Text_Unova);
        PokedexAreaListView_Print(POKEDEX_AREA_LIST_WINDOW_MAIN, stringBuffer, &work->view, 2, 103, 40, 16,
                                  PRINT_COLOR(15, 2, 1));
        GFL_StringBufFree(stringBuffer);
        stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, PokedexHabitat_Text_National);
        PokedexAreaListView_Print(POKEDEX_AREA_LIST_WINDOW_MAIN, stringBuffer, &work->view, 2, 126, 40, 16,
                                  PRINT_COLOR(15, 2, 1));
        GFL_StringBufFree(stringBuffer);
    } else {
        stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, PokedexHabitat_Text_Unova);
        PokedexAreaListView_Print(POKEDEX_AREA_LIST_WINDOW_MAIN, stringBuffer, &work->view, 2, 126, 40, 16,
                                  PRINT_COLOR(15, 2, 1));
        GFL_StringBufFree(stringBuffer);
        CellActor_SetVisible(PokedexAreaListView_GetActor(&work->view, POKEDEX_AREA_LIST_OBJ_MODE_UPPER), FALSE);
    }
}

static void PokedexAreaList_LoadNationalObtained(PokedexAreaListWork *work) {
    work->nationalObtained = PokemonDex_IsNationalObtained(GameData_GetPokedex(work->param->gameData));
}

static void PokedexAreaList_InitModes(PokedexAreaListWork *work) {
    PokedexAreaList_PrintModes(work);
}

// A kind of habitat: an index of an area's conditions. An enum, which keeps the loop's test before its first pass
typedef enum {
    KIND_FIRST,
    KIND_LAST = POKEDEX_AREA_LIST_KINDS - 1,
} PokedexAreaListKind;

// The kind of habitat of the mark at a place of an area's row, 0 the leftmost: the marks of the kinds that the
// area has are put from the right. KIND_NONE if the place has no mark
static u32 PokedexAreaList_GetMarkKind(PokedexHabitatSummary *area, u32 place) {
    u8 next = POKEDEX_AREA_LIST_KINDS - 1;
    PokedexAreaListKind i;
    u32 kinds[POKEDEX_AREA_LIST_KINDS] = { KIND_NONE, KIND_NONE, KIND_NONE };

    for (i = next; i >= KIND_FIRST; i--) {
        if (area->conditions[i] == 1 && area->conditionsMet[i] == 1) {
            kinds[next] = i;
            next--;
        }
    }
    return kinds[place];
}

static void PokedexAreaList_StartButton(PokedexAreaListWork *work, u8 actor, u8 anim, u32 nextState, u32 param,
                                        u32 nextParam) {
    work->buttonActor = actor;
    work->buttonAnim = anim;
    work->nextState = nextState;
    work->nextStateParam = nextParam;
    PokedexAreaList_SetState(work, STATE_BUTTON, param);
}

static void PokedexAreaList_SetResult(PokedexAreaListWork *work, u32 result) {
    work->param->result = result;
}

static void PokedexAreaList_ToggleShortcut(PokedexAreaListWork *work) {
    GameData *gameData = work->param->gameData;

    if (GameData_IsShortcutRegistered(gameData, SHORTCUT_POKEDEX_LIST) == TRUE) {
        GameData_SetKeyItemRegistration(gameData, SHORTCUT_POKEDEX_LIST, FALSE);
        PokedexAreaListView_SetActorAnim(&work->view, POKEDEX_AREA_LIST_OBJ_SHORTCUT, 6);
    } else {
        GameData_SetKeyItemRegistration(gameData, SHORTCUT_POKEDEX_LIST, TRUE);
        PokedexAreaListView_SetActorAnim(&work->view, POKEDEX_AREA_LIST_OBJ_SHORTCUT, 7);
    }
}

static void PokedexAreaList_UpdateShortcut(PokedexAreaListWork *work) {
    if (GameData_IsShortcutRegistered(work->param->gameData, SHORTCUT_POKEDEX_LIST) == TRUE) {
        PokedexAreaListView_SetActorAnim(&work->view, POKEDEX_AREA_LIST_OBJ_SHORTCUT, 7);
    } else {
        PokedexAreaListView_SetActorAnim(&work->view, POKEDEX_AREA_LIST_OBJ_SHORTCUT, 6);
    }
}
