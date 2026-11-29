#ifndef POKEBW2_APP_NAME_INPUT_NAME_INPUT_SETUP_H
#define POKEBW2_APP_NAME_INPUT_NAME_INPUT_SETUP_H

#include "types.h"
#include "demo/title/title_background_save.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"

// The name entry, overlay 280

// What the name entry is for. The mode is also the number of the message that asks for the name (the text bank of
// name_input.c)
enum {
    NAME_ENTRY_PLAYER,
    NAME_ENTRY_POKEMON,
    NAME_ENTRY_BOX,
    NAME_ENTRY_RIVAL,
    NAME_ENTRY_FRIEND,
    NAME_ENTRY_GREETING,
    NAME_ENTRY_THANKS,
    NAME_ENTRY_PASSERBY_MESSAGE,
    NAME_ENTRY_AVENUE_NAME,
    NAME_ENTRY_AVENUE_TITLE,
    NAME_ENTRY_FAVORITE_PHRASE,
    // The Plasma Frigate's password
    NAME_ENTRY_PLASMA_PASSWORD,
    NAME_ENTRY_GAME_SYNC_ID,
    NAME_ENTRY_IMPRESSED,
    NAME_ENTRY_TRAINER_MESSAGE,
    NAME_ENTRY_HAPPY_MESSAGE,
    NAME_ENTRY_POKEMON_RENAME,
};

// The digit/profanity checks that skipChecks bypasses; other name validation still runs.
enum {
    NAME_ENTRY_SKIP_DIGIT_LIMIT = 1,
    NAME_ENTRY_SKIP_PROFANITY_CHECK = 2,
    NAME_ENTRY_SKIP_DIGIT_AND_PROFANITY_CHECKS = 3,
};

// The friend name entry uses its key icon when no trainer avatar is available.
#define NAME_ENTRY_FRIEND_KEY_ICON 0xffff

typedef struct {
    u32 mode;
    // The player's gender, a Pokémon's species, or a friend's Union avatar/key-icon selector
    u16 gender;
    // The Pokémon's form, and its sex in the high byte
    u16 sexAndForm;
    PartyPkm *pkm;
    // A StringBuf that the Pokémon name entry formats and prints once the name is given, if not NULL, and the box data
    // and the number of the box, which it names
    StringBuf *boxMessage;
    BoxSaveAccessor *boxes;
    u32 box;
    u32 maxLength;
    // Set when the name is to be left as it was, unchanged or empty (NameEntryParam_IsCanceled)
    u32 canceled;
    // The name, which starts as a default
    StringBuf *name;
    // The save data that the new game creates in the background
    SaveControlInterrupt *saveTask;
    TrainerGameInfoSave *gameInfo;
    // 1 to allow more than 4 digits, 2 to skip the check of profane words
    u32 skipChecks;
    // The save block that a third preset name, for modes that offer some, is read from
    u16 *presetNameSave;
    // Set to which preset name (1 to 3) the name that was entered is, if any
    u32 presetIndex;
} NameEntryParam;

// Overlay 12's name_input_setup.c
// The name starts as a copy of name, if given
NameEntryParam *setupNameEntry(HeapID heapId, u32 mode, u32 gender, u32 sexAndForm, u32 maxLength,
                               const StringBuf *name, TrainerGameInfoSave *gameInfo);
// The name entry for a Pokémon's nickname
NameEntryParam *setupPokemonNameEntry(HeapID heapId, PartyPkm *pkm, u32 maxLength, const StringBuf *name,
                                      TrainerGameInfoSave *gameInfo);
NameEntryParam *pokemonNameEntry(HeapID heapId, PartyPkm *pkm, u32 maxLength, const StringBuf *name,
                                 StringBuf *boxMessage, BoxSaveAccessor *boxes, u32 box, TrainerGameInfoSave *gameInfo);
void NameEntryParam_Free(NameEntryParam *param);
// Copies the entered name, and compares it with a string
void NameEntryParam_GetName(NameEntryParam *param, StringBuf *dest);
BOOL NameEntryParam_IsCanceled(NameEntryParam *param);
BOOL NameEntryParam_CompareName(NameEntryParam *param, const StringBuf *str);
// Overlay 12
void GameBeacon_BroadcastPhrase(StringBuf *name, u8 value);

// The keyboard that each mode last used, a byte of the trainer's info save (not declared in save_control.h)
u8 TrainerGameInfo_GetKeyboardType(TrainerGameInfoSave *info, u32 index);
void TrainerGameInfo_SetKeyboardType(TrainerGameInfoSave *info, u32 index, u8 value);

extern const GameProcFunctions NAME_ENTRY_PROC_FUNCTIONS;
// The sound sequences that the name entry plays, which the new game loads before it
extern const u32 NAME_ENTRY_SOUND_COUNT;
extern const u32 NAME_ENTRY_SOUNDS[];

#endif // POKEBW2_APP_NAME_INPUT_NAME_INPUT_SETUP_H
