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
    StringBuf *str;
    const u16 *cur;
    u32 state;
    u16 param;
} EasyChatInputViewEditParser;

struct EasyChatInputViewEdit {
    EasyChatInputView *vwk;
    const EasyChatInputWork *mwk;
    const EasyChatInputData *dwk;
    // The area's window on each screen
    BmpWindow *win[2];
    CellActor *cursor[2];
    // The actors that show number words, for each word place on each screen
    CellActor *numberActor[2][2];
    MessageData *messageData;
    StringBuf *str;
    BmpCursor *bmpCursor;
    CellActorPosition wordPosition[2];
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
    BGWindowFrame *frames;
    BOOL framesDirty;
};

static void EasyChatInputViewEdit_HBlankTask(TCB *tcb, void *data);
static void EasyChatInputViewEdit_VBlankTask(TCB *tcb, void *data);
static void EasyChatInputViewEdit_SetupPalette(EasyChatInputViewEdit *work, ArcTool *arc);
static void EasyChatInputViewEdit_UpdatePalette(EasyChatInputViewEdit *work);
static void EasyChatInputViewEdit_SetupWordPosition(EasyChatInputViewEdit *work);
static void EasyChatInputViewEdit_SetupWordActors(EasyChatInputViewEdit *work);
static void EasyChatInputViewEdit_SetupCursorActors(EasyChatInputViewEdit *work);
static u32 EasyChatInputViewEdit_PrintSentence(EasyChatInputViewEdit *work, BmpWindow *win, u8 lcd);
static void EasyChatInputViewEdit_ParserInit(EasyChatInputViewEditParser *parser, EasyChatInputViewEdit *work);
static void EasyChatInputViewEdit_ParserEnd(EasyChatInputViewEditParser *parser);
static u32 EasyChatInputViewEdit_ParserNext(EasyChatInputViewEditParser *parser, StringBuf *buf);
static void EasyChatInputViewEdit_GetWordRectPosition(const CellActorPosition *pos, CellActorPosition *out);
static void EasyChatInputViewEdit_GetWordCursorPosition(const CellActorPosition *pos, CellActorPosition *out);
static void EasyChatInputViewEdit_ClearWord(BmpWindow *win, const CellActorPosition *pos);
static void EasyChatInputViewEdit_PrintWord(EasyChatInputViewEdit *work, BmpWindow *win, const CellActorPosition *pos,
                                            u16 word, CellActor *numberActor);
static void EasyChatInputViewEdit_SetCursorActive(EasyChatInputViewEdit *work, BOOL active);
static u32 EasyChatInputViewEdit_GetBGEngine(u32 bg);

EasyChatInputViewEdit *EasyChatInputViewEdit_Create(EasyChatInputView *vwk, const EasyChatInputWork *mwk,
                                                    const EasyChatInputData *dwk) {
    EasyChatInputViewEdit *work =
        GFL_HeapAllocate(HEAPID_EASY_CHAT_INPUT, sizeof(EasyChatInputViewEdit), TRUE, "pmsiv_edit.c", 211);

    work->vwk = vwk;
    work->mwk = mwk;
    work->dwk = dwk;
    work->keyMode = EasyChatInput_GetKeyModePtr(mwk);
    work->cursor[0] = NULL;
    work->cursor[1] = NULL;
    work->hblankTask = NULL;
    work->str = GFL_StringBufCreate(128, HEAPID_EASY_CHAT_INPUT);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, EASY_CHAT_INPUT_VIEW_EDIT_MESSAGE_FILE,
                                                  HEAPID_EASY_CHAT_INPUT);
    work->bmpCursor = BmpCursor_Create(HEAPID_EASY_CHAT_INPUT);
    work->frameY = 0;
    work->scrollY = 0;
    work->padding1A8 = 0;
    work->padding1AC = 0;
    work->vblankTask = NULL;
    work->frames = BGWindowFrame_Create(1, 1, HEAPID_EASY_CHAT_INPUT);
    return work;
}

void EasyChatInputViewEdit_Delete(EasyChatInputViewEdit *work) {
    BGWindowFrame_Delete(work->frames);
    if (work->vblankTask) {
        GFL_TCBRemove(work->vblankTask);
    }
    if (work->hblankTask) {
        GFL_TCBRemove(work->hblankTask);
    }
    if (work->bmpCursor) {
        BmpCursor_Free(work->bmpCursor);
    }
    if (work->cursor[0]) {
        CellActor_Delete(work->cursor[0]);
    }
    if (work->cursor[1]) {
        CellActor_Delete(work->cursor[1]);
    }
    if (work->messageData) {
        GFL_MessageDataFree(work->messageData);
    }
    if (work->str) {
        GFL_StringBufFree(work->str);
    }
    BmpWindow_Free(work->win[0]);
    BmpWindow_Free(work->win[1]);
    GFL_HeapFree(work);
}

void EasyChatInputViewEdit_SetupGraphicDatas(EasyChatInputViewEdit *work, ArcTool *arc) {
    EasyChatInputViewEdit_SetupPalette(work, arc);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 25, 0, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 25, 4, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
    work->scrollY = -192;
    GFL_BGSystemMoveBG(4, BG_MOVE_SET_Y, work->scrollY);
    GFL_BGSystemLoadArcNCGRStatic(arc, 14, 0, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
    GFL_BGSystemLoadArcNCGRStatic(arc, 14, 4, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
    work->win[0] = BmpWindow_CreateDynamic(0, 3, 1, 28, 4, 0, TRUE);
    work->win[1] = BmpWindow_CreateDynamic(4, 3, 1, 28, 4, 0, TRUE);
    BmpWindow_FlushMap(work->win[0]);
    BmpWindow_FlushMap(work->win[1]);
    EasyChatInputViewEdit_SetupWordPosition(work);
    EasyChatInputViewEdit_SetupWordActors(work);
    EasyChatInputViewEdit_UpdateEditArea(work);
    EasyChatInputViewEdit_SetupCursorActors(work);
    BGWindowFrame_InitFrame(work->frames, 0, 0, 32, 6);
    BGWindowFrame_LoadScreenArc(work->frames, 0, arc, 25, FALSE);
    BGWindowFrame_Put(work->frames, 0, 0, 0);
    BGWindowFrame_WriteBmpWindow(work->frames, 0, work->win[0]);
    BGWindowFrame_Show(work->frames, 0);
    work->framesDirty = FALSE;
}

static void EasyChatInputViewEdit_HBlankTask(TCB *tcb, void *data) {
    GX_GetVCount();
}

static void EasyChatInputViewEdit_VBlankTask(TCB *tcb, void *data) {
    EasyChatInputViewEdit *work = data;

    work->padding1A8 = 0;
    work->padding1AC = 0;
    if (work->framesDirty) {
        GFL_BGSystemFillScriptArea(0, 0, 0, 0, 32, 6, BGSYS_FILL_TILE_PALETTE);
        BGWindowFrame_Put(work->frames, 0, 0, -work->frameY / 8);
        BGWindowFrame_Show(work->frames, 0);
        work->framesDirty = FALSE;
    }
}

void EasyChatInputViewEdit_ScrollSet(EasyChatInputViewEdit *work, BOOL up) {
    work->scrollCount = 0;
    work->scrollUp = up;
    if (work->hblankTask) {
        GFL_TCBRemove(work->hblankTask);
    }
    work->hblankTask = GFL_HBlankTCBAdd(EasyChatInputViewEdit_HBlankTask, work, 1);
    work->padding1A8 = 0;
    work->padding1AC = 0;
    if (work->vblankTask) {
        GFL_TCBRemove(work->vblankTask);
    }
    work->vblankTask = GFL_VBlankTCBAdd(EasyChatInputViewEdit_VBlankTask, work, 1);
}

BOOL EasyChatInputViewEdit_ScrollWait(EasyChatInputViewEdit *work) {
    int step;
    int i, j;
    s16 y;

    if (work->scrollCount > 5) {
        return TRUE;
    }
    if (work->scrollUp) {
        step = -8;
    } else {
        step = 8;
    }
    work->scrollY = work->scrollY + step;
    work->frameY = work->frameY + step;
    GFL_BGSystemMoveBG(4, BG_MOVE_SET_Y, work->scrollY);
    for (i = 0; i < 2; i++) {
        y = CellActor_GetSurfacePositionAxis(work->cursor[i], i, 1) - step;
        CellActor_SetSurfacePositionAxis(work->cursor[i], y, i, 1);
        for (j = 0; j < 2; j++) {
            y = CellActor_GetSurfacePositionAxis(work->numberActor[j][i], i, 1) - step;
            CellActor_SetSurfacePositionAxis(work->numberActor[j][i], y, i, 1);
        }
    }
    work->scrollCount++;
    // The count stops at 6, so the tasks are only removed by the next scroll or by EasyChatInputViewEdit_Delete
    if (work->scrollUp && work->scrollCount == 7) {
        GFL_TCBRemove(work->hblankTask);
        work->hblankTask = NULL;
        GFL_TCBRemove(work->vblankTask);
        work->vblankTask = NULL;
    }
    work->framesDirty = TRUE;
    return FALSE;
}

static void EasyChatInputViewEdit_SetupPalette(EasyChatInputViewEdit *work, ArcTool *arc) {
    NNSG2dPaletteData *palette;
    void *buf;

    GFL_G2DIOLoadArcNCLRDefault(arc, 3, 0, 0, 0x1c0, HEAPID_EASY_CHAT_INPUT);
    GFL_G2DIOLoadArcNCLRDefault(arc, 4, 4, 0, 0xa0, HEAPID_EASY_CHAT_INPUT);
    buf = GFL_G2DIOReadNCLRArc(arc, 6, &palette, HEAPID_EASY_CHAT_INPUT);
    MIi_CpuCopy16(palette->pRawData, work->palette, sizeof(work->palette));
    DC_FlushRange(work->palette, sizeof(work->palette));
    GFL_HeapFree(buf);
}

static void EasyChatInputViewEdit_UpdatePalette(EasyChatInputViewEdit *work) {
    if (EasyChatInput_GetInputMode(work->mwk) == EASY_CHAT_INPUT_MODE_SENTENCE &&
        EasyChatInput_GetSentenceType(work->mwk) < 5) {
        u32 offset = (EasyChatInput_GetSentenceType(work->mwk) + 1) * 16;

        GX_LoadBGPltt(&work->palette[offset], 0, 0x20);
        GXS_LoadBGPltt(&work->palette[offset], 0, 0x20);
    } else {
        GX_LoadBGPltt(work->palette, 0, 0x20);
        GXS_LoadBGPltt(work->palette, 0, 0x20);
    }
}

static void EasyChatInputViewEdit_SetupWordPosition(EasyChatInputViewEdit *work) {
    switch (EasyChatInput_GetInputMode(work->mwk)) {
    case EASY_CHAT_INPUT_MODE_WORD:
        work->wordPosition[0].x = 104;
        work->wordPosition[0].y = 16;
        work->wordCount = 1;
        break;
    case EASY_CHAT_INPUT_MODE_DOUBLE_WORD:
        work->wordPosition[0].x = 48;
        work->wordPosition[0].y = 16;
        work->wordPosition[1].x = 160;
        work->wordPosition[1].y = 16;
        work->wordCount = 2;
        break;
    case EASY_CHAT_INPUT_MODE_SENTENCE:
        work->wordCount = 0;
        break;
    }
}

static void EasyChatInputViewEdit_SetupWordActors(EasyChatInputViewEdit *work) {
    EasyChatInputViewObjResource res;
    int i, j;

    for (i = 0; i < 2; i++) {
        EasyChatInputView_GetObjResource2(work->vwk, &res, i);
        for (j = 0; j < 2; j++) {
            work->numberActor[j][i] = EasyChatInputView_AddActor(work->vwk, &res, 0, 0, 2, i + 1);
            CellActor_SetVisible(work->numberActor[j][i], FALSE);
        }
    }
}

static void EasyChatInputViewEdit_SetupCursorActors(EasyChatInputViewEdit *work) {
    EasyChatInputViewObjResource res;
    CellActorPosition pos;

    if (work->wordCount) {
        EasyChatInputViewEdit_GetWordCursorPosition(&work->wordPosition[0], &pos);
    } else {
        pos.x = 128;
        pos.y = 24;
    }
    EasyChatInputView_GetObjResource(work->vwk, &res, 1, 0);
    work->cursor[1] = EasyChatInputView_AddActor(work->vwk, &res, pos.x, pos.y + 192, 0, NNS_G2D_VRAM_TYPE_2DSUB);
    CellActor_SetSequence(work->cursor[1], 1);
    CellActor_SetBgPriority(work->cursor[1], 1);
    EasyChatInputView_GetObjResource(work->vwk, &res, 0, 0);
    work->cursor[0] = EasyChatInputView_AddActor(work->vwk, &res, pos.x, pos.y, 0, NNS_G2D_VRAM_TYPE_2DMAIN);
    EasyChatInputViewEdit_SetCursorActive(work, TRUE);
}

void EasyChatInputViewEdit_UpdateEditArea(EasyChatInputViewEdit *work) {
    int lcd, i;

    EasyChatInputViewEdit_UpdatePalette(work);
    for (lcd = 0; lcd < 2; lcd++) {
        for (i = 0; i < 2; i++) {
            if (work->numberActor[i][lcd]) {
                CellActor_SetVisible(work->numberActor[i][lcd], FALSE);
            }
        }
        GFL_BitmapFill(BmpWindow_GetBitmap(work->win[lcd]), 15);
        switch (EasyChatInput_GetInputMode(work->mwk)) {
        case EASY_CHAT_INPUT_MODE_WORD:
            EasyChatInputViewEdit_ClearWord(work->win[lcd], &work->wordPosition[0]);
            EasyChatInputViewEdit_PrintWord(work, work->win[lcd], &work->wordPosition[0],
                                            EasyChatInput_GetEditWord(work->mwk, 0), work->numberActor[0][lcd]);
            break;
        case EASY_CHAT_INPUT_MODE_DOUBLE_WORD:
            EasyChatInputViewEdit_ClearWord(work->win[lcd], &work->wordPosition[0]);
            EasyChatInputViewEdit_ClearWord(work->win[lcd], &work->wordPosition[1]);
            EasyChatInputViewEdit_PrintWord(work, work->win[lcd], &work->wordPosition[0],
                                            EasyChatInput_GetEditWord(work->mwk, 0), work->numberActor[0][lcd]);
            EasyChatInputViewEdit_PrintWord(work, work->win[lcd], &work->wordPosition[1],
                                            EasyChatInput_GetEditWord(work->mwk, 1), work->numberActor[1][lcd]);
            break;
        case EASY_CHAT_INPUT_MODE_SENTENCE:
            work->wordCount = EasyChatInputViewEdit_PrintSentence(work, work->win[lcd], lcd);
            break;
        }
        BmpWindow_FlushChar(work->win[lcd]);
    }
    GFL_BGSystemQueueScriptLoad(0);
    GFL_BGSystemQueueScriptLoad(4);
}

void EasyChatInputViewEdit_GetWordArea(EasyChatInputViewEdit *work, TouchRect *rect, u32 index) {
    rect->left = work->wordPosition[index].x - 24;
    rect->right = rect->left + 96;
    rect->top = work->wordPosition[index].y;
    rect->bottom = rect->top + 16;
}

static u32 EasyChatInputViewEdit_PrintSentence(EasyChatInputViewEdit *work, BmpWindow *win, u8 lcd) {
    StringBuf *str;
    u16 index;
    BOOL loop;
    Font *font;
    u32 count;
    int y;
    int x;

    str = EasyChatInput_GetEditSourceString(work->mwk, HEAPID_EASY_CHAT_INPUT);
    font = EasyChatInputView_GetFont(work->vwk);
    loop = TRUE;
    count = 0;
    y = 0;
    x = 0;

    EasyChatInputViewEdit_ParserInit(&work->parser, work);
    while (loop) {
        switch (EasyChatInputViewEdit_ParserNext(&work->parser, str)) {
        case PARSE_TEXT:
            GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
            GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win), x, y, str, font);
            x += GFL_FontGetBlockWidth(str, font, 0);
            break;
        case PARSE_WORD:
            index = work->parser.param;
            work->wordIndex[count] = index;
            work->wordPosition[count].x = x + 50;
            work->wordPosition[count].y = y + 8;
            EasyChatInputViewEdit_ClearWord(win, &work->wordPosition[count]);
            EasyChatInputViewEdit_PrintWord(work, win, &work->wordPosition[count],
                                            EasyChatInput_GetEditWord(work->mwk, index), work->numberActor[count][lcd]);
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
    EasyChatInputViewEdit_ParserEnd(&work->parser);
    GFL_StringBufFree(str);
    return count;
}

static void EasyChatInputViewEdit_ParserInit(EasyChatInputViewEditParser *parser, EasyChatInputViewEdit *work) {
    parser->str = EasyChatInput_GetEditSourceString(work->mwk, HEAPID_EASY_CHAT_INPUT);
    parser->cur = GFL_StringBufGetStringPtr(parser->str);
    if (*parser->cur == CHAR_COMMAND) {
        parser->state = PARSE_WORD;
    } else {
        parser->state = PARSE_TEXT;
    }
}

static void EasyChatInputViewEdit_ParserEnd(EasyChatInputViewEditParser *parser) {
    GFL_StringBufFree(parser->str);
}

static u32 EasyChatInputViewEdit_ParserNext(EasyChatInputViewEditParser *parser, StringBuf *buf) {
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
        GFL_StringBufLoadFixedString(buf, start, parser->cur - start + 1);
        return PARSE_TEXT;
    case PARSE_WORD:
        parser->param = GFL_WordSetGetCommandParameter(start, 0);
        parser->cur = GFL_StringCommandSkipCommand(parser->cur);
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

static void EasyChatInputViewEdit_GetWordRectPosition(const CellActorPosition *pos, CellActorPosition *out) {
    out->x = pos->x - 48;
    out->y = pos->y - 8;
}

static void EasyChatInputViewEdit_GetWordCursorPosition(const CellActorPosition *pos, CellActorPosition *out) {
    out->x = pos->x + 24;
    out->y = pos->y + 8;
}

static void EasyChatInputViewEdit_ClearWord(BmpWindow *win, const CellActorPosition *pos) {
    CellActorPosition rectPosition;

    EasyChatInputViewEdit_GetWordRectPosition(pos, &rectPosition);
    GFL_BitmapFillArea(BmpWindow_GetBitmap(win), rectPosition.x, rectPosition.y, 96, 16, 14);
}

static void EasyChatInputViewEdit_PrintWord(EasyChatInputViewEdit *work, BmpWindow *win, const CellActorPosition *pos,
                                            u16 word, CellActor *numberActor) {
    Font *font = EasyChatInputView_GetFont(work->vwk);
    CellActorPosition rectPosition;
    CellActorPosition actorPosition;

    if (word == EASY_CHAT_WORD_NULL) {
        return;
    }
    EasyChatInputViewEdit_GetWordRectPosition(pos, &rectPosition);
    if (EasyChatWord_IsNumber(word)) {
        u32 number = EasyChatWord_GetNumber(word) - 1;
        u32 engine = EasyChatInputViewEdit_GetBGEngine(BmpWindow_GetBGIndex(win));

        actorPosition.x = rectPosition.x + BmpWindow_GetPositionX(win) * 8;
        actorPosition.y = rectPosition.y + BmpWindow_GetPositionY(win) * 8;
        if (engine == 1) {
            actorPosition.y += 192;
        }
        CellActor_SetSequence(numberActor, number);
        CellActor_SetSurfacePosition(numberActor, &actorPosition, engine);
        CellActor_SetVisible(numberActor, TRUE);
        CellActor_SetBgPriority(numberActor, GFL_BGSystemGetBGPriority(BmpWindow_GetBGIndex(win)));
    } else {
        loadSayingToString(word, work->str, HEAPID_EASY_CHAT_INPUT);
        GFL_TextRndUpdateColorIndexLUT(3, 4, 14);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win), rectPosition.x, rectPosition.y, work->str, font);
    }
}

static void EasyChatInputViewEdit_SetCursorActive(EasyChatInputViewEdit *work, BOOL active) {
    if (work->wordCount) {
        if (active) {
            CellActor_SetSequence(work->cursor[0], 0);
        } else {
            CellActor_SetSequence(work->cursor[0], 1);
        }
    } else {
        if (active) {
            CellActor_SetSequence(work->cursor[0], 14);
        } else {
            CellActor_SetSequence(work->cursor[0], 15);
        }
    }
}

static u32 EasyChatInputViewEdit_GetBGEngine(u32 bg) {
    if (bg >= BGSYS_BG_SUB) {
        return BGSYS_ENGINE_SUB;
    }
    return BGSYS_ENGINE_MAIN;
}

u32 EasyChatInputViewEdit_GetWordCount(EasyChatInputViewEdit *work) {
    return work->wordCount;
}

u16 EasyChatInputViewEdit_GetWordIndex(EasyChatInputViewEdit *work, u32 index) {
    return work->wordIndex[index];
}

void EasyChatInputViewEdit_StopCursor(EasyChatInputViewEdit *work) {
    EasyChatInputViewEdit_SetCursorActive(work, FALSE);
}

void EasyChatInputViewEdit_ActiveCursor(EasyChatInputViewEdit *work) {
    EasyChatInputViewEdit_SetCursorActive(work, TRUE);
}

void EasyChatInputViewEdit_VisibleCursor(EasyChatInputViewEdit *work, BOOL visible) {
    CellActor_SetVisible(work->cursor[0], visible);
    CellActor_SetVisible(work->cursor[1], visible);
    EasyChatInputViewEdit_SetCursorActive(work, TRUE);
}

void EasyChatInputViewEdit_StopArrow(EasyChatInputViewEdit *work) {
}

void EasyChatInputViewEdit_ActiveArrow(EasyChatInputViewEdit *work) {
}

void EasyChatInputViewEdit_MoveCursor(EasyChatInputViewEdit *work, u32 pos) {
    CellActorPosition actorPosition;
    CellActorPosition cursorPos;

    if (work->wordCount) {
        EasyChatInputViewEdit_GetWordCursorPosition(&work->wordPosition[pos], &cursorPos);
        actorPosition.x = cursorPos.x;
        actorPosition.y = cursorPos.y;
    } else {
        actorPosition.x = 128;
        actorPosition.y = 24;
    }
    CellActor_SetSurfacePosition(work->cursor[0], &actorPosition, CELL_ACTOR_SURFACE_MAIN);
    actorPosition.y += 192;
    CellActor_SetSurfacePosition(work->cursor[1], &actorPosition, CELL_ACTOR_SURFACE_SUB);
    EasyChatInputViewEdit_SetCursorActive(work, TRUE);
}
