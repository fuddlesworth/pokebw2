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

LocalTvtMessage *LocalXtransceiverMessage_Create(HeapID heapId);
void LocalXtransceiverMessage_Free(LocalTvtMessage *message);
void LocalXtransceiverMessage_Update(LocalTvtMessage *message);
Font *LocalXtransceiverMessage_GetFont(LocalTvtMessage *message);
PrintQueue *LocalXtransceiverMessage_GetPrintQueue(LocalTvtMessage *message);
MsgData *LocalXtransceiverMessage_GetMenuMessageData(LocalTvtMessage *message);
MsgData *LocalXtransceiverMessage_GetTalkMessageData(LocalTvtMessage *message);
// The color and position of the next LocalXtransceiverMessage_Print, which resets them
void LocalXtransceiverMessage_SetColor(LocalTvtMessage *message, u16 color);
void LocalXtransceiverMessage_SetPosition(LocalTvtMessage *message, s16 x, s16 y, u32 align);
void LocalXtransceiverMessage_PrintMessage(LocalTvtMessage *message, BmpWin *window, MsgData *messageData,
                                           u32 messageId);
void LocalXtransceiverMessage_Print(LocalTvtMessage *message, BmpWin *window, const StrBuf *stringBuffer);
// The nickname, level and gender of a party Pokémon
void LocalXtransceiverMessage_PrintPokemon(LocalTvtMessage *message, BmpWin *window, PartyPkm *pkm);
void LocalXtransceiverMessage_DrawFrame(LocalTvtMessage *message, BmpWin *window);
void LocalXtransceiverMessage_ClearFrame(LocalTvtMessage *message, BmpWin *window);
// The words of the messages
void LocalXtransceiverMessage_SetPlayerName(LocalTvtMessage *message, GameData *gameData);
void LocalXtransceiverMessage_SetSurveyAnswer(LocalTvtMessage *message, u32 index, u16 answer);
void LocalXtransceiverMessage_SetPokemonNickname(LocalTvtMessage *message, PartyPkm *pkm, u32 index);
void LocalXtransceiverMessage_SetWord(LocalTvtMessage *message, MsgData *messageData, u16 messageId, u16 index);
void LocalXtransceiverMessage_SetPlaceName(LocalTvtMessage *message, GameData *gameData, u32 index);
void LocalXtransceiverMessage_SetNumber(LocalTvtMessage *message, s32 number, u32 digits, u32 index);
// The talk of a face: its window at the top or bottom, and the message printed a character at a time
void LocalXtransceiverMessage_OpenTalkWindow(LocalTvtMessage *message, u32 position);
// With keyWait == TRUE, retain the completed stream until ending is allowed and A/B or touch is pressed.
void LocalXtransceiverMessage_StartTalk(LocalTvtMessage *message, MsgData *messageData, u32 messageId, u32 keyWait);
// True when no talk stream exists, including before the first talk.
BOOL LocalXtransceiverMessage_IsTalkFinished(LocalTvtMessage *message);
// Requires an existing talk stream. True for any state other than RUNNING, including retained DONE.
BOOL LocalXtransceiverMessage_IsTalkPaused(LocalTvtMessage *message);
// True while an existing talk stream has reached the end of its text.
BOOL LocalXtransceiverMessage_IsTalkDone(LocalTvtMessage *message);
// Permits the current key-wait talk to end once its text is DONE and A/B or touch is pressed.
void LocalXtransceiverMessage_AllowTalkEnd(LocalTvtMessage *message);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_MESSAGE_H
