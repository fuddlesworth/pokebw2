// The ROM names this file plist_message.c.
#include "app/party_list/party_list.h"
#include "constants/sound.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_word_set.h"

// The party list's message window, at the bottom of the screen, which prints at once or a character at a time

struct PokemonListMessage {
    // POKELIST_MESSAGE_WINDOW_*, or PARTY_LIST_MESSAGE_WINDOW_NONE
    u32 windowType;
    BmpWindow *window;
    TCBExManager *tcbManager;
    PrintStream *stream;
    StringBuf *str;
    KeyCursor *keyCursor;
    AppPrintSystemCommon printWait;
    BOOL waitInput;
    BOOL dirty;
    PrintQueue *printQueue;
    WordSet *wordSet;
    // Whether the wait icon is to show once the message is printed
    BOOL wantWaitIcon;
    WaitIcon *waitIcon;
};

static BOOL PokemonListMessage_StreamCallback(u32 event);
static void PokemonListMessage_Clear(PokemonListWork *work, PokemonListMessage *msg);

PokemonListMessage *PokemonListMessage_Create(PokemonListWork *work) {
    PokemonListMessage *msg = GFL_HeapAllocate(work->heapId, sizeof(PokemonListMessage), FALSE, "plist_message.c", 100);

    LoadSystemMessageBox(0, 1, 12, 0, work->heapId);
    msg->tcbManager = GFL_TCBExManagerCreate(work->heapId, work->heapId, 1, 0);
    msg->stream = NULL;
    msg->windowType = PARTY_LIST_MESSAGE_WINDOW_NONE;
    msg->dirty = FALSE;
    msg->waitInput = FALSE;
    msg->wordSet = NULL;
    msg->waitIcon = NULL;
    msg->wantWaitIcon = FALSE;
    msg->keyCursor = KeyCursor_Create(15, 1, 1, work->heapId);
    msg->printQueue = PrintQueue_CreateDefault(work->heapId);
    return msg;
}

void PokemonListMessage_Free(PokemonListWork *work, PokemonListMessage *msg) {
    if (msg->windowType != PARTY_LIST_MESSAGE_WINDOW_NONE) {
        PokemonListMessage_Close(work, msg);
    }
    if (msg->waitIcon != NULL) {
        WaitIcon_Free(msg->waitIcon);
    }
    if (msg->stream != NULL) {
        PrintStream_Delete(msg->stream);
        GFL_StringBufFree(msg->str);
    }
    PrintQueue_Clear(msg->printQueue);
    PrintQueue_Free(msg->printQueue);
    KeyCursor_Free(msg->keyCursor);
    GFL_TCBExManagerFree(msg->tcbManager);
    GFL_HeapFree(msg);
}

void PokemonListMessage_Update(PokemonListWork *work, PokemonListMessage *msg) {
    GFL_TCBExManagerUpdate(msg->tcbManager);
    if (msg->stream != NULL) {
        KeyCursor_Update(msg->keyCursor, msg->stream, msg->window);
        if (AppPrintSystemCommon_Update(&msg->printWait, msg->stream) == TRUE) {
            if (msg->waitInput == FALSE || (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) ||
                GFL_HIDIsTouchPressed() == TRUE) {
                if (msg->waitInput == TRUE) {
                    GFL_SoundSEPlay(SEQ_SE_MESSAGE);
                }
                PrintStream_Delete(msg->stream);
                msg->stream = NULL;
                GFL_StringBufFree(msg->str);
            } else {
                KeyCursor_Draw(msg->keyCursor, BmpWindow_GetBitmap(msg->window), 15);
                BmpWindow_FlushChar(msg->window);
            }
        }
    }
    if (msg->dirty == TRUE && PrintQueue_IsBitmapPending(msg->printQueue, BmpWindow_GetBitmap(msg->window)) == FALSE) {
        msg->dirty = FALSE;
        BmpWindow_Transfer(msg->window);
        if (msg->wantWaitIcon == TRUE) {
            msg->wantWaitIcon = FALSE;
            msg->waitIcon = WaitIcon_CreateTCBEx(msg->tcbManager, msg->window, 15, 16, work->heapId);
        }
    }
    PrintQueue_Main(msg->printQueue);
}

void PokemonListMessage_Open(PokemonListWork *work, PokemonListMessage *msg, u32 windowType) {
    msg->windowType = windowType;
    switch (windowType) {
    case PARTY_LIST_MESSAGE_WINDOW_SHORT:
        msg->window = BmpWindow_CreateDynamic(0, 1, 21, 21, 2, 14, TRUE);
        break;
    case PARTY_LIST_MESSAGE_WINDOW_SHORTER:
        msg->window = BmpWindow_CreateDynamic(0, 1, 21, 20, 2, 14, TRUE);
        break;
    case PARTY_LIST_MESSAGE_WINDOW_MENU:
        msg->window = BmpWindow_CreateDynamic(0, 2, 19, 14, 4, 14, TRUE);
        break;
    case PARTY_LIST_MESSAGE_WINDOW_WIDE:
        msg->window = BmpWindow_CreateDynamic(0, 2, 19, 28, 4, 14, TRUE);
        break;
    }
    BmpWindow_DrawFrame(msg->window, WINDOW_FRAME_TRANSFER_VBLANK, 1, 12);
    PokemonListMessage_Clear(work, msg);
}

void PokemonListMessage_Close(PokemonListWork *work, PokemonListMessage *msg) {
    if (msg->windowType != PARTY_LIST_MESSAGE_WINDOW_NONE) {
        if (msg->waitIcon != NULL) {
            WaitIcon_Free(msg->waitIcon);
            msg->waitIcon = NULL;
        }
        BmpWindow_ClearFrame(msg->window, WINDOW_FRAME_TRANSFER_VBLANK);
        BmpWindow_Free(msg->window);
        PrintQueue_Clear(msg->printQueue);
        msg->windowType = PARTY_LIST_MESSAGE_WINDOW_NONE;
    }
}

BOOL PokemonListMessage_IsOpen(PokemonListWork *work, PokemonListMessage *msg) {
    if (msg->windowType == PARTY_LIST_MESSAGE_WINDOW_NONE) {
        return FALSE;
    }
    return TRUE;
}

// Prints a message at once, expanded with the word set if there is one
void PokemonListMessage_Print(PokemonListWork *work, PokemonListMessage *msg, u32 messageId) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);

    if (msg->wordSet != NULL) {
        StringBuf *expanded = GFL_StringBufCreate(256, work->heapId);

        GFL_WordSetFormatStringBuffer(msg->wordSet, expanded, str);
        GFL_StringBufFree(str);
        str = expanded;
    }
    PokemonListMessage_Clear(work, msg);
    PrintQueue_Clear(msg->printQueue);
    PrintQueue_PrintColor(msg->printQueue, BmpWindow_GetBitmap(msg->window), 1, 1, str, work->font, 0x440);
    msg->dirty = TRUE;
    GFL_StringBufFree(str);
}

// Prints a message a character at a time, and waits for A, B or a touch at its end if waitInput is set
void PokemonListMessage_PrintStream(PokemonListWork *work, PokemonListMessage *msg, u32 messageId, BOOL waitInput) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);

    if (msg->wordSet != NULL) {
        StringBuf *expanded = GFL_StringBufCreate(256, work->heapId);

        GFL_WordSetFormatStringBuffer(msg->wordSet, expanded, str);
        GFL_StringBufFree(str);
        str = expanded;
    }
    PokemonListMessage_Clear(work, msg);
    PrintQueue_Clear(msg->printQueue);
    if (msg->stream != NULL) {
        PrintStream_Delete(msg->stream);
        GFL_StringBufFree(msg->str);
    }
    msg->waitInput = waitInput;
    msg->str = str;
    AppPrintSystemCommon_Init(&msg->printWait, APP_PRINT_SYSTEM_COMMON_KEYS | APP_PRINT_SYSTEM_COMMON_TOUCH);
    msg->stream =
        PrintStream_CreateWithCallback(msg->window, 0, 0, msg->str, work->font, TextSpeed_GetCurrentWait(),
                                       msg->tcbManager, 0, work->heapId, 15, PokemonListMessage_StreamCallback);
}

BOOL PokemonListMessage_IsDone(PokemonListWork *work, PokemonListMessage *msg) {
    if (msg->stream == NULL && msg->dirty == FALSE) {
        return TRUE;
    }
    return FALSE;
}

// The events of the messages' control codes: a fanfare, a sound, and waiting for them
static BOOL PokemonListMessage_StreamCallback(u32 event) {
    switch (event) {
    case PARTY_LIST_MESSAGE_EVENT_LEVEL_UP:
        GFL_SoundBGMSetPaused(TRUE);
        GFL_SoundBGMPush();
        GFL_SoundBGMPlay(SEQ_ME_LVUP, 0xffff);
        break;
    case PARTY_LIST_MESSAGE_EVENT_SOUND:
        GFL_SoundSEPlay(SEQ_SE_KON);
        break;
    case PARTY_LIST_MESSAGE_EVENT_WAIT_LEVEL_UP:
        if (GFL_SoundBGMIsPlaying() == FALSE) {
            GFL_SoundBGMPop();
            GFL_SoundBGMSetPaused(FALSE);
            return FALSE;
        }
        return TRUE;
    case PARTY_LIST_MESSAGE_EVENT_WAIT_SOUND:
        return GFL_SoundPlayerIsActiveAny();
    }
    return FALSE;
}

void PokemonListMessage_CreateWordSet(PokemonListWork *work, PokemonListMessage *msg) {
    msg->wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
}

void PokemonListMessage_FreeWordSet(PokemonListWork *work, PokemonListMessage *msg) {
    GFL_WordSetSystemFree(msg->wordSet);
    msg->wordSet = NULL;
}

void PokemonListMessage_SetPkmName(PokemonListWork *work, PokemonListMessage *msg, u32 index, PartyPkm *pkm) {
    loadPokemonNicknameToStringBuffer(msg->wordSet, index, pkm);
}

void PokemonListMessage_SetItemName(PokemonListWork *work, PokemonListMessage *msg, u32 index, u16 item) {
    loadItemNameToStringBuffer(msg->wordSet, index, item);
}

void PokemonListMessage_SetItemTextName(PokemonListWork *work, PokemonListMessage *msg, u32 index, u16 item) {
    loadItemTextNameToStringBuffer(msg->wordSet, index, item);
}

void PokemonListMessage_SetMoveName(PokemonListWork *work, PokemonListMessage *msg, u32 index, u16 move) {
    loadMoveNameToStringBuffer(msg->wordSet, index, move);
}

void PokemonListMessage_SetStatName(PokemonListWork *work, PokemonListMessage *msg, u32 index, u32 stat) {
    loadStatNameToStringBuffer(msg->wordSet, index, stat);
}

void PokemonListMessage_SetNumber(PokemonListWork *work, PokemonListMessage *msg, u32 index, u16 number, u8 digits) {
    WordSetNumber(msg->wordSet, index, number, digits, 0, TRUE);
}

void PokemonListMessage_SetString(PokemonListWork *work, PokemonListMessage *msg, u32 index, const StringBuf *str,
                                  u32 gender) {
    GFL_WordSetSetStringBuffer(msg->wordSet, index, str, gender, 1, 2);
}

static void PokemonListMessage_Clear(PokemonListWork *work, PokemonListMessage *msg) {
    GFL_BitmapFill(BmpWindow_GetBitmap(msg->window), 15);
    BmpWindow_Transfer(msg->window);
}

void PokemonListMessage_LoadFrame(PokemonListWork *work, PokemonListMessage *msg) {
    LoadSystemMessageBox(0, 1, 12, 0, work->heapId);
}

// Shows the wait icon in the window once the message is printed
void PokemonListMessage_ShowWaitIcon(PokemonListWork *work, PokemonListMessage *msg) {
    msg->wantWaitIcon = TRUE;
}

void PokemonListMessage_DrawKeyCursor(PokemonListWork *work, PokemonListMessage *msg) {
    KeyCursor_Erase(msg->keyCursor, BmpWindow_GetBitmap(msg->window), 15);
    BmpWindow_FlushChar(msg->window);
}
