#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_CODE_INPUT_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_CODE_INPUT_H

#include "types.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"

// The Battle Recorder's code input (br_codein.c, the ROM's name; overlay 268): the code input screen of overlay 205
// (app/codein.h) as a part of a Battle Recorder screen, on the lower screen, where the player types a battle video's
// number. Our names

// The groups the digits are shown in, the last one repeated after them
#define BATTLE_RECORDER_CODE_INPUT_BLOCK_COUNT 3

// What the player did
enum {
    BATTLE_RECORDER_CODE_INPUT_RESULT_NONE,
    // Went back with no digit left to erase
    BATTLE_RECORDER_CODE_INPUT_RESULT_CANCEL,
    BATTLE_RECORDER_CODE_INPUT_RESULT_DECIDE,
};

typedef struct {
    // How many digits the code has
    u32 length;
    int blocks[BATTLE_RECORDER_CODE_INPUT_BLOCK_COUNT + 1];
    u32 padding14;
    // The code typed, length characters. The original's name, from BattleRecorderCodeInputParam_Free's assertions
    StringBuf *stringBuffer;
    CellActorUnit *unit;
    BattleRecorderResource *res;
    // Shown where the player touches a key
    BattleRecorderBallEffect *ballEffect;
} BattleRecorderCodeInputParam;

typedef struct BattleRecorderCodeInputWork BattleRecorderCodeInputWork;

BattleRecorderCodeInputWork *BattleRecorderCodeInput_Init(const BattleRecorderCodeInputParam *param, HeapID heapId);
void BattleRecorderCodeInput_Main(BattleRecorderCodeInputWork *work);
// BR_CODEIN_RESULT_*
int BattleRecorderCodeInput_GetResult(const BattleRecorderCodeInputWork *work);
// The number typed, once the result is BATTLE_RECORDER_CODE_INPUT_RESULT_DECIDE
u64 BattleRecorderCodeInput_GetNumber(const BattleRecorderCodeInputWork *work);
void BattleRecorderCodeInput_Exit(BattleRecorderCodeInputWork *work);
// blocks holds the number of digits of each group
BattleRecorderCodeInputParam *BattleRecorderCodeInputParam_Create(u32 heapId, u32 length, CellActorUnit *unit,
                                                                  BattleRecorderResource *res,
                                                                  BattleRecorderBallEffect *ballEffect,
                                                                  const int *blocks);
void BattleRecorderCodeInputParam_Free(BattleRecorderCodeInputParam *codeInput_param);

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_CODE_INPUT_H
