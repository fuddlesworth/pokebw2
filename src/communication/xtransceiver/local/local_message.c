// The ROM names this file local_tvt_message.c.
#include "communication/xtransceiver/local/local_message.h"
#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "field/player/player_state.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_word_set.h"
#include "system/zone/zone_data.h"

// The fonts, message banks, word set and windows of the Xtransceiver's calls with the game's characters, named after
// the ROM's "local_tvt_message.c"

// How many windows can wait for their text to be drawn
#define PRINT_COUNT 32

// The frames of the windows of the upper and the lower screen
#define FRAME_CHAR 1
#define FRAME_PALETTE 13
#define SUB_FRAME_CHAR 0x140
#define SUB_FRAME_PALETTE 9

#define TALK_PALETTE 12

struct LocalXtransceiverPrint {
    BmpWindow *window;
    u8 pending;
};

struct LocalXtransceiverMessage {
    TCBExManager *tcbManager;
    KeyCursor *cursor;
    AppPrintSystemCommon printCommon;
    u16 heapId;
    StringBuf *stringBuffer;
    WordSet *wordSet;
    PrintQueue *queue;
    BmpWindow *talkWindow;
    Font *font;
    Font *smallFont;
    PrintStream *stream;
    MessageData *menuMessageData;
    MessageData *talkMessageData;
    MessageData *pokemonMessageData;
    LocalXtransceiverPrint prints[PRINT_COUNT];
    u16 color;
    s16 x;
    s16 y;
    u32 align;
    void (*updateTalk)(LocalXtransceiverMessage *message);
    BOOL talkEndAllowed;
};

static void LocalXtransceiverMessage_GetPrintPosition(LocalXtransceiverMessage *message, BmpWindow *window,
                                                      const StringBuf *stringBuffer, s16 *x, s16 *y);
static void LocalXtransceiverMessage_UpdateTalk(LocalXtransceiverMessage *message);
static void LocalXtransceiverMessage_UpdateTalkKeyWait(LocalXtransceiverMessage *message);

// The cursor that waits for a key, 2 by 2 tiles
// clang-format off
static const u8 sLocalXtransceiverKeyCursor[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x11, 0x11, 0x11, 0x11,
    0x12, 0x11, 0x11, 0x11, 0x20, 0x11, 0x11, 0x21, 0x00, 0x12, 0x11, 0x22, 0x00, 0x20, 0x21, 0x02,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x21, 0x00, 0x00, 0x00,
    0x22, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x22, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

// clang-format on

LocalXtransceiverMessage *LocalXtransceiverMessage_Create(HeapID heapId) {
    LocalXtransceiverMessage *message =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverMessage), TRUE, "local_tvt_message.c", 108);

    message->heapId = heapId;
    message->menuMessageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_XTRANSCEIVER_CALL_NAMES, heapId);
    message->talkMessageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_XTRANSCEIVER_CALL_TALK, heapId);
    message->pokemonMessageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_PARTY_LIST, heapId);
    message->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, message->heapId);
    message->smallFont = GFL_FontCreate(ARCID_FONT, 3, 0, FALSE, message->heapId);
    LoadSystemMessageBox(0, FRAME_CHAR, FRAME_PALETTE, 0, message->heapId);
    LoadSystemMessageBox(4, SUB_FRAME_CHAR, SUB_FRAME_PALETTE, 0, message->heapId);
    GFL_G2DIOLoadNCLR(ARCID_WINFRAME, GetSystemMessageBoxPaletteDataID(0), 0, 0x20, FRAME_PALETTE * 0x20, 0x20,
                      message->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 7, 0, TALK_PALETTE * 0x20, 0x20, message->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 15 * 0x20, 0x20, message->heapId);
    GFL_TextRndResetColorIndexLUT();
    message->tcbManager = GFL_TCBExManagerCreate(message->heapId, message->heapId, 3, 0x100);
    message->stream = NULL;
    message->talkWindow = NULL;
    message->stringBuffer = GFL_StringBufCreate(0x400, message->heapId);
    message->wordSet = GFL_WordSetSystemCreateDefault(message->heapId);
    message->queue = PrintQueue_CreateDefault(message->heapId);
    message->cursor = KeyCursor_CreateEx(15, TRUE, TRUE, message->heapId, sLocalXtransceiverKeyCursor);
    GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG0,
                       GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ, 16, 4);
    return message;
}

void LocalXtransceiverMessage_Free(LocalXtransceiverMessage *message) {
    G2_BlendNone();
    if (message->stream != NULL) {
        PrintStream_Delete(message->stream);
    }
    if (message->talkWindow != NULL) {
        BmpWindow_Free(message->talkWindow);
    }
    KeyCursor_Free(message->cursor);
    PrintQueue_Free(message->queue);
    GFL_WordSetSystemFree(message->wordSet);
    GFL_StringBufFree(message->stringBuffer);
    GFL_TCBExManagerFree(message->tcbManager);
    GFL_FontFree(message->smallFont);
    GFL_FontFree(message->font);
    GFL_MessageDataFree(message->pokemonMessageData);
    GFL_MessageDataFree(message->talkMessageData);
    GFL_MessageDataFree(message->menuMessageData);
    GFL_TextRndResetColorIndexLUT();
    GFL_HeapFree(message);
}

void LocalXtransceiverMessage_Update(LocalXtransceiverMessage *message) {
    int i;

    GFL_TCBExManagerUpdate(message->tcbManager);
    if (message->stream != NULL && message->talkWindow != NULL) {
        message->updateTalk(message);
    }
    PrintQueue_Main(message->queue);
    for (i = 0; i < PRINT_COUNT; i++) {
        PrintQueue *queue = message->queue;

        if (message->prints[i].pending) {
            if (!PrintQueue_IsBitmapPending(queue, BmpWindow_GetBitmap(message->prints[i].window))) {
                BmpWindow_FlushChar(message->prints[i].window);
                message->prints[i].pending = FALSE;
            }
        }
    }
}

Font *LocalXtransceiverMessage_GetFont(LocalXtransceiverMessage *message) {
    return message->font;
}

PrintQueue *LocalXtransceiverMessage_GetPrintQueue(LocalXtransceiverMessage *message) {
    return message->queue;
}

MessageData *LocalXtransceiverMessage_GetMenuMessageData(LocalXtransceiverMessage *message) {
    return message->menuMessageData;
}

MessageData *LocalXtransceiverMessage_GetTalkMessageData(LocalXtransceiverMessage *message) {
    return message->talkMessageData;
}

void LocalXtransceiverMessage_SetColor(LocalXtransceiverMessage *message, u16 color) {
    message->color = color;
}

void LocalXtransceiverMessage_SetPosition(LocalXtransceiverMessage *message, s16 x, s16 y, u32 align) {
    message->x = x;
    message->y = y;
    message->align = align;
}

void LocalXtransceiverMessage_PrintMessage(LocalXtransceiverMessage *message, BmpWindow *window,
                                           MessageData *messageData, u32 messageId) {
    StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(messageData, messageId);

    LocalXtransceiverMessage_Print(message, window, stringBuffer);
    GFL_StringBufFree(stringBuffer);
}

void LocalXtransceiverMessage_Print(LocalXtransceiverMessage *message, BmpWindow *window,
                                    const StringBuf *stringBuffer) {
    LocalXtransceiverPrint *print = NULL;
    PrintQueue *queue;
    int i;
    s16 x;
    s16 y;

    for (i = 0; i < PRINT_COUNT; i++) {
        if (!message->prints[i].pending) {
            print = &message->prints[i];
        }
    }
    print->window = window;
    print->pending = FALSE;
    GFL_WordSetFormatStringBuffer(message->wordSet, message->stringBuffer, stringBuffer);
    GFL_BitmapFill(BmpWindow_GetBitmap(window), message->color & 0x1f);
    LocalXtransceiverMessage_GetPrintPosition(message, window, message->stringBuffer, &x, &y);
    queue = message->queue;
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(print->window), x, y, message->stringBuffer, message->font,
                          message->color);
    print->pending = TRUE;
    LocalXtransceiverMessage_SetPosition(message, 0, 0, LOCAL_XTRANSCEIVER_ALIGN_LEFT);
    LocalXtransceiverMessage_SetColor(message, PRINT_COLOR(15, 2, 0));
}

void LocalXtransceiverMessage_PrintPokemon(LocalXtransceiverMessage *message, BmpWindow *window, PartyPkm *pkm) {
    LocalXtransceiverPrint *print = NULL;
    int i;
    StringBuf *stringBuffer;

    for (i = 0; i < PRINT_COUNT; i++) {
        if (!message->prints[i].pending) {
            print = &message->prints[i];
        }
    }
    print->window = window;
    print->pending = TRUE;
    GFL_BitmapFill(BmpWindow_GetBitmap(window), message->color & 0x1f);
    stringBuffer = GFL_MessageDataLoadStringBufferNew(message->pokemonMessageData, 3);
    loadPokemonNicknameToStringBuffer(message->wordSet, 0, pkm);
    GFL_WordSetFormatStringBuffer(message->wordSet, message->stringBuffer, stringBuffer);
    PrintQueue_PrintColor(message->queue, BmpWindow_GetBitmap(window), 32, 8, message->stringBuffer, message->font,
                          PRINT_COLOR(15, 2, 0));
    GFL_StringBufFree(stringBuffer);
    if (!PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL)) {
        stringBuffer = GFL_MessageDataLoadStringBufferNew(message->pokemonMessageData, 2);
        WordSetNumber(message->wordSet, 0, PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL), 3, 0, TRUE);
        GFL_WordSetFormatStringBuffer(message->wordSet, message->stringBuffer, stringBuffer);
        PrintQueue_PrintColor(message->queue, BmpWindow_GetBitmap(window), 0, 24, message->stringBuffer,
                              message->smallFont, PRINT_COLOR(15, 2, 0));
        GFL_StringBufFree(stringBuffer);
    }
    if (!PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL)) {
        switch (PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL)) {
        case GENDER_MALE:
            GFL_MessageDataLoadStringBuffer(message->pokemonMessageData, 7, message->stringBuffer);
            PrintQueue_PrintColor(message->queue, BmpWindow_GetBitmap(window), 96, 8, message->stringBuffer,
                                  message->font, PRINT_COLOR(5, 6, 0));
            break;
        case GENDER_FEMALE:
            GFL_MessageDataLoadStringBuffer(message->pokemonMessageData, 8, message->stringBuffer);
            PrintQueue_PrintColor(message->queue, BmpWindow_GetBitmap(window), 96, 8, message->stringBuffer,
                                  message->font, PRINT_COLOR(3, 4, 0));
            break;
        }
    }
}

void LocalXtransceiverMessage_DrawFrame(LocalXtransceiverMessage *message, BmpWindow *window) {
    if (BmpWindow_GetBGIndex(window) < 4) {
        BmpWindow_DrawFrame(window, 2, FRAME_CHAR, FRAME_PALETTE);
    } else {
        BmpWindow_DrawFrame(window, 2, SUB_FRAME_CHAR, SUB_FRAME_PALETTE);
    }
}

void LocalXtransceiverMessage_ClearFrame(LocalXtransceiverMessage *message, BmpWindow *window) {
    BmpWindow_ClearFrame(window, 2);
}

void LocalXtransceiverMessage_SetPlayerName(LocalXtransceiverMessage *message, GameData *gameData) {
    copyVarForText(message->wordSet, 0, GetGameDataPlayerInfo(gameData));
}

void LocalXtransceiverMessage_SetSurveyAnswer(LocalXtransceiverMessage *message, u32 index, u16 answer) {
    loadQuestionnaireAnswerToStringBuffer(message->wordSet, index, answer);
}

void LocalXtransceiverMessage_SetPokemonNickname(LocalXtransceiverMessage *message, PartyPkm *pkm, u32 index) {
    loadPokemonNicknameToStringBuffer(message->wordSet, index, pkm);
}

void LocalXtransceiverMessage_SetWord(LocalXtransceiverMessage *message, MessageData *messageData, u16 messageId,
                                      u16 index) {
    StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(messageData, messageId);

    GFL_WordSetSetStringBuffer(message->wordSet, index, stringBuffer, 2, 1, 1);
    GFL_StringBufFree(stringBuffer);
}

void LocalXtransceiverMessage_SetPlaceName(LocalXtransceiverMessage *message, GameData *gameData, u32 index) {
    loadLocationNameToStringBuffer(message->wordSet, index,
                                   ZoneData_GetPlaceNameID(PlayerState_GetZoneID(GameData_GetPlayerState(gameData))));
}

void LocalXtransceiverMessage_SetNumber(LocalXtransceiverMessage *message, s32 number, u32 digits, u32 index) {
    WordSetNumber(message->wordSet, index, number, digits, 0, TRUE);
}

void LocalXtransceiverMessage_OpenTalkWindow(LocalXtransceiverMessage *message, u32 position) {
    if (message->talkWindow == NULL) {
        if (position == LOCAL_XTRANSCEIVER_TALK_TOP) {
            message->talkWindow = BmpWindow_CreateDynamic(0, 1, 1, 30, 4, TALK_PALETTE, TRUE);
        } else if (position == LOCAL_XTRANSCEIVER_TALK_BOTTOM) {
            message->talkWindow = BmpWindow_CreateDynamic(0, 1, 19, 30, 4, TALK_PALETTE, TRUE);
        }
        BmpWindow_DrawFrame(message->talkWindow, 1, FRAME_CHAR, FRAME_PALETTE);
        GFL_BitmapFill(BmpWindow_GetBitmap(message->talkWindow), 15);
        BmpWindow_FlushChar(message->talkWindow);
        BmpWindow_FlushMap(message->talkWindow);
        GFL_BGSystemQueueScriptLoad(0);
    }
    AppPrintSystemCommon_Init(&message->printCommon, 6);
}

void LocalXtransceiverMessage_StartTalk(LocalXtransceiverMessage *message, MessageData *messageData, u32 messageId,
                                        u32 keyWait) {
    if (message->stream != NULL) {
        PrintStream_Delete(message->stream);
        message->stream = NULL;
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(message->talkWindow), 15);
    GFL_MessageDataLoadStringBuffer(messageData, messageId, message->stringBuffer);
    if (message->wordSet != NULL) {
        StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(messageData, messageId);

        GFL_WordSetFormatStringBuffer(message->wordSet, message->stringBuffer, stringBuffer);
        GFL_StringBufFree(stringBuffer);
    }
    message->stream = PrintStream_Create(message->talkWindow, 0, 0, message->stringBuffer, message->font,
                                         TextSpeed_GetCurrentWait(), message->tcbManager, 2, message->heapId, 15);
    switch (keyWait) {
    case FALSE:
    default:
        message->updateTalk = LocalXtransceiverMessage_UpdateTalk;
        break;
    case TRUE:
        message->updateTalk = LocalXtransceiverMessage_UpdateTalkKeyWait;
        message->talkEndAllowed = FALSE;
        break;
    }
}

BOOL LocalXtransceiverMessage_IsTalkFinished(LocalXtransceiverMessage *message) {
    if (message->stream == NULL) {
        return TRUE;
    }
    return FALSE;
}

BOOL LocalXtransceiverMessage_IsTalkPaused(LocalXtransceiverMessage *message) {
    if (PrintStream_GetState(message->stream) != PRINT_STREAM_RUNNING) {
        return TRUE;
    }
    return FALSE;
}

BOOL LocalXtransceiverMessage_IsTalkDone(LocalXtransceiverMessage *message) {
    if (message->stream != NULL) {
        if (PrintStream_GetState(message->stream) == PRINT_STREAM_DONE) {
            return TRUE;
        }
        return FALSE;
    }
    return FALSE;
}

static void LocalXtransceiverMessage_GetPrintPosition(LocalXtransceiverMessage *message, BmpWindow *window,
                                                      const StringBuf *stringBuffer, s16 *x, s16 *y) {
    switch (message->align) {
    case LOCAL_XTRANSCEIVER_ALIGN_LEFT:
        *x = message->x;
        *y = message->y;
        break;
    case LOCAL_XTRANSCEIVER_ALIGN_CENTER: {
        u32 centerX = GFL_BitmapGetWidth(BmpWindow_GetBitmap(window)) / 2;
        u32 centerY = GFL_BitmapGetHeight(BmpWindow_GetBitmap(window)) / 2;

        centerX -= GFL_FontGetBlockWidth(stringBuffer, message->font, 0) / 2;
        centerY -= GFL_FontGetBlockHeight(stringBuffer, message->font) / 2;
        *x = centerX + message->x;
        *y = centerY + message->y;
        break;
    }
    }
}

static void LocalXtransceiverMessage_UpdateTalk(LocalXtransceiverMessage *message) {
    KeyCursor_Update(message->cursor, message->stream, message->talkWindow);
    if (AppPrintSystemCommon_Update(&message->printCommon, message->stream) == TRUE) {
        PrintStream_Delete(message->stream);
        message->stream = NULL;
    }
}

static void LocalXtransceiverMessage_UpdateTalkKeyWait(LocalXtransceiverMessage *message) {
    KeyCursor_Update(message->cursor, message->stream, message->talkWindow);
    if (LocalXtransceiverMessage_IsTalkDone(message)) {
        if (!message->talkEndAllowed) {
            return;
        }
        if (!AppPrintSystemCommon_IsPressed(6)) {
            return;
        }
        GFL_SoundSEPlay(SEQ_SE_MESSAGE);
    }
    if (AppPrintSystemCommon_Update(&message->printCommon, message->stream) == TRUE) {
        PrintStream_Delete(message->stream);
        message->stream = NULL;
    }
}

void LocalXtransceiverMessage_AllowTalkEnd(LocalXtransceiverMessage *message) {
    KeyCursor_ShowWhenDone(message->cursor);
    message->talkEndAllowed = TRUE;
}
