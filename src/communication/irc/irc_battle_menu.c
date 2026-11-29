// The ROM names this file ircbattlemenu.c.
// The IR battle menu: the touch screen menu of the infrared (and Wi-Fi) battle start. The name is the ROM's string,
// from GFL_HeapAllocate's calls. It is the older sibling of gsync_menu.c.
// Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0).
// Additional helper and table names are our descriptive guesses.
#include "types.h"
#include "communication/irc/irc_battle_match.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "field/event/event_irc_battle.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_button_manager.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/net/net_game_comm.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_wipe.h"
#include "text/system/ir_battle_menu.h"

#define IRC_MENU_BUTTON_WIN_MAX 4

// Whether a touch was handled
typedef enum {
    IRC_MENU_TOUCH_HANDLED = 1,
} IrcMenuTouchResult;

typedef struct IrcMenuWork IrcMenuWork;
typedef void (*IrcMenuStateFunction)(IrcMenuWork *work);
typedef BOOL (*IrcMenuTouchFunction)(u32 button, IrcMenuWork *work);

// A window's rectangle, in tiles
typedef struct {
    u32 x;
    u32 y;
    u32 width;
    u32 height;
} IrcMenuWindowRect;

struct IrcMenuWork {
    IrcMenuStateFunction state;
    // What a touched button does
    IrcMenuTouchFunction touchFunction;
    int mode;
    u32 choice;
    u16 heapId;
    BmpWindow *buttonWins[IRC_MENU_BUTTON_WIN_MAX];
    ButtonManager *buttonManager;
    MessageData *messageData;
    Font *font;
    GameData *gameData;
    u32 unk34;
    StringBuf *stringBuf;
    // The message window's frame, as LoadCursorImageEndOfHeap gives it
    u32 frameChars;
    // The sub screen BG's characters
    u32 bgChars;
    u32 mainBgChars;
    // The sub screen's first 8 palettes, as loaded and brightened
    u16 palettes[2][8][16];
    u8 unk248[0x20];
    TCB *vblankTask;
    CellActorUnit *cellUnit;
    u32 cellResource[6];
    u32 unk288;
    CellActor *actors2[2];
    CellActor *actors[5];
    KeyCursor *keyCursor;
    // The scroll of the sub screen's background
    s32 bgScroll;
    BmpWindow *messageWindow;
    PrintStream *printStream;
    TCBExManager *tcbManager;
    PrintQueue *printQueue;
    AppTaskMenu *yesNoMenu;
    AppTaskMenuItem yesNoItems[2];
    AppTaskMenuResource *menuResource;
    AppTaskMenuWindow *menuWindow;
    EventIRCWork *param;
    WaitIcon *waitIcon;
    // The sub screen's palettes kept while they are dimmed
    u16 *objPalettes;
    u16 *bgPalettes;
    u32 buttonCount;
    u32 saved;
    u32 unk2FC;
    // The button touched
    u32 selected;
    u8 unk304[2];
    u8 ending;
    u8 unk307;
};

static void IrcMenu_SetState(IrcMenuWork *work, IrcMenuStateFunction state);
// Sets the state, from a line that the debug build reported
static void IrcMenu_SetStateAtLine(IrcMenuWork *work, IrcMenuStateFunction state, int line);
static void IrcMenu_CreateBGs(IrcMenuWork *work);
static void IrcMenu_ShowMainMenu(IrcMenuWork *work);
static void IrcMenu_ShowPlayerCountMenu(IrcMenuWork *work);
static void IrcMenu_ShowBattleTypeMenu(IrcMenuWork *work);
static void IrcMenu_ShowBattleBoxMenu(IrcMenuWork *work);
static void IrcMenu_CreateMainButtons(IrcMenuWork *work);
static void IrcMenu_CreatePlayerCountButtons(IrcMenuWork *work);
static void IrcMenu_CreateBattleTypeButtons(IrcMenuWork *work);
static void IrcMenu_CreateBattleBoxButtons(IrcMenuWork *work);
static void IrcMenu_MainUpdate(IrcMenuWork *work);
static void IrcMenu_SubmenuUpdate(IrcMenuWork *work);
static void IrcMenu_BattleBoxUpdate(IrcMenuWork *work);
static void IrcMenu_StartExit(IrcMenuWork *work);
static void IrcMenu_AskSave(IrcMenuWork *work);
static void IrcMenu_WaitSaveQuestion(IrcMenuWork *work);
static BOOL IrcMenu_MainTouch(u32 button, IrcMenuWork *work);
static BOOL IrcMenu_PlayerCountTouch(u32 button, IrcMenuWork *work);
static BOOL IrcMenu_BattleTypeTouch(u32 button, IrcMenuWork *work);
static BOOL IrcMenu_BattleBoxTouch(u32 button, IrcMenuWork *work);
static BOOL IrcMenu_UpdateMessage(IrcMenuWork *work);
static void IrcMenu_PrintMessage(IrcMenuWork *work, BOOL instant);

// The first menu's button windows, where its messages are centered in them, and its touch rectangles
static IrcMenuWindowRect sWindowRectsA[] = {
    { 6, 6, 10, 4 },
    { 18, 6, 10, 4 },
    { 12, 11, 10, 4 },
    { 6, 19, 16, 4 },
};

static const s32 sCenterX[] = { 0x20, 0x21, 0x28, 0x2a };
static const s32 sCenterY[] = { 8, 8, 16, 8 };

// The infrared menu's buttons, by sTouchRectsA: the four choices, back, and second touch areas of three of the choices
enum {
    IRC_MENU_MAIN_BATTLE,
    IRC_MENU_MAIN_TRADE,
    IRC_MENU_MAIN_FEELING_CHECK,
    IRC_MENU_MAIN_FRIEND_CODE,
    IRC_MENU_MAIN_BACK,
    IRC_MENU_MAIN_BATTLE_2,
    IRC_MENU_MAIN_TRADE_2,
    IRC_MENU_MAIN_FRIEND_CODE_2,
};

// The buttons of the player count menu, the battle box menu and the battle type menu
enum {
    IRC_MENU_COUNT_TWO,
    IRC_MENU_COUNT_FOUR,
    IRC_MENU_COUNT_BACK,
};

enum {
    IRC_MENU_BOX_BATTLE_BOX,
    IRC_MENU_BOX_PARTY,
    IRC_MENU_BOX_BACK,
};

enum {
    IRC_MENU_TYPE_SINGLE,
    IRC_MENU_TYPE_DOUBLE,
    IRC_MENU_TYPE_TRIPLE,
    IRC_MENU_TYPE_ROTATION,
    IRC_MENU_TYPE_BACK,
};

static const TouchRect sTouchRectsA[] = {
    { 0x20, 0x50, 0x10, 0x80 }, { 0x20, 0x50, 0x80, 0xf0 }, { 0x50, 0x80, 0x40, 0xc0 },
    { 0x80, 0xb0, 0x18, 0x48 }, { 0xa0, 0xc0, 0xc0, 0xff }, { 0x50, 0x80, 0x08, 0x40 },
    { 0x50, 0x80, 0xc0, 0xf8 }, { 0x90, 0xb0, 0x48, 0x90 }, { TOUCH_RECT_END, 0, 0, 0 },
};

// The two-button menus' windows, and the first two-button menu's touch rectangles
static IrcMenuWindowRect sWindowRects2[] = {
    { 8, 8, 24, 4 },
    { 8, 14, 24, 4 },
};

static const TouchRect sTouchRects2[] = {
    { 0x30, 0x58, 0x08, 0xf8 },
    { 0x60, 0x88, 0x08, 0xf8 },
    { 0xa0, 0xc0, 0xc0, 0x00 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

// The four-button menu's windows and touch rectangles
static IrcMenuWindowRect sWindowRects3[] = {
    { 8, 2, 24, 4 },
    { 8, 7, 24, 4 },
    { 8, 12, 24, 4 },
    { 8, 17, 24, 4 },
};

static const TouchRect sTouchRects3[] = {
    { 0x00, 0x20, 0x08, 0xf8 }, { 0x28, 0x48, 0x08, 0xf8 }, { 0x50, 0x70, 0x08, 0xf8 },
    { 0x78, 0x98, 0x08, 0xf8 }, { 0xa0, 0xc0, 0xc0, 0x00 }, { TOUCH_RECT_END, 0, 0, 0 },
};

// The touch rectangles of the two-button menu whose choice becomes the event's useBattleBox
static const TouchRect sBattleBoxTouchRects[] = {
    { 0x38, 0x58, 0x08, 0xf8 },
    { 0x68, 0x88, 0x08, 0xf8 },
    { 0xa0, 0xc0, 0xc0, 0x00 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static void IrcMenu_SetState(IrcMenuWork *work, IrcMenuStateFunction state) {
    work->state = state;
}

static void IrcMenu_SetStateAtLine(IrcMenuWork *work, IrcMenuStateFunction state, int line) {
    IrcMenu_SetState(work, state);
}

static void IrcMenu_CreateBGs(IrcMenuWork *work) {
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x512,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            3,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
        GFL_BGSystemClearBG(0);
        GFL_BGSystemLoadScript(0);
        GFL_BGSystemSetBGEnabled(0, TRUE);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe800),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
        GFL_BGSystemClearBG(1);
        GFL_BGSystemLoadScript(1);
        GFL_BGSystemSetBGEnabled(1, TRUE);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf800),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            3,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(4, TRUE);
        GFL_BGSystemLoadScript(4);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x08000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(5, TRUE);
        GFL_BGSystemFillChar(5, 0, 1, 0);
        GFL_BGSystemFillScriptArea(5, 0, 0, 0, 32, 32, BGSYS_FILL_TILE_PALETTE);
        GFL_BGSystemLoadScript(5);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xc800),
            GX_BG_CHARBASE(0x00000),
            0x8000,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(6, TRUE);
        GFL_BGSystemLoadScript(6);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe800),
            GX_BG_CHARBASE(0x08000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };
        GFL_BGSystemCreateBG(7, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(7, TRUE);
        GFL_BGSystemLoadScript(7);
    }
}

// Dims the first count palettes of the sub screen's BG or OBJ palettes. buffer is both the PaletteFade buffer and the
// VRAM it loads from, whose IDs are the same for the sub screen
static void IrcMenu_DimPalettes(IrcMenuWork *work, u16 buffer, int count) {
    PaletteFade *fade = PaletteFade_Create(work->heapId);
    u16 *faded;

    PaletteFade_AllocBuffer(fade, buffer, 0x200, work->heapId);
    PaletteFade_LoadFromVRAM(fade, buffer, 0, count * 32);
    PaletteFade_BlendBuffer(fade, buffer, 0, count * 16, 6, 0);
    faded = PaletteFade_GetFadedBuffer(fade, buffer);
    DC_FlushRange(faded, count * 32);
    switch (buffer) {
    case PALFADE_BUFFER_SUB_OBJ:
        GXS_LoadOBJPltt(faded, 0, count * 32);
        break;
    case PALFADE_BUFFER_SUB_BG:
        GXS_LoadBGPltt(faded, 0, count * 32);
        break;
    }
    PaletteFade_FreeBuffer(fade, buffer);
    PaletteFade_Free(fade);
}

// Dims the sub screen behind a message, or restores it
static void IrcMenu_SetDimmed(IrcMenuWork *work, BOOL dim) {
    if (dim) {
        MI_CpuCopy8((void *)HW_DB_OBJ_PLTT, work->objPalettes, 0x200);
        MI_CpuCopy8((void *)HW_DB_BG_PLTT, work->bgPalettes, 0x200);
        IrcMenu_DimPalettes(work, PALFADE_BUFFER_SUB_OBJ, 14);
        IrcMenu_DimPalettes(work, PALFADE_BUFFER_SUB_BG, 9);
    } else {
        GXS_LoadOBJPltt(work->objPalettes, 0, 14 * 32);
        GXS_LoadBGPltt(work->bgPalettes, 0, 9 * 32);
    }
}

static void IrcMenu_CreateWaitIcon(IrcMenuWork *work) {
    if (work->waitIcon != NULL) {
        WaitIcon_Free(work->waitIcon);
        work->waitIcon = NULL;
    }
    work->waitIcon = WaitIcon_CreateTCBEx(work->tcbManager, work->messageWindow, 15, 16, work->heapId);
}

static void IrcMenu_ClearMessageWindow(IrcMenuWork *work) {
    if (work->waitIcon != NULL) {
        WaitIcon_Free(work->waitIcon);
        work->waitIcon = NULL;
    }
    BmpWindow_ClearFrame(work->messageWindow, 2);
    BmpWindow_ClearScreen(work->messageWindow);
    GFL_BGSystemQueueScriptLoad(5);
}

static void IrcMenu_FreeMessageWindow(IrcMenuWork *work) {
    IrcMenu_ClearMessageWindow(work);
    BmpWindow_Free(work->messageWindow);
    work->messageWindow = NULL;
}

// Creates the buttons' windows, with their messages centered on centerX and centerY where they are given
static void IrcMenu_CreateButtonWindows(int count, const u32 *messageIds, IrcMenuWork *work, IrcMenuWindowRect *rects,
                                        const s32 *centerX, const s32 *centerY) {
    int i;

    GFL_BGSystemClearScript(7);
    work->buttonCount = count;
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 8 * 0x20, 0x20, work->heapId);
    for (i = 0; i < IRC_MENU_BUTTON_WIN_MAX; i++) {
        if (work->buttonWins[i] != NULL) {
            BmpWindow_ClearScreen(work->buttonWins[i]);
            BmpWindow_ClearFrame(work->buttonWins[i], 2);
            BmpWindow_Free(work->buttonWins[i]);
        }
        work->buttonWins[i] = NULL;
    }
    for (i = 0; i < count; i++) {
        s32 x;
        s32 y;

        GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
        work->buttonWins[i] =
            BmpWindow_CreateDynamic(7, rects[i].x, rects[i].y, rects[i].width, rects[i].height, 8, FALSE);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->buttonWins[i]), 0);
        GFL_MessageDataLoadStringBuffer(work->messageData, messageIds[i], work->stringBuf);
        if (centerX != NULL) {
            x = centerX[i] - GFL_FontGetBlockWidth(work->stringBuf, work->font, 0) / 2;
        } else {
            x = 0;
        }
        if (centerY != NULL) {
            y = centerY[i] - GFL_FontGetBlockHeight(work->stringBuf, work->font) / 2;
        } else {
            y = 0;
        }
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->buttonWins[i]), x, y, work->stringBuf, work->font);
        BmpWindow_FlushChar(work->buttonWins[i]);
        BmpWindow_FlushMap(work->buttonWins[i]);
    }
    if (work->buttonManager != NULL) {
        GFL_BMN_Delete(work->buttonManager);
    }
    work->buttonManager = NULL;
    GFL_BGSystemQueueScriptLoad(7);
    GFL_BGSystemSetBGEnabled(7, TRUE);
}

static void IrcMenu_FreeButtonWindows(IrcMenuWork *work) {
    int i;

    if (work->buttonManager != NULL) {
        GFL_BMN_Delete(work->buttonManager);
    }
    work->buttonManager = NULL;
    for (i = 0; i < IRC_MENU_BUTTON_WIN_MAX; i++) {
        if (work->buttonWins[i] != NULL) {
            BmpWindow_ClearScreen(work->buttonWins[i]);
            GFL_BGSystemQueueScriptLoad(5);
            BmpWindow_ClearFrame(work->buttonWins[i], 2);
            BmpWindow_Free(work->buttonWins[i]);
        }
        work->buttonWins[i] = NULL;
    }
    work->buttonCount = 0;
}

static void IrcMenu_ButtonCallback(u32 button, u32 event, void *data) {
    IrcMenuWork *work = data;

    switch (event) {
    case BMN_EVENT_TOUCH:
        if (work->touchFunction != NULL) {
            if (work->touchFunction(button, work)) {
                return;
            }
        }
        break;
    }
}

// Adds add's amount to each color's components, up to 31
static void IrcMenu_BrightenPalettes(u16 (*palettes)[16], const u16 *add, int count) {
    int i, j;

    for (i = 0; i < count; i++) {
        u16 *palette = palettes[i];

        for (j = 0; j < 16; j++) {
            u16 r = palette[j] & 0x1f;
            u16 g = (palette[j] & 0x3e0) >> 5;
            u16 b = (palette[j] & 0x7c00) >> 10;

            r += add[j];
            g += add[j];
            b += add[j];
            if (r > 31) {
                r = 31;
            }
            if (g > 31) {
                g = 31;
            }
            if (b > 31) {
                b = 31;
            }
            palette[j] = r + (g << 5) + (b << 10);
        }
    }
}

// What the sub screen's palettes are brightened by in each color
static u16 sIrcMenuBrightenAmounts[16] = { 0, 5, 15, 15, 15, 15, 15, 5, 5, 0, 0, 0, 0, 15, 15, 15 };

static void IrcMenu_LoadGraphics(IrcMenuWork *work) {
    ArcTool *arc;
    void *file;
    NNSG2dPaletteData *palette;

    work->saved = 0;
    work->stringBuf = GFL_StringBufCreate(300, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_IR_BATTLE_MENU, work->heapId);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_IRCBATTLE, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, PALTYPE_MAIN_BG, 0, 0, work->heapId);
    work->mainBgChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 6, 0, 0, FALSE, work->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 13, 0, 0, CHAR_POSITION(work->mainBgChars), 0, FALSE, work->heapId);
    GFL_ArcToolFree(arc);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_GSYNC_MENU, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 2, PALTYPE_SUB_BG, 0, 0, work->heapId);
    file = GFL_G2DIOReadNCLRArc(arc, 2, &palette, work->heapId);
    MI_CpuCopy8(palette->pRawData, work->palettes[0], sizeof(work->palettes[0]));
    MI_CpuCopy8(palette->pRawData, work->palettes[1], sizeof(work->palettes[1]));
    IrcMenu_BrightenPalettes(work->palettes[1], sIrcMenuBrightenAmounts, 8);
    GFL_HeapFree(file);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_MAIN_BG, 0, 0, work->heapId);
    work->bgChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 4, 4, 0, FALSE, work->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 9, 4, 0, CHAR_POSITION(work->bgChars), 0, FALSE, work->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 11, 6, 0, CHAR_POSITION(work->bgChars), 0, FALSE, work->heapId);
    GFL_ArcToolFree(arc);

    work->frameChars = LoadCursorImageEndOfHeap(5, 12, 0, work->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 11 * 0x20, 0x20, work->heapId);
}

static void IrcMenu_LoadSubscreenLayout(IrcMenuWork *work, u32 fileId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_GSYNC_MENU, work->heapId);

    GFL_G2DIOLoadNSCRSync(arc, fileId, 6, 0, CHAR_POSITION(work->bgChars), 0, FALSE, work->heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemSetBGEnabled(6, TRUE);
}

static void IrcMenu_ShowMainMenu(IrcMenuWork *work) {
    u32 messageIds[] = { IrBattleMenu_Text_Battle, IrBattleMenu_Text_Trade, IrBattleMenu_Text_FeelingCheck,
                         IrBattleMenu_Text_FriendCode };

    IrcMenu_LoadSubscreenLayout(work, 11);
    IrcMenu_CreateMainButtons(work);
    IrcMenu_CreateButtonWindows(4, messageIds, work, sWindowRectsA, sCenterX, sCenterY);
    work->buttonManager = GFL_BMN_Create(sTouchRectsA, IrcMenu_ButtonCallback, work, work->heapId);
    work->touchFunction = IrcMenu_MainTouch;
    IrcMenu_SetStateAtLine(work, IrcMenu_MainUpdate, 833);
}

static void IrcMenu_FreeGraphics(IrcMenuWork *work) {
    GFL_TextRndResetColorIndexLUT();
    IrcMenu_FreeButtonWindows(work);
    GFL_BGSystemFreeFilledChar(5, 1, 0);
    GFL_BGSystemFreeCharMemory(5, CHAR_POSITION(work->frameChars), CHAR_SIZE(work->frameChars));
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    GFL_MessageDataFree(work->messageData);
    GFL_FontFree(work->font);
    GFL_StringBufFree(work->stringBuf);
    GFL_BGSystemSetBGEnabled(5, FALSE);
}

static void IrcMenu_WaitExit(IrcMenuWork *work) {
    if (GFL_WipeIsFinished()) {
        if (work->mode != IRCBATTLEMATCH_RESULT_QUIT) {
            if (!GameCommSystem_BootCheck(GSYS_GetGameCommSystem(EventIRC_GetGameSystem(work->param)))) {
                IrcMenu_SetStateAtLine(work, NULL, 866);
            }
        } else {
            IrcMenu_SetStateAtLine(work, NULL, 870);
        }
    }
}

static void IrcMenu_StartExit(IrcMenuWork *work) {
    work->ending = TRUE;
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, work->heapId);
    if (work->mode != IRCBATTLEMATCH_RESULT_QUIT) {
        if (GameCommSystem_BootCheck(GSYS_GetGameCommSystem(EventIRC_GetGameSystem(work->param)))) {
            GameCommSystem_ExitRequest(GSYS_GetGameCommSystem(EventIRC_GetGameSystem(work->param)));
        }
    }
    if (work->mode >= IRCBATTLEMATCH_MODE_SINGLE && work->mode <= IRCBATTLEMATCH_MODE_FEELING_CHECK) {
        JoinAvenue_RecordActivity(30);
    }
    IrcMenu_SetStateAtLine(work, IrcMenu_WaitExit, 901);
}

// Called by the touched button's actor once its animation ends
static void IrcMenu_OnMainButtonAnimEnd(u32 param, fx32 frame) {
    IrcMenuWork *work = (IrcMenuWork *)param;

    if (work->mode == IRCBATTLEMATCH_RESULT_QUIT) {
        IrcMenu_SetStateAtLine(work, IrcMenu_StartExit, 917);
        return;
    }
    if (Config_GetSaveBeforeIR((const Config *)getTrainerDataBlkAddress(EventIRC_GetSaveControl(work->param))) == 1) {
        IrcMenu_SetStateAtLine(work, IrcMenu_AskSave, 920);
        return;
    }
    if ((u32)(work->mode - IRCBATTLEMATCH_MODE_TRADE) <=
        IRCBATTLEMATCH_MODE_FEELING_CHECK - IRCBATTLEMATCH_MODE_TRADE) {
        IrcMenu_SetStateAtLine(work, IrcMenu_StartExit, 925);
        return;
    }
    IrcMenu_SetStateAtLine(work, IrcMenu_ShowPlayerCountMenu, 928);
}

static void IrcMenu_WaitMainButtonAnim(IrcMenuWork *work) {
}

static void IrcMenu_PressMainButton(IrcMenuWork *work) {
    CellActorCallback callback;
    int index = work->selected;

    callback.type = CELL_ACTOR_CALLBACK_LAST_FRAME;
    callback.param = (u32)work;
    callback.func = IrcMenu_OnMainButtonAnimEnd;
    if (index == IRC_MENU_MAIN_BATTLE_2) {
        index = IRC_MENU_MAIN_BATTLE;
    } else if (index == IRC_MENU_MAIN_TRADE_2) {
        index = IRC_MENU_MAIN_TRADE;
    } else if (index == IRC_MENU_MAIN_FRIEND_CODE_2) {
        index = IRC_MENU_MAIN_FRIEND_CODE;
    }
    CellActor_SetAutoAnim(work->actors[index], TRUE);
    CellActor_SetAnimCallback(work->actors[index], &callback);
    CellActor_RestartAnim(work->actors[index]);
    IrcMenu_SetStateAtLine(work, IrcMenu_WaitMainButtonAnim, 968);
}

static void IrcMenu_WaitMessageTouch(IrcMenuWork *work) {
    if (IrcMenu_UpdateMessage(work) && GFL_HIDIsTouchPressed()) {
        IrcMenu_FreeMessageWindow(work);
        IrcMenu_SetStateAtLine(work, IrcMenu_MainUpdate, 980);
    }
}

static BOOL IrcMenu_MainTouch(u32 button, IrcMenuWork *work) {
    BOOL result = FALSE;

    work->selected = button;
    switch (button) {
    case IRC_MENU_MAIN_BATTLE:
    case IRC_MENU_MAIN_BATTLE_2:
        GFL_SoundSEPlay(SEQ_SE_SYS_69);
        IrcMenu_SetStateAtLine(work, IrcMenu_PressMainButton, 999);
        work->mode = IRCBATTLEMATCH_MODE_SINGLE;
        result = TRUE;
        break;
    case IRC_MENU_MAIN_TRADE:
    case IRC_MENU_MAIN_TRADE_2:
        if (howManyPartyPokesAreNotEggs(GameData_GetParty(work->gameData)) < 2) {
            GFL_MessageDataLoadStringBuffer(work->messageData, IrBattleMenu_Text_NeedLeastTwoPokemon, work->stringBuf);
            IrcMenu_PrintMessage(work, FALSE);
            IrcMenu_SetStateAtLine(work, IrcMenu_WaitMessageTouch, 1011);
        } else {
            GFL_SoundSEPlay(SEQ_SE_SYS_69);
            work->mode = IRCBATTLEMATCH_MODE_TRADE;
            IrcMenu_SetStateAtLine(work, IrcMenu_PressMainButton, 1017);
            result = TRUE;
        }
        break;
    case IRC_MENU_MAIN_FEELING_CHECK:
        GFL_SoundSEPlay(SEQ_SE_SYS_69);
        work->mode = IRCBATTLEMATCH_MODE_FEELING_CHECK;
        IrcMenu_SetStateAtLine(work, IrcMenu_PressMainButton, 1023);
        result = TRUE;
        break;
    case IRC_MENU_MAIN_FRIEND_CODE:
    case IRC_MENU_MAIN_FRIEND_CODE_2:
        GFL_SoundSEPlay(SEQ_SE_SYS_69);
        work->mode = IRCBATTLEMATCH_MODE_FRIEND;
        IrcMenu_SetStateAtLine(work, IrcMenu_PressMainButton, 1030);
        result = TRUE;
        break;
    case IRC_MENU_MAIN_BACK:
        GFL_SoundSEPlay(SEQ_SE_SYS_70);
        work->mode = IRCBATTLEMATCH_RESULT_QUIT;
        IrcMenu_SetStateAtLine(work, IrcMenu_PressMainButton, 1037);
        break;
    }
    return result;
}

static void IrcMenu_MainUpdate(IrcMenuWork *work) {
    if (GFL_WipeIsFinished()) {
        GFL_BMN_Main(work->buttonManager);
    }
}

static void IrcMenu_ShowPlayerCountMenu(IrcMenuWork *work) {
    u32 messageIds[] = { IrBattleMenu_Text_BattlesTwo, IrBattleMenu_Text_BattlesFour };

    IrcMenu_CreatePlayerCountButtons(work);
    IrcMenu_LoadSubscreenLayout(work, 12);
    IrcMenu_CreateButtonWindows(2, messageIds, work, sWindowRects2, NULL, NULL);
    work->buttonManager = GFL_BMN_Create(sTouchRects2, IrcMenu_ButtonCallback, work, work->heapId);
    work->touchFunction = IrcMenu_PlayerCountTouch;
    IrcMenu_SetStateAtLine(work, IrcMenu_SubmenuUpdate, 1083);
}

static void IrcMenu_OnPlayerCountButtonAnimEnd(u32 param, fx32 frame) {
    IrcMenuWork *work = (IrcMenuWork *)param;

    if (work->mode == IRCBATTLEMATCH_MODE_MULTI) {
        if (BattleBoxSave_HasPkm(getBattleBox(work->param->save))) {
            IrcMenu_SetStateAtLine(work, IrcMenu_ShowBattleBoxMenu, 1100);
        } else {
            IrcMenu_SetStateAtLine(work, IrcMenu_StartExit, 1103);
        }
    } else {
        IrcMenu_SetStateAtLine(work, IrcMenu_ShowBattleTypeMenu, 1110);
    }
}

static void IrcMenu_WaitPlayerCountButtonAnim(IrcMenuWork *work) {
}

static void IrcMenu_PressPlayerCountButton(IrcMenuWork *work) {
    CellActorCallback callback;
    int index = IRC_MENU_COUNT_TWO;

    if (work->mode == IRCBATTLEMATCH_MODE_MULTI) {
        index = IRC_MENU_COUNT_FOUR;
    }
    callback.type = CELL_ACTOR_CALLBACK_LAST_FRAME;
    callback.param = (u32)work;
    callback.func = IrcMenu_OnPlayerCountButtonAnimEnd;
    CellActor_SetAutoAnim(work->actors[index], TRUE);
    CellActor_SetAnimCallback(work->actors[index], &callback);
    CellActor_RestartAnim(work->actors[index]);
    IrcMenu_SetStateAtLine(work, IrcMenu_WaitPlayerCountButtonAnim, 1146);
}

static void IrcMenu_OnPlayerCountBackAnimEnd(u32 param, fx32 frame) {
    IrcMenuWork *work = (IrcMenuWork *)param;

    IrcMenu_SetStateAtLine(work, IrcMenu_ShowMainMenu, 1155);
}

static void IrcMenu_WaitPlayerCountBackAnim(IrcMenuWork *work) {
}

static void IrcMenu_PressPlayerCountBack(IrcMenuWork *work) {
    CellActorCallback callback;

    callback.type = CELL_ACTOR_CALLBACK_LAST_FRAME;
    callback.param = (u32)work;
    callback.func = IrcMenu_OnPlayerCountBackAnimEnd;
    CellActor_SetAutoAnim(work->actors[work->selected], TRUE);
    CellActor_SetAnimCallback(work->actors[work->selected], &callback);
    CellActor_RestartAnim(work->actors[work->selected]);
    IrcMenu_SetStateAtLine(work, IrcMenu_WaitPlayerCountBackAnim, 1179);
}

static BOOL IrcMenu_PlayerCountTouch(u32 button, IrcMenuWork *work) {
    IrcMenuTouchResult result = IRC_MENU_TOUCH_HANDLED;

    work->selected = button;
    switch (button) {
    case IRC_MENU_COUNT_TWO:
        GFL_SoundSEPlay(SEQ_SE_SYS_69);
        IrcMenu_SetStateAtLine(work, IrcMenu_PressPlayerCountButton, 1196);
        break;
    case IRC_MENU_COUNT_FOUR:
        GFL_SoundSEPlay(SEQ_SE_SYS_69);
        work->mode = IRCBATTLEMATCH_MODE_MULTI;
        IrcMenu_SetStateAtLine(work, IrcMenu_PressPlayerCountButton, 1202);
        break;
    case IRC_MENU_COUNT_BACK:
        GFL_SoundSEPlay(SEQ_SE_SYS_70);
        work->mode = IRCBATTLEMATCH_RESULT_QUIT;
        IrcMenu_SetStateAtLine(work, IrcMenu_PressPlayerCountBack, 1208);
        break;
    }
    return result;
}

static void IrcMenu_ShowBattleTypeMenu(IrcMenuWork *work) {
    u32 messageIds[] = { IrBattleMenu_Text_SingleBattle, IrBattleMenu_Text_DoubleBattle, IrBattleMenu_Text_TripleBattle,
                         IrBattleMenu_Text_RotationBattle };

    IrcMenu_CreateBattleTypeButtons(work);
    IrcMenu_LoadSubscreenLayout(work, 13);
    IrcMenu_CreateButtonWindows(4, messageIds, work, sWindowRects3, NULL, NULL);
    work->buttonManager = GFL_BMN_Create(sTouchRects3, IrcMenu_ButtonCallback, work, work->heapId);
    work->touchFunction = IrcMenu_BattleTypeTouch;
    IrcMenu_SetStateAtLine(work, IrcMenu_SubmenuUpdate, 1237);
}

static void IrcMenu_OnBattleBoxButtonAnimEnd(u32 param, fx32 frame) {
    IrcMenuWork *work = (IrcMenuWork *)param;

    if (work->choice == 2) {
        if (work->mode == IRCBATTLEMATCH_MODE_MULTI) {
            work->mode = IRCBATTLEMATCH_MODE_SINGLE;
            IrcMenu_SetStateAtLine(work, IrcMenu_ShowPlayerCountMenu, 1254);
        } else {
            IrcMenu_SetStateAtLine(work, IrcMenu_ShowBattleTypeMenu, 1258);
        }
    } else {
        IrcMenu_SetStateAtLine(work, IrcMenu_StartExit, 1262);
    }
}

static void IrcMenu_WaitBattleBoxButtonAnim(IrcMenuWork *work) {
}

static void IrcMenu_PressBattleBoxButton(IrcMenuWork *work) {
    u8 indices[3] = { 1, 0, 2 };
    CellActorCallback callback;
    int index = indices[work->choice];

    callback.type = CELL_ACTOR_CALLBACK_LAST_FRAME;
    callback.param = (u32)work;
    callback.func = IrcMenu_OnBattleBoxButtonAnimEnd;
    CellActor_SetAutoAnim(work->actors[index], TRUE);
    CellActor_SetAnimCallback(work->actors[index], &callback);
    CellActor_RestartAnim(work->actors[index]);
    IrcMenu_SetStateAtLine(work, IrcMenu_WaitBattleBoxButtonAnim, 1293);
}

static void IrcMenu_BattleBoxUpdate(IrcMenuWork *work) {
    GFL_BMN_Main(work->buttonManager);
}

static BOOL IrcMenu_BattleBoxTouch(u32 button, IrcMenuWork *work) {
    BOOL result = FALSE;

    work->selected = button;
    switch (button) {
    case IRC_MENU_BOX_PARTY:
        GFL_SoundSEPlay(SEQ_SE_SYS_69);
        work->choice = 0;
        IrcMenu_SetStateAtLine(work, IrcMenu_PressBattleBoxButton, 1325);
        result = TRUE;
        break;
    case IRC_MENU_BOX_BATTLE_BOX:
        GFL_SoundSEPlay(SEQ_SE_SYS_69);
        work->choice = 1;
        result = TRUE;
        IrcMenu_SetStateAtLine(work, IrcMenu_PressBattleBoxButton, 1331);
        break;
    case IRC_MENU_BOX_BACK:
        GFL_SoundSEPlay(SEQ_SE_SYS_70);
        work->choice = 2;
        IrcMenu_SetStateAtLine(work, IrcMenu_PressBattleBoxButton, 1337);
        break;
    }
    return result;
}

static void IrcMenu_ShowBattleBoxMenu(IrcMenuWork *work) {
    u32 messageIds[] = { IrBattleMenu_Text_BattleUsingBattleBox, IrBattleMenu_Text_BattleUsingParty };

    IrcMenu_CreateBattleBoxButtons(work);
    IrcMenu_LoadSubscreenLayout(work, 13);
    IrcMenu_CreateButtonWindows(2, messageIds, work, sWindowRects2, NULL, NULL);
    work->buttonManager = GFL_BMN_Create(sBattleBoxTouchRects, IrcMenu_ButtonCallback, work, work->heapId);
    work->touchFunction = IrcMenu_BattleBoxTouch;
    IrcMenu_SetStateAtLine(work, IrcMenu_BattleBoxUpdate, 1366);
}

static void IrcMenu_OnBattleTypeButtonAnimEnd(u32 param, fx32 frame) {
    IrcMenuWork *work = (IrcMenuWork *)param;

    if (work->mode == IRCBATTLEMATCH_RESULT_QUIT) {
        IrcMenu_SetStateAtLine(work, IrcMenu_ShowPlayerCountMenu, 1377);
    } else if (BattleBoxSave_HasPkm(getBattleBox(work->param->save))) {
        IrcMenu_SetStateAtLine(work, IrcMenu_ShowBattleBoxMenu, 1382);
    } else {
        IrcMenu_SetStateAtLine(work, IrcMenu_StartExit, 1385);
    }
}

static void IrcMenu_WaitBattleTypeButtonAnim(IrcMenuWork *work) {
}

static void IrcMenu_PressBattleTypeButton(IrcMenuWork *work) {
    CellActorCallback callback;
    int index;

    switch (work->mode) {
    case IRCBATTLEMATCH_MODE_SINGLE:
        index = 0;
        break;
    case IRCBATTLEMATCH_MODE_DOUBLE:
        index = 1;
        break;
    case IRCBATTLEMATCH_MODE_TRIPLE:
        index = 2;
        break;
    case IRCBATTLEMATCH_MODE_ROTATION:
        index = 3;
        break;
    default:
        index = 4;
        break;
    }
    callback.type = CELL_ACTOR_CALLBACK_LAST_FRAME;
    callback.param = (u32)work;
    callback.func = IrcMenu_OnBattleTypeButtonAnimEnd;
    CellActor_SetAutoAnim(work->actors[index], TRUE);
    CellActor_SetAnimCallback(work->actors[index], &callback);
    CellActor_RestartAnim(work->actors[index]);
    IrcMenu_SetStateAtLine(work, IrcMenu_WaitBattleTypeButtonAnim, 1432);
}

static BOOL IrcMenu_BattleTypeTouch(u32 button, IrcMenuWork *work) {
    BOOL result = FALSE;

    work->selected = button;
    switch (button) {
    case IRC_MENU_TYPE_SINGLE:
        GFL_SoundSEPlay(SEQ_SE_SYS_69);
        result = TRUE;
        work->mode = IRCBATTLEMATCH_MODE_SINGLE;
        IrcMenu_SetStateAtLine(work, IrcMenu_PressBattleTypeButton, 1466);
        break;
    case IRC_MENU_TYPE_DOUBLE:
        GFL_SoundSEPlay(SEQ_SE_SYS_69);
        work->mode = IRCBATTLEMATCH_MODE_DOUBLE;
        IrcMenu_SetStateAtLine(work, IrcMenu_PressBattleTypeButton, 1472);
        result = TRUE;
        break;
    case IRC_MENU_TYPE_TRIPLE:
        GFL_SoundSEPlay(SEQ_SE_SYS_69);
        work->mode = IRCBATTLEMATCH_MODE_TRIPLE;
        IrcMenu_SetStateAtLine(work, IrcMenu_PressBattleTypeButton, 1478);
        result = TRUE;
        break;
    case IRC_MENU_TYPE_ROTATION:
        GFL_SoundSEPlay(SEQ_SE_SYS_69);
        work->mode = IRCBATTLEMATCH_MODE_ROTATION;
        IrcMenu_SetStateAtLine(work, IrcMenu_PressBattleTypeButton, 1484);
        result = TRUE;
        break;
    case IRC_MENU_TYPE_BACK:
        GFL_SoundSEPlay(SEQ_SE_SYS_70);
        work->mode = IRCBATTLEMATCH_RESULT_QUIT;
        IrcMenu_SetStateAtLine(work, IrcMenu_PressBattleTypeButton, 1490);
        break;
    }
    return result;
}

static void IrcMenu_SubmenuUpdate(IrcMenuWork *work) {
    GFL_BMN_Main(work->buttonManager);
}

static void IrcMenu_LoadButtonResources(IrcMenuWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_GSYNC_MENU, work->heapId);

    work->cellResource[3] = CellActorSystem_LoadChars(arc, 5, FALSE, 1, work->heapId);
    work->cellResource[1] = CellActorSystem_LoadPlttRange(arc, 3, 1, 0, 0, 10, work->heapId);
    work->cellResource[5] = CellActorSystem_LoadCellAnims(arc, 7, 16, work->heapId);
    GFL_ArcToolFree(arc);
}

static void IrcMenu_DeleteButtonActors(IrcMenuWork *work) {
    int i;

    for (i = 0; i < 5; i++) {
        if (work->actors[i] != NULL) {
            CellActor_Delete(work->actors[i]);
            work->actors[i] = NULL;
        }
    }
}

static void IrcMenu_CreateMainButtons(IrcMenuWork *work) {
    u8 x[] = { 128, 128, 128, 128, 224 };
    u8 y[] = { 96, 96, 96, 96, 177 };
    u8 sequences[] = { 2, 1, 3, 4, 0 };
    CellActorSetup setup;
    int i;

    IrcMenu_DeleteButtonActors(work);
    for (i = 0; i < 5; i++) {
        setup.x = x[i];
        setup.y = y[i];
        setup.sequence = sequences[i];
        setup.priority = 0;
        setup.bgPriority = 1;
        work->actors[i] = CellActor_Create(work->cellUnit, work->cellResource[3], work->cellResource[1],
                                           work->cellResource[5], &setup, 1, work->heapId);
        CellActor_SetAutoAnim(work->actors[i], FALSE);
        CellActor_SetVisible(work->actors[i], TRUE);
        CellActor_SetObjMode(work->actors[i], 1);
    }
}

static void IrcMenu_CreatePlayerCountButtons(IrcMenuWork *work) {
    u8 x[] = { 128, 128, 224 };
    u8 y[] = { 72, 120, 177 };
    u8 sequences[] = { 9, 10, 0 };
    CellActorSetup setup;
    int i;

    IrcMenu_DeleteButtonActors(work);
    for (i = 0; i < 3; i++) {
        setup.x = x[i];
        setup.y = y[i];
        setup.sequence = sequences[i];
        setup.priority = 0;
        setup.bgPriority = 1;
        work->actors[i] = CellActor_Create(work->cellUnit, work->cellResource[3], work->cellResource[1],
                                           work->cellResource[5], &setup, 1, work->heapId);
        CellActor_SetAutoAnim(work->actors[i], FALSE);
        CellActor_SetVisible(work->actors[i], TRUE);
        CellActor_SetObjMode(work->actors[i], 1);
    }
}

static void IrcMenu_CreateBattleTypeButtons(IrcMenuWork *work) {
    u8 x[] = { 128, 128, 128, 128, 224 };
    u8 y[] = { 24, 64, 104, 144, 177 };
    u8 sequences[] = { 5, 6, 7, 8, 0 };
    CellActorSetup setup;
    int i;

    IrcMenu_DeleteButtonActors(work);
    for (i = 0; i < 5; i++) {
        setup.x = x[i];
        setup.y = y[i];
        setup.sequence = sequences[i];
        setup.priority = 0;
        setup.bgPriority = 1;
        work->actors[i] = CellActor_Create(work->cellUnit, work->cellResource[3], work->cellResource[1],
                                           work->cellResource[5], &setup, 1, work->heapId);
        CellActor_SetAutoAnim(work->actors[i], FALSE);
        CellActor_SetVisible(work->actors[i], TRUE);
        CellActor_SetObjMode(work->actors[i], 1);
    }
}

static void IrcMenu_CreateBattleBoxButtons(IrcMenuWork *work) {
    u8 x[] = { 128, 128, 224 };
    u8 y[] = { 72, 120, 177 };
    u8 sequences[] = { 17, 17, 0 };
    CellActorSetup setup;
    int i;

    IrcMenu_DeleteButtonActors(work);
    for (i = 0; i < 3; i++) {
        setup.x = x[i];
        setup.y = y[i];
        setup.sequence = sequences[i];
        setup.priority = 0;
        setup.bgPriority = 1;
        work->actors[i] = CellActor_Create(work->cellUnit, work->cellResource[3], work->cellResource[1],
                                           work->cellResource[5], &setup, 1, work->heapId);
        CellActor_SetAutoAnim(work->actors[i], FALSE);
        CellActor_SetVisible(work->actors[i], TRUE);
        CellActor_SetObjMode(work->actors[i], 1);
    }
}

static void IrcMenu_CreateDecoration(IrcMenuWork *work, u32 a, u32 b, u32 c, u32 d) {
}

static void IrcMenu_FreeActorsAndResources(IrcMenuWork *work) {
    int i;

    for (i = 0; i < 5; i++) {
        if (work->actors[i] != NULL) {
            CellActor_Delete(work->actors[i]);
            work->actors[i] = NULL;
        }
    }
    for (i = 0; i < 2; i++) {
        if (work->actors2[i] != NULL) {
            CellActor_Delete(work->actors2[i]);
            work->actors2[i] = NULL;
        }
    }
    for (i = 0; i < 2; i++) {
        if (work->cellResource[i] != 0) {
            CellActorSystem_FreePltt(work->cellResource[i]);
        }
    }
    for (; i < 4; i++) {
        if (work->cellResource[i] != 0) {
            CellActorSystem_FreeChars(work->cellResource[i]);
        }
    }
    for (; i < 6; i++) {
        if (work->cellResource[i] != 0) {
            CellActorSystem_FreeCellAnims(work->cellResource[i]);
        }
    }
}

static void IrcMenu_CreateYesNoMenu(IrcMenuWork *work) {
    AppTaskMenuInit init;

    init.heapId = work->heapId;
    init.itemCount = 2;
    init.items = work->yesNoItems;
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    init.y = 14;
    init.width = 13;
    init.height = 3;
    work->yesNoItems[0].str = GFL_StringBufCreate(100, work->heapId);
    GFL_MessageDataLoadStringBuffer(work->messageData, IrBattleMenu_Text_Yes, work->yesNoItems[0].str);
    work->yesNoItems[0].color = PRINT_COLOR(14, 15, 3);
    work->yesNoItems[1].str = GFL_StringBufCreate(100, work->heapId);
    GFL_MessageDataLoadStringBuffer(work->messageData, IrBattleMenu_Text_No, work->yesNoItems[1].str);
    work->yesNoItems[1].color = PRINT_COLOR(14, 15, 3);
    work->yesNoItems[0].type = 0;
    work->yesNoItems[1].type = 0;
    work->yesNoMenu = AppTaskMenu_Create(&init, work->menuResource);
    AppTaskMenu_SetLocked(work->yesNoMenu, TRUE);
    GFL_StringBufFree(work->yesNoItems[0].str);
    GFL_StringBufFree(work->yesNoItems[1].str);
}

static BOOL IrcMenu_UpdateMessage(IrcMenuWork *work) {
    if (work->printStream != NULL) {
        if (work->messageWindow != NULL) {
            KeyCursor_Update(work->keyCursor, work->printStream, work->messageWindow);
        }
        switch (PrintStream_GetState(work->printStream)) {
        case PRINT_STREAM_DONE:
            PrintStream_Delete(work->printStream);
            work->printStream = NULL;
            break;
        case PRINT_STREAM_PAUSED:
            if (GFL_HIDIsTouchPressed()) {
                GFL_SoundSEPlay(SEQ_SE_MESSAGE);
                PrintStream_Continue(work->printStream);
            }
            break;
        case PRINT_STREAM_RUNNING:
            if (GFL_HIDIsTouchHeld()) {
                PrintStream_SkipWait(work->printStream, 0);
            }
            break;
        }
        return FALSE;
    }
    return TRUE;
}

// Prints stringBuf in the message window, a character at a time or at once
static void IrcMenu_PrintMessage(IrcMenuWork *work, BOOL instant) {
    BmpWindow *win;

    if (work->messageWindow == NULL) {
        work->messageWindow = BmpWindow_CreateDynamic(5, 1, 3, 30, 4, 11, TRUE);
    }
    win = work->messageWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(win), 15);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    if (!instant) {
        work->printStream = PrintStream_Create(win, 0, 0, work->stringBuf, work->font, TextSpeed_GetCurrentWait(),
                                               work->tcbManager, 2, work->heapId, 15);
    } else {
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win), 0, 0, work->stringBuf, work->font);
        work->printStream = NULL;
    }
    BmpWindow_DrawFrame(win, TRUE, work->frameChars, 12);
    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemQueueScriptLoad(5);
}

static void IrcMenu_AskSave(IrcMenuWork *work) {
    IrcMenu_SetDimmed(work, TRUE);
    GFL_BGSystemFillScriptAsync(5, 0);
    GFL_MessageDataLoadStringBuffer(work->messageData, IrBattleMenu_Text_WouldLikeSaveGame, work->stringBuf);
    IrcMenu_PrintMessage(work, FALSE);
    IrcMenu_SetStateAtLine(work, IrcMenu_WaitSaveQuestion, 0x76a);
}

static void IrcMenu_WaitSave(IrcMenuWork *work) {
    if (GameData_UpdateSave(work->gameData) == 2) {
        IrcMenu_SetDimmed(work, FALSE);
        BmpWindow_ClearFrame(work->messageWindow, 2);
        BmpWindow_ClearScreen(work->messageWindow);
        GFL_BGSystemQueueScriptLoad(5);
        if (work->mode == IRCBATTLEMATCH_MODE_SINGLE) {
            IrcMenu_SetStateAtLine(work, IrcMenu_ShowPlayerCountMenu, 0x77f);
        } else {
            IrcMenu_SetStateAtLine(work, IrcMenu_StartExit, 0x782);
        }
        work->saved = 1;
    }
}

static void IrcMenu_StartSave(IrcMenuWork *work) {
    if (IrcMenu_UpdateMessage(work)) {
        GameData_StartSave(work->gameData);
        IrcMenu_SetStateAtLine(work, IrcMenu_WaitSave, 0x797);
    }
}

static void IrcMenu_WaitSaveErrorDismiss(IrcMenuWork *work) {
    if (IrcMenu_UpdateMessage(work) && GFL_HIDIsTouchPressed()) {
        IrcMenu_SetDimmed(work, FALSE);
        GFL_BGSystemClearScript(3);
        IrcMenu_FreeMessageWindow(work);
        work->mode = IRCBATTLEMATCH_RESULT_QUIT;
        IrcMenu_SetStateAtLine(work, IrcMenu_MainUpdate, 0x7ab);
    }
}

static void IrcMenu_HandleSaveAnswer(IrcMenuWork *work) {
    if (AppTaskMenu_IsFlashFinished(work->yesNoMenu)) {
        if (AppTaskMenu_GetCursorPosition(work->yesNoMenu) == 0) {
            if (SaveControl_IsNewGameOverSave(GameData_GetSaveControl(work->gameData))) {
                GFL_MessageDataLoadStringBuffer(work->messageData, IrBattleMenu_Text_ThereAlreadySavedGame,
                                                work->stringBuf);
                IrcMenu_PrintMessage(work, FALSE);
                IrcMenu_SetStateAtLine(work, IrcMenu_WaitSaveErrorDismiss, 0x7c2);
            } else {
                GFL_MessageDataLoadStringBuffer(work->messageData, IrBattleMenu_Text_SavingDontTurnOff,
                                                work->stringBuf);
                IrcMenu_PrintMessage(work, TRUE);
                IrcMenu_CreateWaitIcon(work);
                IrcMenu_SetStateAtLine(work, IrcMenu_StartSave, 0x7c8);
            }
        } else {
            IrcMenu_SetDimmed(work, FALSE);
            GFL_BGSystemClearScript(3);
            IrcMenu_FreeMessageWindow(work);
            work->mode = IRCBATTLEMATCH_RESULT_QUIT;
            IrcMenu_SetStateAtLine(work, IrcMenu_MainUpdate, 0x7d0);
        }
        AppTaskMenu_Free(work->yesNoMenu);
        work->yesNoMenu = NULL;
    }
}

static void IrcMenu_WaitSaveQuestion(IrcMenuWork *work) {
    if (IrcMenu_UpdateMessage(work)) {
        IrcMenu_CreateYesNoMenu(work);
        IrcMenu_SetStateAtLine(work, IrcMenu_HandleSaveAnswer, 0x7e5);
    }
}

static void IrcMenu_VBlank(TCB *task, void *data) {
    CellActorSystem_VBlank();
}

static BGSystemVRAMConfig sIrcMenuVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static BOOL IrcMenu_Init(GameProc *proc, u32 *state, void *param, void *data) {
    IrcMenuWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_IRC_BATTLE_MENU, 0x18000);
    work = GFL_ProcInitSubsystem(proc, sizeof(IrcMenuWork), HEAPID_IRC_BATTLE_MENU);
    MI_CpuFill8(work, 0, sizeof(IrcMenuWork));
    work->heapId = HEAPID_IRC_BATTLE_MENU;
    GFL_BGSystemCreate(work->heapId);
    BmpWindow_InitAllocator(work->heapId);
    GFL_TextRndInitColorIndexLUT();
    GFL_BGSystemSetVRAMBanks(&sIrcMenuVRAMConfig);
    {
        BGSystemLCDConfig lcd = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };
        GFL_BGSystemSetLCDConfig(&lcd);
    }
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    CellActorSystem_Create(&gCellActorSystemSetupSplitScreens, &sIrcMenuVRAMConfig, work->heapId);
    work->cellUnit = CellActorUnit_Create(40, 0, work->heapId);
    work->vblankTask = GFL_VBlankTCBAdd(IrcMenu_VBlank, work, 0);
    IrcMenu_CreateBGs(work);
    IrcMenu_LoadGraphics(work);
    work->objPalettes = GFL_HeapAllocate(work->heapId, 0x200, FALSE, "ircbattlemenu.c", 0x832);
    work->bgPalettes = GFL_HeapAllocate(work->heapId, 0x200, FALSE, "ircbattlemenu.c", 0x833);
    work->tcbManager = GFL_TCBExManagerCreate(work->heapId, work->heapId, 2, 0);
    work->keyCursor = KeyCursor_Create(15, FALSE, TRUE, work->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    work->menuResource = AppTaskMenuResource_Create(5, 9, work->font, work->printQueue, work->heapId);
    IrcMenu_LoadButtonResources(work);
    IrcMenu_CreateDecoration(work, 0x39, 0x9a, 0, 10);
    IrcMenu_CreateDecoration(work, 0xc8, 0x26, 1, 11);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, work->heapId);
    IrcMenu_SetStateAtLine(work, IrcMenu_ShowMainMenu, 0x844);
    work->param = param;
    work->gameData = GSYS_GetGameData(EventIRC_GetGameSystem(work->param));
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2, GX_BLEND_PLANEMASK_BG0, 15, 4);
    GFL_NetSetIconScreen(FALSE, work->heapId);
    GFL_BGSystemSetEnabledBGsA(0x13);
    GFL_BGSystemSetEnabledBGsB(0x17);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_OBJ, GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1, 9, 14);
    return TRUE;
}

static BOOL IrcMenu_Main(GameProc *proc, u32 *state, void *param, void *data) {
    IrcMenuWork *work = data;
    IrcMenuStateFunction func = work->state;
    BOOL done = TRUE;

    WirelessScanDwc_GetStatus(GameData_GetWifiList(work->gameData));
    if (func != NULL) {
        func(work);
        done = FALSE;
    }
    if (work->yesNoMenu != NULL) {
        AppTaskMenu_Update(work->yesNoMenu);
    }
    if (work->menuWindow != NULL) {
        AppTaskMenuWindow_Update(work->menuWindow);
    }
    GFL_BGSystemMoveBG(4, BG_MOVE_SET_Y, work->bgScroll);
    work->bgScroll--;
    GFL_TCBExManagerUpdate(work->tcbManager);
    PrintQueue_Main(work->printQueue);
    CellActorSystem_Draw();
    if (!work->ending) {
        GSYS_TryBootGameComm(EventIRC_GetGameSystem(work->param));
    }
    if (GFL_WipeIsFinished() && GSYS_IsLowBatteryCGearOff(EventIRC_GetGameSystem(work->param))) {
        work->mode = IRCBATTLEMATCH_RESULT_QUIT;
        done = TRUE;
        Wipe_SetScreenCovered(0, WIPE_COLOR_BLACK);
        Wipe_SetScreenCovered(1, WIPE_COLOR_BLACK);
    }
    return done;
}

static BOOL IrcMenu_End(GameProc *proc, u32 *state, void *param, void *data) {
    EventIRCWork *event = param;
    IrcMenuWork *work = data;

    if (!GFL_WipeIsFinished()) {
        return FALSE;
    }
    IrcMenu_FreeGraphics(work);
    EventIRC_SetMode(event, work->mode);
    event->useBattleBox = work->choice;
    if (work->waitIcon != NULL) {
        WaitIcon_Free(work->waitIcon);
        work->waitIcon = NULL;
    }
    GFL_HeapFree(work->objPalettes);
    GFL_HeapFree(work->bgPalettes);
    IrcMenu_FreeActorsAndResources(work);
    if (work->printStream != NULL) {
        PrintStream_Delete(work->printStream);
    }
    KeyCursor_Free(work->keyCursor);
    GFL_TCBExManagerFree(work->tcbManager);
    GFL_BGSystemReleaseBG(7);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    if (work->messageWindow != NULL) {
        BmpWindow_Free(work->messageWindow);
    }
    if (work->yesNoMenu != NULL) {
        AppTaskMenu_Free(work->yesNoMenu);
        work->yesNoMenu = NULL;
    }
    if (work->menuWindow != NULL) {
        AppTaskMenuWindow_Free(work->menuWindow);
    }
    AppTaskMenuResource_Free(work->menuResource);
    GFL_TCBRemove(work->vblankTask);
    CellActorUnit_Delete(work->cellUnit);
    CellActorSystem_Delete();
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_IRC_BATTLE_MENU);
    return TRUE;
}

const GameProcFunctions IRC_MENU_PROC = {
    IrcMenu_Init,
    IrcMenu_Main,
    IrcMenu_End,
};
