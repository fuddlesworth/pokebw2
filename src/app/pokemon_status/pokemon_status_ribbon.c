// The ROM names this file p_sta_ribbon.c.
#include "app/pokemon_status/pokemon_status_local.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "pml/pml_pokemon_party.h"
#include "system/sound/sound_system.h"

// The summary screen's ribbon page: a scrolling list of the Pokémon's ribbons, each a row drawn into a bitmap shown
// by sprites, and the name, description and icon of the ribbon picked. The names of the fields and functions are
// guesses

#define ROW_COUNT 10
#define ROWS_SHOWN 6
#define ROW_HEIGHT 24
#define ROW_X 8
#define ROW_NONE 0xff
// No entry has the cursor
#define CURSOR_NONE 0xff
// The list's area: the first row's y, the right edge and the bottom
#define LIST_TOP 8
#define LIST_RIGHT 144
#define LIST_BOTTOM 168
// The lowest y the cursor's row is scrolled to
#define CURSOR_Y_MAX 128
// The message of the first category's heading, followed by the others in RIBBON_CATEGORY_ order
#define MESSAGE_CATEGORY_FIRST 0xa0
#define ENTRY_NONE 0xffff
// The size of a row's characters, 17x3 tiles
#define ROW_CHAR_SIZE (17 * 3 * 32)

// A row of the list, which shows an entry
typedef struct {
    u16 entry;
    u32 unk4;
    // Never set, and the work isn't cleared when it is allocated, so the check of it reads what the heap held
    BOOL isPrinting;
    GFLBitmap *bitmap;
    PokemonStatusOamActor *oam;
} RibbonRow;

// A ribbon the Pokémon has, its category and its number among them
typedef struct {
    BOOL isValid;
    u8 ribbon;
    u8 category;
    u8 number;
} RibbonEntry;

struct PokemonStatusRibbonWork {
    BOOL isShown;
    BOOL isDetailShown;
    BOOL isDetailPending;
    BOOL needsRedraw;
    u8 ribbonCount;
    u32 scrollY;
    u32 iconChars;
    CellActor *icon;
    BmpWindow *nameWindow;
    BmpWindow *descWindow;
    PokemonStatusScreen screens[4];
    NNSG2dCharacterData *rowChars;
    void *rowCharsFile;
    MessageData *messageData;
    CellActor *cursor;
    u8 cursorRow;
    u8 cursorEntry;
    u8 previousCursorRow;
    int scrollSpeed;
    u8 seWait;
    BOOL isDragging;
    BOOL cursorMoved;
    PokemonStatusOam *oam;
    RibbonRow rows[ROW_COUNT];
    RibbonEntry entries[RIBBON_COUNT];
};

static void PokemonStatusRibbon_HandleInput(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon);
static BOOL PokemonStatusRibbon_HandleDetailKeys(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon);
static void PokemonStatusRibbon_HandleDetailTouch(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon);
static s32 PokemonStatusRibbon_GetTouchedRow(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon);
static void PokemonStatusRibbon_SelectVisibleRow(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon);
static void PokemonStatusRibbon_MoveCursor(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon, u8 row);
static void PokemonStatusRibbon_Scroll(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon, s16 dy);
static void PokemonStatusRibbon_DrawRow(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon, RibbonRow *row);
static void PokemonStatusRibbon_Update(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon);
static u8 PokemonStatusRibbon_GetRowIndex(PokemonStatusRibbonWork *ribbon, u8 row);
static u32 PokemonStatusRibbon_GetRowEntry(PokemonStatusRibbonWork *ribbon, u8 row);
static s16 PokemonStatusRibbon_GetRowY(PokemonStatusRibbonWork *ribbon, u8 row);
static void PokemonStatusRibbon_PrintDetail(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon);
static void PokemonStatusRibbon_ShowDetail(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon);
static void PokemonStatusRibbon_FreeDetailWindows(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon);
static void PokemonStatusRibbon_HideDetail(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon);

PokemonStatusRibbonWork *PokemonStatusRibbon_Create(PokemonStatusWork *work) {
    PokemonStatusRibbonWork *ribbon =
        GFL_HeapAllocate(work->heapId, sizeof(PokemonStatusRibbonWork), FALSE, "p_sta_ribbon.c", 175);

    ribbon->isShown = FALSE;
    ribbon->seWait = 0;
    ribbon->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_RIBBON_NAMES, work->heapId);
    return ribbon;
}

void PokemonStatusRibbon_Free(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    GFL_MessageDataFree(ribbon->messageData);
    GFL_HeapFree(ribbon);
}

void PokemonStatusRibbon_Main(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    PokemonStatusRibbon_HandleInput(work, ribbon);
    if (ribbon->isDetailPending == TRUE) {
        if (PrintQueue_IsEmpty(work->printQueue) == TRUE) {
            PokemonStatusRibbon_HideDetail(work, ribbon);
            PokemonStatusRibbon_ShowDetail(work, ribbon);
            ribbon->isDetailPending = FALSE;
        }
    } else {
        PokemonStatusRibbon_Update(work, ribbon);
    }
    if (ribbon->seWait != 0) {
        ribbon->seWait--;
    }
}

void PokemonStatusRibbon_LoadResources(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon, ArcTool *arc) {
    ribbon->screens[0].file = GFL_G2DIOReadNSCRArc(arc, 68, FALSE, &ribbon->screens[0].screen, work->heapId);
    ribbon->screens[1].file = GFL_G2DIOReadNSCRArc(arc, 69, FALSE, &ribbon->screens[1].screen, work->heapId);
    ribbon->screens[2].file = GFL_G2DIOReadNSCRArc(arc, 70, FALSE, &ribbon->screens[2].screen, work->heapId);
    ribbon->screens[3].file = GFL_G2DIOReadNSCRArc(arc, 71, FALSE, &ribbon->screens[3].screen, work->heapId);
    ribbon->rowCharsFile = GFL_G2DIOReadOBJNCGRArc(arc, 14, FALSE, &ribbon->rowChars, work->heapId);
    ribbon->oam = PokemonStatusOam_Create(work->heapId, work->actorUnit);
}

void PokemonStatusRibbon_FreeResources(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    if (ribbon->isShown == TRUE) {
        PokemonStatusRibbon_Unload(work, ribbon);
    }
    PokemonStatusOam_Free(ribbon->oam);
    GFL_HeapFree(ribbon->rowCharsFile);
    GFL_HeapFree(ribbon->screens[0].file);
    GFL_HeapFree(ribbon->screens[1].file);
    GFL_HeapFree(ribbon->screens[2].file);
    GFL_HeapFree(ribbon->screens[3].file);
}

void PokemonStatusRibbon_CreateActors(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    CellActorSetup setup;
    PokemonStatusOamSetup oamSetup;
    u8 i;
    u8 *vram;

    setup.x = 0;
    setup.y = 0;
    setup.priority = 10;
    setup.bgPriority = 0;
    setup.sequence = 0;
    ribbon->cursor = CellActor_Create(work->actorUnit, work->clResources[PSTA_RESOURCE_CHAR(12)],
                                      work->clResources[PSTA_RESOURCE_PLTT(11)],
                                      work->clResources[PSTA_RESOURCE_CELL(12)], &setup, 0, work->heapId);
    CellActor_SetVisible(ribbon->cursor, FALSE);
    oamSetup.x = ROW_X;
    oamSetup.palette = work->clResources[PSTA_RESOURCE_PLTT(8)];
    oamSetup.paletteOffset = 0;
    oamSetup.priority = 0;
    oamSetup.bgPriority = 2;
    oamSetup.surface = 0;
    oamSetup.vramType = 0;
    vram = (u8 *)G2_GetOBJCharPtr() + 0x20000;
    for (i = 0; i < ROW_COUNT; i++) {
        oamSetup.y = PokemonStatusRibbon_GetRowY(ribbon, i);
        ribbon->rows[i].bitmap = GFL_BitmapWrapVRAM(vram - (i + 1) * ROW_CHAR_SIZE, 17, 3, 32, work->heapId);
        oamSetup.bitmap = ribbon->rows[i].bitmap;
        ribbon->rows[i].oam = PokemonStatusOam_CreateActor(ribbon->oam, &oamSetup);
        PokemonStatusOam_SetVisible(ribbon->rows[i].oam, FALSE);
    }
}

void PokemonStatusRibbon_FreeActors(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    u8 i;

    CellActor_Delete(ribbon->cursor);
    for (i = 0; i < ROW_COUNT; i++) {
        PokemonStatusOam_FreeActor(ribbon->rows[i].oam);
        GFL_BitmapFree(ribbon->rows[i].bitmap);
    }
}

static void PokemonStatusRibbon_HandleInput(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    s32 hit;

    if (work->isInputEnabled == TRUE) {
        if (ribbon->ribbonCount == 0) {
            return;
        }
        hit = PokemonStatusRibbon_GetTouchedRow(work, ribbon);
        if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_A || hit != TOUCH_RECT_NONE) {
            ribbon->scrollSpeed = 0;
            PokemonStatus_EnableInput(work, FALSE);
            if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_A) {
                PokemonStatusRibbon_SelectVisibleRow(work, ribbon);
                work->isTouch = FALSE;
            } else {
                ribbon->isDragging = TRUE;
                ribbon->cursorRow = hit;
                ribbon->cursorMoved = TRUE;
                ribbon->cursorEntry = PokemonStatusRibbon_GetRowEntry(ribbon, hit);
                PokemonStatus_EnableInput(work, FALSE);
                work->isTouch = TRUE;
            }
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            PokemonStatusRibbon_FreeDetailWindows(work, ribbon);
            PokemonStatusRibbon_PrintDetail(work, ribbon);
        }
    } else if (ribbon->isDetailPending == FALSE && PokemonStatusRibbon_HandleDetailKeys(work, ribbon) == FALSE) {
        PokemonStatusRibbon_HandleDetailTouch(work, ribbon);
    }
}

static BOOL PokemonStatusRibbon_HandleDetailKeys(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    u8 i;
    s16 y;
    u8 row;

    if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_B) {
        PokemonStatus_EnableInput(work, TRUE);
        CellActor_SetSequence(work->buttons[PSTA_BUTTON_BACK], 9);
        CellActor_SetVisible(ribbon->cursor, FALSE);
        ribbon->cursorRow = ROW_NONE;
        ribbon->cursorEntry = CURSOR_NONE;
        ribbon->cursorMoved = TRUE;
        PokemonStatusRibbon_FreeDetailWindows(work, ribbon);
        PokemonStatusRibbon_HideDetail(work, ribbon);
        work->isTouch = FALSE;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return TRUE;
    }
    if (work->isTouch == TRUE) {
        if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_A || GCTX_HIDGetPressedKeys() == PAD_KEY_DOWN ||
            GCTX_HIDGetPressedKeys() == PAD_KEY_UP) {
            y = -16;
            ribbon->scrollSpeed = 0;
            ribbon->isDragging = FALSE;
            for (i = 0; i < ROW_COUNT; i++) {
                if (ribbon->cursorEntry == ribbon->rows[i].entry) {
                    y = PokemonStatusRibbon_GetRowY(ribbon, i);
                }
            }
            if (y < -4 || y > LIST_BOTTOM - ROW_HEIGHT) {
                PokemonStatusRibbon_SelectVisibleRow(work, ribbon);
            }
            PokemonStatusRibbon_FreeDetailWindows(work, ribbon);
            PokemonStatusRibbon_PrintDetail(work, ribbon);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            work->isTouch = FALSE;
            return TRUE;
        }
    } else if (GCTX_HIDGetTypedKeys() == PAD_KEY_DOWN) {
        row = ribbon->cursorRow + 1;
        if (row >= ROW_COUNT) {
            row -= ROW_COUNT;
        }
        if (ribbon->rows[row].entry != ENTRY_NONE) {
            ribbon->cursorRow = row;
            ribbon->cursorMoved = TRUE;
            if (PokemonStatusRibbon_GetRowY(ribbon, ribbon->cursorRow) > CURSOR_Y_MAX) {
                // The distance is a u8 going down, but an s16 going up
                u8 dy = PokemonStatusRibbon_GetRowY(ribbon, ribbon->cursorRow) - CURSOR_Y_MAX;

                PokemonStatusRibbon_Scroll(work, ribbon, dy);
            }
            PokemonStatusRibbon_MoveCursor(work, ribbon, ribbon->cursorRow);
            PokemonStatusRibbon_FreeDetailWindows(work, ribbon);
            PokemonStatusRibbon_PrintDetail(work, ribbon);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
        return TRUE;
    } else if (GCTX_HIDGetTypedKeys() == PAD_KEY_UP) {
        if (ribbon->cursorRow == 0) {
            row = ROW_COUNT - 1;
        } else {
            row = ribbon->cursorRow - 1;
        }
        if (ribbon->rows[row].entry != ENTRY_NONE) {
            ribbon->cursorRow = row;
            ribbon->cursorMoved = TRUE;
            if (PokemonStatusRibbon_GetRowY(ribbon, ribbon->cursorRow) < LIST_TOP) {
                s16 dy = PokemonStatusRibbon_GetRowY(ribbon, ribbon->cursorRow) - LIST_TOP;

                PokemonStatusRibbon_Scroll(work, ribbon, dy);
            }
            PokemonStatusRibbon_MoveCursor(work, ribbon, ribbon->cursorRow);
            PokemonStatusRibbon_FreeDetailWindows(work, ribbon);
            PokemonStatusRibbon_PrintDetail(work, ribbon);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
        return TRUE;
    }
    return FALSE;
}

static void PokemonStatusRibbon_HandleDetailTouch(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    s32 hit;
    s16 dy;
    int speed;

    if (work->touchHit == PSTA_BUTTON_BACK) {
        PokemonStatus_EnableInput(work, TRUE);
        CellActor_SetSequence(work->buttons[PSTA_BUTTON_BACK], 9);
        CellActor_SetVisible(ribbon->cursor, FALSE);
        ribbon->cursorRow = ROW_NONE;
        ribbon->cursorEntry = CURSOR_NONE;
        ribbon->cursorMoved = TRUE;
        work->isTouch = TRUE;
        PokemonStatusRibbon_FreeDetailWindows(work, ribbon);
        PokemonStatusRibbon_HideDetail(work, ribbon);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        return;
    }
    if (GFL_HIDIsTouchPressed() == TRUE && work->touchX > ROW_X && work->touchX < LIST_RIGHT) {
        hit = PokemonStatusRibbon_GetTouchedRow(work, ribbon);
        if (hit != TOUCH_RECT_NONE) {
            ribbon->cursorRow = hit;
            ribbon->cursorMoved = TRUE;
            ribbon->cursorEntry = PokemonStatusRibbon_GetRowEntry(ribbon, hit);
            ribbon->isDragging = TRUE;
            ribbon->scrollSpeed = 0;
            CellActor_SetVisible(ribbon->cursor, FALSE);
            PokemonStatusRibbon_FreeDetailWindows(work, ribbon);
            PokemonStatusRibbon_PrintDetail(work, ribbon);
        }
        work->isTouch = TRUE;
    } else if (GFL_HIDIsTouchHeld() == TRUE && ribbon->isDragging == TRUE && work->touchX > ROW_X &&
               work->touchX < LIST_RIGHT) {
        dy = work->previousTouchY - work->touchY;
        speed = dy * 2;
        PokemonStatusRibbon_Scroll(work, ribbon, dy);
        if (speed >= 0 && ribbon->scrollSpeed > 0 && speed < ribbon->scrollSpeed) {
            ribbon->scrollSpeed = (ribbon->scrollSpeed + speed) / 2;
        } else if (speed <= 0 && ribbon->scrollSpeed < 0 && speed > ribbon->scrollSpeed) {
            ribbon->scrollSpeed = (ribbon->scrollSpeed + speed) / 2;
        } else {
            ribbon->scrollSpeed = speed;
        }
    } else {
        ribbon->isDragging = FALSE;
        if (ribbon->scrollSpeed < 0) {
            ribbon->scrollSpeed++;
            PokemonStatusRibbon_Scroll(work, ribbon, ribbon->scrollSpeed / 2);
        }
        if (ribbon->scrollSpeed > 0) {
            ribbon->scrollSpeed--;
            PokemonStatusRibbon_Scroll(work, ribbon, ribbon->scrollSpeed / 2);
        }
    }
}

static s32 PokemonStatusRibbon_GetTouchedRow(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    TouchRect rects[ROW_COUNT + 1];
    TouchRect *rect;
    u8 i;
    int y;

    for (i = 0; i < ROW_COUNT; i++) {
        y = PokemonStatusRibbon_GetRowY(ribbon, i);
        rect = &rects[i];
        rect->left = ROW_X;
        rect->right = LIST_RIGHT;
        if (y < 0) {
            rect->top = 0;
        } else if (y > LIST_BOTTOM) {
            rect->top = LIST_BOTTOM;
        } else {
            rect->top = y;
        }
        y += ROW_HEIGHT;
        if (y < 0) {
            rect->bottom = 0;
        } else if (y > LIST_BOTTOM) {
            rect->bottom = LIST_BOTTOM;
        } else {
            rect->bottom = y;
        }
        if (rect->top == 0 && rect->bottom == 0) {
            rect->top = TOUCH_RECT_SKIP;
        }
        if (PokemonStatusRibbon_GetRowEntry(ribbon, i) == ENTRY_NONE) {
            rect->top = TOUCH_RECT_SKIP;
        }
    }
    rects[ROW_COUNT].top = TOUCH_RECT_END;
    return GFL_HIDGetTouchPressedRect(rects);
}

static void PokemonStatusRibbon_SelectVisibleRow(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    PokemonStatusRibbon_MoveCursor(work, ribbon, (ribbon->scrollY + ROW_HEIGHT - 1) / ROW_HEIGHT % ROW_COUNT);
}

static void PokemonStatusRibbon_MoveCursor(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon, u8 row) {
    CellActorPosition pos;

    pos.x = ROW_X;
    pos.y = PokemonStatusRibbon_GetRowY(ribbon, row);
    CellActor_SetSurfacePosition(ribbon->cursor, &pos, 0);
    ribbon->cursorRow = row;
    ribbon->cursorMoved = TRUE;
    ribbon->cursorEntry = PokemonStatusRibbon_GetRowEntry(ribbon, row);
}

static void PokemonStatusRibbon_Scroll(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon, s16 dy) {
    int max = (ribbon->ribbonCount - ROWS_SHOWN) * ROW_HEIGHT;

    if (max < 0) {
        max = 0;
    }
    if (dy > ROW_HEIGHT) {
        dy = ROW_HEIGHT;
    }
    if (dy < -ROW_HEIGHT) {
        dy = -ROW_HEIGHT;
    }
    if ((s16)ribbon->scrollY + dy < 0) {
        ribbon->scrollY = 0;
    } else if (ribbon->scrollY + dy > max) {
        ribbon->scrollY = max;
    } else {
        ribbon->scrollY = ribbon->scrollY + dy;
    }
    if (dy != 0) {
        ribbon->needsRedraw = TRUE;
    }
}

void PokemonStatusRibbon_Load(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    u8 i;

    ribbon->cursorRow = ROW_NONE;
    ribbon->cursorEntry = CURSOR_NONE;
    ribbon->previousCursorRow = ROW_NONE;
    ribbon->scrollY = 0;
    ribbon->isShown = TRUE;
    ribbon->isDetailShown = FALSE;
    ribbon->isDetailPending = FALSE;
    ribbon->needsRedraw = TRUE;
    ribbon->nameWindow = NULL;
    ribbon->descWindow = NULL;
    for (i = 0; i < ROW_COUNT; i++) {
        ribbon->rows[i].entry = PokemonStatusRibbon_GetRowEntry(ribbon, i);
        PokemonStatusRibbon_DrawRow(work, ribbon, &ribbon->rows[i]);
    }
}

void PokemonStatusRibbon_Draw(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    u8 i;
    u16 entry;

    GFL_BGSystemLoadScriptArea(2, 0, 0, 32, 24, ribbon->screens[0].screen->rawData, 0, 0, 32, 32);
    GFL_BGSystemQueueScriptLoad(2);
    GFL_BGSystemBufferScriptDefault(6, ribbon->screens[1].screen->rawData, ribbon->screens[1].screen->szByte);
    GFL_BGSystemQueueScriptLoad(6);
    GFL_BGSystemLoadScriptArea(5, 0, 0, 32, 3, ribbon->screens[3].screen->rawData, 0, 0, 32, 32);
    GFL_BGSystemQueueScriptLoad(5);
    for (i = 0; i < ROW_COUNT; i++) {
        entry = ribbon->rows[i].entry;
        PokemonStatusOam_SetPosition(ribbon->rows[i].oam, ROW_X, PokemonStatusRibbon_GetRowY(ribbon, i));
        if (entry != ENTRY_NONE) {
            PokemonStatusOam_SetVisible(ribbon->rows[i].oam, TRUE);
            PokemonStatusOam_Upload(ribbon->rows[i].oam);
        } else {
            PokemonStatusOam_SetVisible(ribbon->rows[i].oam, FALSE);
        }
    }
    ribbon->scrollY = 0;
    ribbon->cursorRow = ROW_NONE;
    ribbon->cursorEntry = CURSOR_NONE;
    ribbon->previousCursorRow = ROW_NONE;
    ribbon->isShown = TRUE;
    ribbon->needsRedraw = TRUE;
    CellActor_SetSequence(work->buttons[PSTA_BUTTON_RIBBON], 5);
}

void PokemonStatusRibbon_Unload(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    ribbon->isShown = FALSE;
    if (ribbon->nameWindow != NULL) {
        BmpWindow_Free(ribbon->nameWindow);
        ribbon->nameWindow = NULL;
    }
    if (ribbon->descWindow != NULL) {
        BmpWindow_Free(ribbon->descWindow);
        ribbon->descWindow = NULL;
    }
}

void PokemonStatusRibbon_Clear(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    u8 i;

    for (i = 0; i < ROW_COUNT; i++) {
        PokemonStatusOam_SetVisible(ribbon->rows[i].oam, FALSE);
    }
    GFL_BGSystemFillScriptArea(1, 0, 0, 0, 19, 21, 16);
    GFL_BGSystemLoadScript(1);
    ribbon->isShown = FALSE;
    CellActor_SetSequence(work->buttons[PSTA_BUTTON_RIBBON], 2);
}

void PokemonStatusRibbon_LoadPokemon(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    u8 counts[RIBBON_CATEGORY_COUNT] = { 1, 1, 1, 1, 1 };
    BoxPkm *pkm = PokemonStatus_GetBoxPkm(work);
    u8 i;
    u8 count;
    u8 category;

    for (i = 0; i < RIBBON_COUNT; i++) {
        ribbon->entries[i].isValid = FALSE;
    }
    count = 0;
    for (i = 0; i < RIBBON_COUNT; i++) {
        if (PML_PkmGetParam(pkm, Ribbon_GetData(i, RIBBON_DATA_PARAM), NULL) == TRUE) {
            category = Ribbon_GetData(i, RIBBON_DATA_CATEGORY);
            ribbon->entries[count].isValid = TRUE;
            ribbon->entries[count].ribbon = i;
            ribbon->entries[count].category = category;
            ribbon->entries[count].number = counts[category];
            counts[category]++;
            count++;
        }
    }
    ribbon->ribbonCount = count;
    for (i = 0; i < ROW_COUNT; i++) {
        ribbon->rows[i].entry = PokemonStatusRibbon_GetRowEntry(ribbon, i);
    }
}

void PokemonStatusRibbon_UnloadPokemon(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
}

static void PokemonStatusRibbon_DrawRow(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon, RibbonRow *row) {
    RibbonEntry *entry = &ribbon->entries[row->entry];
    u8 *src;
    u8 *dst;
    StringBuf *format;
    StringBuf *str;
    WordSet *wordSet;

    if (entry->isValid == TRUE) {
        src = ribbon->rowChars->pRawData;
        dst = GFL_BitmapGetPixelData(row->bitmap);
        if (row->entry == ribbon->cursorEntry) {
            src += ROW_CHAR_SIZE;
        }
        MI_CpuCopy8(src, dst, ROW_CHAR_SIZE);
        format = GFL_MessageDataLoadStringBufferNew(ribbon->messageData, MESSAGE_CATEGORY_FIRST + entry->category);
        str = GFL_StringBufCreate(32, work->heapId);
        wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
        WordSetNumber(wordSet, 0, entry->number, 2, 2, 1);
        GFL_WordSetFormatStringBuffer(wordSet, str, format);
        GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
        GFL_TextRendererDrawToBitmap(row->bitmap, 10, 6, str, work->font);
        GFL_TextRndResetColorIndexLUT();
        GFL_StringBufFree(format);
        GFL_StringBufFree(str);
        GFL_WordSetSystemFree(wordSet);
        PokemonStatusOam_Upload(row->oam);
    }
}

static void PokemonStatusRibbon_Update(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    BOOL redrawn = FALSE;
    u8 i;
    u32 entry;
    s16 y;

    for (i = 0; i < ROW_COUNT; i++) {
        if (ribbon->needsRedraw == TRUE) {
            y = PokemonStatusRibbon_GetRowY(ribbon, i);
            PokemonStatusOam_SetPosition(ribbon->rows[i].oam, ROW_X, y);
            entry = PokemonStatusRibbon_GetRowEntry(ribbon, i);
            if (entry == ENTRY_NONE) {
                ribbon->rows[i].entry = entry;
                PokemonStatusOam_SetVisible(ribbon->rows[i].oam, FALSE);
            } else if (entry != ribbon->rows[i].entry) {
                redrawn = TRUE;
                ribbon->rows[i].entry = entry;
                PokemonStatusRibbon_DrawRow(work, ribbon, &ribbon->rows[i]);
                PokemonStatusOam_SetVisible(ribbon->rows[i].oam, TRUE);
            }
        }
        if (ribbon->rows[i].isPrinting == TRUE &&
            PrintQueue_IsBitmapPending(work->printQueue, ribbon->rows[i].bitmap) == FALSE) {
            ribbon->rows[i].isPrinting = FALSE;
            PokemonStatusOam_Upload(ribbon->rows[i].oam);
        }
    }
    if (redrawn == TRUE && ribbon->seWait == 0) {
        GFL_SEPlayKeepVol(SEQ_SE_SYS_06, 1);
        ribbon->seWait = 3;
    }
    if (ribbon->cursorMoved == TRUE) {
        if (ribbon->cursorRow < ROW_COUNT) {
            PokemonStatusRibbon_DrawRow(work, ribbon, &ribbon->rows[ribbon->cursorRow]);
        }
        if (ribbon->previousCursorRow < ROW_COUNT) {
            PokemonStatusRibbon_DrawRow(work, ribbon, &ribbon->rows[ribbon->previousCursorRow]);
        }
        ribbon->previousCursorRow = ribbon->cursorRow;
        ribbon->cursorMoved = FALSE;
    }
    ribbon->needsRedraw = FALSE;
}

static u8 PokemonStatusRibbon_GetRowIndex(PokemonStatusRibbonWork *ribbon, u8 row) {
    u8 top = ribbon->scrollY / ROW_HEIGHT;
    s8 offset = row - (u8)(top % ROW_COUNT);

    if (offset < -2) {
        offset += ROW_COUNT;
    }
    if (offset > 8) {
        offset -= ROW_COUNT;
    }
    return top + offset;
}

static u32 PokemonStatusRibbon_GetRowEntry(PokemonStatusRibbonWork *ribbon, u8 row) {
    u32 entry = PokemonStatusRibbon_GetRowIndex(ribbon, row);

    if (entry >= ribbon->ribbonCount) {
        entry = ENTRY_NONE;
    }
    return entry;
}

static s16 PokemonStatusRibbon_GetRowY(PokemonStatusRibbonWork *ribbon, u8 row) {
    u8 top = ribbon->scrollY / ROW_HEIGHT;
    u8 scroll = ribbon->scrollY % ROW_HEIGHT;
    s8 offset = row - (u8)(top % ROW_COUNT);

    if (offset < -2) {
        offset += ROW_COUNT;
    }
    if (offset > 8 && top > ROWS_SHOWN) {
        offset -= ROW_COUNT;
    }
    return offset * ROW_HEIGHT + LIST_TOP - scroll;
}

static void PokemonStatusRibbon_PrintDetail(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    u8 id;
    StringBuf *str;

    ribbon->nameWindow = BmpWindow_CreateDynamic(4, 5, 7, 22, 2, 14, 1);
    ribbon->descWindow = BmpWindow_CreateDynamic(4, 1, 16, 30, 4, 14, 1);
    id = ribbon->entries[ribbon->cursorEntry].ribbon;
    str = GFL_MessageDataLoadStringBufferNew(ribbon->messageData, Ribbon_GetData(id, RIBBON_DATA_NAME));
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(ribbon->nameWindow), 1, 1, str, work->font,
                          PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    str = GFL_MessageDataLoadStringBufferNew(ribbon->messageData, Ribbon_GetDescription(id));
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(ribbon->descWindow), 1, 1, str, work->font,
                          PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);
    ribbon->isDetailPending = TRUE;
}

static void PokemonStatusRibbon_ShowDetail(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    u8 id = ribbon->entries[ribbon->cursorEntry].ribbon;
    BmpWindow *window;
    ArcTool *arc;
    CellActorSetup setup;

    window = ribbon->nameWindow;
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
    window = ribbon->descWindow;
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
    arc = GFL_ArcSystemCreateFileHandle(ARCID_P_STATUS, work->heapId);
    ribbon->iconChars = CellActorSystem_LoadChars(arc, Ribbon_GetData(id, RIBBON_DATA_ICON), FALSE, 1, work->heapId);
    GFL_ArcToolFree(arc);
    setup.x = 128;
    setup.y = 100;
    setup.priority = 10;
    setup.bgPriority = 0;
    setup.sequence = 0;
    ribbon->icon = CellActor_Create(work->actorUnit, ribbon->iconChars, work->clResources[PSTA_RESOURCE_PLTT(7)],
                                    work->clResources[PSTA_RESOURCE_CELL(11)], &setup, 1, work->heapId);
    CellActor_SetPalette(ribbon->icon, (u8)Ribbon_GetData(id, RIBBON_DATA_PALETTE), 1);
    CellActor_SetVisible(ribbon->icon, TRUE);
    GFL_BGSystemBufferScriptDefault(6, ribbon->screens[2].screen->rawData, ribbon->screens[2].screen->szByte);
    GFL_BGSystemQueueScriptLoad(6);
    ribbon->isDetailShown = TRUE;
}

static void PokemonStatusRibbon_FreeDetailWindows(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    if (ribbon->nameWindow != NULL) {
        BmpWindow_Free(ribbon->nameWindow);
        ribbon->nameWindow = NULL;
    }
    if (ribbon->descWindow != NULL) {
        BmpWindow_Free(ribbon->descWindow);
        ribbon->descWindow = NULL;
    }
}

static void PokemonStatusRibbon_HideDetail(PokemonStatusWork *work, PokemonStatusRibbonWork *ribbon) {
    if (ribbon->isDetailShown == TRUE) {
        CellActorSystem_FreeChars(ribbon->iconChars);
        CellActor_Delete(ribbon->icon);
        GFL_BGSystemFillScriptAsync(4, 0);
        GFL_BGSystemQueueScriptLoad(4);
        ribbon->isDetailShown = FALSE;
        GFL_BGSystemBufferScriptDefault(6, ribbon->screens[1].screen->rawData, ribbon->screens[1].screen->szByte);
        GFL_BGSystemQueueScriptLoad(6);
    }
}
