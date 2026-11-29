#ifndef POKEBW2_SYSTEM_PLAYER_PLAYER_CODE_INPUT_PARAM_H
#define POKEBW2_SYSTEM_PLAYER_PLAYER_CODE_INPUT_PARAM_H

#include "types.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"

// The parameters of the code input screen (codeInput_param.c), where the player types a number such as a Friend Code.
// Our names

// The groups the digits are shown in, the last one repeated after them
#define CODE_INPUT_BLOCK_COUNT 3

// What is asked for, which is also the message shown (text bank 28)
enum {
    CODE_INPUT_MODE_FRIEND_CODE,
    CODE_INPUT_MODE_TRAIN,
    CODE_INPUT_MODE_RANK,
};

struct CodeInputParam {
    // CODEIN_MODE_*
    u32 mode;
    // How many digits the code has
    u32 length;
    int blocks[CODE_INPUT_BLOCK_COUNT + 1];
    u32 padding18;
    // The largest number accepted, in the modes other than the Friend Code's
    int max;
    // The code typed, length characters
    StringBuf *str;
};

// blocks holds the number of digits of each group
CodeInputParam *CodeInputParam_Create(u32 heapId, u32 mode, u32 max, u32 length, const int *blocks);
void CodeInputParam_Free(CodeInputParam *param);

#endif // POKEBW2_SYSTEM_PLAYER_PLAYER_CODE_INPUT_PARAM_H
