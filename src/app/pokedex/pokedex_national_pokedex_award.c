// The ROM names this file zenkoku_zukan_award.c.
#include "types.h"
#include "app/pokedex/pokedex_award.h"
#include "app/pokedex/pokedex_national_pokedex_award.h"
#include "app/pokedex/pokedex_national_pokedex_award_graphic.h"
#include "constants/arc.h"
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
#include "system/game/game_config.h"
#include "system/game/game_data.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_trainer_data.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/script/title.h"

// The national Pokédex diploma: the certificate for completing the national Pokédex. It prints the player's name and
// the text on the top screen, slides a ribbon in and plays a jingle, and A, B or a touch closes it.
// Named after the ROM's "zenkoku_zukan_award.c" (the other file of the overlay is national_pokedex_award_graphic.c)

#define BG_MAIN_BACKDROP 2
#define BG_MAIN_DIPLOMA 1
#define BG_SUB_C_GEAR 4

enum {
    WINDOW_PLAYER_NAME = 2,
    WINDOW_CERTIFIES,
    WINDOW_STAFF,
    WINDOW_COUNT,
};

// The steps of the process
enum {
    STEP_WAIT_TEXT,
    STEP_WAIT_FADE_IN,
    STEP_WAIT_SLIDE,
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
} NationalPokedexAwardBGSetup;

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
    u8 fromEnd;
    u8 unk7;
    u8 unk8;
} NationalPokedexAwardWindowSetup;

typedef struct {
    u8 x;
    u8 y;
    u8 unk2;
    u8 unk3;
} NationalPokedexAwardWindowPosition;

typedef struct {
    u16 heapId;
    PokedexAwardParam *param;
    NationalPokedexAwardGraphic *graphic;
    Font *font;
    PrintQueue *printQueue;
    TCB *vblankTask;
    MessageData *messageData;
    BmpWindow *windows[WINDOW_COUNT];
    BOOL printed[WINDOW_COUNT];
    u8 slideWait;
    u32 chars;
    u32 palette;
    u32 cellAnims;
    CellActor *ribbon;
} NationalPokedexAwardWork;

static BOOL NationalPokedexAward_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL NationalPokedexAward_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL NationalPokedexAward_Main(GameProc *proc, u32 *state, void *param, void *work);
static void NationalPokedexAward_VBlank(TCB *tcb, void *data);
static void NationalPokedexAward_LoadGraphics(NationalPokedexAwardWork *work);
static void NationalPokedexAward_Unused(NationalPokedexAwardWork *work);
static void NationalPokedexAward_InitText(NationalPokedexAwardWork *work);
static void NationalPokedexAward_FreeText(NationalPokedexAwardWork *work);
static void NationalPokedexAward_TransferPrinted(NationalPokedexAwardWork *work);
static BOOL NationalPokedexAward_IsAllPrinted(NationalPokedexAwardWork *work);
static void NationalPokedexAward_InitBackdrop(NationalPokedexAwardWork *work);
static void NationalPokedexAward_InitRibbon(NationalPokedexAwardWork *work);
static void NationalPokedexAward_FreeRibbon(NationalPokedexAwardWork *work);
static void NationalPokedexAward_StartSlide(NationalPokedexAwardWork *work);
static void NationalPokedexAward_UpdateSlide(NationalPokedexAwardWork *work);
static BOOL NationalPokedexAward_IsSlideDone(NationalPokedexAwardWork *work);

static const CellActorSetup sNationalPokedexAwardRibbonSetup[1] = { { 18, 17, 0, 0, 1 } };

static const NationalPokedexAwardBGSetup sNationalPokedexAwardSubBGSetups[1] = {
    { BG_SUB_C_GEAR,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x8000), GX_BG_CHARBASE(0x0000), 0x8000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

static const NationalPokedexAwardWindowSetup sNationalPokedexAwardWindowSetups[WINDOW_COUNT] = {
    { BG_MAIN_BACKDROP, 0, 0, 1, 1, 15, 0, 0, 0 },   { BG_MAIN_BACKDROP, 0, 24, 1, 1, 15, 0, 0, 0 },
    { BG_MAIN_BACKDROP, 7, 4, 20, 3, 15, 0, 0, 0 },  { BG_MAIN_BACKDROP, 7, 8, 20, 9, 15, 0, 0, 0 },
    { BG_MAIN_BACKDROP, 6, 17, 20, 5, 15, 0, 0, 0 },
};

// Where the windows go when the text is in kanji (the Japanese version's setting)
static const NationalPokedexAwardWindowPosition sNationalPokedexAwardKanjiWindowPositions[WINDOW_COUNT] = {
    { 0, 0, 0, 0 }, { 0, 24, 0, 0 }, { 7, 4, 0, 0 }, { 6, 8, 0, 0 }, { 6, 17, 0, 0 },
};

const GameProcFunctions NATIONAL_POKEDEX_AWARD_PROC_FUNCTIONS = { NationalPokedexAward_Init, NationalPokedexAward_Main,
                                                                  NationalPokedexAward_Exit };

static BOOL NationalPokedexAward_Init(GameProc *proc, u32 *state, void *param, void *data) {
    NationalPokedexAwardWork *work;
    PlayerInfo *playerInfo;
    ArcTool *arc;
    HeapID heapId;
    u32 palette;
    int i;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_AWARD, 0x30000);
    work = GFL_ProcInitSubsystem(proc, sizeof(NationalPokedexAwardWork), HEAPID_AWARD);
    MI_CpuFill8(work, 0, sizeof(NationalPokedexAwardWork));
    work->heapId = HEAPID_AWARD;
    work->param = param;
    work->graphic = NationalPokedexAwardGraphic_Create(1, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, 0, work->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    GFL_BGSystemSetBGPriority(1, 1);
    GFL_BGSystemSetBGPriority(2, 0);
    work->vblankTask = GFL_VBlankTCBAdd(NationalPokedexAward_VBlank, work, 1);
    NationalPokedexAward_LoadGraphics(work);
    NationalPokedexAward_InitText(work);
    NationalPokedexAward_InitBackdrop(work);
    NationalPokedexAward_InitRibbon(work);
    playerInfo = GetGameDataPlayerInfo(work->param->gameData);
    G2S_BlendNone();
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_DispOn();
    GFL_BGSystemDisableAllB();
    GXS_SetGraphicsMode(GX_BGMODE_0);
    GFL_BGSystemDisableBGsB();
    for (i = 0; i < NELEMS(sNationalPokedexAwardSubBGSetups); i++) {
        GFL_BGSystemCreateBG(sNationalPokedexAwardSubBGSetups[i].bg, &sNationalPokedexAwardSubBGSetups[i].setup,
                             sNationalPokedexAwardSubBGSetups[i].mode);
        GFL_BGSystemClearBG(sNationalPokedexAwardSubBGSetups[i].bg);
        GFL_BGSystemSetBGEnabled(sNationalPokedexAwardSubBGSetups[i].bg, sNationalPokedexAwardSubBGSetups[i].enabled);
    }
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    heapId = work->heapId;
    palette = TRUE;
    if (playerInfo->gender != GENDER_FEMALE) {
        palette = FALSE;
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_C_GEAR, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, palette, PALTYPE_SUB_BG, 0, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 2, BG_SUB_C_GEAR, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 3, BG_SUB_C_GEAR, 0, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadScript(BG_SUB_C_GEAR);
    NationalPokedexAward_StartSlide(work);
    GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 16, 0);
    GFL_NetSetIconScreen(FALSE, work->heapId);
    if (work->param->skipIntro == 0) {
        GFL_SoundBGMFadeOut(6);
    }
    return TRUE;
}

static BOOL NationalPokedexAward_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    NationalPokedexAwardWork *work = data;
    int i;

    for (i = 0; i < NELEMS(sNationalPokedexAwardSubBGSetups); i++) {
        GFL_BGSystemReleaseBG(sNationalPokedexAwardSubBGSetups[i].bg);
    }
    G2S_BlendNone();
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    NationalPokedexAward_FreeRibbon(work);
    NationalPokedexAward_FreeText(work);
    NationalPokedexAward_Unused(work);
    GFL_TCBRemove(work->vblankTask);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->font);
    NationalPokedexAwardGraphic_Free(work->graphic);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_AWARD);
    return TRUE;
}

static BOOL NationalPokedexAward_Main(GameProc *proc, u32 *state, void *param, void *data) {
    NationalPokedexAwardWork *work = data;
    BOOL done;
    u32 x;
    u32 y;

    switch (*state) {
    case STEP_WAIT_TEXT:
        done = TRUE;
        if (!NationalPokedexAward_IsAllPrinted(work)) {
            done = FALSE;
        }
        if (done && work->param->skipIntro == 0) {
            if (GFL_SoundBGMIsFading()) {
                done = FALSE;
            } else {
                GFL_SoundBGMSetPaused(TRUE);
                GFL_SoundBGMPush();
                GFL_SoundBGMPlay(SEQ_ME_HYOUKA6, SND_CHANNEL_MASK_ALL);
            }
        }
        if (done) {
            GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
            *state = STEP_WAIT_FADE_IN;
        }
        break;
    case STEP_WAIT_FADE_IN:
        if (!GFL_FadeIsRunning()) {
            if (work->param->skipIntro != 0) {
                *state = STEP_WAIT_INPUT;
            } else {
                *state = STEP_WAIT_SLIDE;
            }
        }
        break;
    case STEP_WAIT_SLIDE:
        if (NationalPokedexAward_IsSlideDone(work)) {
            *state = STEP_WAIT_JINGLE;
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
    PrintQueue_Main(work->printQueue);
    NationalPokedexAward_TransferPrinted(work);
    if ((s32)*state >= STEP_WAIT_FADE_IN && (s32)*state <= STEP_WAIT_FADE_OUT) {
        NationalPokedexAward_UpdateSlide(work);
    }
    NationalPokedexAwardGraphic_Update(work->graphic);
    return FALSE;
}

static void NationalPokedexAward_VBlank(TCB *tcb, void *data) {
}

static void NationalPokedexAward_LoadGraphics(NationalPokedexAwardWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_AWARD, work->heapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, 2, PALTYPE_MAIN_BG, 0, 0x1e0, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 5, BG_MAIN_DIPLOMA, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 7, BG_MAIN_DIPLOMA, 0, 0, FALSE, work->heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadScript(BG_MAIN_DIPLOMA);
}

static void NationalPokedexAward_Unused(NationalPokedexAwardWork *work) {
}

static void NationalPokedexAward_InitText(NationalPokedexAwardWork *work) {
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(work->param->gameData);
    u32 kanji = Config_GetKanji((Config *)getTrainerDataBlkAddress(GameData_GetSaveControl(work->param->gameData)));
    StringBuf *stringBuffer;
    StringBuf *certifies;
    StringBuf *staff;
    WordSet *wordSet;
    StringBuf *format;
    u16 textWidth;
    u16 windowWidth;
    s16 x;
    u8 i;

    work->messageData = NULL;
    for (i = 0; i < WINDOW_COUNT; i++) {
        work->windows[i] = NULL;
        work->printed[i] = FALSE;
    }
    work->printed[0] = TRUE;
    work->printed[1] = TRUE;
    GFL_G2DIOLoadNCLR(ARCID_FONT, 5, PALTYPE_MAIN_BG, 0, 0x1e0, 0x20, work->heapId);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_TITLE, work->heapId);
    for (i = 0; i < WINDOW_COUNT; i++) {
        const NationalPokedexAwardWindowSetup *setup = &sNationalPokedexAwardWindowSetups[i];

        work->windows[i] = BmpWindow_CreateDynamic(setup->bg, setup->x, setup->y, setup->width, setup->height,
                                                   setup->palette, setup->fromEnd);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[i]), 0);
        BmpWindow_FlushChar(work->windows[i]);
    }
    if (kanji == 1) {
        for (i = 0; i < WINDOW_COUNT; i++) {
            BmpWindow_SetPositionX(work->windows[i], sNationalPokedexAwardKanjiWindowPositions[i].x);
            BmpWindow_SetPositionY(work->windows[i], sNationalPokedexAwardKanjiWindowPositions[i].y);
        }
    }

    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    format = GFL_MessageDataLoadStringBufferNew(work->messageData, ScriptTitle_Text_Player_2);
    stringBuffer = GFL_StringBufCreate(32, work->heapId);
    x = 0;
    copyVarForText(wordSet, 0, playerInfo);
    GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, format);
    GFL_FontGetBlockWidth(stringBuffer, work->font, 0);
    GFL_BitmapGetWidth(BmpWindow_GetBitmap(work->windows[WINDOW_PLAYER_NAME]));
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(work->windows[WINDOW_PLAYER_NAME]), 0, 0, stringBuffer,
                          work->font, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(stringBuffer);
    GFL_StringBufFree(format);
    GFL_WordSetSystemFree(wordSet);

    certifies =
        GFL_MessageDataLoadStringBufferNew(work->messageData, ScriptTitle_Text_DocumentCertifiesHaveSuccessfully);
    textWidth = GFL_FontGetBlockWidth(certifies, work->font, 0);
    windowWidth = GFL_BitmapGetWidth(BmpWindow_GetBitmap(work->windows[WINDOW_CERTIFIES]));
    if (windowWidth >= textWidth && kanji == 1) {
        x = (windowWidth - textWidth) / 2;
    }
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(work->windows[WINDOW_CERTIFIES]), x, 0, certifies,
                          work->font, PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(certifies);

    staff = GFL_MessageDataLoadStringBufferNew(work->messageData, ScriptTitle_Text_GameFreakAllStaff_2);
    GFL_FontGetBlockWidth(staff, work->font, 0);
    GFL_BitmapGetWidth(BmpWindow_GetBitmap(work->windows[WINDOW_STAFF]));
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(work->windows[WINDOW_STAFF]), 0, 0, staff, work->font,
                          PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(staff);

    for (i = 1; i < WINDOW_COUNT; i++) {
        BmpWindow_Transfer(work->windows[i]);
    }
    NationalPokedexAward_TransferPrinted(work);
}

static void NationalPokedexAward_FreeText(NationalPokedexAwardWork *work) {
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
static void NationalPokedexAward_TransferPrinted(NationalPokedexAwardWork *work) {
    u8 i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        if (!work->printed[i] && !PrintQueue_IsBitmapPending(work->printQueue, BmpWindow_GetBitmap(work->windows[i]))) {
            BmpWindow_Transfer(work->windows[i]);
            work->printed[i] = TRUE;
        }
    }
}

static BOOL NationalPokedexAward_IsAllPrinted(NationalPokedexAwardWork *work) {
    u8 i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        if (!work->printed[i]) {
            return FALSE;
        }
    }
    return TRUE;
}

// Fills the BG behind the diploma's text with one color
static void NationalPokedexAward_InitBackdrop(NationalPokedexAwardWork *work) {
    u16 *palette = GFL_HeapAllocate(work->heapId, 0x20, TRUE, "zenkoku_zukan_award.c", 987);
    u16 *screen;
    u16 entry;
    u8 x;
    u8 y;
    u16 i = 0;

    palette[0] = GX_RGB(0, 0, 0);
    palette[1] = GX_RGB(9, 9, 7);
    palette[2] = GX_RGB(16, 16, 12);
    palette[3] = GX_RGB(0, 0, 0);
    GFL_BGSystemUploadStdPalette(BG_MAIN_BACKDROP, palette, 0x20, 0x1e0);
    GFL_HeapFree(palette);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[1]), 3);
    BmpWindow_FlushChar(work->windows[1]);
    screen = GFL_HeapAllocate(work->heapId, 32 * 24 * sizeof(u16), TRUE, "zenkoku_zukan_award.c", 1004);
    entry = BmpWindow_GetCharPosition(work->windows[1]);
    entry |= 15 << 12;
    for (y = 0; y < 24; y++) {
        for (x = 0; x < 32; x++) {
            screen[i] = entry;
            i++;
        }
    }
    GFL_BGSystemLoadScriptAreaAll(BG_MAIN_BACKDROP, screen, 0, 24, 32, 24);
    GFL_BGSystemLoadScript(BG_MAIN_BACKDROP);
    GFL_HeapFree(screen);
}

static void NationalPokedexAward_InitRibbon(NationalPokedexAwardWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEDEX_AWARD, work->heapId);

    work->palette = CellActorSystem_LoadPlttRange(arc, 0, 0, 0, 0, 2, work->heapId);
    work->chars = CellActorSystem_LoadChars(arc, 3, FALSE, 0, work->heapId);
    work->cellAnims = CellActorSystem_LoadCellAnims(arc, 8, 9, work->heapId);
    GFL_ArcToolFree(arc);
    work->ribbon = CellActor_Create(NationalPokedexAwardGraphic_GetCellActorUnit(work->graphic), work->chars,
                                    work->palette, work->cellAnims, sNationalPokedexAwardRibbonSetup, 0, work->heapId);
    CellActor_SetVisible(work->ribbon, TRUE);
    CellActor_SetAutoAnim(work->ribbon, TRUE);
}

static void NationalPokedexAward_FreeRibbon(NationalPokedexAwardWork *work) {
    CellActor_Delete(work->ribbon);
    CellActorSystem_FreeCellAnims(work->cellAnims);
    CellActorSystem_FreeChars(work->chars);
    CellActorSystem_FreePltt(work->palette);
}

// Puts the diploma's BGs and the ribbon below the screen, to slide up
static void NationalPokedexAward_StartSlide(NationalPokedexAwardWork *work) {
    CellActorPosition pos;
    u32 i;

    if (work->param->skipIntro == 0) {
        GFL_BGSystemMoveBG(BG_MAIN_DIPLOMA, BG_MOVE_SET_Y, 64);
        GFL_BGSystemMoveBG(BG_MAIN_BACKDROP, BG_MOVE_SET_Y, 64);
        for (i = 0; i < NELEMS(sNationalPokedexAwardRibbonSetup); i++) {
            pos.x = sNationalPokedexAwardRibbonSetup[i].x;
            pos.y = sNationalPokedexAwardRibbonSetup[i].y - 64;
            CellActor_SetSurfacePosition(work->ribbon, &pos, 0);
        }
        work->slideWait = 0;
    }
}

static void NationalPokedexAward_UpdateSlide(NationalPokedexAwardWork *work) {
    CellActorPosition pos;
    int y;

    if (work->param->skipIntro == 0) {
        y = GFL_BGSystemGetBGOffsetY(BG_MAIN_DIPLOMA);
        if (y != 0) {
            if (work->slideWait == 0) {
                if (y >= 2) {
                    y = 2;
                }
                GFL_BGSystemMoveBGRequest(BG_MAIN_DIPLOMA, BG_MOVE_UP, y);
                GFL_BGSystemMoveBGRequest(BG_MAIN_BACKDROP, BG_MOVE_UP, y);
                CellActor_GetSurfacePosition(work->ribbon, &pos, 0);
                pos.y += y;
                CellActor_SetSurfacePosition(work->ribbon, &pos, 0);
                work->slideWait = 0;
            } else {
                work->slideWait--;
            }
        }
    }
}

static BOOL NationalPokedexAward_IsSlideDone(NationalPokedexAwardWork *work) {
    BOOL done;
    BOOL result;

    if (work->param->skipIntro != 0) {
        return TRUE;
    }
    done = TRUE;
    if (GFL_BGSystemGetBGOffsetY(BG_MAIN_DIPLOMA) != 0) {
        done = FALSE;
    }
    result = FALSE;
    if (done) {
        result = TRUE;
    }
    return result;
}
