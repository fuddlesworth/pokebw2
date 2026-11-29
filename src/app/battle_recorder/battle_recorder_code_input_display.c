// The graphics of the Battle Recorder's code input: the actors of the digits, cursors and buttons on the lower
// screen, from resources that the screen has loaded with br_res.c. The ROM has no name for this file;
// "br_codein_disp.c" is a guess after overlay 205's codein_disp.c, which it is a copy of. Our names

#include "types.h"
#include "app/battle_recorder/battle_recorder_code_input.h"
#include "app/battle_recorder/battle_recorder_code_input_private.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "text/system/battle_recorder.h"

// The digits' animations: the ten large digits after an empty place, then the same small. The bar follows
#define SEQUENCE_SMALL 11
#define SEQUENCE_BAR 22
// The animation of the cursor that flashes on a pressed key
#define SEQUENCE_CURSOR_PRESS 3

#define CODE_X 76
#define CODE_Y 24
#define CODE_PRIORITY 10

static void BattleRecorderCodeInputDisplay_FreeBmpOam(BattleRecorderCodeInputWork *work);
static void BattleRecorderCodeInputDisplay_LoadButtonTextPltt(BattleRecorderCodeInputWork *work);
static void BattleRecorderCodeInputDisplay_AddButtonText(BattleRecorderCodeInputWork *work, int button, int x, int y,
                                                         int unused);

// The names of Back and OK
static const u32 sBattleRecorderCodeInputButtonMessages[BATTLE_RECORDER_CODE_INPUT_BUTTON_COUNT] = {
    BattleRecorder_Text_Quit, BattleRecorder_Text_Ok
};

// Takes the resources of the digits, the cursors and the buttons from the ones the screen loaded
void BattleRecorderCodeInputDisplay_GetResources(BattleRecorderCodeInputWork *work) {
    BattleRecorderResourceObjData data;
    BOOL ret;

    ret = BattleRecorderResource_GetObjData(work->param.res, BATTLE_RECORDER_RESOURCE_OBJ_CODE_INPUT_CODE, &data);
    GFL_ASSERT(ret);
    work->plttResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CODE] = data.plt;
    work->charResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CODE] = data.character;
    work->cellAnimResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CODE] = data.cell;
    ret = BattleRecorderResource_GetObjData(work->param.res, BATTLE_RECORDER_RESOURCE_OBJ_CODE_INPUT_CURSOR, &data);
    GFL_ASSERT(ret);
    work->plttResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CURSOR] = data.plt;
    work->charResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CURSOR] = data.character;
    work->cellAnimResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CURSOR] = data.cell;
    ret = BattleRecorderResource_GetObjData(work->param.res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, &data);
    GFL_ASSERT(ret);
    work->plttResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_BUTTON] = data.plt;
    work->charResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_BUTTON] = data.character;
    work->cellAnimResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_BUTTON] = data.cell;
}

void BattleRecorderCodeInputDisplay_Free(BattleRecorderCodeInputWork *work) {
    int i;

    for (i = 0; i < work->codeMax; i++) {
        CellActor_Delete(work->code[i].actor);
    }
    for (i = 0; i < BATTLE_RECORDER_CODE_INPUT_BAR_COUNT; i++) {
        CellActor_Delete(work->bar[i].actor);
        CellActor_Delete(work->button[i].actor);
    }
    for (i = 0; i < BATTLE_RECORDER_CODE_INPUT_CURSOR_COUNT; i++) {
        CellActor_Delete(work->cur[i].actor);
    }
    BattleRecorderCodeInputDisplay_FreeBmpOam(work);
}

// Adds the digits' actors, with a bar after each of the first two groups
void BattleRecorderCodeInputDisplay_AddCodeActors(BattleRecorderCodeInputWork *work) {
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
    for (i = 0; i < work->codeMax + BATTLE_RECORDER_CODE_INPUT_BAR_COUNT; i++) {
        if (i == work->bar[bar].state + bar + 1) {
            setup.x = CODE_X + i * 8;
            setup.y = CODE_Y;
            setup.sequence = SEQUENCE_BAR;
            work->bar[bar].actor = CellActor_Create(unit, work->charResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CODE],
                                                    work->plttResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CODE],
                                                    work->cellAnimResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CODE],
                                                    &setup, CELL_ACTOR_SURFACE_SUB, work->heapId);
            CellActor_SetObjMode(work->bar[bar].actor, GX_OAM_MODE_XLU);
            bar++;
        } else {
            setup.x = CODE_X + i * 8;
            setup.y = CODE_Y;
            setup.sequence =
                BattleRecorderCodeInputDisplay_GetCodeSequence(work->code[digit].state, work->code[digit].size);
            work->code[digit].actor =
                CellActor_Create(unit, work->charResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CODE],
                                 work->plttResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CODE],
                                 work->cellAnimResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CODE], &setup,
                                 CELL_ACTOR_SURFACE_SUB, work->heapId);
            CellActor_SetObjMode(work->code[digit].actor, GX_OAM_MODE_XLU);
            digit++;
        }
    }
}

void BattleRecorderCodeInputDisplay_AddCursorActors(BattleRecorderCodeInputWork *work) {
    CellActorUnit *unit = work->unit;
    CellActorSetup setup;

    setup.x = 0;
    setup.y = 0;
    setup.sequence = 0;
    setup.priority = 0;
    setup.bgPriority = 0;
    work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE].actor =
        CellActor_Create(unit, work->charResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CURSOR],
                         work->plttResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CURSOR],
                         work->cellAnimResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CURSOR], &setup,
                         CELL_ACTOR_SURFACE_SUB, work->heapId);
    CellActor_SetObjMode(work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE].actor, GX_OAM_MODE_XLU);
    work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].actor =
        CellActor_Create(unit, work->charResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CURSOR],
                         work->plttResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CURSOR],
                         work->cellAnimResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CURSOR], &setup,
                         CELL_ACTOR_SURFACE_SUB, work->heapId);
    CellActor_SetObjMode(work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].actor, GX_OAM_MODE_XLU);
    work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_PRESS].actor =
        CellActor_Create(unit, work->charResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CURSOR],
                         work->plttResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CURSOR],
                         work->cellAnimResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_CURSOR], &setup,
                         CELL_ACTOR_SURFACE_SUB, work->heapId);
    CellActor_SetObjMode(work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_PRESS].actor, GX_OAM_MODE_XLU);
    BattleRecorderCodeInputDisplay_SetCodeCursor(work, 0);
    CellActor_SetSequence(work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE].actor, 0);
    CellActor_SetAutoAnim(work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE].actor, TRUE);
    work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].move.x = 0;
    work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].move.y = 0;
    work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].state = 1;
    BattleRecorderCodeInputDisplay_SetKeyCursor(work, 0);
    CellActor_SetSequence(work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].actor,
                          work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].state);
    CellActor_SetAutoAnim(work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].actor, TRUE);
    CellActor_SetObjMode(work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].actor, GX_OAM_MODE_XLU);
    work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_PRESS].move.x = 0;
    work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_PRESS].move.y = 0;
    work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_PRESS].state = 1;
    BattleRecorderCodeInputDisplay_SetKeyCursor(work, 0);
    CellActor_SetSequence(work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_PRESS].actor,
                          work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_PRESS].state);
    CellActor_SetObjMode(work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_PRESS].actor, GX_OAM_MODE_XLU);
    CellActor_SetAutoAnim(work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_PRESS].actor, TRUE);
    BattleRecorderCodeInputDisplay_SetCursorVisible(work, BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY, FALSE);
    BattleRecorderCodeInputDisplay_SetCursorVisible(work, BATTLE_RECORDER_CODE_INPUT_CURSOR_PRESS, FALSE);
}

void BattleRecorderCodeInputDisplay_AddButtonActors(BattleRecorderCodeInputWork *work) {
    CellActorUnit *unit = work->unit;
    CellActorSetup setup;
    CellActorPosition pos;

    setup.x = 0;
    setup.y = 0;
    setup.sequence = 0;
    setup.priority = CODE_PRIORITY;
    setup.bgPriority = 0;
    work->button[BATTLE_RECORDER_CODE_INPUT_BUTTON_BACK].actor =
        CellActor_Create(unit, work->charResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_BUTTON],
                         work->plttResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_BUTTON],
                         work->cellAnimResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_BUTTON], &setup,
                         CELL_ACTOR_SURFACE_SUB, work->heapId);
    CellActor_SetObjMode(work->button[BATTLE_RECORDER_CODE_INPUT_BUTTON_BACK].actor, GX_OAM_MODE_XLU);
    setup.sequence = 1;
    work->button[BATTLE_RECORDER_CODE_INPUT_BUTTON_OK].actor =
        CellActor_Create(unit, work->charResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_BUTTON],
                         work->plttResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_BUTTON],
                         work->cellAnimResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_BUTTON], &setup,
                         CELL_ACTOR_SURFACE_SUB, work->heapId);
    CellActor_SetObjMode(work->button[BATTLE_RECORDER_CODE_INPUT_BUTTON_OK].actor, GX_OAM_MODE_XLU);
    pos.x = work->rects[BATTLE_RECORDER_CODE_INPUT_RECT_BACK].left;
    pos.y = work->rects[BATTLE_RECORDER_CODE_INPUT_RECT_BACK].top + 16;
    CellActor_SetSurfacePosition(work->button[BATTLE_RECORDER_CODE_INPUT_BUTTON_BACK].actor, &pos,
                                 CELL_ACTOR_SURFACE_SUB);
    CellActor_SetSequence(work->button[BATTLE_RECORDER_CODE_INPUT_BUTTON_BACK].actor, 0);
    pos.x = work->rects[BATTLE_RECORDER_CODE_INPUT_RECT_OK].left;
    pos.y = work->rects[BATTLE_RECORDER_CODE_INPUT_RECT_OK].top + 16;
    CellActor_SetSurfacePosition(work->button[BATTLE_RECORDER_CODE_INPUT_BUTTON_OK].actor, &pos,
                                 CELL_ACTOR_SURFACE_SUB);
    CellActor_SetSequence(work->button[BATTLE_RECORDER_CODE_INPUT_BUTTON_OK].actor, 1);
}

void BattleRecorderCodeInputDisplay_SetCursorVisible(BattleRecorderCodeInputWork *work, int cursor, BOOL visible) {
    CellActor_SetVisible(work->cur[cursor].actor, visible);
}

// Puts the code's cursor under a digit
void BattleRecorderCodeInputDisplay_SetCodeCursor(BattleRecorderCodeInputWork *work, int digit) {
    CellActorPosition pos;
    CellActor *actor = work->code[digit].actor;

    work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE].state = digit;
    CellActor_GetSurfacePosition(actor, &pos, CELL_ACTOR_SURFACE_SUB);
    pos.y += 16;
    CellActor_SetSurfacePosition(work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE].actor, &pos, CELL_ACTOR_SURFACE_SUB);
}

// Puts the keys' cursor on a key and restarts its animation
void BattleRecorderCodeInputDisplay_SetKeyCursor(BattleRecorderCodeInputWork *work, int key) {
    CellActorPosition pos;
    int height = work->rects[BATTLE_RECORDER_CODE_INPUT_RECT_KEYS + key].bottom -
                 work->rects[BATTLE_RECORDER_CODE_INPUT_RECT_KEYS + key].top;
    int width = work->rects[BATTLE_RECORDER_CODE_INPUT_RECT_KEYS + key].right -
                work->rects[BATTLE_RECORDER_CODE_INPUT_RECT_KEYS + key].left;

    pos.x = width / 2 + work->rects[BATTLE_RECORDER_CODE_INPUT_RECT_KEYS + key].left;
    pos.y = height / 2 + work->rects[BATTLE_RECORDER_CODE_INPUT_RECT_KEYS + key].top;
    CellActor_SetSurfacePosition(work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].actor, &pos, CELL_ACTOR_SURFACE_SUB);
    CellActor_SetAnimTime(work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].actor, 0);
}

// Gives the keys' cursors their animations, and hides the keys' cursor while a press flashes or the touch screen is
// in use
void BattleRecorderCodeInputDisplay_UpdateCursors(BattleRecorderCodeInputWork *work) {
    int i;

    for (i = BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY; i < BATTLE_RECORDER_CODE_INPUT_CURSOR_COUNT; i++) {
        int sequence = CellActor_GetSequence(work->cur[i].actor);

        if (sequence == SEQUENCE_CURSOR_PRESS) {
            if (!CellActor_IsAnimActive(work->cur[i].actor)) {
                CellActor_SetSequence(work->cur[i].actor, work->cur[i].state);
                if (work->touchMode == TRUE) {
                    BattleRecorderCodeInputDisplay_SetCursorVisible(work, BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY, FALSE);
                } else {
                    BattleRecorderCodeInputDisplay_SetCursorVisible(work, BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY, TRUE);
                }
                BattleRecorderCodeInputDisplay_SetCursorVisible(work, BATTLE_RECORDER_CODE_INPUT_CURSOR_PRESS, FALSE);
            }
        } else {
            if (sequence != work->cur[i].state) {
                CellActor_SetSequence(work->cur[i].actor, work->cur[i].state);
            }
            if (CellActor_GetSequence(work->cur[i].actor) != SEQUENCE_CURSOR_PRESS) {
                if (work->touchMode == TRUE) {
                    BattleRecorderCodeInputDisplay_SetCursorVisible(work, BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY, FALSE);
                } else {
                    BattleRecorderCodeInputDisplay_SetCursorVisible(work, BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY, TRUE);
                }
            }
        }
    }
}

int BattleRecorderCodeInputDisplay_GetCodeSequence(int state, int size) {
    int base = 0;

    if (size == 0) {
        base = SEQUENCE_SMALL;
    }
    return base + state;
}

void BattleRecorderCodeInputDisplay_SetCodeSizes(BattleRecorderCodeInputWork *work) {
    int i;

    for (i = 0; i < work->codeMax; i++) {
        if (i >= work->largeStart && i < work->largeEnd) {
            work->code[i].size = 1;
        } else {
            work->code[i].size = 0;
        }
    }
}

void BattleRecorderCodeInputDisplay_SetCodePositions(BattleRecorderCodeInputWork *work, BOOL move) {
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
        CellActor_GetSurfacePosition(work->code[i].actor, &pos, CELL_ACTOR_SURFACE_SUB);
        if (!move) {
            pos.x = x;
            CellActor_SetSurfacePosition(work->code[i].actor, &pos, CELL_ACTOR_SURFACE_SUB);
        } else {
            work->code[i].move.x = (x - pos.x) / 4;
            work->code[i].move.y = 0;
            work->code[i].move.wait = 4;
            work->code[i].move.scale = 0;
        }
        if (i == work->bar[bar].state && bar != BATTLE_RECORDER_CODE_INPUT_BAR_COUNT) {
            CellActor_GetSurfacePosition(work->bar[bar].actor, &barPosition, CELL_ACTOR_SURFACE_SUB);
            if (work->largeStart == work->largeEnd) {
                x += 8;
            } else if (i > work->largeStart && i < work->largeEnd) {
                x += 20;
            } else {
                x += 8;
            }
            if (!move) {
                barPosition.x = x;
                CellActor_SetSurfacePosition(work->bar[bar].actor, &barPosition, CELL_ACTOR_SURFACE_SUB);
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
void BattleRecorderCodeInputDisplay_UpdateCodeRects(BattleRecorderCodeInputWork *work) {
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
        CellActor_GetSurfacePosition(work->code[i].actor, &pos, CELL_ACTOR_SURFACE_SUB);
        work->code[i].rect->top = pos.y - halfHeight;
        work->code[i].rect->left = pos.x - halfWidth;
        work->code[i].rect->bottom = pos.y + halfHeight;
        work->code[i].rect->right = pos.x + halfWidth;
    }
}

void BattleRecorderCodeInputDisplay_InitBmpOam(BattleRecorderCodeInputWork *work) {
    work->bmpOam = BmpOam_Init(work->heapId, work->unit);
}

static void BattleRecorderCodeInputDisplay_FreeBmpOam(BattleRecorderCodeInputWork *work) {
    BmpOam_ActorDel(work->buttonText[BATTLE_RECORDER_CODE_INPUT_BUTTON_BACK]);
    BmpOam_ActorDel(work->buttonText[BATTLE_RECORDER_CODE_INPUT_BUTTON_OK]);
    BmpOam_Exit(work->bmpOam);
}

// What is left of codein_disp.c's function, which loads the font's palette for the buttons' names: the names use the
// buttons' palette
static void BattleRecorderCodeInputDisplay_LoadButtonTextPltt(BattleRecorderCodeInputWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, work->heapId);

    GFL_ArcToolFree(arc);
}

void BattleRecorderCodeInputDisplay_AddButtonTexts(BattleRecorderCodeInputWork *work) {
    BattleRecorderCodeInputDisplay_LoadButtonTextPltt(work);
    BattleRecorderCodeInputDisplay_AddButtonText(work, BATTLE_RECORDER_CODE_INPUT_BUTTON_BACK, 32, 8, 0);
    BattleRecorderCodeInputDisplay_AddButtonText(work, BATTLE_RECORDER_CODE_INPUT_BUTTON_OK, 32, 8, 0);
}

// Draws the name of Back or OK and shows it on its button, x and y from the button's corner
static void BattleRecorderCodeInputDisplay_AddButtonText(BattleRecorderCodeInputWork *work, int button, int x, int y,
                                                         int unused) {
    BmpOamActorSetup setup;
    MessageData *messageData = BattleRecorderResource_GetMessageData(work->param.res);
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(messageData, sBattleRecorderCodeInputButtonMessages[button]);
    GFLBitmap *bitmap = GFL_BitmapCreate(10, 2, 0x20, work->heapId);
    int left;
    int top;

    GFL_TextRendererDrawToBitmap(bitmap, 1, 0, str, work->font);
    left = work->rects[BATTLE_RECORDER_CODE_INPUT_RECT_BACK + button].left;
    top = work->rects[BATTLE_RECORDER_CODE_INPUT_RECT_BACK + button].top;
    setup.bitmap = bitmap;
    setup.x = left + x;
    setup.y = top + y;
    setup.palette = work->plttResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_BUTTON];
    setup.paletteOffset = 0;
    setup.priority = 0;
    setup.bgPriority = 0;
    setup.surface = CELL_ACTOR_SURFACE_SUB;
    setup.vramType = CELL_ACTOR_VRAM_SUB;
    work->buttonText[button] = BmpOam_ActorAdd(work->bmpOam, &setup);
    BmpOam_ActorBmpTrans(work->buttonText[button]);
    BmpOam_ActorSetObjMode(work->buttonText[button], GX_OAM_MODE_XLU);
    GFL_BitmapFree(bitmap);
    GFL_StringBufFree(str);
}
