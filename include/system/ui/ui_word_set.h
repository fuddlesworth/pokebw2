#ifndef POKEBW2_SYSTEM_UI_UI_WORD_SET_H
#define POKEBW2_SYSTEM_UI_UI_WORD_SET_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/ui/ui_string_tool.h"

// Word sets (wordset.c): the words that fill the placeholders in messages

WordSet *GFL_WordSetSystemCreateDefault(HeapID heapId);
// A word set of count words of up to length characters
WordSet *GFL_WordSetSystemCreate(u32 count, u32 length, HeapID heapId);
void GFL_WordSetSystemFree(WordSet *wordSet);
void GFL_WordSetClearAll(WordSet *wordSet);
void GFL_WordSetFormatStringBuffer(WordSet *wordSet, StringBuf *dest, const StringBuf *src);
void GFL_WordSetLoadString(WordSet *wordSet, u32 index, const u16 *str);
void WordSet_LoadSpeciesName(WordSet *wordSet, u32 index, u32 species);
void loadCountryToStringBuffer(WordSet *wordSet, u32 index, u32 country);
void loadCountryAreaToStringBuffer(WordSet *wordSet, u32 index, u32 country, u32 area);
void loadJobAnswerToStringBuffer(WordSet *wordSet, u32 index, u8 job);
void loadHobbyNameToStringBuffer(WordSet *wordSet, u32 index, u8 hobby);
// Puts a Pokémon's species name in a word set
void setPartyPokemonSpeciesNameToStringBuffer(WordSet *wordSet, u32 index, PartyPkm *pkm);
void loadPokemonNicknameToStringBuffer(WordSet *wordSet, u32 index, PartyPkm *pkm);
void loadPokemonTextNameToStringBuffer(WordSet *wordSet, u32 index, u32 species);
void loadPokemonSpeciesTextNameToStringBuffer(WordSet *wordSet, u32 index, PartyPkm *pkm);
void loadMoveNameToStringBuffer(WordSet *wordSet, u32 index, u32 move);
void loadItemNameToStringBuffer(WordSet *wordSet, u32 index, u32 item);
void loadPassPowerToStringBuffer(WordSet *wordSet, u32 index, u32 passPower);
void WordSet_LoadFestivalMission(WordSet *wordSet, u32 index, u8 mission, s32 level);
// An item's name: the plural when plural is set, else the one in message file 481 when a4 is set
void loadItemText(WordSet *wordSet, u32 index, u32 item, BOOL plural, BOOL withArticle);
void loadBagPocketNameToStringBuffer(WordSet *wordSet, u32 index, u32 pocket);
// Puts the player's name in a word set
void copyVarForText(WordSet *wordSet, u32 index, PlayerInfo *playerInfo);
// Puts a place name, from the place names' message file, in a word set
void loadLocationNameToStringBuffer(WordSet *wordSet, u32 index, u32 placeNameId);
void loadMonthToStringBuffer(WordSet *wordSet, u32 index, u32 month);
void GFL_WordSetSetStringBuffer(WordSet *wordSet, u32 index, const StringBuf *stringBuffer, u32 gender, u32 singular,
                                u32 language);

// Formats a number as GFL_WordSetFormatNumber does
void WordSetNumber(WordSet *wordSet, u32 index, s32 number, u32 digits, u32 pad, BOOL ascii);

void setBoxPokemonSpeciesNameToStringBuffer(WordSet *wordSet, u32 index, BoxPkm *pkm);
void loadBoxPokemonNameToStringBuffer(WordSet *wordSet, u32 index, BoxPkm *pkm);
void loadItemTextNameToStringBuffer(WordSet *wordSet, u32 index, u32 item);
void loadItemsNameToStringBuffer(WordSet *wordSet, u32 index, u32 item);
void loadAbilityNameToStringBuffer(WordSet *wordSet, u32 index, u32 ability);
void loadNatureToStringBuffer(WordSet *wordSet, u32 index, u32 nature);
void loadSayingForDisplay(WordSet *wordSet, u32 index, u16 saying);
void WordSet_SetSlotMarkerFlag(WordSet *wordSet, u32 index, u32 value);
void loadTypeTextToStringBuffer(WordSet *wordSet, u32 index, u32 type);
void loadTrainerTypeText(WordSet *wordSet, u32 index, u8 trainerType);
void loadTrainerTypeToStringBuffer(WordSet *wordSet, u32 index, u32 trainerId);
void loadTrainerTypeWithArticleToStringBuffer(WordSet *wordSet, u32 index, u8 trainerType);
void loadTrainerNamesToStringBuffer(WordSet *wordSet, u32 index, u32 trainerId);
void loadStatNameToStringBuffer(WordSet *wordSet, u32 index, u8 stat);
void loadBoxNameForDisplay(WordSet *wordSet, u32 index, BoxSaveAccessor *boxData, u32 box);
void loadQuestionnaireAnswerToStringBuffer(WordSet *wordSet, u32 index, u8 answer);
void loadBattleInstituteMessageForDisplay(WordSet *wordSet, u32 index, u32 rank);
void loadMedalNameToStringBuffer(WordSet *wordSet, u32 index, u8 medal);
void loadMedalRankToStringBuffer(WordSet *wordSet, u32 index, u8 rank, u32 medalType);
void loadFromEmptyFile(WordSet *wordSet, u32 index, u8 messageId);
void loadPokestarLineToStringBuffer(WordSet *wordSet, u32 index, u32 line);
void WordSet_LoadPWTTournamentType(WordSet *wordSet, u32 index, u32 tournament);

#endif // POKEBW2_SYSTEM_UI_UI_WORD_SET_H
