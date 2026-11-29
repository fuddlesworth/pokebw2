#include "types.h"
#include "system/save_data/save_data_c_gear.h"
#include "system/save_data/save_data_save_control.h"
#include "system/system_easy_chat.h"

// The C-Gear's phrases, at the start of the C-Gear's save block, which c_gear_savedata.c owns: their initial state
// and their accessors. The ROM has no string for the file, so the name is a guess. Block 0x20.

void CGearPhrases_Init(EasyChatData *phrases) {
    EasyChatData_InitGreeting(&phrases[0]);
    EasyChatData_InitPreset(&phrases[1], 0);
    EasyChatData_InitPreset(&phrases[2], 1);
    EasyChatData_InitPreset(&phrases[3], 2);
    EasyChatData_InitPreset(&phrases[4], 3);
}

CGearSave *CGearPhrases_GetBlock(SaveControl *save) {
    return getCGearDataBlkAddress(save);
}

CGearSave *getCGearDataBlkAddress(SaveControl *save) {
    return SaveControl_GetBlockPtr(save, SAVE_BLOCK_CGEAR);
}

void CGearPhrases_Get(CGearSave *cgear, u32 index, EasyChatData *sentence) {
    *sentence = cgear->phrases[index];
}

void CGearPhrases_Set(CGearSave *cgear, u32 index, const EasyChatData *sentence) {
    cgear->phrases[index] = *sentence;
}
