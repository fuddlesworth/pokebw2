#ifndef POKEBW2_GFL_TEXT_TEXT_MESSAGE_DATA_H
#define POKEBW2_GFL_TEXT_TEXT_MESSAGE_DATA_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"

// Message files (msgdata.c): a block of messages for each language, encrypted with a key from each message's ID.

// Loads a file of a message archive. With preload set, all its text is read at once, and otherwise each message is
// read from the archive when it is loaded
MessageData *GFL_MessageSystemLoadData(BOOL preload, u16 arcId, u16 fileId, HeapID heapId);
// The same over a whole message file already in memory, which stays the caller's
MessageData *GFL_MessageDataCreateFromHandle(void *file, HeapID heapId);
void GFL_MessageDataFree(MessageData *messageData);
// Loads a message to a buffer, or to a new one, which is cleared if there is no such message
void GFL_MessageDataLoadStringBuffer(MessageData *messageData, u32 messageId, StringBuf *stringBuffer);
StringBuf *GFL_MessageDataLoadStringBufferNew(MessageData *messageData, u32 messageId);
u32 GFL_MessageDataGetLineCount(MessageData *messageData);
// Loads up to size characters of a message, and the terminator after them
void GFL_MessageDataLoadRawString(MessageData *messageData, u32 messageId, u16 *dest, u32 size);
// The language that messages are read in, which is the kana or kanji choice in the Japanese version
void GFL_MessageDataSetDefaultLangID(u8 langId);
u8 GFL_MessageDataGetDefaultLangID(void);

#endif // POKEBW2_GFL_TEXT_TEXT_MESSAGE_DATA_H
