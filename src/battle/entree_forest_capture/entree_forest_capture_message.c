// The ROM names this file pdc_msg.c.
// The Entree Forest capture's message window (overlay 172): the messages of the scene, in the box on the bottom
// screen's BG 1, which fades in and out by alpha blending. The name is the ROM's string, from GFL_HeapAllocate's assert

#include "types.h"
#include "battle/entree_forest_capture/entree_forest_capture_message.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/game/game_config.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_word_set.h"
#include "text/system/entree_forest_capture.h"

// The BG of the message window
#define PDC_MESSAGE_BG 1
// The window's fade, in 1/4096ths of a blend coefficient per frame
enum {
    PDC_MESSAGE_FADE_SHOWN,
    PDC_MESSAGE_FADE_OUT,
    PDC_MESSAGE_FADE_HIDDEN,
    PDC_MESSAGE_FADE_IN,
    PDC_MESSAGE_FADE_IN_START,
};
// The steps of PdcMessage_Step
enum {
    PDC_MESSAGE_STEP_FADE_IN_START,
    PDC_MESSAGE_STEP_FADE_IN,
    PDC_MESSAGE_STEP_PRINT,
    PDC_MESSAGE_STEP_WAIT_KEY,
    PDC_MESSAGE_STEP_WAIT,
    PDC_MESSAGE_STEP_NEXT_PAGE,
    PDC_MESSAGE_STEP_DONE,
};

typedef struct {
    BmpWindow *win;
    s32 evA; // the blend coefficient of the window, with 12 fractional bits
    s32 evB; // and of what is behind it
    s32 evADelta;
    s32 evBDelta;
    u8 state;
    u8 frames;
} PdcMessageFade;

struct PdcMessage {
    PrintStream *stream;
    PdcMessageFade fade;
    BmpWindow *win;
    MessageData *messageData;
    Font *font;
    TCBExManager *tcbManager;
    StringBuf *stringBuffer;
    WordSet *wordSet;
    s32 printWait;
    u8 instant; // printed at once, not a character at a time
    u8 step;
    u8 finished; // set once when the stream is done, for PdcMessage_ConsumeFinished
    u32 streamState;
    u16 timer;
    u16 timerReset;
    HeapID heapId;
};

static void PdcMessage_Print(PdcMessage *msg, int waitFrames);
static void PdcMessageFade_Init(PdcMessageFade *fade, BmpWindow *win);
static void PdcMessageFade_StartOut(PdcMessageFade *fade);
static void PdcMessageFade_StartIn(PdcMessageFade *fade, u8 instant);
static BOOL PdcMessageFade_Update(PdcMessageFade *fade);

static const BGSetup sMessageBGSetup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x4800),
    GX_BG_CHARBASE(0x10000),
    0x8000,
    GX_BG_EXTPLTT_01,
    0,
    GX_BG_AREAOVER_XLU,
    0,
};

PdcMessage *PdcMessage_Create(Font *font, const Config *config, TCBExManager *tcbManager, HeapID heapId) {
    PdcMessage *msg = GFL_HeapAllocate(heapId, sizeof(PdcMessage), TRUE, "pdc_msg.c", 130);
    u32 frameChar;

    GFL_BGSystemCreateBG(PDC_MESSAGE_BG, &sMessageBGSetup, BGMODE_TEXT);
    msg->heapId = heapId;
    msg->tcbManager = tcbManager;
    msg->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_ENTREE_FOREST_CAPTURE, msg->heapId);
    msg->font = font;
    msg->printWait = TextSpeed_GetWait(Config_GetTextSpeed(config));
    msg->stringBuffer = GFL_StringBufCreate(256, heapId);
    msg->wordSet = GFL_WordSetSystemCreateDefault(heapId);
    GFL_BGSystemFillScriptArea(PDC_MESSAGE_BG, 0, 0, 0, 32, 32, 17);
    GFL_BGSystemFillChar(PDC_MESSAGE_BG, 0, 1, 0);
    frameChar = GFL_BGSystemLoadNCGRDynamic(ARCID_BTLV, 0x164, PDC_MESSAGE_BG, 0, FALSE, msg->heapId);
    PaletteFade_LoadNCLREx(BattleViewEffect_GetPaletteFade(), 11, 0x165, msg->heapId, 0, 0x20, 0, 0);
    msg->win = BmpWindow_CreateDynamic(PDC_MESSAGE_BG, 1, 19, 30, 4, 0, 0);
    BmpWindow_FlushMap(msg->win);
    BmpWindow_MakeFrameScreen(msg->win, frameChar, 0);
    GFL_BGSystemLoadScript(PDC_MESSAGE_BG);
    GFL_BGSystemSetBGEnabled(PDC_MESSAGE_BG, FALSE);
    PdcMessageFade_Init(&msg->fade, msg->win);
    return msg;
}

void PdcMessage_Free(PdcMessage *msg) {
    GFL_StringBufFree(msg->stringBuffer);
    GFL_WordSetSystemFree(msg->wordSet);
    if (msg->stream != NULL) {
        PrintStream_Delete(msg->stream);
    }
    GFL_BGSystemReleaseBG(PDC_MESSAGE_BG);
    GFL_MessageDataFree(msg->messageData);
    BmpWindow_Free(msg->win);
    GFL_HeapFree(msg);
}

void PdcMessage_StartSawDream(PdcMessage *msg, PdcWork *pdc) {
    StringBuf *src =
        GFL_MessageDataLoadStringBufferNew(msg->messageData, EntreeForestCapture_Text_PokemonSawDreamAppeared);

    loadPokemonNicknameToStringBuffer(msg->wordSet, 0, PdcWork_GetPkm(pdc));
    GFL_WordSetFormatStringBuffer(msg->wordSet, msg->stringBuffer, src);
    PdcMessage_Print(msg, 80);
    GFL_StringBufFree(src);
}

void PdcMessage_StartWhatWill(PdcMessage *msg, PdcWork *pdc) {
    StringBuf *src = GFL_MessageDataLoadStringBufferNew(msg->messageData, EntreeForestCapture_Text_WhatWill);

    copyVarForText(msg->wordSet, 0, PdcWork_GetPlayerInfo(pdc));
    GFL_WordSetFormatStringBuffer(msg->wordSet, msg->stringBuffer, src);
    PdcMessage_Print(msg, 0);
    GFL_StringBufFree(src);
}

void PdcMessage_StartComeHere(PdcMessage *msg, PdcWork *pdc) {
    StringBuf *src = GFL_MessageDataLoadStringBufferNew(msg->messageData, EntreeForestCapture_Text_ComeHere);

    loadPokemonNicknameToStringBuffer(msg->wordSet, 0, PdcWork_GetPkm(pdc));
    GFL_WordSetFormatStringBuffer(msg->wordSet, msg->stringBuffer, src);
    PdcMessage_Print(msg, 80);
    GFL_StringBufFree(src);
}

void PdcMessage_StartJoinedParty(PdcMessage *msg, PdcWork *pdc) {
    StringBuf *src = GFL_MessageDataLoadStringBufferNew(msg->messageData, EntreeForestCapture_Text_YesHasJoinedParty);

    loadPokemonNicknameToStringBuffer(msg->wordSet, 0, PdcWork_GetPkm(pdc));
    GFL_WordSetFormatStringBuffer(msg->wordSet, msg->stringBuffer, src);
    PdcMessage_Print(msg, 80);
    GFL_StringBufFree(src);
}

void PdcMessage_StartLeft(PdcMessage *msg, PdcWork *pdc) {
    StringBuf *src = GFL_MessageDataLoadStringBufferNew(msg->messageData, EntreeForestCapture_Text_Left);

    copyVarForText(msg->wordSet, 0, PdcWork_GetPlayerInfo(pdc));
    GFL_WordSetFormatStringBuffer(msg->wordSet, msg->stringBuffer, src);
    PdcMessage_Print(msg, 80);
    GFL_StringBufFree(src);
}

BOOL PdcMessage_Step(PdcMessage *msg) {
    switch (msg->step) {
    case PDC_MESSAGE_STEP_FADE_IN_START:
        PdcMessageFade_StartIn(&msg->fade, msg->instant);
        msg->step++;
        // fallthrough
    case PDC_MESSAGE_STEP_FADE_IN:
        if (!PdcMessageFade_Update(&msg->fade)) {
            break;
        }
        if (msg->instant) {
            msg->step = PDC_MESSAGE_STEP_DONE;
            break;
        }
        if (msg->stream != NULL) {
            PrintStream_Resume(msg->stream);
        }
        msg->step++;
        // fallthrough
    case PDC_MESSAGE_STEP_PRINT:
        if (msg->stream != NULL) {
            msg->streamState = PrintStream_GetState(msg->stream);
            if (msg->streamState != PRINT_STREAM_RUNNING) {
                msg->step = PDC_MESSAGE_STEP_WAIT_KEY;
                if (msg->streamState == PRINT_STREAM_DONE) {
                    msg->finished = TRUE;
                }
            }
            break;
        }
        return TRUE;
    case PDC_MESSAGE_STEP_WAIT_KEY:
        if ((GCTX_HIDGetPressedKeys() & 3) || GFL_HIDIsTouchPressed()) {
            msg->timer = 0;
        }
        if (msg->timer != 0) {
            msg->timer--;
        } else {
            msg->step = PDC_MESSAGE_STEP_NEXT_PAGE;
        }
        break;
    case PDC_MESSAGE_STEP_WAIT:
        if (msg->timer != 0) {
            msg->timer--;
        } else {
            msg->step = PDC_MESSAGE_STEP_NEXT_PAGE;
        }
        break;
    case PDC_MESSAGE_STEP_NEXT_PAGE:
        if (msg->streamState == PRINT_STREAM_DONE) {
            GFL_TextRndResetColorIndexLUT();
            PrintStream_Delete(msg->stream);
            msg->stream = NULL;
            msg->step = PDC_MESSAGE_STEP_DONE;
            return TRUE;
        }
        PrintStream_Continue(msg->stream);
        msg->step = PDC_MESSAGE_STEP_PRINT;
        msg->timer = msg->timerReset;
        break;
    case PDC_MESSAGE_STEP_DONE:
        return TRUE;
    }
    return FALSE;
}

void PdcMessage_StartHide(PdcMessage *msg) {
    PdcMessageFade_StartOut(&msg->fade);
}

BOOL PdcMessage_IsHideDone(PdcMessage *msg) {
    return PdcMessageFade_Update(&msg->fade);
}

BOOL PdcMessage_ConsumeFinished(PdcMessage *msg) {
    if (msg->finished) {
        msg->finished = FALSE;
        return TRUE;
    }
    return FALSE;
}

static void PdcMessage_Print(PdcMessage *msg, int waitFrames) {
    GFL_BitmapFill(BmpWindow_GetBitmap(msg->win), 12);
    GFL_TextRndUpdateColorIndexLUT(1, 9, 12);
    GFL_BGSystemSetBGEnabled(PDC_MESSAGE_BG, TRUE);
    if (waitFrames != 0) {
        msg->stream = PrintStream_Create(msg->win, 0, 0, msg->stringBuffer, msg->font, msg->printWait, msg->tcbManager,
                                         0, msg->heapId, 12);
        PrintStream_Pause(msg->stream);
        msg->instant = FALSE;
    } else {
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(msg->win), 0, 0, msg->stringBuffer, msg->font);
        BmpWindow_FlushMap(msg->win);
        GFL_BGSystemLoadScript(PDC_MESSAGE_BG);
        BmpWindow_FlushChar(msg->win);
        msg->instant = TRUE;
    }
    msg->step = PDC_MESSAGE_STEP_FADE_IN_START;
    msg->timer = waitFrames;
    msg->timerReset = waitFrames;
    msg->finished = FALSE;
}

static void PdcMessageFade_Init(PdcMessageFade *fade, BmpWindow *win) {
    fade->win = win;
    fade->state = PDC_MESSAGE_FADE_SHOWN;
    fade->evA = 31 << 12;
    fade->evB = 7 << 12;
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1,
                       GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 |
                           GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD,
                       31, 7);
}

// Fades the window out
static void PdcMessageFade_StartOut(PdcMessageFade *fade) {
    if (fade->state == PDC_MESSAGE_FADE_SHOWN || fade->state == PDC_MESSAGE_FADE_IN) {
        fade->evA = 31 << 12;
        fade->evB = 7 << 12;
        fade->evADelta = -0x52aa;
        fade->evBDelta = 6 << 10;
        fade->frames = 6;
        fade->state = PDC_MESSAGE_FADE_OUT;
    }
}

// Fades the window in, after clearing it when the message is printed a character at a time
static void PdcMessageFade_StartIn(PdcMessageFade *fade, u8 instant) {
    if (fade->state == PDC_MESSAGE_FADE_OUT || fade->state == PDC_MESSAGE_FADE_HIDDEN) {
        if (!instant) {
            GFL_BitmapFill(BmpWindow_GetBitmap(fade->win), 12);
            BmpWindow_FlushChar(fade->win);
        }
        fade->evA = 0;
        fade->evB = 1 << 16;
        fade->evADelta = 0x52aa;
        fade->evBDelta = -0x1800;
        fade->frames = 6;
        fade->state = PDC_MESSAGE_FADE_IN_START;
    }
}

// Steps the fade a frame, which returns whether it is at rest
static BOOL PdcMessageFade_Update(PdcMessageFade *fade) {
    switch (fade->state) {
    case PDC_MESSAGE_FADE_HIDDEN:
        return TRUE;
    case PDC_MESSAGE_FADE_SHOWN:
        return TRUE;
    case PDC_MESSAGE_FADE_IN_START:
        fade->state = PDC_MESSAGE_FADE_IN;
        return FALSE;
    case PDC_MESSAGE_FADE_IN:
        if (fade->frames != 0) {
            fade->evA += fade->evADelta;
            fade->evB += fade->evBDelta;
            fade->frames--;
        } else {
            fade->evA = 31 << 12;
            fade->evB = 7 << 12;
            fade->state = PDC_MESSAGE_FADE_SHOWN;
        }
        break;
    case PDC_MESSAGE_FADE_OUT:
        if (fade->frames != 0) {
            fade->evA += fade->evADelta;
            fade->evB += fade->evBDelta;
            fade->frames--;
        } else {
            fade->evA = 0;
            fade->evB = 1 << 16;
            fade->state = PDC_MESSAGE_FADE_HIDDEN;
        }
        break;
    }
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1,
                       GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 |
                           GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD,
                       (u8)(fade->evA >> 12), (u8)(fade->evB >> 12));
    return FALSE;
}
