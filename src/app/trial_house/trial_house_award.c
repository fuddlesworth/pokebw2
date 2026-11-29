#include "types.h"
#include "app/trial_house/trial_house_award.h"
#include "app/trial_house/trial_house_award_graphic.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/script_text_banks.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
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
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "pml/pml_pokemon_icon.h"
#include "system/battle/battle_examination.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/script/global_10440.h"

// The Trial House's results screen: the rank that the points of a challenge earn, the points, the kind of battle and
// the team's Pokémon, with a jingle for the rank. A, B or a touch closes it. Named after the ROM's "th_award_graphic.c"
// (the other file of the overlay is th_award_graphic.c)

// The BGs: the main screen's frame, backdrop and text, and the sub screen's C-Gear
enum {
    BG_FRAME = 1,
    BG_BACKDROP,
    BG_TEXT,
    BG_SUB_C_GEAR,
};

enum {
    WINDOW_BATTLE_KIND = 1,
    WINDOW_POINTS,
    WINDOW_RANK,
    WINDOW_COUNT,
};

#define ICON_COUNT 4
#define RANK_COUNT 7
// The rank index of a challenge that has no result
#define RANK_NONE 7

// The steps of the process
enum {
    STEP_START,
    STEP_WAIT_FADE_IN,
    STEP_WAIT_JINGLE,
    STEP_WAIT_INPUT,
    STEP_WAIT_FADE_OUT,
    STEP_END,
};

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} TrialHouseAwardBGSetup;

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
    u8 fromEnd;
} TrialHouseAwardWindowSetup;

typedef struct {
    u32 messageId;
    u8 iconCount;
    u8 unk5;
    u16 rank;
    u32 bgm;
} TrialHouseAwardRankInfo;

typedef struct {
    u32 chars;
    u32 palette;
    u32 cellAnims;
} TrialHouseAwardIconResource;

typedef struct {
    u16 heapId;
    TrialHouseAwardParam *param;
    TrialHouseAwardGraphic *graphic;
    Font *font;
    PrintQueue *printQueue;
    TCB *vblankTask;
    u8 iconCount;
    TrialHouseAwardIconResource icons[ICON_COUNT];
    CellActor *iconActors[ICON_COUNT];
    MessageData *messageData;
    BmpWindow *windows[WINDOW_COUNT];
    BOOL printed[WINDOW_COUNT];
    BOOL transferred;
    u8 rankIconCount;
    u32 rankChars;
    u32 rankPalette;
    u32 rankCellAnims;
    CellActor *rankActors[RANK_COUNT];
    u32 rankIdx;
} TrialHouseAwardWork;

static BOOL TrialHouseAward_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL TrialHouseAward_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL TrialHouseAward_Main(GameProc *proc, u32 *state, void *param, void *work);
static void TrialHouseAward_VBlank(TCB *tcb, void *data);
static void TrialHouseAward_LoadGraphics(TrialHouseAwardWork *work);
static void TrialHouseAward_Unused(TrialHouseAwardWork *work);
static void TrialHouseAward_InitIcons(TrialHouseAwardWork *work);
static void TrialHouseAward_FreeIcons(TrialHouseAwardWork *work);
static void TrialHouseAward_InitRankIcons(TrialHouseAwardWork *work);
static void TrialHouseAward_FreeRankIcons(TrialHouseAwardWork *work);
static void TrialHouseAward_InitText(TrialHouseAwardWork *work);
static void TrialHouseAward_FreeText(TrialHouseAwardWork *work);
static void TrialHouseAward_TransferPrinted(TrialHouseAwardWork *work);
static u32 TrialHouseAward_GetRankIdx(u16 points);

static inline TrialHouseRecord *TrialHouseAward_GetRecord(TrialHouseAwardParam *param) {
    TrialHouseRecord *record;

    if (param->downloaded) {
        record = &param->save->records[1];
    } else {
        record = &param->save->records[0];
    }
    return record;
}

static const u8 sTrialHouseAwardTextY[4] = { 0, 0, 0, 0 };

static const CellActorPosition sTrialHouseAwardIconPositionsSingle[4] = { { 0x58, 0x98 },
                                                                          { 0x80, 0x98 },
                                                                          { 0xa8, 0x98 } };

static const CellActorPosition sTrialHouseAwardIconPositionsDouble[4] = {
    { 0x50, 0x98 }, { 0x70, 0x98 }, { 0x90, 0x98 }, { 0xb0, 0x98 }
};

static const CellActorPosition sTrialHouseAwardRankIconPositions[RANK_COUNT] = {
    { 0x30, 0x72 }, { 0x45, 0x6b }, { 0x5c, 0x67 }, { 0x74, 0x65 }, { 0x8c, 0x67 }, { 0xa3, 0x6b }, { 0xb8, 0x72 },
};

static const TrialHouseAwardWindowSetup sTrialHouseAwardWindowSetups[WINDOW_COUNT] = {
    { BG_TEXT, 0, 0, 1, 1, 2, 0 },
    { BG_TEXT, 1, 4, 30, 2, 2, 0 },
    { BG_TEXT, 4, 8, 24, 2, 2, 0 },
    { BG_TEXT, 4, 14, 24, 2, 2, 0 },
};

static const TrialHouseAwardBGSetup sTrialHouseAwardSubBGSetups[1] = {
    { BG_SUB_C_GEAR,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x8000), GX_BG_CHARBASE(0x0000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

const GameProcFunctions TRIAL_HOUSE_AWARD_PROC_FUNCTIONS = { TrialHouseAward_Init, TrialHouseAward_Main,
                                                             TrialHouseAward_Exit };

// From the best rank down, the text, the number of icons, the points' rank and the jingle
static const TrialHouseAwardRankInfo sTrialHouseAwardRankInfos[RANK_COUNT] = {
    { Global10440_Text_MasterRank, 7, 0, 6, SEQ_ME_HYOUKA6 },
    { Global10440_Text_EliteRank, 6, 0, 5, SEQ_ME_HYOUKA5 },
    { Global10440_Text_HyperRank, 5, 0, 4, SEQ_ME_HYOUKA4 },
    { Global10440_Text_SuperRank, 4, 0, 3, SEQ_ME_HYOUKA3 },
    { Global10440_Text_NormalRank, 3, 0, 2, SEQ_ME_HYOUKA2 },
    { Global10440_Text_NoviceRank, 2, 0, 1, SEQ_ME_HYOUKA1 },
    { Global10440_Text_BeginnerRank, 1, 0, 0, SEQ_ME_HYOUKA1 },
};

static BOOL TrialHouseAward_Init(GameProc *proc, u32 *state, void *param, void *data) {
    TrialHouseAwardWork *work;
    TrialHouseRecord *record;
    ArcTool *arc;
    HeapID heapId;
    u32 palette;
    int i;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_AWARD, 0x50000);
    work = GFL_ProcInitSubsystem(proc, sizeof(TrialHouseAwardWork), HEAPID_AWARD);
    MI_CpuFill8(work, 0, sizeof(TrialHouseAwardWork));
    work->heapId = HEAPID_AWARD;
    work->param = param;
    work->graphic = TrialHouseAwardGraphic_Create(1, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, 0, work->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    GFL_BGSystemSetBGPriority(BG_FRAME, 2);
    GFL_BGSystemSetBGPriority(BG_BACKDROP, 1);
    GFL_BGSystemSetBGPriority(BG_TEXT, 0);
    work->vblankTask = GFL_VBlankTCBAdd(TrialHouseAward_VBlank, work, 1);
    record = TrialHouseAward_GetRecord(work->param);
    if (record->valid == 0) {
        work->rankIdx = RANK_NONE;
    } else {
        work->rankIdx = TrialHouseAward_GetRankIdx(record->points);
    }
    TrialHouseAward_LoadGraphics(work);
    TrialHouseAward_InitIcons(work);
    TrialHouseAward_InitRankIcons(work);
    TrialHouseAward_InitText(work);
    G2S_BlendNone();
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_DispOn();
    GFL_BGSystemDisableAllB();
    GXS_SetGraphicsMode(GX_BGMODE_0);
    GFL_BGSystemDisableBGsB();
    for (i = 0; i < NELEMS(sTrialHouseAwardSubBGSetups); i++) {
        GFL_BGSystemCreateBG(sTrialHouseAwardSubBGSetups[i].bg, &sTrialHouseAwardSubBGSetups[i].setup,
                             sTrialHouseAwardSubBGSetups[i].mode);
        GFL_BGSystemClearBG(sTrialHouseAwardSubBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sTrialHouseAwardSubBGSetups[i].bg, sTrialHouseAwardSubBGSetups[i].enabled);
    }
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    heapId = work->heapId;
    palette = TRUE;
    if (work->param->gender != GENDER_FEMALE) {
        palette = FALSE;
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_C_GEAR, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, palette, PALTYPE_SUB_BG, 0, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 2, BG_SUB_C_GEAR, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 3, BG_SUB_C_GEAR, 0, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadScript(BG_SUB_C_GEAR);
    GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 16, 0);
    GFL_NetSetIconScreen(FALSE, work->heapId);
    if (work->param->playJingle && work->rankIdx != RANK_NONE) {
        GFL_SoundBGMFadeOut(6);
    }
    return TRUE;
}

static BOOL TrialHouseAward_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    TrialHouseAwardWork *work = data;
    int i;

    for (i = 0; i < NELEMS(sTrialHouseAwardSubBGSetups); i++) {
        GFL_BGSystemReleaseBG(sTrialHouseAwardSubBGSetups[i].bg);
    }
    G2S_BlendNone();
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    TrialHouseAward_FreeText(work);
    TrialHouseAward_FreeRankIcons(work);
    TrialHouseAward_FreeIcons(work);
    TrialHouseAward_Unused(work);
    GFL_TCBRemove(work->vblankTask);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->font);
    TrialHouseAwardGraphic_Free(work->graphic);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_AWARD);
    return TRUE;
}

static BOOL TrialHouseAward_Main(GameProc *proc, u32 *state, void *param, void *data) {
    TrialHouseAwardWork *work = data;
    BOOL done;
    u32 x;
    u32 y;
    u8 i;

    switch (*state) {
    case STEP_START:
        done = TRUE;
        if (work->param->playJingle && work->rankIdx != RANK_NONE) {
            if (GFL_SoundBGMIsFading()) {
                done = FALSE;
            } else {
                GFL_SoundBGMSetPaused(TRUE);
                GFL_SoundBGMPush();
                GFL_SoundBGMPlay(sTrialHouseAwardRankInfos[work->rankIdx].bgm, SND_CHANNEL_MASK_ALL);
            }
        }
        if (done) {
            GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
            *state = STEP_WAIT_FADE_IN;
        }
        break;
    case STEP_WAIT_FADE_IN:
        if (!GFL_FadeIsRunning()) {
            if (work->param->playJingle && work->rankIdx != RANK_NONE) {
                *state = STEP_WAIT_JINGLE;
            } else {
                *state = STEP_WAIT_INPUT;
            }
        }
        break;
    case STEP_WAIT_JINGLE:
        if (!GFL_SoundBGMIsPlaying()) {
            GFL_SoundBGMPop();
            GFL_SoundBGMSetPaused(FALSE);
            GFL_SoundBGMFadeIn(6);
            *state = STEP_WAIT_INPUT;
        }
        break;
    case STEP_WAIT_INPUT:
        done = FALSE;
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            GCTX_HIDSetUsingTouch(FALSE);
            done = TRUE;
        } else if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
            done = TRUE;
            GCTX_HIDSetUsingTouch(TRUE);
        }
        if (done) {
            *state = STEP_WAIT_FADE_OUT;
            GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 0);
        }
        break;
    case STEP_WAIT_FADE_OUT:
        if (!GFL_FadeIsRunning()) {
            *state = STEP_END;
        }
        break;
    case STEP_END:
        return TRUE;
    }
    if (PrintQueue_Main(work->printQueue) && !work->transferred) {
        for (i = 1; i < WINDOW_COUNT; i++) {
            BmpWindow_Transfer(work->windows[i]);
        }
        work->transferred = TRUE;
    }
    TrialHouseAward_TransferPrinted(work);
    TrialHouseAwardGraphic_Update(work->graphic);
    return FALSE;
}

static void TrialHouseAward_VBlank(TCB *tcb, void *data) {
}

static void TrialHouseAward_LoadGraphics(TrialHouseAwardWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_TH_AWARD, work->heapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_MAIN_BG, 0, 0x40, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 2, BG_BACKDROP, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 4, BG_BACKDROP, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 5, BG_FRAME, 0, 0, FALSE, work->heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadScript(BG_BACKDROP);
    GFL_BGSystemLoadScript(BG_FRAME);
}

static void TrialHouseAward_Unused(TrialHouseAwardWork *work) {
}

// The icons of the team's Pokémon
static void TrialHouseAward_InitIcons(TrialHouseAwardWork *work) {
    TrialHouseRecord *record;
    const CellActorPosition *positions;
    ArcTool *arc;
    CellActorSetup setup;
    u32 species;
    u32 form;
    u32 sex;
    u8 i;

    work->iconCount = 0;
    record = TrialHouseAward_GetRecord(work->param);
    if (record->valid == 0) {
        return;
    }
    if (record->isDouble == 0) {
        work->iconCount = 3;
        positions = sTrialHouseAwardIconPositionsSingle;
    } else {
        work->iconCount = 4;
        positions = sTrialHouseAwardIconPositionsDouble;
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, work->heapId);
    for (i = 0; i < work->iconCount; i++) {
        species = record->pokemon[i].species;
        form = record->pokemon[i].form;
        sex = record->pokemon[i].sex;
        if (i == 0) {
            work->icons[i].palette =
                CellActorSystem_LoadPlttEx(arc, PokemonIcon_GetPaletteFile(), 0, 0x20, work->heapId);
        }
        work->icons[i].chars = CellActorSystem_LoadChars(arc, PokemonParty_GetIconIndex(species, form, sex, FALSE),
                                                         FALSE, 0, work->heapId);
        work->icons[i].cellAnims = CellActorSystem_LoadCellAnims(arc, PokemonIcon_GetCellFile_Main(),
                                                                 getOBJTileMapping_MainEng(), work->heapId);
        MI_CpuFill8(&setup, 0, sizeof(setup));
        setup.x = positions[i].x;
        setup.y = positions[i].y;
        work->iconActors[i] =
            CellActor_Create(TrialHouseAwardGraphic_GetCellActorUnit(work->graphic), work->icons[i].chars,
                             work->icons[0].palette, work->icons[i].cellAnims, &setup, 0, work->heapId);
        CellActor_SetSequence(work->iconActors[i], 1);
        CellActor_SetAutoAnim(work->iconActors[i], FALSE);
        CellActor_SetPalette(work->iconActors[i], PokemonIcon_GetPalette(species, form, sex, FALSE), 0);
    }
    GFL_ArcToolFree(arc);
}

static void TrialHouseAward_FreeIcons(TrialHouseAwardWork *work) {
    u8 i;

    for (i = 0; i < work->iconCount; i++) {
        CellActor_Delete(work->iconActors[i]);
        CellActorSystem_FreeCellAnims(work->icons[i].cellAnims);
        CellActorSystem_FreeChars(work->icons[i].chars);
        if (i == 0) {
            CellActorSystem_FreePltt(work->icons[i].palette);
        }
    }
}

// The row of icons that stand for the rank
static void TrialHouseAward_InitRankIcons(TrialHouseAwardWork *work) {
    ArcTool *arc;
    CellActorSetup setup;
    u8 i;

    work->rankIconCount = 0;
    if (work->rankIdx == RANK_NONE) {
        return;
    }
    work->rankIconCount = sTrialHouseAwardRankInfos[work->rankIdx].iconCount;
    if (work->rankIconCount == 0) {
        return;
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_TH_AWARD, work->heapId);
    work->rankPalette = CellActorSystem_LoadPlttRange(arc, 1, 0, 0, 0, 1, work->heapId);
    work->rankChars = CellActorSystem_LoadChars(arc, 3, FALSE, 0, work->heapId);
    work->rankCellAnims = CellActorSystem_LoadCellAnims(arc, 6, 7, work->heapId);
    GFL_ArcToolFree(arc);
    MI_CpuFill8(&setup, 0, sizeof(setup));
    for (i = 0; i < work->rankIconCount; i++) {
        setup.x = sTrialHouseAwardRankIconPositions[i].x;
        setup.y = sTrialHouseAwardRankIconPositions[i].y;
        work->rankActors[i] = CellActor_Create(TrialHouseAwardGraphic_GetCellActorUnit(work->graphic), work->rankChars,
                                               work->rankPalette, work->rankCellAnims, &setup, 0, work->heapId);
        CellActor_SetSequence(work->rankActors[i], 0);
        CellActor_SetAutoAnim(work->rankActors[i], TRUE);
    }
}

static void TrialHouseAward_FreeRankIcons(TrialHouseAwardWork *work) {
    u8 i;

    if (work->rankIconCount != 0) {
        for (i = 0; i < work->rankIconCount; i++) {
            CellActor_Delete(work->rankActors[i]);
        }
        CellActorSystem_FreeCellAnims(work->rankCellAnims);
        CellActorSystem_FreeChars(work->rankChars);
        CellActorSystem_FreePltt(work->rankPalette);
    }
}

static void TrialHouseAward_InitText(TrialHouseAwardWork *work) {
    TrialHouseRecord *record;
    const u16 *name;
    StringBuf *kind;
    StringBuf *label;
    WordSet *wordSet;
    StringBuf *format;
    StringBuf *pointsLabel;
    StringBuf *pointsText;
    StringBuf *rank;
    u16 kindWidth;
    u16 pointsWidth;
    u16 labelWidth;
    u16 totalWidth;
    u16 windowWidth;
    u32 points;
    u16 x;
    u16 labelX;
    u8 i;

    work->messageData = NULL;
    for (i = 0; i < WINDOW_COUNT; i++) {
        work->windows[i] = NULL;
        work->printed[i] = FALSE;
    }
    work->printed[0] = TRUE;
    work->transferred = FALSE;
    if (work->param->downloaded) {
        record = &work->param->save->records[1];
        name = (const u16 *)work->param->save->examinationName;
    } else {
        record = &work->param->save->records[0];
    }
    if (record->valid == 0) {
        return;
    }
    GFL_G2DIOLoadNCLR(ARCID_FONT, 5, PALTYPE_MAIN_BG, 0, 0x40, 0x20, work->heapId);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_GLOBAL_10440, work->heapId);
    for (i = 0; i < WINDOW_COUNT; i++) {
        work->windows[i] = BmpWindow_CreateDynamic(
            sTrialHouseAwardWindowSetups[i].bg, sTrialHouseAwardWindowSetups[i].x, sTrialHouseAwardWindowSetups[i].y,
            sTrialHouseAwardWindowSetups[i].width, sTrialHouseAwardWindowSetups[i].height,
            sTrialHouseAwardWindowSetups[i].palette, sTrialHouseAwardWindowSetups[i].fromEnd);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[i]), 0);
        BmpWindow_FlushChar(work->windows[i]);
    }

    // The kind of battle, or the name of the downloaded challenge, and "Test Result", centered together
    if (work->param->downloaded) {
        kind = GFL_StringBufCreate(17, work->heapId);
        GFL_StringBufLoadFixedString(kind, name, 17);
    } else {
        u32 messageId = Global10440_Text_SingleBattle;

        if (record->isDouble != 0) {
            messageId = Global10440_Text_DoubleBattle;
        }
        kind = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);
    }
    label = GFL_MessageDataLoadStringBufferNew(work->messageData, Global10440_Text_TestResult);
    x = 0;
    kindWidth = GFL_FontGetBlockWidth(kind, work->font, 0);
    labelWidth = GFL_FontGetBlockWidth(label, work->font, 0);
    totalWidth = kindWidth + 8 + labelWidth;
    windowWidth = GFL_BitmapGetWidth(BmpWindow_GetBitmap(work->windows[WINDOW_BATTLE_KIND]));
    if (windowWidth >= totalWidth) {
        x = (windowWidth - totalWidth) / 2;
    }
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(work->windows[WINDOW_BATTLE_KIND]), x,
                          sTrialHouseAwardTextY[WINDOW_BATTLE_KIND], kind, work->font, PRINT_COLOR(1, 2, 0));
    labelX = x + kindWidth + 8;
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(work->windows[WINDOW_BATTLE_KIND]), labelX,
                          sTrialHouseAwardTextY[WINDOW_BATTLE_KIND], label, work->font, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(label);
    GFL_StringBufFree(kind);

    // The points
    points = record->points;
    if (points > 9999) {
        points = 9999;
    }
    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    format = GFL_MessageDataLoadStringBufferNew(work->messageData, Global10440_Text_Empty);
    pointsText = GFL_StringBufCreate(5, work->heapId);
    x = 0;
    WordSetNumber(wordSet, 0, (u16)points, 4, 0, 1);
    GFL_WordSetFormatStringBuffer(wordSet, pointsText, format);
    pointsLabel = GFL_MessageDataLoadStringBufferNew(work->messageData, Global10440_Text_Points);
    pointsWidth = GFL_FontGetBlockWidth(pointsText, work->font, 0);
    labelWidth = GFL_FontGetBlockWidth(pointsLabel, work->font, 0);
    totalWidth = pointsWidth + 8 + labelWidth;
    windowWidth = GFL_BitmapGetWidth(BmpWindow_GetBitmap(work->windows[WINDOW_POINTS]));
    if (windowWidth >= totalWidth) {
        x = (windowWidth - totalWidth) / 2;
    }
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(work->windows[WINDOW_POINTS]), x,
                          sTrialHouseAwardTextY[WINDOW_POINTS], pointsText, work->font, PRINT_COLOR(1, 2, 0));
    labelX = x + pointsWidth + 8;
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(work->windows[WINDOW_POINTS]), labelX,
                          sTrialHouseAwardTextY[WINDOW_POINTS], pointsLabel, work->font, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(pointsLabel);
    GFL_StringBufFree(pointsText);
    GFL_StringBufFree(format);
    GFL_WordSetSystemFree(wordSet);

    // The rank, centered
    rank = GFL_MessageDataLoadStringBufferNew(
        work->messageData, sTrialHouseAwardRankInfos[TrialHouseAward_GetRankIdx(record->points)].messageId);
    totalWidth = GFL_FontGetBlockWidth(rank, work->font, 0);
    windowWidth = GFL_BitmapGetWidth(BmpWindow_GetBitmap(work->windows[WINDOW_RANK]));
    x = (windowWidth - totalWidth) / 2;
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(work->windows[WINDOW_RANK]), x,
                          sTrialHouseAwardTextY[WINDOW_RANK], rank, work->font, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(rank);

    for (i = 1; i < WINDOW_COUNT; i++) {
        BmpWindow_Transfer(work->windows[i]);
    }
    TrialHouseAward_TransferPrinted(work);
}

static void TrialHouseAward_FreeText(TrialHouseAwardWork *work) {
    u8 i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        if (work->windows[i] != NULL) {
            BmpWindow_Free(work->windows[i]);
        }
    }
    if (work->messageData != NULL) {
        GFL_MessageDataFree(work->messageData);
    }
}

// Sends the windows that have finished printing to the screen
static void TrialHouseAward_TransferPrinted(TrialHouseAwardWork *work) {
    u8 i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        if (!work->printed[i] && !PrintQueue_IsBitmapPending(work->printQueue, BmpWindow_GetBitmap(work->windows[i]))) {
            BmpWindow_Transfer(work->windows[i]);
            work->printed[i] = TRUE;
        }
    }
}

// The rank of a challenge's points, as an index of sTrialHouseAwardRankInfos
static u32 TrialHouseAward_GetRankIdx(u16 points) {
    u32 rank;
    u8 i;

    if (points >= 6000) {
        rank = 6;
    } else if (points >= 5000) {
        rank = 5;
    } else if (points >= 4000) {
        rank = 4;
    } else if (points >= 3000) {
        rank = 3;
    } else if (points >= 2000) {
        rank = 2;
    } else if (points >= 1000) {
        rank = 1;
    } else {
        rank = 0;
    }
    for (i = 0; i < RANK_COUNT; i++) {
        if (rank == sTrialHouseAwardRankInfos[i].rank) {
            return i;
        }
    }
    return 0;
}
