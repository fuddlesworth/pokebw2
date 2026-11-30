#include "types.h"
#include "app/bag/bag_item_menu.h"
#include "app/bag/bag_item_menu_display.h"
#include "constants/arc.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "nitro/gx.h"
#include "nitro/os.h"
#include "nnsys/g2d.h"
#include "pml/pml_item.h"
#include "pml/pml_move_tool.h"
#include "system/game/game_data.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_blink_palette_anim.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_scroll_bar.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_word_set.h"
#include "text/system/bag_menu.h"

// The bag's screens: BGs, windows, OBJ, the drawing of the item list and of the item under the cursor, and the menus'
// windows. The ROM doesn't name this file; it is named after itemmenu.c for what it holds

// The row marks, and the two values that hide the mark or the whole row
// 2 is unused
enum {
    ITEM_MENU_ROW_MARK_REGISTERED = 0,
    ITEM_MENU_ROW_MARK_REGISTRABLE = 1,
    ITEM_MENU_ROW_MARK_BALL = 3,
    ITEM_MENU_ROW_MARK_MAIL = 4,
    ITEM_MENU_ROW_MARK_HELD_EFFECT = 5,
    ITEM_MENU_ROW_MARK_TM = 6,
    ITEM_MENU_ROW_MARK_HM = 7,
    ITEM_MENU_ROW_MARK_NONE = 8,
    ITEM_MENU_ROW_MARK_EMPTY = 9,
};

// The pocket tab table's selected and unselected columns
enum {
    ITEM_MENU_TAB_SELECTED = 0,
    ITEM_MENU_TAB_UNSELECTED = 1,
};

// The pocket tab resource's animation sequences
enum {
    ITEM_MENU_TAB_ANIM_KEY_ITEMS = 0,
    ITEM_MENU_TAB_ANIM_TMS_HMS = 1,
    ITEM_MENU_TAB_ANIM_BERRIES = 2,
    ITEM_MENU_TAB_ANIM_MEDICINE = 3,
    ITEM_MENU_TAB_ANIM_ITEMS = 4,
    ITEM_MENU_TAB_ANIM_KEY_ITEMS_SELECTED = 5,
    ITEM_MENU_TAB_ANIM_TMS_HMS_SELECTED = 6,
    ITEM_MENU_TAB_ANIM_BERRIES_SELECTED = 7,
    ITEM_MENU_TAB_ANIM_MEDICINE_SELECTED = 8,
    ITEM_MENU_TAB_ANIM_ITEMS_SELECTED = 9,
    ITEM_MENU_TAB_ANIM_FREE_SPACE = 10,
    ITEM_MENU_TAB_ANIM_FREE_SPACE_SELECTED = 11,
};

// The colors of the text
#define ITEM_MENU_TEXT_COLOR PRINT_COLOR(15, 14, 0)
#define ITEM_MENU_TITLE_COLOR PRINT_COLOR(15, 2, 0)
#define ITEM_MENU_MENU_COLOR PRINT_COLOR(14, 15, 0)

static void ItemMenuDisplay_InitBGs(void);
static void ItemMenuDisplay_LoadBagPicture(ItemMenuWork *work, ArcTool *arc);
static void ItemMenuDisplay_LoadPocketTabResource(ItemMenuWork *work, ArcTool *arc);
static void ItemMenuDisplay_DrawMenuTitle(ItemMenuWork *work);
static void ItemMenuDisplay_FreeSelectIcon(ItemMenuWork *work);
static void ItemMenuDisplay_ShowSelectIcon(ItemMenuWork *work, u32 item);
static BOOL ItemMenuDisplay_IsFieldMoveTM(u16 item);
static void ItemMenuDisplay_CreateButtons(ItemMenuWork *work);
static void ItemMenuDisplay_DrawTMInfo(ItemMenuWork *work, u32 move);
static void ItemMenuDisplay_Print(ItemMenuWork *work, PrintWindow *window, StringBuf *stringBuffer, u16 x, s16 y,
                                  u16 color);
static void ItemMenuDisplay_TransferScreen(PrintWindow *window);
static BOOL ItemMenuDisplay_ShowsCount(u8 pocket);

// Each data table is declared just before the function that first uses it, which gives the original's .rodata order

static void ItemMenuDisplay_InitBGs(void) {
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xe000),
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
        GFL_BGSystemSetBGEnabled(0, FALSE);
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
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
        GFL_BGSystemClearBG(1);
        GFL_BGSystemLoadScript(1);
        GFL_BGSystemSetBGEnabled(1, FALSE);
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
            GX_BG_CHARBASE(0x10000),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
        GFL_BGSystemClearBG(2);
        GFL_BGSystemLoadScript(2);
        GFL_BGSystemSetBGEnabled(2, FALSE);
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
            GX_BG_CHARBASE(0x18000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(3, &setup, BGMODE_TEXT);
        GFL_BGSystemFillChar(3, 0, 1, 0);
        GFL_BGSystemClearBG(3);
        GFL_BGSystemLoadScript(3);
        GFL_BGSystemSetBGEnabled(3, FALSE);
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
        GFL_BGSystemSetBGEnabled(4, FALSE);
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
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(5, FALSE);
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
            GX_BG_CHARBASE(0x10000),
            0x8000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabled(6, FALSE);
        GFL_BGSystemFillChar(6, 0, 1, 0);
        GFL_BGSystemClearScript(6);
    }
}

void ItemMenuDisplay_ShowBGs(void) {
    GFL_BGSystemSetBGEnabled(0, TRUE);
    GFL_BGSystemSetBGEnabled(1, TRUE);
    GFL_BGSystemSetBGEnabled(2, TRUE);
    GFL_BGSystemSetBGEnabled(3, TRUE);
    GFL_BGSystemSetBGEnabled(4, TRUE);
    GFL_BGSystemSetBGEnabled(5, TRUE);
    GFL_BGSystemSetBGEnabled(6, TRUE);
}

// Loads the bag's picture for the player's gender
static void ItemMenuDisplay_LoadBagPicture(ItemMenuWork *work, ArcTool *arc) {
    u32 gender;
    u32 palette;
    u32 chars;
    u32 screen;

    gender = getTrainerGender(work->playerInfo);
    if (gender == GENDER_MALE) {
        palette = 4;
        chars = 3;
        screen = 5;
    } else if (gender == GENDER_FEMALE) {
        palette = 1;
        chars = 0;
        screen = 2;
    }
    GFL_G2DIOLoadArcNCLRDefault(arc, palette, PALTYPE_MAIN_BG, 0, 0x20, work->heapId);
    work->bg0Chars = GFL_BGSystemLoadArcNCGRDynamic(arc, chars, 0, 0, FALSE, work->heapId);
    GFL_G2DIOLoadNSCRSync(arc, screen, 0, 0, CHAR_POSITION(work->bg0Chars), 0, FALSE, work->heapId);
}

// Loads the pocket tabs' OBJ for the player's gender
static void ItemMenuDisplay_LoadPocketTabResource(ItemMenuWork *work, ArcTool *arc) {
    u32 gender;
    u32 palette;
    u32 chars;
    u32 cells;
    u32 anims;

    gender = getTrainerGender(work->playerInfo);
    if (gender == GENDER_MALE) {
        palette = 16;
        chars = 15;
        cells = 14;
        anims = 13;
    } else if (gender == GENDER_FEMALE) {
        palette = 12;
        chars = 11;
        cells = 10;
        anims = 9;
    }
    work->pocketTabPlt = CellActorSystem_LoadPlttRange(arc, palette, CELL_ACTOR_VRAM_MAIN, 0xc0, 0, 5, work->heapId);
    work->pocketTabCharacter = CellActorSystem_LoadChars(arc, chars, FALSE, CELL_ACTOR_VRAM_MAIN, work->heapId);
    work->pocketTabCel = CellActorSystem_LoadCellAnims(arc, cells, anims, work->heapId);
}

static const CellActorSystemSetup sItemMenuCellActorSetup = { 0, 0,   0,   512, 4,   124, 4, 124,
                                                              0, 100, 100, 100, 100, 16,  16 };

static BGSystemVRAMConfig sItemMenuVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

// Sets up the screens and loads the bag's graphics
void ItemMenuDisplay_Init(ItemMenuWork *work) {
    CellActorSetup categorySetup;
    CellActorSetup typeSetup;
    CellActorSetup sortSetup;
    ArcTool *arc;
    ArcTool *uiArc;
    u32 i;

    G2_BlendNone();
    GFL_BGSystemCreate(work->heapId);
    BmpWindow_InitAllocator(work->heapId);
    GFL_TextRndInitColorIndexLUT();
    GFL_BGSystemSetVRAMBanks(&sItemMenuVRAMConfig);
    CellActorSystem_Create(&sItemMenuCellActorSetup, &sItemMenuVRAMConfig, work->heapId);
    {
        BGSystemLCDConfig lcd = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

        GFL_BGSystemSetLCDConfig(&lcd);
    }
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    ItemMenuDisplay_InitBGs();
    GFL_TextRndResetColorIndexLUT();
    work->cursorImageChars = LoadCursorImageEndOfHeap(3, 13, 0, work->heapId);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_ITEMMENU, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 8, PALTYPE_SUB_BG, 0, 0, work->heapId);
    if (getTrainerGender(work->playerInfo) == GENDER_MALE) {
        GFL_G2DIOLoadArcNCLR(arc, 8, PALTYPE_SUB_BG, 0x20, 0, 0x20, work->heapId);
    }
    work->bg4Chars = GFL_BGSystemLoadArcNCGRDynamic(arc, 6, 4, 0, FALSE, work->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 7, 4, 0, CHAR_POSITION(work->bg4Chars), 0, FALSE, work->heapId);
    ItemMenuDisplay_LoadBagPicture(work, arc);
    work->bg5Chars = GFL_BGSystemLoadArcNCGRDynamic(arc, 17, 5, 0, FALSE, work->heapId);
    if (work->pocket == BAG_POCKET_FREE_SPACE) {
        GFL_G2DIOLoadNSCRSync(arc, 24, 5, 0, CHAR_POSITION(work->bg5Chars), 0, FALSE, work->heapId);
    } else {
        GFL_G2DIOLoadNSCRSync(arc, 23, 5, 0, CHAR_POSITION(work->bg5Chars), 0, FALSE, work->heapId);
    }
    ItemMenuDisplay_LoadPocketTabResource(work, arc);
    work->bg3Chars = GFL_BGSystemLoadArcNCGRDynamic(arc, 33, 3, 0, FALSE, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 34, PALTYPE_MAIN_BG, 0x60, 0x20, work->heapId);
    GFL_ArcToolFree(arc);

    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 0x180, 0x20, work->heapId);
    work->actorUnit = CellActorUnit_Create(54, 0, work->heapId);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 27, PALTYPE_MAIN_BG, 0x100, 0x20, work->heapId);
    work->bg1Chars = GFL_BGSystemLoadArcNCGRDynamic(arc, 28, 1, 0, FALSE, work->heapId);
    GFL_G2DIOLoadNSCRSync(arc, 29, 1, 0, CHAR_POSITION(work->bg1Chars) + 0x8000, 0, FALSE, work->heapId);
    GFL_BGSystemLoadScript(1);
    work->buttonPlt = CellActorSystem_LoadPlttRange(arc, 19, CELL_ACTOR_VRAM_MAIN, 0x160, 0, 3, work->heapId);
    work->buttonCharacter = CellActorSystem_LoadChars(arc, 20, FALSE, CELL_ACTOR_VRAM_MAIN, work->heapId);
    work->buttonCel = CellActorSystem_LoadCellAnims(arc, 23, 26, work->heapId);
    work->filterButtonCharacter = CellActorSystem_LoadChars(arc, 175, FALSE, CELL_ACTOR_VRAM_MAIN, work->heapId);
    work->filterButtonCel = CellActorSystem_LoadCellAnims(arc, 174, 173, work->heapId);
    GFL_ArcToolFree(arc);
    ItemMenuDisplay_CreateButtons(work);

    uiArc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), work->heapId);
    work->typeIconPlt = CellActorSystem_LoadPlttRange(uiArc, AppMenuCommon_GetTypeIconPaletteFile(),
                                                      CELL_ACTOR_VRAM_SUB, 0x80, 0, 3, work->heapId);
    work->typeIconCel = CellActorSystem_LoadCellAnims(uiArc, AppMenuCommon_GetTypeIconCellFile(2),
                                                      AppMenuCommon_GetTypeIconAnimFile(2), work->heapId);
    for (i = 0; i < NELEMS(work->categoryIconCharacter); i++) {
        work->categoryIconCharacter[i] = CellActorSystem_LoadChars(uiArc, AppMenuCommon_GetCategoryIconCharFile(i),
                                                                   FALSE, CELL_ACTOR_VRAM_SUB, work->heapId);
    }
    for (i = 0; i < NELEMS(work->typeIconCharacter); i++) {
        work->typeIconCharacter[i] = CellActorSystem_LoadChars(uiArc, AppMenuCommon_GetTypeIconCharFile(i), FALSE,
                                                               CELL_ACTOR_VRAM_SUB, work->heapId);
    }
    GFL_ArcToolFree(uiArc);

    categorySetup.x = 80;
    categorySetup.y = 184;
    categorySetup.priority = 1;
    categorySetup.bgPriority = 1;
    categorySetup.sequence = 0;
    for (i = 0; i < NELEMS(work->categoryIcons); i++) {
        work->categoryIcons[i] =
            CellActor_Create(work->actorUnit, work->categoryIconCharacter[i], work->typeIconPlt, work->typeIconCel,
                             &categorySetup, CELL_ACTOR_SURFACE_SUB, work->heapId);
        CellActor_SetPalette(work->categoryIcons[i], AppMenuCommon_GetCategoryIconPaletteIndex(i), 1);
        CellActor_SetVisible(work->categoryIcons[i], FALSE);
        CellActor_SetDrawAnim(work->categoryIcons[i], FALSE);
    }
    typeSetup.x = 82;
    typeSetup.y = 165;
    typeSetup.priority = 1;
    typeSetup.bgPriority = 1;
    typeSetup.sequence = 0;
    for (i = 0; i < NELEMS(work->typeIcons); i++) {
        work->typeIcons[i] = CellActor_Create(work->actorUnit, work->typeIconCharacter[i], work->typeIconPlt,
                                              work->typeIconCel, &typeSetup, CELL_ACTOR_SURFACE_SUB, work->heapId);
        CellActor_SetPalette(work->typeIcons[i], AppMenuCommon_GetTypeIconPaletteIndex(i), 1);
        CellActor_SetVisible(work->typeIcons[i], FALSE);
        CellActor_SetDrawAnim(work->typeIcons[i], FALSE);
    }

    arc = GFL_ArcSystemCreateFileHandle(ARCID_ITEMMENU, work->heapId);
    work->sortButtonPlt = CellActorSystem_LoadPlttRange(arc, 39, CELL_ACTOR_VRAM_MAIN, 0x80, 0, 2, work->heapId);
    work->sortButtonCharacter = CellActorSystem_LoadChars(arc, 38, FALSE, CELL_ACTOR_VRAM_MAIN, work->heapId);
    work->sortButtonCel = CellActorSystem_LoadCellAnims(arc, 37, 36, work->heapId);
    GFL_ArcToolFree(arc);
    sortSetup.priority = 10;
    sortSetup.bgPriority = 1;
    sortSetup.x = 146;
    sortSetup.y = 176;
    sortSetup.sequence = ITEM_MENU_SORT_ANIM_READY;
    work->sortButton = CellActor_Create(work->actorUnit, work->sortButtonCharacter, work->sortButtonPlt,
                                        work->sortButtonCel, &sortSetup, CELL_ACTOR_SURFACE_MAIN, work->heapId);
    CellActor_SetAutoAnim(work->sortButton, TRUE);
    CellActor_SetVisible(work->sortButton, TRUE);
    CellActor_SetDrawAnim(work->sortButton, FALSE);
    ItemMenuDisplay_UpdateSortButton(work);
}

void ItemMenuDisplay_FreeBGChars(ItemMenuWork *work) {
    GFL_BGSystemFreeCharMemory(4, CHAR_POSITION(work->bg4Chars), CHAR_SIZE(work->bg4Chars));
    GFL_BGSystemFreeCharMemory(5, CHAR_POSITION(work->bg5Chars), CHAR_SIZE(work->bg5Chars));
    GFL_BGSystemFreeCharMemory(3, CHAR_POSITION(work->bg3Chars), CHAR_SIZE(work->bg3Chars));
    GFL_BGSystemFreeCharMemory(0, CHAR_POSITION(work->bg0Chars), CHAR_SIZE(work->bg0Chars));
    GFL_BGSystemFreeCharMemory(1, CHAR_POSITION(work->bg1Chars), CHAR_SIZE(work->bg1Chars));
}

// Shows or hides the TM's move data on the lower screen
void ItemMenuDisplay_ShowTMInfoBGs(ItemMenuWork *work, BOOL show) {
    GFL_BGSystemSetBGEnabled(5, show);
    GFL_BGSystemSetBGEnabled(6, show);
}

// Shows or hides the TM panel, and the move's category and type
void ItemMenuDisplay_ShowTMIcons(ItemMenuWork *work, BOOL show) {
    u16 move;

    if (show == TRUE) {
        work->tmInfoRequest = ITEM_MENU_TM_INFO_SHOW;
    } else {
        work->tmInfoRequest = ITEM_MENU_TM_INFO_HIDE;
    }
    if (work->selectIcon != NULL) {
        CellActor_SetVisible(work->selectIcon, show);
    }
    move = PML_ItemGetTMMoveID(ItemMenu_GetSlot(work, ItemMenu_GetCursorIndex(work))->item);
    if (move != MOVE_NONE) {
        CellActor_SetVisible(work->categoryIcons[PML_MoveGetCategory(move)], show);
        CellActor_SetVisible(work->typeIcons[PML_MoveGetType(move)], show);
    }
}

// Draws the item under the cursor on the lower screen
void ItemMenuDisplay_DrawItemInfo(ItemMenuWork *work) {
    BagItem *slot;
    u32 i;
    u32 pocket;
    u16 move;
    u8 hm;
    u32 x;

    for (i = 0; i < NELEMS(work->categoryIcons); i++) {
        CellActor_SetVisible(work->categoryIcons[i], FALSE);
    }
    for (i = 0; i < NELEMS(work->typeIcons); i++) {
        CellActor_SetVisible(work->typeIcons[i], FALSE);
    }
    slot = ItemMenu_GetSlot(work, ItemMenu_GetCursorIndex(work));
    if (slot == NULL || slot->item == ITEM_NONE) {
        ItemMenuDisplay_ShowTMIcons(work, FALSE);
        return;
    }
    ItemMenuDisplay_ShowTMIcons(work, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->pocketLabelWindow.window), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->itemNameWindow.window), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->countWindow.window), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->descWindow.window), 0);
    move = PML_ItemGetTMMoveID(slot->item);
    pocket = BagSave_GetExistingItemPocket(work->bag, slot->item);
    if (move == MOVE_NONE) {
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Empty_97, work->stringBuffer);
        ItemMenu_SetItemName(work, 0, slot->item);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
        ItemMenuDisplay_Print(work, &work->itemNameWindow, work->expandBuf, 0, 4, ITEM_MENU_TEXT_COLOR);
        if (ItemMenuDisplay_ShowsCount(pocket)) {
            GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_X, work->stringBuffer);
            WordSetNumber(work->wordSet, 0, slot->count, 3, 0, TRUE);
            GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
            ItemMenuDisplay_Print(work, &work->countWindow, work->expandBuf, 0, 4, ITEM_MENU_TEXT_COLOR);
        } else {
            BmpWindow_FlushChar(work->countWindow.window);
        }
        BmpWindow_ClearScreen(work->tmInfoWindow.window);
    } else {
        hm = PML_ItemGetHMID(slot->item);
        if (hm == ITEM_TM_HM_NONE) {
            GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_No, work->stringBuffer);
            WordSetNumber(work->wordSet, 0, PML_ItemGetTMBitMask(slot->item) + 1, 2, 2, TRUE);
        } else {
            GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Hidden, work->stringBuffer);
            WordSetNumber(work->wordSet, 0, hm + 1, 2, 2, TRUE);
        }
        loadMoveNameToStringBuffer(work->wordSet, 1, move);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
        ItemMenuDisplay_Print(work, &work->itemNameWindow, work->expandBuf, 0, 4, ITEM_MENU_TEXT_COLOR);
        ItemMenuDisplay_DrawTMInfo(work, move);
        BmpWindow_FlushChar(work->countWindow.window);
    }
    if (work->pocket == BAG_POCKET_FREE_SPACE) {
        ItemMenu_SetPocketName(work, 0, pocket);
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Empty_100, work->stringBuffer);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
        x = (96 - GFL_FontGetBlockWidth(work->expandBuf, work->font, 0)) / 2;
        ItemMenuDisplay_Print(work, &work->pocketLabelWindow, work->expandBuf, x, 0, ITEM_MENU_TEXT_COLOR);
    } else {
        BmpWindow_ClearScreen(work->pocketLabelWindow.window);
        BmpWindow_FlushChar(work->pocketLabelWindow.window);
    }
    setItemDescriptionTextToStringBuffer(work->stringBuffer, slot->item, work->heapId);
    ItemMenuDisplay_Print(work, &work->descWindow, work->stringBuffer, 0, 4, ITEM_MENU_TEXT_COLOR);
    ItemMenuDisplay_TransferScreen(&work->pocketLabelWindow);
    ItemMenuDisplay_TransferScreen(&work->itemNameWindow);
    ItemMenuDisplay_TransferScreen(&work->countWindow);
    ItemMenuDisplay_TransferScreen(&work->descWindow);
    ItemMenuDisplay_ShowSelectIcon(work, slot->item);
}

// Hides the item's data on the lower screen
void ItemMenuDisplay_HideItemInfo(ItemMenuWork *work) {
    u32 i;

    ItemMenuDisplay_ShowTMIcons(work, FALSE);
    BmpWindow_ClearScreen(work->tmInfoWindow.window);
    for (i = 0; i < NELEMS(work->categoryIcons); i++) {
        CellActor_SetVisible(work->categoryIcons[i], FALSE);
    }
    for (i = 0; i < NELEMS(work->typeIcons); i++) {
        CellActor_SetVisible(work->typeIcons[i], FALSE);
    }
}

void ItemMenuDisplay_Exit(ItemMenuWork *work) {
    s32 i;

    BmpWindow_Free(work->pocketLabelWindow.window);
    BmpWindow_Free(work->itemNameWindow.window);
    BmpWindow_Free(work->descWindow.window);
    BmpWindow_Free(work->countWindow.window);
    BmpWindow_Free(work->tmInfoWindow.window);
    BmpWindow_Free(work->quantityWindow.window);
    BmpWindow_Free(work->priceWindow.window);
    BmpWindow_Free(work->menuTitleWindow.window);
    CellActor_Delete(work->scrollBar);
    if (work->selectIcon != NULL) {
        CellActor_Delete(work->selectIcon);
        CellActorSystem_FreeChars(work->selectIconCharacter);
        CellActorSystem_FreePltt(work->selectIconPlt);
    }
    CellActorSystem_FreeCellAnims(work->selectIconCel);
    for (i = 0; i < ITEM_MENU_ROW_OBJS; i++) {
        GFL_BitmapFree(work->rowNameBitmaps[i]);
    }
    CellActorUnit_Delete(work->actorUnit);
    CellActorSystem_Delete();
}

// Draws the title of the menu
static void ItemMenuDisplay_DrawMenuTitle(ItemMenuWork *work) {
    GFL_BitmapFill(BmpWindow_GetBitmap(work->menuTitleWindow.window), 0);
    if (ItemMenu_CountFilterActions(work) > 2 && work->pocket == BAG_POCKET_FREE_SPACE) {
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_CannotFind, work->stringBuffer);
    } else {
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_ItsEmpty, work->stringBuffer);
    }
    ItemMenuDisplay_Print(work, &work->menuTitleWindow, work->stringBuffer, 0, 4, ITEM_MENU_TEXT_COLOR);
}

// Creates the windows
void ItemMenuDisplay_CreateWindows(ItemMenuWork *work) {
    ArcTool *arc;

    work->menuTitleWindow.window = BmpWindow_CreateDynamic(3, 18, 9, 12, 3, 3, TRUE);
    ItemMenuDisplay_DrawMenuTitle(work);
    BmpWindow_ClearScreen(work->menuTitleWindow.window);
    work->quantityWindow.window = BmpWindow_CreateDynamic(3, 17, 13, 11, 2, 3, TRUE);
    work->priceWindow.window = BmpWindow_CreateDynamic(3, 17, 15, 11, 2, 3, TRUE);
    work->tmInfoWindow.window = BmpWindow_CreateDynamic(6, 0, 19, 32, 5, 0, TRUE);
    work->itemNameWindow.window = BmpWindow_CreateDynamic(6, 7, 5, 18, 3, 0, TRUE);
    work->countWindow.window = BmpWindow_CreateDynamic(6, 20, 8, 6, 3, 0, TRUE);
    work->descWindow.window = BmpWindow_CreateDynamic(6, 2, 12, 29, 7, 0, TRUE);
    work->pocketLabelWindow.window = BmpWindow_CreateDynamic(6, 10, 1, 12, 2, 0, TRUE);
    BmpWindow_FlushMap(work->pocketLabelWindow.window);
    BmpWindow_FlushMap(work->itemNameWindow.window);
    BmpWindow_FlushMap(work->countWindow.window);
    BmpWindow_FlushMap(work->descWindow.window);
    BmpWindow_FlushMap(work->tmInfoWindow.window);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_ITEMGRA, work->heapId);
    work->selectIconCel = CellActorSystem_LoadCellAnims(arc, 1, 0, work->heapId);
    GFL_ArcToolFree(arc);

    GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Type, work->stringBuffer);
    ItemMenuDisplay_Print(work, &work->tmInfoWindow, work->stringBuffer, 8, 4, ITEM_MENU_TEXT_COLOR);
    GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Category, work->stringBuffer);
    ItemMenuDisplay_Print(work, &work->tmInfoWindow, work->stringBuffer, 8, 24, ITEM_MENU_TEXT_COLOR);
    GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Power, work->stringBuffer);
    ItemMenuDisplay_Print(work, &work->tmInfoWindow, work->stringBuffer, 112, 4, ITEM_MENU_TEXT_COLOR);
    GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Accuracy, work->stringBuffer);
    ItemMenuDisplay_Print(work, &work->tmInfoWindow, work->stringBuffer, 112, 24, ITEM_MENU_TEXT_COLOR);
    GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Pp, work->stringBuffer);
    ItemMenuDisplay_Print(work, &work->tmInfoWindow, work->stringBuffer, 208, 4, ITEM_MENU_TEXT_COLOR);
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        ItemMenuDisplay_DrawItemInfo(work);
    }
}

static void ItemMenuDisplay_FreeSelectIcon(ItemMenuWork *work) {
    if (work->selectIcon != NULL) {
        CellActor_Delete(work->selectIcon);
        CellActorSystem_FreeChars(work->selectIconCharacter);
        CellActorSystem_FreePltt(work->selectIconPlt);
        work->selectIcon = NULL;
    }
}

// Shows the icon of the item under the cursor
static void ItemMenuDisplay_ShowSelectIcon(ItemMenuWork *work, u32 item) {
    ArcTool *arc;
    CellActorSetup setup;

    if (work->selectIcon != NULL) {
        ItemMenuDisplay_FreeSelectIcon(work);
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_ITEMGRA, work->heapId);
    work->selectIconPlt = CellActorSystem_LoadPlttRange(arc, GetItemGraphicsDataID(item, ITEM_FILE_ICON_PLTT),
                                                        CELL_ACTOR_VRAM_SUB, 0, 0, 1, work->heapId);
    work->selectIconCharacter = CellActorSystem_LoadChars(arc, GetItemGraphicsDataID(item, ITEM_FILE_ICON_CHAR), FALSE,
                                                          CELL_ACTOR_VRAM_SUB, work->heapId);
    GFL_ArcToolFree(arc);
    setup.x = 132;
    setup.y = 80;
    setup.sequence = 0;
    setup.priority = 0;
    setup.bgPriority = 0;
    work->selectIcon = CellActor_Create(work->actorUnit, work->selectIconCharacter, work->selectIconPlt,
                                        work->selectIconCel, &setup, CELL_ACTOR_SURFACE_SUB, work->heapId);
    CellActor_SetAutoAnim(work->selectIcon, TRUE);
    CellActor_SetVisible(work->selectIcon, TRUE);
    CellActor_SetDrawAnim(work->selectIcon, FALSE);
}

void ItemMenuDisplay_Update(ItemMenuWork *work) {
    CellActorSystem_Draw();
    if (work->taskMenu != NULL) {
        AppTaskMenu_Update(work->taskMenu);
    }
}

// Loads the list's OBJ
void ItemMenuDisplay_LoadListResource(ItemMenuWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_ITEMMENU, work->heapId);
    s32 i;

    work->rowMarkPlt = CellActorSystem_LoadPlttRange(arc, 32, CELL_ACTOR_VRAM_MAIN, 0x1c0, 0, 1, work->heapId);
    work->rowMarkCharacter = CellActorSystem_LoadChars(arc, 31, FALSE, CELL_ACTOR_VRAM_MAIN, work->heapId);
    work->rowMarkCel = CellActorSystem_LoadCellAnims(arc, 30, 29, work->heapId);
    work->listCursorPlt = CellActorSystem_LoadPlttRange(arc, 28, CELL_ACTOR_VRAM_MAIN, 0x60, 0, 1, work->heapId);
    work->listCursorCharacter = CellActorSystem_LoadChars(arc, 27, FALSE, CELL_ACTOR_VRAM_MAIN, work->heapId);
    work->listCursorCel = CellActorSystem_LoadCellAnims(arc, 26, 25, work->heapId);
    for (i = 0; i < ITEM_MENU_ROW_OBJS; i++) {
        work->rowNameBitmaps[i] = GFL_BitmapCreate(12, 2, 32, work->heapId);
        work->rowNameCharacter[i] = CellActorSystem_LoadChars(arc, 20, FALSE, CELL_ACTOR_VRAM_MAIN, work->heapId);
    }
    getTrainerGender(work->playerInfo);
    work->rowNamePlt = CellActorSystem_LoadPlttRange(arc, 21, CELL_ACTOR_VRAM_MAIN, 0, 0, 3, work->heapId);
    work->rowNameCel = CellActorSystem_LoadCellAnims(arc, 19, 18, work->heapId);
    GFL_ArcToolFree(arc);
}

// Creates the list's actors
void ItemMenuDisplay_CreateListActors(ItemMenuWork *work) {
    CellActorSetup scrollSetup;
    CellActorSetup cursorSetup;
    CellActorSetup rowSetup;
    s32 i;

    scrollSetup.x = 248;
    scrollSetup.y = 26;
    scrollSetup.priority = 1;
    scrollSetup.bgPriority = 2;
    scrollSetup.sequence = ITEM_MENU_LIST_ANIM_SCROLL_BAR;
    work->scrollBar = CellActor_Create(work->actorUnit, work->listCursorCharacter, work->listCursorPlt,
                                       work->listCursorCel, &scrollSetup, CELL_ACTOR_SURFACE_MAIN, work->heapId);
    CellActor_SetVisible(work->scrollBar, TRUE);
    CellActor_SetAutoAnim(work->scrollBar, TRUE);
    CellActor_SetDrawAnim(work->scrollBar, FALSE);
    ItemMenuDisplay_UpdateScrollBar(work);

    cursorSetup.x = 140;
    cursorSetup.y = 48;
    cursorSetup.priority = 1;
    cursorSetup.bgPriority = 2;
    cursorSetup.sequence = ITEM_MENU_LIST_ANIM_CURSOR;
    work->listCursor = CellActor_Create(work->actorUnit, work->listCursorCharacter, work->listCursorPlt,
                                        work->listCursorCel, &cursorSetup, CELL_ACTOR_SURFACE_MAIN, work->heapId);
    CellActor_SetDrawAnim(work->listCursor, FALSE);
    CellActor_SetVisible(work->listCursor, TRUE);
    CellActor_SetAutoAnim(work->listCursor, TRUE);

    for (i = 0; i < ITEM_MENU_ROW_OBJS; i++) {
        rowSetup.x = 140;
        rowSetup.y = i * 24;
        rowSetup.priority = 10;
        rowSetup.bgPriority = 3;
        rowSetup.sequence = 0;
        work->rowNames[i] = CellActor_Create(work->actorUnit, work->rowNameCharacter[i], work->rowNamePlt,
                                             work->rowNameCel, &rowSetup, CELL_ACTOR_SURFACE_MAIN, work->heapId);
        rowSetup.x -= 24;
        rowSetup.sequence = ITEM_MENU_ROW_MARK_REGISTRABLE;
        work->rowMarks[i] = CellActor_Create(work->actorUnit, work->rowMarkCharacter, work->rowMarkPlt,
                                             work->rowMarkCel, &rowSetup, CELL_ACTOR_SURFACE_MAIN, work->heapId);
        CellActor_SetVisible(work->rowNames[i], FALSE);
        CellActor_SetVisible(work->rowMarks[i], FALSE);
        CellActor_SetDrawAnim(work->rowNames[i], FALSE);
        CellActor_SetDrawAnim(work->rowMarks[i], FALSE);
    }
}

// Whether a TM or HM teaches a move that is used in the field
static BOOL ItemMenuDisplay_IsFieldMoveTM(u16 item) {
    if (PML_ItemIsTMHM(item) == TRUE) {
        switch (PML_ItemGetTMMoveID(item)) {
        case MOVE_CUT:
        case MOVE_FLY:
        case MOVE_SURF:
        case MOVE_STRENGTH:
        case MOVE_WATERFALL:
        case MOVE_DIVE:
            return TRUE;
        }
    }
    return FALSE;
}

// Whether each row of the list is dimmed: the rows half off the screen
static const u8 sRowDimmed[] = { TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, TRUE };

// Draws the list's rows
void ItemMenuDisplay_DrawList(ItemMenuWork *work) {
    s32 i;
    ArcTool *arc;
    BagItem *slot;
    void *data;
    s32 kind;
    u16 color;
    u16 move;

    if (ItemMenu_GetItemCount(work) == 0) {
        ItemMenuDisplay_DrawMenuTitle(work);
        BmpWindow_ClearScreen(work->menuTitleWindow.window);
        ItemMenuDisplay_TransferScreen(&work->menuTitleWindow);
    } else {
        BmpWindow *window = work->menuTitleWindow.window;

        BmpWindow_ClearScreen(window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
    }
    if (work->drawnScroll == work->scroll) {
        return;
    }
    arc = PML_ItemArcHandleCreate(work->heapId);
    for (i = 0; i < ITEM_MENU_ROW_OBJS; i++) {
        work->rowMarkTypes[i] = ITEM_MENU_ROW_MARK_EMPTY;
        if (work->scroll + i < 0) {
            continue;
        }
        slot = ItemMenu_GetSlot(work, work->scroll + i);
        if (slot == NULL || slot->item == ITEM_NONE) {
            continue;
        }
        data = PML_ItemArcHandleReadFile(arc, slot->item, work->heapId);
        kind = PML_ItemGetParam(data, ITEM_PARAM_KIND);
        if (sRowDimmed[i] == FALSE) {
            if (ItemMenuDisplay_IsFieldMoveTM(slot->item) == TRUE) {
                color = PRINT_COLOR(6, 5, 13);
            } else {
                color = PRINT_COLOR(2, 1, 13);
            }
        } else if (ItemMenuDisplay_IsFieldMoveTM(slot->item) == TRUE) {
            color = PRINT_COLOR(8, 7, 13);
        } else {
            color = PRINT_COLOR(4, 3, 13);
        }
        GFL_BitmapFill(work->rowNameBitmaps[i], 13);
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Empty_96, work->stringBuffer);
        move = PML_ItemGetTMMoveID(slot->item);
        if (move == MOVE_NONE) {
            ItemMenu_SetItemName(work, 0, slot->item);
        } else {
            loadMoveNameToStringBuffer(work->wordSet, 0, move);
        }
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
        GFL_TextRendererDrawToBitmapEx(work->rowNameBitmaps[i], 0, 0, work->expandBuf, work->font, color);
        if (work->pocket == BAG_POCKET_MEDICINE) {
            work->rowMarkTypes[i] = ITEM_MENU_ROW_MARK_NONE;
        } else if (work->pocket == BAG_POCKET_BERRIES) {
            work->rowMarkTypes[i] = ITEM_MENU_ROW_MARK_NONE;
        } else if (kind == ITEM_KIND_BALL) {
            work->rowMarkTypes[i] = ITEM_MENU_ROW_MARK_BALL;
        } else if (kind == ITEM_KIND_MAIL) {
            work->rowMarkTypes[i] = ITEM_MENU_ROW_MARK_MAIL;
        } else if (kind == ITEM_KIND_HELD_EFFECT) {
            work->rowMarkTypes[i] = ITEM_MENU_ROW_MARK_HELD_EFFECT;
        } else if (PML_ItemGetHMID(slot->item) != ITEM_TM_HM_NONE) {
            work->rowMarkTypes[i] = ITEM_MENU_ROW_MARK_HM;
        } else if (PML_ItemGetTMBitMask(slot->item) != ITEM_TM_HM_NONE) {
            work->rowMarkTypes[i] = ITEM_MENU_ROW_MARK_TM;
        } else if (PML_ItemGetParam(data, ITEM_PARAM_REGISTRABLE)) {
            if (ItemMenu_IsItemRegistered(work, slot->item) == TRUE) {
                work->rowMarkTypes[i] = ITEM_MENU_ROW_MARK_REGISTERED;
            } else {
                work->rowMarkTypes[i] = ITEM_MENU_ROW_MARK_REGISTRABLE;
            }
        } else {
            work->rowMarkTypes[i] = ITEM_MENU_ROW_MARK_NONE;
        }
        GFL_HeapFree(data);
    }
    GFL_ArcToolFree(arc);
    work->iconsDirty = TRUE;
}

// Moves the list's cursor to its row
void ItemMenuDisplay_UpdateListCursor(ItemMenuWork *work) {
    CellActorPosition pos;

    ItemMenuDisplay_SetListCursorPalette(work, ITEM_MENU_CURSOR_PALETTE_OFF);
    CellActor_GetSurfacePosition(work->listCursor, &pos, 0xffff);
    pos.y = (work->cursorRow + 1) * 24;
    CellActor_SetSurfacePosition(work->listCursor, &pos, 0xffff);
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        ItemMenuDisplay_SetListCursorPalette(work, ITEM_MENU_CURSOR_PALETTE_ON);
    }
    BlinkPaletteAnim_InitAnim(work->paletteAnim);
    CellActor_SetVisible(work->scrollBar, ItemMenu_GetItemCount(work) >= ITEM_MENU_LIST_ROWS + 1);
    CellActor_SetAnimFrame(work->listCursor, 0);
    CellActor_SetAnimFrame(work->scrollBar, 0);
}

// Copies the rows' names to their OBJ and shows their marks
void ItemMenuDisplay_UpdateListRows(ItemMenuWork *work) {
    u8 *pixels;
    u32 chars;
    s32 i;

    for (i = 0; i < ITEM_MENU_ROW_OBJS; i++) {
        chars = CellActorSystem_GetCharVramAddr(work->rowNameCharacter[i], FALSE);
        pixels = GFL_BitmapGetPixelData(work->rowNameBitmaps[i]);
        DC_FlushRange(pixels, GFL_BitmapCalculationPixelDataSize(work->rowNameBitmaps[i]));
        GX_LoadOBJ(pixels + 0x100, chars + 0x80, 0x80);
        GX_LoadOBJ(pixels + 0x280, chars + 0x100, 0x80);
        GX_LoadOBJ(pixels, chars + 0x300, 0x100);
        GX_LoadOBJ(pixels + 0x180, chars + 0x400, 0x100);
        if (work->rowMarkTypes[i] != ITEM_MENU_ROW_MARK_EMPTY) {
            if (work->rowMarkTypes[i] != ITEM_MENU_ROW_MARK_NONE) {
                CellActor_SetSequence(work->rowMarks[i], work->rowMarkTypes[i]);
                CellActor_SetVisible(work->rowMarks[i], TRUE);
            } else {
                CellActor_SetVisible(work->rowMarks[i], FALSE);
            }
            CellActor_SetVisible(work->rowNames[i], TRUE);
        } else {
            CellActor_SetVisible(work->rowMarks[i], FALSE);
            CellActor_SetVisible(work->rowNames[i], FALSE);
        }
    }
}

// Moves the scroll bar's thumb to the touch
void ItemMenuDisplay_TouchScrollBar(ItemMenuWork *work) {
    u32 x;
    u32 y;
    CellActorPosition pos;

    if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
        if (y < 26) {
            y = 26;
        } else if (y > 142) {
            y = 142;
        }
        CellActor_GetSurfacePosition(work->scrollBar, &pos, 0xffff);
        pos.y = y;
        CellActor_SetSurfacePosition(work->scrollBar, &pos, 0xffff);
    }
}

// Moves the scroll bar's thumb to the list's scroll
void ItemMenuDisplay_UpdateScrollBar(ItemMenuWork *work) {
    s32 count = ItemMenu_GetItemCount(work);
    CellActorPosition pos;

    if (count >= ITEM_MENU_LIST_ROWS + 1) {
        CellActor_GetSurfacePosition(work->scrollBar, &pos, 0xffff);
        pos.y = ScrollBar_GetPosition(count - ITEM_MENU_LIST_ROWS, work->scroll + 1, 26, 142, 0);
        CellActor_SetSurfacePosition(work->scrollBar, &pos, 0xffff);
    }
}

// Creates the buttons of the lower screen
static void ItemMenuDisplay_CreateButtons(ItemMenuWork *work) {
    CellActorSetup setup;
    u8 i;

    setup.priority = 10;
    setup.bgPriority = 1;
    {
        u8 sequences[] = { ITEM_MENU_TOUCHBAR_ANIM_POCKET_LEFT, ITEM_MENU_TOUCHBAR_ANIM_POCKET_RIGHT,
                           ITEM_MENU_TOUCHBAR_ANIM_REGISTER_OFF, ITEM_MENU_TOUCHBAR_ANIM_CLOSE,
                           ITEM_MENU_TOUCHBAR_ANIM_BACK };
        u8 xs[] = { 0, 120, 173, 192, 224 };

        for (i = 0; i < 5; i++) {
            setup.x = xs[i];
            setup.y = 168;
            setup.sequence = sequences[i];
            if (i == ITEM_MENU_BUTTON_REGISTER) {
                setup.y += 4;
            }
            work->buttons[i] = CellActor_Create(work->actorUnit, work->buttonCharacter, work->buttonPlt,
                                                work->buttonCel, &setup, CELL_ACTOR_SURFACE_MAIN, work->heapId);
            CellActor_SetVisible(work->buttons[i], TRUE);
            CellActor_SetDrawAnim(work->buttons[i], FALSE);
        }
    }
    setup.x = 146;
    setup.y = 168;
    setup.sequence = ITEM_MENU_FILTER_ANIM_READY;
    work->filterButton = CellActor_Create(work->actorUnit, work->filterButtonCharacter, work->buttonPlt,
                                          work->filterButtonCel, &setup, CELL_ACTOR_SURFACE_MAIN, work->heapId);
    CellActor_SetVisible(work->filterButton, FALSE);
    CellActor_SetAutoAnim(work->filterButton, TRUE);
    CellActor_SetDrawAnim(work->filterButton, FALSE);
    if (ItemMenu_CanRegister(work) == FALSE) {
        CellActor_SetVisible(work->buttons[ITEM_MENU_BUTTON_REGISTER], FALSE);
    }
    if (work->mode == BAG_MODE_GIVE_ITEM) {
        CellActor_SetVisible(work->buttons[ITEM_MENU_BUTTON_CLOSE], FALSE);
    }
    {
        u8 sequences[] = { ITEM_MENU_TOUCHBAR_ANIM_QUANTITY_UP, ITEM_MENU_TOUCHBAR_ANIM_QUANTITY_DOWN };
        u8 ys[] = { 97, 119 };
        u8 button;

        for (i = 0; i < 2; i++) {
            setup.x = 232;
            setup.y = ys[i];
            setup.sequence = sequences[i];
            setup.bgPriority = 0;
            button = i + ITEM_MENU_BUTTON_QUANTITY_UP;
            work->buttons[button] = CellActor_Create(work->actorUnit, work->buttonCharacter, work->buttonPlt,
                                                     work->buttonCel, &setup, CELL_ACTOR_SURFACE_MAIN, work->heapId);
            CellActor_SetAutoAnim(work->buttons[button], TRUE);
            CellActor_SetVisible(work->buttons[button], FALSE);
            CellActor_SetDrawAnim(work->buttons[button], FALSE);
        }
    }
}

// The priority of each pocket's tab, and its animation sequences when picked and not
static const u8 sPocketTabPriorities[] = { 14, 12, 10, 12, 16, 16 };
static const u8 sPocketTabSequences[][2] = { { ITEM_MENU_TAB_ANIM_ITEMS_SELECTED, ITEM_MENU_TAB_ANIM_ITEMS },
                                             { ITEM_MENU_TAB_ANIM_MEDICINE_SELECTED, ITEM_MENU_TAB_ANIM_MEDICINE },
                                             { ITEM_MENU_TAB_ANIM_TMS_HMS_SELECTED, ITEM_MENU_TAB_ANIM_TMS_HMS },
                                             { ITEM_MENU_TAB_ANIM_BERRIES_SELECTED, ITEM_MENU_TAB_ANIM_BERRIES },
                                             { ITEM_MENU_TAB_ANIM_KEY_ITEMS_SELECTED, ITEM_MENU_TAB_ANIM_KEY_ITEMS },
                                             { ITEM_MENU_TAB_ANIM_FREE_SPACE_SELECTED,
                                               ITEM_MENU_TAB_ANIM_FREE_SPACE } };

// Where the pocket tabs slide to
static CellActorPosition sPocketTabPosition[] = { { 0, 80 }, { 0, 80 }, { 0, 80 }, { 0, 80 }, { 0, 80 }, { 0, 80 } };

// Creates the pocket tabs, left of where they slide in to
void ItemMenuDisplay_CreatePocketTabs(ItemMenuWork *work) {
    CellActorSetup setup;
    u32 i;

    for (i = 0; i < NELEMS(work->pocketTabs); i++) {
        setup.priority = sPocketTabPriorities[i];
        setup.bgPriority = 1;
        setup.x = sPocketTabPosition[i].x - 16;
        setup.y = sPocketTabPosition[i].y;
        setup.sequence = sPocketTabSequences[i][ITEM_MENU_TAB_UNSELECTED];
        work->pocketTabs[i] = CellActor_Create(work->actorUnit, work->pocketTabCharacter, work->pocketTabPlt,
                                               work->pocketTabCel, &setup, CELL_ACTOR_SURFACE_MAIN, work->heapId);
        CellActor_SetAutoAnim(work->pocketTabs[i], TRUE);
    }
}

// Shows the pocket's tab as picked
void ItemMenuDisplay_SetPocketTab(ItemMenuWork *work, u32 pocket) {
    u32 i;

    for (i = 0; i < NELEMS(work->pocketTabs); i++) {
        if (i == pocket) {
            CellActor_SetSequence(work->pocketTabs[i], sPocketTabSequences[i][ITEM_MENU_TAB_SELECTED]);
        } else {
            CellActor_SetSequence(work->pocketTabs[i], sPocketTabSequences[i][ITEM_MENU_TAB_UNSELECTED]);
        }
    }
}

void ItemMenuDisplay_ClearMessageWindow(ItemMenuWork *work) {
    BmpWindow_ClearFrame(work->messageWindow.window, WINDOW_FRAME_TRANSFER_VBLANK);
}

// Opens the item menu with the messages of its entries
void ItemMenuDisplay_OpenItemMenu(ItemMenuWork *work, u32 *messageIds, s32 count) {
    AppTaskMenuInit init;
    int i;

    init.heapId = work->heapId;
    init.itemCount = count;
    init.items = work->menuItems;
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    init.y = 24;
    init.width = 14;
    init.height = 3;
    for (i = 0; i < count; i++) {
        work->menuItems[i].str = GFL_StringBufCreate(100, work->heapId);
        GFL_MessageDataLoadStringBuffer(work->messageData, messageIds[i], work->menuItems[i].str);
        work->menuItems[i].color = ITEM_MENU_MENU_COLOR;
        work->menuItems[i].type = 0;
    }
    work->menuItems[i - 1].type = APP_TASKMENU_ITEM_RETURN;
    work->taskMenu = AppTaskMenu_Create(&init, work->taskMenuResource);
    for (i = 0; i < count; i++) {
        GFL_StringBufFree(work->menuItems[i].str);
    }
    ItemMenuDisplay_SetButtonsActive(work, FALSE);
}

// Opens the sort menu with the messages of its entries
void ItemMenuDisplay_OpenSortMenu(ItemMenuWork *work, u32 *messageIds, s32 count) {
    AppTaskMenuInit init;
    int i;

    init.heapId = work->heapId;
    init.itemCount = count;
    init.items = work->menuItems;
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    init.y = 24;
    init.width = 14;
    init.height = 3;
    for (i = 0; i < count; i++) {
        work->menuItems[i].str = GFL_StringBufCreate(100, work->heapId);
        GFL_MessageDataLoadStringBuffer(work->messageData, messageIds[i], work->menuItems[i].str);
        work->menuItems[i].color = ITEM_MENU_MENU_COLOR;
        work->menuItems[i].type = 0;
    }
    work->menuItems[i - 1].type = APP_TASKMENU_ITEM_RETURN;
    work->taskMenu = AppTaskMenu_Create(&init, work->taskMenuResource);
    for (i = 0; i < count; i++) {
        GFL_StringBufFree(work->menuItems[i].str);
    }
    ItemMenuDisplay_SetButtonsActive(work, FALSE);
}

// Opens the Free Space's filter menu
void ItemMenuDisplay_OpenFilterMenu(ItemMenuWork *work, u8 count) {
    AppTaskMenuInit init;
    u32 action;
    s32 i;

    init.heapId = work->heapId;
    init.itemCount = count;
    init.items = work->menuItems;
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    init.y = 24;
    init.width = 14;
    init.height = 3;
    for (i = 0; i < count; i++) {
        action = work->freeSpaceMenuActions[i];
        if (action == ITEM_MENU_FILTER_ACTION_ALL) {
            work->menuItems[i].str = GFL_StringBufCreate(100, work->heapId);
            GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_All, work->menuItems[i].str);
            work->menuItems[i].color = ITEM_MENU_MENU_COLOR;
            work->menuItems[i].type = 0;
        } else if (action == ITEM_MENU_FILTER_ACTION_CANCEL) {
            work->menuItems[i].str = GFL_StringBufCreate(100, work->heapId);
            GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Cancel, work->menuItems[i].str);
            work->menuItems[i].color = ITEM_MENU_MENU_COLOR;
            work->menuItems[i].type = APP_TASKMENU_ITEM_RETURN;
        } else {
            work->menuItems[i].str = GFL_StringBufCreate(100, work->heapId);
            GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Empty_100, work->stringBuffer);
            loadBagPocketNameToStringBuffer(work->wordSet, 0, action);
            GFL_WordSetFormatStringBuffer(work->wordSet, work->menuItems[i].str, work->stringBuffer);
            work->menuItems[i].color = ITEM_MENU_MENU_COLOR;
            work->menuItems[i].type = 0;
        }
    }
    work->taskMenu = AppTaskMenu_Create(&init, work->taskMenuResource);
    for (i = 0; i < count; i++) {
        GFL_StringBufFree(work->menuItems[i].str);
    }
    ItemMenuDisplay_SetButtonsActive(work, FALSE);
}

// Loads the lower screen's frame for a pocket
void ItemMenuDisplay_LoadPocketFrame(ItemMenuWork *work, u32 pocket) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_ITEMMENU, work->heapId);

    if (pocket == BAG_POCKET_FREE_SPACE) {
        GFL_G2DIOLoadNSCRAsync(arc, 24, 5, 0, CHAR_POSITION(work->bg5Chars), 0, FALSE, work->heapId);
    } else {
        GFL_G2DIOLoadNSCRAsync(arc, 23, 5, 0, CHAR_POSITION(work->bg5Chars), 0, FALSE, work->heapId);
    }
    GFL_ArcToolFree(arc);
}

// Draws a TM's move data
static void ItemMenuDisplay_DrawTMInfo(ItemMenuWork *work, u32 move) {
    PrintWindow *window = &work->tmInfoWindow;
    u8 pp;
    s32 power;
    s32 accuracy;

    CellActor_SetVisible(work->categoryIcons[PML_MoveGetCategory(move)], TRUE);
    CellActor_SetVisible(work->typeIcons[PML_MoveGetType(move)], TRUE);
    pp = PML_MoveGetMaxPP(move, 0);
    power = PML_MoveGetParam(move, MOVE_PARAM_POWER);
    accuracy = PML_MoveGetParam(move, MOVE_PARAM_ACCURACY);
    GFL_BitmapFillArea(BmpWindow_GetBitmap(window->window), 176, 0, 32, 40, 0);
    GFL_BitmapFillArea(BmpWindow_GetBitmap(window->window), 232, 0, 24, 24, 0);
    if (power <= 1) {
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Empty_15, work->stringBuffer);
        ItemMenuDisplay_Print(work, window, work->stringBuffer, 176, 4, ITEM_MENU_TEXT_COLOR);
    } else {
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Empty_63, work->stringBuffer);
        WordSetNumber(work->wordSet, 0, power, 3, 0, TRUE);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
        ItemMenuDisplay_Print(work, window, work->expandBuf, 176, 4, ITEM_MENU_TEXT_COLOR);
    }
    if (accuracy == 0 || PML_MoveIsAlwaysHit(move) == TRUE) {
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Empty_15, work->stringBuffer);
        ItemMenuDisplay_Print(work, window, work->stringBuffer, 176, 24, ITEM_MENU_TEXT_COLOR);
    } else {
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Empty_63, work->stringBuffer);
        WordSetNumber(work->wordSet, 0, accuracy, 3, 0, TRUE);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
        ItemMenuDisplay_Print(work, window, work->expandBuf, 176, 24, ITEM_MENU_TEXT_COLOR);
    }
    GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Empty_62, work->stringBuffer);
    WordSetNumber(work->wordSet, 0, pp, 2, 0, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
    ItemMenuDisplay_Print(work, window, work->expandBuf, 232, 4, ITEM_MENU_TEXT_COLOR);
    ItemMenuDisplay_TransferScreen(window);
}

// Shows the message in expandBuf, printed a character at a time if stream is TRUE
void ItemMenuDisplay_ShowMessage(ItemMenuWork *work, BOOL stream) {
    PrintWindow *window;
    if (work->messageWindow.window == NULL) {
        work->messageWindow.window = BmpWindow_CreateDynamic(3, 1, 1, 30, 4, 12, TRUE);
    }
    window = &work->messageWindow;
    GFL_BitmapFill(BmpWindow_GetBitmap(window->window), 15);
    BmpWindow_FlushChar(window->window);
    if (stream == TRUE) {
        work->printStream = PrintStream_Create(window->window, 0, 0, work->expandBuf, work->font,
                                               TextSpeed_GetCurrentWait(), work->tcbManager, 2, work->heapId, 15);
    } else {
        ItemMenuDisplay_Print(work, window, work->expandBuf, 0, 0, PRINT_COLOR(1, 2, 15));
    }
    BmpWindow_DrawFrame(window->window, WINDOW_FRAME_TRANSFER_VBLANK, work->cursorImageChars, 13);
    ItemMenuDisplay_TransferScreen(window);
}

void ItemMenuDisplay_ShowMessageNow(ItemMenuWork *work) {
    ItemMenuDisplay_ShowMessage(work, FALSE);
}

// Says what the player does with the item
void ItemMenuDisplay_SetItemMenuMessage(ItemMenuWork *work, u32 item) {
    GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Selected, work->stringBuffer);
    ItemMenu_SetItemName(work, 0, item);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
}

// Whether the message is printed and read
BOOL ItemMenuDisplay_IsMessageDone(ItemMenuWork *work) {
    if (work->printStream != NULL) {
        u32 state = PrintStream_GetState(work->printStream);

        KeyCursor_Update(work->keyCursor, work->printStream, work->messageWindow.window);
        switch (state) {
        case PRINT_STREAM_DONE:
            PrintStream_Delete(work->printStream);
            work->printStream = NULL;
            work->streamResumed = FALSE;
            break;
        case PRINT_STREAM_PAUSED:
            if (work->streamResumed == FALSE &&
                ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
                GFL_SoundSEPlay(SEQ_SE_MESSAGE);
                PrintStream_Continue(work->printStream);
                work->streamResumed = TRUE;
            }
            break;
        case PRINT_STREAM_RUNNING:
            if ((GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchHeld()) {
                PrintStream_SkipWait(work->printStream, 0);
            }
            work->streamResumed = FALSE;
            break;
        }
        return FALSE;
    }
    return TRUE;
}

void ItemMenuDisplay_CreatePocketWindows(ItemMenuWork *work) {
    work->pocketNameWindow.window = BmpWindow_CreateDynamic(2, 3, 21, 12, 3, 12, TRUE);
    work->moneyWindow.window = BmpWindow_CreateDynamic(2, 1, 21, 8, 3, 12, TRUE);
    work->moneyValueWindow.window = BmpWindow_CreateDynamic(2, 9, 21, 9, 3, 12, TRUE);
    ItemMenuDisplay_DrawPocketName(work, work->pocket);
    ItemMenuDisplay_SetPocketTab(work, work->pocket);
}

void ItemMenuDisplay_FreePocketWindows(ItemMenuWork *work) {
    BmpWindow_Free(work->pocketNameWindow.window);
    BmpWindow_Free(work->moneyValueWindow.window);
    BmpWindow_Free(work->moneyWindow.window);
}

// Draws the pocket's name
void ItemMenuDisplay_DrawPocketName(ItemMenuWork *work, u32 pocket) {
    u32 x;

    GFL_BitmapFill(BmpWindow_GetBitmap(work->pocketNameWindow.window), 0);
    GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Empty_100, work->stringBuffer);
    loadBagPocketNameToStringBuffer(work->wordSet, 0, pocket);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
    x = (96 - GFL_FontGetBlockWidth(work->expandBuf, work->font, 0)) / 2;
    ItemMenuDisplay_Print(work, &work->pocketNameWindow, work->expandBuf, x, 4, ITEM_MENU_TITLE_COLOR);
    ItemMenuDisplay_TransferScreen(&work->pocketNameWindow);
}

// Draws the player's money
void ItemMenuDisplay_DrawMoney(ItemMenuWork *work) {
    GFL_BitmapFill(BmpWindow_GetBitmap(work->moneyValueWindow.window), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->moneyWindow.window), 0);
    GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Money, work->stringBuffer);
    ItemMenuDisplay_Print(work, &work->moneyWindow, work->stringBuffer, 0, 4, ITEM_MENU_TITLE_COLOR);
    ItemMenuDisplay_TransferScreen(&work->moneyWindow);
    GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Empty_54, work->stringBuffer);
    WordSetNumber(work->wordSet, 0, getCash(getTrainerCardDataBlkAddress(work->gameData)), 7, 1, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
    ItemMenuDisplay_Print(work, &work->moneyValueWindow, work->expandBuf, 0, 4, ITEM_MENU_TITLE_COLOR);
    ItemMenuDisplay_TransferScreen(&work->moneyValueWindow);
}

// Shows the money in place of the pocket's name and arrows
void ItemMenuDisplay_ShowMoney(ItemMenuWork *work) {
    CellActor_SetVisible(work->buttons[ITEM_MENU_BUTTON_POCKET_LEFT], FALSE);
    CellActor_SetVisible(work->buttons[ITEM_MENU_BUTTON_POCKET_RIGHT], FALSE);
    BmpWindow_ClearScreen(work->pocketNameWindow.window);
    ItemMenuDisplay_DrawMoney(work);
}

// Shows the pocket's name and arrows again
void ItemMenuDisplay_HideMoney(ItemMenuWork *work) {
    CellActor_SetVisible(work->buttons[ITEM_MENU_BUTTON_POCKET_LEFT], TRUE);
    CellActor_SetVisible(work->buttons[ITEM_MENU_BUTTON_POCKET_RIGHT], TRUE);
    BmpWindow_ClearScreen(work->moneyValueWindow.window);
    BmpWindow_ClearScreen(work->moneyWindow.window);
    ItemMenuDisplay_DrawPocketName(work, work->pocket);
}

// Opens the yes and no menu
void ItemMenuDisplay_OpenYesNoMenu(ItemMenuWork *work) {
    AppTaskMenuInit init;

    init.heapId = work->heapId;
    init.itemCount = 2;
    init.items = work->menuItems;
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    init.y = 12;
    init.width = 8;
    init.height = 3;
    work->menuItems[0].str = GFL_StringBufCreate(100, work->heapId);
    GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Yes, work->menuItems[0].str);
    work->menuItems[0].color = ITEM_MENU_MENU_COLOR;
    work->menuItems[0].type = 0;
    work->menuItems[1].str = GFL_StringBufCreate(100, work->heapId);
    GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_No_2, work->menuItems[1].str);
    work->menuItems[1].color = ITEM_MENU_MENU_COLOR;
    work->menuItems[1].type = 0;
    work->taskMenu = AppTaskMenu_Create(&init, work->taskMenuResource);
    GFL_StringBufFree(work->menuItems[0].str);
    GFL_StringBufFree(work->menuItems[1].str);
    ItemMenuDisplay_SetBackButtonActive(work, FALSE);
    ItemMenuDisplay_SetButtonsActive(work, FALSE);
}

void ItemMenuDisplay_CloseMenu(ItemMenuWork *work) {
    AppTaskMenu_Free(work->taskMenu);
    work->taskMenu = NULL;
}

// Draws the quantity picker's frame
void ItemMenuDisplay_DrawQuantityFrame(ItemMenuWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_ITEMMENU, work->heapId);
    void *file = GFL_ArcToolReadHeapNewLZ(arc, 35, FALSE, work->heapId);
    NNSG2dScreenData *screen;
    s32 i = 0;

    if (NNS_G2dGetUnpackedScreenData(file, &screen)) {
        u16 *tiles = (u16 *)screen->rawData;
        s32 count = (screen->screenWidth / 8) * (screen->screenHeight / 8);

        for (; i < count; i++) {
            tiles[i] += (u16)work->bg3Chars | (3 << 12);
        }
        GFL_BGSystemLoadScriptAreaAll(3, screen->rawData, 16, 12, screen->screenWidth / 8, screen->screenHeight / 8);
        GFL_BGSystemQueueScriptLoad(3);
    }
    GFL_HeapFree(file);
    GFL_ArcToolFree(arc);
}

// Draws the quantity, and the price when selling
void ItemMenuDisplay_DrawQuantity(ItemMenuWork *work, s32 quantity) {
    GFL_BitmapFill(BmpWindow_GetBitmap(work->quantityWindow.window), 5);
    GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_X, work->stringBuffer);
    WordSetNumber(work->wordSet, 0, quantity, 3, 0, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
    ItemMenuDisplay_Print(work, &work->quantityWindow, work->expandBuf, 0, 0, PRINT_COLOR(15, 14, 5));
    ItemMenuDisplay_TransferScreen(&work->quantityWindow);
    if (work->quantityMode == ITEM_MENU_QUANTITY_SELL) {
        PrintWindow *window = &work->priceWindow;
        s32 price = ItemMenu_GetSellPrice(work->item, work->quantity, work->heapId);
        GFL_BitmapFill(BmpWindow_GetBitmap(window->window), 5);
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Empty_56, work->stringBuffer);
        WordSetNumber(work->wordSet, 0, price, 7, 0, TRUE);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
        ItemMenuDisplay_Print(work, window, work->expandBuf, 0, 0, PRINT_COLOR(15, 14, 5));
        ItemMenuDisplay_TransferScreen(window);
    }
}

// The Y button shortcut of a pocket
u32 ItemMenuDisplay_GetPocketShortcut(s32 pocket) {
    switch (pocket) {
    case BAG_POCKET_ITEMS:
        return SHORTCUT_BAG_ITEMS;
    case BAG_POCKET_BERRIES:
        return SHORTCUT_BAG_BERRIES;
    case BAG_POCKET_MEDICINE:
        return SHORTCUT_BAG_MEDICINE;
    case BAG_POCKET_TMS_HMS:
        return SHORTCUT_BAG_TMS_HMS;
    case BAG_POCKET_KEY_ITEMS:
        return SHORTCUT_BAG_KEY_ITEMS;
    case BAG_POCKET_FREE_SPACE:
        return SHORTCUT_BAG_FREE_SPACE;
    }
}

// Sets the palette of the row under the list's cursor
void ItemMenuDisplay_SetListCursorPalette(ItemMenuWork *work, u32 palette) {
    CellActorPosition cursorPos;
    CellActorPosition rowPosition;
    u32 i;

    CellActor_GetSurfacePosition(work->listCursor, &cursorPos, CELL_ACTOR_SURFACE_MAIN);
    for (i = 0; i < ITEM_MENU_ROW_OBJS; i++) {
        CellActor_GetSurfacePosition(work->rowNames[i], &rowPosition, CELL_ACTOR_SURFACE_MAIN);
        if (rowPosition.y == cursorPos.y) {
            break;
        }
    }
    CellActor_SetPalette(work->rowNames[i], (u8)palette, 0);
}

// Lights the lower screen up for the list, or dims it behind a menu
void ItemMenuDisplay_SetButtonsActive(ItemMenuWork *work, BOOL active) {
    BOOL registered;

    if (work->buttonsActive == active) {
        return;
    }
    work->buttonsActive = active;
    registered = GameData_IsShortcutRegistered(work->gameData, ItemMenuDisplay_GetPocketShortcut(work->pocket));
    if (active == TRUE) {
        PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_OBJ, 0x47cf, 0, 0, 0, 0,
                              GFL_VBlankGetTCBManager());
        PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_BG, 1, 0, 0, 0, 0, GFL_VBlankGetTCBManager());
        G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2, 0);
        ItemMenuDisplay_UpdateSortButton(work);
        CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_POCKET_LEFT], ITEM_MENU_TOUCHBAR_ANIM_POCKET_LEFT);
        CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_POCKET_RIGHT], ITEM_MENU_TOUCHBAR_ANIM_POCKET_RIGHT);
        CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_CLOSE], ITEM_MENU_TOUCHBAR_ANIM_CLOSE);
        if (registered == TRUE) {
            CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_REGISTER], ITEM_MENU_TOUCHBAR_ANIM_REGISTER_ON);
        } else {
            CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_REGISTER], ITEM_MENU_TOUCHBAR_ANIM_REGISTER_OFF);
        }
        ItemMenuDisplay_SetBackButtonActive(work, TRUE);
    } else {
        PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_VRAM_MAIN_OBJ, 0, 0x200);
        PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_OBJ, 0x47cf, 0, 8, 8, 0,
                              GFL_VBlankGetTCBManager());
        PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_BG, 1, 0, 8, 8, 0, GFL_VBlankGetTCBManager());
        if (work->mode == BAG_MODE_SELL && CellActor_IsVisible(work->buttons[ITEM_MENU_BUTTON_POCKET_LEFT]) == FALSE) {
            G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1, -8);
        } else {
            G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2, -8);
        }
        CellActor_SetSequence(work->sortButton, ITEM_MENU_SORT_ANIM_DISABLED);
        CellActor_SetSequence(work->filterButton, ITEM_MENU_FILTER_ANIM_DISABLED);
        CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_POCKET_LEFT],
                              ITEM_MENU_TOUCHBAR_ANIM_POCKET_LEFT_DISABLED);
        CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_POCKET_RIGHT],
                              ITEM_MENU_TOUCHBAR_ANIM_POCKET_RIGHT_DISABLED);
        CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_CLOSE], ITEM_MENU_TOUCHBAR_ANIM_CLOSE_DISABLED);
        if (registered == TRUE) {
            CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_REGISTER],
                                  ITEM_MENU_TOUCHBAR_ANIM_REGISTER_ON_DISABLED);
        } else {
            CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_REGISTER],
                                  ITEM_MENU_TOUCHBAR_ANIM_REGISTER_OFF_DISABLED);
        }
    }
}

// Lights the back button up, or dims it
void ItemMenuDisplay_SetBackButtonActive(ItemMenuWork *work, BOOL active) {
    if (active == TRUE) {
        CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_BACK], ITEM_MENU_TOUCHBAR_ANIM_BACK);
    } else {
        CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_BACK], ITEM_MENU_TOUCHBAR_ANIM_BACK_DISABLED);
    }
}

// Shows the sort button, or the Free Space's filter button
void ItemMenuDisplay_UpdateSortButton(ItemMenuWork *work) {
    if (work->pocket != BAG_POCKET_FREE_SPACE) {
        CellActor_SetVisible(work->sortButton, TRUE);
        CellActor_SetVisible(work->filterButton, FALSE);
        if (ItemMenu_GetItemCount(work) <= 1) {
            CellActor_SetSequence(work->sortButton, ITEM_MENU_SORT_ANIM_DISABLED);
        } else {
            CellActor_SetSequence(work->sortButton, ITEM_MENU_SORT_ANIM_READY);
        }
    } else {
        CellActor_SetVisible(work->filterButton, TRUE);
        CellActor_SetVisible(work->sortButton, FALSE);
        if (ItemMenu_CountFilterActions(work) > 2) {
            CellActor_SetSequence(work->filterButton, ITEM_MENU_FILTER_ANIM_READY);
        } else {
            CellActor_SetSequence(work->filterButton, ITEM_MENU_FILTER_ANIM_DISABLED);
        }
    }
}

// Lights the buttons up, or dims them while an item is moved
void ItemMenuDisplay_SetMoveButtons(ItemMenuWork *work, BOOL active) {
    BOOL registered = GameData_IsShortcutRegistered(work->gameData, ItemMenuDisplay_GetPocketShortcut(work->pocket));

    if (active == TRUE) {
        ItemMenuDisplay_UpdateSortButton(work);
        CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_POCKET_LEFT], ITEM_MENU_TOUCHBAR_ANIM_POCKET_LEFT);
        CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_POCKET_RIGHT], ITEM_MENU_TOUCHBAR_ANIM_POCKET_RIGHT);
        CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_CLOSE], ITEM_MENU_TOUCHBAR_ANIM_CLOSE);
        if (registered == TRUE) {
            CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_REGISTER], ITEM_MENU_TOUCHBAR_ANIM_REGISTER_ON);
        } else {
            CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_REGISTER], ITEM_MENU_TOUCHBAR_ANIM_REGISTER_OFF);
        }
    } else {
        CellActor_SetSequence(work->sortButton, ITEM_MENU_SORT_ANIM_DISABLED);
        CellActor_SetSequence(work->filterButton, ITEM_MENU_FILTER_ANIM_DISABLED);
        CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_POCKET_LEFT],
                              ITEM_MENU_TOUCHBAR_ANIM_POCKET_LEFT_DISABLED);
        CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_POCKET_RIGHT],
                              ITEM_MENU_TOUCHBAR_ANIM_POCKET_RIGHT_DISABLED);
        CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_CLOSE], ITEM_MENU_TOUCHBAR_ANIM_CLOSE_DISABLED);
        if (registered == TRUE) {
            CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_REGISTER],
                                  ITEM_MENU_TOUCHBAR_ANIM_REGISTER_ON_DISABLED);
        } else {
            CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_REGISTER],
                                  ITEM_MENU_TOUCHBAR_ANIM_REGISTER_OFF_DISABLED);
        }
    }
}

// Slides the pocket tabs in. Returns whether they are still moving
BOOL ItemMenuDisplay_SlidePocketTabs(ItemMenuWork *work) {
    CellActorPosition pos;
    u32 i;

    for (i = 0; i < NELEMS(work->pocketTabs); i++) {
        CellActor_GetSurfacePosition(work->pocketTabs[i], &pos, 0xffff);
        if (pos.x == sPocketTabPosition[i].x) {
            return FALSE;
        }
        pos.x += 4;
        CellActor_SetSurfacePosition(work->pocketTabs[i], &pos, 0xffff);
    }
    return TRUE;
}

static void ItemMenuDisplay_Print(ItemMenuWork *work, PrintWindow *window, StringBuf *stringBuffer, u16 x, s16 y,
                                  u16 color) {
    PrintWindow_Print(window, work->printQueue, x, y, stringBuffer, work->font, color);
}

static void ItemMenuDisplay_TransferScreen(PrintWindow *window) {
    BmpWindow_FlushMap(window->window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window->window));
}

// Prints the queue's text and sends the windows that are done to VRAM
void ItemMenuDisplay_FlushWindows(ItemMenuWork *work) {
    PrintQueue_Main(work->printQueue);
    PrintWindow_Flush(&work->tmInfoWindow, work->printQueue);
    PrintWindow_Flush(&work->pocketLabelWindow, work->printQueue);
    PrintWindow_Flush(&work->itemNameWindow, work->printQueue);
    PrintWindow_Flush(&work->countWindow, work->printQueue);
    PrintWindow_Flush(&work->descWindow, work->printQueue);
    PrintWindow_Flush(&work->quantityWindow, work->printQueue);
    PrintWindow_Flush(&work->moneyWindow, work->printQueue);
    PrintWindow_Flush(&work->moneyValueWindow, work->printQueue);
    PrintWindow_Flush(&work->priceWindow, work->printQueue);
    PrintWindow_Flush(&work->menuTitleWindow, work->printQueue);
    PrintWindow_Flush(&work->messageWindow, work->printQueue);
    PrintWindow_Flush(&work->pocketNameWindow, work->printQueue);
}

// Whether a pocket's items show their count
static BOOL ItemMenuDisplay_ShowsCount(u8 pocket) {
    BOOL showCount[] = { TRUE, TRUE, FALSE, TRUE, FALSE, TRUE };

    return showCount[pocket];
}
