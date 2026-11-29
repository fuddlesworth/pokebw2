#include "types.h"
#include "app/trainer_card/trainer_card.h"
#include "app/trainer_card/trainer_card_system.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "constants/version.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "nnsys/g2d.h"
#include "nnsys/gfd.h"
#include "system/easy_chat/easy_chat_draw.h"
#include "system/game/game_data.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_time_signature.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"

// The trainer card screen of overlay 186: the card's front and back on the touch screen, which the player flips,
// scrolls and signs. The ROM has no name for this file; trainer_card.c is a guess

// The proc's states
enum {
    TRAINER_CARD_SEQUENCE_FADE_IN,
    TRAINER_CARD_SEQUENCE_MAIN,
    TRAINER_CARD_SEQUENCE_RETURN,
    TRAINER_CARD_SEQUENCE_EXIT,
    TRAINER_CARD_SEQUENCE_FADE_OUT,
    TRAINER_CARD_SEQUENCE_FLIP,
    TRAINER_CARD_SEQUENCE_GREETING,
    TRAINER_CARD_SEQUENCE_BADGES,
    TRAINER_CARD_SEQUENCE_8,
    TRAINER_CARD_SEQUENCE_ZOOM,
    TRAINER_CARD_SEQUENCE_MEDALS,
};

// What the input asks for
enum {
    TRAINER_CARD_INPUT_NONE,
    TRAINER_CARD_INPUT_FLIP = 3,
    TRAINER_CARD_INPUT_RETURN,
    TRAINER_CARD_INPUT_EXIT,
    TRAINER_CARD_INPUT_UNION_VIEW,
    TRAINER_CARD_INPUT_PERSONALITY,
    TRAINER_CARD_INPUT_ZOOM,
    TRAINER_CARD_INPUT_GREETING,
    TRAINER_CARD_INPUT_BADGES,
    TRAINER_CARD_INPUT_MEDALS,
};

enum {
    STEP_ZOOM_IN_START = 0,
    STEP_ZOOM_IN_GROW = 1,
    STEP_ZOOM_IN_END = 2,
    STEP_ZOOM_OUT_START = 3,
    STEP_ZOOM_OUT_SHRINK = 4,
    STEP_ZOOM_OUT_END = 5,
    STEP_ZOOM_SLIDE_LEFT_START = 6,
    STEP_ZOOM_SLIDE_LEFT = 7,
    STEP_ZOOM_SLIDE_LEFT_END = 8,
    STEP_ZOOM_SLIDE_RIGHT_START = 9,
    STEP_ZOOM_SLIDE_RIGHT = 10,
    STEP_ZOOM_SLIDE_RIGHT_END = 11,
    STEP_ZOOM_JUMP_LEFT = 12,
    STEP_ZOOM_JUMP_RIGHT = 13,
};

enum {
    TRAINER_CARD_BUTTON_RETURN = 0,
    TRAINER_CARD_BUTTON_EXIT = 1,
    TRAINER_CARD_BUTTON_FLIP = 2,
    TRAINER_CARD_BUTTON_BADGES_OR_BLINK = 3,
    TRAINER_CARD_BUTTON_ZOOM = 4,
    TRAINER_CARD_BUTTON_BRUSH = 5,
    TRAINER_CARD_BUTTON_SHORTCUT = 6,
    TRAINER_CARD_BUTTON_UNION_VIEW = 7,
    TRAINER_CARD_BUTTON_PERSONALITY = 8,
    TRAINER_CARD_BUTTON_GREETING = 9,
    TRAINER_CARD_BUTTON_SLIDE_RIGHT = 10,
    TRAINER_CARD_BUTTON_SLIDE_LEFT = 11,
    TRAINER_CARD_BUTTON_MEDALS = 12,
};

enum {
    TRAINER_CARD_OTHER_BUTTON_MEDALS = 3,
};

enum {
    TRAINER_CARD_SCROLL_TOUCH_NONE = -1,
    TRAINER_CARD_SCROLL_TOUCH_LIST = 0,
    TRAINER_CARD_SCROLL_TOUCH_UP = 1,
    TRAINER_CARD_SCROLL_TOUCH_DOWN = 2,
};

enum {
    TRAINER_CARD_SCROLL_ARROWS_UP_HELD = 0,
    TRAINER_CARD_SCROLL_ARROWS_DOWN_HELD = 1,
    TRAINER_CARD_SCROLL_ARROWS_RELEASED = 2,
    TRAINER_CARD_SCROLL_ARROWS_IDLE = 3,
};

enum {
    TRAINER_CARD_SCROLL_LIMIT_NONE = 0,
    TRAINER_CARD_SCROLL_LIMIT_BOTTOM = 1,
    TRAINER_CARD_SCROLL_LIMIT_TOP = 2,
};

enum {
    TRAINER_CARD_SIGN_HALF_NONE = -1,
    TRAINER_CARD_SIGN_HALF_LEFT = 0,
    TRAINER_CARD_SIGN_HALF_RIGHT = 1,
};

enum {
    TRAINER_CARD_SIGN_FRAME_LEFT = 0,
    TRAINER_CARD_SIGN_FRAME_RIGHT = 1,
    TRAINER_CARD_SIGN_FRAME_FULL = 2,
};

enum {
    TRAINER_CARD_BRUSH_PIXEL_SKIP = 0,
    TRAINER_CARD_BRUSH_PIXEL_DRAW = 1,
    TRAINER_CARD_BRUSH_PIXEL_ERASE = 2,
};

enum {
    TRAINER_CARD_RANK_FLAG_VISIBLE = 1,
    TRAINER_CARD_RANK_FLAG_PALETTE_ANIM = 2,
};

// The card's scale while it flips and before the signature is zoomed
#define TRAINER_CARD_SCALE 0x103d

// A union room appearance's picture and palette in ARCID_TRAINER_CARD_UNION_GRA
typedef struct {
    u32 chars;
    u32 palette;
} TrainerCardUnionGraphic;

// A scroll arrow's animation and palette
typedef struct {
    s16 sequence;
    s16 palette;
} TrainerCardArrowAnim;

static void TrainerCard_NextUnionView(TrainerCardData *data);
static void TrainerCard_PlayPenSE(TrainerCardWork *wk, int count);
static void TrainerCard_LoadMessages(TrainerCardWork *wk);
static void TrainerCard_FreeMessages(TrainerCardWork *wk);
static void TrainerCard_LoadCardPalette(TrainerCardWork *wk, int stars, u32 hasPokedex);
static void TrainerCard_LoadUnionPalette(TrainerCardWork *wk, u32 view);
static void TrainerCard_SetupBG(void);
static u32 TrainerCard_GetFrontCharFile(u32 version);
static u32 TrainerCard_GetFrontScreenFile(u32 version);
static void TrainerCard_LoadGraphics(TrainerCardWork *wk);
static void TrainerCard_ReleaseBG(void);
static void TrainerCard_LoadBackScreen(TrainerCardWork *wk, u32 version);
static void TrainerCard_LoadSideScreen(TrainerCardWork *wk);
static void TrainerCard_DrawSide(TrainerCardWork *wk);
static void TrainerCard_SetButtonsEdit(TrainerCardWork *wk, int side);
static void TrainerCard_SetButtonsLocked(TrainerCardWork *wk, int side);
static void TrainerCard_SetButtonsOther(TrainerCardWork *wk, int side);
static void TrainerCard_SetButtons(TrainerCardWork *wk, int side);
static BOOL TrainerCard_FlipSequence(TrainerCardWork *wk);
static void TrainerCard_SetSignWindow(int side);
static BOOL TrainerCard_ZoomSequence(TrainerCardWork *wk);
static void TrainerCard_UpdateAffine(TrainerCardWork *wk);
static BOOL TrainerCard_CheckInputMode(TrainerCardWork *wk);
static int TrainerCard_KeyInput(TrainerCardWork *wk);
static void TrainerCard_ToggleShortcut(TrainerCardWork *wk);
static void TrainerCard_SetPenButton(TrainerCardWork *wk, int blink, int visible);
static void TrainerCard_PressPenButton(TrainerCardWork *wk, int blink);
static void TrainerCard_SetSignBlink(TrainerCardWork *wk, int blink);
static BOOL TrainerCard_IsLocked(TrainerCardWork *wk, int button);
static int TrainerCard_TouchCard(TrainerCardWork *wk, int button);
static int TrainerCard_TouchSign(TrainerCardWork *wk, int button);
static int TrainerCard_CheckScrollTouch(TrainerCardWork *wk, BOOL held);
static void TrainerCard_ScrollRelease(TrainerCardWork *wk);
static void TrainerCard_ScrollTouch(TrainerCardWork *wk);
static int TrainerCard_TouchInput(TrainerCardWork *wk);
static int TrainerCard_Input(TrainerCardWork *wk);
static void TrainerCard_HandleInput(TrainerCardWork *wk, int input, u32 *state);
static void TrainerCard_VBlank(TCB *tcb, void *data);
static void TrainerCard_ResetAffine(void);
static void TrainerCard_DrawTrainer(TrainerCardWork *wk);
static void TrainerCard_ClearSignArea(TrainerCardWork *wk);
static void TrainerCard_UnpackSign(const u8 *src, u8 *dest);
static void TrainerCard_PackSign(const u8 *src, u8 *dest);
static void TrainerCard_SetSignScreen(u32 bg, int mode);
static void TrainerCard_LoadSign(u32 bg, const u8 *pixels, u8 mode);
static void TrainerCard_UpdateSignBlink(TrainerCardWork *wk);
static void TrainerCard_AnimatePalette(TrainerCardWork *wk);
static void TrainerCard_CheckPenRelease(TrainerCardWork *wk);
static void TrainerCard_ReadPen(TrainerCardWork *wk, int zoomed);
static void TrainerCard_DrawBrush(u8 *pixels, const u8 *brush, int x, int y, int width, int height, int zoomed,
                                  int zoomSide);
static int TrainerCard_DrawLine(u8 *pixels, const u8 *brush, int x, int y, int *lastX, int *lastY, int first, int on,
                                int zoomed, int zoomSide);
static void TrainerCard_CopyPen(TrainerCardPen *src, TrainerCardPen *dest);
static int TrainerCard_DrawPen(u8 *pixels, TrainerCardPen *pen, TrainerCardPen *old, BOOL load, const u8 *loadSrc,
                               u8 zoomed, u8 zoomSide);
static void TrainerCard_SetActorVisible(TrainerCardWork *wk, int actor, BOOL visible);
static void TrainerCard_SetSideActors(TrainerCardWork *wk, int mode, BOOL canEdit);
static void TrainerCard_InitRank(TrainerCardWork *wk);
static void TrainerCard_LoadRankPalette(TrainerCardWork *wk);
static void TrainerCard_AnimateRankPalette(TrainerCardWork *wk);
static void TrainerCard_SetRankAnim(TrainerCardWork *wk, int on);
static void TrainerCard_SetScrollArrows(TrainerCardWork *wk, int mode);

// The card's palette for each number of stars, by the version's color, and the one of a card from another game
static u32 sTrainerCardPalettes[7][2] = {
    { 18, 8 }, { 19, 9 }, { 20, 10 }, { 21, 11 }, { 22, 12 }, { 23, 13 }, { 14, 14 },
};

static const BGSystemVRAMConfig sTrainerCardVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const TrainerCardUnionGraphic sTrainerCardUnionGraphic[16] = {
    { 16, 0 }, { 17, 1 }, { 18, 2 },  { 19, 3 },  { 20, 4 },  { 21, 5 },  { 22, 6 },  { 23, 7 },
    { 24, 8 }, { 25, 9 }, { 26, 10 }, { 27, 11 }, { 28, 12 }, { 29, 13 }, { 30, 14 }, { 31, 15 },
};

// The rank actor's animation of each rank
static const s16 sTrainerCardRankAnimes[] = { 28, 29, 30, 31, 32, 33 };

BOOL TrainerCard_Init(GameProc *proc, u32 *state, void *param, void *work) {
    TrainerCardWork *wk;
    TrainerCardParam *cardParam = param;
    int i;
    u16 bit;

    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    Wipe_SetScreenCovered(0, 0);
    Wipe_SetScreenCovered(1, 0);
    Wipe_HideWindows(0);
    Wipe_HideWindows(1);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_TRAINER_CARD_SCREEN, 0x50000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(TrainerCardWork), HEAPID_TRAINER_CARD_SCREEN);
    MI_CpuFill8(wk, 0, sizeof(TrainerCardWork));
    wk->heapId = HEAPID_TRAINER_CARD_SCREEN;
    wk->obj.heapId = HEAPID_TRAINER_CARD_SCREEN;
    wk->param = cardParam;
    wk->data = cardParam->shownData;
    wk->ownData = cardParam->data;
    wk->touchMode = GCTX_HIDIsUsingTouch();
    wk->messageSpeed = TextSpeed_GetCurrentWait();
    wk->frameType = 0;
    if (wk->data->clearMonth != 0) {
        wk->isCleared = TRUE;
    } else {
        wk->isCleared = FALSE;
    }
    bit = 1;
    for (i = 0; i < 16; i++) {
        if (wk->data->badges & bit) {
            wk->badges[i] = 1;
        } else {
            wk->badges[i] = 0;
        }
        bit <<= 1;
    }
    if (GFL_NetGetNegotiatedCount() > 0) {
        wk->isOnline = TRUE;
    }
    GFL_BGSystemCreate(wk->heapId);
    TrainerCard_LoadMessages(wk);
    GFL_BGSystemSetVRAMBanks(&sTrainerCardVRAMConfig);
    TrainerCard_SetupBG();
    TrainerCard_LoadGraphics(wk);
    TrainerCardObj_Init(&wk->obj, &sTrainerCardVRAMConfig);
    TrainerCardBmp_InitRows(wk, wk->param->shownData, wk->param->data);
    TrainerCardObj_AddActors(&wk->obj);
    TrainerCardBmp_Init(wk);
    wk->easyChatDraw = EasyChatDraw_Create(wk->obj.unit, CELL_ACTOR_VRAM_SUB, wk->printQueue, wk->font, 8, 1,
                                           HEAPID_TRAINER_CARD_SCREEN);
    TrainerCardBmp_Stub(wk, wk->win[TRAINER_CARD_WINDOW_MONEY], 1, wk->colonBuf);
    if (wk->param->appParam == TRAINER_CARD_START_BACK) {
        wk->param->appParam = TRAINER_CARD_START_DEFAULT;
        wk->side = TRAINER_CARD_SIDE_BACK;
    } else {
        wk->side = TRAINER_CARD_SIDE_FRONT;
    }
    wk->param->next = TRAINER_CARD_NEXT_END;
    wk->keyRepeat = 0;
    wk->counter = 0;
    if (wk->data->signBlinks) {
        wk->blinkMode = TRAINER_CARD_SIGN_FRAME_LEFT;
    } else {
        wk->blinkMode = TRAINER_CARD_SIGN_FRAME_FULL;
    }
    wk->centerX = 128;
    wk->centerY = 96;
    wk->offsetX = 0;
    wk->offsetY = 0;
    TrainerCard_ResetAffine();
    wk->rankFlags = 0;
    wk->rank = 0;
    wk->scrolled = 0;
    TrainerCard_InitRank(wk);
    TrainerCard_LoadRankPalette(wk);
    TrainerCard_DrawSide(wk);
    TrainerCard_SetSideActors(wk, wk->side, wk->param->canEdit);
    wk->vblankTask = GFL_VBlankTCBAdd(TrainerCard_VBlank, wk, 1);
    wk->tcbList = GFL_TCBExManagerCreate(wk->heapId, wk->heapId, 3, 0);
    GFL_NetSetIconScreen(TRUE, wk->heapId);
    GFL_WipeSet(WIPE_MODE_MAIN_FIRST, 3, 3, 0, 6, 1, wk->heapId);
    return TRUE;
}

// Steps the union room appearance to the next of the trainer's gender
static void TrainerCard_NextUnionView(TrainerCardData *data) {
    data->unionView++;
    if (data->unionView > (data->gender + 1) * 8 - 1) {
        data->unionView = data->gender * 8;
    }
}

static void TrainerCard_PlayPenSE(TrainerCardWork *wk, int count) {
    if (wk->seWait != 0) {
        wk->seWait--;
        return;
    }
    if (count > 5) {
        wk->seWait = 5;
        if (wk->brush == TRAINER_CARD_BRUSH_PEN) {
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_08);
        } else {
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_09);
        }
    }
}

BOOL TrainerCard_Main(GameProc *proc, u32 *state, void *param, void *work) {
    TrainerCardWork *wk = work;

    switch (*state) {
    case TRAINER_CARD_SEQUENCE_FADE_IN:
        if (GFL_WipeIsFinished()) {
            *state = TRAINER_CARD_SEQUENCE_MAIN;
        }
        break;
    case TRAINER_CARD_SEQUENCE_MAIN:
        TrainerCard_HandleInput(wk, TrainerCard_Input(wk), state);
        TrainerCard_UpdateSignBlink(wk);
        TrainerCard_AnimateRankPalette(wk);
        if (wk->param->shownData->canEdit) {
            TrainerCard_PlayPenSE(wk, TrainerCard_DrawPen(wk->signPixels, &wk->penNew, &wk->penOld, TRUE,
                                                          wk->signPixels, wk->zoomed, wk->zoomSide));
        }
        break;
    case TRAINER_CARD_SEQUENCE_RETURN:
        if (!CellActor_IsAnimActive(wk->obj.actors[TRAINER_CARD_ACTOR_RETURN])) {
            GFL_WipeSet(WIPE_MODE_SUB_FIRST, 4, 4, 0, 6, 1, wk->heapId);
            *state = TRAINER_CARD_SEQUENCE_FADE_OUT;
        }
        break;
    case TRAINER_CARD_SEQUENCE_EXIT:
        if (!CellActor_IsAnimActive(wk->obj.actors[TRAINER_CARD_ACTOR_EXIT])) {
            GFL_WipeSet(WIPE_MODE_SUB_FIRST, 4, 4, 0, 6, 1, wk->heapId);
            *state = TRAINER_CARD_SEQUENCE_FADE_OUT;
        }
        break;
    case TRAINER_CARD_SEQUENCE_FADE_OUT:
        if (GFL_WipeIsFinished()) {
            return TRUE;
        }
        break;
    case TRAINER_CARD_SEQUENCE_FLIP:
        if (TrainerCard_FlipSequence(wk)) {
            *state = TRAINER_CARD_SEQUENCE_MAIN;
        }
        break;
    case TRAINER_CARD_SEQUENCE_ZOOM:
        if (TrainerCard_ZoomSequence(wk)) {
            *state = TRAINER_CARD_SEQUENCE_MAIN;
        }
        break;
    case TRAINER_CARD_SEQUENCE_GREETING:
        GFL_WipeSet(WIPE_MODE_SUB_FIRST, 4, 4, 0, 6, 1, wk->heapId);
        wk->param->next = TRAINER_CARD_NEXT_GREETING;
        *state = TRAINER_CARD_SEQUENCE_FADE_OUT;
        break;
    case TRAINER_CARD_SEQUENCE_BADGES:
        if (!CellActor_IsAnimActive(wk->obj.actors[TRAINER_CARD_ACTOR_BADGES])) {
            GFL_WipeSet(WIPE_MODE_SUB_FIRST, 4, 4, 0, 6, 1, wk->heapId);
            wk->param->next = TRAINER_CARD_NEXT_BADGES;
            *state = TRAINER_CARD_SEQUENCE_FADE_OUT;
        }
        break;
    case TRAINER_CARD_SEQUENCE_MEDALS:
        if (!CellActor_IsAnimActive(wk->obj.actors[TRAINER_CARD_ACTOR_RANK])) {
            GFL_WipeSet(WIPE_MODE_SUB_FIRST, 4, 4, 0, 6, 1, wk->heapId);
            wk->param->next = TRAINER_CARD_NEXT_MEDALS;
            *state = TRAINER_CARD_SEQUENCE_FADE_OUT;
        }
        break;
    case TRAINER_CARD_SEQUENCE_8:
        break;
    }
    wk->frame++;
    if (wk->frame >= 0x100) {
        wk->frame = 0;
    }
    CellActorSystem_Draw();
    EasyChatDraw_Main(wk->easyChatDraw);
    PrintQueue_Main(wk->printQueue);
    if (wk->tcbList != NULL) {
        GFL_TCBExManagerUpdate(wk->tcbList);
    }
    return FALSE;
}

BOOL TrainerCard_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    TrainerCardWork *wk = work;
    TrainerCardParam *cardParam = param;
    PlayerInfo *info;
    TimeSigSave *timeSig;

    if (!wk->data->isLocked) {
        TrainerCard_PackSign(wk->signPixels, wk->data->signature);
        MI_CpuCopy8(wk->data->signature, TimeSigSave_GetSignature(getTimeSigSaveBlock(wk->param->gameData)),
                    TRAINER_CARD_SIGN_BYTES);
    }
    if (cardParam->canEdit) {
        info = GetGameDataPlayerInfo(wk->param->gameData);
        timeSig = getTimeSigSaveBlock(wk->param->gameData);
        PlayerInfo_SetUnionView(info, wk->data->unionView);
        TimeSigSave_SetPersonality(timeSig, wk->data->personality);
        TimeSigSave_SetSignBlinks(timeSig, wk->data->signBlinks);
    }
    EasyChatDraw_Delete(wk->easyChatDraw);
    TrainerCard_ResetAffine();
    TrainerCard_FreeMessages(wk);
    TrainerCardObj_Exit(&wk->obj);
    GFL_HeapFree(wk->charResource);
    GFL_HeapFree(wk->scriptResource);
    GFL_HeapFree(wk->palRes);
    TrainerCardBmp_Exit(wk);
    TrainerCard_ReleaseBG();
    GFL_TCBRemove(wk->vblankTask);
    GFL_TCBExManagerFree(wk->tcbList);
    GCTX_HIDSetUsingTouch(wk->touchMode);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_TRAINER_CARD_SCREEN);
    return TRUE;
}

static void TrainerCard_LoadMessages(TrainerCardWork *wk) {
    int i;

    wk->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, wk->heapId);
    wk->msgData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_TRAINER_CARD, wk->heapId);
    wk->numberBuf = GFL_StringBufCreate(4, wk->heapId);
    wk->nameBuf = GFL_StringBufCreate(32, wk->heapId);
    wk->tmpBuf = GFL_StringBufCreate(33, wk->heapId);
    wk->colonBuf = GFL_StringBufCreate(32, wk->heapId);
    wk->noClearBuf = GFL_StringBufCreate(64, wk->heapId);
    GFL_MessageDataLoadStringBuffer(wk->msgData, 27, wk->colonBuf);
    GFL_MessageDataLoadStringBuffer(wk->msgData, 28, wk->noClearBuf);
    for (i = 0; i < 3; i++) {
        wk->headerText[i] = GFL_MessageDataLoadStringBufferNew(wk->msgData, i + 30);
    }
    for (i = 0; i < 2; i++) {
        wk->footerText[i] = GFL_MessageDataLoadStringBufferNew(wk->msgData, i + 33);
    }
    for (i = 0; i < 27; i++) {
        wk->labels[i] = GFL_MessageDataLoadStringBufferNew(wk->msgData, i);
    }
    for (i = 0; i < 5; i++) {
        wk->formats[i] = GFL_MessageDataLoadStringBufferNew(wk->msgData, i + 60);
    }
    wk->wordSet = GFL_WordSetSystemCreateDefault(wk->heapId);
}

static void TrainerCard_FreeMessages(TrainerCardWork *wk) {
    int i;

    GFL_WordSetSystemFree(wk->wordSet);
    for (i = 0; i < 5; i++) {
        GFL_StringBufFree(wk->formats[i]);
    }
    for (i = 0; i < 27; i++) {
        GFL_StringBufFree(wk->labels[i]);
    }
    GFL_StringBufFree(wk->footerText[1]);
    GFL_StringBufFree(wk->footerText[0]);
    GFL_StringBufFree(wk->headerText[2]);
    GFL_StringBufFree(wk->headerText[1]);
    GFL_StringBufFree(wk->headerText[0]);
    GFL_StringBufFree(wk->noClearBuf);
    GFL_StringBufFree(wk->colonBuf);
    GFL_StringBufFree(wk->tmpBuf);
    GFL_StringBufFree(wk->nameBuf);
    GFL_StringBufFree(wk->numberBuf);
    GFL_MessageDataFree(wk->msgData);
    GFL_FontFree(wk->font);
}

static void TrainerCard_LoadCardPalette(TrainerCardWork *wk, int stars, u32 hasPokedex) {
    int color = 1;
    u32 file;

    if (wk->data->version == VERSION_WHITE2 || wk->data->version == VERSION_WHITE) {
        color = 0;
    } else if (wk->data->version == VERSION_BLACK2 || wk->data->version == VERSION_BLACK) {
        color = 1;
    } else {
        stars = 6;
    }
    file = sTrainerCardPalettes[stars][color];
    GFL_BGSystemLoadNCLRDefault(ARCID_TRAINER_CARD_GRA, file, 4, 0, 0x200, wk->heapId);
    wk->palRes = GFL_G2DIOReadNCLR(ARCID_TRAINER_CARD_GRA, file, &wk->paletteData, wk->heapId);
}

static void TrainerCard_LoadUnionPalette(TrainerCardWork *wk, u32 view) {
    GFL_BGSystemLoadNCLRDefault(ARCID_TRAINER_CARD_UNION_GRA, sTrainerCardUnionGraphic[view].palette, 4, 0x80, 0x20,
                                wk->heapId);
}

static void TrainerCard_SetupBG(void) {
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    {
        BGSystemLCDConfig lcdConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_5, FALSE };

        GFL_BGSystemSetLCDConfig(&lcdConfig);
    }
    {
        BGSetup setup = { 0, 0, 0x800, 0, 1, 1, 15, 4, 0x10000, 0, 1, 0, 0 };

        GFL_BGSystemCreateBG(7, &setup, BGMODE_EXTENDED);
        GFL_BGSystemClearBG(7);
        GFL_BGSystemSetBGEnabled(7, TRUE);
    }
    {
        BGSetup setups[2] = {
            { 0, 0, 0x800, 0, 1, 0, 12, 0, 0x6000, 0, 0, 0, 0 },
            { 0, 0, 0x800, 0, 1, 0, 13, 1, 0x6000, 0, 3, 0, 0 },
        };

        GFL_BGSystemCreateBG(4, &setups[0], BGMODE_TEXT);
        GFL_BGSystemClearBG(4);
        GFL_BGSystemSetBGEnabled(4, TRUE);
        GFL_BGSystemCreateBG(5, &setups[1], BGMODE_TEXT);
        GFL_BGSystemClearBG(5);
        GFL_BGSystemSetBGEnabled(5, TRUE);
    }
    {
        BGSetup setup = { 0, 0, 0x800, 0, 1, 1, 14, 2, 0x8000, 0, 2, 0, 0 };

        GFL_BGSystemCreateBG(6, &setup, BGMODE_EXTENDED);
        GFL_BGSystemClearBG(6);
        GFL_BGSystemSetBGEnabled(6, TRUE);
    }
    {
        BGSetup setup = { 0, 0, 0x800, 0, 1, 0, 28, 0, 0x8000, 0, 2, 0, 0 };

        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
        GFL_BGSystemClearBG(2);
        GFL_BGSystemSetBGEnabled(2, FALSE);
    }
    {
        BGSetup setup = { 0, 0, 0x800, 0, 1, 0, 29, 4, 0x8000, 0, 3, 0, 0 };

        GFL_BGSystemCreateBG(3, &setup, BGMODE_TEXT);
        GFL_BGSystemClearBG(3);
        GFL_BGSystemSetBGEnabled(3, TRUE);
    }
}

static u32 TrainerCard_GetFrontCharFile(u32 version) {
    if (version == VERSION_WHITE || version == VERSION_WHITE2) {
        return 37;
    }
    return 33;
}

static u32 TrainerCard_GetFrontScreenFile(u32 version) {
    if (version == VERSION_WHITE || version == VERSION_WHITE2) {
        return 49;
    }
    return 48;
}

static void TrainerCard_LoadGraphics(TrainerCardWork *wk) {
    TrainerCard_LoadCardPalette(wk, wk->data->stars, wk->data->hasPokedex);
    if (!wk->data->isOtherCard) {
        wk->charResource = GFL_G2DIOReadBGNCGR(ARCID_TRAINER_CARD_GRA, 36, FALSE, &wk->charData, wk->heapId);
        if (!wk->data->gender) {
            wk->scriptResource = GFL_G2DIOReadNSCR(ARCID_TRAINER_CARD_GRA, 50, FALSE, &wk->screenData, wk->heapId);
        } else {
            wk->scriptResource = GFL_G2DIOReadNSCR(ARCID_TRAINER_CARD_GRA, 51, FALSE, &wk->screenData, wk->heapId);
        }
    } else {
        wk->charResource =
            GFL_G2DIOReadBGNCGR(ARCID_TRAINER_CARD_UNION_GRA, sTrainerCardUnionGraphic[wk->data->unionView].chars,
                                FALSE, &wk->charData, wk->heapId);
        wk->scriptResource = GFL_G2DIOReadNSCR(ARCID_TRAINER_CARD_UNION_GRA, 32, FALSE, &wk->screenData, wk->heapId);
        TrainerCard_LoadUnionPalette(wk, wk->data->unionView);
    }
    TrainerCard_DrawTrainer(wk);
    GFL_BGSystemLoadNCGRStatic(ARCID_TRAINER_CARD_GRA, TrainerCard_GetFrontCharFile(wk->data->version), 6, 0, 0, FALSE,
                               wk->heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_TRAINER_CARD_GRA, TrainerCard_GetFrontScreenFile(wk->data->version),
                                              6, 0, 0, FALSE, wk->heapId);
    GFL_BGSystemLoadNCGRStatic(ARCID_TRAINER_CARD_GRA, 35, 5, 0, 0, FALSE, wk->heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_TRAINER_CARD_GRA, 47, 5, 0, 0, FALSE, wk->heapId);
    GFL_BGSystemLoadNCGRStatic(ARCID_TRAINER_CARD_GRA, 35, 3, 0, 0, FALSE, wk->heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_TRAINER_CARD_GRA, 47, 3, 0, 0, FALSE, wk->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_TRAINER_CARD_GRA, 18, 0, 0, 0x20, wk->heapId);
    TrainerCard_UnpackSign(wk->data->signature, wk->signPixels);
    GFL_BGSystemLoadNCGRStatic(getUINarcIdx(), AppMenuCommon_GetBarBgCharFile(), 4, 0, 0, FALSE, wk->heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(getUINarcIdx(), AppMenuCommon_GetBarScreenFile(), 4, 0, 0, FALSE,
                                              wk->heapId);
    GFL_BGSystemSetScriptPaletteNumber(4, 0, 21, 32, 3, 12);
    GFL_BGSystemLoadScript(4);
}

static void TrainerCard_ReleaseBG(void) {
    GFL_BGSystemSetBGEnabledA(0x1f, FALSE);
    GFL_BGSystemSetBGEnabledB(0x1f, FALSE);
    GFL_BGSystemMoveBG(5, BG_MOVE_SET_X, 0);
    GFL_BGSystemMoveBG(5, BG_MOVE_SET_Y, 0);
    GFL_BGSystemMoveBG(3, BG_MOVE_SET_X, 0);
    GFL_BGSystemMoveBG(3, BG_MOVE_SET_Y, 0);
    GFL_BGSystemReleaseBG(7);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(3);
    GFL_BGSystemFree();
}

// The back's screen, with the pen or the eraser chosen, in the version's color
static void TrainerCard_LoadBackScreen(TrainerCardWork *wk, u32 version) {
    u32 files[2][2] = { { 46, 43 }, { 45, 44 } };

    // The version becomes the screen's color
    if (version == VERSION_WHITE || version == VERSION_WHITE2) {
        version = 0;
    } else {
        version = 1;
    }
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_TRAINER_CARD_GRA, files[wk->data->signBlinks][version], 6, 0, 0,
                                              FALSE, wk->heapId);
}

// The tables below are declared here, and in this order, for the order of the file's .rodata: MWCC's sort of them
// by size depends on where each one is declared

static const TouchRect sTrainerCardListRect[] = {
    { 16, 80, 16, 232 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static const TouchRect sTrainerCardArrowRects[] = {
    { 16, 32, 232, 248 },
    { 72, 88, 232, 248 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

// The buttons of the player's card, and of its zoomed signature
static const TouchRect sTrainerCardRects[] = {
    { 168, 192, 228, 252 }, { 168, 192, 204, 228 },      { 168, 192, 100, 164 }, { 168, 192, 4, 28 },
    { 168, 192, 36, 60 },   { 168, 192, 68, 92 },        { 168, 192, 180, 204 }, { 48, 64, 24, 160 },
    { 64, 80, 24, 160 },    { 120, 151, 16, 239 },       { 120, 151, 16, 239 },  { 120, 151, 16, 239 },
    { 80, 104, 224, 248 },  { TOUCH_RECT_END, 0, 0, 0 },
};

static const TouchRect sTrainerCardZoomedRects[] = {
    { 168, 192, 228, 252 }, { 168, 192, 204, 228 },      { 168, 192, 100, 164 }, { 168, 192, 4, 28 },
    { 168, 192, 36, 60 },   { 168, 192, 68, 92 },        { 168, 192, 180, 204 }, { 48, 64, 24, 160 },
    { 64, 80, 24, 160 },    { 120, 151, 16, 239 },       { 0, 168, 231, 255 },   { 0, 168, 0, 24 },
    { 0, 168, 0, 24 },      { TOUCH_RECT_END, 0, 0, 0 },
};

// The buttons of another player's card
static const TouchRect sTrainerCardOtherRects[] = {
    { 168, 192, 228, 252 }, { 168, 192, 228, 252 },      { 168, 192, 100, 164 },
    { 80, 104, 224, 248 },  { TOUCH_RECT_END, 0, 0, 0 },
};

static const TouchRect sTrainerCardZoomedSignRelease[] = {
    { 8, 168, 16, 240 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static const TouchRect sTrainerCardSignRect[] = {
    { 88, 152, 32, 225 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static const TouchRect sTrainerCardZoomedSignRect[] = {
    { 24, 152, 32, 224 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static const TouchRect sTrainerCardSignRelease[] = {
    { 72, 168, 16, 240 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

// The pen and the eraser, normally and on the zoomed signature: 1 draws a pixel and 2 erases it
static const u8 sTrainerCardBrushes[2][2][16] = {
    { { TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_DRAW, TRAINER_CARD_BRUSH_PIXEL_DRAW,
        TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_DRAW, TRAINER_CARD_BRUSH_PIXEL_DRAW,
        TRAINER_CARD_BRUSH_PIXEL_DRAW, TRAINER_CARD_BRUSH_PIXEL_DRAW, TRAINER_CARD_BRUSH_PIXEL_DRAW,
        TRAINER_CARD_BRUSH_PIXEL_DRAW, TRAINER_CARD_BRUSH_PIXEL_DRAW, TRAINER_CARD_BRUSH_PIXEL_DRAW,
        TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_DRAW, TRAINER_CARD_BRUSH_PIXEL_DRAW,
        TRAINER_CARD_BRUSH_PIXEL_SKIP },
      { TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_ERASE, TRAINER_CARD_BRUSH_PIXEL_ERASE,
        TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_ERASE, TRAINER_CARD_BRUSH_PIXEL_ERASE,
        TRAINER_CARD_BRUSH_PIXEL_ERASE, TRAINER_CARD_BRUSH_PIXEL_ERASE, TRAINER_CARD_BRUSH_PIXEL_ERASE,
        TRAINER_CARD_BRUSH_PIXEL_ERASE, TRAINER_CARD_BRUSH_PIXEL_ERASE, TRAINER_CARD_BRUSH_PIXEL_ERASE,
        TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_ERASE, TRAINER_CARD_BRUSH_PIXEL_ERASE,
        TRAINER_CARD_BRUSH_PIXEL_SKIP } },
    { { TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_SKIP,
        TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_DRAW,
        TRAINER_CARD_BRUSH_PIXEL_DRAW, TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_SKIP,
        TRAINER_CARD_BRUSH_PIXEL_DRAW, TRAINER_CARD_BRUSH_PIXEL_DRAW, TRAINER_CARD_BRUSH_PIXEL_SKIP,
        TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_SKIP,
        TRAINER_CARD_BRUSH_PIXEL_SKIP },
      { TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_SKIP,
        TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_ERASE,
        TRAINER_CARD_BRUSH_PIXEL_ERASE, TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_SKIP,
        TRAINER_CARD_BRUSH_PIXEL_ERASE, TRAINER_CARD_BRUSH_PIXEL_ERASE, TRAINER_CARD_BRUSH_PIXEL_SKIP,
        TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_SKIP, TRAINER_CARD_BRUSH_PIXEL_SKIP,
        TRAINER_CARD_BRUSH_PIXEL_SKIP } },
};

// Which of the side's actors show on the front, on the back and while the card moves, for a card that can't be
// edited and for one that can
static const u8 sTrainerCardSideActors[2][3][6] = {
    { { 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 1, 1, 0 }, { 0, 0, 0, 0, 0, 0 } },
    { { 1, 1, 1, 0, 0, 0 }, { 0, 0, 0, 1, 1, 0 }, { 0, 0, 0, 0, 0, 0 } },
};

// The up and down scroll arrows at rest, held and greyed out
static const TrainerCardArrowAnim sTrainerCardArrowAnimes[2][3] = {
    { { 26, 0 }, { 34, 2 }, { 36, 0 } },
    { { 27, 0 }, { 35, 2 }, { 37, 0 } },
};

static void TrainerCard_LoadSideScreen(TrainerCardWork *wk) {
    if (wk->side == TRAINER_CARD_SIDE_FRONT) {
        loadBGScreenToVramByNarcNoReserveNegAlign(
            ARCID_TRAINER_CARD_GRA, TrainerCard_GetFrontScreenFile(wk->data->version), 6, 0, 0, FALSE, wk->heapId);
        GFL_BGSystemClearScript(7);
    } else {
        TrainerCard_LoadBackScreen(wk, wk->data->version);
        TrainerCard_ClearSignArea(wk);
        GFL_BGSystemClearScript(7);
    }
}

static void TrainerCard_DrawSide(TrainerCardWork *wk) {
    TrainerCard_LoadSideScreen(wk);
    TrainerCardBmp_DrawFront(wk, wk->win, wk->data);
    EasyChatDraw_Main(wk->easyChatDraw);
    if (wk->side == TRAINER_CARD_SIDE_FRONT) {
        TrainerCardBmp_DrawList(wk, wk->scroll, FALSE, TRAINER_CARD_LIST_COLOR_NORMAL);
        TrainerCard_DrawTrainer(wk);
    } else {
        TrainerCardBmp_DrawBack(wk, wk->win, wk->data);
        TrainerCard_LoadSign(7, wk->signPixels, wk->blinkMode);
    }
    TrainerCard_SetButtons(wk, wk->side);
    TrainerCardBmp_Flush(wk, wk->win);
    TrainerCard_SetSideActors(wk, TRAINER_CARD_SIDE_FRONT, wk->param->canEdit);
}

// The buttons of a card that its owner can edit
static void TrainerCard_SetButtonsEdit(TrainerCardWork *wk, int side) {
    if (side == TRAINER_CARD_SIDE_FRONT) {
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_RETURN, 1, TRUE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_ZOOM, 18, FALSE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BRUSH, 6, FALSE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BADGES, 16, TRUE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_SHORTCUT,
                               GameData_IsShortcutRegistered(wk->param->gameData, SHORTCUT_TRAINER_CARD_FRONT) + 6,
                               TRUE);
        return;
    }
    if (wk->zoomed == 0) {
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_RETURN, 1, TRUE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_EXIT, 0, TRUE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_FLIP, 22, TRUE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_ZOOM, 18, wk->data->signBlinks ^ 1);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BRUSH, 8 - wk->brush * 2, wk->data->signBlinks ^ 1);
        TrainerCard_SetPenButton(wk, wk->data->signBlinks, TRUE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_SHORTCUT,
                               GameData_IsShortcutRegistered(wk->param->gameData, SHORTCUT_TRAINER_CARD_BACK) + 6,
                               TRUE);
    } else {
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_RETURN, 15, TRUE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_EXIT, 14, TRUE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_ZOOM, 20, TRUE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BRUSH, 8 - wk->brush * 2, TRUE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_FLIP, 22, FALSE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BADGES, 10, FALSE);
    }
}

// The buttons of the player's card where it can't be edited
static void TrainerCard_SetButtonsLocked(TrainerCardWork *wk, int side) {
    if (side == TRAINER_CARD_SIDE_FRONT) {
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_RETURN, 1, TRUE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_ZOOM, 18, FALSE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BRUSH, 6, FALSE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BADGES, 16, TRUE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_SHORTCUT,
                               GameData_IsShortcutRegistered(wk->param->gameData, SHORTCUT_TRAINER_CARD_FRONT) + 6,
                               TRUE);
    } else {
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_RETURN, 1, TRUE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_EXIT, 0, TRUE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_ZOOM, 18, FALSE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_FLIP, 22, TRUE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BRUSH, 8 - wk->brush * 2, FALSE);
        TrainerCard_SetPenButton(wk, wk->data->signBlinks, FALSE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_SHORTCUT,
                               GameData_IsShortcutRegistered(wk->param->gameData, SHORTCUT_TRAINER_CARD_BACK) + 6,
                               TRUE);
    }
}

// The buttons of another player's card
static void TrainerCard_SetButtonsOther(TrainerCardWork *wk, int side) {
    if (side == TRAINER_CARD_SIDE_FRONT) {
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_RETURN, 1, TRUE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_EXIT, 14, FALSE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BADGES, 16, FALSE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BRUSH, 6, FALSE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_SHORTCUT, 6, FALSE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_ZOOM, 0, FALSE);
    } else {
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_RETURN, 1, TRUE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_EXIT, 0, FALSE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_ZOOM, 18, FALSE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_FLIP, 22, TRUE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BRUSH, 8 - wk->brush * 2, FALSE);
        TrainerCard_SetPenButton(wk, wk->data->signBlinks, FALSE);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_SHORTCUT, 6, FALSE);
    }
}

static void TrainerCard_SetButtons(TrainerCardWork *wk, int side) {
    if (wk->data->isOtherCard == TRUE) {
        TrainerCard_SetButtonsOther(wk, side);
    } else if (wk->param->canEdit == FALSE) {
        TrainerCard_SetButtonsLocked(wk, side);
    } else {
        TrainerCard_SetButtonsEdit(wk, side);
    }
}

enum {
    STEP_FLIP_START,
    STEP_FLIP_NARROW,
    STEP_FLIP_SWAP_SIDE,
    STEP_FLIP_DRAW_SIDE,
    STEP_FLIP_FLUSH,
    STEP_FLIP_WIDEN,
};

// Flips the card over: it narrows to a line, changes side and widens again. TRUE when done
static BOOL TrainerCard_FlipSequence(TrainerCardWork *wk) {
    BOOL done = FALSE;

    switch (wk->subSequence) {
    case STEP_FLIP_START:
        wk->flipAngle = 0;
        wk->scaleX = TRAINER_CARD_SCALE;
        wk->scaleY = TRAINER_CARD_SCALE;
        GFL_SoundSEPlay(SEQ_SE_SW_CARD_06);
        if (wk->side == TRAINER_CARD_SIDE_FRONT) {
            EasyChatDraw_SetIconVisible(wk->easyChatDraw, 0, FALSE);
        }
        TrainerCard_SetSideActors(wk, TRAINER_CARD_SIDE_TRANSITION, wk->param->canEdit);
        wk->subSequence++;
        break;
    case STEP_FLIP_NARROW:
        wk->scaleX = FX_Mul(FX_CosIdx(wk->flipAngle), TRAINER_CARD_SCALE);
        if (wk->scaleX <= 0x80) {
            wk->scaleX = 0x80;
            wk->subSequence++;
        }
        wk->flipAngle += 0x400;
        if (wk->flipAngle >= 0x4000) {
            wk->flipAngle = 0x4000;
        }
        break;
    case STEP_FLIP_SWAP_SIDE:
        wk->side ^= 1;
        TrainerCard_LoadSideScreen(wk);
        TrainerCard_SetButtons(wk, wk->side);
        wk->subSequence++;
        break;
    case STEP_FLIP_DRAW_SIDE:
        if (wk->side == TRAINER_CARD_SIDE_FRONT) {
            TrainerCard_DrawTrainer(wk);
        } else {
            TrainerCard_LoadSign(7, wk->signPixels, wk->blinkMode);
        }
        wk->subSequence++;
        break;
    case STEP_FLIP_FLUSH:
        TrainerCardBmp_Flush(wk, wk->win);
        wk->subSequence++;
        break;
    case STEP_FLIP_WIDEN:
        wk->flipAngle -= 0x400;
        if (wk->flipAngle <= 0) {
            wk->flipAngle = 0;
        }
        wk->scaleX = FX_Mul(FX_CosIdx(wk->flipAngle), TRAINER_CARD_SCALE);
        if (wk->scaleX <= 0x80) {
            wk->scaleX = 0x80;
        }
        if (wk->flipAngle == 0) {
            wk->scaleX = FX32_ONE;
            wk->scaleY = FX32_ONE;
            done = TRUE;
            if (wk->side == TRAINER_CARD_SIDE_FRONT) {
                EasyChatDraw_SetVisible(wk->easyChatDraw, 0, TRUE);
                EasyChatDraw_SetIconVisible(wk->easyChatDraw, 0, TRUE);
            }
            TrainerCard_SetSideActors(wk, wk->side, wk->param->canEdit);
        }
        break;
    }
    wk->affineDirty = TRUE;
    return done;
}

// Darkens the strip at the edge of the zoomed signature that the other half is reached through: at the right for the
// left half (0), at the left for the right half (1), or nowhere (-1)
static void TrainerCard_SetSignWindow(int side) {
    if (side < 0) {
        G2S_BlendNone();
        GXS_SetVisibleWnd(0);
        return;
    }
    if (side == TRAINER_CARD_SIGN_HALF_LEFT) {
        G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, 0xc, -8);
        G2S_SetWnd0Position(224, 0, 0, 168);
        G2S_SetWnd0InsidePlane(0x1c, TRUE);
        G2S_SetWndOutsidePlane(0x1f, FALSE);
        GXS_SetVisibleWnd(1);
    } else if (side == TRAINER_CARD_SIGN_HALF_RIGHT) {
        G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, 0xc, -8);
        G2S_SetWnd0Position(0, 0, 32, 168);
        G2S_SetWnd0InsidePlane(0x1c, TRUE);
        G2S_SetWndOutsidePlane(0x1f, FALSE);
        GXS_SetVisibleWnd(1);
    }
}

// Zooms in to a half of the signature, out again, and slides between the halves. TRUE when a step that ends one is
// done
static BOOL TrainerCard_ZoomSequence(TrainerCardWork *wk) {
    switch (wk->subSequence) {
    case STEP_ZOOM_IN_START:
        if (wk->zoomSide == TRAINER_CARD_SIGN_HALF_LEFT) {
            wk->centerX = 32;
            wk->centerY = 152;
        } else {
            wk->centerX = 224;
            wk->centerY = 152;
        }
        wk->scaleX = TRAINER_CARD_SCALE;
        wk->scaleY = TRAINER_CARD_SCALE;
        wk->subSequence = STEP_ZOOM_IN_GROW;
        TrainerCard_SetSideActors(wk, TRAINER_CARD_SIDE_TRANSITION, wk->param->canEdit);
        break;
    case STEP_ZOOM_IN_GROW:
        wk->scaleX += 0x100;
        wk->scaleY += 0x100;
        if (wk->scaleX >= 2 * FX32_ONE) {
            wk->scaleX = 2 * FX32_ONE;
            wk->scaleY = 2 * FX32_ONE;
            wk->subSequence = STEP_ZOOM_IN_END;
        }
        break;
    case STEP_ZOOM_IN_END:
        wk->zoomed = 1;
        TrainerCard_SetButtons(wk, wk->side);
        TrainerCard_SetSignWindow(wk->zoomSide);
        return TRUE;
    case STEP_ZOOM_OUT_START:
        wk->subSequence = STEP_ZOOM_OUT_SHRINK;
        break;
    case STEP_ZOOM_OUT_SHRINK:
        wk->scaleX -= 0x100;
        wk->scaleY -= 0x100;
        if (wk->scaleX <= FX32_ONE) {
            wk->scaleX = FX32_ONE;
            wk->scaleY = FX32_ONE;
            wk->subSequence = STEP_ZOOM_OUT_END;
        }
        break;
    case STEP_ZOOM_OUT_END:
        wk->centerX = 128;
        wk->centerY = 96;
        wk->zoomed = 0;
        TrainerCard_SetButtons(wk, wk->side);
        TrainerCard_SetSignWindow(TRAINER_CARD_SIGN_HALF_NONE);
        TrainerCard_SetSideActors(wk, TRAINER_CARD_SIDE_BACK, wk->param->canEdit);
        return TRUE;
    case STEP_ZOOM_SLIDE_LEFT_START:
        wk->subSequence = STEP_ZOOM_SLIDE_LEFT;
        break;
    case STEP_ZOOM_SLIDE_LEFT:
        wk->centerX -= 8;
        if (wk->centerX < 32) {
            wk->centerX = 32;
            wk->subSequence = STEP_ZOOM_SLIDE_LEFT_END;
        }
        break;
    case STEP_ZOOM_SLIDE_LEFT_END:
        wk->zoomSide ^= 1;
        TrainerCard_SetSignWindow(wk->zoomSide);
        return TRUE;
    case STEP_ZOOM_JUMP_LEFT:
        wk->centerX = 32;
        wk->subSequence = STEP_ZOOM_SLIDE_LEFT_END;
        break;
    case STEP_ZOOM_SLIDE_RIGHT_START:
        wk->subSequence = STEP_ZOOM_SLIDE_RIGHT;
        break;
    case STEP_ZOOM_SLIDE_RIGHT:
        wk->centerX += 8;
        if (wk->centerX > 224) {
            wk->centerX = 224;
            wk->subSequence = STEP_ZOOM_SLIDE_RIGHT_END;
        }
        break;
    case STEP_ZOOM_SLIDE_RIGHT_END:
        wk->zoomSide ^= 1;
        TrainerCard_SetSignWindow(wk->zoomSide);
        return TRUE;
    case STEP_ZOOM_JUMP_RIGHT:
        wk->centerX = 224;
        wk->subSequence = STEP_ZOOM_SLIDE_RIGHT_END;
        break;
    }
    wk->affineDirty = TRUE;
    return FALSE;
}

static void TrainerCard_UpdateAffine(TrainerCardWork *wk) {
    MtxFx22 mtx;

    mtx._00 = FX_Inv(wk->scaleX);
    mtx._01 = 0;
    mtx._10 = 0;
    mtx._11 = FX_Inv(wk->scaleY);
    G2S_SetBG2Affine(&mtx, wk->centerX, wk->centerY, wk->offsetX, wk->offsetY);
    G2S_SetBG3Affine(&mtx, wk->centerX, wk->centerY, wk->offsetX, wk->offsetY);
    wk->affineDirty = FALSE;
}

// Switches between the keys and the touch screen when the other is used
static BOOL TrainerCard_CheckInputMode(TrainerCardWork *wk) {
    if (wk->touchMode == TRUE) {
        if (GFL_HIDIsTouchHeld()) {
            return FALSE;
        }
        if (GCTX_HIDGetHeldKeys()) {
            wk->touchMode = FALSE;
            return TRUE;
        }
    } else {
        if (GCTX_HIDGetHeldKeys()) {
            return FALSE;
        }
        if (GFL_HIDIsTouchHeld()) {
            wk->touchMode = TRUE;
            return FALSE;
        }
    }
    return FALSE;
}

static int TrainerCard_KeyInput(TrainerCardWork *wk) {
    u32 keys = GCTX_HIDGetPressedKeys();

    if (keys & PAD_BUTTON_B) {
        if (wk->zoomed == 0) {
            TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_RETURN, 9, TRUE);
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_04);
            GCTX_HIDSetUsingTouch(FALSE);
            return TRAINER_CARD_INPUT_RETURN;
        }
    } else if (keys & PAD_BUTTON_X) {
        if (wk->zoomed == 0 && !wk->data->isOtherCard) {
            TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_EXIT, 8, TRUE);
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_05);
            return TRAINER_CARD_INPUT_EXIT;
        }
    } else if (keys & (PAD_KEY_LEFT | PAD_KEY_RIGHT)) {
        if (wk->zoomed == 0) {
            TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_FLIP, 23, TRUE);
            return TRAINER_CARD_INPUT_FLIP;
        }
    } else if (keys & PAD_BUTTON_Y) {
        if (!wk->data->isOtherCard) {
            TrainerCard_ToggleShortcut(wk);
        }
    } else if (keys & PAD_BUTTON_A) {
        if (!wk->data->isOtherCard && wk->side == TRAINER_CARD_SIDE_FRONT) {
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_01);
            TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BADGES, 17, TRUE);
            return TRAINER_CARD_INPUT_BADGES;
        }
    } else if (keys & PAD_BUTTON_L) {
        if (!wk->data->isOtherCard && wk->zoomed == 1 && wk->zoomSide == TRAINER_CARD_SIGN_HALF_RIGHT) {
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_02);
            wk->subSequence = STEP_ZOOM_JUMP_LEFT;
            return TRAINER_CARD_INPUT_ZOOM;
        }
    } else if (keys & PAD_BUTTON_R) {
        if (!wk->data->isOtherCard && wk->zoomed == 1 && wk->zoomSide == TRAINER_CARD_SIGN_HALF_LEFT) {
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_02);
            wk->subSequence = STEP_ZOOM_JUMP_RIGHT;
            return TRAINER_CARD_INPUT_ZOOM;
        }
    }
    return TRAINER_CARD_INPUT_NONE;
}

// Registers the side shown with the Y button's shortcuts, or takes it off them
static void TrainerCard_ToggleShortcut(TrainerCardWork *wk) {
    BOOL registered;

    GFL_SoundSEPlay(SEQ_SE_SW_CARD_03);
    if (wk->side == TRAINER_CARD_SIDE_FRONT) {
        registered = GameData_IsShortcutRegistered(wk->param->gameData, SHORTCUT_TRAINER_CARD_FRONT) ^ 1;
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_SHORTCUT, registered + 6, TRUE);
        GameData_SetKeyItemRegistration(wk->param->gameData, SHORTCUT_TRAINER_CARD_FRONT, registered);
    } else {
        registered = GameData_IsShortcutRegistered(wk->param->gameData, SHORTCUT_TRAINER_CARD_BACK) ^ 1;
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_SHORTCUT, registered + 6, TRUE);
        GameData_SetKeyItemRegistration(wk->param->gameData, SHORTCUT_TRAINER_CARD_BACK, registered);
    }
}

// The signature blinking button shares its actor with the badge case button on the front
static void TrainerCard_SetPenButton(TrainerCardWork *wk, int blink, int visible) {
    if (blink == 0) {
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BADGES, 10, visible);
    } else {
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BADGES, 12, visible);
    }
}

static void TrainerCard_PressPenButton(TrainerCardWork *wk, int blink) {
    if (blink == 0) {
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BADGES, 11, TRUE);
        CellActor_SetVisible(wk->obj.actors[TRAINER_CARD_ACTOR_ZOOM], FALSE);
        CellActor_SetVisible(wk->obj.actors[TRAINER_CARD_ACTOR_BRUSH], FALSE);
    } else {
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BADGES, 13, TRUE);
        CellActor_SetVisible(wk->obj.actors[TRAINER_CARD_ACTOR_ZOOM], TRUE);
        CellActor_SetVisible(wk->obj.actors[TRAINER_CARD_ACTOR_BRUSH], TRUE);
    }
}

static void TrainerCard_SetSignBlink(TrainerCardWork *wk, int blink) {
    if (blink) {
        wk->blinkMode = TRAINER_CARD_SIGN_FRAME_LEFT;
        wk->blinkCount = 0;
    } else {
        wk->blinkMode = TRAINER_CARD_SIGN_FRAME_FULL;
    }
    TrainerCard_SetSignScreen(7, wk->blinkMode);
}

static BOOL TrainerCard_IsLocked(TrainerCardWork *wk, int button) {
    if (wk->data->isLocked && button >= TRAINER_CARD_BUTTON_BADGES_OR_BLINK && button <= TRAINER_CARD_BUTTON_GREETING) {
        return TRUE;
    }
    return FALSE;
}

static int TrainerCard_TouchCard(TrainerCardWork *wk, int button) {
    if (TrainerCard_IsLocked(wk, button) == TRUE) {
        return TRAINER_CARD_INPUT_NONE;
    }
    switch (button) {
    case TRAINER_CARD_BUTTON_RETURN:
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_RETURN, 9, TRUE);
        GFL_SoundSEPlay(SEQ_SE_SW_CARD_04);
        GCTX_HIDSetUsingTouch(TRUE);
        return TRAINER_CARD_INPUT_RETURN;
    case TRAINER_CARD_BUTTON_EXIT:
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_EXIT, 8, TRUE);
        GFL_SoundSEPlay(SEQ_SE_SW_CARD_05);
        return TRAINER_CARD_INPUT_EXIT;
    case TRAINER_CARD_BUTTON_FLIP:
        GFL_HIDGetTouchHeldPoint(&wk->touchX, &wk->touchY);
        TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_FLIP, 23, TRUE);
        return TRAINER_CARD_INPUT_FLIP;
    case TRAINER_CARD_BUTTON_BADGES_OR_BLINK:
        if (wk->side != TRAINER_CARD_SIDE_FRONT) {
            if (wk->param->shownData->canEdit) {
                TrainerCard_PressPenButton(wk, wk->data->signBlinks);
                wk->data->signBlinks ^= 1;
                TrainerCard_LoadBackScreen(wk, wk->data->version);
                TrainerCard_SetSignBlink(wk, wk->data->signBlinks);
                GFL_SoundSEPlay(SEQ_SE_SW_CARD_02);
            }
        } else {
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_01);
            TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BADGES, 17, TRUE);
            return TRAINER_CARD_INPUT_BADGES;
        }
        break;
    case TRAINER_CARD_BUTTON_ZOOM:
        if (wk->side != TRAINER_CARD_SIDE_FRONT && !wk->data->signBlinks && wk->param->shownData->canEdit) {
            if (wk->zoomed == 0) {
                TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_ZOOM, 19, TRUE);
                GFL_SoundSEPlay(SEQ_SE_SW_CARD_10);
                wk->subSequence = STEP_ZOOM_IN_START;
            } else {
                TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_ZOOM, 21, TRUE);
                GFL_SoundSEPlay(SEQ_SE_SW_CARD_11);
                wk->subSequence = STEP_ZOOM_OUT_START;
            }
            return TRAINER_CARD_INPUT_ZOOM;
        }
        break;
    case TRAINER_CARD_BUTTON_BRUSH:
        if (wk->side != TRAINER_CARD_SIDE_FRONT && wk->param->shownData->canEdit && !wk->data->signBlinks) {
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_02);
            TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BRUSH, 9 - wk->brush * 2, TRUE);
            wk->brush ^= 1;
        }
        break;
    case TRAINER_CARD_BUTTON_SHORTCUT:
        TrainerCard_ToggleShortcut(wk);
        break;
    case TRAINER_CARD_BUTTON_UNION_VIEW:
        if (wk->side == TRAINER_CARD_SIDE_FRONT) {
            return TRAINER_CARD_INPUT_UNION_VIEW;
        }
        break;
    case TRAINER_CARD_BUTTON_PERSONALITY:
        if (wk->side == TRAINER_CARD_SIDE_FRONT) {
            return TRAINER_CARD_INPUT_PERSONALITY;
        }
        break;
    case TRAINER_CARD_BUTTON_GREETING:
        if (wk->side == TRAINER_CARD_SIDE_FRONT) {
            return TRAINER_CARD_INPUT_GREETING;
        }
        break;
    case TRAINER_CARD_BUTTON_MEDALS:
        if ((wk->rankFlags & TRAINER_CARD_RANK_FLAG_VISIBLE) && wk->side == TRAINER_CARD_SIDE_FRONT) {
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_01);
            TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_RANK, sTrainerCardRankAnimes[wk->rank], TRUE);
            return TRAINER_CARD_INPUT_MEDALS;
        }
        break;
    case TRAINER_CARD_BUTTON_SLIDE_RIGHT:
    case TRAINER_CARD_BUTTON_SLIDE_LEFT:
        break;
    }
    return TRAINER_CARD_INPUT_NONE;
}

// The buttons while the signature is zoomed
static int TrainerCard_TouchSign(TrainerCardWork *wk, int button) {
    switch (button) {
    case TRAINER_CARD_BUTTON_ZOOM:
        if (wk->side != TRAINER_CARD_SIDE_FRONT) {
            TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_ZOOM, 21, TRUE);
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_11);
            wk->subSequence = STEP_ZOOM_OUT_START;
            return TRAINER_CARD_INPUT_ZOOM;
        }
        break;
    case TRAINER_CARD_BUTTON_BRUSH:
        if (wk->side != TRAINER_CARD_SIDE_FRONT) {
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_02);
            TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_BRUSH, 9 - wk->brush * 2, TRUE);
            wk->brush ^= 1;
        }
        break;
    case TRAINER_CARD_BUTTON_SHORTCUT:
        TrainerCard_ToggleShortcut(wk);
        break;
    case TRAINER_CARD_BUTTON_SLIDE_RIGHT:
        if (wk->zoomSide == TRAINER_CARD_SIGN_HALF_LEFT) {
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_02);
            wk->subSequence = STEP_ZOOM_SLIDE_RIGHT_START;
            return TRAINER_CARD_INPUT_ZOOM;
        }
        break;
    case TRAINER_CARD_BUTTON_SLIDE_LEFT:
        if (wk->zoomSide == TRAINER_CARD_SIGN_HALF_RIGHT) {
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_02);
            wk->subSequence = STEP_ZOOM_SLIDE_LEFT_START;
            return TRAINER_CARD_INPUT_ZOOM;
        }
        break;
    case TRAINER_CARD_BUTTON_RETURN:
    case TRAINER_CARD_BUTTON_EXIT:
    case TRAINER_CARD_BUTTON_FLIP:
    case TRAINER_CARD_BUTTON_BADGES_OR_BLINK:
    case TRAINER_CARD_BUTTON_UNION_VIEW:
    case TRAINER_CARD_BUTTON_PERSONALITY:
    case TRAINER_CARD_BUTTON_GREETING:
        break;
    }
    return TRAINER_CARD_INPUT_NONE;
}

// What of the back's list is touched: 0 the list, 1 the up arrow, 2 the down arrow, or -1
static int TrainerCard_CheckScrollTouch(TrainerCardWork *wk, BOOL held) {
    int result = TRAINER_CARD_SCROLL_TOUCH_NONE;
    int hit;

    if (!held) {
        if (GFL_HIDGetTouchPressedRect(sTrainerCardListRect) == 0) {
            result = TRAINER_CARD_SCROLL_TOUCH_LIST;
        } else {
            hit = GFL_HIDGetTouchPressedRect(sTrainerCardArrowRects);
            if (hit == 0) {
                result = TRAINER_CARD_SCROLL_TOUCH_UP;
            } else if (hit == 1) {
                result = TRAINER_CARD_SCROLL_TOUCH_DOWN;
            }
        }
    } else {
        if (GFL_HIDGetTouchHeldRect(sTrainerCardListRect) == 0) {
            result = TRAINER_CARD_SCROLL_TOUCH_LIST;
        } else {
            hit = GFL_HIDGetTouchHeldRect(sTrainerCardArrowRects);
            if (hit == 0) {
                result = TRAINER_CARD_SCROLL_TOUCH_UP;
            } else if (hit == 1) {
                result = TRAINER_CARD_SCROLL_TOUCH_DOWN;
            }
        }
    }
    return result;
}

static void TrainerCard_ScrollRelease(TrainerCardWork *wk) {
    int hit = TrainerCard_CheckScrollTouch(wk, TRUE);

    if (wk->side != TRAINER_CARD_SIDE_FRONT && hit == TRAINER_CARD_SCROLL_TOUCH_NONE && wk->scrolled == 1) {
        TrainerCardBmp_DrawList(wk, wk->scroll, TRUE, TRAINER_CARD_LIST_COLOR_NORMAL);
        wk->scrolled = 0;
        wk->unk331C = 0;
        wk->scrollTouch = 0;
        TrainerCard_SetScrollArrows(wk, TRAINER_CARD_SCROLL_ARROWS_RELEASED);
    }
}

static void TrainerCard_ScrollTouch(TrainerCardWork *wk) {
    int trg = TrainerCard_CheckScrollTouch(wk, FALSE);
    int cont = TrainerCard_CheckScrollTouch(wk, TRUE);
    u32 x;
    u32 y;
    int min;
    int arrowMode;

    if (trg != TRAINER_CARD_SCROLL_TOUCH_NONE) {
        wk->scrollTouch = 1;
    }
    if (wk->scrollTouch == 0 || cont == TRAINER_CARD_SCROLL_TOUCH_NONE) {
        return;
    }
    if (trg == TRAINER_CARD_SCROLL_TOUCH_LIST) {
        if (GFL_HIDIsTouchPressed()) {
            GFL_HIDGetTouchPressedPoint(&x, &y);
            wk->dragY = y;
            wk->dragScroll = wk->scroll;
        }
    } else if (trg == TRAINER_CARD_SCROLL_TOUCH_UP) {
        wk->dragY = 16;
        wk->dragScroll = wk->scroll;
    } else if (trg == TRAINER_CARD_SCROLL_TOUCH_DOWN) {
        wk->dragY = 80;
        wk->dragScroll = wk->scroll;
    }
    if (cont == TRAINER_CARD_SCROLL_TOUCH_LIST) {
        if (GFL_HIDIsTouchHeld()) {
            GFL_HIDGetTouchHeldPoint(&x, &y);
            wk->scroll = wk->dragScroll - (wk->dragY - y);
        }
    } else {
        if (cont == TRAINER_CARD_SCROLL_TOUCH_UP) {
            wk->scroll += 8;
            TrainerCard_SetScrollArrows(wk, TRAINER_CARD_SCROLL_ARROWS_DOWN_HELD);
        } else if (cont == TRAINER_CARD_SCROLL_TOUCH_DOWN) {
            wk->scroll -= 8;
            TrainerCard_SetScrollArrows(wk, TRAINER_CARD_SCROLL_ARROWS_UP_HELD);
        }
        GFL_HIDGetTouchHeldPoint(&x, &y);
        wk->dragY = y;
        wk->dragScroll = wk->scroll;
    }
    min = -(wk->rowCount - 4) * TRAINER_CARD_ROW_HEIGHT;
    if (wk->scroll < min) {
        wk->scroll = min;
    } else if (wk->scroll > 0) {
        wk->scroll = 0;
    }
    if (wk->oldScroll != wk->scroll) {
        wk->scrolled = 1;
        TrainerCardBmp_DrawList(wk, wk->scroll, TRUE, TRAINER_CARD_LIST_COLOR_DRAGGED);
        GFL_SoundSEPlay(SEQ_SE_SW_CARD_07);
        if (cont == TRAINER_CARD_SCROLL_TOUCH_LIST) {
            arrowMode = TRAINER_CARD_SCROLL_ARROWS_UP_HELD;
            if (wk->scroll < wk->oldScroll) {
                arrowMode = TRAINER_CARD_SCROLL_ARROWS_DOWN_HELD;
            }
        } else if (cont == TRAINER_CARD_SCROLL_TOUCH_UP || cont == TRAINER_CARD_SCROLL_TOUCH_DOWN) {
            arrowMode = TRAINER_CARD_SCROLL_ARROWS_UP_HELD;
            if (wk->scroll < wk->oldScroll) {
                arrowMode = TRAINER_CARD_SCROLL_ARROWS_DOWN_HELD;
            }
        }
        TrainerCard_SetScrollArrows(wk, arrowMode);
        wk->rankAngle = 0x8000;
    } else {
        TrainerCard_SetScrollArrows(wk, TRAINER_CARD_SCROLL_ARROWS_IDLE);
        wk->rankAngle = 0x8000;
    }
    wk->oldScroll = wk->scroll;
}

static int TrainerCard_TouchInput(TrainerCardWork *wk) {
    int hit;
    int input;

    if (!wk->data->isOtherCard) {
        if (wk->zoomed == 0) {
            hit = GFL_HIDGetTouchPressedRect(sTrainerCardRects);
        } else {
            hit = GFL_HIDGetTouchPressedRect(sTrainerCardZoomedRects);
        }
    } else {
        hit = GFL_HIDGetTouchPressedRect(sTrainerCardOtherRects);
        if (hit == TRAINER_CARD_OTHER_BUTTON_MEDALS) {
            hit = TRAINER_CARD_BUTTON_MEDALS;
        }
    }
    if (wk->zoomed == 0) {
        input = TrainerCard_TouchCard(wk, hit);
    } else {
        input = TrainerCard_TouchSign(wk, hit);
    }
    if (input == TRAINER_CARD_INPUT_NONE) {
        if (wk->side != TRAINER_CARD_SIDE_FRONT) {
            if (wk->zoomed == 0) {
                TrainerCard_ScrollTouch(wk);
                TrainerCard_ReadPen(wk, 0);
            } else {
                TrainerCard_ReadPen(wk, 1);
            }
        }
        return TRAINER_CARD_INPUT_NONE;
    }
    return input;
}

static int TrainerCard_Input(TrainerCardWork *wk) {
    TrainerCard_CheckInputMode(wk);
    TrainerCard_ScrollRelease(wk);
    TrainerCard_CheckPenRelease(wk);
    if (wk->touchMode == TRUE) {
        return TrainerCard_TouchInput(wk);
    }
    return TrainerCard_KeyInput(wk);
}

static void TrainerCard_HandleInput(TrainerCardWork *wk, int input, u32 *state) {
    switch (input) {
    case TRAINER_CARD_INPUT_FLIP:
        wk->subSequence = STEP_FLIP_START;
        *state = TRAINER_CARD_SEQUENCE_FLIP;
        break;
    case TRAINER_CARD_INPUT_ZOOM:
        if (wk->param->shownData->canEdit) {
            *state = TRAINER_CARD_SEQUENCE_ZOOM;
        }
        break;
    case TRAINER_CARD_INPUT_GREETING:
        if (wk->param->shownData->canEdit) {
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_02);
            wk->subSequence = 0;
            *state = TRAINER_CARD_SEQUENCE_GREETING;
        }
        break;
    case TRAINER_CARD_INPUT_RETURN:
        *state = TRAINER_CARD_SEQUENCE_RETURN;
        wk->param->next = TRAINER_CARD_NEXT_END;
        wk->param->result = 0;
        break;
    case TRAINER_CARD_INPUT_EXIT:
        *state = TRAINER_CARD_SEQUENCE_EXIT;
        wk->param->next = TRAINER_CARD_NEXT_END;
        wk->param->result = 1;
        break;
    case TRAINER_CARD_INPUT_UNION_VIEW:
        if (wk->param->shownData->canEdit) {
            TimeSigSave_SetUnionViewChanged(getTimeSigSaveBlock(wk->param->gameData));
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_02);
            TrainerCard_NextUnionView(wk->data);
            TrainerCardBmp_DrawUnionView(wk, wk->data->unionView, TRUE);
        }
        break;
    case TRAINER_CARD_INPUT_PERSONALITY:
        if (wk->param->shownData->canEdit) {
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_02);
            wk->data->personality++;
            if (wk->data->personality > 24) {
                wk->data->personality = 0;
            }
            TrainerCardBmp_DrawPersonality(wk, wk->data->personality, TRUE);
        }
        break;
    case TRAINER_CARD_INPUT_BADGES:
        wk->subSequence = 0;
        *state = TRAINER_CARD_SEQUENCE_BADGES;
        break;
    case TRAINER_CARD_INPUT_MEDALS:
        wk->subSequence = 0;
        *state = TRAINER_CARD_SEQUENCE_MEDALS;
        break;
    }
}

static void TrainerCard_VBlank(TCB *tcb, void *data) {
    TrainerCardWork *wk = data;
    int y;

    TrainerCard_AnimatePalette(wk);
    y = -(wk->frame / 2);
    GFL_BGSystemMoveBG(5, BG_MOVE_SET_X, y);
    GFL_BGSystemMoveBG(5, BG_MOVE_SET_Y, y);
    GFL_BGSystemMoveBG(3, BG_MOVE_SET_X, y);
    GFL_BGSystemMoveBG(3, BG_MOVE_SET_Y, y);
    if (wk->affineDirty) {
        TrainerCard_UpdateAffine(wk);
    }
    GFL_BGSystemUpdate();
    CellActorSystem_VBlank();
}

static void TrainerCard_ResetAffine(void) {
    MtxFx22 mtx;
    fx32 x = FX_Inv(FX32_ONE);
    fx32 y = FX_Inv(FX32_ONE);

    mtx._00 = x;
    mtx._01 = 0;
    mtx._10 = 0;
    mtx._11 = y;
    OS_WaitVBlankIntr();
    G2S_SetBG2Affine(&mtx, 128, 96, 0, 0);
    G2S_SetBG3Affine(&mtx, 128, 96, 0, 0);
    OS_WaitVBlankIntr();
    G2_SetBG3Affine(&mtx, 128, 0, 0, 0);
}

// The trainer's picture on the front
static void TrainerCard_DrawTrainer(TrainerCardWork *wk) {
    GFL_BGSystemLoadChar(7, wk->charData->pRawData, wk->charData->szByte, 0);
    GFL_BGSystemLoadScriptArea(7, 21, 2, 10, 11, wk->screenData->rawData, 21, 2, wk->screenData->screenWidth / 8,
                               wk->screenData->screenHeight / 8);
    GFL_BGSystemLoadScript(7);
}

static void TrainerCard_ClearSignArea(TrainerCardWork *wk) {
    GFL_BGSystemFillScriptArea(7, 0, 20, 6, 6, 9, 16);
}

// The signature of the save, a bit for each pixel, as 8-bit characters
static void TrainerCard_UnpackSign(const u8 *src, u8 *dest) {
    int i;

    for (i = 0; i < TRAINER_CARD_SIGN_PIXELS; i++) {
        u8 row = (i / 8) % 8;
        u8 bit = i % 8;

        if ((src[(i / 64) * 8 + row] >> bit) & 1) {
            dest[i] = 7;
        }
    }
}

static void TrainerCard_PackSign(const u8 *src, u8 *dest) {
    int i;
    int bit;
    int byte;

    for (i = 0; i < TRAINER_CARD_SIGN_BYTES; i++) {
        byte = 0;
        for (bit = 0; bit < 8; bit++) {
            byte |= (src[i * 8 + bit] & 1) << bit;
        }
        dest[i] = byte;
    }
}

// The screen of the signature's 24x8 characters: all of it (2), or only one of the two frames of the eraser's
// blinking (0 and 1)
static void TrainerCard_SetSignScreen(u32 bg, int mode) {
    u16 *screen = GFL_BGSystemIsScriptHeapExists(bg);
    u8 x;
    u8 y;
    u16 tile;

    for (y = 0; y < 8; y++) {
        for (x = 0; x < 24; x++) {
            screen[(y + 11) * 32 + x + 4] = 0;
        }
    }
    tile = 0;
    switch (mode) {
    case TRAINER_CARD_SIGN_FRAME_FULL:
        for (y = 0; y < 8; y++) {
            for (x = 0; x < 24; x++) {
                tile++;
                screen[(y + 11) * 32 + x + 4] = tile;
            }
        }
        break;
    case TRAINER_CARD_SIGN_FRAME_LEFT:
        for (y = 0; y < 8; y++) {
            for (x = 0; x < 12; x++) {
                tile++;
                screen[(y + 11) * 32 + x + 10] = tile;
            }
            tile += 12;
        }
        break;
    case TRAINER_CARD_SIGN_FRAME_RIGHT:
        tile += 12;
        for (y = 0; y < 8; y++) {
            for (x = 0; x < 12; x++) {
                tile++;
                screen[(y + 11) * 32 + x + 10] = tile;
            }
            tile += 12;
        }
        break;
    }
    GFL_BGSystemQueueScriptLoad(bg);
}

static void TrainerCard_LoadSign(u32 bg, const u8 *pixels, u8 mode) {
    GFL_BGSystemLoadChar(bg, pixels, TRAINER_CARD_SIGN_PIXELS, 1);
    TrainerCard_SetSignScreen(bg, mode);
}

static void TrainerCard_UpdateSignBlink(TrainerCardWork *wk) {
    if (wk->side != TRAINER_CARD_SIDE_FRONT && wk->data->signBlinks) {
        wk->blinkCount++;
        if (wk->blinkCount > 20) {
            wk->blinkMode ^= 1;
            TrainerCard_SetSignScreen(7, wk->blinkMode);
            wk->blinkCount = 0;
        }
    }
}

static void TrainerCard_AnimatePalette(TrainerCardWork *wk) {
    u16 *colors = wk->paletteData->pRawData;

    wk->paletteFrame++;
    if (wk->paletteFrame > 8) {
        wk->paletteFrame = 0;
    }
    if (wk->paletteFrame == 0) {
        GXS_LoadBGPltt(colors + 3, 6, 4);
    } else if (wk->paletteFrame == 4) {
        GXS_LoadBGPltt(colors + 5, 6, 4);
    }
}

// Ends a stroke when the pen leaves the signature's surroundings
static void TrainerCard_CheckPenRelease(TrainerCardWork *wk) {
    if ((wk->side != TRAINER_CARD_SIDE_FRONT && wk->zoomed == 0 &&
         GFL_HIDGetTouchHeldRect(sTrainerCardSignRelease) != 0) ||
        (wk->zoomed == 1 && GFL_HIDGetTouchHeldRect(sTrainerCardZoomedSignRelease) != 0)) {
        wk->penTouch = 0;
    }
}

static void TrainerCard_ReadPen(TrainerCardWork *wk, int zoomed) {
    u32 x;
    u32 y;

    if (wk->data->isLocked || wk->data->signBlinks == TRUE) {
        return;
    }
    if (GFL_HIDGetTouchHeldPoint(&x, &y)) {
        if (zoomed == 0) {
            if (GFL_HIDGetTouchPressedRect(sTrainerCardSignRect) == 0) {
                wk->penTouch = 1;
            }
            if (wk->penTouch != 0 && GFL_HIDGetTouchRectAt(sTrainerCardSignRect, x, y) == 0) {
                wk->pen.x = x;
                wk->pen.y = y;
                wk->pen.brush = wk->brush;
                wk->pen.on = 1;
                if (x < 128) {
                    wk->zoomSide = TRAINER_CARD_SIGN_HALF_LEFT;
                } else {
                    wk->zoomSide = TRAINER_CARD_SIGN_HALF_RIGHT;
                }
            } else {
                wk->pen.on = 0;
            }
        } else {
            if (GFL_HIDGetTouchPressedRect(sTrainerCardZoomedSignRect) == 0) {
                wk->penTouch = 1;
            }
            if (wk->penTouch != 0 && GFL_HIDGetTouchRectAt(sTrainerCardZoomedSignRect, x, y) == 0) {
                wk->pen.x = (x - 32 + wk->zoomSide * 192) / 2 + 32;
                wk->pen.y = (y - 24) / 2 + 88;
                wk->pen.brush = wk->brush;
                wk->pen.on = 1;
            } else {
                wk->pen.on = 0;
            }
        }
    } else {
        wk->pen.on = 0;
    }
    wk->penNew.x = wk->pen.x;
    wk->penNew.y = wk->pen.y;
    wk->penNew.brush = wk->pen.brush;
    wk->penNew.on = wk->pen.on;
}

// Stamps a 4x4 brush on the signature's characters. On the zoomed signature only the half shown is drawn on
static void TrainerCard_DrawBrush(u8 *pixels, const u8 *brush, int x, int y, int width, int height, int zoomed,
                                  int zoomSide) {
    int px;
    int py;
    int i;
    int j;
    int n = 0;
    int offset;

    for (j = 0; j < 4; j++) {
        py = y + j;
        for (i = 0; i < 4; i++) {
            px = x + i;
            if (px < 0 || py < 0) {
                n++;
                continue;
            }
            if (px >= width || py >= height) {
                n++;
                continue;
            }
            if (zoomed == 1) {
                if ((zoomSide == TRAINER_CARD_SIGN_HALF_LEFT && px >= TRAINER_CARD_SIGN_WIDTH / 2) ||
                    (zoomSide == TRAINER_CARD_SIGN_HALF_RIGHT && px <= TRAINER_CARD_SIGN_WIDTH / 2 - 1)) {
                    n++;
                    continue;
                }
            }
            offset = px % 8 + ((py % 8) * 8 + (px / 8 + (py / 8) * (TRAINER_CARD_SIGN_WIDTH / 8)) * 64);
            if (brush[n] == TRAINER_CARD_BRUSH_PIXEL_DRAW) {
                pixels[offset] = 7;
            } else if (brush[n] == TRAINER_CARD_BRUSH_PIXEL_ERASE) {
                pixels[offset] = 0;
            }
            n++;
        }
    }
}

// Draws the stroke from the last point to (x, y) and returns how many brushes it took
static int TrainerCard_DrawLine(u8 *pixels, const u8 *brush, int x, int y, int *lastX, int *lastY, int first, int on,
                                int zoomed, int zoomSide) {
    int count = 0;
    int x0 = *lastX;
    int y0 = *lastY;
    int endX = x;
    int dx;
    int dy;
    int endY = y;
    int stepY;
    int stepX;
    int error;

    if (first == 0 && on == 0) {
        *lastX = x;
        *lastY = y;
        return count;
    }
    dx = x - x0;
    if (dx < 0) {
        dx = -dx;
    }
    dy = y - y0;
    if (dy < 0) {
        dy = -dy;
    }
    if (dx > dy) {
        if (x0 > x) {
            if (y0 > y) {
                stepY = 1;
            } else {
                stepY = -1;
            }
            endX = x0;
            x0 = x;
            y0 = y;
        } else {
            if (y0 < y) {
                stepY = 1;
            } else {
                stepY = -1;
            }
        }
        TrainerCard_DrawBrush(pixels, brush, x0, y0, TRAINER_CARD_SIGN_WIDTH, TRAINER_CARD_SIGN_HEIGHT, zoomed,
                              zoomSide);
        count++;
        error = dx >> 1;
        for (x0++; x0 <= endX; x0++) {
            error -= dy;
            if (error < 0) {
                error += dx;
                y0 += stepY;
            }
            TrainerCard_DrawBrush(pixels, brush, x0, y0, TRAINER_CARD_SIGN_WIDTH, TRAINER_CARD_SIGN_HEIGHT, zoomed,
                                  zoomSide);
            count++;
        }
    } else {
        if (y0 > y) {
            if (x0 > x) {
                stepX = 1;
            } else {
                stepX = -1;
            }
            endY = y0;
            y0 = y;
            x0 = x;
        } else {
            if (x0 < x) {
                stepX = 1;
            } else {
                stepX = -1;
            }
        }
        TrainerCard_DrawBrush(pixels, brush, x0, y0, TRAINER_CARD_SIGN_WIDTH, TRAINER_CARD_SIGN_HEIGHT, zoomed,
                              zoomSide);
        count++;
        error = dy >> 1;
        for (y0++; y0 <= endY; y0++) {
            error -= dx;
            if (error < 0) {
                error += dy;
                x0 += stepX;
            }
            TrainerCard_DrawBrush(pixels, brush, x0, y0, TRAINER_CARD_SIGN_WIDTH, TRAINER_CARD_SIGN_HEIGHT, zoomed,
                                  zoomSide);
            count++;
        }
    }
    *lastX = x;
    *lastY = y;
    return count;
}

static void TrainerCard_CopyPen(TrainerCardPen *src, TrainerCardPen *dest) {
    dest->x = src->x;
    dest->y = src->y;
    dest->brush = src->brush;
    dest->on = src->on;
}

// Draws the stroke up to where the pen is now, and returns how many brushes it took
static int TrainerCard_DrawPen(u8 *pixels, TrainerCardPen *pen, TrainerCardPen *old, BOOL load, const u8 *loadSrc,
                               u8 zoomed, u8 zoomSide) {
    int lastX;
    int lastY;
    BOOL drawn = FALSE;
    int count = 0;
    int offset = zoomed == 0 ? 4 : 2;
    if (pen->on) {
        if (old->on) {
            lastX = old->x - 32 - offset;
            lastY = old->y - 90;
        }
        count = TrainerCard_DrawLine(pixels, sTrainerCardBrushes[zoomed][pen->brush], pen->x - 32 - offset, pen->y - 90,
                                     &lastX, &lastY, 0, old->on, zoomed, zoomSide);
        drawn = TRUE;
    }
    if (drawn && load) {
        GFL_BGSystemLoadChar(7, loadSrc, TRAINER_CARD_SIGN_PIXELS, 1);
    }
    TrainerCard_CopyPen(pen, old);
    pen->on = 0;
    return count;
}

static void TrainerCard_SetActorVisible(TrainerCardWork *wk, int actor, BOOL visible) {
    TrainerCardObj_SetVisible(&wk->obj, actor, visible);
}

// Shows the actors of the front (0), of the back (1) or of neither while the card moves (2)
static void TrainerCard_SetSideActors(TrainerCardWork *wk, int mode, BOOL canEdit) {
    int i;
    BOOL anime = FALSE;

    if (mode == TRAINER_CARD_SIDE_FRONT) {
        for (i = 0; i < 5; i++) {
            TrainerCard_SetActorVisible(wk, TRAINER_CARD_ACTOR_SIDE + i, sTrainerCardSideActors[canEdit][mode][i]);
        }
        if (wk->rankFlags & TRAINER_CARD_RANK_FLAG_VISIBLE) {
            TrainerCard_SetActorVisible(wk, TRAINER_CARD_ACTOR_RANK, TRUE);
        }
        anime = TRUE;
    } else if (mode == TRAINER_CARD_SIDE_BACK) {
        for (i = 0; i < 6; i++) {
            TrainerCard_SetActorVisible(wk, TRAINER_CARD_ACTOR_SIDE + i, sTrainerCardSideActors[canEdit][mode][i]);
        }
        TrainerCard_SetScrollArrows(wk, TRAINER_CARD_SCROLL_ARROWS_IDLE);
        anime = TRUE;
    } else {
        for (i = 0; i < 6; i++) {
            TrainerCard_SetActorVisible(wk, TRAINER_CARD_ACTOR_SIDE + i, sTrainerCardSideActors[canEdit][mode][i]);
        }
    }
    TrainerCard_SetRankAnim(wk, anime);
}

// The rank that the medals earned, which a card of the other versions shows one higher at the top
static void TrainerCard_InitRank(TrainerCardWork *wk) {
    int rank;

    if (TrainerCardData_GetMedalCount(wk->param->data) == 0) {
        wk->rankFlags &= ~TRAINER_CARD_RANK_FLAG_VISIBLE;
        TrainerCard_SetActorVisible(wk, TRAINER_CARD_ACTOR_RANK, FALSE);
        return;
    }
    rank = TrainerCardData_GetMedalRank(wk->param->data);
    if (rank >= 4) {
        rank = 4;
        if (wk->data->version != VERSION_BLACK2) {
            rank = 5;
        }
    }
    wk->rank = rank;
    TrainerCardObj_SetAnim(&wk->obj, TRAINER_CARD_ACTOR_RANK, sTrainerCardRankAnimes[rank], TRUE);
    wk->rankFlags |= TRAINER_CARD_RANK_FLAG_VISIBLE;
}

static void TrainerCard_LoadRankPalette(TrainerCardWork *wk) {
    NNSG2dPaletteData *palette;
    void *file = GFL_G2DIOReadNCLR(ARCID_TRAINER_CARD_GRA, 15, &palette, HEAPID_TRAINER_CARD_SCREEN);
    u16 *colors = palette->pRawData;

    MI_CpuCopy8(colors, wk->rankPalette[0], 0x20);
    MI_CpuCopy8(colors + 16, wk->rankPalette[1], 0x20);
    GFL_HeapFree(file);
    wk->rankAngle = 0;
    TrainerCard_SetRankAnim(wk, TRUE);
}

// Fades two colors of the rank's palette between its two versions
static void TrainerCard_AnimateRankPalette(TrainerCardWork *wk) {
    int i;
    s16 ratio;

    if (wk->rankFlags & TRAINER_CARD_RANK_FLAG_PALETTE_ANIM) {
        wk->rankAngle += 0x200;
        if (wk->rankAngle >= 0x10000) {
            wk->rankAngle -= 0x10000;
        }
        ratio = (FX_SinCosTable_[(wk->rankAngle >> 4) * 2 + 1] + 0x1000) / 2;
        for (i = 0; i < 16; i++) {
            u16 from = wk->rankPalette[0][i];
            u16 to = wk->rankPalette[1][i];
            u8 r = from & 0x1f;
            u8 g = (from & 0x3e0) >> 5;
            u8 b = (from & 0x7c00) >> 10;
            u8 trainer = to & 0x1f;
            u8 tg = (to & 0x3e0) >> 5;
            u8 tb = (to & 0x7c00) >> 10;

            if (i == 12 || i == 13) {
                r = r + ((trainer - r) * ratio >> 12);
                g = g + ((tg - g) * ratio >> 12);
                b = b + ((tb - b) * ratio >> 12);
            }
            wk->rankPaletteOut[i] = GX_RGB(r, g, b);
        }
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_SUB, 0, wk->rankPaletteOut, 0x20);
    }
}

static void TrainerCard_SetRankAnim(TrainerCardWork *wk, int on) {
    if (on == TRUE) {
        wk->rankFlags |= TRAINER_CARD_RANK_FLAG_PALETTE_ANIM;
    } else {
        wk->rankFlags &= ~TRAINER_CARD_RANK_FLAG_PALETTE_ANIM;
    }
}

// The scroll arrows: the up arrow held (0), the down arrow held (1), or both at rest (2 and 3). An arrow that can't
// scroll further is greyed out
static void TrainerCard_SetScrollArrows(TrainerCardWork *wk, int mode) {
    int end = TRAINER_CARD_SCROLL_LIMIT_NONE;
    int anime;

    if (wk->scroll <= -(wk->rowCount - 4) * TRAINER_CARD_ROW_HEIGHT) {
        end = TRAINER_CARD_SCROLL_LIMIT_BOTTOM;
    } else if (wk->scroll >= 0) {
        end = TRAINER_CARD_SCROLL_LIMIT_TOP;
    }
    if (mode == TRAINER_CARD_SCROLL_ARROWS_UP_HELD) {
        anime = 2;
        if (end != TRAINER_CARD_SCROLL_LIMIT_TOP) {
            anime = 1;
        }
        TrainerCardObj_SetAnimPalette(&wk->obj, TRAINER_CARD_ACTOR_SCROLL_UP,
                                      sTrainerCardArrowAnimes[0][anime].sequence, TRUE,
                                      sTrainerCardArrowAnimes[0][anime].palette);
    } else if (mode == TRAINER_CARD_SCROLL_ARROWS_DOWN_HELD) {
        anime = 2;
        if (end != TRAINER_CARD_SCROLL_LIMIT_BOTTOM) {
            anime = 1;
        }
        TrainerCardObj_SetAnimPalette(&wk->obj, TRAINER_CARD_ACTOR_SCROLL_DOWN,
                                      sTrainerCardArrowAnimes[1][anime].sequence, TRUE,
                                      sTrainerCardArrowAnimes[1][anime].palette);
    } else if (mode == TRAINER_CARD_SCROLL_ARROWS_RELEASED || mode == TRAINER_CARD_SCROLL_ARROWS_IDLE) {
        anime = 2;
        if (end != TRAINER_CARD_SCROLL_LIMIT_TOP) {
            anime = 0;
        }
        TrainerCardObj_SetAnimPalette(&wk->obj, TRAINER_CARD_ACTOR_SCROLL_UP,
                                      sTrainerCardArrowAnimes[0][anime].sequence, TRUE,
                                      sTrainerCardArrowAnimes[0][anime].palette);
        anime = 2;
        if (end != TRAINER_CARD_SCROLL_LIMIT_BOTTOM) {
            anime = 0;
        }
        TrainerCardObj_SetAnimPalette(&wk->obj, TRAINER_CARD_ACTOR_SCROLL_DOWN,
                                      sTrainerCardArrowAnimes[1][anime].sequence, TRUE,
                                      sTrainerCardArrowAnimes[1][anime].palette);
    }
}
