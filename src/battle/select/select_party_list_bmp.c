#include "types.h"
#include "battle/select/select_app_tool.h"
#include "battle/select/select_party_list_bmp.h"
#include "battle/select/select_party_list_main.h"
#include "constants/arc.h"
#include "constants/battle.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/text_banks.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_item.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_pokemon_party.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_hp_gauge.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_string_tool.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_word_set.h"

// The battle party list's windows and text (overlay 287). The ROM doesn't name this file: b_plist_bmp.c is a guess
// after the ROM's b_plist_main.c and b_plist_anm.c and the b_plist_bmp.c of Diamond and Pearl.

#define BATTLE_PARTY_LIST_TEXT_CENTER_X 0xffff

#define BATTLE_PARTY_LIST_COLOR_WHITE PRINT_COLOR(15, 14, 0)
#define BATTLE_PARTY_LIST_COLOR_BLACK PRINT_COLOR(1, 2, 0)
#define BATTLE_PARTY_LIST_COLOR_STAT PRINT_COLOR(8, 9, 0)
#define BATTLE_PARTY_LIST_COLOR_MALE PRINT_COLOR(10, 11, 0)
#define BATTLE_PARTY_LIST_COLOR_FEMALE PRINT_COLOR(12, 13, 0)

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} BattlePartyListWindowData;

static void BattlePartyListBmp_ToggleDummyWindow(BattlePartyListWork *work);
static void BattlePartyListBmp_FreeDummyWindow(BattlePartyListWork *work);
static void BattlePartyListBmp_ClearPageWindows(BattlePartyListWork *work);
static void BattlePartyListBmp_PrintName(BattlePartyListWork *work, u32 windowIdx, u16 pos, u8 x, u8 y);
static void BattlePartyListBmp_PrintLevel(BattlePartyListWork *work, u32 windowIdx, u8 pos, u8 x, u8 y);
static void BattlePartyListBmp_PrintHP(BattlePartyListWork *work, u32 windowIdx, u8 pos, u8 x, u8 y);
static void BattlePartyListBmp_DrawHPBar(BattlePartyListWork *work, u32 windowIdx, u8 pos, u8 x, u8 y);
static void BattlePartyListBmp_PrintAbility(BattlePartyListWork *work, u32 windowIdx, u8 pos);
static void BattlePartyListBmp_PrintItem(BattlePartyListWork *work, u32 windowIdx, u8 pos);
static void BattlePartyListBmp_PrintMoveName(BattlePartyListWork *work, u32 move, u32 windowIdx, u32 messageId, u16 x,
                                             s16 y, u32 color);
static void BattlePartyListBmp_PrintTypeLabel(BattlePartyListWork *work, u32 windowIdx, u8 x, u8 y);
static void BattlePartyListBmp_PrintInfo(BattlePartyListWork *work, u32 messageId);
static void BattlePartyListBmp_PrintButtonLabel(BattlePartyListWork *work, u32 windowIdx, u32 messageId);
static void BattlePartyListBmp_PrintLevelExp(BattlePartyListWork *work, u8 pos);
static void BattlePartyListBmp_PrintAttack(BattlePartyListWork *work, u8 pos);
static void BattlePartyListBmp_PrintDefense(BattlePartyListWork *work, u8 pos);
static void BattlePartyListBmp_PrintSpeed(BattlePartyListWork *work, u8 pos);
static void BattlePartyListBmp_PrintSpecialAttack(BattlePartyListWork *work, u8 pos);
static void BattlePartyListBmp_PrintSpecialDefense(BattlePartyListWork *work, u8 pos);
static void BattlePartyListBmp_PrintStatusHP(BattlePartyListWork *work, u8 pos);
static void BattlePartyListBmp_PrintAbilityInfo(BattlePartyListWork *work, u8 pos);
static void BattlePartyListBmp_PrintAccuracyLabel(BattlePartyListWork *work, u32 windowIdx);
static void BattlePartyListBmp_PrintAccuracy(BattlePartyListWork *work, u32 windowIdx, u32 value);
static void BattlePartyListBmp_PrintPowerLabel(BattlePartyListWork *work, u32 windowIdx);
static void BattlePartyListBmp_PrintPower(BattlePartyListWork *work, u32 windowIdx, u32 value);
static void BattlePartyListBmp_PrintMoveInfo(BattlePartyListWork *work, u32 windowIdx, u32 messageId);
static void BattlePartyListBmp_PrintCategoryLabel(BattlePartyListWork *work, u32 windowIdx);
static void BattlePartyListBmp_PrintCategory(BattlePartyListWork *work, u32 windowIdx, u32 category);
static void BattlePartyListBmp_PrintMovePP(BattlePartyListWork *work, u32 windowIdx, u32 pp, u32 maxPp);
static void BattlePartyListBmp_PrintForgetButton(BattlePartyListWork *work, u32 windowIdx);
static void BattlePartyListBmp_PrintPlatePP(BattlePartyListWork *work, BattlePartyListMove *move, u32 windowIdx);
static void BattlePartyListBmp_PrintPlateHP(BattlePartyListWork *work, u8 pos);
static void BattlePartyListBmp_PrintPlateLevel(BattlePartyListWork *work, u8 pos);
static void BattlePartyListBmp_PrintCenteredName(BattlePartyListWork *work, u8 pos);
static void BattlePartyListBmp_StartMessageStream(BattlePartyListWork *work);
static void BattlePartyListBmp_DrawPartyPage(BattlePartyListWork *work);
static void BattlePartyListBmp_DrawSelectPage(BattlePartyListWork *work);
static void BattlePartyListBmp_DrawMovesPage(BattlePartyListWork *work);
static void BattlePartyListBmp_DrawStatusPage(BattlePartyListWork *work);
static void BattlePartyListBmp_DrawMoveInfoPage(BattlePartyListWork *work);
static void BattlePartyListBmp_DrawForgetPage(BattlePartyListWork *work);
static void BattlePartyListBmp_DrawForgetInfoPage(BattlePartyListWork *work);
static void BattlePartyListBmp_DrawPPRestorePage(BattlePartyListWork *work);

static const u8 sBattlePartyListSelectedPageFlushOrder[] = { 0, 1, 2, 3, 0xff };
static const u8 sBattlePartyListPPRestorePageFlushOrder[] = { 0, 1, 2, 3, 4, 0xff };
// Declared in this order for MWCC's sort to lay the two out in the ROM's order
static const u8 sBattlePartyListMovesPageFlushOrder[] = { 0, 1, 2, 3, 4, 5, 0xff };
static const u8 sBattlePartyListPartyPageFlushOrder[] = { 0, 1, 2, 3, 4, 5, 0xff };
static const u8 sBattlePartyListForgetPageFlushOrder[] = { 0, 1, 2, 3, 4, 5, 0xff };

static const BattlePartyListWindowData sBattlePartyListMessageWindowLayouts[2] = {
    { 4, 2, 21, 22, 2, 13 },
    { 4, 2, 19, 27, 4, 13 },
};

static const u8 sBattlePartyListMoveInfoPageFlushOrder[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 0xff };
static const u8 sBattlePartyListConfirmForgetPageFlushOrder[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 0xff };
static const u32 sBattlePartyListMoveNameMessageIDs[] = { 0x47, 0x4a, 0x4d, 0x50, 0x53 };
static const u8 sBattlePartyListSummaryPageFlushOrder[] = { 0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10,  11,
                                                            12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 0xff };
static const u32 sBattlePartyListPokemonNameMessageIDs[] = { 0, 1, 2, 3, 4, 5 };

static const BattlePartyListWindowData sBattlePartyListSelectedPageWindowLayouts[4] = {
    { 5, 10, 4, 12, 3, 9 },
    { 5, 11, 12, 10, 3, 9 },
    { 5, 1, 20, 11, 3, 9 },
    { 5, 14, 20, 11, 3, 9 },
};

static const BattlePartyListWindowData sBattlePartyListPPRestorePageWindowLayouts[5] = {
    { 5, 5, 1, 9, 2, 9 },   { 5, 1, 6, 14, 5, 9 },   { 5, 17, 6, 14, 5, 9 },
    { 5, 1, 12, 14, 5, 9 }, { 5, 17, 12, 14, 5, 9 },
};

static const BattlePartyListWindowData sBattlePartyListForgetPageWindowLayouts[6] = {
    { 5, 5, 1, 9, 2, 9 },   { 5, 1, 6, 14, 5, 9 },   { 5, 17, 6, 14, 5, 9 },
    { 5, 1, 12, 14, 5, 9 }, { 5, 17, 12, 14, 5, 9 }, { 5, 9, 18, 14, 5, 9 },
};

static const BattlePartyListWindowData sBattlePartyListPartyPageWindowLayouts[6] = {
    { 5, 0, 0, 15, 5, 9 },  { 5, 16, 1, 15, 5, 9 }, { 5, 0, 6, 15, 5, 9 },
    { 5, 16, 7, 15, 5, 9 }, { 5, 0, 12, 15, 5, 9 }, { 5, 16, 13, 15, 5, 9 },
};

static const BattlePartyListWindowData sBattlePartyListMovesPageWindowLayouts[6] = {
    { 5, 5, 1, 9, 2, 9 },   { 5, 1, 6, 14, 5, 9 },   { 5, 17, 6, 14, 5, 9 },
    { 5, 1, 12, 14, 5, 9 }, { 5, 17, 12, 14, 5, 9 }, { 5, 13, 20, 11, 3, 9 },
};

static const BattlePartyListWindowData sBattlePartyListMoveInfoPageWindowLayouts[11] = {
    { 5, 4, 4, 11, 2, 9 },  { 5, 23, 4, 5, 2, 9 }, { 5, 25, 9, 3, 2, 9 }, { 5, 25, 7, 3, 2, 9 },
    { 5, 1, 12, 30, 6, 9 }, { 5, 6, 9, 8, 2, 9 },  { 5, 5, 1, 9, 2, 9 },  { 5, 20, 4, 2, 2, 9 },
    { 5, 16, 9, 8, 2, 9 },  { 5, 16, 7, 8, 2, 9 }, { 5, 4, 7, 9, 2, 9 },
};

static const BattlePartyListWindowData sBattlePartyListConfirmForgetPageWindowLayouts[12] = {
    { 5, 5, 1, 9, 2, 9 },   { 5, 4, 4, 11, 2, 9 }, { 5, 20, 4, 2, 2, 9 }, { 5, 23, 4, 5, 2, 9 },
    { 5, 16, 9, 8, 2, 9 },  { 5, 16, 7, 8, 2, 9 }, { 5, 25, 9, 3, 2, 9 }, { 5, 25, 7, 3, 2, 9 },
    { 5, 1, 12, 30, 6, 9 }, { 5, 4, 7, 9, 2, 9 },  { 5, 6, 9, 8, 2, 9 },  { 5, 7, 20, 12, 3, 9 },
};

static const BattlePartyListWindowData sBattlePartyListSummaryPageWindowLayouts[22] = {
    { 5, 5, 1, 9, 2, 9 },   { 5, 1, 9, 11, 2, 9 },   { 5, 2, 11, 18, 4, 9 }, { 5, 4, 16, 12, 2, 9 },
    { 5, 24, 4, 7, 2, 9 },  { 5, 28, 7, 3, 2, 9 },   { 5, 28, 9, 3, 2, 9 },  { 5, 28, 15, 3, 2, 9 },
    { 5, 28, 11, 3, 2, 9 }, { 5, 28, 13, 3, 2, 9 },  { 5, 25, 6, 6, 1, 9 },  { 5, 5, 4, 3, 2, 9 },
    { 5, 13, 6, 6, 2, 9 },  { 5, 21, 4, 2, 2, 9 },   { 5, 21, 7, 6, 2, 9 },  { 5, 21, 9, 6, 2, 9 },
    { 5, 21, 15, 6, 2, 9 }, { 5, 21, 11, 6, 2, 9 },  { 5, 21, 13, 6, 2, 9 }, { 5, 1, 4, 4, 2, 9 },
    { 5, 1, 6, 12, 2, 9 },  { 5, 13, 20, 11, 3, 9 },
};

void BattlePartyListBmp_Init(BattlePartyListWork *work) {
    const BattlePartyListWindowData *data = sBattlePartyListMessageWindowLayouts;
    u32 i;

    for (i = 0; i < 2; i++) {
        work->messageWins[i].window =
            BmpWindow_CreateDynamic(data->bg, data->x, data->y, data->width, data->height, data->palette, TRUE);
        data++;
    }
    BattlePartyListBmp_CreatePageWindows(work, work->page);
}

void BattlePartyListBmp_CreatePageWindows(BattlePartyListWork *work, u8 page) {
    const BattlePartyListWindowData *data;
    u32 i;

    BattlePartyListBmp_FreeDummyWindow(work);
    BattlePartyListBmp_ToggleDummyWindow(work);

    switch (page) {
    case BATTLE_PARTY_LIST_PAGE_PARTY:
    case BATTLE_PARTY_LIST_PAGE_SWITCH_POSITION:
        data = sBattlePartyListPartyPageWindowLayouts;
        work->windowCount = 6;
        break;
    case BATTLE_PARTY_LIST_PAGE_SELECTED:
        data = sBattlePartyListSelectedPageWindowLayouts;
        work->windowCount = 4;
        break;
    case BATTLE_PARTY_LIST_PAGE_SUMMARY:
        data = sBattlePartyListSummaryPageWindowLayouts;
        work->windowCount = 22;
        break;
    case BATTLE_PARTY_LIST_PAGE_MOVES:
        data = sBattlePartyListMovesPageWindowLayouts;
        work->windowCount = 6;
        break;
    case BATTLE_PARTY_LIST_PAGE_MOVE_INFO:
        data = sBattlePartyListMoveInfoPageWindowLayouts;
        work->windowCount = 11;
        break;
    case BATTLE_PARTY_LIST_PAGE_PP_RESTORE:
        data = sBattlePartyListPPRestorePageWindowLayouts;
        work->windowCount = 5;
        break;
    case BATTLE_PARTY_LIST_PAGE_FORGET_MOVE:
        data = sBattlePartyListForgetPageWindowLayouts;
        work->windowCount = 6;
        break;
    case BATTLE_PARTY_LIST_PAGE_CONFIRM_FORGET:
        data = sBattlePartyListConfirmForgetPageWindowLayouts;
        work->windowCount = 12;
        break;
    }

    for (i = 0; i < work->windowCount; i++) {
        work->windows[i].window =
            BmpWindow_CreateDynamic(data->bg, data->x, data->y, data->width, data->height, data->palette, TRUE);
        data++;
    }
}

static void BattlePartyListBmp_ToggleDummyWindow(BattlePartyListWork *work) {
    if (work->windowSwap == 1) {
        work->dummyWindow = BmpWindow_CreateDynamic(5, 0, 0, 32, 16, 0, TRUE);
    }
    work->windowSwap ^= 1;
}

static void BattlePartyListBmp_FreeDummyWindow(BattlePartyListWork *work) {
    if (work->dummyWindow != NULL) {
        BmpWindow_Free(work->dummyWindow);
        work->dummyWindow = NULL;
    }
}

static void BattlePartyListBmp_ClearPageWindows(BattlePartyListWork *work) {
    u32 i;

    for (i = 0; i < work->windowCount; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[i].window), 0);
    }
}

void BattlePartyListBmp_FreePageWindows(BattlePartyListWork *work) {
    u32 i;

    for (i = 0; i < work->windowCount; i++) {
        BmpWindow_Free(work->windows[i].window);
    }
}

void BattlePartyListBmp_Exit(BattlePartyListWork *work) {
    u32 i;

    BattlePartyListBmp_FreePageWindows(work);
    for (i = 0; i < 2; i++) {
        BmpWindow_Free(work->messageWins[i].window);
    }
    BattlePartyListBmp_FreeDummyWindow(work);
}

void BattlePartyListBmp_DrawPage(BattlePartyListWork *work, u8 page) {
    switch (page) {
    case BATTLE_PARTY_LIST_PAGE_PARTY:
        BattlePartyListBmp_DrawPartyPage(work);
        if (work->param->mode == BATTLE_PARTY_LIST_MODE_ITEM) {
            BattlePartyListBmp_PrintInfo(work, 7);
        } else if (work->param->mode == BATTLE_PARTY_LIST_MODE_FAINTED) {
            BattlePartyListBmp_PrintInfo(work, 9);
        } else {
            BattlePartyListBmp_PrintInfo(work, 6);
        }
        break;
    case BATTLE_PARTY_LIST_PAGE_SWITCH_POSITION:
        BattlePartyListBmp_DrawPartyPage(work);
        BattlePartyListBmp_PrintInfo(work, 10);
        break;
    case BATTLE_PARTY_LIST_PAGE_SELECTED:
        BattlePartyListBmp_DrawSelectPage(work);
        break;
    case BATTLE_PARTY_LIST_PAGE_SUMMARY:
        BattlePartyListBmp_DrawStatusPage(work);
        break;
    case BATTLE_PARTY_LIST_PAGE_MOVES:
        BattlePartyListBmp_DrawMovesPage(work);
        break;
    case BATTLE_PARTY_LIST_PAGE_MOVE_INFO:
        BattlePartyListBmp_DrawMoveInfoPage(work);
        break;
    case BATTLE_PARTY_LIST_PAGE_PP_RESTORE:
        BattlePartyListBmp_DrawPPRestorePage(work);
        break;
    case BATTLE_PARTY_LIST_PAGE_FORGET_MOVE:
        BattlePartyListBmp_DrawForgetPage(work);
        break;
    case BATTLE_PARTY_LIST_PAGE_CONFIRM_FORGET:
        BattlePartyListBmp_DrawForgetInfoPage(work);
        break;
    }
}

static void BattlePartyListBmp_PrintName(BattlePartyListWork *work, u32 windowIdx, u16 pos, u8 x, u8 y) {
    BmpWindow *win = work->windows[windowIdx].window;
    BattlePartyListPokemon *pokemon;
    StringBuf *str;
    StringBuf *tmpl;
    u16 sexX;
    u8 palette;

    palette = BmpWindow_GetPalette(win);
    pokemon = &work->pokemon[BattlePartyListMain_GetPartySlot(work, pos)];
    str = GFL_StringBufCreate(12, work->param->heapId);
    tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, sBattlePartyListPokemonNameMessageIDs[pos]);
    loadPokemonNicknameToStringBuffer(work->wordSet, 0, pokemon->pkm);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
    if (palette == 9) {
        PrintWindow_Print(&work->windows[windowIdx], work->printQueue, x, y, str, work->param->font,
                          BATTLE_PARTY_LIST_COLOR_WHITE);
    } else {
        PrintWindow_Print(&work->windows[windowIdx], work->printQueue, x, y, str, work->param->font,
                          BATTLE_PARTY_LIST_COLOR_WHITE);
    }
    GFL_StringBufFree(tmpl);
    GFL_StringBufFree(str);

    if (pokemon->hideSex || pokemon->isEgg) {
        return;
    }
    if (pokemon->sex == GENDER_MALE) {
        tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 22);
        sexX = BmpWindow_GetSizeX(win) * 8 - GFL_FontGetBlockWidth(tmpl, work->param->font, 0);
        if (palette == 9) {
            PrintWindow_Print(&work->windows[windowIdx], work->printQueue, sexX, y, tmpl, work->param->font,
                              BATTLE_PARTY_LIST_COLOR_MALE);
        } else {
            PrintWindow_Print(&work->windows[windowIdx], work->printQueue, sexX, y, tmpl, work->param->font,
                              BATTLE_PARTY_LIST_COLOR_MALE);
        }
        GFL_StringBufFree(tmpl);
    } else if (pokemon->sex == GENDER_FEMALE) {
        tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 23);
        sexX = BmpWindow_GetSizeX(win) * 8 - GFL_FontGetBlockWidth(tmpl, work->param->font, 0);
        if (palette == 9) {
            PrintWindow_Print(&work->windows[windowIdx], work->printQueue, sexX, y, tmpl, work->param->font,
                              BATTLE_PARTY_LIST_COLOR_FEMALE);
        } else {
            PrintWindow_Print(&work->windows[windowIdx], work->printQueue, sexX, y, tmpl, work->param->font,
                              BATTLE_PARTY_LIST_COLOR_FEMALE);
        }
        GFL_StringBufFree(tmpl);
    }
}

static void BattlePartyListBmp_PrintLevel(BattlePartyListWork *work, u32 windowIdx, u8 pos, u8 x, u8 y) {
    BattlePartyListPokemon *pokemon = &work->pokemon[BattlePartyListMain_GetPartySlot(work, pos)];
    StringBuf *tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 11);

    WordSetNumber(work->wordSet, 0, pokemon->level, 3, NUMBER_PAD_NONE, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuf, tmpl);
    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, x, y, work->stringBuf, work->smallFont,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(tmpl);
}

static void BattlePartyListBmp_PrintHP(BattlePartyListWork *work, u32 windowIdx, u8 pos, u8 x, u8 y) {
    BattlePartyListPokemon *pokemon = &work->pokemon[BattlePartyListMain_GetPartySlot(work, pos)];
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, 12);
    u8 slashWidth = GFL_FontGetBlockWidth(str, work->smallFont, 0);

    x = x - slashWidth / 2;
    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, x, y, str, work->smallFont,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, 13);
    WordSetNumber(work->wordSet, 0, pokemon->hp, 3, NUMBER_PAD_NONE, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuf, str);
    PrintWindow_Print(&work->windows[windowIdx], work->printQueue,
                      x - GFL_FontGetBlockWidth(work->stringBuf, work->smallFont, 0), y, work->stringBuf,
                      work->smallFont, BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, 13);
    WordSetNumber(work->wordSet, 0, pokemon->maxHp, 3, NUMBER_PAD_NONE, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuf, str);
    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, x + slashWidth, y, work->stringBuf, work->smallFont,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);
}

static void BattlePartyListBmp_DrawHPBar(BattlePartyListWork *work, u32 windowIdx, u8 pos, u8 x, u8 y) {
    BattlePartyListPokemon *pokemon = &work->pokemon[BattlePartyListMain_GetPartySlot(work, pos)];
    u8 color = 1;
    u8 fill = HPGauge_GetFill(pokemon->hp, pokemon->maxHp, 48);

    switch (HPGauge_GetColor(pokemon->hp, pokemon->maxHp)) {
    case HP_GAUGE_COLOR_NONE:
        return;
    case HP_GAUGE_COLOR_GREEN:
        color = 1;
        break;
    case HP_GAUGE_COLOR_YELLOW:
        color = 3;
        break;
    case HP_GAUGE_COLOR_RED:
        color = 5;
        break;
    }
    GFL_BitmapFillArea(BmpWindow_GetBitmap(work->windows[windowIdx].window), x, y + 3, fill, 1, color);
    GFL_BitmapFillArea(BmpWindow_GetBitmap(work->windows[windowIdx].window), x, y + 4, fill, 1, color + 1);
}

static void BattlePartyListBmp_PrintAbility(BattlePartyListWork *work, u32 windowIdx, u8 pos) {
    BattlePartyListPokemon *pokemon = &work->pokemon[BattlePartyListMain_GetPartySlot(work, pos)];
    StringBuf *str = GFL_StringBufCreate(16, work->param->heapId);
    StringBuf *tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 14);

    loadAbilityNameToStringBuffer(work->wordSet, 0, pokemon->ability);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, 0, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(tmpl);
    GFL_StringBufFree(str);
}

static void BattlePartyListBmp_PrintItem(BattlePartyListWork *work, u32 windowIdx, u8 pos) {
    BattlePartyListPokemon *pokemon = &work->pokemon[BattlePartyListMain_GetPartySlot(work, pos)];
    StringBuf *str;

    if (pokemon->item == 0) {
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, 30);
    } else {
        StringBuf *tmpl;

        str = GFL_StringBufCreate(18, work->param->heapId);
        tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 15);
        loadItemNameToStringBuffer(work->wordSet, 0, pokemon->item);
        GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
        GFL_StringBufFree(tmpl);
    }
    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, 0, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);
}

static void BattlePartyListBmp_PrintMoveName(BattlePartyListWork *work, u32 move, u32 windowIdx, u32 messageId, u16 x,
                                             s16 y, u32 color) {
    BmpWindow *win = work->windows[windowIdx].window;
    StringBuf *str = GFL_StringBufCreate(16, work->param->heapId);
    StringBuf *tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);

    loadMoveNameToStringBuffer(work->wordSet, 0, move);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
    if (x == BATTLE_PARTY_LIST_TEXT_CENTER_X) {
        x = (BmpWindow_GetSizeX(win) * 8 - GFL_FontGetBlockWidth(str, work->param->font, 0)) / 2;
    }
    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, x, y, str, work->param->font, color);
    GFL_StringBufFree(tmpl);
    GFL_StringBufFree(str);
}

static void BattlePartyListBmp_PrintTypeLabel(BattlePartyListWork *work, u32 windowIdx, u8 x, u8 y) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, 20);

    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, x, y, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);
}

static void BattlePartyListBmp_PrintInfo(BattlePartyListWork *work, u32 messageId) {
    StringBuf *str;

    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWins[0].window), 15);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);
    PrintWindow_Print(&work->messageWins[0], work->printQueue, 0, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_BLACK);
    GFL_StringBufFree(str);
    work->infoWindowFramePending = 1;
}

void BattlePartyListBmp_PrintChoosePokemonPrompt(BattlePartyListWork *work) {
    BattlePartyListBmp_PrintInfo(work, 9);
}

void BattlePartyListBmp_PrintChooseSwitchPositionPrompt(BattlePartyListWork *work) {
    BattlePartyListBmp_PrintInfo(work, 10);
}

static void BattlePartyListBmp_PrintButtonLabel(BattlePartyListWork *work, u32 windowIdx, u32 messageId) {
    BmpWindow *win = work->windows[windowIdx].window;
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);
    u32 width = GFL_FontGetBlockWidth(str, work->param->font, 0);

    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, (BmpWindow_GetSizeX(win) * 8 - width) / 2, 5, str,
                      work->param->font, BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);
}

static void BattlePartyListBmp_PrintLevelExp(BattlePartyListWork *work, u8 pos) {
    BattlePartyListPokemon *pokemon = &work->pokemon[BattlePartyListMain_GetPartySlot(work, pos)];
    StringBuf *str;
    StringBuf *tmpl;
    u16 x;

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, 33);
    PrintWindow_Print(&work->windows[19], work->printQueue, 0, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);

    tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 34);
    str = GFL_StringBufCreate(8, work->param->heapId);
    WordSetNumber(work->wordSet, 0, pokemon->level, 3, NUMBER_PAD_NONE, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
    PrintWindow_Print(&work->windows[11], work->printQueue, 0, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(tmpl);
    GFL_StringBufFree(str);

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, 35);
    PrintWindow_Print(&work->windows[20], work->printQueue, 0, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);

    tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 36);
    str = GFL_StringBufCreate(14, work->param->heapId);
    if (pokemon->level < 100) {
        WordSetNumber(work->wordSet, 0, pokemon->nextLevelExp - pokemon->exp, 6, NUMBER_PAD_SPACE, TRUE);
    } else {
        WordSetNumber(work->wordSet, 0, 0, 6, NUMBER_PAD_SPACE, TRUE);
    }
    GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
    x = BmpWindow_GetSizeX(work->windows[12].window) * 8 - GFL_FontGetBlockWidth(str, work->param->font, 0);
    PrintWindow_Print(&work->windows[12], work->printQueue, x, 0, str, work->param->font, BATTLE_PARTY_LIST_COLOR_STAT);
    GFL_StringBufFree(tmpl);
    GFL_StringBufFree(str);
}

static void BattlePartyListBmp_PrintAttack(BattlePartyListWork *work, u8 pos) {
    BattlePartyListPokemon *pokemon = &work->pokemon[BattlePartyListMain_GetPartySlot(work, pos)];
    StringBuf *str;
    StringBuf *tmpl;
    u8 width;
    u8 x;

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, 42);
    PrintWindow_Print(&work->windows[14], work->printQueue, 0, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);

    tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 43);
    str = GFL_StringBufCreate(8, work->param->heapId);
    WordSetNumber(work->wordSet, 0, pokemon->attack, 3, NUMBER_PAD_NONE, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
    width = GFL_FontGetBlockWidth(str, work->param->font, 0);
    x = BmpWindow_GetSizeX(work->windows[5].window) * 8 - width;
    PrintWindow_Print(&work->windows[5], work->printQueue, x, 0, str, work->param->font, BATTLE_PARTY_LIST_COLOR_STAT);
    GFL_StringBufFree(tmpl);
    GFL_StringBufFree(str);
}

static void BattlePartyListBmp_PrintDefense(BattlePartyListWork *work, u8 pos) {
    BattlePartyListPokemon *pokemon = &work->pokemon[BattlePartyListMain_GetPartySlot(work, pos)];
    StringBuf *str;
    StringBuf *tmpl;
    u8 width;
    u8 x;

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, 44);
    PrintWindow_Print(&work->windows[15], work->printQueue, 0, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);

    tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 45);
    str = GFL_StringBufCreate(8, work->param->heapId);
    WordSetNumber(work->wordSet, 0, pokemon->defense, 3, NUMBER_PAD_NONE, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
    width = GFL_FontGetBlockWidth(str, work->param->font, 0);
    x = BmpWindow_GetSizeX(work->windows[6].window) * 8 - width;
    PrintWindow_Print(&work->windows[6], work->printQueue, x, 0, str, work->param->font, BATTLE_PARTY_LIST_COLOR_STAT);
    GFL_StringBufFree(tmpl);
    GFL_StringBufFree(str);
}
static void BattlePartyListBmp_PrintSpeed(BattlePartyListWork *work, u8 pos) {
    BattlePartyListPokemon *pokemon = &work->pokemon[BattlePartyListMain_GetPartySlot(work, pos)];
    StringBuf *str;
    StringBuf *tmpl;
    u8 width;
    u8 x;

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, 50);
    PrintWindow_Print(&work->windows[16], work->printQueue, 0, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);

    tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 51);
    str = GFL_StringBufCreate(8, work->param->heapId);
    WordSetNumber(work->wordSet, 0, pokemon->speed, 3, NUMBER_PAD_NONE, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
    width = GFL_FontGetBlockWidth(str, work->param->font, 0);
    x = BmpWindow_GetSizeX(work->windows[7].window) * 8 - width;
    PrintWindow_Print(&work->windows[7], work->printQueue, x, 0, str, work->param->font, BATTLE_PARTY_LIST_COLOR_STAT);
    GFL_StringBufFree(tmpl);
    GFL_StringBufFree(str);
}
static void BattlePartyListBmp_PrintSpecialAttack(BattlePartyListWork *work, u8 pos) {
    BattlePartyListPokemon *pokemon = &work->pokemon[BattlePartyListMain_GetPartySlot(work, pos)];
    StringBuf *str;
    StringBuf *tmpl;
    u8 width;
    u8 x;

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, 46);
    PrintWindow_Print(&work->windows[17], work->printQueue, 0, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);

    tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 47);
    str = GFL_StringBufCreate(8, work->param->heapId);
    WordSetNumber(work->wordSet, 0, pokemon->specialAttack, 3, NUMBER_PAD_NONE, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
    width = GFL_FontGetBlockWidth(str, work->param->font, 0);
    x = BmpWindow_GetSizeX(work->windows[8].window) * 8 - width;
    PrintWindow_Print(&work->windows[8], work->printQueue, x, 0, str, work->param->font, BATTLE_PARTY_LIST_COLOR_STAT);
    GFL_StringBufFree(tmpl);
    GFL_StringBufFree(str);
}
static void BattlePartyListBmp_PrintSpecialDefense(BattlePartyListWork *work, u8 pos) {
    BattlePartyListPokemon *pokemon = &work->pokemon[BattlePartyListMain_GetPartySlot(work, pos)];
    StringBuf *str;
    StringBuf *tmpl;
    u8 width;
    u8 x;

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, 48);
    PrintWindow_Print(&work->windows[18], work->printQueue, 0, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);

    tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 49);
    str = GFL_StringBufCreate(8, work->param->heapId);
    WordSetNumber(work->wordSet, 0, pokemon->specialDefense, 3, NUMBER_PAD_NONE, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
    width = GFL_FontGetBlockWidth(str, work->param->font, 0);
    x = BmpWindow_GetSizeX(work->windows[9].window) * 8 - width;
    PrintWindow_Print(&work->windows[9], work->printQueue, x, 0, str, work->param->font, BATTLE_PARTY_LIST_COLOR_STAT);
    GFL_StringBufFree(tmpl);
    GFL_StringBufFree(str);
}
static void BattlePartyListBmp_PrintStatusHP(BattlePartyListWork *work, u8 pos) {
    BattlePartyListPokemon *pokemon = &work->pokemon[BattlePartyListMain_GetPartySlot(work, pos)];
    StringBuf *str;
    StringBuf *tmpl;
    u32 slashWidth;
    u32 width;
    u16 x;

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, 38);
    PrintWindow_Print(&work->windows[13], work->printQueue, 0, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, 41);
    slashWidth = GFL_FontGetBlockWidth(str, work->param->font, 0);
    x = (BmpWindow_GetSizeX(work->windows[4].window) * 8 - slashWidth) / 2;
    PrintWindow_Print(&work->windows[4], work->printQueue, x, 0, str, work->param->font, BATTLE_PARTY_LIST_COLOR_STAT);
    GFL_StringBufFree(str);

    tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 39);
    str = GFL_StringBufCreate(8, work->param->heapId);
    WordSetNumber(work->wordSet, 0, pokemon->hp, 3, NUMBER_PAD_NONE, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
    width = GFL_FontGetBlockWidth(str, work->param->font, 0);
    PrintWindow_Print(&work->windows[4], work->printQueue, x - width, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_STAT);
    GFL_StringBufFree(tmpl);
    GFL_StringBufFree(str);

    tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 40);
    str = GFL_StringBufCreate(8, work->param->heapId);
    WordSetNumber(work->wordSet, 0, pokemon->maxHp, 3, NUMBER_PAD_NONE, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
    PrintWindow_Print(&work->windows[4], work->printQueue, x + slashWidth, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_STAT);
    GFL_StringBufFree(tmpl);
    GFL_StringBufFree(str);
}

static void BattlePartyListBmp_PrintAbilityInfo(BattlePartyListWork *work, u8 pos) {
    BattlePartyListPokemon *pokemon = &work->pokemon[BattlePartyListMain_GetPartySlot(work, pos)];
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_ABILITY_DESCRIPTIONS, work->param->heapId);
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(messageData, pokemon->ability);

    PrintWindow_Print(&work->windows[2], work->printQueue, 0, 0, str, work->param->font, BATTLE_PARTY_LIST_COLOR_STAT);
    GFL_StringBufFree(str);
    GFL_MessageDataFree(messageData);
}

static void BattlePartyListBmp_PrintAccuracyLabel(BattlePartyListWork *work, u32 windowIdx) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, 61);

    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, 0, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);
}

static void BattlePartyListBmp_PrintAccuracy(BattlePartyListWork *work, u32 windowIdx, u32 value) {
    BmpWindow *win = work->windows[windowIdx].window;
    StringBuf *str;
    StringBuf *tmpl;
    u16 width;
    u16 x;

    if (value == 0) {
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, 60);
        width = GFL_FontGetBlockWidth(str, work->param->font, 0);
        x = BmpWindow_GetSizeX(win) * 8 - width;
        PrintWindow_Print(&work->windows[windowIdx], work->printQueue, x, 0, str, work->param->font,
                          BATTLE_PARTY_LIST_COLOR_STAT);
        GFL_StringBufFree(str);
    } else {
        tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 62);
        str = GFL_StringBufCreate(8, work->param->heapId);
        WordSetNumber(work->wordSet, 0, value, 3, NUMBER_PAD_NONE, TRUE);
        GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
        width = GFL_FontGetBlockWidth(str, work->param->font, 0);
        x = BmpWindow_GetSizeX(win) * 8 - width;
        PrintWindow_Print(&work->windows[windowIdx], work->printQueue, x, 0, str, work->param->font,
                          BATTLE_PARTY_LIST_COLOR_STAT);
        GFL_StringBufFree(tmpl);
        GFL_StringBufFree(str);
    }
}

static void BattlePartyListBmp_PrintPowerLabel(BattlePartyListWork *work, u32 windowIdx) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, 58);

    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, 0, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);
}

static void BattlePartyListBmp_PrintPower(BattlePartyListWork *work, u32 windowIdx, u32 value) {
    BmpWindow *win = work->windows[windowIdx].window;
    StringBuf *str;
    StringBuf *tmpl;
    u16 width;
    u16 x;

    if (value <= 1) {
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, 60);
        width = GFL_FontGetBlockWidth(str, work->param->font, 0);
        x = BmpWindow_GetSizeX(win) * 8 - width;
        PrintWindow_Print(&work->windows[windowIdx], work->printQueue, x, 0, str, work->param->font,
                          BATTLE_PARTY_LIST_COLOR_STAT);
        GFL_StringBufFree(str);
    } else {
        tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 59);
        str = GFL_StringBufCreate(8, work->param->heapId);
        WordSetNumber(work->wordSet, 0, value, 3, NUMBER_PAD_NONE, TRUE);
        GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
        width = GFL_FontGetBlockWidth(str, work->param->font, 0);
        x = BmpWindow_GetSizeX(win) * 8 - width;
        PrintWindow_Print(&work->windows[windowIdx], work->printQueue, x, 0, str, work->param->font,
                          BATTLE_PARTY_LIST_COLOR_STAT);
        GFL_StringBufFree(tmpl);
        GFL_StringBufFree(str);
    }
}

static void BattlePartyListBmp_PrintMoveInfo(BattlePartyListWork *work, u32 windowIdx, u32 messageId) {
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MOVE_DESCRIPTIONS, work->param->heapId);
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(messageData, messageId);

    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, 0, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);
    GFL_MessageDataFree(messageData);
}

static void BattlePartyListBmp_PrintCategoryLabel(BattlePartyListWork *work, u32 windowIdx) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, 63);

    GFL_FontGetBlockWidth(str, work->param->font, 0);
    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, 0, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);
}

static void BattlePartyListBmp_PrintCategory(BattlePartyListWork *work, u32 windowIdx, u32 category) {
    StringBuf *str;

    switch (category) {
    case MOVE_CATEGORY_STATUS:
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, 65);
        break;
    case MOVE_CATEGORY_PHYSICAL:
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, 64);
        break;
    case MOVE_CATEGORY_SPECIAL:
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, 66);
        break;
    }
    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, 0, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);
}

static void BattlePartyListBmp_PrintMovePP(BattlePartyListWork *work, u32 windowIdx, u32 pp, u32 maxPp) {
    BmpWindow *win = work->windows[windowIdx].window;
    StringBuf *str;
    StringBuf *tmpl;
    u32 slashWidth;
    u32 width;
    u32 x;

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, 56);
    slashWidth = GFL_FontGetBlockWidth(str, work->param->font, 0);
    x = (BmpWindow_GetSizeX(win) * 8 - slashWidth) / 2;
    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, x, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);

    tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 54);
    str = GFL_StringBufCreate(6, work->param->heapId);
    WordSetNumber(work->wordSet, 0, pp, 3, NUMBER_PAD_NONE, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
    width = GFL_FontGetBlockWidth(str, work->param->font, 0);
    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, x - width, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(tmpl);
    GFL_StringBufFree(str);

    tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 55);
    str = GFL_StringBufCreate(6, work->param->heapId);
    WordSetNumber(work->wordSet, 0, maxPp, 3, NUMBER_PAD_NONE, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, x + slashWidth, 0, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(tmpl);
    GFL_StringBufFree(str);
}

static void BattlePartyListBmp_PrintForgetButton(BattlePartyListWork *work, u32 windowIdx) {
    StringBuf *str;
    u32 width;

    if (work->param->slot == BATTLE_PARTY_LIST_MOVE_SLOT_NONE) {
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, 69);
    } else {
        str = GFL_MessageDataLoadStringBufferNew(work->messageData, 68);
    }
    width = GFL_FontGetBlockWidth(str, work->param->font, 0);
    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, (96 - width) / 2, 5, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);
}

void BattlePartyListBmp_PrintMessage(BattlePartyListWork *work) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, 70);

    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuf, str);
    GFL_StringBufFree(str);
    BattlePartyListBmp_OpenMessage(work);
}

static void BattlePartyListBmp_PrintPlatePP(BattlePartyListWork *work, BattlePartyListMove *move, u32 windowIdx) {
    StringBuf *str = GFL_StringBufCreate(6, work->param->heapId);
    StringBuf *tmpl;
    u32 slashWidth;
    u32 width;

    tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 53);
    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, 40, 24, tmpl, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(tmpl);

    tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 56);
    slashWidth = GFL_FontGetBlockWidth(tmpl, work->param->font, 0);
    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, 80, 24, tmpl, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(tmpl);

    tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 55);
    WordSetNumber(work->wordSet, 0, move->maxPp, 2, NUMBER_PAD_NONE, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
    slashWidth += 80;
    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, slashWidth, 24, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(tmpl);

    tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, 54);
    WordSetNumber(work->wordSet, 0, move->pp, 2, NUMBER_PAD_NONE, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
    width = GFL_FontGetBlockWidth(str, work->param->font, 0);
    PrintWindow_Print(&work->windows[windowIdx], work->printQueue, 80 - width, 24, str, work->param->font,
                      BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(tmpl);
    GFL_StringBufFree(str);
}

static void BattlePartyListBmp_DrawPartyPage(BattlePartyListWork *work) {
    s16 i;

    work->flushList = sBattlePartyListPartyPageFlushOrder;
    for (i = 0; i < PARTY_SIZE; i++) {
        u8 idx;

        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[i].window), 0);
        idx = BattlePartyListMain_GetPartySlot(work, i);
        if (work->pokemon[idx].species == 0) {
            work->windows[i].flushPending = TRUE;
            continue;
        }
        BattlePartyListBmp_PrintName(work, i, i, 32, 7);
        if (!work->pokemon[idx].isEgg) {
            BattlePartyListBmp_PrintPlateHP(work, i);
        }
        if (AppMenuCommon_GetStatusIcon(work->pokemon[idx].pkm) == APP_STATUS_ICON_NONE) {
            BattlePartyListBmp_PrintPlateLevel(work, i);
        }
    }
}

static void BattlePartyListBmp_PrintPlateHP(BattlePartyListWork *work, u8 pos) {
    GFL_BitmapFillArea(BmpWindow_GetBitmap(work->windows[pos].window), 92, 32, 24, 8, 0);
    GFL_BitmapFillArea(BmpWindow_GetBitmap(work->windows[pos].window), 64, 24, 64, 8, 0);
    BattlePartyListBmp_PrintHP(work, pos, pos, 92, 32);
    BattlePartyListBmp_DrawHPBar(work, pos, pos, 64, 24);
}

static void BattlePartyListBmp_PrintPlateLevel(BattlePartyListWork *work, u8 pos) {
    if (!work->pokemon[BattlePartyListMain_GetPartySlot(work, pos)].isEgg) {
        BattlePartyListBmp_PrintLevel(work, pos, pos, 8, 32);
    }
}

static void BattlePartyListBmp_DrawSelectPage(BattlePartyListWork *work) {
    int result;
    u32 messageId;

    work->flushList = sBattlePartyListSelectedPageFlushOrder;
    BattlePartyListBmp_ClearPageWindows(work);
    BattlePartyListBmp_PrintCenteredName(work, work->param->partyIndex);
    result = BattlePartyListMain_GetSwitchError(work);
    if (result == BATTLE_PARTY_LIST_SWITCH_FAINTED) {
        messageId = 26;
    } else if (result == BATTLE_PARTY_LIST_SWITCH_IN_BATTLE) {
        messageId = 27;
    } else if (result == BATTLE_PARTY_LIST_SWITCH_CHOSEN) {
        messageId = 28;
    } else if (result == BATTLE_PARTY_LIST_SWITCH_PARTNER) {
        messageId = 29;
    } else {
        messageId = 21;
    }
    BattlePartyListBmp_PrintButtonLabel(work, 1, messageId);
    if (!work->pokemon[BattlePartyListMain_GetPartySlot(work, work->param->partyIndex)].isEgg) {
        BattlePartyListBmp_PrintButtonLabel(work, 2, 24);
        BattlePartyListBmp_PrintButtonLabel(work, 3, 25);
    } else {
        BmpWindow_Transfer(work->windows[2].window);
        BmpWindow_Transfer(work->windows[3].window);
    }
}

static void BattlePartyListBmp_PrintCenteredName(BattlePartyListWork *work, u8 pos) {
    BmpWindow *win = work->windows[0].window;
    BattlePartyListPokemon *pokemon = &work->pokemon[BattlePartyListMain_GetPartySlot(work, pos)];
    StringBuf *str = GFL_StringBufCreate(12, work->param->heapId);
    StringBuf *tmpl = GFL_MessageDataLoadStringBufferNew(work->messageData, sBattlePartyListPokemonNameMessageIDs[pos]);
    StringBuf *sexString = NULL;
    u8 nameWidth;
    u8 sexWidth;
    u8 gap;
    u8 x;

    loadPokemonNicknameToStringBuffer(work->wordSet, 0, pokemon->pkm);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, tmpl);
    GFL_StringBufFree(tmpl);

    if (!pokemon->hideSex && !pokemon->isEgg) {
        if (pokemon->sex == GENDER_MALE) {
            sexString = GFL_MessageDataLoadStringBufferNew(work->messageData, 22);
        } else if (pokemon->sex == GENDER_FEMALE) {
            sexString = GFL_MessageDataLoadStringBufferNew(work->messageData, 23);
        }
    }

    nameWidth = GFL_FontGetBlockWidth(str, work->param->font, 0);
    sexWidth = 0;
    if (sexString == NULL) {
        gap = 0;
    } else {
        sexWidth = GFL_FontGetBlockWidth(sexString, work->param->font, 0);
        gap = 8;
    }
    x = (BmpWindow_GetSizeX(win) * 8 - nameWidth - sexWidth - gap) / 2;
    PrintWindow_Print(&work->windows[0], work->printQueue, x, 7, str, work->param->font, BATTLE_PARTY_LIST_COLOR_WHITE);
    GFL_StringBufFree(str);

    if (sexString != NULL) {
        if (pokemon->sex == GENDER_MALE) {
            PrintWindow_Print(&work->windows[0], work->printQueue, x + nameWidth + gap, 8, sexString, work->param->font,
                              BATTLE_PARTY_LIST_COLOR_MALE);
        } else {
            PrintWindow_Print(&work->windows[0], work->printQueue, x + nameWidth + gap, 8, sexString, work->param->font,
                              BATTLE_PARTY_LIST_COLOR_FEMALE);
        }
        GFL_StringBufFree(sexString);
    }
}

static void BattlePartyListBmp_DrawMovesPage(BattlePartyListWork *work) {
    u32 i;

    work->flushList = sBattlePartyListMovesPageFlushOrder;
    BattlePartyListBmp_ClearPageWindows(work);
    BattlePartyListBmp_PrintName(work, 0, work->param->partyIndex, 0, 0);
    for (i = 0; i < 4; i++) {
        BattlePartyListMove *move =
            &work->pokemon[BattlePartyListMain_GetPartySlot(work, work->param->partyIndex)].moves[i];

        if (move->move == 0) {
            work->windows[1 + i].flushPending = TRUE;
            continue;
        }
        BattlePartyListBmp_PrintMoveName(work, move->move, 1 + i, sBattlePartyListMoveNameMessageIDs[i],
                                         BATTLE_PARTY_LIST_TEXT_CENTER_X, 7, BATTLE_PARTY_LIST_COLOR_WHITE);
        BattlePartyListBmp_PrintPlatePP(work, move, 1 + i);
    }
    BattlePartyListBmp_PrintButtonLabel(work, 5, 24);
}

static void BattlePartyListBmp_DrawStatusPage(BattlePartyListWork *work) {
    work->flushList = sBattlePartyListSummaryPageFlushOrder;
    BattlePartyListBmp_ClearPageWindows(work);
    BattlePartyListBmp_PrintName(work, 0, work->param->partyIndex, 0, 0);
    BattlePartyListBmp_PrintStatusHP(work, work->param->partyIndex);
    BattlePartyListBmp_DrawHPBar(work, 10, work->param->partyIndex, 0, 0);
    BmpWindow_FlushChar(work->windows[10].window);
    BattlePartyListBmp_PrintLevelExp(work, work->param->partyIndex);
    BattlePartyListBmp_PrintAttack(work, work->param->partyIndex);
    BattlePartyListBmp_PrintDefense(work, work->param->partyIndex);
    BattlePartyListBmp_PrintSpeed(work, work->param->partyIndex);
    BattlePartyListBmp_PrintSpecialAttack(work, work->param->partyIndex);
    BattlePartyListBmp_PrintSpecialDefense(work, work->param->partyIndex);
    BattlePartyListBmp_PrintAbility(work, 1, work->param->partyIndex);
    BattlePartyListBmp_PrintItem(work, 3, work->param->partyIndex);
    BattlePartyListBmp_PrintAbilityInfo(work, work->param->partyIndex);
    BattlePartyListBmp_PrintButtonLabel(work, 21, 25);
}

static void BattlePartyListBmp_DrawMoveInfoPage(BattlePartyListWork *work) {
    BattlePartyListParam *param;
    BattlePartyListMove *move;

    work->flushList = sBattlePartyListMoveInfoPageFlushOrder;
    BattlePartyListBmp_ClearPageWindows(work);
    param = work->param;
    move = &work->pokemon[BattlePartyListMain_GetPartySlot(work, param->partyIndex)].moves[param->slot];
    BattlePartyListBmp_PrintName(work, 6, param->partyIndex, 0, 0);
    BattlePartyListBmp_PrintTypeLabel(work, 7, 0, 0);
    BattlePartyListBmp_PrintMoveName(work, move->move, 0, sBattlePartyListMoveNameMessageIDs[work->param->slot], 0, 0,
                                     BATTLE_PARTY_LIST_COLOR_WHITE);
    BattlePartyListBmp_PrintAccuracyLabel(work, 8);
    BattlePartyListBmp_PrintAccuracy(work, 2, move->accuracy);
    BattlePartyListBmp_PrintPowerLabel(work, 9);
    BattlePartyListBmp_PrintPower(work, 3, move->power);
    BattlePartyListBmp_PrintMoveInfo(work, 4, move->move);
    BattlePartyListBmp_PrintCategoryLabel(work, 10);
    BattlePartyListBmp_PrintCategory(work, 5, move->category);
    BattlePartyListBmp_PrintMovePP(work, 1, move->pp, move->maxPp);
}

static void BattlePartyListBmp_DrawForgetPage(BattlePartyListWork *work) {
    u32 i;
    BattlePartyListMove newMove;

    work->flushList = sBattlePartyListForgetPageFlushOrder;
    BattlePartyListBmp_ClearPageWindows(work);
    BattlePartyListBmp_PrintName(work, 0, work->param->partyIndex, 0, 0);
    for (i = 0; i < 4; i++) {
        BattlePartyListMove *move =
            &work->pokemon[BattlePartyListMain_GetPartySlot(work, work->param->partyIndex)].moves[i];

        if (move->move == 0) {
            work->windows[1 + i].flushPending = TRUE;
            continue;
        }
        BattlePartyListBmp_PrintMoveName(work, move->move, 1 + i, sBattlePartyListMoveNameMessageIDs[i],
                                         BATTLE_PARTY_LIST_TEXT_CENTER_X, 7, BATTLE_PARTY_LIST_COLOR_WHITE);
        BattlePartyListBmp_PrintPlatePP(work, move, 1 + i);
    }
    BattlePartyListBmp_PrintMoveName(work, work->param->move, 5, sBattlePartyListMoveNameMessageIDs[4],
                                     BATTLE_PARTY_LIST_TEXT_CENTER_X, 7, BATTLE_PARTY_LIST_COLOR_WHITE);
    newMove.pp = PML_MoveGetParam(work->param->move, MOVE_PARAM_PP);
    newMove.maxPp = newMove.pp;
    BattlePartyListBmp_PrintPlatePP(work, &newMove, 5);
}

static void BattlePartyListBmp_DrawForgetInfoPage(BattlePartyListWork *work) {
    u8 slot;

    work->flushList = sBattlePartyListConfirmForgetPageFlushOrder;
    BattlePartyListBmp_ClearPageWindows(work);
    BattlePartyListBmp_PrintName(work, 0, work->param->partyIndex, 0, 0);
    BattlePartyListBmp_PrintTypeLabel(work, 2, 0, 0);
    BattlePartyListBmp_PrintAccuracyLabel(work, 4);
    BattlePartyListBmp_PrintPowerLabel(work, 5);
    BattlePartyListBmp_PrintCategoryLabel(work, 9);
    slot = work->param->slot;
    if (slot < 4) {
        BattlePartyListMove *move =
            &work->pokemon[BattlePartyListMain_GetPartySlot(work, work->param->partyIndex)].moves[slot];

        BattlePartyListBmp_PrintMoveName(work, move->move, 1, sBattlePartyListMoveNameMessageIDs[slot], 0, 0,
                                         BATTLE_PARTY_LIST_COLOR_WHITE);
        BattlePartyListBmp_PrintAccuracy(work, 6, move->accuracy);
        BattlePartyListBmp_PrintPower(work, 7, move->power);
        BattlePartyListBmp_PrintMoveInfo(work, 8, move->move);
        BattlePartyListBmp_PrintCategory(work, 10, move->category);
        BattlePartyListBmp_PrintMovePP(work, 3, move->pp, move->maxPp);
    } else {
        u32 pp = PML_MoveGetParam(work->param->move, MOVE_PARAM_PP);

        BattlePartyListBmp_PrintMoveName(work, work->param->move, 1, sBattlePartyListMoveNameMessageIDs[4], 0, 0,
                                         BATTLE_PARTY_LIST_COLOR_WHITE);
        BattlePartyListBmp_PrintMoveInfo(work, 8, work->param->move);
        if (PML_MoveIsAlwaysHit(work->param->move) == TRUE) {
            BattlePartyListBmp_PrintAccuracy(work, 6, 0);
        } else {
            BattlePartyListBmp_PrintAccuracy(work, 6, PML_MoveGetParam(work->param->move, MOVE_PARAM_ACCURACY));
        }
        BattlePartyListBmp_PrintPower(work, 7, PML_MoveGetParam(work->param->move, MOVE_PARAM_POWER));
        BattlePartyListBmp_PrintCategory(work, 10, PML_MoveGetParam(work->param->move, MOVE_PARAM_CATEGORY));
        BattlePartyListBmp_PrintMovePP(work, 3, pp, pp);
    }
    BattlePartyListBmp_PrintForgetButton(work, 11);
}

static void BattlePartyListBmp_DrawPPRestorePage(BattlePartyListWork *work) {
    u32 i;

    work->flushList = sBattlePartyListPPRestorePageFlushOrder;
    BattlePartyListBmp_ClearPageWindows(work);
    BattlePartyListBmp_PrintName(work, 0, work->param->partyIndex, 0, 0);
    for (i = 0; i < 4; i++) {
        BattlePartyListMove *move =
            &work->pokemon[BattlePartyListMain_GetPartySlot(work, work->param->partyIndex)].moves[i];

        if (move->move == 0) {
            work->windows[1 + i].flushPending = TRUE;
            continue;
        }
        BattlePartyListBmp_PrintMoveName(work, move->move, 1 + i, sBattlePartyListMoveNameMessageIDs[i],
                                         BATTLE_PARTY_LIST_TEXT_CENTER_X, 7, BATTLE_PARTY_LIST_COLOR_WHITE);
        BattlePartyListBmp_PrintPlatePP(work, move, 1 + i);
    }
    if (GetItemParam(work->param->item, ITEM_PARAM_PP_RESTORE_ALL, work->param->heapId) == 0) {
        BattlePartyListBmp_PrintInfo(work, 104);
    }
}

void BattlePartyListBmp_OpenMessage(BattlePartyListWork *work) {
    BmpWindow_DrawFrame(work->messageWins[1].window, 2, 1, 14);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWins[1].window), 15);
    BattlePartyListBmp_StartMessageStream(work);
}

static void BattlePartyListBmp_StartMessageStream(BattlePartyListWork *work) {
    GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
    work->printStream = PrintStream_Create(work->messageWins[1].window, 0, 0, work->stringBuf, work->param->font,
                                           TextSpeed_GetCurrentWait(), work->tcbExManager, 10, work->param->heapId, 15);
    BmpWindow_Transfer(work->messageWins[1].window);
}

void BattlePartyListBmp_SetEmbargoMessage(BattlePartyListWork *work) {
    BattlePartyListPokemon *pokemon = &work->pokemon[BattlePartyListMain_GetPartySlot(work, work->param->partyIndex)];
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, 105);

    loadPokemonNicknameToStringBuffer(work->wordSet, 0, pokemon->pkm);
    loadMoveNameToStringBuffer(work->wordSet, 1, MOVE_EMBARGO);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuf, str);
    GFL_StringBufFree(str);
}

void BattlePartyListBmp_FlushWindows(BattlePartyListWork *work) {
    BattleAppTool_FlushPrintWindows(work->messageWins, work->printQueue, 2);
    BattleAppTool_FlushPrintWindows(work->windows, work->printQueue, work->windowCount);
}

void BattlePartyListBmp_TransferPage(BattlePartyListWork *work) {
    BattleAppTool_QueueWindowScreens(work->windows, work->flushList);
    BattlePartyListBmp_DrawInfoFrame(work);
}

void BattlePartyListBmp_DrawInfoFrame(BattlePartyListWork *work) {
    if (work->infoWindowFramePending == 1) {
        BmpWindow_DrawFrame(work->messageWins[0].window, 2, 1, 14);
        BattleAppTool_QueueWindowScreen(&work->messageWins[0]);
        work->infoWindowFramePending = 0;
    }
}
