#ifndef POKEBW2_SYSTEM_UI_UI_STRING_TOOL_H
#define POKEBW2_SYSTEM_UI_UI_STRING_TOOL_H

#include "types.h"
#include "struct_decls.h"

// Numbers as strings, raw strings, accents and case, and compressed strings (str_tool.c, a guessed name)

// How GFL_WordSetFormatNumber pads a number to its digits
enum {
    NUMBER_PAD_NONE,
    NUMBER_PAD_SPACE,
    NUMBER_PAD_ZERO,
};

// Writes a number in digits characters, the last of which is always printed; ascii picks ASCII digits over full-width
// ones. A negative number gets a minus sign first
void GFL_WordSetFormatNumber(StringBuf *stringBuffer, s32 number, u32 digits, u32 pad, BOOL ascii);
// Copies at most n characters, the last of which is always the terminator
void wcharsncpy(const u16 *src, u16 *dest, u32 n);
// Returns TRUE if the strings are the same
BOOL wcharscmp(const u16 *a, const u16 *b);
u16 GFL_StringCharToUpperCase(u16 c);
u16 GFL_StringCharRemoveAccents(u16 c);
// Returns TRUE if the strings are the same, taking accented letters as their plain ones
BOOL GFL_StringBufCmpIgnoreAccents(const StringBuf *a, const StringBuf *b);
// Copies src, expanding it if it is compressed, as Trainer names in message file 409 are
void GFL_StringBufUncompress(StringBuf *dest, const StringBuf *src);
BOOL GFL_StringBufIsCompressed(const StringBuf *stringBuffer);

#endif // POKEBW2_SYSTEM_UI_UI_STRING_TOOL_H
