// The ROM names this file strbuf.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"

// Marks a valid buffer, and is cleared when it is freed
#define STRING_BUFFER_MAGIC 0xb6f8d2ec

struct StringBuf {
    u16 size;
    u16 length;
    u32 magic;
    u16 chars[1];
};

static u16 sTerminator = 0xffff;

void GFL_StringBufSetTerminator(u16 terminator) {
    sTerminator = terminator;
}

BOOL GFL_StringBufIsValid(const StringBuf *stringBuffer) {
    if (stringBuffer != NULL && stringBuffer->magic == STRING_BUFFER_MAGIC) {
        return TRUE;
    }
    return FALSE;
}

StringBuf *GFL_StringBufCreate(u32 size, HeapID heapId) {
    // The header and size characters, and one more
    StringBuf *stringBuffer =
        GFL_HeapAllocate(heapId, size * sizeof(u16) + sizeof(StringBuf) - sizeof(u16), FALSE, "strbuf.c", 100);

    stringBuffer->magic = STRING_BUFFER_MAGIC;
    stringBuffer->size = size;
    stringBuffer->length = 0;
    stringBuffer->chars[0] = sTerminator;
    return stringBuffer;
}

void GFL_StringBufFree(StringBuf *stringBuffer) {
    stringBuffer->magic = 0;
    GFL_HeapFree(stringBuffer);
}

void GFL_StringBufClear(StringBuf *stringBuffer) {
    stringBuffer->length = 0;
    stringBuffer->chars[0] = sTerminator;
}

void GFL_StringBufCopy(StringBuf *dest, const StringBuf *src) {
    if (dest->size > src->length) {
        MI_CpuCopy8(src->chars, dest->chars, (src->length + 1) * sizeof(u16));
        dest->length = src->length;
    }
}

StringBuf *GFL_StringBufClone(const StringBuf *stringBuffer, HeapID heapId) {
    StringBuf *clone = GFL_StringBufCreate(stringBuffer->length + 1, heapId);

    GFL_StringBufCopy(clone, stringBuffer);
    return clone;
}

BOOL GFL_StringBufCmp(const StringBuf *a, const StringBuf *b) {
    int i;

    for (i = 0; a->chars[i] == b->chars[i]; i++) {
        if (a->chars[i] == sTerminator) {
            return TRUE;
        }
    }
    return FALSE;
}

u32 GFL_StringBufGetCharCount(const StringBuf *stringBuffer) {
    return stringBuffer->length;
}

void GFL_StringBufInsertTerminator(StringBuf *stringBuffer, u32 length) {
    if (length < stringBuffer->length) {
        stringBuffer->chars[length] = sTerminator;
        stringBuffer->length = length;
    }
}

void GFL_StringBufLoadString(StringBuf *stringBuffer, const u16 *src) {
    stringBuffer->length = 0;
    while (*src != sTerminator) {
        if (stringBuffer->length >= stringBuffer->size - 1) {
            break;
        }
        stringBuffer->chars[stringBuffer->length++] = *src++;
    }
    stringBuffer->chars[stringBuffer->length] = sTerminator;
}

void GFL_StringBufLoadFixedString(StringBuf *stringBuffer, const u16 *str, unsigned int length) {
    unsigned int i;

    if (length <= stringBuffer->size) {
        for (i = 0; i < length - 1; i++) {
            stringBuffer->chars[i] = str[i];
            if (stringBuffer->chars[i] == sTerminator) {
                break;
            }
        }
        stringBuffer->length = i;
        if (i == length - 1) {
            stringBuffer->chars[length - 1] = sTerminator;
        }
    }
}

void GFL_StringBufCopyString(StringBuf *stringBuffer, const u16 *src, u32 length) {
    if (length != 0 && length <= stringBuffer->size) {
        MI_CpuCopy8(src, stringBuffer->chars, length * sizeof(u16));
        stringBuffer->length = length - 1;
    }
}

void GFL_StringBufStoreString(const StringBuf *stringBuffer, u16 *dest, u32 size) {
    u32 i;

    for (i = 0; i < size; i++) {
        dest[i] = stringBuffer->chars[i];
        if (dest[i] == sTerminator) {
            break;
        }
    }
    if (i == size) {
        *(dest + size - 1) = sTerminator;
    }
}

const u16 *GFL_StringBufGetStringPtr(const StringBuf *stringBuffer) {
    return stringBuffer->chars;
}

u16 GFL_StringBufGetTerminator(void) {
    return sTerminator;
}

void GFL_StringBufConcat(StringBuf *dest, const StringBuf *src) {
    if (dest->length + src->length + 1 <= dest->size) {
        MI_CpuCopy8(src->chars, &dest->chars[dest->length], (src->length + 1) * sizeof(u16));
        dest->length += src->length;
    }
}

void GFL_StringBufAppend(StringBuf *stringBuffer, u16 c) {
    if (stringBuffer->length + 1 < stringBuffer->size) {
        stringBuffer->chars[stringBuffer->length++] = c;
        stringBuffer->chars[stringBuffer->length] = sTerminator;
    }
}
