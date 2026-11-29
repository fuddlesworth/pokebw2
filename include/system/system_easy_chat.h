#ifndef POKEBW2_SYSTEM_SYSTEM_EASY_CHAT_H
#define POKEBW2_SYSTEM_SYSTEM_EASY_CHAT_H

// The phrases made of a sentence and words, and the parameter of overlay 185's phrase select, of ARM9 main

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/easy_chat/easy_chat_input_param.h"

// The C-Gear's phrases, which the save keeps
CGearSave *getCGearDataBlkAddress(SaveControl *save);
void CGearPhrases_Init(EasyChatData *phrases);
void CGearPhrases_Get(CGearSave *cgear, u32 index, EasyChatData *sentence);
void CGearPhrases_Set(CGearSave *cgear, u32 index, const EasyChatData *sentence);
// The same block, through the C-Gear's own accessor
CGearSave *CGearPhrases_GetBlock(SaveControl *save);

// Overlay 185, the phrase select
extern const GameProcFunctions EASY_CHAT_INPUT_PROC_FUNCTIONS;

#endif // POKEBW2_SYSTEM_SYSTEM_EASY_CHAT_H
