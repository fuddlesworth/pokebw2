// The ROM names this file pmsiv_edit.c.
#include "app/easy_chat/easy_chat_input_view_edit.h"
#include "types.h"
#include "app/easy_chat/easy_chat_input.h"
#include "app/easy_chat/easy_chat_input_view.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/os.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/easy_chat/easy_chat_input_param.h"
#include "system/easy_chat/easy_chat_word.h"
#include "system/ui/ui_bg_window_frame.h"
#include "system/ui/ui_bmp_cursor.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"

// The phrase input's edit area: the sentence or the words being written, drawn on BG0 of the upper screen and BG4 of
// the lower one, with a cursor on each screen and number words drawn as actors. The names are ours, guessed

// What the parser of the sentence's text finds next: text, a word's command, a new line, or the end
enum {
    PARSE_TEXT,
    PARSE_WORD,
    PARSE_NEWLINE,
    PARSE_END,
};

// The characters that end a run of text
#define CHAR_COMMAND 0xf000
#define CHAR_NEWLINE 0xfffe
#define CHAR_EOS 0xffff

// The message file of the phrase input's texts
#define EASY_CHAT_INPUT_VIEW_EDIT_MESSAGE_FILE TEXT_BANK_PMS_INPUT

typedef struct {
    StrBuf *str;
    const u16 *cur;
    u32 state;
    u16 param;
} EasyChatInputViewEditParser;

struct PMSIVEdit {
    PMSInputView *vwk;
    const PMSInputWork *mwk;
    const PMSInputData *dwk;
    // The area's window on each screen
    BmpWin *win[2];
    CellActor *cursor[2];
    // The actors that show number words, for each word place on each screen
    CellActor *numberActor[2][2];
    MsgData *msgData;
    StrBuf *str;
    BmpCursor *bmpCursor;
    ClActorPos wordPosition[2];
    u16 wordIndex[2];
    u32 wordCount;
    EasyChatInputViewEditParser parser;
    u16 palette[160];
    s16 frameY;
    s16 scrollY;
    u8 scrollCount;
    u8 scrollUp;
    int *keyMode;
    TCB *hblankTask;
    // Zeroed, never read
    u32 padding1A8;
    u32 padding1AC;
    TCB *vblankTask;
    BGWinFrame *frames;
    BOOL framesDirty;
};

static void EasyChatInputViewEdit_HBlankTask(TCB *tcb, void *data);
static void EasyChatInputViewEdit_VBlankTask(TCB *tcb, void *data);
static void EasyChatInputViewEdit_SetupPalette(PMSIVEdit *wk, ArcTool *arc);
static void EasyChatInputViewEdit_UpdatePalette(PMSIVEdit *wk);
static void EasyChatInputViewEdit_SetupWordPosition(PMSIVEdit *wk);
static void EasyChatInputViewEdit_SetupWordActors(PMSIVEdit *wk);
static void EasyChatInputViewEdit_SetupCursorActors(PMSIVEdit *wk);
static u32 EasyChatInputViewEdit_PrintSentence(PMSIVEdit *wk, BmpWin *win, u8 lcd);
static void EasyChatInputViewEdit_ParserInit(EasyChatInputViewEditParser *parser, PMSIVEdit *wk);
static void EasyChatInputViewEdit_ParserEnd(EasyChatInputViewEditParser *parser);
static u32 EasyChatInputViewEdit_ParserNext(EasyChatInputViewEditParser *parser, StrBuf *buf);
static void EasyChatInputViewEdit_GetWordRectPosition(const ClActorPos *pos, ClActorPos *out);
static void EasyChatInputViewEdit_GetWordCursorPosition(const ClActorPos *pos, ClActorPos *out);
static void EasyChatInputViewEdit_ClearWord(BmpWin *win, const ClActorPos *pos);
static void EasyChatInputViewEdit_PrintWord(PMSIVEdit *wk, BmpWin *win, const ClActorPos *pos, u16 word,
                                            CellActor *numberActor);
static void EasyChatInputViewEdit_SetCursorActive(PMSIVEdit *wk, BOOL active);
static u32 EasyChatInputViewEdit_GetBGEngine(u32 bg);

PMSIVEdit *EasyChatInputViewEdit_Create(PMSInputView *vwk, const PMSInputWork *mwk, const PMSInputData *dwk) {
    PMSIVEdit *wk = GFL_HeapAllocate(HEAPID_PMS_INPUT, sizeof(PMSIVEdit), TRUE, "pmsiv_edit.c", 211);

    wk->vwk = vwk;
    wk->mwk = mwk;
    wk->dwk = dwk;
    wk->keyMode = EasyChatInput_GetKeyModePtr(mwk);
    wk->cursor[0] = NULL;
    wk->cursor[1] = NULL;
    wk->hblankTask = NULL;
    wk->str = GFL_StrBufCreate(128, HEAPID_PMS_INPUT);
    wk->msgData =
        GFL_MsgSysLoadData(FALSE, ARCID_SYSTEM_MESSAGE, EASY_CHAT_INPUT_VIEW_EDIT_MESSAGE_FILE, HEAPID_PMS_INPUT);
    wk->bmpCursor = BmpCursor_Create(HEAPID_PMS_INPUT);
    wk->frameY = 0;
    wk->scrollY = 0;
    wk->padding1A8 = 0;
    wk->padding1AC = 0;
    wk->vblankTask = NULL;
    wk->frames = BGWinFrame_Create(1, 1, HEAPID_PMS_INPUT);
    return wk;
}

void EasyChatInputViewEdit_Delete(PMSIVEdit *wk) {
    BGWinFrame_Delete(wk->frames);
    if (wk->vblankTask) {
        GFL_TCBRemove(wk->vblankTask);
    }
    if (wk->hblankTask) {
        GFL_TCBRemove(wk->hblankTask);
    }
    if (wk->bmpCursor) {
        BmpCursor_Free(wk->bmpCursor);
    }
    if (wk->cursor[0]) {
        ClActor_Delete(wk->cursor[0]);
    }
    if (wk->cursor[1]) {
        ClActor_Delete(wk->cursor[1]);
    }
    if (wk->msgData) {
        GFL_MsgDataFree(wk->msgData);
    }
    if (wk->str) {
        GFL_StrBufFree(wk->str);
    }
    BmpWin_Free(wk->win[0]);
    BmpWin_Free(wk->win[1]);
    GFL_HeapFree(wk);
}

void EasyChatInputViewEdit_SetupGraphicDatas(PMSIVEdit *wk, ArcTool *arc) {
    EasyChatInputViewEdit_SetupPalette(wk, arc);
    loadBGScrToVramByFileNoReserveNegAlign(arc, 25, 0, 0, 0, FALSE, HEAPID_PMS_INPUT);
    loadBGScrToVramByFileNoReserveNegAlign(arc, 25, 4, 0, 0, FALSE, HEAPID_PMS_INPUT);
    wk->scrollY = -192;
    GFL_BGSysMoveBG(4, BG_MOVE_SET_Y, wk->scrollY);
    GFL_BGSysLoadArcNCGRStatic(arc, 14, 0, 0, 0, FALSE, HEAPID_PMS_INPUT);
    GFL_BGSysLoadArcNCGRStatic(arc, 14, 4, 0, 0, FALSE, HEAPID_PMS_INPUT);
    wk->win[0] = BmpWin_CreateDynamic(0, 3, 1, 28, 4, 0, TRUE);
    wk->win[1] = BmpWin_CreateDynamic(4, 3, 1, 28, 4, 0, TRUE);
    BmpWin_FlushMap(wk->win[0]);
    BmpWin_FlushMap(wk->win[1]);
    EasyChatInputViewEdit_SetupWordPosition(wk);
    EasyChatInputViewEdit_SetupWordActors(wk);
    EasyChatInputViewEdit_UpdateEditArea(wk);
    EasyChatInputViewEdit_SetupCursorActors(wk);
    BGWinFrame_InitFrame(wk->frames, 0, 0, 32, 6);
    BGWinFrame_LoadScreenArc(wk->frames, 0, arc, 25, FALSE);
    BGWinFrame_Put(wk->frames, 0, 0, 0);
    BGWinFrame_WriteBmpWin(wk->frames, 0, wk->win[0]);
    BGWinFrame_Show(wk->frames, 0);
    wk->framesDirty = FALSE;
}

static void EasyChatInputViewEdit_HBlankTask(TCB *tcb, void *data) {
    GX_GetVCount();
}

static void EasyChatInputViewEdit_VBlankTask(TCB *tcb, void *data) {
    PMSIVEdit *wk = data;

    wk->padding1A8 = 0;
    wk->padding1AC = 0;
    if (wk->framesDirty) {
        GFL_BGSysFillScrArea(0, 0, 0, 0, 32, 6, BGSYS_FILL_TILE_PALETTE);
        BGWinFrame_Put(wk->frames, 0, 0, -wk->frameY / 8);
        BGWinFrame_Show(wk->frames, 0);
        wk->framesDirty = FALSE;
    }
}

void EasyChatInputViewEdit_ScrollSet(PMSIVEdit *wk, BOOL up) {
    wk->scrollCount = 0;
    wk->scrollUp = up;
    if (wk->hblankTask) {
        GFL_TCBRemove(wk->hblankTask);
    }
    wk->hblankTask = GFL_HBlankTCBAdd(EasyChatInputViewEdit_HBlankTask, wk, 1);
    wk->padding1A8 = 0;
    wk->padding1AC = 0;
    if (wk->vblankTask) {
        GFL_TCBRemove(wk->vblankTask);
    }
    wk->vblankTask = GFL_VBlankTCBAdd(EasyChatInputViewEdit_VBlankTask, wk, 1);
}

BOOL EasyChatInputViewEdit_ScrollWait(PMSIVEdit *wk) {
    int step;
    int i, j;
    s16 y;

    if (wk->scrollCount > 5) {
        return TRUE;
    }
    if (wk->scrollUp) {
        step = -8;
    } else {
        step = 8;
    }
    wk->scrollY = wk->scrollY + step;
    wk->frameY = wk->frameY + step;
    GFL_BGSysMoveBG(4, BG_MOVE_SET_Y, wk->scrollY);
    for (i = 0; i < 2; i++) {
        y = ClActor_GetSurfacePosAxis(wk->cursor[i], i, 1) - step;
        ClActor_SetSurfacePosAxis(wk->cursor[i], y, i, 1);
        for (j = 0; j < 2; j++) {
            y = ClActor_GetSurfacePosAxis(wk->numberActor[j][i], i, 1) - step;
            ClActor_SetSurfacePosAxis(wk->numberActor[j][i], y, i, 1);
        }
    }
    wk->scrollCount++;
    // The count stops at 6, so the tasks are only removed by the next scroll or by EasyChatInputViewEdit_Delete
    if (wk->scrollUp && wk->scrollCount == 7) {
        GFL_TCBRemove(wk->hblankTask);
        wk->hblankTask = NULL;
        GFL_TCBRemove(wk->vblankTask);
        wk->vblankTask = NULL;
    }
    wk->framesDirty = TRUE;
    return FALSE;
}

static void EasyChatInputViewEdit_SetupPalette(PMSIVEdit *wk, ArcTool *arc) {
    NNSG2dPaletteData *palette;
    void *buf;

    GFL_G2DIOLoadArcNCLRDefault(arc, 3, 0, 0, 0x1c0, HEAPID_PMS_INPUT);
    GFL_G2DIOLoadArcNCLRDefault(arc, 4, 4, 0, 0xa0, HEAPID_PMS_INPUT);
    buf = GFL_G2DIOReadNCLRArc(arc, 6, &palette, HEAPID_PMS_INPUT);
    MIi_CpuCopy16(palette->pRawData, wk->palette, sizeof(wk->palette));
    DC_FlushRange(wk->palette, sizeof(wk->palette));
    GFL_HeapFree(buf);
}

static void EasyChatInputViewEdit_UpdatePalette(PMSIVEdit *wk) {
    if (EasyChatInput_GetInputMode(wk->mwk) == PMSI_MODE_SENTENCE && EasyChatInput_GetSentenceType(wk->mwk) < 5) {
        u32 offset = (EasyChatInput_GetSentenceType(wk->mwk) + 1) * 16;

        GX_LoadBGPltt(&wk->palette[offset], 0, 0x20);
        GXS_LoadBGPltt(&wk->palette[offset], 0, 0x20);
    } else {
        GX_LoadBGPltt(wk->palette, 0, 0x20);
        GXS_LoadBGPltt(wk->palette, 0, 0x20);
    }
}

static void EasyChatInputViewEdit_SetupWordPosition(PMSIVEdit *wk) {
    switch (EasyChatInput_GetInputMode(wk->mwk)) {
    case PMSI_MODE_WORD:
        wk->wordPosition[0].x = 104;
        wk->wordPosition[0].y = 16;
        wk->wordCount = 1;
        break;
    case PMSI_MODE_DOUBLE_WORD:
        wk->wordPosition[0].x = 48;
        wk->wordPosition[0].y = 16;
        wk->wordPosition[1].x = 160;
        wk->wordPosition[1].y = 16;
        wk->wordCount = 2;
        break;
    case PMSI_MODE_SENTENCE:
        wk->wordCount = 0;
        break;
    }
}

static void EasyChatInputViewEdit_SetupWordActors(PMSIVEdit *wk) {
    EasyChatInputViewObjResource res;
    int i, j;

    for (i = 0; i < 2; i++) {
        EasyChatInputView_GetObjResource2(wk->vwk, &res, i);
        for (j = 0; j < 2; j++) {
            wk->numberActor[j][i] = EasyChatInputView_AddActor(wk->vwk, &res, 0, 0, 2, i + 1);
            ClActor_SetVisible(wk->numberActor[j][i], FALSE);
        }
    }
}

static void EasyChatInputViewEdit_SetupCursorActors(PMSIVEdit *wk) {
    EasyChatInputViewObjResource res;
    ClActorPos pos;

    if (wk->wordCount) {
        EasyChatInputViewEdit_GetWordCursorPosition(&wk->wordPosition[0], &pos);
    } else {
        pos.x = 128;
        pos.y = 24;
    }
    EasyChatInputView_GetObjResource(wk->vwk, &res, 1, 0);
    wk->cursor[1] = EasyChatInputView_AddActor(wk->vwk, &res, pos.x, pos.y + 192, 0, NNS_G2D_VRAM_TYPE_2DSUB);
    ClActor_SetSequence(wk->cursor[1], 1);
    ClActor_SetBgPriority(wk->cursor[1], 1);
    EasyChatInputView_GetObjResource(wk->vwk, &res, 0, 0);
    wk->cursor[0] = EasyChatInputView_AddActor(wk->vwk, &res, pos.x, pos.y, 0, NNS_G2D_VRAM_TYPE_2DMAIN);
    EasyChatInputViewEdit_SetCursorActive(wk, TRUE);
}

void EasyChatInputViewEdit_UpdateEditArea(PMSIVEdit *wk) {
    int lcd, i;

    EasyChatInputViewEdit_UpdatePalette(wk);
    for (lcd = 0; lcd < 2; lcd++) {
        for (i = 0; i < 2; i++) {
            if (wk->numberActor[i][lcd]) {
                ClActor_SetVisible(wk->numberActor[i][lcd], FALSE);
            }
        }
        GFL_BitmapFill(BmpWin_GetBitmap(wk->win[lcd]), 15);
        switch (EasyChatInput_GetInputMode(wk->mwk)) {
        case PMSI_MODE_WORD:
            EasyChatInputViewEdit_ClearWord(wk->win[lcd], &wk->wordPosition[0]);
            EasyChatInputViewEdit_PrintWord(wk, wk->win[lcd], &wk->wordPosition[0],
                                            EasyChatInput_GetEditWord(wk->mwk, 0), wk->numberActor[0][lcd]);
            break;
        case PMSI_MODE_DOUBLE_WORD:
            EasyChatInputViewEdit_ClearWord(wk->win[lcd], &wk->wordPosition[0]);
            EasyChatInputViewEdit_ClearWord(wk->win[lcd], &wk->wordPosition[1]);
            EasyChatInputViewEdit_PrintWord(wk, wk->win[lcd], &wk->wordPosition[0],
                                            EasyChatInput_GetEditWord(wk->mwk, 0), wk->numberActor[0][lcd]);
            EasyChatInputViewEdit_PrintWord(wk, wk->win[lcd], &wk->wordPosition[1],
                                            EasyChatInput_GetEditWord(wk->mwk, 1), wk->numberActor[1][lcd]);
            break;
        case PMSI_MODE_SENTENCE:
            wk->wordCount = EasyChatInputViewEdit_PrintSentence(wk, wk->win[lcd], lcd);
            break;
        }
        BmpWin_FlushChar(wk->win[lcd]);
    }
    GFL_BGSysQueueScrLoad(0);
    GFL_BGSysQueueScrLoad(4);
}

void EasyChatInputViewEdit_GetWordArea(PMSIVEdit *wk, TouchRect *rect, u32 index) {
    rect->left = wk->wordPosition[index].x - 24;
    rect->right = rect->left + 96;
    rect->top = wk->wordPosition[index].y;
    rect->bottom = rect->top + 16;
}

static u32 EasyChatInputViewEdit_PrintSentence(PMSIVEdit *wk, BmpWin *win, u8 lcd) {
    StrBuf *str;
    u16 index;
    BOOL loop;
    Font *font;
    u32 count;
    int y;
    int x;

    str = EasyChatInput_GetEditSourceString(wk->mwk, HEAPID_PMS_INPUT);
    font = EasyChatInputView_GetFont(wk->vwk);
    loop = TRUE;
    count = 0;
    y = 0;
    x = 0;

    EasyChatInputViewEdit_ParserInit(&wk->parser, wk);
    while (loop) {
        switch (EasyChatInputViewEdit_ParserNext(&wk->parser, str)) {
        case PARSE_TEXT:
            GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
            GFL_TextRendererDrawToBitmap(BmpWin_GetBitmap(win), x, y, str, font);
            x += GFL_FontGetBlockWidth(str, font, 0);
            break;
        case PARSE_WORD:
            index = wk->parser.param;
            wk->wordIndex[count] = index;
            wk->wordPosition[count].x = x + 50;
            wk->wordPosition[count].y = y + 8;
            EasyChatInputViewEdit_ClearWord(win, &wk->wordPosition[count]);
            EasyChatInputViewEdit_PrintWord(wk, win, &wk->wordPosition[count],
                                            EasyChatInput_GetEditWord(wk->mwk, index), wk->numberActor[count][lcd]);
            count++;
            x += 100;
            break;
        case PARSE_NEWLINE:
            y += 16;
            x = 0;
            break;
        case PARSE_END:
            loop = FALSE;
            break;
        }
    }
    EasyChatInputViewEdit_ParserEnd(&wk->parser);
    GFL_StrBufFree(str);
    return count;
}

static void EasyChatInputViewEdit_ParserInit(EasyChatInputViewEditParser *parser, PMSIVEdit *wk) {
    parser->str = EasyChatInput_GetEditSourceString(wk->mwk, HEAPID_PMS_INPUT);
    parser->cur = GFL_StrBufGetStringPtr(parser->str);
    if (*parser->cur == CHAR_COMMAND) {
        parser->state = PARSE_WORD;
    } else {
        parser->state = PARSE_TEXT;
    }
}

static void EasyChatInputViewEdit_ParserEnd(EasyChatInputViewEditParser *parser) {
    GFL_StrBufFree(parser->str);
}

static u32 EasyChatInputViewEdit_ParserNext(EasyChatInputViewEditParser *parser, StrBuf *buf) {
    const u16 *start = parser->cur;
    u32 type;

    switch (parser->state) {
    case PARSE_TEXT:
        while (parser->state == PARSE_TEXT) {
            switch (*parser->cur) {
            case CHAR_NEWLINE:
                parser->state = PARSE_NEWLINE;
                break;
            case CHAR_EOS:
                parser->state = PARSE_END;
                break;
            case CHAR_COMMAND:
                parser->state = PARSE_WORD;
                break;
            default:
                parser->cur++;
                break;
            }
        }
        GFL_StrBufLoadFixedString(buf, start, parser->cur - start + 1);
        return PARSE_TEXT;
    case PARSE_WORD:
        parser->param = GFL_WordSetGetCommandParameter(start, 0);
        parser->cur = GFL_StrCmdSkipCommand(parser->cur);
        type = PARSE_WORD;
        break;
    case PARSE_NEWLINE:
        parser->cur = start + 1;
        type = PARSE_NEWLINE;
        break;
    case PARSE_END:
    default:
        return PARSE_END;
    }
    switch (*parser->cur) {
    case CHAR_NEWLINE:
        parser->state = PARSE_NEWLINE;
        break;
    case CHAR_EOS:
        parser->state = PARSE_END;
        break;
    case CHAR_COMMAND:
        parser->state = PARSE_WORD;
        break;
    default:
        parser->state = PARSE_TEXT;
        break;
    }
    return type;
}

static void EasyChatInputViewEdit_GetWordRectPosition(const ClActorPos *pos, ClActorPos *out) {
    out->x = pos->x - 48;
    out->y = pos->y - 8;
}

static void EasyChatInputViewEdit_GetWordCursorPosition(const ClActorPos *pos, ClActorPos *out) {
    out->x = pos->x + 24;
    out->y = pos->y + 8;
}

static void EasyChatInputViewEdit_ClearWord(BmpWin *win, const ClActorPos *pos) {
    ClActorPos rectPosition;

    EasyChatInputViewEdit_GetWordRectPosition(pos, &rectPosition);
    GFL_BitmapFillArea(BmpWin_GetBitmap(win), rectPosition.x, rectPosition.y, 96, 16, 14);
}

static void EasyChatInputViewEdit_PrintWord(PMSIVEdit *wk, BmpWin *win, const ClActorPos *pos, u16 word,
                                            CellActor *numberActor) {
    Font *font = EasyChatInputView_GetFont(wk->vwk);
    ClActorPos rectPosition;
    ClActorPos actPos;

    if (word == PMS_WORD_NULL) {
        return;
    }
    EasyChatInputViewEdit_GetWordRectPosition(pos, &rectPosition);
    if (PMSWord_IsNumber(word)) {
        u32 number = PMSWord_GetNumber(word) - 1;
        u32 engine = EasyChatInputViewEdit_GetBGEngine(BmpWin_GetBGIndex(win));

        actPos.x = rectPosition.x + BmpWin_GetPosX(win) * 8;
        actPos.y = rectPosition.y + BmpWin_GetPosY(win) * 8;
        if (engine == 1) {
            actPos.y += 192;
        }
        ClActor_SetSequence(numberActor, number);
        ClActor_SetSurfacePos(numberActor, &actPos, engine);
        ClActor_SetVisible(numberActor, TRUE);
        ClActor_SetBgPriority(numberActor, GFL_BGSysGetBGPriority(BmpWin_GetBGIndex(win)));
    } else {
        loadSayingToString(word, wk->str, HEAPID_PMS_INPUT);
        GFL_TextRndUpdateColorIndexLUT(3, 4, 14);
        GFL_TextRendererDrawToBitmap(BmpWin_GetBitmap(win), rectPosition.x, rectPosition.y, wk->str, font);
    }
}

static void EasyChatInputViewEdit_SetCursorActive(PMSIVEdit *wk, BOOL active) {
    if (wk->wordCount) {
        if (active) {
            ClActor_SetSequence(wk->cursor[0], 0);
        } else {
            ClActor_SetSequence(wk->cursor[0], 1);
        }
    } else {
        if (active) {
            ClActor_SetSequence(wk->cursor[0], 14);
        } else {
            ClActor_SetSequence(wk->cursor[0], 15);
        }
    }
}

static u32 EasyChatInputViewEdit_GetBGEngine(u32 bg) {
    if (bg >= BGSYS_BG_SUB) {
        return BGSYS_ENGINE_SUB;
    }
    return BGSYS_ENGINE_MAIN;
}

u32 EasyChatInputViewEdit_GetWordCount(PMSIVEdit *wk) {
    return wk->wordCount;
}

u16 EasyChatInputViewEdit_GetWordIndex(PMSIVEdit *wk, u32 index) {
    return wk->wordIndex[index];
}

void EasyChatInputViewEdit_StopCursor(PMSIVEdit *wk) {
    EasyChatInputViewEdit_SetCursorActive(wk, FALSE);
}

void EasyChatInputViewEdit_ActiveCursor(PMSIVEdit *wk) {
    EasyChatInputViewEdit_SetCursorActive(wk, TRUE);
}

void EasyChatInputViewEdit_VisibleCursor(PMSIVEdit *wk, BOOL visible) {
    ClActor_SetVisible(wk->cursor[0], visible);
    ClActor_SetVisible(wk->cursor[1], visible);
    EasyChatInputViewEdit_SetCursorActive(wk, TRUE);
}

void EasyChatInputViewEdit_StopArrow(PMSIVEdit *wk) {
}

void EasyChatInputViewEdit_ActiveArrow(PMSIVEdit *wk) {
}

void EasyChatInputViewEdit_MoveCursor(PMSIVEdit *wk, u32 pos) {
    ClActorPos actPos;
    ClActorPos cursorPos;

    if (wk->wordCount) {
        EasyChatInputViewEdit_GetWordCursorPosition(&wk->wordPosition[pos], &cursorPos);
        actPos.x = cursorPos.x;
        actPos.y = cursorPos.y;
    } else {
        actPos.x = 128;
        actPos.y = 24;
    }
    ClActor_SetSurfacePos(wk->cursor[0], &actPos, CLACT_SURFACE_MAIN);
    actPos.y += 192;
    ClActor_SetSurfacePos(wk->cursor[1], &actPos, CLACT_SURFACE_SUB);
    EasyChatInputViewEdit_SetCursorActive(wk, TRUE);
}
