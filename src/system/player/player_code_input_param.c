// The ROM names this file codeInput_param.c.
#include "system/player/player_code_input_param.h"
#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"

// The parameters of the code input screen. Our names

CodeInputParam *CodeInputParam_Create(u32 heapId, u32 mode, u32 max, u32 length, const int *blocks) {
    int i;
    CodeInputParam *param = GFL_HeapAllocate(heapId, sizeof(CodeInputParam), FALSE, "codein_param.c", 55);

    param->mode = mode;
    param->length = length;
    param->str = GFL_StringBufCreate(length + 1, heapId);
    param->max = max;
    for (i = 0; i < CODE_INPUT_BLOCK_COUNT; i++) {
        param->blocks[i] = blocks[i];
    }
    param->blocks[i] = blocks[i - 1];
    return param;
}

void CodeInputParam_Free(CodeInputParam *param) {
    GFL_StringBufFree(param->str);
    GFL_HeapFree(param);
}
