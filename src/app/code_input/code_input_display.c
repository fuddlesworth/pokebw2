#include "types.h"
#include "app/code_input/code_input.h"
#include "app/code_input/code_input_private.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_string_tool.h"
#include "system/ui/ui_word_set.h"
#include "text/system/code_input.h"

// The code input screen's graphics. The ROM has no name for this file; "codein_disp.c" is a guess from pokeplatinum,
// whose code input screen has the same three files. Our names

// The digits' animations: the ten large digits after an empty place, then the same small. The bar follows
#define SEQUENCE_SMALL 11
#define SEQUENCE_BAR 22

#define CODE_X 76
#define CODE_Y 24
#define CODE_PRIORITY 10
// The frames a button's press animation takes
#define BUTTON_FRAMES 10
#define BUTTON_TEXT_COLOR PRINT_COLOR(15, 14, 0)
// The window and frame of the upper screen's message
#define MESSAGE_BG 4
#define MESSAGE_PALETTE 12
#define FRAME_CHAR 1
#define FRAME_PALETTE 11

static void CodeInputDisplay_SetButtonTextPosition(BmpOamActor *actor, int x, int y);
static void CodeInputDisplay_FreeBmpOam(CodeInputWork *wk);
static void CodeInputDisplay_LoadButtonTextPltt(CodeInputWork *wk);
static void CodeInputDisplay_AddButtonText(CodeInputWork *wk, int button, int x, int y, int unused);

void CodeInputDisplay_InitActors(CodeInputWork *wk, const BGSystemVRAMConfig *vramConfig) {
    CellActorSystemSetup setup = gCellActorSystemSetupSplitScreens;

    setup.oamStartMain = 16;
    setup.oamCountMain = 112;
    CellActorSystem_Create(&setup, vramConfig, HEAPID_CODE_INPUT);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    wk->unit = CellActorUnit_Create(64, 0, HEAPID_CODE_INPUT);
    CellActorUnit_UseSystemRenderer(wk->unit);
}

void CodeInputDisplay_LoadResources(CodeInputWork *wk) {
    PaletteFade *fade = wk->fade;
    ArcTool *arc = wk->arc;

    GFL_BGSystemLoadArcNCGRStatic(arc, 6, 1, 0, 0, FALSE, HEAPID_CODE_INPUT);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 10, 1, 0, 0, FALSE, HEAPID_CODE_INPUT);
    PaletteFade_LoadNCLR(fade, ARCID_CODEIN, 1, HEAPID_CODE_INPUT, 0, 0x40, 0);
    GFL_BGSystemLoadArcNCGRStatic(arc, 7, 5, 0, 0, FALSE, HEAPID_CODE_INPUT);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 11, 5, 0, 0, FALSE, HEAPID_CODE_INPUT);
    GFL_G2DIOLoadArcNCLRDefault(arc, 2, 4, 0, 0, HEAPID_CODE_INPUT);
    wk->plttResource[CODE_INPUT_RESOURCE_CODE] =
        CellActorSystem_LoadPltt(arc, 0, CELL_ACTOR_VRAM_MAIN, 0, HEAPID_CODE_INPUT);
    wk->charResource[CODE_INPUT_RESOURCE_CODE] =
        CellActorSystem_LoadChars(arc, 5, FALSE, CELL_ACTOR_VRAM_MAIN, HEAPID_CODE_INPUT);
    wk->cellAnimResource[CODE_INPUT_RESOURCE_CODE] = CellActorSystem_LoadCellAnims(arc, 12, 15, HEAPID_CODE_INPUT);
    wk->plttResource[CODE_INPUT_RESOURCE_CURSOR] =
        CellActorSystem_LoadPltt(arc, 4, CELL_ACTOR_VRAM_MAIN, 0x20, HEAPID_CODE_INPUT);
    wk->charResource[CODE_INPUT_RESOURCE_CURSOR] =
        CellActorSystem_LoadChars(arc, 9, FALSE, CELL_ACTOR_VRAM_MAIN, HEAPID_CODE_INPUT);
    wk->cellAnimResource[CODE_INPUT_RESOURCE_CURSOR] = CellActorSystem_LoadCellAnims(arc, 14, 17, HEAPID_CODE_INPUT);
    wk->plttResource[CODE_INPUT_RESOURCE_BUTTON] =
        CellActorSystem_LoadPltt(arc, 3, CELL_ACTOR_VRAM_MAIN, 0x40, HEAPID_CODE_INPUT);
    wk->charResource[CODE_INPUT_RESOURCE_BUTTON] =
        CellActorSystem_LoadChars(arc, 8, FALSE, CELL_ACTOR_VRAM_MAIN, HEAPID_CODE_INPUT);
    wk->cellAnimResource[CODE_INPUT_RESOURCE_BUTTON] = CellActorSystem_LoadCellAnims(arc, 13, 16, HEAPID_CODE_INPUT);
    LoadSystemMessageBox(MESSAGE_BG, FRAME_CHAR, FRAME_PALETTE, 0, HEAPID_CODE_INPUT);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, MESSAGE_PALETTE * 0x20, 0x20, HEAPID_CODE_INPUT);
}

void CodeInputDisplay_Free(CodeInputWork *wk) {
    int i;

    for (i = 0; i < wk->codeMax; i++) {
        CellActor_Delete(wk->code[i].actor);
    }
    for (i = 0; i < CODE_INPUT_BAR_COUNT; i++) {
        CellActor_Delete(wk->bar[i].actor);
        CellActor_Delete(wk->btn[i].actor);
    }
    for (i = 0; i < CODE_INPUT_CURSOR_COUNT; i++) {
        CellActor_Delete(wk->cur[i].actor);
    }
    CodeInputDisplay_FreeBmpOam(wk);
    BmpWindow_Free(wk->window);
    for (i = 0; i < CODE_INPUT_RESOURCE_COUNT; i++) {
        CellActorSystem_FreePltt(wk->plttResource[i]);
        CellActorSystem_FreeChars(wk->charResource[i]);
        CellActorSystem_FreeCellAnims(wk->cellAnimResource[i]);
    }
    CellActorUnit_Delete(wk->unit);
    CellActorSystem_Delete();
}

// Adds the digits' actors, with a bar after each of the first two groups
void CodeInputDisplay_AddCodeActors(CodeInputWork *wk) {
    int i;
    int bar;
    int digit = 0;
    CellActorUnit *unit = wk->unit;
    CellActorSetup setup;

    setup.x = 0;
    setup.y = 0;
    setup.sequence = 0;
    setup.priority = CODE_PRIORITY;
    setup.bgPriority = 0;
    bar = 0;
    for (i = 0; i < wk->codeMax + CODE_INPUT_BAR_COUNT; i++) {
        if (i == wk->bar[bar].state + bar + 1) {
            setup.x = CODE_X + i * 8;
            setup.y = CODE_Y;
            setup.sequence = SEQUENCE_BAR;
            wk->bar[bar].actor = CellActor_Create(
                unit, wk->charResource[CODE_INPUT_RESOURCE_CODE], wk->plttResource[CODE_INPUT_RESOURCE_CODE],
                wk->cellAnimResource[CODE_INPUT_RESOURCE_CODE], &setup, 0, HEAPID_CODE_INPUT);
            bar++;
        } else {
            setup.x = CODE_X + i * 8;
            setup.y = CODE_Y;
            setup.sequence = CodeInputDisplay_GetCodeSequence(wk->code[digit].state, wk->code[digit].size);
            wk->code[digit].actor = CellActor_Create(
                unit, wk->charResource[CODE_INPUT_RESOURCE_CODE], wk->plttResource[CODE_INPUT_RESOURCE_CODE],
                wk->cellAnimResource[CODE_INPUT_RESOURCE_CODE], &setup, 0, HEAPID_CODE_INPUT);
            digit++;
        }
    }
    // A single number has no bars
    if (wk->param.blocks[1] == 0 && wk->param.blocks[2] == 0) {
        CellActor_SetVisible(wk->bar[0].actor, FALSE);
        CellActor_SetVisible(wk->bar[1].actor, FALSE);
    }
}

void CodeInputDisplay_AddCursorActors(CodeInputWork *wk) {
    CellActorUnit *unit = wk->unit;
    CellActorSetup setup;

    setup.x = 0;
    setup.y = 0;
    setup.sequence = 0;
    setup.priority = 0;
    setup.bgPriority = 0;
    wk->cur[CODE_INPUT_CURSOR_CODE].actor = CellActor_Create(
        unit, wk->charResource[CODE_INPUT_RESOURCE_CURSOR], wk->plttResource[CODE_INPUT_RESOURCE_CURSOR],
        wk->cellAnimResource[CODE_INPUT_RESOURCE_CURSOR], &setup, 0, HEAPID_CODE_INPUT);
    wk->cur[CODE_INPUT_CURSOR_KEY].actor = CellActor_Create(
        unit, wk->charResource[CODE_INPUT_RESOURCE_CURSOR], wk->plttResource[CODE_INPUT_RESOURCE_CURSOR],
        wk->cellAnimResource[CODE_INPUT_RESOURCE_CURSOR], &setup, 0, HEAPID_CODE_INPUT);
    wk->cur[CODE_INPUT_CURSOR_PRESS].actor = CellActor_Create(
        unit, wk->charResource[CODE_INPUT_RESOURCE_CURSOR], wk->plttResource[CODE_INPUT_RESOURCE_CURSOR],
        wk->cellAnimResource[CODE_INPUT_RESOURCE_CURSOR], &setup, 0, HEAPID_CODE_INPUT);
    CodeInputDisplay_SetCodeCursor(wk, 0);
    CellActor_SetSequence(wk->cur[CODE_INPUT_CURSOR_CODE].actor, CODE_INPUT_CURSOR_SEQUENCE_CODE);
    CellActor_SetAutoAnim(wk->cur[CODE_INPUT_CURSOR_CODE].actor, TRUE);
    wk->cur[CODE_INPUT_CURSOR_KEY].move.x = 0;
    wk->cur[CODE_INPUT_CURSOR_KEY].move.y = 0;
    wk->cur[CODE_INPUT_CURSOR_KEY].state = CODE_INPUT_CURSOR_SEQUENCE_KEY;
    CodeInputDisplay_SetKeyCursor(wk, 0);
    CellActor_SetSequence(wk->cur[CODE_INPUT_CURSOR_KEY].actor, wk->cur[CODE_INPUT_CURSOR_KEY].state);
    CellActor_SetAutoAnim(wk->cur[CODE_INPUT_CURSOR_KEY].actor, TRUE);
    CellActor_SetObjMode(wk->cur[CODE_INPUT_CURSOR_KEY].actor, GX_OAM_MODE_XLU);
    wk->cur[CODE_INPUT_CURSOR_PRESS].move.x = 0;
    wk->cur[CODE_INPUT_CURSOR_PRESS].move.y = 0;
    wk->cur[CODE_INPUT_CURSOR_PRESS].state = CODE_INPUT_CURSOR_SEQUENCE_KEY;
    CodeInputDisplay_SetKeyCursor(wk, 0);
    CellActor_SetSequence(wk->cur[CODE_INPUT_CURSOR_PRESS].actor, wk->cur[CODE_INPUT_CURSOR_PRESS].state);
    CellActor_SetObjMode(wk->cur[CODE_INPUT_CURSOR_PRESS].actor, GX_OAM_MODE_XLU);
    CellActor_SetAutoAnim(wk->cur[CODE_INPUT_CURSOR_PRESS].actor, TRUE);
    CodeInputDisplay_SetCursorVisible(wk, CODE_INPUT_CURSOR_KEY, FALSE);
    CodeInputDisplay_SetCursorVisible(wk, CODE_INPUT_CURSOR_PRESS, FALSE);
}

void CodeInputDisplay_AddButtonActors(CodeInputWork *wk) {
    CellActorUnit *unit = wk->unit;
    CellActorSetup setup;
    CellActorPosition pos;

    setup.x = 0;
    setup.y = 0;
    setup.sequence = 0;
    setup.priority = CODE_PRIORITY;
    setup.bgPriority = 0;
    wk->btn[0].actor = CellActor_Create(unit, wk->charResource[CODE_INPUT_RESOURCE_BUTTON],
                                        wk->plttResource[CODE_INPUT_RESOURCE_BUTTON],
                                        wk->cellAnimResource[CODE_INPUT_RESOURCE_BUTTON], &setup, 0, HEAPID_CODE_INPUT);
    wk->btn[1].actor = CellActor_Create(unit, wk->charResource[CODE_INPUT_RESOURCE_BUTTON],
                                        wk->plttResource[CODE_INPUT_RESOURCE_BUTTON],
                                        wk->cellAnimResource[CODE_INPUT_RESOURCE_BUTTON], &setup, 0, HEAPID_CODE_INPUT);
    pos.x = (wk->rects[CODE_INPUT_RECT_BACK].left + wk->rects[CODE_INPUT_RECT_BACK].right) / 2;
    pos.y = (wk->rects[CODE_INPUT_RECT_BACK].top + wk->rects[CODE_INPUT_RECT_BACK].bottom) / 2;
    CellActor_SetSurfacePosition(wk->btn[0].actor, &pos, 0);
    CellActor_SetSequence(wk->btn[0].actor, 0);
    pos.x = (wk->rects[CODE_INPUT_RECT_OK].left + wk->rects[CODE_INPUT_RECT_OK].right) / 2;
    pos.y = (wk->rects[CODE_INPUT_RECT_OK].top + wk->rects[CODE_INPUT_RECT_OK].bottom) / 2;
    CellActor_SetSurfacePosition(wk->btn[1].actor, &pos, 0);
    CellActor_SetSequence(wk->btn[1].actor, 0);
}

void CodeInputDisplay_SetCursorVisible(CodeInputWork *wk, int cursor, BOOL visible) {
    CellActor_SetVisible(wk->cur[cursor].actor, visible);
}

// Puts the code's cursor under a digit
void CodeInputDisplay_SetCodeCursor(CodeInputWork *wk, int digit) {
    CellActorPosition pos;
    CellActor *actor = wk->code[digit].actor;

    wk->cur[CODE_INPUT_CURSOR_CODE].state = digit;
    CellActor_GetSurfacePosition(actor, &pos, 0);
    pos.y += 16;
    CellActor_SetSurfacePosition(wk->cur[CODE_INPUT_CURSOR_CODE].actor, &pos, 0);
}

// Puts the keys' cursor on a key and restarts its animation
void CodeInputDisplay_SetKeyCursor(CodeInputWork *wk, int key) {
    CellActorPosition pos;

    pos.x = (wk->rects[CODE_INPUT_RECT_KEYS + key].left + wk->rects[CODE_INPUT_RECT_KEYS + key].right) / 2;
    pos.y = (wk->rects[CODE_INPUT_RECT_KEYS + key].top + wk->rects[CODE_INPUT_RECT_KEYS + key].bottom) / 2;
    CellActor_SetSurfacePosition(wk->cur[CODE_INPUT_CURSOR_KEY].actor, &pos, 0);
    CellActor_SetAnimTime(wk->cur[CODE_INPUT_CURSOR_KEY].actor, 0);
}

void CodeInputDisplay_SetCursorOnKey(CodeInputWork *wk, int key, int cursor) {
    CellActorPosition pos;

    pos.x = (wk->rects[CODE_INPUT_RECT_KEYS + key].left + wk->rects[CODE_INPUT_RECT_KEYS + key].right) / 2;
    pos.y = (wk->rects[CODE_INPUT_RECT_KEYS + key].top + wk->rects[CODE_INPUT_RECT_KEYS + key].bottom) / 2;
    CellActor_SetSurfacePosition(wk->cur[cursor].actor, &pos, 0);
    CellActor_SetAnimTime(wk->cur[cursor].actor, 0);
}

// Gives the keys' cursors their animations, and hides the keys' cursor while a press flashes or the touch screen is
// in use
void CodeInputDisplay_UpdateCursors(CodeInputWork *wk) {
    int i;

    for (i = CODE_INPUT_CURSOR_KEY; i < CODE_INPUT_CURSOR_COUNT; i++) {
        int sequence = CellActor_GetSequence(wk->cur[i].actor);

        if (sequence == CODE_INPUT_CURSOR_SEQUENCE_PRESS) {
            if (!CellActor_IsAnimActive(wk->cur[i].actor)) {
                CellActor_SetSequence(wk->cur[i].actor, wk->cur[i].state);
                if (wk->touchMode == TRUE) {
                    CodeInputDisplay_SetCursorVisible(wk, CODE_INPUT_CURSOR_KEY, FALSE);
                } else {
                    CodeInputDisplay_SetCursorVisible(wk, CODE_INPUT_CURSOR_KEY, TRUE);
                }
                CodeInputDisplay_SetCursorVisible(wk, CODE_INPUT_CURSOR_PRESS, FALSE);
            }
        } else {
            if (sequence != wk->cur[i].state) {
                CellActor_SetSequence(wk->cur[i].actor, wk->cur[i].state);
            }
            if (CellActor_GetSequence(wk->cur[i].actor) != CODE_INPUT_CURSOR_SEQUENCE_PRESS) {
                if (wk->touchMode == TRUE) {
                    CodeInputDisplay_SetCursorVisible(wk, CODE_INPUT_CURSOR_KEY, FALSE);
                } else {
                    CodeInputDisplay_SetCursorVisible(wk, CODE_INPUT_CURSOR_KEY, TRUE);
                }
            }
        }
    }
}

static void CodeInputDisplay_SetButtonTextPosition(BmpOamActor *actor, int x, int y) {
    if (actor != NULL) {
        BmpOam_ActorSetPosition(actor, x, y);
    }
}

// Runs the press animation of Back and OK
void CodeInputDisplay_UpdateButtons(CodeInputWork *wk) {
    int i;

    for (i = 0; i < CODE_INPUT_BUTTON_COUNT; i++) {
        s16 x = wk->rects[CODE_INPUT_RECT_BACK + i].left + 20;
        s16 y = (wk->rects[CODE_INPUT_RECT_BACK + i].top + wk->rects[CODE_INPUT_RECT_BACK + i].bottom) / 2;

        y -= 7;

        switch (wk->btn[i].state) {
        case CODE_INPUT_BUTTON_IDLE:
            wk->btn[i].move.wait = 0;
            break;
        case CODE_INPUT_BUTTON_PRESSED:
            wk->btn[i].move.wait++;
            if (wk->btn[i].move.wait == 1) {
                CellActor_SetSequence(wk->btn[i].actor, 1);
                CodeInputDisplay_SetButtonTextPosition(wk->buttonText[i], x, y);
            } else if (wk->btn[i].move.wait == 2) {
                CellActor_SetSequence(wk->btn[i].actor, 2);
                CodeInputDisplay_SetButtonTextPosition(wk->buttonText[i], x, y);
            } else if (wk->btn[i].move.wait == BUTTON_FRAMES) {
                CellActor_SetSequence(wk->btn[i].actor, 0);
                CodeInputDisplay_SetButtonTextPosition(wk->buttonText[i], x, y);
                wk->btn[i].state++;
            }
            break;
        default:
            CellActor_SetSequence(wk->btn[i].actor, 0);
            CodeInputDisplay_SetButtonTextPosition(wk->buttonText[i], x, y);
            wk->btn[i].state = CODE_INPUT_BUTTON_IDLE;
            break;
        }
    }
}

int CodeInputDisplay_GetCodeSequence(int state, int size) {
    int base = 0;

    if (size == 0) {
        base = SEQUENCE_SMALL;
    }
    return base + state;
}

void CodeInputDisplay_SetCodeSizes(CodeInputWork *wk) {
    int i;

    for (i = 0; i < wk->codeMax; i++) {
        if (i >= wk->largeStart && i < wk->largeEnd) {
            wk->code[i].size = 1;
        } else {
            wk->code[i].size = 0;
        }
    }
}

void CodeInputDisplay_SetCodePositions(CodeInputWork *wk, BOOL move) {
    int i;
    s16 x = wk->focusX[wk->focus];
    int bar = 0;
    CellActorPosition pos;
    CellActorPosition barPosition;

    for (i = 0; i < wk->codeMax; i++) {
        if (i >= wk->largeStart && i < wk->largeEnd) {
            if (i == wk->largeStart) {
                x += 20;
            } else {
                x += 32;
            }
        } else {
            if (i == 0) {
                x += 20;
            } else {
                x += 8;
            }
        }
        CellActor_GetSurfacePosition(wk->code[i].actor, &pos, 0);
        if (!move) {
            pos.x = x;
            CellActor_SetSurfacePosition(wk->code[i].actor, &pos, 0);
        } else {
            wk->code[i].move.x = (x - pos.x) / 4;
            wk->code[i].move.y = 0;
            wk->code[i].move.wait = 4;
            wk->code[i].move.scale = 0;
        }
        if (i == wk->bar[bar].state && bar != CODE_INPUT_BAR_COUNT) {
            CellActor_GetSurfacePosition(wk->bar[bar].actor, &barPosition, 0);
            if (wk->largeStart == wk->largeEnd) {
                x += 8;
            } else if (i > wk->largeStart && i < wk->largeEnd) {
                x += 20;
            } else {
                x += 8;
            }
            if (!move) {
                barPosition.x = x;
                CellActor_SetSurfacePosition(wk->bar[bar].actor, &barPosition, 0);
            } else {
                wk->bar[bar].move.x = (x - barPosition.x) / 4;
                wk->bar[bar].move.y = 0;
                wk->bar[bar].move.wait = 4;
            }
            bar++;
        }
    }
}

// Puts the digits' touch rectangles around their actors
void CodeInputDisplay_UpdateCodeRects(CodeInputWork *wk) {
    int i;
    int halfWidth;
    int halfHeight;
    CellActorPosition pos;

    for (i = 0; i < wk->codeMax; i++) {
        if (i >= wk->largeStart && i < wk->largeEnd) {
            halfWidth = 16;
            halfHeight = 16;
        } else {
            halfWidth = 4;
            halfHeight = 8;
        }
        CellActor_GetSurfacePosition(wk->code[i].actor, &pos, 0);
        wk->code[i].rect->top = pos.y - halfHeight;
        wk->code[i].rect->left = pos.x - halfWidth;
        wk->code[i].rect->bottom = pos.y + halfHeight;
        wk->code[i].rect->right = pos.x + halfWidth;
    }
}

void CodeInputDisplay_InitBmpOam(CodeInputWork *wk) {
    wk->bmpOam = BmpOam_Init(HEAPID_CODE_INPUT, wk->unit);
}

static void CodeInputDisplay_FreeBmpOam(CodeInputWork *wk) {
    CellActorSystem_FreePltt(wk->buttonTextPltt);
    BmpOam_ActorDel(wk->buttonText[0]);
    BmpOam_ActorDel(wk->buttonText[1]);
    BmpOam_Exit(wk->bmpOam);
}

static void CodeInputDisplay_LoadButtonTextPltt(CodeInputWork *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, HEAPID_CODE_INPUT);

    wk->buttonTextPltt = CellActorSystem_LoadPlttEx(arc, 5, CELL_ACTOR_VRAM_MAIN, 0x80, HEAPID_CODE_INPUT);
    GFL_ArcToolFree(arc);
}

void CodeInputDisplay_AddButtonTexts(CodeInputWork *wk) {
    CodeInputDisplay_LoadButtonTextPltt(wk);
    CodeInputDisplay_AddButtonText(wk, 0, 78, 165, 0);
    CodeInputDisplay_AddButtonText(wk, 1, 172, 165, 0);
}

// Draws the name of Back or OK and shows it on its button, in the button's palette: the palette that
// CodeInputDisplay_LoadButtonTextPltt loaded is not used, and neither is the position given
static void CodeInputDisplay_AddButtonText(CodeInputWork *wk, int button, int x, int y, int unused) {
    BmpOamActorSetup setup;
    MsgData *msgData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_CODE_INPUT, HEAPID_CODE_INPUT);
    StrBuf *str = GFL_MessageDataLoadStringBufferNew(msgData, CodeInput_Text_Back + button);
    GFLBitmap *bitmap = GFL_BitmapCreate(10, 2, 0x20, HEAPID_CODE_INPUT);
    int width = GFL_FontGetBlockWidth(str, wk->font, 0);
    s16 textX;
    s16 textY;

    GFL_TextRendererDrawToBitmapEx(bitmap, (80 - width) / 2, 0, str, wk->font, BUTTON_TEXT_COLOR);
    textX = wk->rects[CODE_INPUT_RECT_BACK + button].left + 20;
    textY = (wk->rects[CODE_INPUT_RECT_BACK + button].top + wk->rects[CODE_INPUT_RECT_BACK + button].bottom) / 2;
    setup.bitmap = bitmap;
    setup.x = textX;
    setup.y = textY - 7;
    setup.palette = wk->plttResource[CODE_INPUT_RESOURCE_BUTTON];
    setup.paletteOffset = 0;
    setup.priority = 0;
    setup.bgPriority = 0;
    setup.surface = 0;
    setup.vramType = CELL_ACTOR_VRAM_MAIN;
    wk->buttonText[button] = BmpOam_ActorAdd(wk->bmpOam, &setup);
    BmpOam_ActorBmpTrans(wk->buttonText[button]);
    GFL_BitmapFree(bitmap);
    GFL_StringBufFree(str);
    GFL_MessageDataFree(msgData);
}

void CodeInputDisplay_CreateMessageWindow(BmpWin **window, u32 messageId, int bg, int x, int y, int width, int height,
                                          Font *font, int number) {
    *window = BmpWindow_CreateDynamic(bg, x, y, width, height, MESSAGE_PALETTE, TRUE);
    BmpWindow_DrawFrame(*window, 2, FRAME_CHAR, FRAME_PALETTE);
    BmpWindow_FlushMap(*window);
    CodeInputDisplay_DrawMessage(*window, messageId, font, number);
}

// Draws a message of the screen's text bank, with a number for its "{0}"
void CodeInputDisplay_DrawMessage(BmpWin *window, u32 messageId, Font *font, int number) {
    WordSet *wordSet = GFL_WordSetSystemCreateDefault(HEAPID_CODE_INPUT);
    MsgData *msgData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_CODE_INPUT, HEAPID_CODE_INPUT);
    StrBuf *format = GFL_MessageDataLoadStringBufferNew(msgData, messageId);
    StrBuf *str = GFL_StringBufCreate(88, HEAPID_CODE_INPUT);

    WordSetNumber(wordSet, 0, number, 2, NUMBER_PAD_ZERO, TRUE);
    GFL_WordSetFormatStringBuffer(wordSet, str, format);
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 15);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 0, 0, str, font);
    GFL_StringBufFree(str);
    GFL_StringBufFree(format);
    GFL_MessageDataFree(msgData);
    GFL_WordSetSystemFree(wordSet);
    BmpWindow_FlushChar(window);
    GFL_BGSystemLoadScript(MESSAGE_BG);
}

// Says that there is no such train or rank
void CodeInputDisplay_DrawErrorMessage(BmpWin *window, u32 mode, Font *font, int number) {
    if (mode == CODE_INPUT_MODE_TRAIN) {
        CodeInputDisplay_DrawMessage(window, CodeInput_Text_ThereNoSuchTrain, font, number);
    } else if (mode == CODE_INPUT_MODE_RANK) {
        CodeInputDisplay_DrawMessage(window, CodeInput_Text_ThereNoSuchRank, font, number);
    }
}
