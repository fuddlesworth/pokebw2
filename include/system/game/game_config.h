#ifndef POKEBW2_SYSTEM_GAME_GAME_CONFIG_H
#define POKEBW2_SYSTEM_GAME_GAME_CONFIG_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// Observed saved text speed values; other stored values remain unchanged
enum {
    CONFIG_TEXT_SPEED_SLOW = 0,
    CONFIG_TEXT_SPEED_MID = 1,
    CONFIG_TEXT_SPEED_FAST = 2,
};

// Observed saved battle scene values; other stored values remain unchanged
enum {
    CONFIG_BATTLE_SCENE_ON = 0,
    CONFIG_BATTLE_SCENE_OFF = 1,
};

// Observed saved battle style values; other stored values remain unchanged
enum {
    CONFIG_BATTLE_STYLE_SHIFT = 0,
    CONFIG_BATTLE_STYLE_SET = 1,
};

// Observed saved sound values; other stored values remain unchanged
enum {
    CONFIG_SOUND_STEREO = 0,
    CONFIG_SOUND_MONO = 1,
};

// Observed saved save before ir values; other stored values remain unchanged
enum {
    CONFIG_SAVE_BEFORE_IR_NO_SAVE = 0,
    CONFIG_SAVE_BEFORE_IR_SAVE = 1,
};

// The options, which a save keeps at the start of the block that getTrainerDataBlkAddress returns, so a pointer to one
// is that block's. The fields are named after their accessors; kanji and cgearOn after what the code does with them
struct Config {
    u16 textSpeed : 4;
    u16 soundFlags : 2;
    u16 battleStyle : 1;
    u16 battleScene : 1;
    // The kana or kanji text of the Japanese version, which also sets the message language
    u16 kanji : 1;
    u16 saveBeforeIR : 1;
    // Whether the C-Gear is on, which a continue sets from the answer to the start menu's question
    u16 cgearOn : 1;
    u16 : 5;
    // Never accessed: the second half of the config word
    u16 padding2;
};

// Points the key remaps at the game's table
void initKeyBlk(void);
Config *Config_Create(u32 heapId);
// Copies a config into the save's
void initConfig(const Config *config, Config *dest);
void Config_Init(Config *config);
u32 Config_GetTextSpeed(const Config *config);
void Config_SetTextSpeed(Config *config, u32 value);
u32 getSoundFlags(const Config *config);
void Config_SetSoundFlags(Config *config, u32 value);
BOOL Config_GetBattleScene(const Config *config);
void Config_SetBattleScene(Config *config, u32 value);
BOOL Config_GetBattleStyle(const Config *config);
void Config_SetBattleStyle(Config *config, u32 value);
// Also sets the message language
void Config_SetKanji(Config *config, u32 value);
u32 Config_GetKanji(const Config *config);
void Config_ApplyMessageLanguage(const Config *config);
u32 Config_GetSaveBeforeIR(const Config *config);
void Config_SetSaveBeforeIR(Config *config, u32 value);
u32 Config_GetCGearOn(const Config *config);
void Config_SetCGearOn(Config *config, u32 value);

#endif // POKEBW2_SYSTEM_GAME_GAME_CONFIG_H
