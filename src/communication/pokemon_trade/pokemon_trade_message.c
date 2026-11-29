#include "types.h"
#include "app/ui/ui_scene.h"
#include "app/ui/ui_touch_bar.h"
#include "communication/pokemon_trade/pokemon_trade_2d.h"
#include "communication/pokemon_trade/pokemon_trade_3d.h"
#include "communication/pokemon_trade/pokemon_trade_local.h"
#include "communication/pokemon_trade/pokemon_trade_message.h"
#include "communication/pokemon_trade/pokemon_trade_negotiation.h"
#include "communication/pokemon_trade/pokemon_trade_proc.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "pml/pml_multi_cell_sprite.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_word_set.h"
#include "text/system/pokemon_trade.h"

// The trade's messages, menus and the panels that describe a Pokémon: its name, level, stats, moves and icons. The
// ROM names no file between pokemontrade_save.c and pokemontrade_3d.c, so the name is descriptive

static void PokemonTradeSave_DeleteTypeIconActor(PokemonTradeSprite *sprite);
static void PokemonTradeSave_CreateTypeIconActor(PokemonTradeSprite *sprite, PartyPkm *pkm, int index,
                                                 CellActorUnit *unit, int x, int y, u32 vramType, HeapID heapId);
static void PokemonTradeSave_DeleteStatusIconActor(PokemonTradeSprite *sprite);
static void PokemonTradeSave_CreateStatusIconActor(PokemonTradeSprite *sprite, PartyPkm *pkm, CellActorUnit *unit,
                                                   int x, int y, u32 vramType, HeapID heapId, u32 plttOffset);
static void PokemonTradeSave_PrintNickname(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, BOOL isEgg, BOOL speciesName,
                                           PokemonTradeWork *wk);
static void PokemonTradeSave_PrintDexNumber(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, BOOL isEgg,
                                            PokemonTradeWork *wk);
static void PokemonTradeSave_PrintSpeciesName(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, BOOL isEgg,
                                              PokemonTradeWork *wk);
static void PokemonTradeSave_PrintLevel(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, PokemonTradeWork *wk);
static void PokemonTradeSave_PrintGender(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, PokemonTradeWork *wk,
                                         BOOL light, BOOL speciesName);
static void PokemonTradeSave_PrintStatLabels(PartyPkm *pkm, BmpWin *window, int x, int y, PokemonTradeWork *wk);
static void PokemonTradeSave_PrintHeldItem(PartyPkm *pkm, BmpWin *window, int x, int y, PokemonTradeWork *wk);
static void PokemonTradeSave_PrintHpValues(PartyPkm *pkm, BmpWin *window, int x, int y, PokemonTradeWork *wk);
static void PokemonTradeSave_PrintStatValues(PartyPkm *pkm, BmpWin *window, int x, int y, PokemonTradeWork *wk);
static void PokemonTradeSave_PrintAbilityLabel(PartyPkm *pkm, BmpWin *window, int x, int y, PokemonTradeWork *wk);
static void PokemonTradeSave_PrintMoveNames(PartyPkm *pkm, BmpWin *window, int x, int y, PokemonTradeWork *wk);
static void PokemonTradeSave_PrintNatureName(PartyPkm *pkm, BmpWin *window, int x, int y, PokemonTradeWork *wk);
static void PokemonTradeSave_PrintExperience(PartyPkm *pkm, BmpWin *window, int x, int y, PokemonTradeWork *wk);
static void PokemonTradeSave_DeleteTypeIcons(PokemonTradeWork *wk);
static void PokemonTradeSave_PrepareSummaryWindow(PokemonTradeWork *wk, PartyPkm *pkm, int side, BOOL reload);
static void PokemonTradeSave_CreateTypeIcons(PokemonTradeWork *wk, PartyPkm *pkm, int *icons);
static void PokemonTradeSave_ToggleTypeIconSet(PokemonTradeWork *wk, PartyPkm *pkm);
static void PokemonTradeSave_VBlankSetupWindowRegs(TCB *tcb, void *work);

static void PokemonTradeSave_DeleteTypeIconActor(PokemonTradeSprite *sprite) {
    if (sprite->actor != NULL) {
        CellActor_Delete(sprite->actor);
        sprite->actor = NULL;
        UIObjResource_Free(&sprite->res);
    }
}

// A type icon of the Pokémon: its first type (0) or its second (1)
static void PokemonTradeSave_CreateTypeIconActor(PokemonTradeSprite *sprite, PartyPkm *pkm, int index,
                                                 CellActorUnit *unit, int x, int y, u32 vramType, HeapID heapId) {
    UIObjResourceSetup param;
    u8 type = PokemonParty_GetParam(pkm, PKM_PARAM_TYPE1 + index, NULL);
    param.vramType = vramType;
    param.flags = 0;
    param.arcId = getUINarcIdx();
    param.paletteFile = AppMenuCommon_GetTypeIconPaletteFile();
    param.charFile = AppMenuCommon_GetTypeIconCharFile(type);
    param.cellFile = AppMenuCommon_GetTypeIconCellFile(2);
    param.animFile = AppMenuCommon_GetTypeIconAnimFile(2);
    param.paletteOffset = 8;
    param.paletteStart = 0;
    param.paletteCount = 3;
    UIObjResource_Load(&sprite->res, &param, unit, heapId);
    sprite->actor = UIObjResource_CreateActor(&sprite->res, unit, x, y, 0, heapId);
    CellActor_SetPalette(sprite->actor, AppMenuCommon_GetTypeIconPaletteIndex(type), 1);
}

static void PokemonTradeSave_DeleteStatusIconActor(PokemonTradeSprite *sprite) {
    if (sprite->actor != NULL) {
        CellActor_Delete(sprite->actor);
        sprite->actor = NULL;
        UIObjResource_Free(&sprite->res);
    }
}

// The icon of the Poké Ball the Pokémon was caught in
static void PokemonTradeSave_CreateStatusIconActor(PokemonTradeSprite *sprite, PartyPkm *pkm, CellActorUnit *unit,
                                                   int x, int y, u32 vramType, HeapID heapId, u32 plttOffset) {
    UIObjResourceSetup param;
    u32 ball = PokemonParty_GetParam(pkm, PKM_PARAM_POKEBALL, NULL);
    PokemonTradeSave_DeleteStatusIconActor(sprite);
    param.vramType = vramType;
    param.flags = 0;
    param.arcId = getUINarcIdx();
    param.paletteFile = AppMenuCommon_GetBallPaletteFile(ball);
    param.charFile = AppMenuCommon_GetBallCharFile(ball);
    param.cellFile = AppMenuCommon_GetBallCellFile(ball, 2);
    param.animFile = AppMenuCommon_GetBallAnimFile(ball, 2);
    param.paletteOffset = plttOffset;
    param.paletteStart = 0;
    param.paletteCount = 1;
    UIObjResource_Load(&sprite->res, &param, unit, heapId);
    sprite->actor = UIObjResource_CreateActor(&sprite->res, unit, x, y, 0, heapId);
}

// Opens the message window with wk->strbuf, printed a character at a time or all at once
void PokemonTradeSave_OpenMessageWindow(PokemonTradeWork *wk, BOOL instant, u32 x, u32 y, u32 width, u32 height) {
    BmpWin *window;
    PokemonTradeSave_CloseMessageWindow(wk);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x1c0, 0x20, wk->heapId);
    window = BmpWindow_CreateDynamic(6, x, y, width, height, 14, 0);
    wk->msgWindow = window;
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 15);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    if (!instant) {
        wk->printStream = PrintStream_Create(window, 0, 0, wk->stringBuffer, wk->font, TextSpeed_GetCurrentWait(),
                                             wk->tcbEx, 2, wk->heapId, 15);
        AppPrintSystemCommon_Init(&wk->printWait, 2);
    } else {
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 0, 0, wk->stringBuffer, wk->font);
    }
    BmpWindow_DrawFrame(window, 1, wk->cursorImage, 15);
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(6);
}

// Opens the message window at the top or the bottom of the lower screen
void PokemonTradeSave_OpenMessageWindowAtPosition(PokemonTradeWork *wk, BOOL instant, BOOL bottom) {
    if (bottom) {
        PokemonTradeSave_OpenMessageWindow(wk, instant, 1, 18, 30, 4);
    } else {
        PokemonTradeSave_OpenMessageWindow(wk, instant, 1, 1, 30, 4);
    }
}

void PokemonTradeSave_OpenMessageWindowTop(PokemonTradeWork *wk) {
    PokemonTradeSave_OpenMessageWindowAtPosition(wk, FALSE, FALSE);
}

// Shows the waiting icon in the message window
void PokemonTradeSave_ShowTimeIcon(PokemonTradeWork *wk) {
    if (wk->waitIcon != NULL) {
        WaitIcon_Free(wk->waitIcon);
        wk->waitIcon = NULL;
    }
    wk->waitIcon = WaitIcon_CreateTCBEx(wk->tcbEx, wk->msgWindow, 15, 16, wk->heapId);
}

void PokemonTradeSave_CloseMessageWindow(PokemonTradeWork *wk) {
    if (wk->waitIcon != NULL) {
        WaitIcon_Free(wk->waitIcon);
        wk->waitIcon = NULL;
    }
    if (wk->msgWindow != NULL) {
        BmpWindow_Free(wk->msgWindow);
        wk->msgWindow = NULL;
    }
}

// Closes the message window, clearing it from the screen
void PokemonTradeSave_CloseMessageWindowClear(PokemonTradeWork *wk) {
    if (wk->waitIcon != NULL) {
        WaitIcon_Free(wk->waitIcon);
        wk->waitIcon = NULL;
    }
    if (wk->msgWindow != NULL) {
        BmpWindow_ClearScreen(wk->msgWindow);
        GFL_BGSystemQueueScriptLoad(6);
        BmpWindow_ClearFrame(wk->msgWindow, 2);
        BmpWindow_Free(wk->msgWindow);
        wk->msgWindow = NULL;
    }
}

void PokemonTradeSave_CreateMessageResources(PokemonTradeWork *wk) {
    wk->wordSet = GFL_WordSetSystemCreateDefault(wk->heapId);
    wk->msgData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEMON_TRADE, wk->heapId);
    wk->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, wk->heapId);
    wk->drawString = GFL_StringBufCreate(128, wk->heapId);
    wk->drawTemplate = GFL_StringBufCreate(128, wk->heapId);
    wk->stringBuffer = GFL_StringBufCreate(128, wk->heapId);
    wk->stringBufferTemplate = GFL_StringBufCreate(128, wk->heapId);
    wk->printQueue = PrintQueue_CreateDefault(wk->heapId);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    wk->tcbEx = GFL_TCBExManagerCreate(wk->heapId, wk->heapId, 2, 0);
    wk->keyCursor = KeyCursor_Create(15, 1, 0, wk->heapId);
    wk->taskMenuResource = AppTaskMenuResource_Create(6, 9, wk->font, wk->printQueue, wk->heapId);
}

void PokemonTradeSave_DeleteMessageResources(PokemonTradeWork *wk) {
    int i;
    GFL_VBlankResetCallback();
    if (wk->tcbEx != NULL) {
        KeyCursor_Free(wk->keyCursor);
        PokemonTradeSave_CloseMessageWindow(wk);
        PokemonTradeSave_CloseTaskMenu(wk);
        if (wk->printStream != NULL) {
            PrintStream_Delete(wk->printStream);
            wk->printStream = NULL;
        }
        if (wk->menuWin != NULL) {
            AppTaskMenuWindow_Free(wk->menuWin);
            wk->menuWin = NULL;
        }
        if (wk->taskMenuResource != NULL) {
            AppTaskMenuResource_Free(wk->taskMenuResource);
            wk->taskMenuResource = NULL;
        }
        if (wk->summaryWindow != NULL) {
            BmpWindow_Free(wk->summaryWindow);
            wk->summaryWindow = NULL;
        }
        for (i = 0; i < 2; i++) {
            if (wk->sideWindows[i] != NULL) {
                BmpWindow_Free(wk->sideWindows[i]);
                wk->sideWindows[i] = NULL;
            }
        }
        GFL_WordSetSystemFree(wk->wordSet);
        GFL_MessageDataFree(wk->msgData);
        GFL_FontFree(wk->font);
        GFL_StringBufFree(wk->drawString);
        GFL_StringBufFree(wk->drawTemplate);
        GFL_StringBufFree(wk->stringBuffer);
        GFL_StringBufFree(wk->stringBufferTemplate);
        PrintQueue_Clear(wk->printQueue);
        PrintQueue_Free(wk->printQueue);
        GFL_TCBExManagerFree(wk->tcbEx);
        wk->tcbEx = NULL;
    }
}

// Whether the message has finished printing
BOOL PokemonTradeSave_IsMessagePrintDone(PokemonTradeWork *wk) {
    BOOL done = TRUE;
    if (wk->printStream != NULL) {
        if (wk->msgWindow != NULL) {
            KeyCursor_Update(wk->keyCursor, wk->printStream, wk->msgWindow);
        }
        done = AppPrintSystemCommon_Update(&wk->printWait, wk->printStream);
        if (done && wk->printStream != NULL) {
            PrintStream_Delete(wk->printStream);
            wk->printStream = NULL;
        }
    }
    return done;
}

void PokemonTradeSave_CloseTaskMenu(PokemonTradeWork *wk) {
    if (wk->menu != NULL) {
        G2_BlendNone();
        AppTaskMenu_Free(wk->menu);
        wk->menu = NULL;
    }
}

// Opens a menu of the messages in items, item 5 being the one that B picks
void PokemonTradeSave_OpenTaskMenuAt(PokemonTradeWork *wk, const u32 *items, int count, u32 right, u32 bottom) {
    AppTaskMenuInit setup;
    int i;
    setup.heapId = wk->heapId;
    setup.itemCount = count;
    setup.items = wk->menuItems;
    setup.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    setup.x = right;
    setup.y = bottom;
    setup.width = 13;
    setup.height = 3;
    for (i = 0; i < count; i++) {
        wk->menuItems[i].str = GFL_StringBufCreate(100, wk->heapId);
        GFL_MessageDataLoadStringBuffer(wk->msgData, items[i], wk->menuItems[i].str);
        wk->menuItems[i].color = PRINT_COLOR(14, 15, 3);
        if (items[i] == PokemonTrade_Text_Cancel) {
            wk->menuItems[i].type = APP_TASKMENU_ITEM_RETURN;
        } else {
            wk->menuItems[i].type = 0;
        }
    }
    wk->menu = AppTaskMenu_Create(&setup, wk->taskMenuResource);
    for (i = 0; i < count; i++) {
        GFL_StringBufFree(wk->menuItems[i].str);
    }
}

void PokemonTradeSave_OpenTaskMenu(PokemonTradeWork *wk, const u32 *items, int count) {
    if (count == 1) {
        PokemonTradeSave_OpenTaskMenuAt(wk, items, count, 32, 21);
    } else {
        PokemonTradeSave_OpenTaskMenuAt(wk, items, count, 32, 24);
    }
}

// The Pokémon's name: its nickname or its species, or "Egg"
static void PokemonTradeSave_PrintNickname(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, BOOL isEgg, BOOL speciesName,
                                           PokemonTradeWork *wk) {
    if (!isEgg) {
        if (speciesName) {
            GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_Empty_16, wk->drawTemplate);
            setPartyPokemonSpeciesNameToStringBuffer(wk->wordSet, 0, pkm);
        } else {
            GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_Empty_17, wk->drawTemplate);
            loadPokemonNicknameToStringBuffer(wk->wordSet, 0, pkm);
        }
        GFL_WordSetFormatStringBuffer(wk->wordSet, wk->drawString, wk->drawTemplate);
    } else {
        GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_Egg, wk->drawString);
    }
    GFL_TextRendererDrawToBitmap(bitmap, x, y, wk->drawString, wk->font);
}

// The Pokédex number, regional or national
static void PokemonTradeSave_PrintDexNumber(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, BOOL isEgg,
                                            PokemonTradeWork *wk) {
    if (!isEgg) {
        u32 number = PokemonParty_GetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL);
        if (!wk->nationalDex) {
            u16 *table = PML_PersonalLoadRegionalDexTable(wk->heapId, 0);
            number = table[number];
            GFL_HeapFree(table);
        }
        if (number == 999) {
            GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_Empty_52, wk->drawString);
        } else {
            WordSetNumber(wk->wordSet, 1, number, 3, 1, TRUE);
            GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_No_2, wk->drawTemplate);
            GFL_WordSetFormatStringBuffer(wk->wordSet, wk->drawString, wk->drawTemplate);
        }
        GFL_TextRendererDrawToBitmap(bitmap, x, y, wk->drawString, wk->font);
    }
}

// The species's name
static void PokemonTradeSave_PrintSpeciesName(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, BOOL isEgg,
                                              PokemonTradeWork *wk) {
    if (!isEgg) {
        GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_Empty_16, wk->drawTemplate);
        setPartyPokemonSpeciesNameToStringBuffer(wk->wordSet, 0, pkm);
        GFL_WordSetFormatStringBuffer(wk->wordSet, wk->drawString, wk->drawTemplate);
        GFL_TextRendererDrawToBitmap(bitmap, x, y, wk->drawString, wk->font);
    }
}

// The level
static void PokemonTradeSave_PrintLevel(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, PokemonTradeWork *wk) {
    // The species is read and left unused
    PokemonParty_GetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL);
    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_Lv, wk->drawTemplate);
    WordSetNumber(wk->wordSet, 0, PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL), 3, 1, TRUE);
    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->drawString, wk->drawTemplate);
    GFL_TextRendererDrawToBitmap(bitmap, x, y, wk->drawString, wk->font);
}

// The sex's symbol, in the colors of a light or a dark background. A Nidoran's name already shows it, unless the
// name shown is the nickname
static void PokemonTradeSave_PrintGender(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, PokemonTradeWork *wk,
                                         BOOL light, BOOL speciesName) {
    int sex = PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL);
    u32 showSex = PokemonParty_GetParam(pkm, PKM_PARAM_NIDORAN_NICKNAME, NULL);
    u32 species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    u16 color;
    if (sex > GENDER_FEMALE || !showSex) {
        return;
    }
    if (speciesName && species == SPECIES_NIDORAN_F) {
        return;
    }
    if (speciesName && species == SPECIES_NIDORAN_M) {
        return;
    }
    if (light) {
        if (sex == GENDER_FEMALE) {
            color = PRINT_COLOR(12, 13, 0);
        } else {
            color = PRINT_COLOR(14, 15, 0);
        }
    } else {
        if (sex == GENDER_FEMALE) {
            color = PRINT_COLOR(3, 4, 0);
        } else {
            color = PRINT_COLOR(5, 6, 0);
        }
    }
    GFL_MessageDataLoadStringBuffer(wk->msgData, sex + 46, wk->drawString);
    GFL_TextRendererDrawToBitmapEx(bitmap, x, y, wk->drawString, wk->font, color);
}

// The labels of the stats
static void PokemonTradeSave_PrintStatLabels(PartyPkm *pkm, BmpWin *window, int x, int y, PokemonTradeWork *wk) {
    int i;
    for (i = 0; i < 6; i++) {
        GFL_MessageDataLoadStringBuffer(wk->msgData, i + 30, wk->drawString);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x, y + i * 16, wk->drawString, wk->font);
    }
}

// The held item
static void PokemonTradeSave_PrintHeldItem(PartyPkm *pkm, BmpWin *window, int x, int y, PokemonTradeWork *wk) {
    u32 item;
    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_Empty_23, wk->drawTemplate);
    item = PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
    if (item != 0) {
        loadItemNameToStringBuffer(wk->wordSet, 0, item);
        GFL_WordSetFormatStringBuffer(wk->wordSet, wk->drawString, wk->drawTemplate);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x, y, wk->drawString, wk->font);
    }
}

// The HP and the maximum
static void PokemonTradeSave_PrintHpValues(PartyPkm *pkm, BmpWin *window, int x, int y, PokemonTradeWork *wk) {
    u32 hp, maxHp;
    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_Empty_19, wk->drawTemplate);
    hp = PokemonParty_GetParam(pkm, PKM_PARAM_HP, NULL);
    maxHp = PokemonParty_GetParam(pkm, PKM_PARAM_MAX_HP, NULL);
    WordSetNumber(wk->wordSet, 0, hp, 3, 1, TRUE);
    WordSetNumber(wk->wordSet, 1, maxHp, 3, 1, TRUE);
    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->drawString, wk->drawTemplate);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x, y, wk->drawString, wk->font);
}

// The other stats
static void PokemonTradeSave_PrintStatValues(PartyPkm *pkm, BmpWin *window, int x, int y, PokemonTradeWork *wk) {
    int i = 0;
    u32 params[] = { PKM_PARAM_ATTACK, PKM_PARAM_DEFENSE, PKM_PARAM_SP_ATTACK, PKM_PARAM_SP_DEFENSE, PKM_PARAM_SPEED };
    for (; i < 5; i++) {
        GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_Empty_20, wk->drawTemplate);
        WordSetNumber(wk->wordSet, 0, PokemonParty_GetParam(pkm, params[i], NULL), 3, 1, TRUE);
        GFL_WordSetFormatStringBuffer(wk->wordSet, wk->drawString, wk->drawTemplate);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x, y + i * 16, wk->drawString, wk->font);
    }
}

// The label of the moves
static void PokemonTradeSave_PrintAbilityLabel(PartyPkm *pkm, BmpWin *window, int x, int y, PokemonTradeWork *wk) {
    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_MovesLearned, wk->drawString);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x, y, wk->drawString, wk->font);
}

// The moves
static void PokemonTradeSave_PrintMoveNames(PartyPkm *pkm, BmpWin *window, int x, int y, PokemonTradeWork *wk) {
    int i;
    for (i = 0; i < 4; i++) {
        u32 move = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + i, NULL);
        if (move != 0) {
            GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_Empty_24, wk->drawTemplate);
            loadMoveNameToStringBuffer(wk->wordSet, 0, move);
            GFL_WordSetFormatStringBuffer(wk->wordSet, wk->drawString, wk->drawTemplate);
            GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x, y + i * 16, wk->drawString, wk->font);
        }
    }
}

// The nature
static void PokemonTradeSave_PrintNatureName(PartyPkm *pkm, BmpWin *window, int x, int y, PokemonTradeWork *wk) {
    MsgData *msgData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_NATURES, wk->heapId);
    GFL_MessageDataLoadStringBuffer(msgData, PokemonParty_GetNature(pkm), wk->drawString);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x, y, wk->drawString, wk->font);
    GFL_MessageDataFree(msgData);
}

// The ability
static void PokemonTradeSave_PrintExperience(PartyPkm *pkm, BmpWin *window, int x, int y, PokemonTradeWork *wk) {
    GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_Empty_22, wk->drawTemplate);
    loadAbilityNameToStringBuffer(wk->wordSet, 0, PokemonParty_GetParam(pkm, PKM_PARAM_ABILITY, NULL));
    GFL_WordSetFormatStringBuffer(wk->wordSet, wk->drawString, wk->drawTemplate);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x, y, wk->drawString, wk->font);
}

// The panel of a side's Pokémon on the upper screen: its name, sex, level, item and ball
void PokemonTradeSave_DrawOfferCardWindow(PokemonTradeWork *wk, int side, PartyPkm *pkm) {
    int windowX[] = { 1, 18 };
    int ballX[] = { 0, 136 };
    int ballPalette[] = { 12, 5 };
    BOOL isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1c0, 0x20, wk->heapId);
    if (wk->sideWindows[side] != NULL) {
        BmpWindow_Free(wk->sideWindows[side]);
    }
    wk->sideWindows[side] = BmpWindow_CreateDynamic(3, windowX[side], 1, 14, 20, 14, 0);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    PokemonTradeSave_PrintNickname(pkm, BmpWindow_GetBitmap(wk->sideWindows[side]), 16, 0, isEgg,
                                   PokemonTrade_IsWifiMode(wk), wk);
    if (!isEgg) {
        PokemonTradeSave_PrintGender(pkm, BmpWindow_GetBitmap(wk->sideWindows[side]), 80, 0, wk, FALSE,
                                     PokemonTrade_IsWifiMode(wk));
        GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
        PokemonTradeSave_PrintLevel(pkm, BmpWindow_GetBitmap(wk->sideWindows[side]), 16, 19, wk);
        PokemonTradeSave_PrintHeldItem(pkm, wk->sideWindows[side], 16, 128, wk);
        PokemonTradeSave_CreateStatusIconActor(&wk->ballIcons[side + 1], pkm, wk->cellActorUnit, ballX[side] + 16, 16,
                                               0, wk->heapId, ballPalette[side]);
        CellActor_SetBgPriority(wk->ballIcons[side + 1].actor, 1);
    } else {
        PokemonTradeSave_DeleteStatusIconActor(&wk->ballIcons[side + 1]);
    }
    BmpWindow_FlushChar(wk->sideWindows[side]);
    BmpWindow_FlushMap(wk->sideWindows[side]);
    GFL_BGSystemQueueScriptLoad(3);
}

void PokemonTradeSave_DeleteOfferStatusIcons(PokemonTradeWork *wk) {
    int i;
    for (i = 0; i < 3; i++) {
        PokemonTradeSave_DeleteStatusIconActor(&wk->ballIcons[i]);
    }
}

static void PokemonTradeSave_DeleteTypeIcons(PokemonTradeWork *wk) {
    int i;
    for (i = 0; i < 4; i++) {
        PokemonTradeSave_DeleteTypeIconActor(&wk->typeIcons[i]);
    }
}

// Closes the summary
void PokemonTradeSave_CloseSummaryPage(PokemonTradeWork *wk, BOOL hideWindows) {
    PokemonTrade2D_DeleteMarkingIcon(&wk->infoIcons[1]);
    PokemonTrade2D_DeleteMarkingIcon(&wk->infoIcons[2]);
    PokemonTrade2D_DeleteSummaryIcons(wk);
    if (hideWindows) {
        GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    }
    PokemonTradeSave_DeleteOfferStatusIcons(wk);
    PokemonTradeSave_DeleteTypeIcons(wk);
    PokemonTrade2D_DeleteMarkingIcon(&wk->infoIcons[0]);
    PokemonTrade2D_DeleteTouchbarActors(wk);
    PokemonTrade3D_DeleteMultiCellSpriteSlot(wk, 0);
    PokemonTrade3D_DeleteMultiCellSpriteSlot(wk, 1);
    BmpWindow_ClearScreen(wk->summaryWindow);
    BmpWindow_Free(wk->summaryWindow);
    wk->summaryWindow = NULL;
    PokemonTrade2D_NoOp(wk);
}

// Opens the summary of the Pokémon
void PokemonTradeSave_OpenSummaryScreen(PokemonTradeWork *wk, PartyPkm *pkm) {
    GFL_BGSystemSetBGEnabled(3, FALSE);
    PokemonTrade3D_RemoveCurrentUnit(wk);
    PokemonTradeSave_CloseMessageWindowClear(wk);
    PokemonTradeSave_DeleteOfferCardWindow(wk, 0);
    PokemonTradeSave_DeleteOfferCardWindow(wk, 1);
    PokemonTrade2D_LoadMainPalette(wk);
    PokemonTradeSave_ShowSummaryMon(wk, pkm, 0, TRUE);
    if (!PokemonTrade_IsNegotiationType(wk)) {
        PokemonTrade2D_CreateTouchbarActors(wk);
        PokemonTrade2D_LoadSubBackgroundGfx(wk);
        GFL_BGSystemSetEnabledBGsA(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
        GFL_BGSystemSetEnabledBGsB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 |
                                   GX_PLANEMASK_OBJ);
        G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR,
                                GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ, -8);
        wk->windowSetupPending = 1;
        GFL_VBlankTCBAdd(PokemonTradeSave_VBlankSetupWindowRegs, wk, 0);
    }
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_RETURN, TRUE);
}

// The page of the Pokémon's summary on the lower screen: its stats (0) or its moves (1)
void PokemonTradeSave_DrawSummaryPage(PokemonTradeWork *wk, int page, PartyPkm *pkm) {
    int windowX[] = { 0, 16 };
    int ballX[] = { 0, 128 };
    int side = 0;
    BOOL isEgg;
    if (wk->touchX < 128) {
        side = 1;
    }
    PokemonTrade2D_UploadWindowPalette(wk, 11, 4);
    if (wk->summaryWindow != NULL) {
        BmpWindow_Free(wk->summaryWindow);
    }
    wk->summaryWindow = BmpWindow_CreateDynamic(6, windowX[side], 0, 16, 18, 11, 0);
    GFL_TextRndUpdateColorIndexLUT(14, 15, 0);
    isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    if (page == 0) {
        PokemonTradeSave_PrintNickname(pkm, BmpWindow_GetBitmap(wk->summaryWindow), 32, 0, isEgg, FALSE, wk);
        if (!isEgg) {
            PokemonTradeSave_PrintLevel(pkm, BmpWindow_GetBitmap(wk->summaryWindow), 32, 16, wk);
            PokemonTradeSave_PrintStatLabels(pkm, wk->summaryWindow, 8, 32, wk);
            PokemonTradeSave_PrintHeldItem(pkm, wk->summaryWindow, 24, 128, wk);
            PokemonTradeSave_PrintHpValues(pkm, wk->summaryWindow, 64, 32, wk);
            PokemonTradeSave_PrintStatValues(pkm, wk->summaryWindow, 80, 48, wk);
            PokemonTradeSave_PrintGender(pkm, BmpWindow_GetBitmap(wk->summaryWindow), 96, 0, wk, FALSE, FALSE);
            PokemonTrade2D_CreateMarkingIcon(wk, side, pkm);
            PokemonTrade2D_CreatePokerusIcon(wk, side, 0, pkm);
            PokemonTradeSave_CreateStatusIconActor(&wk->ballIcons[0], pkm, wk->cellActorUnit, ballX[side] + 16, 16, 1,
                                                   wk->heapId, 13);
        } else {
            PokemonTradeSave_DeleteStatusIconActor(&wk->ballIcons[0]);
        }
    } else {
        PokemonTradeSave_DeleteStatusIconActor(&wk->ballIcons[0]);
        PokemonTrade2D_DeleteMarkingIcon(&wk->infoIcons[0]);
        PokemonTrade2D_DeleteMarkingIcon(&wk->infoIcons[1]);
        PokemonTrade2D_DeleteMarkingIcon(&wk->infoIcons[2]);
        if (!isEgg) {
            PokemonTradeSave_PrintAbilityLabel(pkm, wk->summaryWindow, 8, 0, wk);
            PokemonTradeSave_PrintMoveNames(pkm, wk->summaryWindow, 16, 16, wk);
            GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_Nature, wk->drawString);
            GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(wk->summaryWindow), 8, 80, wk->drawString, wk->font);
            PokemonTradeSave_PrintNatureName(pkm, wk->summaryWindow, 16, 96, wk);
            GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_Ability, wk->drawString);
            GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(wk->summaryWindow), 8, 112, wk->drawString, wk->font);
            PokemonTradeSave_PrintExperience(pkm, wk->summaryWindow, 16, 128, wk);
        }
    }
    PokemonTrade2D_LoadSummaryBackground(wk, side, page);
    BmpWindow_FlushMap(wk->summaryWindow);
    BmpWindow_FlushChar(wk->summaryWindow);
    GFL_BGSystemQueueScriptLoad(6);
}

static void PokemonTradeSave_PrepareSummaryWindow(PokemonTradeWork *wk, PartyPkm *pkm, int side, BOOL reload) {
    PokemonTrade3D_DeleteMultiCellSpriteSlot(wk, side);
    if (wk->summaryWindow != NULL) {
        BmpWindow_Free(wk->summaryWindow);
    }
}

// The type icons, on the page that icons gives: the two to show, then the two to hide
static void PokemonTradeSave_CreateTypeIcons(PokemonTradeWork *wk, PartyPkm *pkm, int *icons) {
    PokemonTradeSave_DeleteTypeIconActor(&wk->typeIcons[icons[0]]);
    PokemonTradeSave_DeleteTypeIconActor(&wk->typeIcons[icons[1]]);
    PokemonTradeSave_CreateTypeIconActor(&wk->typeIcons[icons[0]], pkm, 0, wk->cellActorUnit, 176, 95, 0, wk->heapId);
    if (PokemonParty_GetParam(pkm, PKM_PARAM_TYPE1, NULL) != PokemonParty_GetParam(pkm, PKM_PARAM_TYPE2, NULL)) {
        PokemonTradeSave_CreateTypeIconActor(&wk->typeIcons[icons[1]], pkm, 1, wk->cellActorUnit, 210, 95, 0,
                                             wk->heapId);
    }
    if (wk->typeIcons[icons[2]].actor != NULL) {
        CellActor_SetVisible(wk->typeIcons[icons[2]].actor, FALSE);
    }
    if (wk->typeIcons[icons[3]].actor != NULL) {
        CellActor_SetVisible(wk->typeIcons[icons[3]].actor, FALSE);
    }
}

// Draws the type icons on the other page, and turns to it
static void PokemonTradeSave_ToggleTypeIconSet(PokemonTradeWork *wk, PartyPkm *pkm) {
    if (wk->typeIconPage) {
        int icons[] = { 0, 1, 2, 3 };
        PokemonTradeSave_CreateTypeIcons(wk, pkm, icons);
        wk->typeIconPage = 0;
    } else {
        int icons[] = { 2, 3, 0, 1 };
        PokemonTradeSave_CreateTypeIcons(wk, pkm, icons);
        wk->typeIconPage = 1;
    }
}

// The summary of a side's Pokémon on the upper screen, with its sprite
void PokemonTradeSave_ShowSummaryMon(PokemonTradeWork *wk, PartyPkm *pkm, int side, BOOL reload) {
    int i;
    VecFx32 pos;
    BOOL isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    PokemonTradeSave_PrepareSummaryWindow(wk, pkm, side, reload);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1c0, 0x20, wk->heapId);
    if (wk->multiCellSprite[side] == NULL) {
        PokemonTrade3D_AddPokemonMultiCellSprite(wk, side, 1, pkm, 0);
    } else if (reload) {
        PokemonTrade3D_AddPokemonMultiCellSprite(wk, side, 1, pkm, 0);
    }
    pos.x = FX32_CONST(56);
    pos.y = FX32_CONST(4);
    pos.z = 0;
    MultiCellSprite_SetPosition(wk->multiCellSprite[side], &pos);
    MultiCellSprite_Show(wk->multiCellSprite[side]);
    if (wk->multiCellSprite[1 - side] != NULL) {
        MultiCellSprite_Hide(wk->multiCellSprite[1 - side]);
    }
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    wk->summaryWindow = BmpWindow_CreateDynamic(3, 1, 0, 31, 24, 14, 0);
    PokemonTradeSave_PrintNickname(pkm, BmpWindow_GetBitmap(wk->summaryWindow), 16, 0, isEgg, FALSE, wk);
    if (!isEgg) {
        PokemonTradeSave_PrintDexNumber(pkm, BmpWindow_GetBitmap(wk->summaryWindow), 0, 16, isEgg, wk);
        PokemonTradeSave_PrintSpeciesName(pkm, BmpWindow_GetBitmap(wk->summaryWindow), 56, 16, isEgg, wk);
        PokemonTradeSave_PrintLevel(pkm, BmpWindow_GetBitmap(wk->summaryWindow), 96, 0, wk);
        PokemonTradeSave_PrintGender(pkm, BmpWindow_GetBitmap(wk->summaryWindow), 80, 0, wk, FALSE, FALSE);
        PokemonTradeSave_PrintStatLabels(pkm, wk->summaryWindow, 0, 32, wk);
        for (i = 0; i < 2; i++) {
            GFL_MessageDataLoadStringBuffer(wk->msgData, i + 36, wk->drawString);
            GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(wk->summaryWindow), 0, i * 16 + 136, wk->drawString,
                                         wk->font);
        }
        PokemonTradeSave_PrintHpValues(pkm, wk->summaryWindow, 56, 32, wk);
        PokemonTradeSave_PrintStatValues(pkm, wk->summaryWindow, 72, 48, wk);
        PokemonTradeSave_PrintNatureName(pkm, wk->summaryWindow, 56, 136, wk);
        PokemonTradeSave_PrintExperience(pkm, wk->summaryWindow, 56, 152, wk);
        PokemonTradeSave_PrintHeldItem(pkm, wk->summaryWindow, 40, 168, wk);
        PokemonTradeSave_PrintAbilityLabel(pkm, wk->summaryWindow, 152, 113, wk);
        PokemonTradeSave_PrintMoveNames(pkm, wk->summaryWindow, 152, 128, wk);
        PokemonTradeSave_ToggleTypeIconSet(wk, pkm);
        PokemonTrade2D_CreateMarkingIcon(wk, 2, pkm);
        PokemonTradeSave_CreateStatusIconActor(&wk->ballIcons[0], pkm, wk->cellActorUnit, 12, 7, 0, wk->heapId, 12);
    } else {
        if (wk->infoIcons[0].actor != NULL) {
            CellActor_SetVisible(wk->infoIcons[0].actor, FALSE);
        }
        PokemonTradeSave_DeleteTypeIcons(wk);
        PokemonTradeSave_DeleteOfferStatusIcons(wk);
    }
    PokemonTrade2D_CreateSummaryIcons(wk, pkm, isEgg);
    PokemonTrade2D_CreatePokerusIcon(wk, 0, 1, pkm);
    BmpWindow_FlushMap(wk->summaryWindow);
    BmpWindow_FlushChar(wk->summaryWindow);
    GFL_BGSystemQueueScriptLoad(3);
}

// Closes a side's panel on the upper screen
void PokemonTradeSave_DeleteOfferCardWindow(PokemonTradeWork *wk, int side) {
    if (wk->sideWindows[side] != NULL) {
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->sideWindows[side]), 0);
        BmpWindow_ClearScreen(wk->sideWindows[side]);
        BmpWindow_Free(wk->sideWindows[side]);
        GFL_BGSystemQueueScriptLoad(3);
        wk->sideWindows[side] = NULL;
        PokemonTradeSave_DeleteStatusIconActor(&wk->ballIcons[side + 1]);
    }
}

// Closes the page of the summary
void PokemonTradeSave_CloseSummaryWindow(PokemonTradeWork *wk, BOOL clear) {
    PokemonTradeSave_DeleteStatusIconActor(&wk->ballIcons[0]);
    PokemonTrade2D_DeleteMarkingIcon(&wk->infoIcons[0]);
    PokemonTrade2D_DeleteMarkingIcon(&wk->infoIcons[1]);
    PokemonTrade2D_DeleteMarkingIcon(&wk->infoIcons[2]);
    if (wk->summaryWindow != NULL) {
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->summaryWindow), 0);
        if (clear) {
            BmpWindow_ClearScreen(wk->summaryWindow);
            BmpWindow_FlushChar(wk->summaryWindow);
        }
        BmpWindow_Free(wk->summaryWindow);
        wk->summaryWindow = NULL;
    }
}

// The panels of a negotiation: each player's name and the Pokémon they offer
void PokemonTradeSave_DrawOfferListWindows(PokemonTradeWork *wk, u32 unused) {
    int i, j;
    PlayerInfo *infos[2];
    PokemonTrade2D_CreateOfferWindows(wk);
    infos[0] = wk->partnerInfo;
    infos[1] = wk->myInfo;
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    for (i = 0; i < 2; i++) {
        GFL_MessageDataLoadStringBuffer(wk->msgData, PokemonTrade_Text_Empty_51, wk->drawTemplate);
        copyVarForText(wk->wordSet, 0, infos[i]);
        GFL_WordSetFormatStringBuffer(wk->wordSet, wk->drawString, wk->drawTemplate);
        GFL_TextRendererDrawToBitmap(wk->negotiationBitmaps[i * 4], 0, 0, wk->drawString, wk->font);
    }
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    for (i = 0; i < 2; i++) {
        GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
        for (j = 0; j < 3; j++) {
            PartyPkm *pkm = wk->negotiationPkm[1 - i][j];
            if (wk->negotiationSlot[1 - i][j] != -1) {
                BOOL isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
                PokemonTrade2D_CreateOfferIconActor(wk, i, j, pkm, 0, 1);
                PokemonTradeSave_PrintNickname(pkm, wk->negotiationBitmaps[i * 4 + 1 + j], 0, 0, isEgg,
                                               PokemonTrade_IsWifiMode(wk), wk);
                if (!isEgg) {
                    PokemonTradeSave_PrintGender(pkm, wk->negotiationBitmaps[i * 4 + 1 + j], 56, 16, wk, FALSE,
                                                 PokemonTrade_IsWifiMode(wk));
                    PokemonTradeSave_PrintLevel(pkm, wk->negotiationBitmaps[i * 4 + 1 + j], 0, 16, wk);
                }
            }
        }
    }
    PokemonTrade2D_UpdateOfferWindowActors(wk);
}

void PokemonTradeSave_DeleteOfferListWindows(PokemonTradeWork *wk) {
    int i;
    for (i = 0; i < 4; i++) {
        if (wk->offerListWindows[i] != NULL) {
            BmpWindow_Free(wk->offerListWindows[i]);
            wk->offerListWindows[i] = NULL;
        }
    }
    PokemonTrade2D_DeleteOfferWindowActors(wk);
}

// Dims the upper screen, but for its windows
void PokemonTradeSave_SetupWindowRegsSummary(PokemonTradeWork *wk) {
    G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR,
                            GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ, -8);
    G2S_SetWnd0InsidePlane(GX_PLANEMASK_ALL, TRUE);
    G2S_SetWnd0Position(0, 0, 255, 192);
    G2S_SetWnd1InsidePlane(GX_PLANEMASK_ALL, TRUE);
    G2S_SetWnd1Position(255, 0, 0, 192);
    G2S_SetWndOutsidePlane(GX_PLANEMASK_ALL, FALSE);
    GXS_SetVisibleWnd(GX_WNDMASK_W0 | GX_WNDMASK_W1);
}

// The small panel of a side's Pokémon on the upper screen
void PokemonTradeSave_DrawPartnerOfferCard(PokemonTradeWork *wk, int side, PartyPkm *pkm) {
    int windowX[] = { 1, 18 };
    int ballX[] = { 0, 136 };
    int colors[] = { 9, 8, 11, 10 };
    int ballPalette[] = { 12, 5 };
    BOOL isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    if (wk->cardWindows[side] != NULL) {
        BmpWindow_Free(wk->cardWindows[side]);
        BmpWindow_Free(wk->cardItemWindows[side]);
    }
    wk->cardWindows[side] = BmpWindow_CreateDynamic(1, windowX[side], 0, 14, 5, 5, 0);
    wk->cardItemWindows[side] = BmpWindow_CreateDynamic(1, windowX[side], 17, 13, 2, 5, 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->cardWindows[side]), colors[side * 2] | (colors[side * 2] << 4));
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->cardItemWindows[side]), colors[side * 2 + 1] | (colors[side * 2 + 1] << 4));
    GFL_TextRndUpdateColorIndexLUT(1, 2, colors[side * 2]);
    PokemonTradeSave_PrintNickname(pkm, BmpWindow_GetBitmap(wk->cardWindows[side]), 16, 4, isEgg,
                                   PokemonTrade_IsWifiMode(wk), wk);
    if (!isEgg) {
        PokemonTradeSave_PrintGender(pkm, BmpWindow_GetBitmap(wk->cardWindows[side]), 80, 4, wk, TRUE,
                                     PokemonTrade_IsWifiMode(wk));
        PokemonTradeSave_PrintLevel(pkm, BmpWindow_GetBitmap(wk->cardWindows[side]), 16, 19, wk);
        GFL_TextRndUpdateColorIndexLUT(1, 2, colors[side * 2 + 1]);
        PokemonTradeSave_PrintHeldItem(pkm, wk->cardItemWindows[side], 0, 0, wk);
        PokemonTradeSave_CreateStatusIconActor(&wk->ballIcons[side + 1], pkm, wk->cellActorUnit, ballX[side] + 16, 16,
                                               0, wk->heapId, ballPalette[side]);
    } else {
        PokemonTradeSave_DeleteOfferStatusIcons(wk);
    }
    BmpWindow_FlushChar(wk->cardWindows[side]);
    BmpWindow_FlushChar(wk->cardItemWindows[side]);
    BmpWindow_FlushMap(wk->cardWindows[side]);
    BmpWindow_FlushMap(wk->cardItemWindows[side]);
    GFL_BGSystemQueueScriptLoad(1);
    wk->offerCardTimers[side] = 120;
}

void PokemonTradeSave_DeletePartnerOfferCard(PokemonTradeWork *wk, int side) {
    if (wk->cardWindows[side] != NULL) {
        BmpWindow_Free(wk->cardWindows[side]);
        BmpWindow_Free(wk->cardItemWindows[side]);
        PokemonTradeSave_DeleteStatusIconActor(&wk->ballIcons[side + 1]);
        wk->cardWindows[side] = NULL;
        wk->cardItemWindows[side] = NULL;
    }
}

// A button of the message msg at the bottom of the lower screen, in place of the touch bar's
AppTaskMenuWin *PokemonTradeSave_OpenTaskMenuWindow(PokemonTradeWork *wk, u32 msg) {
    wk->menuItems[0].str = GFL_StringBufCreate(100, wk->heapId);
    GFL_MessageDataLoadStringBuffer(wk->msgData, msg, wk->menuItems[0].str);
    wk->menuItems[0].color = PRINT_COLOR(14, 15, 3);
    wk->menuItems[0].type = 0;
    wk->menuWin = AppTaskMenuWindow_CreateEx(wk->taskMenuResource, &wk->menuItems[0], 8, 21, 16, 3, 0, 1, wk->heapId);
    GFL_StringBufFree(wk->menuItems[0].str);
    CellActor_SetVisible(wk->actors[2], FALSE);
    TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
    return wk->menuWin;
}

// Closes the button, showing the touch bar's again
void PokemonTradeSave_CloseTaskMenuWindow(PokemonTradeWork *wk, BOOL showActor, BOOL showButton) {
    if (!PrintQueue_IsEmpty(wk->printQueue)) {
        PrintQueue_Clear(wk->printQueue);
    }
    if (showActor) {
        CellActor_SetVisible(wk->actors[2], TRUE);
    }
    if (showButton) {
        TouchBar_SetIconVisible(wk->touchBar, TOUCHBAR_ICON_CUSTOM + 1, PokemonTradeNegotiation_HasOffer(wk));
    }
    if (wk->menuWin != NULL) {
        AppTaskMenuWindow_Free(wk->menuWin);
        wk->menuWin = NULL;
        GFL_BGSystemQueueScriptLoad(6);
    }
}

// Whether the button was touched
BOOL PokemonTradeSave_IsTouchOutsideArea(PokemonTradeWork *wk) {
    static const TouchRect sButtonRect[] = {
        { 160, 192, 64, 192 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };
    if (GFL_HIDGetTouchPressedRect(sButtonRect) == 0) {
        return TRUE;
    }
    return FALSE;
}

// Sets the windows of the upper screen once a frame has passed
static void PokemonTradeSave_VBlankSetupWindowRegs(TCB *tcb, void *work) {
    PokemonTradeWork *wk = work;
    G2S_SetWnd1InsidePlane(GX_PLANEMASK_OBJ, FALSE);
    G2S_SetWnd1Position(48, 0, 208, 32);
    G2S_SetWnd0InsidePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_OBJ, FALSE);
    G2S_SetWnd0Position(224, 169, 255, 192);
    G2S_SetWndOutsidePlane(GX_PLANEMASK_ALL, TRUE);
    GXS_SetVisibleWnd(GX_WNDMASK_W0 | GX_WNDMASK_W1);
    wk->windowSetupPending = 0;
    GFL_TCBRemove(tcb);
}
