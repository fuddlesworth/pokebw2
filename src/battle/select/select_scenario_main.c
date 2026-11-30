// The ROM names this file b_scenario_main.c.
#include "types.h"
#include "app/ui/ui_print_message.h"
#include "battle/select/select_scenario_graphic.h"
#include "battle/select/select_scenario_main.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_pokemon_party.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/pokewood_lines.h"

// The scenario screen's entry, task and pages (b_scenario_main.c, named by the ROM's embedded string): a page runs
// its three functions of sBattleScenarioPageFuncs in turn, the last taking the next page's first, until a page asks for
// no next one, and the screen fades out. Where this file ends and b_scenario_graphic.c starts is a guess: the
// functions from BattleScenarioMain_CountScriptLines to BattleScenarioMain_LoadBG refer to no data of either.

// The files of ARCID_BTLV
#define FILE_LABEL_PALETTE 15
#define FILE_POSITIONS 41

// The BGs of the lower screen
#define BG_FRAME 4
#define BG_BUTTONS 5
#define BG_FLASH 6
#define BG_PAGES 7

#define TEXT_X_CENTER 0x70
#define TEXT_COLOR 0x440
#define TEXT_COLOR_LABEL 0x3c40
#define TEXT_COLOR_MALE 0x18a0
#define TEXT_COLOR_FEMALE 0x1060

// The lines of a script page, and the most a script has
#define SCRIPT_PAGE_LINES 2
#define SCRIPT_LINE_MAX 20
// The text that ends what the scenes ask for, in a film's script
#define SCRIPT_MESSAGE_END 41

// The states of the scenario screen
enum {
    STEP_INIT = 0,
    STEP_WAIT_WIPE = 10,
    STEP_PAGES = 100,
    STEP_FADE_OUT = 200,
    STEP_END = 10000,
};

// The states of a page
enum {
    PAGE_STEP_INIT = 0,
    PAGE_STEP_INPUT = 100,
    PAGE_STEP_BACK = 200,
    PAGE_STEP_PREVIOUS = 210,
    PAGE_STEP_NEXT = 220,
    PAGE_STEP_FLASH = 300,
    PAGE_STEP_FLASH_CAST = 310,
    PAGE_STEP_IDLE = 400,
};

// The page functions, three a page
// 1 and 2 are PAGE_SEQUENCE_SUMMARY + 1 and 2; 4 and 5 are PAGE_SEQUENCE_SCRIPT + 1 and 2
enum {
    PAGE_SEQUENCE_SUMMARY = 0,
    PAGE_SEQUENCE_SCRIPT = 3,
    PAGE_SEQUENCE_CAST = 6,
    PAGE_SEQUENCE_COUNT = 9,
    PAGE_SEQUENCE_END = -1,
};

enum {
    PAGE_SUMMARY,
    PAGE_SCRIPT,
    PAGE_CAST,
};

// What the player does on a page
enum {
    INPUT_NONE,
    INPUT_LEFT,
    INPUT_RIGHT,
    INPUT_DECIDE,
    INPUT_BACK,
    // The page's touch rectangles, in order
    INPUT_TOUCH,
};

// The choices of each page, which the touch screen's buttons and the cursor share: the other pages, the previous and
// next ones, and back
enum {
    SUMMARY_CURSOR_SCRIPT,
    SUMMARY_CURSOR_CAST,
    SUMMARY_CURSOR_BACK,
};

enum {
    SCRIPT_CURSOR_CAST,
    SCRIPT_CURSOR_PREVIOUS,
    SCRIPT_CURSOR_NEXT,
    SCRIPT_CURSOR_BACK,
};

enum {
    CAST_CURSOR_SCRIPT,
    CAST_CURSOR_PREVIOUS,
    CAST_CURSOR_NEXT,
    CAST_CURSOR_BACK,
};

// What ends a table of labels, in the label that comes first
#define BATTLE_SCENARIO_LABEL_END 0xffff

// A label of a page: the index of its text in sBattleScenarioLabelMessages, its window, whether it is in the text's
// color, and the message file
typedef struct {
    u16 label;
    u16 window;
    u16 dark;
    u16 messageData;
} BattleScenarioLabel;

typedef void (*BattleScenarioPageFunction)(BattleScenarioWork *work);

static void BattleScenarioMain_Task(TCB *tcb, void *data);
static BOOL BattleScenarioMain_Finish(TCB *tcb, BattleScenarioWork *work);
static void BattleScenarioMain_Step(BattleScenarioWork *work);
static void BattleScenarioMain_Init(BattleScenarioWork *work);
static void BattleScenarioMain_StartWipe(BattleScenarioWork *work);
static BOOL BattleScenarioMain_IsWiping(void);
static void BattleScenarioMain_StartFadeOut(BattleScenarioWork *work);
static BOOL BattleScenarioMain_IsFading(BattleScenarioWork *work);
static void BattleScenarioMain_InitBG(BattleScenarioWork *work);
static void BattleScenarioMain_FreeBG(BattleScenarioWork *work);
static void BattleScenarioMain_InitPalettes(BattleScenarioWork *work);
static void BattleScenarioMain_ApplyPage(BattleScenarioWork *work);
static void BattleScenarioMain_SummaryInit(BattleScenarioWork *work);
static void BattleScenarioMain_SummaryUpdate(BattleScenarioWork *work);
static void BattleScenarioMain_SummaryExit(BattleScenarioWork *work);
static void BattleScenarioMain_SummaryInput(BattleScenarioWork *work);
static void BattleScenarioMain_PrintSummary(BattleScenarioWork *work, BOOL update);
static void BattleScenarioMain_ScriptInit(BattleScenarioWork *work);
static void BattleScenarioMain_ScriptUpdate(BattleScenarioWork *work);
static void BattleScenarioMain_ScriptExit(BattleScenarioWork *work);
static void BattleScenarioMain_ScriptInput(BattleScenarioWork *work);
static void BattleScenarioMain_PrintScript(BattleScenarioWork *work, BOOL update);
static void BattleScenarioMain_CastInit(BattleScenarioWork *work);
static void BattleScenarioMain_CastUpdate(BattleScenarioWork *work);
static void BattleScenarioMain_CastExit(BattleScenarioWork *work);
static void BattleScenarioMain_CastInput(BattleScenarioWork *work);
static void BattleScenarioMain_PrintCast(BattleScenarioWork *work, BOOL update);
static void BattleScenarioMain_UpdateCastActors(BattleScenarioWork *work, BOOL update);
static void BattleScenarioMain_HideCastActors(BattleScenarioWork *work);
static BOOL BattleScenarioMain_UpdatePage(BattleScenarioWork *work);
static void BattleScenarioMain_NextPage(BattleScenarioWork *work);
static void BattleScenarioMain_ReadCast(BattleScenarioWork *work);
static void BattleScenarioMain_PrintLabels(BattleScenarioWork *work, int page);
static void BattleScenarioMain_CountScriptLines(BattleScenarioWork *work);
static void BattleScenarioMain_UpdateArrows(BattleScenarioWork *work, int page, BOOL apply);
static void BattleScenarioMain_UpdateArrowAnims(BattleScenarioWork *work);
static void BattleScenarioMain_UpdateCursor(BattleScenarioWork *work, int page, int cursor);
static void BattleScenarioMain_InitScriptPage(BattleScenarioWork *work);
static BOOL BattleScenarioMain_IsCloseRequested(BattleScenarioWork *work);
static void BattleScenarioMain_AfterPage(BattleScenarioWork *work);
static void BattleScenarioMain_LoadBG(BattleScenarioWork *work);

// The summary's texts from the film's number: its title, its plot and its mission
static const s16 sBattleScenarioSummaryMessages[3] = {
    PokewoodLines_Text_BrycenMan,
    PokewoodLines_Text_HeroBattlesMaskedMan,
    PokewoodLines_Text_KnockOutOpponentEvery,
};

// The palette files of the films' series
static const s16 sBattleScenarioSeriesPalettes[4] = { 16, 17, 18, 19 };

static const s16 sBattleScenarioLabelMessages[9] = {
    PokewoodLines_Text_Title,
    PokewoodLines_Text_Plot,
    PokewoodLines_Text_Mission,
    PokewoodLines_Text_Script,
    PokewoodLines_Text_Costars,
    PokewoodLines_Text_Cast,
    PokewoodLines_Text_HeldItems,
    PokewoodLines_Text_Ability,
    // The film's title, in its script
    0,
};

// 7 to 9 are CAST_MESSAGE_MOVES + 1 to 3
enum {
    CAST_MESSAGE_SPECIES,
    CAST_MESSAGE_MALE,
    CAST_MESSAGE_FEMALE,
    CAST_MESSAGE_LEVEL,
    CAST_MESSAGE_ITEM,
    CAST_MESSAGE_ABILITY,
    CAST_MESSAGE_MOVES,
    CAST_MESSAGE_SLASH = 10,
};

// The cast page's texts, and the slash of the script page's page number
static const s16 sBattleScenarioCastMessages[11] = {
    PokewoodLines_Text_Empty_3,  PokewoodLines_Text_Empty_4,  PokewoodLines_Text_Empty_5,  PokewoodLines_Text_Lv,
    PokewoodLines_Text_Empty_6,  PokewoodLines_Text_Empty_7,  PokewoodLines_Text_Empty_8,  PokewoodLines_Text_Empty_9,
    PokewoodLines_Text_Empty_10, PokewoodLines_Text_Empty_11, PokewoodLines_Text_Empty_12,
};

static const BattleScenarioLabel sBattleScenarioScriptLabels[3] = {
    { 4, 5, FALSE, 0 },
    { 8, 0, FALSE, 1 },
    { BATTLE_SCENARIO_LABEL_END, 0, 0, 0 },
};

static const BattleScenarioLabel sBattleScenarioCastLabels[5] = {
    { 5, 0, FALSE, 0 },
    { 6, 3, TRUE, 0 },
    { 7, 9, TRUE, 0 },
    { 3, 11, FALSE, 0 },
    { BATTLE_SCENARIO_LABEL_END, 0, 0, 0 },
};

// The series of each film, which gives the screen its colors
static const u8 sBattleScenarioSeries[BATTLE_SCENARIO_SCENARIO_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 0,
};

enum {
    SCRIPT_MESSAGE_SCENES,
    SCRIPT_MESSAGE_ORDERS,
};

// In a film's script, the first of the headings of its scenes and of what the scenes ask for. As with
// sBattleScenarioScriptWindowIndices, the code has only the values
static const s16 sBattleScenarioScriptMessages[2] = { 1, 21 };

enum {
    SCRIPT_WINDOW_SLASH,
    SCRIPT_WINDOW_ORDERS,
};

// The script page's window of the slash of the page number, and the first of those of what the scenes ask for. The
// ROM has the table, and the code only its values: which of the page's constants were read from it is a guess
static const s16 sBattleScenarioScriptWindowIndices[2] = { 8, 3 };

static const BattleScenarioLabel sBattleScenarioSummaryLabels[6] = {
    { 0, 0, TRUE, 0 },  { 1, 1, TRUE, 0 },  { 2, 2, TRUE, 0 },
    { 3, 6, FALSE, 0 }, { 4, 7, FALSE, 0 }, { BATTLE_SCENARIO_LABEL_END, 0, 0, 0 },
};

static const BattleScenarioLabel *sBattleScenarioLabelTables[3] = { sBattleScenarioSummaryLabels,
                                                                    sBattleScenarioScriptLabels,
                                                                    sBattleScenarioCastLabels };

static BattleScenarioPageFunction sBattleScenarioPageFuncs[PAGE_SEQUENCE_COUNT] = {
    BattleScenarioMain_SummaryInit, BattleScenarioMain_SummaryUpdate, BattleScenarioMain_SummaryExit,
    BattleScenarioMain_ScriptInit,  BattleScenarioMain_ScriptUpdate,  BattleScenarioMain_ScriptExit,
    BattleScenarioMain_CastInit,    BattleScenarioMain_CastUpdate,    BattleScenarioMain_CastExit,
};

// The script's pages, of two scenes each
static inline int BattleScenarioMain_GetScriptPageCount(BattleScenarioWork *work) {
    int pages = work->scriptLines / SCRIPT_PAGE_LINES;

    pages += work->scriptLines % SCRIPT_PAGE_LINES;
    return pages;
}

void BattleScenarioMain_Start(BattleScenarioParam *param) {
    int i;
    BattleScenarioWork *work =
        GFL_HeapAllocate(param->heapId, sizeof(BattleScenarioWork), TRUE, "b_scenario_main.c", 356);

    GFL_TCBManagerAddTask(BattleViewEffect_GetTCBManager(), BattleScenarioMain_Task, work, 100);
    work->param = param;
    work->paletteFade = BattleViewEffect_GetPaletteFade();
    work->step = STEP_INIT;
    work->pageSequence = PAGE_SEQUENCE_SUMMARY;
    work->nextPageSequence = -2;
    work->flags = 0;
    work->pageStep = PAGE_STEP_INIT;
    work->page = PAGE_SUMMARY;
    work->flashFlags = 0;
    work->flashStep = 0;
    work->flashButton = 0;
    work->shownWindows = 0;
    work->scenario = param->scenario;
    work->summaryCursor = 0;
    work->scriptCursor = 0;
    work->castIndex = 0;
    work->castCount = PokemonParty_GetPkmCount(work->param->party);
    work->castCursor = 0;
    for (i = 0; i < 2; i++) {
        work->flashFrame[i] = 0;
    }
    for (i = 0; i < BATTLE_SCENARIO_WINDOW_MAX; i++) {
        work->windows[i].window = NULL;
    }
    for (i = 0; i < BATTLE_SCENARIO_RESOURCE_COUNT; i++) {
        work->palettes[i] = -1;
    }
    for (i = 0; i < BATTLE_SCENARIO_RESOURCE_COUNT; i++) {
        work->cells[i] = -1;
    }
    for (i = 0; i < BATTLE_SCENARIO_CHARS_COUNT; i++) {
        work->chars[i] = -1;
    }
    work->positions = NULL;
    BattleScenarioMain_Step(work);
}

static void BattleScenarioMain_Task(TCB *tcb, void *data) {
    BattleScenarioWork *work = data;

    if (work->param->abort == 1) {
        work->step = STEP_END;
    }
    BattleScenarioMain_Step(work);
    if (work->step == STEP_END) {
        if (BattleScenarioMain_Finish(tcb, work) == TRUE) {
            return;
        }
    }
    GFL_TCBExManagerUpdate(work->tcbManager);
    BattleScenarioGraphic_UpdatePrint(work);
    BattleScenarioMain_ApplyPage(work);
}

static BOOL BattleScenarioMain_Finish(TCB *tcb, BattleScenarioWork *work) {
    int i;

    if (!PrintQueue_IsEmpty(work->printQueue)) {
        if (work->param->abort == 1) {
            PrintQueue_Clear(work->printQueue);
        } else {
            return FALSE;
        }
    }
    if (!GFL_WipeIsFinished()) {
        if (work->param->abort == 1) {
            GFL_WipeForceEnd();
        } else {
            return FALSE;
        }
    }
    BattleScenarioGraphic_FreeActors(work);
    BattleScenarioMain_FreeBG(work);
    GFL_TCBExManagerFree(work->tcbManager);
    for (i = 0; i < 2; i++) {
        if (work->messageData[i] != NULL) {
            GFL_MessageDataFree(work->messageData[i]);
            work->messageData[i] = NULL;
        }
    }
    GFL_HeapFree(work->positions);
    GFL_WordSetSystemFree(work->wordSet);
    BattleScenarioGraphic_FreeWindows(work);
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->smallFont);
    work->param->done = TRUE;
    GCTX_HIDSetUsingTouch(!(work->flags & BATTLE_SCENARIO_FLAG_KEY_CLOSE));
    GFL_TCBRemove(tcb);
    GFL_HeapFree(work);
    return TRUE;
}

static void BattleScenarioMain_Step(BattleScenarioWork *work) {
    switch (work->step) {
    case STEP_INIT:
        BattleScenarioMain_Init(work);
        work->step = STEP_WAIT_WIPE;
        break;
    case STEP_WAIT_WIPE:
        if (!BattleScenarioMain_IsWiping()) {
            work->step = STEP_PAGES;
        }
        break;
    case STEP_PAGES:
        if (!BattleScenarioMain_UpdatePage(work)) {
            work->step = STEP_FADE_OUT;
            BattleScenarioMain_StartFadeOut(work);
        }
        break;
    case STEP_FADE_OUT:
        if (!BattleScenarioMain_IsFading(work)) {
            work->step = STEP_END;
        }
        break;
    case STEP_END:
        break;
    }
}

static void BattleScenarioMain_Init(BattleScenarioWork *work) {
    G2S_BlendNone();
    GXS_SetMasterBrightness(-16);
    work->tcbManager = GFL_TCBExManagerCreate(work->param->heapId, work->param->heapId, 1, 4);
    work->smallFont = GFL_FontCreate(ARCID_FONT, 3, 0, FALSE, work->param->heapId);
    work->printQueue = PrintQueue_Create(0x800, work->param->heapId);
    work->wordSet = GFL_WordSetSystemCreateDefault(work->param->heapId);
    work->positions = GFL_ArcSystemReadHeapNew(ARCID_PKWD, FILE_POSITIONS, work->param->heapId);
    work->messageData[0] =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEWOOD_LINES, work->param->heapId);
    // The films' scripts are the 41 message files from 314
    work->messageData[1] = GFL_MessageSystemLoadData(
        FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_B_SCENARIO_MOVIE_00 + work->scenario, work->param->heapId);
    BattleScenarioMain_InitBG(work);
    BattleScenarioMain_LoadBG(work);
    BattleScenarioMain_CountScriptLines(work);
    BattleScenarioMain_InitScriptPage(work);
    BattleScenarioGraphic_CreateWindows(work, PAGE_SUMMARY);
    BattleScenarioMain_ReadCast(work);
    BattleScenarioMain_PrintSummary(work, FALSE);
    BattleScenarioGraphic_InitActors(work);
    BattleScenarioMain_StartWipe(work);
    BattleScenarioMain_InitPalettes(work);
    work->flags |= BATTLE_SCENARIO_FLAG_REFRESH;
    if (!GCTX_HIDIsUsingTouch()) {
        work->flags |= BATTLE_SCENARIO_FLAG_KEYS;
    }
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, 0, 0x3f, 8, 3);
}

static void BattleScenarioMain_StartWipe(BattleScenarioWork *work) {
    GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, work->param->heapId);
}

static BOOL BattleScenarioMain_IsWiping(void) {
    BOOL wiping = TRUE;

    if (GFL_WipeIsFinished() == TRUE) {
        wiping = FALSE;
    }
    return wiping;
}

static void BattleScenarioMain_StartFadeOut(BattleScenarioWork *work) {
    PaletteFade_StartFade(work->paletteFade, 10, 0xffff, 0, 0, 16, 0, BattleViewEffect_GetTCBManager());
}

static BOOL BattleScenarioMain_IsFading(BattleScenarioWork *work) {
    BOOL fading = TRUE;

    if (PaletteFade_GetActiveMask(work->paletteFade) == 0) {
        fading = FALSE;
    }
    return fading;
}

static void BattleScenarioMain_InitBG(BattleScenarioWork *work) {
    BGSystemLCDConfig lcdConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_3D };

    GFL_BGSystemSetLCDConfigForEngine(&lcdConfig, BGSYS_ENGINE_SUB);
    BGSetup bgPages = { 0,
                        0,
                        0x2000,
                        0,
                        BGRES_512x512,
                        GX_BG_COLORMODE_16,
                        GX_BG_SCRBASE(0xc800),
                        GX_BG_CHARBASE(0x0000),
                        0x8000,
                        GX_BG_EXTPLTT_23,
                        3,
                        GX_BG_AREAOVER_XLU,
                        FALSE };
    GFL_BGSystemCreateBG(BG_PAGES, &bgPages, BGMODE_TEXT);
    BGSetup bgFlash = { 0,
                        0,
                        0x800,
                        0,
                        BGRES_256x256,
                        GX_BG_COLORMODE_16,
                        GX_BG_SCRBASE(0xe800),
                        GX_BG_CHARBASE(0x18000),
                        0x8000,
                        GX_BG_EXTPLTT_23,
                        2,
                        GX_BG_AREAOVER_XLU,
                        FALSE };
    GFL_BGSystemCreateBG(BG_FLASH, &bgFlash, BGMODE_TEXT);
    BGSetup bgButtons = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xf800),
                          GX_BG_CHARBASE(0x10000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          1,
                          GX_BG_AREAOVER_XLU,
                          FALSE };
    GFL_BGSystemCreateBG(BG_BUTTONS, &bgButtons, BGMODE_TEXT);
    GFL_BGSystemClearScript(BG_BUTTONS);
    BGSetup bgFrame = { 0,
                        0,
                        0x800,
                        0,
                        BGRES_256x256,
                        GX_BG_COLORMODE_16,
                        GX_BG_SCRBASE(0xf000),
                        GX_BG_CHARBASE(0x8000),
                        0x4000,
                        GX_BG_EXTPLTT_01,
                        0,
                        GX_BG_AREAOVER_XLU,
                        FALSE };
    GFL_BGSystemCreateBG(BG_FRAME, &bgFrame, BGMODE_TEXT);
    GFL_BGSystemClearScript(BG_FRAME);
    GFL_BGSystemClearCharCore(BG_BUTTONS, 0x20, 0, work->param->heapId);
    GFL_BGSystemClearCharCore(BG_FRAME, 0x20, 0, work->param->heapId);
    GFL_BGSystemQueueScriptLoad(BG_BUTTONS);
    GFL_BGSystemQueueScriptLoad(BG_FRAME);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_ALL, TRUE);
}

static void BattleScenarioMain_FreeBG(BattleScenarioWork *work) {
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_ALL, FALSE);
    GFL_BGSystemReleaseBG(BG_FRAME);
    GFL_BGSystemReleaseBG(BG_BUTTONS);
    GFL_BGSystemReleaseBG(BG_FLASH);
    GFL_BGSystemReleaseBG(BG_PAGES);
}

static void BattleScenarioMain_InitPalettes(BattleScenarioWork *work) {
    u32 series = sBattleScenarioSeries[work->param->scenario];

    PaletteFade_LoadFromVRAM(work->paletteFade, 1, 0, 0x100);
    PaletteFade_LoadFromVRAM(work->paletteFade, 1, 0xa0, 0x60);
    PaletteFade_LoadNCLR(work->paletteFade, ARCID_FONT, 6, work->param->heapId, 1, 0x20, 0x80);
    PaletteFade_LoadNCLR(work->paletteFade, ARCID_PKWD, FILE_LABEL_PALETTE, work->param->heapId, 1, 0x20, 0x90);
    PaletteFade_LoadNCLR(work->paletteFade, ARCID_PKWD, sBattleScenarioSeriesPalettes[series % 4], work->param->heapId,
                         1, 0x60, 0xa0);
    GFL_NetSetIconScreen(FALSE, work->param->heapId);
    PaletteFade_LoadFromVRAM(work->paletteFade, 3, 0, 0x1e0);
    PaletteFade_StartFade(work->paletteFade, 10, 0xffff, 0, 16, 0, 0, BattleViewEffect_GetTCBManager());
}

// Sets the BG and the actors of a page that was entered
static void BattleScenarioMain_ApplyPage(BattleScenarioWork *work) {
    int cursor;

    if (!(work->flags & BATTLE_SCENARIO_FLAG_PAGE)) {
        return;
    }
    BattleScenarioGraphic_ScrollBG(work, work->page);
    BattleScenarioGraphic_SetButtonsVisible(work, work->page, TRUE);
    BattleScenarioGraphic_SetPlateVisible(work, work->page);
    if (work->page != PAGE_CAST) {
        BattleScenarioMain_HideCastActors(work);
    }
    cursor = work->summaryCursor;
    if (work->page == PAGE_SCRIPT) {
        cursor = work->scriptCursor;
    } else if (work->page == PAGE_CAST) {
        cursor = work->castCursor;
    }
    BattleScenarioMain_UpdateCursor(work, work->page, cursor);
    work->flags &= ~BATTLE_SCENARIO_FLAG_PAGE;
}

static void BattleScenarioMain_SummaryInit(BattleScenarioWork *work) {
    work->pageSequence = PAGE_SEQUENCE_SUMMARY + 1;
    work->pageStep = PAGE_STEP_INIT;
    work->page = PAGE_SUMMARY;
    if (work->flags & BATTLE_SCENARIO_FLAG_REENTER) {
        BattleScenarioGraphic_CreateWindows(work, PAGE_SUMMARY);
        BattleScenarioMain_PrintSummary(work, FALSE);
        work->flags |= BATTLE_SCENARIO_FLAG_REFRESH;
    }
    work->flags |= BATTLE_SCENARIO_FLAG_REENTER;
}

static void BattleScenarioMain_SummaryUpdate(BattleScenarioWork *work) {
    switch (work->pageStep) {
    case PAGE_STEP_INIT:
        work->pageStep = PAGE_STEP_INPUT;
        // fallthrough
    case PAGE_STEP_INPUT:
        BattleScenarioMain_SummaryInput(work);
        break;
    case PAGE_STEP_BACK:
        if (!BattleScenarioGraphic_IsButtonAnimating(work, BATTLE_SCENARIO_BUTTON_BACK)) {
            work->pageSequence++;
            work->nextPageSequence = PAGE_SEQUENCE_END;
        }
        break;
    case PAGE_STEP_FLASH:
        BattleScenarioGraphic_UpdateFlash(work);
        if (!BattleScenarioGraphic_IsFlashing(work)) {
            work->pageSequence++;
            work->nextPageSequence = PAGE_SEQUENCE_SCRIPT;
        }
        break;
    case PAGE_STEP_FLASH_CAST:
        BattleScenarioGraphic_UpdateFlash(work);
        if (!BattleScenarioGraphic_IsFlashing(work)) {
            work->pageSequence++;
            work->nextPageSequence = PAGE_SEQUENCE_CAST;
        }
        break;
    }
}

static void BattleScenarioMain_SummaryExit(BattleScenarioWork *work) {
    BattleScenarioMain_NextPage(work);
}

// The summary's choices are the script, the cast and back
static void BattleScenarioMain_SummaryInput(BattleScenarioWork *work) {
    int input = INPUT_NONE;
    BOOL touched = FALSE;
    BOOL refresh = FALSE;

    if (!PrintQueue_IsEmpty(work->printQueue)) {
        return;
    }
    if (work->flags & BATTLE_SCENARIO_FLAG_REFRESH) {
        refresh = TRUE;
        work->flags &= ~BATTLE_SCENARIO_FLAG_REFRESH;
    }
    if (!refresh) {
        s32 touch = BattleScenarioGraphic_GetTouched(work, PAGE_SUMMARY);

        if (touch == SUMMARY_CURSOR_CAST) {
            input = INPUT_TOUCH;
            touched = TRUE;
        } else if (touch == SUMMARY_CURSOR_SCRIPT) {
            input = INPUT_TOUCH + 1;
            touched = TRUE;
        } else if (touch == SUMMARY_CURSOR_BACK) {
            input = INPUT_BACK;
            touched = TRUE;
        }
        if (input == INPUT_NONE) {
            if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
                input = INPUT_LEFT;
            } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
                input = INPUT_RIGHT;
            } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
                input = INPUT_DECIDE;
            } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
                input = INPUT_BACK;
            }
        }
    }
    if (input != INPUT_NONE) {
        if (!touched) {
            if (work->flags & BATTLE_SCENARIO_FLAG_KEYS) {
                if (input == INPUT_LEFT) {
                    if (work->summaryCursor != 0) {
                        GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    }
                    work->summaryCursor--;
                    if (work->summaryCursor < 0) {
                        work->summaryCursor = 0;
                    }
                    refresh = TRUE;
                } else if (input == INPUT_RIGHT) {
                    if (work->summaryCursor != SUMMARY_CURSOR_BACK) {
                        GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    }
                    work->summaryCursor++;
                    if (work->summaryCursor > 2) {
                        work->summaryCursor = 2;
                    }
                    refresh = TRUE;
                } else if (input == INPUT_DECIDE) {
                    if (work->summaryCursor == SUMMARY_CURSOR_SCRIPT) {
                        BattleScenarioGraphic_StartFlash(work, 0);
                        work->pageStep = PAGE_STEP_FLASH;
                        work->scriptCursor = 0;
                        GFL_SoundSEPlay(SEQ_SE_DECIDE2);
                    } else if (work->summaryCursor == SUMMARY_CURSOR_CAST) {
                        BattleScenarioGraphic_StartFlash(work, 1);
                        work->pageStep = PAGE_STEP_FLASH_CAST;
                        // The touch screen's way clears the cast page's cursor instead
                        work->scriptCursor = 0;
                        GFL_SoundSEPlay(SEQ_SE_DECIDE2);
                    } else {
                        BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_BACK, 1);
                        work->pageStep = PAGE_STEP_BACK;
                        work->flags |= BATTLE_SCENARIO_FLAG_KEY_CLOSE;
                        GFL_SoundSEPlay(SEQ_SE_CANCEL2);
                    }
                } else if (input == INPUT_BACK) {
                    BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_BACK, 1);
                    work->pageStep = PAGE_STEP_BACK;
                    work->flags |= BATTLE_SCENARIO_FLAG_KEY_CLOSE;
                    GFL_SoundSEPlay(SEQ_SE_CANCEL2);
                }
            } else {
                work->flags |= BATTLE_SCENARIO_FLAG_KEYS;
                work->summaryCursor = 0;
                refresh = TRUE;
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
        } else {
            work->flags &= ~BATTLE_SCENARIO_FLAG_KEYS;
            refresh = TRUE;
            if (input == INPUT_BACK) {
                BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_BACK, 1);
                work->pageStep = PAGE_STEP_BACK;
                GFL_SoundSEPlay(SEQ_SE_CANCEL2);
            } else if (input == INPUT_TOUCH) {
                BattleScenarioGraphic_StartFlash(work, 1);
                work->pageStep = PAGE_STEP_FLASH_CAST;
                work->castCursor = 0;
                GFL_SoundSEPlay(SEQ_SE_DECIDE2);
            } else if (input == INPUT_TOUCH + 1) {
                BattleScenarioGraphic_StartFlash(work, 0);
                work->pageStep = PAGE_STEP_FLASH;
                work->scriptCursor = 0;
                GFL_SoundSEPlay(SEQ_SE_DECIDE2);
            }
        }
    }
    if (refresh == TRUE) {
        BattleScenarioMain_UpdateCursor(work, PAGE_SUMMARY, work->summaryCursor);
    }
}

static void BattleScenarioMain_PrintSummary(BattleScenarioWork *work, BOOL update) {
    int scenario = work->scenario;
    int i;

    if (update) {
        return;
    }
    BattleScenarioMain_PrintLabels(work, PAGE_SUMMARY);
    for (i = 0; i < 3; i++) {
        u32 align = PRINT_ALIGN_LEFT;
        int x = 0;
        StringBuf *str;

        if (i == 0) {
            align = PRINT_ALIGN_CENTER;
            x = TEXT_X_CENTER;
        }
        str = GFL_MessageDataLoadStringBufferNew(work->messageData[0], scenario + sBattleScenarioSummaryMessages[i]);
        BattleScenarioGraphic_Print(work, i + 3, x, 0, str, align, TEXT_COLOR, FALSE, FALSE);
        GFL_StringBufFree(str);
    }
    work->flags |= BATTLE_SCENARIO_FLAG_PAGE;
}

static void BattleScenarioMain_ScriptInit(BattleScenarioWork *work) {
    work->pageSequence = PAGE_SEQUENCE_SCRIPT + 1;
    work->pageStep = PAGE_STEP_INIT;
    work->page = PAGE_SCRIPT;
    BattleScenarioGraphic_SetMarker(work, 0, 0, FALSE);
    BattleScenarioGraphic_CreateWindows(work, PAGE_SCRIPT);
    BattleScenarioMain_PrintScript(work, FALSE);
    BattleScenarioMain_UpdateArrows(work, PAGE_SCRIPT, TRUE);
    work->flags |= BATTLE_SCENARIO_FLAG_REFRESH;
}

static void BattleScenarioMain_ScriptUpdate(BattleScenarioWork *work) {
    switch (work->pageStep) {
    case PAGE_STEP_INIT:
        work->pageStep = PAGE_STEP_INPUT;
        // fallthrough
    case PAGE_STEP_INPUT:
        BattleScenarioMain_ScriptInput(work);
        break;
    case PAGE_STEP_BACK:
        if (!BattleScenarioGraphic_IsButtonAnimating(work, BATTLE_SCENARIO_BUTTON_BACK)) {
            work->pageSequence++;
            work->nextPageSequence = PAGE_SEQUENCE_SUMMARY;
            BattleScenarioGraphic_SetMarker(work, 0, 0, FALSE);
        }
        break;
    case PAGE_STEP_PREVIOUS:
        if (!BattleScenarioGraphic_IsButtonAnimating(work, BATTLE_SCENARIO_BUTTON_PREVIOUS)) {
            work->pageStep = PAGE_STEP_INPUT;
            if (work->flags & BATTLE_SCENARIO_FLAG_PREVIOUS_END) {
                BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_PREVIOUS, 5);
            }
        }
        break;
    case PAGE_STEP_NEXT:
        if (!BattleScenarioGraphic_IsButtonAnimating(work, BATTLE_SCENARIO_BUTTON_NEXT)) {
            work->pageStep = PAGE_STEP_INPUT;
            if (work->flags & BATTLE_SCENARIO_FLAG_NEXT_END) {
                BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_NEXT, 8);
            }
        }
        break;
    case PAGE_STEP_FLASH:
        BattleScenarioGraphic_UpdateFlash(work);
        if (!BattleScenarioGraphic_IsFlashing(work)) {
            work->pageSequence++;
            work->nextPageSequence = PAGE_SEQUENCE_CAST;
            BattleScenarioGraphic_SetMarker(work, 0, 0, FALSE);
        }
        break;
    case PAGE_STEP_IDLE:
        break;
    }
}

static void BattleScenarioMain_ScriptExit(BattleScenarioWork *work) {
    BattleScenarioMain_NextPage(work);
}

// The script's choices are the cast, the previous and the next page, and back
static void BattleScenarioMain_ScriptInput(BattleScenarioWork *work) {
    BOOL refresh = FALSE;
    int input = INPUT_NONE;
    BOOL touched = FALSE;
    BOOL redraw = FALSE;

    if (!PrintQueue_IsEmpty(work->printQueue)) {
        return;
    }
    if (work->flags & BATTLE_SCENARIO_FLAG_REFRESH) {
        refresh = TRUE;
        work->flags &= ~BATTLE_SCENARIO_FLAG_REFRESH;
    }
    if (!refresh) {
        s32 touch = BattleScenarioGraphic_GetTouched(work, PAGE_SCRIPT);

        if (touch == SCRIPT_CURSOR_CAST) {
            input = INPUT_TOUCH;
            touched = TRUE;
        } else if (touch == SCRIPT_CURSOR_PREVIOUS) {
            input = INPUT_TOUCH + 1;
            touched = TRUE;
        } else if (touch == SCRIPT_CURSOR_NEXT) {
            input = INPUT_TOUCH + 2;
            touched = TRUE;
        } else if (touch == SCRIPT_CURSOR_BACK) {
            input = INPUT_BACK;
            touched = TRUE;
        }
        if (input == INPUT_NONE) {
            if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
                input = INPUT_LEFT;
            } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
                input = INPUT_RIGHT;
            } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
                input = INPUT_DECIDE;
            } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
                input = INPUT_BACK;
            }
        }
    }
    if (input != INPUT_NONE) {
        if (!touched) {
            if (work->flags & BATTLE_SCENARIO_FLAG_KEYS) {
                if (input == INPUT_LEFT) {
                    if (work->scriptCursor != 0) {
                        GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    }
                    work->scriptCursor--;
                    if (work->scriptCursor < 0) {
                        work->scriptCursor = 0;
                    }
                    refresh = TRUE;
                } else if (input == INPUT_RIGHT) {
                    if (work->scriptCursor != SCRIPT_CURSOR_BACK) {
                        GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    }
                    work->scriptCursor++;
                    if (work->scriptCursor > 3) {
                        work->scriptCursor = 3;
                    }
                    refresh = TRUE;
                } else if (input == INPUT_DECIDE) {
                    if (work->scriptCursor == SCRIPT_CURSOR_CAST) {
                        BattleScenarioGraphic_StartFlash(work, 2);
                        work->pageStep = PAGE_STEP_FLASH;
                        GFL_SoundSEPlay(SEQ_SE_DECIDE2);
                    } else if (work->scriptCursor == SCRIPT_CURSOR_PREVIOUS) {
                        if (work->scriptPage != 0) {
                            GFL_SoundSEPlay(SEQ_SE_DECIDE2);
                        }
                        work->scriptPage--;
                        if (work->scriptPage < 0) {
                            work->scriptPage = 0;
                            work->flags |= BATTLE_SCENARIO_FLAG_PREVIOUS_BLOCKED;
                            work->flags |= BATTLE_SCENARIO_FLAG_PREVIOUS_ANIM;
                        } else {
                            redraw = TRUE;
                            BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_PREVIOUS, 4);
                            work->pageStep = PAGE_STEP_PREVIOUS;
                            work->flags &= ~BATTLE_SCENARIO_FLAG_NEXT_BLOCKED;
                            work->flags |= BATTLE_SCENARIO_FLAG_NEXT_ANIM;
                        }
                        BattleScenarioMain_UpdateArrows(work, PAGE_SCRIPT, FALSE);
                    } else if (work->scriptCursor == SCRIPT_CURSOR_NEXT) {
                        int pages = BattleScenarioMain_GetScriptPageCount(work);

                        if (work->scriptPage != pages - 1) {
                            GFL_SoundSEPlay(SEQ_SE_DECIDE2);
                        }
                        work->scriptPage++;
                        if (work->scriptPage > pages - 1) {
                            work->scriptPage = pages - 1;
                            work->flags |= BATTLE_SCENARIO_FLAG_NEXT_BLOCKED;
                            work->flags |= BATTLE_SCENARIO_FLAG_NEXT_ANIM;
                        } else {
                            redraw = TRUE;
                            BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_NEXT, 7);
                            work->pageStep = PAGE_STEP_NEXT;
                            work->flags &= ~BATTLE_SCENARIO_FLAG_PREVIOUS_BLOCKED;
                            work->flags |= BATTLE_SCENARIO_FLAG_PREVIOUS_ANIM;
                        }
                        BattleScenarioMain_UpdateArrows(work, PAGE_SCRIPT, FALSE);
                    } else {
                        BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_BACK, 1);
                        work->pageStep = PAGE_STEP_BACK;
                        work->scriptCursor = 0;
                        work->summaryCursor = 0;
                        GFL_SoundSEPlay(SEQ_SE_CANCEL2);
                    }
                } else if (input == INPUT_BACK) {
                    BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_BACK, 1);
                    work->pageStep = PAGE_STEP_BACK;
                    work->scriptCursor = 0;
                    work->summaryCursor = 0;
                    GFL_SoundSEPlay(SEQ_SE_CANCEL2);
                }
            } else {
                work->flags |= BATTLE_SCENARIO_FLAG_KEYS;
                work->scriptCursor = 0;
                refresh = TRUE;
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
        } else {
            if (input == INPUT_BACK) {
                BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_BACK, 1);
                work->pageStep = PAGE_STEP_BACK;
                work->flags &= ~BATTLE_SCENARIO_FLAG_KEYS;
                work->scriptCursor = 0;
                work->summaryCursor = 0;
                GFL_SoundSEPlay(SEQ_SE_CANCEL2);
            } else if (input == INPUT_TOUCH) {
                BattleScenarioGraphic_StartFlash(work, 2);
                work->pageStep = PAGE_STEP_FLASH;
                work->flags &= ~BATTLE_SCENARIO_FLAG_KEYS;
                work->scriptCursor = 0;
                GFL_SoundSEPlay(SEQ_SE_DECIDE2);
            } else if (input == INPUT_TOUCH + 1) {
                if (work->scriptPage != 0) {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE2);
                }
                work->scriptPage--;
                if (work->scriptPage < 0) {
                    work->scriptPage = 0;
                    work->flags |= BATTLE_SCENARIO_FLAG_PREVIOUS_BLOCKED;
                    work->flags |= BATTLE_SCENARIO_FLAG_PREVIOUS_ANIM;
                } else {
                    work->flags &= ~BATTLE_SCENARIO_FLAG_KEYS;
                    refresh = redraw = TRUE;
                    BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_PREVIOUS, 4);
                    work->pageStep = PAGE_STEP_PREVIOUS;
                    work->flags &= ~BATTLE_SCENARIO_FLAG_NEXT_BLOCKED;
                    work->flags |= BATTLE_SCENARIO_FLAG_NEXT_ANIM;
                }
                BattleScenarioMain_UpdateArrows(work, PAGE_SCRIPT, FALSE);
            } else if (input == INPUT_TOUCH + 2) {
                int pages = BattleScenarioMain_GetScriptPageCount(work);

                if (work->scriptPage != pages - 1) {
                    GFL_SoundSEPlay(SEQ_SE_DECIDE2);
                }
                work->scriptPage++;
                if (work->scriptPage > pages - 1) {
                    work->scriptPage = pages - 1;
                    work->flags |= BATTLE_SCENARIO_FLAG_NEXT_BLOCKED;
                    work->flags |= BATTLE_SCENARIO_FLAG_NEXT_ANIM;
                } else {
                    work->flags &= ~BATTLE_SCENARIO_FLAG_KEYS;
                    refresh = redraw = TRUE;
                    BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_NEXT, 7);
                    work->pageStep = PAGE_STEP_NEXT;
                    work->flags &= ~BATTLE_SCENARIO_FLAG_PREVIOUS_BLOCKED;
                    work->flags |= BATTLE_SCENARIO_FLAG_PREVIOUS_ANIM;
                }
                BattleScenarioMain_UpdateArrows(work, PAGE_SCRIPT, FALSE);
            }
        }
    }
    if (refresh == TRUE) {
        BattleScenarioMain_UpdateCursor(work, PAGE_SCRIPT, work->scriptCursor);
    }
    if (redraw == TRUE) {
        BattleScenarioMain_PrintScript(work, TRUE);
    }
    BattleScenarioMain_UpdateArrowAnims(work);
}

// Prints the script page's two scenes with what each asks for, and the page's number
static void BattleScenarioMain_PrintScript(BattleScenarioWork *work, BOOL update) {
    StringBuf *str;
    int scene;
    int line;

    if (!update) {
        BattleScenarioMain_PrintLabels(work, PAGE_SCRIPT);
        str = GFL_MessageDataLoadStringBufferNew(work->messageData[0], sBattleScenarioCastMessages[CAST_MESSAGE_SLASH]);
        BattleScenarioGraphic_Print(work, sBattleScenarioScriptWindowIndices[SCRIPT_WINDOW_SLASH], 0, 0, str,
                                    PRINT_ALIGN_LEFT, TEXT_COLOR, TRUE, FALSE);
        GFL_StringBufFree(str);
        work->flags |= BATTLE_SCENARIO_FLAG_PAGE;
    }
    str = GFL_MessageDataLoadStringBufferNew(work->messageData[1],
                                             work->scriptPage * SCRIPT_PAGE_LINES +
                                                 sBattleScenarioScriptMessages[SCRIPT_MESSAGE_SCENES]);
    BattleScenarioGraphic_Print(work, 1, 0, 0, str, PRINT_ALIGN_LEFT, TEXT_COLOR, FALSE, FALSE);
    GFL_StringBufFree(str);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData[1],
                                             work->scriptPage * SCRIPT_PAGE_LINES +
                                                 sBattleScenarioScriptMessages[SCRIPT_MESSAGE_ORDERS]);
    BattleScenarioGraphic_Print(work, sBattleScenarioScriptWindowIndices[SCRIPT_WINDOW_ORDERS], 0, 0, str,
                                PRINT_ALIGN_LEFT, TEXT_COLOR, FALSE, FALSE);
    GFL_StringBufFree(str);
    if (work->scriptPage * SCRIPT_PAGE_LINES + 1 < work->scriptLines) {
        str = GFL_MessageDataLoadStringBufferNew(work->messageData[1],
                                                 work->scriptPage * SCRIPT_PAGE_LINES +
                                                     sBattleScenarioScriptMessages[SCRIPT_MESSAGE_SCENES] + 1);
        BattleScenarioGraphic_Print(work, 2, 0, 0, str, PRINT_ALIGN_LEFT, TEXT_COLOR, FALSE, FALSE);
        GFL_StringBufFree(str);
        str = GFL_MessageDataLoadStringBufferNew(work->messageData[1],
                                                 work->scriptPage * SCRIPT_PAGE_LINES +
                                                     sBattleScenarioScriptMessages[SCRIPT_MESSAGE_ORDERS] + 1);
        BattleScenarioGraphic_Print(work, sBattleScenarioScriptWindowIndices[SCRIPT_WINDOW_ORDERS] + 1, 0, 0, str,
                                    PRINT_ALIGN_LEFT, TEXT_COLOR, FALSE, FALSE);
        GFL_StringBufFree(str);
    } else {
        BattleScenarioGraphic_ClearWindow(work, 2);
        BattleScenarioGraphic_ClearWindow(work, sBattleScenarioScriptWindowIndices[SCRIPT_WINDOW_ORDERS] + 1);
    }
    scene = work->param->scene - 1;
    line = scene % SCRIPT_PAGE_LINES;
    if (work->scriptPage == scene / SCRIPT_PAGE_LINES) {
        BattleScenarioGraphic_SetMarker(work, line, 0, TRUE);
    } else {
        BattleScenarioGraphic_SetMarker(work, 0, 0, FALSE);
    }
    BattleScenarioGraphic_PrintNumber(work, 6, 0, 0, work->scriptPage + 1, 2, PRINT_ALIGN_LEFT, TRUE);
    BattleScenarioGraphic_PrintNumber(work, 7, 0, 0, BattleScenarioMain_GetScriptPageCount(work), 2, PRINT_ALIGN_LEFT,
                                      TRUE);
}

static void BattleScenarioMain_CastInit(BattleScenarioWork *work) {
    work->pageSequence = PAGE_SEQUENCE_CAST + 1;
    work->pageStep = PAGE_STEP_INIT;
    work->page = PAGE_CAST;
    BattleScenarioGraphic_CreateWindows(work, PAGE_CAST);
    BattleScenarioMain_PrintCast(work, FALSE);
    BattleScenarioMain_UpdateCastActors(work, FALSE);
    BattleScenarioMain_UpdateArrows(work, PAGE_CAST, TRUE);
    work->flags |= BATTLE_SCENARIO_FLAG_REFRESH;
}

static void BattleScenarioMain_CastUpdate(BattleScenarioWork *work) {
    switch (work->pageStep) {
    case PAGE_STEP_INIT:
        work->pageStep = PAGE_STEP_INPUT;
        // fallthrough
    case PAGE_STEP_INPUT:
        BattleScenarioMain_CastInput(work);
        break;
    case PAGE_STEP_BACK:
        if (!BattleScenarioGraphic_IsButtonAnimating(work, BATTLE_SCENARIO_BUTTON_BACK)) {
            work->pageSequence++;
            work->nextPageSequence = PAGE_SEQUENCE_SUMMARY;
        }
        break;
    case PAGE_STEP_PREVIOUS:
        if (!BattleScenarioGraphic_IsButtonAnimating(work, BATTLE_SCENARIO_BUTTON_PREVIOUS)) {
            work->pageStep = PAGE_STEP_INPUT;
        }
        break;
    case PAGE_STEP_NEXT:
        if (!BattleScenarioGraphic_IsButtonAnimating(work, BATTLE_SCENARIO_BUTTON_NEXT)) {
            work->pageStep = PAGE_STEP_INPUT;
        }
        break;
    case PAGE_STEP_FLASH:
        BattleScenarioGraphic_UpdateFlash(work);
        if (!BattleScenarioGraphic_IsFlashing(work)) {
            work->pageSequence++;
            work->nextPageSequence = PAGE_SEQUENCE_SCRIPT;
        }
        break;
    case PAGE_STEP_IDLE:
        break;
    }
}

static void BattleScenarioMain_CastExit(BattleScenarioWork *work) {
    BattleScenarioMain_NextPage(work);
}

// The cast's choices are the script, the previous and the next Pokémon, and back
static void BattleScenarioMain_CastInput(BattleScenarioWork *work) {
    BOOL redraw = FALSE;
    int input = INPUT_NONE;
    BOOL touched = FALSE;
    BOOL refresh = FALSE;

    if (!PrintQueue_IsEmpty(work->printQueue)) {
        return;
    }
    if (work->flags & BATTLE_SCENARIO_FLAG_REFRESH) {
        refresh = TRUE;
        work->flags &= ~BATTLE_SCENARIO_FLAG_REFRESH;
    }
    if (!refresh) {
        s32 touch = BattleScenarioGraphic_GetTouched(work, PAGE_CAST);

        if (touch == CAST_CURSOR_SCRIPT) {
            input = INPUT_TOUCH;
            touched = TRUE;
        } else if (touch == CAST_CURSOR_PREVIOUS) {
            input = INPUT_TOUCH + 1;
            touched = TRUE;
        } else if (touch == CAST_CURSOR_NEXT) {
            input = INPUT_TOUCH + 2;
            touched = TRUE;
        } else if (touch == CAST_CURSOR_BACK) {
            input = INPUT_BACK;
            touched = TRUE;
        }
        if (input == INPUT_NONE) {
            if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
                input = INPUT_LEFT;
            } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
                input = INPUT_RIGHT;
            } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
                input = INPUT_DECIDE;
            } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
                input = INPUT_BACK;
            }
        }
    }
    if (input != INPUT_NONE) {
        if (!touched) {
            if (work->flags & BATTLE_SCENARIO_FLAG_KEYS) {
                if (input == INPUT_LEFT) {
                    if (work->castCursor != 0) {
                        GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    }
                    work->castCursor--;
                    if (work->castCursor < 0) {
                        work->castCursor = 0;
                    }
                    refresh = TRUE;
                } else if (input == INPUT_RIGHT) {
                    if (work->castCursor != CAST_CURSOR_BACK) {
                        GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    }
                    work->castCursor++;
                    if (work->castCursor > 3) {
                        work->castCursor = 3;
                    }
                    refresh = TRUE;
                } else if (input == INPUT_DECIDE) {
                    if (work->castCursor == CAST_CURSOR_SCRIPT) {
                        BattleScenarioGraphic_StartFlash(work, 3);
                        work->pageStep = PAGE_STEP_FLASH;
                        GFL_SoundSEPlay(SEQ_SE_DECIDE2);
                    } else if (work->castCursor == CAST_CURSOR_PREVIOUS) {
                        if (!(work->flags & BATTLE_SCENARIO_FLAG_PREVIOUS_END)) {
                            GFL_SoundSEPlay(SEQ_SE_DECIDE2);
                            work->castIndex--;
                            if (work->castIndex < 0) {
                                work->castIndex = work->castCount - 1;
                            }
                            redraw = TRUE;
                            BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_PREVIOUS, 4);
                            work->pageStep = PAGE_STEP_PREVIOUS;
                        }
                    } else if (work->castCursor == CAST_CURSOR_NEXT) {
                        if (!(work->flags & BATTLE_SCENARIO_FLAG_NEXT_END)) {
                            GFL_SoundSEPlay(SEQ_SE_DECIDE2);
                            work->castIndex++;
                            if (work->castIndex >= work->castCount) {
                                work->castIndex = 0;
                            }
                            redraw = TRUE;
                            BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_NEXT, 7);
                            work->pageStep = PAGE_STEP_NEXT;
                        }
                    } else {
                        BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_BACK, 1);
                        work->pageStep = PAGE_STEP_BACK;
                        work->castCursor = 0;
                        work->summaryCursor = 0;
                        GFL_SoundSEPlay(SEQ_SE_CANCEL2);
                    }
                } else if (input == INPUT_BACK) {
                    BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_BACK, 1);
                    work->pageStep = PAGE_STEP_BACK;
                    work->castCursor = 0;
                    work->summaryCursor = 0;
                    GFL_SoundSEPlay(SEQ_SE_CANCEL2);
                }
            } else {
                work->flags |= BATTLE_SCENARIO_FLAG_KEYS;
                work->castCursor = 0;
                refresh = TRUE;
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
        } else {
            if (input == INPUT_BACK) {
                BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_BACK, 1);
                work->pageStep = PAGE_STEP_BACK;
                work->flags &= ~BATTLE_SCENARIO_FLAG_KEYS;
                work->castCursor = 0;
                work->summaryCursor = 0;
                GFL_SoundSEPlay(SEQ_SE_CANCEL2);
            } else if (input == INPUT_TOUCH) {
                BattleScenarioGraphic_StartFlash(work, 3);
                work->pageStep = PAGE_STEP_FLASH;
                work->flags &= ~BATTLE_SCENARIO_FLAG_KEYS;
                work->castCursor = 0;
                GFL_SoundSEPlay(SEQ_SE_DECIDE2);
            } else if (input == INPUT_TOUCH + 1) {
                if (!(work->flags & BATTLE_SCENARIO_FLAG_PREVIOUS_END)) {
                    work->castIndex--;
                    if (work->castIndex < 0) {
                        work->castIndex = work->castCount - 1;
                    }
                    redraw = TRUE;
                    GFL_SoundSEPlay(SEQ_SE_DECIDE2);
                    work->flags &= ~BATTLE_SCENARIO_FLAG_KEYS;
                    refresh = TRUE;
                    BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_PREVIOUS, 4);
                    work->pageStep = PAGE_STEP_PREVIOUS;
                }
            } else if (input == INPUT_TOUCH + 2) {
                if (!(work->flags & BATTLE_SCENARIO_FLAG_NEXT_END)) {
                    work->castIndex++;
                    if (work->castIndex >= work->castCount) {
                        work->castIndex = 0;
                    }
                    redraw = TRUE;
                    GFL_SoundSEPlay(SEQ_SE_DECIDE2);
                    work->flags &= ~BATTLE_SCENARIO_FLAG_KEYS;
                    refresh = TRUE;
                    BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_NEXT, 7);
                    work->pageStep = PAGE_STEP_NEXT;
                }
            }
        }
    }
    if (refresh == TRUE) {
        BattleScenarioMain_UpdateCursor(work, PAGE_CAST, work->castCursor);
    }
    if (redraw == TRUE) {
        BattleScenarioMain_PrintCast(work, TRUE);
        BattleScenarioMain_UpdateCastActors(work, TRUE);
    }
}

// Prints the shown Pokémon's name, sex, level, item, moves and Ability
static void BattleScenarioMain_PrintCast(BattleScenarioWork *work, BOOL update) {
    StringBuf *buffer;
    int i;

    if (!update) {
        BattleScenarioMain_PrintLabels(work, PAGE_CAST);
        work->flags |= BATTLE_SCENARIO_FLAG_PAGE;
    }
    PokemonParty_GetPkm(work->param->party, work->castIndex);
    buffer = GFL_StringBufCreate(0x80, work->param->heapId);

    int species = work->mons[work->castIndex].species;
    StringBuf *speciesString =
        GFL_MessageDataLoadStringBufferNew(work->messageData[0], sBattleScenarioCastMessages[CAST_MESSAGE_SPECIES]);
    WordSet_LoadSpeciesName(work->wordSet, 0, (u16)species);
    GFL_WordSetFormatStringBuffer(work->wordSet, buffer, speciesString);
    BattleScenarioGraphic_Print(work, 1, 0, 0, buffer, PRINT_ALIGN_LEFT, TEXT_COLOR, FALSE, FALSE);
    GFL_StringBufFree(speciesString);

    int sexMessage = CAST_MESSAGE_MALE;
    u32 color = TEXT_COLOR_MALE;
    int sex = work->mons[work->castIndex].sex;
    if (sex == GENDER_FEMALE) {
        sexMessage = CAST_MESSAGE_FEMALE;
        color = TEXT_COLOR_FEMALE;
    }
    if (sex != GENDER_UNKNOWN) {
        StringBuf *sexString =
            GFL_MessageDataLoadStringBufferNew(work->messageData[0], sBattleScenarioCastMessages[sexMessage]);

        BattleScenarioGraphic_Print(work, 1, 0x3e, 0, sexString, PRINT_ALIGN_LEFT, color, FALSE, TRUE);
        GFL_StringBufFree(sexString);
    }

    int level = work->mons[work->castIndex].level;
    StringBuf *levelString =
        GFL_MessageDataLoadStringBufferNew(work->messageData[0], sBattleScenarioCastMessages[CAST_MESSAGE_LEVEL]);
    WordSetNumber(work->wordSet, 0, level, 3, 0, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, buffer, levelString);
    BattleScenarioGraphic_Print(work, 2, 0, 0, buffer, PRINT_ALIGN_LEFT, TEXT_COLOR, FALSE, FALSE);
    GFL_StringBufFree(levelString);

    int item = work->mons[work->castIndex].item;
    StringBuf *itemString =
        GFL_MessageDataLoadStringBufferNew(work->messageData[0], sBattleScenarioCastMessages[CAST_MESSAGE_ITEM]);
    loadItemNameToStringBuffer(work->wordSet, 0, item);
    GFL_WordSetFormatStringBuffer(work->wordSet, buffer, itemString);
    BattleScenarioGraphic_Print(work, 4, 0, 0, buffer, PRINT_ALIGN_LEFT, TEXT_COLOR, FALSE, FALSE);
    GFL_StringBufFree(itemString);

    for (i = 0; i < 4; i++) {
        int move = work->mons[work->castIndex].moves[i];

        if (move != 0) {
            StringBuf *moveString = GFL_MessageDataLoadStringBufferNew(
                work->messageData[0], sBattleScenarioCastMessages[CAST_MESSAGE_MOVES + i]);

            loadMoveNameToStringBuffer(work->wordSet, 0, move);
            GFL_WordSetFormatStringBuffer(work->wordSet, buffer, moveString);
            BattleScenarioGraphic_Print(work, i + 5, 0, 0, buffer, PRINT_ALIGN_LEFT, TEXT_COLOR, FALSE, FALSE);
            GFL_StringBufFree(moveString);
        } else {
            BattleScenarioGraphic_ClearWindow(work, i + 5);
        }
    }

    int ability = work->mons[work->castIndex].ability;
    StringBuf *abilityString =
        GFL_MessageDataLoadStringBufferNew(work->messageData[0], sBattleScenarioCastMessages[CAST_MESSAGE_ABILITY]);
    loadAbilityNameToStringBuffer(work->wordSet, 0, ability);
    GFL_WordSetFormatStringBuffer(work->wordSet, buffer, abilityString);
    BattleScenarioGraphic_Print(work, 10, 0, 0, buffer, PRINT_ALIGN_LEFT, TEXT_COLOR, FALSE, FALSE);
    GFL_StringBufFree(abilityString);
    GFL_StringBufFree(buffer);
}

// Shows the icon of the shown Pokémon, and the icons of its types and of its moves' types
static void BattleScenarioMain_UpdateCastActors(BattleScenarioWork *work, BOOL update) {
    int i;
    int type1;
    BOOL visible;

    PokemonParty_GetPkm(work->param->party, work->castIndex);
    for (i = 0; i < 6; i++) {
        BOOL shown;

        if (i == work->castIndex) {
            BattleScenarioGraphic_SetIconPalette(work, i, work->mons[i].species, work->mons[i].sex);
            shown = TRUE;
        } else {
            shown = FALSE;
        }
        BattleScenarioGraphic_SetActorVisible(work, BATTLE_SCENARIO_ACTORS_ICON, i, shown);
    }
    type1 = work->mons[work->castIndex].type1;
    BattleScenarioGraphic_SetTypeIcon(work, 0, 0, type1);
    BattleScenarioGraphic_SetActorVisible(work, BATTLE_SCENARIO_ACTORS_TYPE, 0, TRUE);
    visible = TRUE;
    if (type1 != work->mons[work->castIndex].type2) {
        BattleScenarioGraphic_SetTypeIcon(work, 1, 0, work->mons[work->castIndex].type2);
    } else {
        visible = FALSE;
    }
    BattleScenarioGraphic_SetActorVisible(work, BATTLE_SCENARIO_ACTORS_TYPE, 1, visible);
    for (i = 0; i < 4; i++) {
        BOOL shown;

        if (work->mons[work->castIndex].moves[i] != 0) {
            BattleScenarioGraphic_SetTypeIcon(work, i + 2, 1, work->mons[work->castIndex].moveTypes[i]);
            shown = TRUE;
        } else {
            shown = FALSE;
        }
        BattleScenarioGraphic_SetActorVisible(work, BATTLE_SCENARIO_ACTORS_TYPE, i + 2, shown);
    }
}

static void BattleScenarioMain_HideCastActors(BattleScenarioWork *work) {
    int i;

    for (i = 0; i < 6; i++) {
        BattleScenarioGraphic_SetActorVisible(work, BATTLE_SCENARIO_ACTORS_TYPE, i, FALSE);
    }
    for (i = 0; i < 6; i++) {
        BattleScenarioGraphic_SetActorVisible(work, BATTLE_SCENARIO_ACTORS_ICON, i, FALSE);
    }
}

// Runs the page's function, and returns whether the screen goes on
static BOOL BattleScenarioMain_UpdatePage(BattleScenarioWork *work) {
    BOOL active = TRUE;

    if (BattleScenarioMain_IsCloseRequested(work) == TRUE) {
        work->nextPageSequence = PAGE_SEQUENCE_END;
        return FALSE;
    }
    if (work->pageSequence >= PAGE_SEQUENCE_COUNT) {
        return FALSE;
    }
    sBattleScenarioPageFuncs[work->pageSequence](work);
    BattleScenarioMain_AfterPage(work);
    if (work->nextPageSequence == PAGE_SEQUENCE_END) {
        active = FALSE;
    }
    return active;
}

static void BattleScenarioMain_NextPage(BattleScenarioWork *work) {
    if (work->nextPageSequence != PAGE_SEQUENCE_END) {
        work->pageSequence = work->nextPageSequence;
    }
}

static void BattleScenarioMain_ReadCast(BattleScenarioWork *work) {
    int i;
    int j;

    for (i = 0; i < 6; i++) {
        work->mons[i].species = 0;
        work->mons[i].sex = 0;
        work->mons[i].level = 0;
        work->mons[i].item = 0;
        work->mons[i].type1 = 0;
        work->mons[i].type2 = 0;
        for (j = 0; j < 4; j++) {
            work->mons[i].moves[j] = 0;
            work->mons[i].moveTypes[j] = 0;
        }
    }
    for (i = 0; i < work->castCount; i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(work->param->party, i);

        work->mons[i].species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
        work->mons[i].sex = PokemonParty_GetSex(pkm);
        work->mons[i].level = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);
        work->mons[i].item = PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
        work->mons[i].ability = PokemonParty_GetParam(pkm, PKM_PARAM_ABILITY, NULL);
        work->mons[i].type1 = PokemonParty_GetParam(pkm, PKM_PARAM_TYPE1, NULL);
        work->mons[i].type2 = PokemonParty_GetParam(pkm, PKM_PARAM_TYPE2, NULL);
        for (j = 0; j < 4; j++) {
            work->mons[i].moves[j] = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + j, NULL);
            if (work->mons[i].moves[j] != 0) {
                work->mons[i].moveTypes[j] = PML_MoveGetParam(work->mons[i].moves[j], MOVE_PARAM_TYPE);
            }
        }
    }
}

static void BattleScenarioMain_PrintLabels(BattleScenarioWork *work, int page) {
    const BattleScenarioLabel *labels = sBattleScenarioLabelTables[page];
    int i;

    for (i = 0; i < BATTLE_SCENARIO_WINDOW_MAX; i++) {
        u16 label = labels[i].label;
        int x;
        u16 window;
        u16 messageData;
        u16 color;
        u32 align;
        StringBuf *str;

        if (label == BATTLE_SCENARIO_LABEL_END) {
            break;
        }
        window = labels[i].window;
        color = TEXT_COLOR_LABEL;
        messageData = labels[i].messageData;
        if (labels[i].dark == TRUE) {
            color = TEXT_COLOR;
        }
        align = PRINT_ALIGN_LEFT;
        x = 0;
        if (label == 0) {
            align = PRINT_ALIGN_CENTER;
            x = TEXT_X_CENTER;
        }
        str = GFL_MessageDataLoadStringBufferNew(work->messageData[messageData], sBattleScenarioLabelMessages[label]);
        BattleScenarioGraphic_Print(work, window, x, 0, str, align, color, FALSE, FALSE);
        GFL_StringBufFree(str);
    }
}

// Counts the script's scenes, which end at the first that asks for nothing
static void BattleScenarioMain_CountScriptLines(BattleScenarioWork *work) {
    StringBuf *end = GFL_MessageDataLoadStringBufferNew(work->messageData[1], SCRIPT_MESSAGE_END);
    int i;
    int count = 0;

    for (i = 0; i < SCRIPT_LINE_MAX; i++, count++) {
        StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData[1],
                                                            i + sBattleScenarioScriptMessages[SCRIPT_MESSAGE_ORDERS]);

        if (GFL_StringBufCmp(end, str) == TRUE) {
            GFL_StringBufFree(str);
            break;
        }
        GFL_StringBufFree(str);
    }
    work->scriptLines = count;
    GFL_StringBufFree(end);
}

// Greys out the arrows that lead nowhere from the page shown; apply sets their animations at once
static void BattleScenarioMain_UpdateArrows(BattleScenarioWork *work, int page, BOOL apply) {
    if (page == PAGE_SCRIPT) {
        int pages;

        work->flags &= ~(BATTLE_SCENARIO_FLAG_PREVIOUS_END | BATTLE_SCENARIO_FLAG_NEXT_END);
        if (work->scriptPage <= 0) {
            work->flags |= BATTLE_SCENARIO_FLAG_PREVIOUS_END;
        }
        pages = BattleScenarioMain_GetScriptPageCount(work);
        if (work->scriptPage >= pages - 1) {
            work->flags |= BATTLE_SCENARIO_FLAG_NEXT_END;
        }
        if (apply == TRUE) {
            BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_PREVIOUS,
                                                work->flags & BATTLE_SCENARIO_FLAG_PREVIOUS_END ? 5 : 3);
            BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_NEXT,
                                                work->flags & BATTLE_SCENARIO_FLAG_NEXT_END ? 8 : 6);
        }
    } else if (page == PAGE_CAST) {
        work->flags &= ~(BATTLE_SCENARIO_FLAG_PREVIOUS_END | BATTLE_SCENARIO_FLAG_NEXT_END);
        if (work->castCount <= 1) {
            work->flags |= BATTLE_SCENARIO_FLAG_PREVIOUS_END | BATTLE_SCENARIO_FLAG_NEXT_END;
        }
        if (apply == TRUE) {
            BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_PREVIOUS,
                                                work->flags & BATTLE_SCENARIO_FLAG_PREVIOUS_END ? 5 : 3);
            BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_NEXT,
                                                work->flags & BATTLE_SCENARIO_FLAG_NEXT_END ? 8 : 6);
        }
    }
}

// Sets the animations of the arrows that the script page's input asked for
static void BattleScenarioMain_UpdateArrowAnims(BattleScenarioWork *work) {
    if (work->flags & BATTLE_SCENARIO_FLAG_PREVIOUS_ANIM) {
        BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_PREVIOUS,
                                            work->flags & BATTLE_SCENARIO_FLAG_PREVIOUS_BLOCKED ? 5 : 3);
        work->flags &= ~BATTLE_SCENARIO_FLAG_PREVIOUS_ANIM;
    }
    if (work->flags & BATTLE_SCENARIO_FLAG_NEXT_ANIM) {
        BattleScenarioGraphic_SetButtonAnim(work, BATTLE_SCENARIO_BUTTON_NEXT,
                                            work->flags & BATTLE_SCENARIO_FLAG_NEXT_BLOCKED ? 8 : 6);
        work->flags &= ~BATTLE_SCENARIO_FLAG_NEXT_ANIM;
    }
}

static void BattleScenarioMain_UpdateCursor(BattleScenarioWork *work, int page, int cursor) {
    BattleScenarioGraphic_UpdateCursor(work, work->flags & BATTLE_SCENARIO_FLAG_KEYS ? TRUE : FALSE, page, cursor);
}

// Opens the script on the page of the scene being filmed
static void BattleScenarioMain_InitScriptPage(BattleScenarioWork *work) {
    work->scriptPage = (work->param->scene - 1) / SCRIPT_PAGE_LINES;
    if (work->scriptPage < 0 || work->param->scene > work->scriptLines) {
        work->scriptPage = 0;
    }
}

static BOOL BattleScenarioMain_IsCloseRequested(BattleScenarioWork *work) {
    BOOL requested = FALSE;

    if (work->param->close == 1) {
        requested = TRUE;
    }
    return requested;
}

static void BattleScenarioMain_AfterPage(BattleScenarioWork *work) {
}

static void BattleScenarioMain_LoadBG(BattleScenarioWork *work) {
    BattleScenarioGraphic_LoadBG(work);
}
