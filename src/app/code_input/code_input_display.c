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
static void CodeInputDisplay_FreeBmpOam(CodeInputWork *work);
static void CodeInputDisplay_LoadButtonTextPltt(CodeInputWork *work);
static void CodeInputDisplay_AddButtonText(CodeInputWork *work, int button, int x, int y, int unused);

void CodeInputDisplay_InitActors(CodeInputWork *work, const BGSystemVRAMConfig *vramConfig) {
    CellActorSystemSetup setup = gCellActorSystemSetupSplitScreens;

    setup.oamStartMain = 16;
    setup.oamCountMain = 112;
    CellActorSystem_Create(&setup, vramConfig, HEAPID_CODE_INPUT);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    work->unit = CellActorUnit_Create(64, 0, HEAPID_CODE_INPUT);
    CellActorUnit_UseSystemRenderer(work->unit);
}

void CodeInputDisplay_LoadResources(CodeInputWork *work) {
    PaletteFade *fade = work->fade;
    ArcTool *arc = work->arc;

    GFL_BGSystemLoadArcNCGRStatic(arc, 6, 1, 0, 0, FALSE, HEAPID_CODE_INPUT);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 10, 1, 0, 0, FALSE, HEAPID_CODE_INPUT);
    PaletteFade_LoadNCLR(fade, ARCID_CODEIN, 1, HEAPID_CODE_INPUT, 0, 0x40, 0);
    GFL_BGSystemLoadArcNCGRStatic(arc, 7, 5, 0, 0, FALSE, HEAPID_CODE_INPUT);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 11, 5, 0, 0, FALSE, HEAPID_CODE_INPUT);
    GFL_G2DIOLoadArcNCLRDefault(arc, 2, 4, 0, 0, HEAPID_CODE_INPUT);
    work->plttResource[CODE_INPUT_RESOURCE_CODE] =
        CellActorSystem_LoadPltt(arc, 0, CELL_ACTOR_VRAM_MAIN, 0, HEAPID_CODE_INPUT);
    work->charResource[CODE_INPUT_RESOURCE_CODE] =
        CellActorSystem_LoadChars(arc, 5, FALSE, CELL_ACTOR_VRAM_MAIN, HEAPID_CODE_INPUT);
    work->cellAnimResource[CODE_INPUT_RESOURCE_CODE] = CellActorSystem_LoadCellAnims(arc, 12, 15, HEAPID_CODE_INPUT);
    work->plttResource[CODE_INPUT_RESOURCE_CURSOR] =
        CellActorSystem_LoadPltt(arc, 4, CELL_ACTOR_VRAM_MAIN, 0x20, HEAPID_CODE_INPUT);
    work->charResource[CODE_INPUT_RESOURCE_CURSOR] =
        CellActorSystem_LoadChars(arc, 9, FALSE, CELL_ACTOR_VRAM_MAIN, HEAPID_CODE_INPUT);
    work->cellAnimResource[CODE_INPUT_RESOURCE_CURSOR] = CellActorSystem_LoadCellAnims(arc, 14, 17, HEAPID_CODE_INPUT);
    work->plttResource[CODE_INPUT_RESOURCE_BUTTON] =
        CellActorSystem_LoadPltt(arc, 3, CELL_ACTOR_VRAM_MAIN, 0x40, HEAPID_CODE_INPUT);
    work->charResource[CODE_INPUT_RESOURCE_BUTTON] =
        CellActorSystem_LoadChars(arc, 8, FALSE, CELL_ACTOR_VRAM_MAIN, HEAPID_CODE_INPUT);
    work->cellAnimResource[CODE_INPUT_RESOURCE_BUTTON] = CellActorSystem_LoadCellAnims(arc, 13, 16, HEAPID_CODE_INPUT);
    LoadSystemMessageBox(MESSAGE_BG, FRAME_CHAR, FRAME_PALETTE, 0, HEAPID_CODE_INPUT);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, MESSAGE_PALETTE * 0x20, 0x20, HEAPID_CODE_INPUT);
}

void CodeInputDisplay_Free(CodeInputWork *work) {
    int i;

    for (i = 0; i < work->codeMax; i++) {
        CellActor_Delete(work->code[i].actor);
    }
    for (i = 0; i < CODE_INPUT_BAR_COUNT; i++) {
        CellActor_Delete(work->bar[i].actor);
        CellActor_Delete(work->button[i].actor);
    }
    for (i = 0; i < CODE_INPUT_CURSOR_COUNT; i++) {
        CellActor_Delete(work->cur[i].actor);
    }
    CodeInputDisplay_FreeBmpOam(work);
    BmpWindow_Free(work->window);
    for (i = 0; i < CODE_INPUT_RESOURCE_COUNT; i++) {
        CellActorSystem_FreePltt(work->plttResource[i]);
        CellActorSystem_FreeChars(work->charResource[i]);
        CellActorSystem_FreeCellAnims(work->cellAnimResource[i]);
    }
    CellActorUnit_Delete(work->unit);
    CellActorSystem_Delete();
}

// Adds the digits' actors, with a bar after each of the first two groups
void CodeInputDisplay_AddCodeActors(CodeInputWork *work) {
    int i;
    int bar;
    int digit = 0;
    CellActorUnit *unit = work->unit;
    CellActorSetup setup;

    setup.x = 0;
    setup.y = 0;
    setup.sequence = 0;
    setup.priority = CODE_PRIORITY;
    setup.bgPriority = 0;
    bar = 0;
    for (i = 0; i < work->codeMax + CODE_INPUT_BAR_COUNT; i++) {
        if (i == work->bar[bar].state + bar + 1) {
            setup.x = CODE_X + i * 8;
            setup.y = CODE_Y;
            setup.sequence = SEQUENCE_BAR;
            work->bar[bar].actor = CellActor_Create(
                unit, work->charResource[CODE_INPUT_RESOURCE_CODE], work->plttResource[CODE_INPUT_RESOURCE_CODE],
                work->cellAnimResource[CODE_INPUT_RESOURCE_CODE], &setup, 0, HEAPID_CODE_INPUT);
            bar++;
        } else {
            setup.x = CODE_X + i * 8;
            setup.y = CODE_Y;
            setup.sequence = CodeInputDisplay_GetCodeSequence(work->code[digit].state, work->code[digit].size);
            work->code[digit].actor = CellActor_Create(
                unit, work->charResource[CODE_INPUT_RESOURCE_CODE], work->plttResource[CODE_INPUT_RESOURCE_CODE],
                work->cellAnimResource[CODE_INPUT_RESOURCE_CODE], &setup, 0, HEAPID_CODE_INPUT);
            digit++;
        }
    }
    // A single number has no bars
    if (work->param.blocks[1] == 0 && work->param.blocks[2] == 0) {
        CellActor_SetVisible(work->bar[0].actor, FALSE);
        CellActor_SetVisible(work->bar[1].actor, FALSE);
    }
}

void CodeInputDisplay_AddCursorActors(CodeInputWork *work) {
    CellActorUnit *unit = work->unit;
    CellActorSetup setup;

    setup.x = 0;
    setup.y = 0;
    setup.sequence = 0;
    setup.priority = 0;
    setup.bgPriority = 0;
    work->cur[CODE_INPUT_CURSOR_CODE].actor = CellActor_Create(
        unit, work->charResource[CODE_INPUT_RESOURCE_CURSOR], work->plttResource[CODE_INPUT_RESOURCE_CURSOR],
        work->cellAnimResource[CODE_INPUT_RESOURCE_CURSOR], &setup, 0, HEAPID_CODE_INPUT);
    work->cur[CODE_INPUT_CURSOR_KEY].actor = CellActor_Create(
        unit, work->charResource[CODE_INPUT_RESOURCE_CURSOR], work->plttResource[CODE_INPUT_RESOURCE_CURSOR],
        work->cellAnimResource[CODE_INPUT_RESOURCE_CURSOR], &setup, 0, HEAPID_CODE_INPUT);
    work->cur[CODE_INPUT_CURSOR_PRESS].actor = CellActor_Create(
        unit, work->charResource[CODE_INPUT_RESOURCE_CURSOR], work->plttResource[CODE_INPUT_RESOURCE_CURSOR],
        work->cellAnimResource[CODE_INPUT_RESOURCE_CURSOR], &setup, 0, HEAPID_CODE_INPUT);
    CodeInputDisplay_SetCodeCursor(work, 0);
    CellActor_SetSequence(work->cur[CODE_INPUT_CURSOR_CODE].actor, CODE_INPUT_CURSOR_SEQUENCE_CODE);
    CellActor_SetAutoAnim(work->cur[CODE_INPUT_CURSOR_CODE].actor, TRUE);
    work->cur[CODE_INPUT_CURSOR_KEY].move.x = 0;
    work->cur[CODE_INPUT_CURSOR_KEY].move.y = 0;
    work->cur[CODE_INPUT_CURSOR_KEY].state = CODE_INPUT_CURSOR_SEQUENCE_KEY;
    CodeInputDisplay_SetKeyCursor(work, 0);
    CellActor_SetSequence(work->cur[CODE_INPUT_CURSOR_KEY].actor, work->cur[CODE_INPUT_CURSOR_KEY].state);
    CellActor_SetAutoAnim(work->cur[CODE_INPUT_CURSOR_KEY].actor, TRUE);
    CellActor_SetObjMode(work->cur[CODE_INPUT_CURSOR_KEY].actor, GX_OAM_MODE_XLU);
    work->cur[CODE_INPUT_CURSOR_PRESS].move.x = 0;
    work->cur[CODE_INPUT_CURSOR_PRESS].move.y = 0;
    work->cur[CODE_INPUT_CURSOR_PRESS].state = CODE_INPUT_CURSOR_SEQUENCE_KEY;
    CodeInputDisplay_SetKeyCursor(work, 0);
    CellActor_SetSequence(work->cur[CODE_INPUT_CURSOR_PRESS].actor, work->cur[CODE_INPUT_CURSOR_PRESS].state);
    CellActor_SetObjMode(work->cur[CODE_INPUT_CURSOR_PRESS].actor, GX_OAM_MODE_XLU);
    CellActor_SetAutoAnim(work->cur[CODE_INPUT_CURSOR_PRESS].actor, TRUE);
    CodeInputDisplay_SetCursorVisible(work, CODE_INPUT_CURSOR_KEY, FALSE);
    CodeInputDisplay_SetCursorVisible(work, CODE_INPUT_CURSOR_PRESS, FALSE);
}

void CodeInputDisplay_AddButtonActors(CodeInputWork *work) {
    CellActorUnit *unit = work->unit;
    CellActorSetup setup;
    CellActorPosition pos;

    setup.x = 0;
    setup.y = 0;
    setup.sequence = 0;
    setup.priority = CODE_PRIORITY;
    setup.bgPriority = 0;
    work->button[0].actor = CellActor_Create(
        unit, work->charResource[CODE_INPUT_RESOURCE_BUTTON], work->plttResource[CODE_INPUT_RESOURCE_BUTTON],
        work->cellAnimResource[CODE_INPUT_RESOURCE_BUTTON], &setup, 0, HEAPID_CODE_INPUT);
    work->button[1].actor = CellActor_Create(
        unit, work->charResource[CODE_INPUT_RESOURCE_BUTTON], work->plttResource[CODE_INPUT_RESOURCE_BUTTON],
        work->cellAnimResource[CODE_INPUT_RESOURCE_BUTTON], &setup, 0, HEAPID_CODE_INPUT);
    pos.x = (work->rects[CODE_INPUT_RECT_BACK].left + work->rects[CODE_INPUT_RECT_BACK].right) / 2;
    pos.y = (work->rects[CODE_INPUT_RECT_BACK].top + work->rects[CODE_INPUT_RECT_BACK].bottom) / 2;
    CellActor_SetSurfacePosition(work->button[0].actor, &pos, 0);
    CellActor_SetSequence(work->button[0].actor, 0);
    pos.x = (work->rects[CODE_INPUT_RECT_OK].left + work->rects[CODE_INPUT_RECT_OK].right) / 2;
    pos.y = (work->rects[CODE_INPUT_RECT_OK].top + work->rects[CODE_INPUT_RECT_OK].bottom) / 2;
    CellActor_SetSurfacePosition(work->button[1].actor, &pos, 0);
    CellActor_SetSequence(work->button[1].actor, 0);
}

void CodeInputDisplay_SetCursorVisible(CodeInputWork *work, int cursor, BOOL visible) {
    CellActor_SetVisible(work->cur[cursor].actor, visible);
}

// Puts the code's cursor under a digit
void CodeInputDisplay_SetCodeCursor(CodeInputWork *work, int digit) {
    CellActorPosition pos;
    CellActor *actor = work->code[digit].actor;

    work->cur[CODE_INPUT_CURSOR_CODE].state = digit;
    CellActor_GetSurfacePosition(actor, &pos, 0);
    pos.y += 16;
    CellActor_SetSurfacePosition(work->cur[CODE_INPUT_CURSOR_CODE].actor, &pos, 0);
}

// Puts the keys' cursor on a key and restarts its animation
void CodeInputDisplay_SetKeyCursor(CodeInputWork *work, int key) {
    CellActorPosition pos;

    pos.x = (work->rects[CODE_INPUT_RECT_KEYS + key].left + work->rects[CODE_INPUT_RECT_KEYS + key].right) / 2;
    pos.y = (work->rects[CODE_INPUT_RECT_KEYS + key].top + work->rects[CODE_INPUT_RECT_KEYS + key].bottom) / 2;
    CellActor_SetSurfacePosition(work->cur[CODE_INPUT_CURSOR_KEY].actor, &pos, 0);
    CellActor_SetAnimTime(work->cur[CODE_INPUT_CURSOR_KEY].actor, 0);
}

void CodeInputDisplay_SetCursorOnKey(CodeInputWork *work, int key, int cursor) {
    CellActorPosition pos;

    pos.x = (work->rects[CODE_INPUT_RECT_KEYS + key].left + work->rects[CODE_INPUT_RECT_KEYS + key].right) / 2;
    pos.y = (work->rects[CODE_INPUT_RECT_KEYS + key].top + work->rects[CODE_INPUT_RECT_KEYS + key].bottom) / 2;
    CellActor_SetSurfacePosition(work->cur[cursor].actor, &pos, 0);
    CellActor_SetAnimTime(work->cur[cursor].actor, 0);
}

// Gives the keys' cursors their animations, and hides the keys' cursor while a press flashes or the touch screen is
// in use
void CodeInputDisplay_UpdateCursors(CodeInputWork *work) {
    int i;

    for (i = CODE_INPUT_CURSOR_KEY; i < CODE_INPUT_CURSOR_COUNT; i++) {
        int sequence = CellActor_GetSequence(work->cur[i].actor);

        if (sequence == CODE_INPUT_CURSOR_SEQUENCE_PRESS) {
            if (!CellActor_IsAnimActive(work->cur[i].actor)) {
                CellActor_SetSequence(work->cur[i].actor, work->cur[i].state);
                if (work->touchMode == TRUE) {
                    CodeInputDisplay_SetCursorVisible(work, CODE_INPUT_CURSOR_KEY, FALSE);
                } else {
                    CodeInputDisplay_SetCursorVisible(work, CODE_INPUT_CURSOR_KEY, TRUE);
                }
                CodeInputDisplay_SetCursorVisible(work, CODE_INPUT_CURSOR_PRESS, FALSE);
            }
        } else {
            if (sequence != work->cur[i].state) {
                CellActor_SetSequence(work->cur[i].actor, work->cur[i].state);
            }
            if (CellActor_GetSequence(work->cur[i].actor) != CODE_INPUT_CURSOR_SEQUENCE_PRESS) {
                if (work->touchMode == TRUE) {
                    CodeInputDisplay_SetCursorVisible(work, CODE_INPUT_CURSOR_KEY, FALSE);
                } else {
                    CodeInputDisplay_SetCursorVisible(work, CODE_INPUT_CURSOR_KEY, TRUE);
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
void CodeInputDisplay_UpdateButtons(CodeInputWork *work) {
    int i;

    for (i = 0; i < CODE_INPUT_BUTTON_COUNT; i++) {
        s16 x = work->rects[CODE_INPUT_RECT_BACK + i].left + 20;
        s16 y = (work->rects[CODE_INPUT_RECT_BACK + i].top + work->rects[CODE_INPUT_RECT_BACK + i].bottom) / 2;

        y -= 7;

        switch (work->button[i].state) {
        case CODE_INPUT_BUTTON_IDLE:
            work->button[i].move.wait = 0;
            break;
        case CODE_INPUT_BUTTON_PRESSED:
            work->button[i].move.wait++;
            if (work->button[i].move.wait == 1) {
                CellActor_SetSequence(work->button[i].actor, 1);
                CodeInputDisplay_SetButtonTextPosition(work->buttonText[i], x, y);
            } else if (work->button[i].move.wait == 2) {
                CellActor_SetSequence(work->button[i].actor, 2);
                CodeInputDisplay_SetButtonTextPosition(work->buttonText[i], x, y);
            } else if (work->button[i].move.wait == BUTTON_FRAMES) {
                CellActor_SetSequence(work->button[i].actor, 0);
                CodeInputDisplay_SetButtonTextPosition(work->buttonText[i], x, y);
                work->button[i].state++;
            }
            break;
        default:
            CellActor_SetSequence(work->button[i].actor, 0);
            CodeInputDisplay_SetButtonTextPosition(work->buttonText[i], x, y);
            work->button[i].state = CODE_INPUT_BUTTON_IDLE;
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

void CodeInputDisplay_SetCodeSizes(CodeInputWork *work) {
    int i;

    for (i = 0; i < work->codeMax; i++) {
        if (i >= work->largeStart && i < work->largeEnd) {
            work->code[i].size = 1;
        } else {
            work->code[i].size = 0;
        }
    }
}

void CodeInputDisplay_SetCodePositions(CodeInputWork *work, BOOL move) {
    int i;
    s16 x = work->focusX[work->focus];
    int bar = 0;
    CellActorPosition pos;
    CellActorPosition barPosition;

    for (i = 0; i < work->codeMax; i++) {
        if (i >= work->largeStart && i < work->largeEnd) {
            if (i == work->largeStart) {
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
        CellActor_GetSurfacePosition(work->code[i].actor, &pos, 0);
        if (!move) {
            pos.x = x;
            CellActor_SetSurfacePosition(work->code[i].actor, &pos, 0);
        } else {
            work->code[i].move.x = (x - pos.x) / 4;
            work->code[i].move.y = 0;
            work->code[i].move.wait = 4;
            work->code[i].move.scale = 0;
        }
        if (i == work->bar[bar].state && bar != CODE_INPUT_BAR_COUNT) {
            CellActor_GetSurfacePosition(work->bar[bar].actor, &barPosition, 0);
            if (work->largeStart == work->largeEnd) {
                x += 8;
            } else if (i > work->largeStart && i < work->largeEnd) {
                x += 20;
            } else {
                x += 8;
            }
            if (!move) {
                barPosition.x = x;
                CellActor_SetSurfacePosition(work->bar[bar].actor, &barPosition, 0);
            } else {
                work->bar[bar].move.x = (x - barPosition.x) / 4;
                work->bar[bar].move.y = 0;
                work->bar[bar].move.wait = 4;
            }
            bar++;
        }
    }
}

// Puts the digits' touch rectangles around their actors
void CodeInputDisplay_UpdateCodeRects(CodeInputWork *work) {
    int i;
    int halfWidth;
    int halfHeight;
    CellActorPosition pos;

    for (i = 0; i < work->codeMax; i++) {
        if (i >= work->largeStart && i < work->largeEnd) {
            halfWidth = 16;
            halfHeight = 16;
        } else {
            halfWidth = 4;
            halfHeight = 8;
        }
        CellActor_GetSurfacePosition(work->code[i].actor, &pos, 0);
        work->code[i].rect->top = pos.y - halfHeight;
        work->code[i].rect->left = pos.x - halfWidth;
        work->code[i].rect->bottom = pos.y + halfHeight;
        work->code[i].rect->right = pos.x + halfWidth;
    }
}

void CodeInputDisplay_InitBmpOam(CodeInputWork *work) {
    work->bmpOam = BmpOam_Init(HEAPID_CODE_INPUT, work->unit);
}

static void CodeInputDisplay_FreeBmpOam(CodeInputWork *work) {
    CellActorSystem_FreePltt(work->buttonTextPltt);
    BmpOam_ActorDel(work->buttonText[0]);
    BmpOam_ActorDel(work->buttonText[1]);
    BmpOam_Exit(work->bmpOam);
}

static void CodeInputDisplay_LoadButtonTextPltt(CodeInputWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, HEAPID_CODE_INPUT);

    work->buttonTextPltt = CellActorSystem_LoadPlttEx(arc, 5, CELL_ACTOR_VRAM_MAIN, 0x80, HEAPID_CODE_INPUT);
    GFL_ArcToolFree(arc);
}

void CodeInputDisplay_AddButtonTexts(CodeInputWork *work) {
    CodeInputDisplay_LoadButtonTextPltt(work);
    CodeInputDisplay_AddButtonText(work, 0, 78, 165, 0);
    CodeInputDisplay_AddButtonText(work, 1, 172, 165, 0);
}

// Draws the name of Back or OK and shows it on its button, in the button's palette: the palette that
// CodeInputDisplay_LoadButtonTextPltt loaded is not used, and neither is the position given
static void CodeInputDisplay_AddButtonText(CodeInputWork *work, int button, int x, int y, int unused) {
    BmpOamActorSetup setup;
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_CODE_INPUT, HEAPID_CODE_INPUT);
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(messageData, CodeInput_Text_Back + button);
    GFLBitmap *bitmap = GFL_BitmapCreate(10, 2, 0x20, HEAPID_CODE_INPUT);
    int width = GFL_FontGetBlockWidth(str, work->font, 0);
    s16 textX;
    s16 textY;

    GFL_TextRendererDrawToBitmapEx(bitmap, (80 - width) / 2, 0, str, work->font, BUTTON_TEXT_COLOR);
    textX = work->rects[CODE_INPUT_RECT_BACK + button].left + 20;
    textY = (work->rects[CODE_INPUT_RECT_BACK + button].top + work->rects[CODE_INPUT_RECT_BACK + button].bottom) / 2;
    setup.bitmap = bitmap;
    setup.x = textX;
    setup.y = textY - 7;
    setup.palette = work->plttResource[CODE_INPUT_RESOURCE_BUTTON];
    setup.paletteOffset = 0;
    setup.priority = 0;
    setup.bgPriority = 0;
    setup.surface = 0;
    setup.vramType = CELL_ACTOR_VRAM_MAIN;
    work->buttonText[button] = BmpOam_ActorAdd(work->bmpOam, &setup);
    BmpOam_ActorBmpTrans(work->buttonText[button]);
    GFL_BitmapFree(bitmap);
    GFL_StringBufFree(str);
    GFL_MessageDataFree(messageData);
}

void CodeInputDisplay_CreateMessageWindow(BmpWindow **window, u32 messageId, int bg, int x, int y, int width,
                                          int height, Font *font, int number) {
    *window = BmpWindow_CreateDynamic(bg, x, y, width, height, MESSAGE_PALETTE, TRUE);
    BmpWindow_DrawFrame(*window, 2, FRAME_CHAR, FRAME_PALETTE);
    BmpWindow_FlushMap(*window);
    CodeInputDisplay_DrawMessage(*window, messageId, font, number);
}

// Draws a message of the screen's text bank, with a number for its "{0}"
void CodeInputDisplay_DrawMessage(BmpWindow *window, u32 messageId, Font *font, int number) {
    WordSet *wordSet = GFL_WordSetSystemCreateDefault(HEAPID_CODE_INPUT);
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_CODE_INPUT, HEAPID_CODE_INPUT);
    StringBuf *format = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
    StringBuf *str = GFL_StringBufCreate(88, HEAPID_CODE_INPUT);

    WordSetNumber(wordSet, 0, number, 2, NUMBER_PAD_ZERO, TRUE);
    GFL_WordSetFormatStringBuffer(wordSet, str, format);
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 15);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 0, 0, str, font);
    GFL_StringBufFree(str);
    GFL_StringBufFree(format);
    GFL_MessageDataFree(messageData);
    GFL_WordSetSystemFree(wordSet);
    BmpWindow_FlushChar(window);
    GFL_BGSystemLoadScript(MESSAGE_BG);
}

// Says that there is no such train or rank
void CodeInputDisplay_DrawErrorMessage(BmpWindow *window, u32 mode, Font *font, int number) {
    if (mode == CODE_INPUT_MODE_TRAIN) {
        CodeInputDisplay_DrawMessage(window, CodeInput_Text_ThereNoSuchTrain, font, number);
    } else if (mode == CODE_INPUT_MODE_RANK) {
        CodeInputDisplay_DrawMessage(window, CodeInput_Text_ThereNoSuchRank, font, number);
    }
}
