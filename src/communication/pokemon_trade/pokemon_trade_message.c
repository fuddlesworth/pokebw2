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
                                           PokemonTradeWork *work);
static void PokemonTradeSave_PrintDexNumber(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, BOOL isEgg,
                                            PokemonTradeWork *work);
static void PokemonTradeSave_PrintSpeciesName(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, BOOL isEgg,
                                              PokemonTradeWork *work);
static void PokemonTradeSave_PrintLevel(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, PokemonTradeWork *work);
static void PokemonTradeSave_PrintGender(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, PokemonTradeWork *work,
                                         BOOL light, BOOL speciesName);
static void PokemonTradeSave_PrintStatLabels(PartyPkm *pkm, BmpWindow *window, int x, int y, PokemonTradeWork *work);
static void PokemonTradeSave_PrintHeldItem(PartyPkm *pkm, BmpWindow *window, int x, int y, PokemonTradeWork *work);
static void PokemonTradeSave_PrintHpValues(PartyPkm *pkm, BmpWindow *window, int x, int y, PokemonTradeWork *work);
static void PokemonTradeSave_PrintStatValues(PartyPkm *pkm, BmpWindow *window, int x, int y, PokemonTradeWork *work);
static void PokemonTradeSave_PrintAbilityLabel(PartyPkm *pkm, BmpWindow *window, int x, int y, PokemonTradeWork *work);
static void PokemonTradeSave_PrintMoveNames(PartyPkm *pkm, BmpWindow *window, int x, int y, PokemonTradeWork *work);
static void PokemonTradeSave_PrintNatureName(PartyPkm *pkm, BmpWindow *window, int x, int y, PokemonTradeWork *work);
static void PokemonTradeSave_PrintExperience(PartyPkm *pkm, BmpWindow *window, int x, int y, PokemonTradeWork *work);
static void PokemonTradeSave_DeleteTypeIcons(PokemonTradeWork *work);
static void PokemonTradeSave_PrepareSummaryWindow(PokemonTradeWork *work, PartyPkm *pkm, int side, BOOL reload);
static void PokemonTradeSave_CreateTypeIcons(PokemonTradeWork *work, PartyPkm *pkm, int *icons);
static void PokemonTradeSave_ToggleTypeIconSet(PokemonTradeWork *work, PartyPkm *pkm);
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
void PokemonTradeSave_OpenMessageWindow(PokemonTradeWork *work, BOOL instant, u32 x, u32 y, u32 width, u32 height) {
    BmpWindow *window;
    PokemonTradeSave_CloseMessageWindow(work);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x1c0, 0x20, work->heapId);
    window = BmpWindow_CreateDynamic(6, x, y, width, height, 14, 0);
    work->messageWindow = window;
    GFL_BitmapFill(BmpWindow_GetBitmap(window), 15);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    if (!instant) {
        work->printStream = PrintStream_Create(window, 0, 0, work->stringBuffer, work->font, TextSpeed_GetCurrentWait(),
                                               work->tcbEx, 2, work->heapId, 15);
        AppPrintSystemCommon_Init(&work->printWait, 2);
    } else {
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 0, 0, work->stringBuffer, work->font);
    }
    BmpWindow_DrawFrame(window, 1, work->cursorImage, 15);
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(6);
}

// Opens the message window at the top or the bottom of the lower screen
void PokemonTradeSave_OpenMessageWindowAtPosition(PokemonTradeWork *work, BOOL instant, BOOL bottom) {
    if (bottom) {
        PokemonTradeSave_OpenMessageWindow(work, instant, 1, 18, 30, 4);
    } else {
        PokemonTradeSave_OpenMessageWindow(work, instant, 1, 1, 30, 4);
    }
}

void PokemonTradeSave_OpenMessageWindowTop(PokemonTradeWork *work) {
    PokemonTradeSave_OpenMessageWindowAtPosition(work, FALSE, FALSE);
}

// Shows the waiting icon in the message window
void PokemonTradeSave_ShowTimeIcon(PokemonTradeWork *work) {
    if (work->waitIcon != NULL) {
        WaitIcon_Free(work->waitIcon);
        work->waitIcon = NULL;
    }
    work->waitIcon = WaitIcon_CreateTCBEx(work->tcbEx, work->messageWindow, 15, 16, work->heapId);
}

void PokemonTradeSave_CloseMessageWindow(PokemonTradeWork *work) {
    if (work->waitIcon != NULL) {
        WaitIcon_Free(work->waitIcon);
        work->waitIcon = NULL;
    }
    if (work->messageWindow != NULL) {
        BmpWindow_Free(work->messageWindow);
        work->messageWindow = NULL;
    }
}

// Closes the message window, clearing it from the screen
void PokemonTradeSave_CloseMessageWindowClear(PokemonTradeWork *work) {
    if (work->waitIcon != NULL) {
        WaitIcon_Free(work->waitIcon);
        work->waitIcon = NULL;
    }
    if (work->messageWindow != NULL) {
        BmpWindow_ClearScreen(work->messageWindow);
        GFL_BGSystemQueueScriptLoad(6);
        BmpWindow_ClearFrame(work->messageWindow, 2);
        BmpWindow_Free(work->messageWindow);
        work->messageWindow = NULL;
    }
}

void PokemonTradeSave_CreateMessageResources(PokemonTradeWork *work) {
    work->wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEMON_TRADE, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->drawString = GFL_StringBufCreate(128, work->heapId);
    work->drawTemplate = GFL_StringBufCreate(128, work->heapId);
    work->stringBuffer = GFL_StringBufCreate(128, work->heapId);
    work->stringBufferTemplate = GFL_StringBufCreate(128, work->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    work->tcbEx = GFL_TCBExManagerCreate(work->heapId, work->heapId, 2, 0);
    work->keyCursor = KeyCursor_Create(15, 1, 0, work->heapId);
    work->taskMenuResource = AppTaskMenuResource_Create(6, 9, work->font, work->printQueue, work->heapId);
}

void PokemonTradeSave_DeleteMessageResources(PokemonTradeWork *work) {
    int i;
    GFL_VBlankResetCallback();
    if (work->tcbEx != NULL) {
        KeyCursor_Free(work->keyCursor);
        PokemonTradeSave_CloseMessageWindow(work);
        PokemonTradeSave_CloseTaskMenu(work);
        if (work->printStream != NULL) {
            PrintStream_Delete(work->printStream);
            work->printStream = NULL;
        }
        if (work->menuWindow != NULL) {
            AppTaskMenuWindow_Free(work->menuWindow);
            work->menuWindow = NULL;
        }
        if (work->taskMenuResource != NULL) {
            AppTaskMenuResource_Free(work->taskMenuResource);
            work->taskMenuResource = NULL;
        }
        if (work->summaryWindow != NULL) {
            BmpWindow_Free(work->summaryWindow);
            work->summaryWindow = NULL;
        }
        for (i = 0; i < 2; i++) {
            if (work->sideWindows[i] != NULL) {
                BmpWindow_Free(work->sideWindows[i]);
                work->sideWindows[i] = NULL;
            }
        }
        GFL_WordSetSystemFree(work->wordSet);
        GFL_MessageDataFree(work->messageData);
        GFL_FontFree(work->font);
        GFL_StringBufFree(work->drawString);
        GFL_StringBufFree(work->drawTemplate);
        GFL_StringBufFree(work->stringBuffer);
        GFL_StringBufFree(work->stringBufferTemplate);
        PrintQueue_Clear(work->printQueue);
        PrintQueue_Free(work->printQueue);
        GFL_TCBExManagerFree(work->tcbEx);
        work->tcbEx = NULL;
    }
}

// Whether the message has finished printing
BOOL PokemonTradeSave_IsMessagePrintDone(PokemonTradeWork *work) {
    BOOL done = TRUE;
    if (work->printStream != NULL) {
        if (work->messageWindow != NULL) {
            KeyCursor_Update(work->keyCursor, work->printStream, work->messageWindow);
        }
        done = AppPrintSystemCommon_Update(&work->printWait, work->printStream);
        if (done && work->printStream != NULL) {
            PrintStream_Delete(work->printStream);
            work->printStream = NULL;
        }
    }
    return done;
}

void PokemonTradeSave_CloseTaskMenu(PokemonTradeWork *work) {
    if (work->menu != NULL) {
        G2_BlendNone();
        AppTaskMenu_Free(work->menu);
        work->menu = NULL;
    }
}

// Opens a menu of the messages in items, item 5 being the one that B picks
void PokemonTradeSave_OpenTaskMenuAt(PokemonTradeWork *work, const u32 *items, int count, u32 right, u32 bottom) {
    AppTaskMenuInit setup;
    int i;
    setup.heapId = work->heapId;
    setup.itemCount = count;
    setup.items = work->menuItems;
    setup.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    setup.x = right;
    setup.y = bottom;
    setup.width = 13;
    setup.height = 3;
    for (i = 0; i < count; i++) {
        work->menuItems[i].str = GFL_StringBufCreate(100, work->heapId);
        GFL_MessageDataLoadStringBuffer(work->messageData, items[i], work->menuItems[i].str);
        work->menuItems[i].color = PRINT_COLOR(14, 15, 3);
        if (items[i] == PokemonTrade_Text_Cancel) {
            work->menuItems[i].type = APP_TASKMENU_ITEM_RETURN;
        } else {
            work->menuItems[i].type = 0;
        }
    }
    work->menu = AppTaskMenu_Create(&setup, work->taskMenuResource);
    for (i = 0; i < count; i++) {
        GFL_StringBufFree(work->menuItems[i].str);
    }
}

void PokemonTradeSave_OpenTaskMenu(PokemonTradeWork *work, const u32 *items, int count) {
    if (count == 1) {
        PokemonTradeSave_OpenTaskMenuAt(work, items, count, 32, 21);
    } else {
        PokemonTradeSave_OpenTaskMenuAt(work, items, count, 32, 24);
    }
}

// The Pokémon's name: its nickname or its species, or "Egg"
static void PokemonTradeSave_PrintNickname(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, BOOL isEgg, BOOL speciesName,
                                           PokemonTradeWork *work) {
    if (!isEgg) {
        if (speciesName) {
            GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_Empty_16, work->drawTemplate);
            setPartyPokemonSpeciesNameToStringBuffer(work->wordSet, 0, pkm);
        } else {
            GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_Empty_17, work->drawTemplate);
            loadPokemonNicknameToStringBuffer(work->wordSet, 0, pkm);
        }
        GFL_WordSetFormatStringBuffer(work->wordSet, work->drawString, work->drawTemplate);
    } else {
        GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_Egg, work->drawString);
    }
    GFL_TextRendererDrawToBitmap(bitmap, x, y, work->drawString, work->font);
}

// The Pokédex number, regional or national
static void PokemonTradeSave_PrintDexNumber(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, BOOL isEgg,
                                            PokemonTradeWork *work) {
    if (!isEgg) {
        u32 number = PokemonParty_GetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL);
        if (!work->nationalDex) {
            u16 *table = PML_PersonalLoadRegionalDexTable(work->heapId, 0);
            number = table[number];
            GFL_HeapFree(table);
        }
        if (number == 999) {
            GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_Empty_52, work->drawString);
        } else {
            WordSetNumber(work->wordSet, 1, number, 3, 1, TRUE);
            GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_No_2, work->drawTemplate);
            GFL_WordSetFormatStringBuffer(work->wordSet, work->drawString, work->drawTemplate);
        }
        GFL_TextRendererDrawToBitmap(bitmap, x, y, work->drawString, work->font);
    }
}

// The species's name
static void PokemonTradeSave_PrintSpeciesName(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, BOOL isEgg,
                                              PokemonTradeWork *work) {
    if (!isEgg) {
        GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_Empty_16, work->drawTemplate);
        setPartyPokemonSpeciesNameToStringBuffer(work->wordSet, 0, pkm);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->drawString, work->drawTemplate);
        GFL_TextRendererDrawToBitmap(bitmap, x, y, work->drawString, work->font);
    }
}

// The level
static void PokemonTradeSave_PrintLevel(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, PokemonTradeWork *work) {
    // The species is read and left unused
    PokemonParty_GetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL);
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_Lv, work->drawTemplate);
    WordSetNumber(work->wordSet, 0, PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL), 3, 1, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->drawString, work->drawTemplate);
    GFL_TextRendererDrawToBitmap(bitmap, x, y, work->drawString, work->font);
}

// The sex's symbol, in the colors of a light or a dark background. A Nidoran's name already shows it, unless the
// name shown is the nickname
static void PokemonTradeSave_PrintGender(PartyPkm *pkm, GFLBitmap *bitmap, int x, int y, PokemonTradeWork *work,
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
    GFL_MessageDataLoadStringBuffer(work->messageData, sex + 46, work->drawString);
    GFL_TextRendererDrawToBitmapEx(bitmap, x, y, work->drawString, work->font, color);
}

// The labels of the stats
static void PokemonTradeSave_PrintStatLabels(PartyPkm *pkm, BmpWindow *window, int x, int y, PokemonTradeWork *work) {
    int i;
    for (i = 0; i < 6; i++) {
        GFL_MessageDataLoadStringBuffer(work->messageData, i + 30, work->drawString);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x, y + i * 16, work->drawString, work->font);
    }
}

// The held item
static void PokemonTradeSave_PrintHeldItem(PartyPkm *pkm, BmpWindow *window, int x, int y, PokemonTradeWork *work) {
    u32 item;
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_Empty_23, work->drawTemplate);
    item = PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
    if (item != 0) {
        loadItemNameToStringBuffer(work->wordSet, 0, item);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->drawString, work->drawTemplate);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x, y, work->drawString, work->font);
    }
}

// The HP and the maximum
static void PokemonTradeSave_PrintHpValues(PartyPkm *pkm, BmpWindow *window, int x, int y, PokemonTradeWork *work) {
    u32 hp, maxHp;
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_Empty_19, work->drawTemplate);
    hp = PokemonParty_GetParam(pkm, PKM_PARAM_HP, NULL);
    maxHp = PokemonParty_GetParam(pkm, PKM_PARAM_MAX_HP, NULL);
    WordSetNumber(work->wordSet, 0, hp, 3, 1, TRUE);
    WordSetNumber(work->wordSet, 1, maxHp, 3, 1, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->drawString, work->drawTemplate);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x, y, work->drawString, work->font);
}

// The other stats
static void PokemonTradeSave_PrintStatValues(PartyPkm *pkm, BmpWindow *window, int x, int y, PokemonTradeWork *work) {
    int i = 0;
    u32 params[] = { PKM_PARAM_ATTACK, PKM_PARAM_DEFENSE, PKM_PARAM_SP_ATTACK, PKM_PARAM_SP_DEFENSE, PKM_PARAM_SPEED };
    for (; i < 5; i++) {
        GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_Empty_20, work->drawTemplate);
        WordSetNumber(work->wordSet, 0, PokemonParty_GetParam(pkm, params[i], NULL), 3, 1, TRUE);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->drawString, work->drawTemplate);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x, y + i * 16, work->drawString, work->font);
    }
}

// The label of the moves
static void PokemonTradeSave_PrintAbilityLabel(PartyPkm *pkm, BmpWindow *window, int x, int y, PokemonTradeWork *work) {
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_MovesLearned, work->drawString);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x, y, work->drawString, work->font);
}

// The moves
static void PokemonTradeSave_PrintMoveNames(PartyPkm *pkm, BmpWindow *window, int x, int y, PokemonTradeWork *work) {
    int i;
    for (i = 0; i < 4; i++) {
        u32 move = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + i, NULL);
        if (move != 0) {
            GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_Empty_24, work->drawTemplate);
            loadMoveNameToStringBuffer(work->wordSet, 0, move);
            GFL_WordSetFormatStringBuffer(work->wordSet, work->drawString, work->drawTemplate);
            GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x, y + i * 16, work->drawString, work->font);
        }
    }
}

// The nature
static void PokemonTradeSave_PrintNatureName(PartyPkm *pkm, BmpWindow *window, int x, int y, PokemonTradeWork *work) {
    MessageData *messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_NATURES, work->heapId);
    GFL_MessageDataLoadStringBuffer(messageData, PokemonParty_GetNature(pkm), work->drawString);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x, y, work->drawString, work->font);
    GFL_MessageDataFree(messageData);
}

// The ability
static void PokemonTradeSave_PrintExperience(PartyPkm *pkm, BmpWindow *window, int x, int y, PokemonTradeWork *work) {
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_Empty_22, work->drawTemplate);
    loadAbilityNameToStringBuffer(work->wordSet, 0, PokemonParty_GetParam(pkm, PKM_PARAM_ABILITY, NULL));
    GFL_WordSetFormatStringBuffer(work->wordSet, work->drawString, work->drawTemplate);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), x, y, work->drawString, work->font);
}

// The panel of a side's Pokémon on the upper screen: its name, sex, level, item and ball
void PokemonTradeSave_DrawOfferCardWindow(PokemonTradeWork *work, int side, PartyPkm *pkm) {
    int windowX[] = { 1, 18 };
    int ballX[] = { 0, 136 };
    int ballPalette[] = { 12, 5 };
    BOOL isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1c0, 0x20, work->heapId);
    if (work->sideWindows[side] != NULL) {
        BmpWindow_Free(work->sideWindows[side]);
    }
    work->sideWindows[side] = BmpWindow_CreateDynamic(3, windowX[side], 1, 14, 20, 14, 0);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    PokemonTradeSave_PrintNickname(pkm, BmpWindow_GetBitmap(work->sideWindows[side]), 16, 0, isEgg,
                                   PokemonTrade_IsWifiMode(work), work);
    if (!isEgg) {
        PokemonTradeSave_PrintGender(pkm, BmpWindow_GetBitmap(work->sideWindows[side]), 80, 0, work, FALSE,
                                     PokemonTrade_IsWifiMode(work));
        GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
        PokemonTradeSave_PrintLevel(pkm, BmpWindow_GetBitmap(work->sideWindows[side]), 16, 19, work);
        PokemonTradeSave_PrintHeldItem(pkm, work->sideWindows[side], 16, 128, work);
        PokemonTradeSave_CreateStatusIconActor(&work->ballIcons[side + 1], pkm, work->cellActorUnit, ballX[side] + 16,
                                               16, 0, work->heapId, ballPalette[side]);
        CellActor_SetBgPriority(work->ballIcons[side + 1].actor, 1);
    } else {
        PokemonTradeSave_DeleteStatusIconActor(&work->ballIcons[side + 1]);
    }
    BmpWindow_FlushChar(work->sideWindows[side]);
    BmpWindow_FlushMap(work->sideWindows[side]);
    GFL_BGSystemQueueScriptLoad(3);
}

void PokemonTradeSave_DeleteOfferStatusIcons(PokemonTradeWork *work) {
    int i;
    for (i = 0; i < 3; i++) {
        PokemonTradeSave_DeleteStatusIconActor(&work->ballIcons[i]);
    }
}

static void PokemonTradeSave_DeleteTypeIcons(PokemonTradeWork *work) {
    int i;
    for (i = 0; i < 4; i++) {
        PokemonTradeSave_DeleteTypeIconActor(&work->typeIcons[i]);
    }
}

// Closes the summary
void PokemonTradeSave_CloseSummaryPage(PokemonTradeWork *work, BOOL hideWindows) {
    PokemonTrade2D_DeleteMarkingIcon(&work->infoIcons[1]);
    PokemonTrade2D_DeleteMarkingIcon(&work->infoIcons[2]);
    PokemonTrade2D_DeleteSummaryIcons(work);
    if (hideWindows) {
        GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    }
    PokemonTradeSave_DeleteOfferStatusIcons(work);
    PokemonTradeSave_DeleteTypeIcons(work);
    PokemonTrade2D_DeleteMarkingIcon(&work->infoIcons[0]);
    PokemonTrade2D_DeleteTouchbarActors(work);
    PokemonTrade3D_DeleteMultiCellSpriteSlot(work, 0);
    PokemonTrade3D_DeleteMultiCellSpriteSlot(work, 1);
    BmpWindow_ClearScreen(work->summaryWindow);
    BmpWindow_Free(work->summaryWindow);
    work->summaryWindow = NULL;
    PokemonTrade2D_NoOp(work);
}

// Opens the summary of the Pokémon
void PokemonTradeSave_OpenSummaryScreen(PokemonTradeWork *work, PartyPkm *pkm) {
    GFL_BGSystemSetBGEnabled(3, FALSE);
    PokemonTrade3D_RemoveCurrentUnit(work);
    PokemonTradeSave_CloseMessageWindowClear(work);
    PokemonTradeSave_DeleteOfferCardWindow(work, 0);
    PokemonTradeSave_DeleteOfferCardWindow(work, 1);
    PokemonTrade2D_LoadMainPalette(work);
    PokemonTradeSave_ShowSummaryMon(work, pkm, 0, TRUE);
    if (!PokemonTrade_IsNegotiationType(work)) {
        PokemonTrade2D_CreateTouchbarActors(work);
        PokemonTrade2D_LoadSubBackgroundGfx(work);
        GFL_BGSystemSetEnabledBGsA(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
        GFL_BGSystemSetEnabledBGsB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 |
                                   GX_PLANEMASK_OBJ);
        G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR,
                                GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ, -8);
        work->windowSetupPending = 1;
        GFL_VBlankTCBAdd(PokemonTradeSave_VBlankSetupWindowRegs, work, 0);
    }
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_RETURN, TRUE);
}

// The page of the Pokémon's summary on the lower screen: its stats (0) or its moves (1)
void PokemonTradeSave_DrawSummaryPage(PokemonTradeWork *work, int page, PartyPkm *pkm) {
    int windowX[] = { 0, 16 };
    int ballX[] = { 0, 128 };
    int side = 0;
    BOOL isEgg;
    if (work->touchX < 128) {
        side = 1;
    }
    PokemonTrade2D_UploadWindowPalette(work, 11, 4);
    if (work->summaryWindow != NULL) {
        BmpWindow_Free(work->summaryWindow);
    }
    work->summaryWindow = BmpWindow_CreateDynamic(6, windowX[side], 0, 16, 18, 11, 0);
    GFL_TextRndUpdateColorIndexLUT(14, 15, 0);
    isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    if (page == 0) {
        PokemonTradeSave_PrintNickname(pkm, BmpWindow_GetBitmap(work->summaryWindow), 32, 0, isEgg, FALSE, work);
        if (!isEgg) {
            PokemonTradeSave_PrintLevel(pkm, BmpWindow_GetBitmap(work->summaryWindow), 32, 16, work);
            PokemonTradeSave_PrintStatLabels(pkm, work->summaryWindow, 8, 32, work);
            PokemonTradeSave_PrintHeldItem(pkm, work->summaryWindow, 24, 128, work);
            PokemonTradeSave_PrintHpValues(pkm, work->summaryWindow, 64, 32, work);
            PokemonTradeSave_PrintStatValues(pkm, work->summaryWindow, 80, 48, work);
            PokemonTradeSave_PrintGender(pkm, BmpWindow_GetBitmap(work->summaryWindow), 96, 0, work, FALSE, FALSE);
            PokemonTrade2D_CreateMarkingIcon(work, side, pkm);
            PokemonTrade2D_CreatePokerusIcon(work, side, 0, pkm);
            PokemonTradeSave_CreateStatusIconActor(&work->ballIcons[0], pkm, work->cellActorUnit, ballX[side] + 16, 16,
                                                   1, work->heapId, 13);
        } else {
            PokemonTradeSave_DeleteStatusIconActor(&work->ballIcons[0]);
        }
    } else {
        PokemonTradeSave_DeleteStatusIconActor(&work->ballIcons[0]);
        PokemonTrade2D_DeleteMarkingIcon(&work->infoIcons[0]);
        PokemonTrade2D_DeleteMarkingIcon(&work->infoIcons[1]);
        PokemonTrade2D_DeleteMarkingIcon(&work->infoIcons[2]);
        if (!isEgg) {
            PokemonTradeSave_PrintAbilityLabel(pkm, work->summaryWindow, 8, 0, work);
            PokemonTradeSave_PrintMoveNames(pkm, work->summaryWindow, 16, 16, work);
            GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_Nature, work->drawString);
            GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->summaryWindow), 8, 80, work->drawString, work->font);
            PokemonTradeSave_PrintNatureName(pkm, work->summaryWindow, 16, 96, work);
            GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_Ability, work->drawString);
            GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->summaryWindow), 8, 112, work->drawString,
                                         work->font);
            PokemonTradeSave_PrintExperience(pkm, work->summaryWindow, 16, 128, work);
        }
    }
    PokemonTrade2D_LoadSummaryBackground(work, side, page);
    BmpWindow_FlushMap(work->summaryWindow);
    BmpWindow_FlushChar(work->summaryWindow);
    GFL_BGSystemQueueScriptLoad(6);
}

static void PokemonTradeSave_PrepareSummaryWindow(PokemonTradeWork *work, PartyPkm *pkm, int side, BOOL reload) {
    PokemonTrade3D_DeleteMultiCellSpriteSlot(work, side);
    if (work->summaryWindow != NULL) {
        BmpWindow_Free(work->summaryWindow);
    }
}

// The type icons, on the page that icons gives: the two to show, then the two to hide
static void PokemonTradeSave_CreateTypeIcons(PokemonTradeWork *work, PartyPkm *pkm, int *icons) {
    PokemonTradeSave_DeleteTypeIconActor(&work->typeIcons[icons[0]]);
    PokemonTradeSave_DeleteTypeIconActor(&work->typeIcons[icons[1]]);
    PokemonTradeSave_CreateTypeIconActor(&work->typeIcons[icons[0]], pkm, 0, work->cellActorUnit, 176, 95, 0,
                                         work->heapId);
    if (PokemonParty_GetParam(pkm, PKM_PARAM_TYPE1, NULL) != PokemonParty_GetParam(pkm, PKM_PARAM_TYPE2, NULL)) {
        PokemonTradeSave_CreateTypeIconActor(&work->typeIcons[icons[1]], pkm, 1, work->cellActorUnit, 210, 95, 0,
                                             work->heapId);
    }
    if (work->typeIcons[icons[2]].actor != NULL) {
        CellActor_SetVisible(work->typeIcons[icons[2]].actor, FALSE);
    }
    if (work->typeIcons[icons[3]].actor != NULL) {
        CellActor_SetVisible(work->typeIcons[icons[3]].actor, FALSE);
    }
}

// Draws the type icons on the other page, and turns to it
static void PokemonTradeSave_ToggleTypeIconSet(PokemonTradeWork *work, PartyPkm *pkm) {
    if (work->typeIconPage) {
        int icons[] = { 0, 1, 2, 3 };
        PokemonTradeSave_CreateTypeIcons(work, pkm, icons);
        work->typeIconPage = 0;
    } else {
        int icons[] = { 2, 3, 0, 1 };
        PokemonTradeSave_CreateTypeIcons(work, pkm, icons);
        work->typeIconPage = 1;
    }
}

// The summary of a side's Pokémon on the upper screen, with its sprite
void PokemonTradeSave_ShowSummaryMon(PokemonTradeWork *work, PartyPkm *pkm, int side, BOOL reload) {
    int i;
    VecFx32 pos;
    BOOL isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    PokemonTradeSave_PrepareSummaryWindow(work, pkm, side, reload);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1c0, 0x20, work->heapId);
    if (work->multiCellSprite[side] == NULL) {
        PokemonTrade3D_AddPokemonMultiCellSprite(work, side, 1, pkm, 0);
    } else if (reload) {
        PokemonTrade3D_AddPokemonMultiCellSprite(work, side, 1, pkm, 0);
    }
    pos.x = FX32_CONST(56);
    pos.y = FX32_CONST(4);
    pos.z = 0;
    MultiCellSprite_SetPosition(work->multiCellSprite[side], &pos);
    MultiCellSprite_Show(work->multiCellSprite[side]);
    if (work->multiCellSprite[1 - side] != NULL) {
        MultiCellSprite_Hide(work->multiCellSprite[1 - side]);
    }
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    work->summaryWindow = BmpWindow_CreateDynamic(3, 1, 0, 31, 24, 14, 0);
    PokemonTradeSave_PrintNickname(pkm, BmpWindow_GetBitmap(work->summaryWindow), 16, 0, isEgg, FALSE, work);
    if (!isEgg) {
        PokemonTradeSave_PrintDexNumber(pkm, BmpWindow_GetBitmap(work->summaryWindow), 0, 16, isEgg, work);
        PokemonTradeSave_PrintSpeciesName(pkm, BmpWindow_GetBitmap(work->summaryWindow), 56, 16, isEgg, work);
        PokemonTradeSave_PrintLevel(pkm, BmpWindow_GetBitmap(work->summaryWindow), 96, 0, work);
        PokemonTradeSave_PrintGender(pkm, BmpWindow_GetBitmap(work->summaryWindow), 80, 0, work, FALSE, FALSE);
        PokemonTradeSave_PrintStatLabels(pkm, work->summaryWindow, 0, 32, work);
        for (i = 0; i < 2; i++) {
            GFL_MessageDataLoadStringBuffer(work->messageData, i + 36, work->drawString);
            GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->summaryWindow), 0, i * 16 + 136, work->drawString,
                                         work->font);
        }
        PokemonTradeSave_PrintHpValues(pkm, work->summaryWindow, 56, 32, work);
        PokemonTradeSave_PrintStatValues(pkm, work->summaryWindow, 72, 48, work);
        PokemonTradeSave_PrintNatureName(pkm, work->summaryWindow, 56, 136, work);
        PokemonTradeSave_PrintExperience(pkm, work->summaryWindow, 56, 152, work);
        PokemonTradeSave_PrintHeldItem(pkm, work->summaryWindow, 40, 168, work);
        PokemonTradeSave_PrintAbilityLabel(pkm, work->summaryWindow, 152, 113, work);
        PokemonTradeSave_PrintMoveNames(pkm, work->summaryWindow, 152, 128, work);
        PokemonTradeSave_ToggleTypeIconSet(work, pkm);
        PokemonTrade2D_CreateMarkingIcon(work, 2, pkm);
        PokemonTradeSave_CreateStatusIconActor(&work->ballIcons[0], pkm, work->cellActorUnit, 12, 7, 0, work->heapId,
                                               12);
    } else {
        if (work->infoIcons[0].actor != NULL) {
            CellActor_SetVisible(work->infoIcons[0].actor, FALSE);
        }
        PokemonTradeSave_DeleteTypeIcons(work);
        PokemonTradeSave_DeleteOfferStatusIcons(work);
    }
    PokemonTrade2D_CreateSummaryIcons(work, pkm, isEgg);
    PokemonTrade2D_CreatePokerusIcon(work, 0, 1, pkm);
    BmpWindow_FlushMap(work->summaryWindow);
    BmpWindow_FlushChar(work->summaryWindow);
    GFL_BGSystemQueueScriptLoad(3);
}

// Closes a side's panel on the upper screen
void PokemonTradeSave_DeleteOfferCardWindow(PokemonTradeWork *work, int side) {
    if (work->sideWindows[side] != NULL) {
        GFL_BitmapFill(BmpWindow_GetBitmap(work->sideWindows[side]), 0);
        BmpWindow_ClearScreen(work->sideWindows[side]);
        BmpWindow_Free(work->sideWindows[side]);
        GFL_BGSystemQueueScriptLoad(3);
        work->sideWindows[side] = NULL;
        PokemonTradeSave_DeleteStatusIconActor(&work->ballIcons[side + 1]);
    }
}

// Closes the page of the summary
void PokemonTradeSave_CloseSummaryWindow(PokemonTradeWork *work, BOOL clear) {
    PokemonTradeSave_DeleteStatusIconActor(&work->ballIcons[0]);
    PokemonTrade2D_DeleteMarkingIcon(&work->infoIcons[0]);
    PokemonTrade2D_DeleteMarkingIcon(&work->infoIcons[1]);
    PokemonTrade2D_DeleteMarkingIcon(&work->infoIcons[2]);
    if (work->summaryWindow != NULL) {
        GFL_BitmapFill(BmpWindow_GetBitmap(work->summaryWindow), 0);
        if (clear) {
            BmpWindow_ClearScreen(work->summaryWindow);
            BmpWindow_FlushChar(work->summaryWindow);
        }
        BmpWindow_Free(work->summaryWindow);
        work->summaryWindow = NULL;
    }
}

// The panels of a negotiation: each player's name and the Pokémon they offer
void PokemonTradeSave_DrawOfferListWindows(PokemonTradeWork *work, u32 unused) {
    int i, j;
    PlayerInfo *infos[2];
    PokemonTrade2D_CreateOfferWindows(work);
    infos[0] = work->partnerInfo;
    infos[1] = work->myInfo;
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    for (i = 0; i < 2; i++) {
        GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_Empty_51, work->drawTemplate);
        copyVarForText(work->wordSet, 0, infos[i]);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->drawString, work->drawTemplate);
        GFL_TextRendererDrawToBitmap(work->negotiationBitmaps[i * 4], 0, 0, work->drawString, work->font);
    }
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    for (i = 0; i < 2; i++) {
        GFL_TextRndUpdateColorIndexLUT(1, 2, 0);
        for (j = 0; j < 3; j++) {
            PartyPkm *pkm = work->negotiationPkm[1 - i][j];
            if (work->negotiationSlot[1 - i][j] != -1) {
                BOOL isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
                PokemonTrade2D_CreateOfferIconActor(work, i, j, pkm, 0, 1);
                PokemonTradeSave_PrintNickname(pkm, work->negotiationBitmaps[i * 4 + 1 + j], 0, 0, isEgg,
                                               PokemonTrade_IsWifiMode(work), work);
                if (!isEgg) {
                    PokemonTradeSave_PrintGender(pkm, work->negotiationBitmaps[i * 4 + 1 + j], 56, 16, work, FALSE,
                                                 PokemonTrade_IsWifiMode(work));
                    PokemonTradeSave_PrintLevel(pkm, work->negotiationBitmaps[i * 4 + 1 + j], 0, 16, work);
                }
            }
        }
    }
    PokemonTrade2D_UpdateOfferWindowActors(work);
}

void PokemonTradeSave_DeleteOfferListWindows(PokemonTradeWork *work) {
    int i;
    for (i = 0; i < 4; i++) {
        if (work->offerListWindows[i] != NULL) {
            BmpWindow_Free(work->offerListWindows[i]);
            work->offerListWindows[i] = NULL;
        }
    }
    PokemonTrade2D_DeleteOfferWindowActors(work);
}

// Dims the upper screen, but for its windows
void PokemonTradeSave_SetupWindowRegsSummary(PokemonTradeWork *work) {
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
void PokemonTradeSave_DrawPartnerOfferCard(PokemonTradeWork *work, int side, PartyPkm *pkm) {
    int windowX[] = { 1, 18 };
    int ballX[] = { 0, 136 };
    int colors[] = { 9, 8, 11, 10 };
    int ballPalette[] = { 12, 5 };
    BOOL isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    if (work->cardWindows[side] != NULL) {
        BmpWindow_Free(work->cardWindows[side]);
        BmpWindow_Free(work->cardItemWindows[side]);
    }
    work->cardWindows[side] = BmpWindow_CreateDynamic(1, windowX[side], 0, 14, 5, 5, 0);
    work->cardItemWindows[side] = BmpWindow_CreateDynamic(1, windowX[side], 17, 13, 2, 5, 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->cardWindows[side]), colors[side * 2] | (colors[side * 2] << 4));
    GFL_BitmapFill(BmpWindow_GetBitmap(work->cardItemWindows[side]),
                   colors[side * 2 + 1] | (colors[side * 2 + 1] << 4));
    GFL_TextRndUpdateColorIndexLUT(1, 2, colors[side * 2]);
    PokemonTradeSave_PrintNickname(pkm, BmpWindow_GetBitmap(work->cardWindows[side]), 16, 4, isEgg,
                                   PokemonTrade_IsWifiMode(work), work);
    if (!isEgg) {
        PokemonTradeSave_PrintGender(pkm, BmpWindow_GetBitmap(work->cardWindows[side]), 80, 4, work, TRUE,
                                     PokemonTrade_IsWifiMode(work));
        PokemonTradeSave_PrintLevel(pkm, BmpWindow_GetBitmap(work->cardWindows[side]), 16, 19, work);
        GFL_TextRndUpdateColorIndexLUT(1, 2, colors[side * 2 + 1]);
        PokemonTradeSave_PrintHeldItem(pkm, work->cardItemWindows[side], 0, 0, work);
        PokemonTradeSave_CreateStatusIconActor(&work->ballIcons[side + 1], pkm, work->cellActorUnit, ballX[side] + 16,
                                               16, 0, work->heapId, ballPalette[side]);
    } else {
        PokemonTradeSave_DeleteOfferStatusIcons(work);
    }
    BmpWindow_FlushChar(work->cardWindows[side]);
    BmpWindow_FlushChar(work->cardItemWindows[side]);
    BmpWindow_FlushMap(work->cardWindows[side]);
    BmpWindow_FlushMap(work->cardItemWindows[side]);
    GFL_BGSystemQueueScriptLoad(1);
    work->offerCardTimers[side] = 120;
}

void PokemonTradeSave_DeletePartnerOfferCard(PokemonTradeWork *work, int side) {
    if (work->cardWindows[side] != NULL) {
        BmpWindow_Free(work->cardWindows[side]);
        BmpWindow_Free(work->cardItemWindows[side]);
        PokemonTradeSave_DeleteStatusIconActor(&work->ballIcons[side + 1]);
        work->cardWindows[side] = NULL;
        work->cardItemWindows[side] = NULL;
    }
}

// A button of the message msg at the bottom of the lower screen, in place of the touch bar's
AppTaskMenuWindow *PokemonTradeSave_OpenTaskMenuWindow(PokemonTradeWork *work, u32 msg) {
    work->menuItems[0].str = GFL_StringBufCreate(100, work->heapId);
    GFL_MessageDataLoadStringBuffer(work->messageData, msg, work->menuItems[0].str);
    work->menuItems[0].color = PRINT_COLOR(14, 15, 3);
    work->menuItems[0].type = 0;
    work->menuWindow =
        AppTaskMenuWindow_CreateEx(work->taskMenuResource, &work->menuItems[0], 8, 21, 16, 3, 0, 1, work->heapId);
    GFL_StringBufFree(work->menuItems[0].str);
    CellActor_SetVisible(work->actors[2], FALSE);
    TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 1, FALSE);
    return work->menuWindow;
}

// Closes the button, showing the touch bar's again
void PokemonTradeSave_CloseTaskMenuWindow(PokemonTradeWork *work, BOOL showActor, BOOL showButton) {
    if (!PrintQueue_IsEmpty(work->printQueue)) {
        PrintQueue_Clear(work->printQueue);
    }
    if (showActor) {
        CellActor_SetVisible(work->actors[2], TRUE);
    }
    if (showButton) {
        TouchBar_SetIconVisible(work->touchBar, TOUCHBAR_ICON_CUSTOM + 1, PokemonTradeNegotiation_HasOffer(work));
    }
    if (work->menuWindow != NULL) {
        AppTaskMenuWindow_Free(work->menuWindow);
        work->menuWindow = NULL;
        GFL_BGSystemQueueScriptLoad(6);
    }
}

// Whether the button was touched
BOOL PokemonTradeSave_IsTouchOutsideArea(PokemonTradeWork *work) {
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
static void PokemonTradeSave_VBlankSetupWindowRegs(TCB *tcb, void *data) {
    PokemonTradeWork *work = data;
    G2S_SetWnd1InsidePlane(GX_PLANEMASK_OBJ, FALSE);
    G2S_SetWnd1Position(48, 0, 208, 32);
    G2S_SetWnd0InsidePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_OBJ, FALSE);
    G2S_SetWnd0Position(224, 169, 255, 192);
    G2S_SetWndOutsidePlane(GX_PLANEMASK_ALL, TRUE);
    GXS_SetVisibleWnd(GX_WNDMASK_W0 | GX_WNDMASK_W1);
    work->windowSetupPending = 0;
    GFL_TCBRemove(tcb);
}
