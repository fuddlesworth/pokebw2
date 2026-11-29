#ifndef POKEBW2_GFL_TEXT_TEXT_STRING_BUFFER_H
#define POKEBW2_GFL_TEXT_TEXT_STRING_BUFFER_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// String buffers (strbuf.c): up to size characters, of which length are used, followed by the terminator. It grew out
// of Gen 4's Strbuf in pokeplatinum's string_gf.c

// Sets the character that ends strings, 0xffff unless changed
void GFL_StringBufSetTerminator(u16 terminator);
BOOL GFL_StringBufIsValid(const StrBuf *stringBuffer);
// A buffer for size characters, the terminator included
StrBuf *GFL_StringBufCreate(u32 size, HeapID heapId);
void GFL_StringBufFree(StrBuf *stringBuffer);
void GFL_StringBufClear(StrBuf *stringBuffer);
// Copies a string to a buffer that is large enough for it, or leaves the buffer as it was
void GFL_StringBufCopy(StrBuf *dest, const StrBuf *src);
void GFL_StringBufCopyString(StrBuf *dest, const u16 *str, u32 length);
StrBuf *GFL_StringBufClone(const StrBuf *stringBuffer, HeapID heapId);
// Returns TRUE if the strings are the same
BOOL GFL_StringBufCmp(const StrBuf *a, const StrBuf *b);
u32 GFL_StringBufGetCharCount(const StrBuf *stringBuffer);
// Cuts the string to length characters
void GFL_StringBufInsertTerminator(StrBuf *stringBuffer, u32 length);
// Sets a buffer to a terminated string, or as much of it as fits
void GFL_StringBufLoadString(StrBuf *stringBuffer, const u16 *src);
// Sets a string buffer to a string of up to length characters
void GFL_StringBufLoadFixedString(StrBuf *stringBuffer, const u16 *str, unsigned int length);
// Sets a buffer to length characters, the terminator included
void GFL_StringBufCopyString(StrBuf *stringBuffer, const u16 *src, u32 length);
// Copies the string out, at most size characters
void GFL_StringBufStoreString(const StrBuf *stringBuffer, u16 *dest, u32 size);
const u16 *GFL_StringBufGetStringPtr(const StrBuf *stringBuffer);
u16 GFL_StringBufGetTerminator(void);
// Appends a string, if it fits whole, or a character
void GFL_StringBufConcat(StrBuf *dest, const StrBuf *src);
void GFL_StringBufAppend(StrBuf *stringBuffer, u16 c);

// From mystatus.c
void textCopy(const u16 *src, StrBuf *dest);
StrBuf *copyTrainerNameToNewStringBuffer(const u16 *name, u32 heapId);

#endif // POKEBW2_GFL_TEXT_TEXT_STRING_BUFFER_H
