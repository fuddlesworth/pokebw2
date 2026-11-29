#ifndef POKEBW2_SYSTEM_UI_UI_KEY_INFO_H
#define POKEBW2_SYSTEM_UI_UI_KEY_INFO_H

#include "types.h"
#include "struct_decls.h"
#include "system/save_data/save_data_memory_link.h"

// The Key System's key information (key_info.c, a descriptive name). Every value is kept as a constant of a table
// exclusive-ored with the seed, so that a plain number in the save means nothing.

#define KEY_INFO_KEY_COUNT 5
#define KEY_INFO_CITY_COUNT 2
#define KEY_INFO_DIFFICULTY_COUNT 3
#define KEY_INFO_CHAMBER_COUNT 3

// The selected chamber beyond the mystery door, as returned by KeyInfo_GetChamberKey.
enum {
    KEY_INFO_CHAMBER_ROCK_PEAK = 0,
    KEY_INFO_CHAMBER_IRON,
    KEY_INFO_CHAMBER_ICEBERG,
};

struct KeyInfoSave {
    // The keys that are unlocked, and those whose effect is enabled
    u32 unlocked[KEY_INFO_KEY_COUNT];
    u32 enabled[KEY_INFO_KEY_COUNT];
    u32 difficulty;
    u32 city;
    u32 chamber;
    u32 seed;
}; // size: 0x38

// The key system's data that ov331 reads: the key information and the Memory Link's data
struct KeySystemData {
    KeyInfoSave keyInfo;
    MemoryLinkSave memoryLink;
}; // size: 0x214

// Clears the key information and draws its seed
void KeyInfoSave_Init(KeyInfoSave *keyInfo);
// The key information in the save, which is in block 0x45
KeyInfoSave *getKeyInfoSaveBlk(SaveControl *save);
// Whether a key is unlocked
BOOL KeyInfo_IsKeyUnlocked(KeyInfoSave *keyInfo, u32 key);

// Unlocks a key, and enables what it unlocks
void KeyInfo_UnlockKey(KeyInfoSave *keyInfo, u32 key);
void KeyInfo_EnableKey(KeyInfoSave *keyInfo, u32 key);
// Whether what a key unlocks is enabled
BOOL keyEnabler(KeyInfoSave *keyInfo, u32 key);
void SetGameDifficulty(KeyInfoSave *keyInfo, u32 difficulty);
// Sets the city, and the chamber the mystery door leads to
void KeyInfo_SetCityKey(KeyInfoSave *keyInfo, u32 city);
void KeyInfo_SetChamberKey(KeyInfoSave *keyInfo, u32 chamber);
// Returns 1 if the key that switches the city is set
u32 KeyInfo_GetCityKey(KeyInfoSave *keyInfo);
// The difficulty that the keys set, GAME_DIFFICULTY_*
u32 GetGameDifficulty(KeyInfoSave *keyInfo);
// The selected KEY_INFO_CHAMBER_*, defaulting to ROCK_PEAK.
u32 KeyInfo_GetChamberKey(KeyInfoSave *keyInfo);
// The key information and the Memory Link's data in the key system's data that ov331 reads
KeyInfoSave *KeySystemData_GetKeyInfo(KeySystemData *data);
MemoryLinkSave *KeySystemData_GetMemoryLink(KeySystemData *data);
// Clears the key system's data, and the copy of the key information into the save
void KeySystemData_Init(KeySystemData *data);
void KeyInfoSave_Copy(KeyInfoSave *dest, const KeyInfoSave *src);

// The difficulties, which GetGameDifficulty returns
enum {
    GAME_DIFFICULTY_EASY,
    GAME_DIFFICULTY_NORMAL,
    GAME_DIFFICULTY_CHALLENGE,
};

#endif // POKEBW2_SYSTEM_UI_UI_KEY_INFO_H
