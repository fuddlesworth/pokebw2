// The ROM names this file worldtrade_adapter.c.
#include "types.h"
#include "communication/world_trade/world_trade_local.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_pokemon_party.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_word_set.h"
#include "text/system/worldtrade.h"

// The Global Trade Station's helpers over the game's systems: Pokémon copies, window clearing, the text printing
// through the print queue and the message stream, and a small printer of numbers. The names of its functions are
// ours, guessed

#define PRINT_ENTRY_COUNT 24
#define NUMBER_FONT_ENTRY_COUNT 8

// The color the number printer prints in
#define NUMBER_FONT_COLOR 0x3dc8
// The color WorldTrade_Print prints in
#define PRINT_COLOR_DEFAULT 0x44f

struct WorldTradeNumberFont {
    Font *font;
    PrintQueue *printQueue;
    WordSet *wordSet;
    MessageData *messageData;
    PrintWindow printWins[NUMBER_FONT_ENTRY_COUNT];
    BOOL active[NUMBER_FONT_ENTRY_COUNT];
    HeapID heapId;
};

void WorldTrade_SetBoxPkmNickname(WordSet *wordSet, u32 index, BoxPkm *pkm) {
    PartyPkm *partyPkm = boxPkmRegenToPartyPkm(pkm, HEAPID_WORLD_TRADE);

    loadPokemonNicknameToStringBuffer(wordSet, index, partyPkm);
    GFL_HeapFree(partyPkm);
}

PartyPkm *WorldTrade_AllocPartyPkm(HeapID heapId) {
    return GFL_HeapAllocate(heapId, PokemonParty_GetPkmRawSize(), FALSE, "worldtrade_adapter.c", 71);
}

void WorldTrade_CopyPartyPkm(PartyPkm *src, PartyPkm *dest) {
    MI_CpuCopy8(src, dest, PokemonParty_GetPkmRawSize());
}

void WorldTrade_ClearWindow(BmpWindow *win, int mode) {
    BmpWindow_ClearScreen(win);
    switch (mode) {
    case WT_WINDOW_TRANSFER_NOW:
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
        break;
    case WT_WINDOW_TRANSFER_QUEUED:
        GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(win));
        break;
    }
}

StringBuf *WorldTrade_ExpandMessage(WordSet *wordSet, MessageData *messageData, u32 messageNumber, HeapID heapId) {
    StringBuf *src = GFL_MessageDataLoadStringBufferNew(messageData, messageNumber);
    StringBuf *dest = GFL_StringBufCreate(0x200, heapId);

    GFL_WordSetFormatStringBuffer(wordSet, dest, src);
    GFL_StringBufFree(src);
    return dest;
}

void WorldTrade_BoxPkmToPartyPkm(BoxPkm *pkm, PartyPkm *dest) {
    PartyPkm *partyPkm = boxPkmRegenToPartyPkm(pkm, HEAPID_WORLD_TRADE);

    WorldTrade_CopyPartyPkm(partyPkm, dest);
    GFL_HeapFree(partyPkm);
}

BoxPkm *WorldTrade_GetBoxPkm(PartyPkm *pkm) {
    return PokemonParty_ToBoxPkm(pkm);
}

int WorldTrade_GetStringWidth(WorldTradePrint *print, u8 font, StringBuf *str, int spacing) {
    return GFL_FontGetBlockWidth(str, print->font, (u16)spacing);
}

void WorldTrade_PrintInit(WorldTradePrint *print, TrainerDataSave *config) {
    int i;

    MI_CpuFill8(print, 0, sizeof(WorldTradePrint));
    print->tcbManager = GFL_TCBExManagerCreate(HEAPID_WORLD_TRADE, HEAPID_WORLD_TRADE, 32, 32);
    print->config = config;
    print->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_WORLD_TRADE);
    print->printQueue = PrintQueue_CreateDefault(HEAPID_WORLD_TRADE);
    print->keyCursor = KeyCursor_Create(15, 1, 1, HEAPID_WORLD_TRADE);
    for (i = 0; i < PRINT_ENTRY_COUNT; i++) {
        WorldTradePrintEntry *entry = &print->entries[i];

        MI_CpuFill8(&entry->printWindow, 0, sizeof(PrintWindow));
        entry->active = FALSE;
    }
}

void WorldTrade_PrintExit(WorldTradePrint *print) {
    KeyCursor_Free(print->keyCursor);
    PrintQueue_Free(print->printQueue);
    GFL_FontFree(print->font);
    GFL_TCBExManagerFree(print->tcbManager);
    MI_CpuFill8(print, 0, sizeof(WorldTradePrint));
}

void WorldTrade_PrintMain(WorldTradePrint *print) {
    int i;

    for (i = 0; i < PRINT_ENTRY_COUNT; i++) {
        WorldTradePrintEntry *entry = &print->entries[i];

        if (entry->active) {
            PrintWindow_Flush(&entry->printWindow, print->printQueue);
            if (!entry->printWindow.flushPending) {
                entry->active = FALSE;
            }
        }
    }

    if (print->stream != NULL) {
        KeyCursor_Update(print->keyCursor, print->stream, print->streamWindow);
        switch (PrintStream_GetState(print->stream)) {
        case PRINT_STREAM_RUNNING:
            if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
                PrintStream_SkipWait(print->stream, 0);
            }
            break;
        case PRINT_STREAM_PAUSED:
            if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
                GFL_SoundSEPlay(SEQ_SE_MESSAGE);
                PrintStream_Continue(print->stream);
            }
            break;
        case PRINT_STREAM_DONE:
            PrintStream_Delete(print->stream);
            print->stream = NULL;
            print->streamWindow = NULL;
            break;
        }
    }

    PrintQueue_Main(print->printQueue);
    GFL_TCBExManagerUpdate(print->tcbManager);
}

BOOL WorldTrade_PrintIsBusy(WorldTradePrint *print) {
    BOOL busy = FALSE;

    if (print->stream != NULL && PrintStream_GetState(print->stream) != PRINT_STREAM_DONE) {
        busy = TRUE;
    }
    return busy;
}

void WorldTrade_Print(BmpWindow *win, u8 font, StringBuf *str, int x, int y, WorldTradePrint *print) {
    WorldTrade_PrintColor(win, font, str, x, y, 0, PRINT_COLOR_DEFAULT, print);
}

void WorldTrade_StreamPrint(BmpWindow *win, u8 font, StringBuf *str, int x, int y, WorldTradePrint *print) {
    if (print->stream != NULL) {
        PrintStream_Delete(print->stream);
        print->stream = NULL;
    }
    print->stream = PrintStream_Create(win, x, y, str, print->font, TextSpeed_GetCurrentWait(), print->tcbManager, 0,
                                       HEAPID_WORLD_TRADE, 15);
    print->streamWindow = win;
}

void WorldTrade_PrintColor(BmpWindow *win, u8 font, StringBuf *str, int x, int y, int unused, u16 color,
                           WorldTradePrint *print) {
    WorldTradePrintEntry *p_one = NULL;
    int i;

    // The last free entry
    for (i = 0; i < PRINT_ENTRY_COUNT; i++) {
        if (!print->entries[i].active) {
            p_one = &print->entries[i];
        }
    }
    GFL_ASSERT(p_one != NULL);

    p_one->printWindow.window = win;
    p_one->printWindow.flushPending = FALSE;
    PrintWindow_Print(&p_one->printWindow, print->printQueue, x, y, str, print->font, color);
    p_one->active = TRUE;
}

void WorldTrade_PrintClear(WorldTradePrint *print) {
    int i;

    for (i = 0; i < PRINT_ENTRY_COUNT; i++) {
        WorldTradePrintEntry *entry = &print->entries[i];

        if (entry->active) {
            entry->active = FALSE;
        }
    }
    if (print->stream != NULL) {
        PrintStream_Delete(print->stream);
        print->stream = NULL;
        print->streamWindow = NULL;
    }
}

WorldTradeNumberFont *WorldTrade_NumberFontCreate(u32 unused0, u32 unused1, u32 unused2, HeapID heapId) {
    WorldTradeNumberFont *numberFont =
        GFL_HeapAllocate(heapId, sizeof(WorldTradeNumberFont), FALSE, "worldtrade_adapter.c", 477);

    MI_CpuFill8(numberFont, 0, sizeof(WorldTradeNumberFont));
    numberFont->heapId = heapId;
    numberFont->font = GFL_FontCreate(ARCID_FONT, 3, 0, FALSE, heapId);
    numberFont->printQueue = PrintQueue_CreateDefault(heapId);
    numberFont->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WORLDTRADE, heapId);
    numberFont->wordSet = GFL_WordSetSystemCreateDefault(heapId);
    return numberFont;
}

void WorldTrade_NumberFontDelete(WorldTradeNumberFont *numberFont) {
    GFL_WordSetSystemFree(numberFont->wordSet);
    GFL_MessageDataFree(numberFont->messageData);
    PrintQueue_Free(numberFont->printQueue);
    GFL_FontFree(numberFont->font);
    GFL_HeapFree(numberFont);
}

void WorldTrade_NumberFontMain(WorldTradeNumberFont *numberFont) {
    int i;

    for (i = 0; i < NUMBER_FONT_ENTRY_COUNT; i++) {
        if (numberFont->active[i]) {
            PrintWindow_Flush(&numberFont->printWins[i], numberFont->printQueue);
            if (!numberFont->printWins[i].flushPending) {
                numberFont->active[i] = FALSE;
            }
        }
    }
    PrintQueue_Main(numberFont->printQueue);
}

void WorldTrade_NumberFontPrintNumber(WorldTradeNumberFont *numberFont, int num, int digits, int displayType,
                                      BmpWindow *win, int x, int y) {
    StringBuf *str = GFL_StringBufCreate(32, numberFont->heapId);
    StringBuf *format = GFL_StringBufCreate(32, numberFont->heapId);
    int i;

    GFL_MessageDataLoadStringBuffer(numberFont->messageData, Worldtrade_Text_Empty_90, format);
    WordSetNumber(numberFont->wordSet, 0, num, digits, displayType, TRUE);
    GFL_WordSetFormatStringBuffer(numberFont->wordSet, str, format);

    for (i = 0; i < NUMBER_FONT_ENTRY_COUNT; i++) {
        if (!numberFont->active[i]) {
            numberFont->printWins[i].window = win;
            numberFont->printWins[i].flushPending = FALSE;
            PrintWindow_Print(&numberFont->printWins[i], numberFont->printQueue, x, y, str, numberFont->font,
                              NUMBER_FONT_COLOR);
            numberFont->active[i] = TRUE;
            GFL_StringBufFree(format);
            GFL_StringBufFree(str);
            return;
        }
    }
    GFL_ASSERT(0);
}

void WorldTrade_NumberFontPrintSlash(WorldTradeNumberFont *numberFont, int unused, BmpWindow *win, int x, int y) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(numberFont->messageData, Worldtrade_Text_Empty_91);
    int i;

    for (i = 0; i < NUMBER_FONT_ENTRY_COUNT; i++) {
        if (!numberFont->active[i]) {
            numberFont->printWins[i].window = win;
            numberFont->printWins[i].flushPending = FALSE;
            PrintWindow_Print(&numberFont->printWins[i], numberFont->printQueue, x, y, str, numberFont->font,
                              NUMBER_FONT_COLOR);
            numberFont->active[i] = TRUE;
            GFL_StringBufFree(str);
            return;
        }
    }
    GFL_ASSERT(0);
}
