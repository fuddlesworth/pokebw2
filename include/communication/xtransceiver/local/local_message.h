#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_MESSAGE_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_MESSAGE_H

#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/ui/ui_print_system.h"

// local_tvt_message.c: the fonts, message banks and windows

// How LocalXtransceiverMessage_SetPosition places the text
enum {
    LOCAL_XTRANSCEIVER_ALIGN_LEFT,
    LOCAL_XTRANSCEIVER_ALIGN_CENTER,
};

// Where the window of a talk is
enum {
    LOCAL_XTRANSCEIVER_TALK_TOP,
    LOCAL_XTRANSCEIVER_TALK_BOTTOM,
};

LocalXtransceiverMessage *LocalXtransceiverMessage_Create(HeapID heapId);
void LocalXtransceiverMessage_Free(LocalXtransceiverMessage *message);
void LocalXtransceiverMessage_Update(LocalXtransceiverMessage *message);
Font *LocalXtransceiverMessage_GetFont(LocalXtransceiverMessage *message);
PrintQueue *LocalXtransceiverMessage_GetPrintQueue(LocalXtransceiverMessage *message);
MessageData *LocalXtransceiverMessage_GetMenuMessageData(LocalXtransceiverMessage *message);
MessageData *LocalXtransceiverMessage_GetTalkMessageData(LocalXtransceiverMessage *message);
// The color and position of the next LocalXtransceiverMessage_Print, which resets them
void LocalXtransceiverMessage_SetColor(LocalXtransceiverMessage *message, u16 color);
void LocalXtransceiverMessage_SetPosition(LocalXtransceiverMessage *message, s16 x, s16 y, u32 align);
void LocalXtransceiverMessage_PrintMessage(LocalXtransceiverMessage *message, BmpWindow *window,
                                           MessageData *messageData, u32 messageId);
void LocalXtransceiverMessage_Print(LocalXtransceiverMessage *message, BmpWindow *window,
                                    const StringBuf *stringBuffer);
// The nickname, level and gender of a party Pokémon
void LocalXtransceiverMessage_PrintPokemon(LocalXtransceiverMessage *message, BmpWindow *window, PartyPkm *pkm);
void LocalXtransceiverMessage_DrawFrame(LocalXtransceiverMessage *message, BmpWindow *window);
void LocalXtransceiverMessage_ClearFrame(LocalXtransceiverMessage *message, BmpWindow *window);
// The words of the messages
void LocalXtransceiverMessage_SetPlayerName(LocalXtransceiverMessage *message, GameData *gameData);
void LocalXtransceiverMessage_SetSurveyAnswer(LocalXtransceiverMessage *message, u32 index, u16 answer);
void LocalXtransceiverMessage_SetPokemonNickname(LocalXtransceiverMessage *message, PartyPkm *pkm, u32 index);
void LocalXtransceiverMessage_SetWord(LocalXtransceiverMessage *message, MessageData *messageData, u16 messageId,
                                      u16 index);
void LocalXtransceiverMessage_SetPlaceName(LocalXtransceiverMessage *message, GameData *gameData, u32 index);
void LocalXtransceiverMessage_SetNumber(LocalXtransceiverMessage *message, s32 number, u32 digits, u32 index);
// The talk of a face: its window at the top or bottom, and the message printed a character at a time
void LocalXtransceiverMessage_OpenTalkWindow(LocalXtransceiverMessage *message, u32 position);
// With keyWait == TRUE, retain the completed stream until ending is allowed and A/B or touch is pressed.
void LocalXtransceiverMessage_StartTalk(LocalXtransceiverMessage *message, MessageData *messageData, u32 messageId,
                                        u32 keyWait);
// True when no talk stream exists, including before the first talk.
BOOL LocalXtransceiverMessage_IsTalkFinished(LocalXtransceiverMessage *message);
// Requires an existing talk stream. True for any state other than RUNNING, including retained DONE.
BOOL LocalXtransceiverMessage_IsTalkPaused(LocalXtransceiverMessage *message);
// True while an existing talk stream has reached the end of its text.
BOOL LocalXtransceiverMessage_IsTalkDone(LocalXtransceiverMessage *message);
// Permits the current key-wait talk to end once its text is DONE and A/B or touch is pressed.
void LocalXtransceiverMessage_AllowTalkEnd(LocalXtransceiverMessage *message);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_MESSAGE_H
