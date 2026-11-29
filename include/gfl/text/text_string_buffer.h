#ifndef POKEBW2_GFL_TEXT_TEXT_STRING_BUFFER_H
#define POKEBW2_GFL_TEXT_TEXT_STRING_BUFFER_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// String buffers (strbuf.c): up to size characters, of which length are used, followed by the terminator. It grew out
// of Gen 4's Strbuf in pokeplatinum's string_gf.c

// Sets the character that ends strings, 0xffff unless changed
void GFL_StringBufSetTerminator(u16 terminator);
BOOL GFL_StringBufIsValid(const StringBuf *stringBuffer);
// A buffer for size characters, the terminator included
StringBuf *GFL_StringBufCreate(u32 size, HeapID heapId);
void GFL_StringBufFree(StringBuf *stringBuffer);
void GFL_StringBufClear(StringBuf *stringBuffer);
// Copies a string to a buffer that is large enough for it, or leaves the buffer as it was
void GFL_StringBufCopy(StringBuf *dest, const StringBuf *src);
void GFL_StringBufCopyString(StringBuf *dest, const u16 *str, u32 length);
StringBuf *GFL_StringBufClone(const StringBuf *stringBuffer, HeapID heapId);
// Returns TRUE if the strings are the same
BOOL GFL_StringBufCmp(const StringBuf *a, const StringBuf *b);
u32 GFL_StringBufGetCharCount(const StringBuf *stringBuffer);
// Cuts the string to length characters
void GFL_StringBufInsertTerminator(StringBuf *stringBuffer, u32 length);
// Sets a buffer to a terminated string, or as much of it as fits
void GFL_StringBufLoadString(StringBuf *stringBuffer, const u16 *src);
// Sets a string buffer to a string of up to length characters
void GFL_StringBufLoadFixedString(StringBuf *stringBuffer, const u16 *str, unsigned int length);
// Sets a buffer to length characters, the terminator included
void GFL_StringBufCopyString(StringBuf *stringBuffer, const u16 *src, u32 length);
// Copies the string out, at most size characters
void GFL_StringBufStoreString(const StringBuf *stringBuffer, u16 *dest, u32 size);
const u16 *GFL_StringBufGetStringPtr(const StringBuf *stringBuffer);
u16 GFL_StringBufGetTerminator(void);
// Appends a string, if it fits whole, or a character
void GFL_StringBufConcat(StringBuf *dest, const StringBuf *src);
void GFL_StringBufAppend(StringBuf *stringBuffer, u16 c);

// From mystatus.c
void textCopy(const u16 *src, StringBuf *dest);
StringBuf *copyTrainerNameToNewStringBuffer(const u16 *name, u32 heapId);

// The character that breaks a line
#define CHAR_NEWLINE 0xfffe

#endif // POKEBW2_GFL_TEXT_TEXT_STRING_BUFFER_H
