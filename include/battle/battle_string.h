#ifndef POKEBW2_BATTLE_BATTLE_STRING_H
#define POKEBW2_BATTLE_BATTLE_STRING_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"

// Overlay 167's btl_string.c, a guessed name: the battle's message strings, which it loads and fills with the
// names and numbers their arguments give

void BattleString_Init(BattleMainModule *mainModule, u8 clientId, const BattlePokemonCon *pokemonCon, HeapID heapId);
void BattleString_Exit(void);
// A standard message with count arguments that follow
void BattleString_FormatStdMessage(StringBuf *stringBuffer, u16 message, u32 count, ...);
void BattleString_FormatStdMessageArgs(StringBuf *stringBuffer, u16 message, const u32 *args);
void BattleString_FormatSetMessage(StringBuf *stringBuffer, u16 message, const u32 *args);
// "<Pokémon> used <move>!"
void BattleString_FormatMoveMessage(StringBuf *stringBuffer, u8 monId, u16 move);
void BattleString_LoadTrainerWinLoseMessage(StringBuf *stringBuffer, u16 trainerId, u32 result);
void BattleString_LoadUIMessage(StringBuf *stringBuffer, u16 message);
void BattleString_FormatLearnMessage(StringBuf *stringBuffer, u16 message, const u32 *args);
void BattleString_FormatYesNoMessage(StringBuf *stringBuffer, u16 message, const u32 *args);
// The six values of a level up's stat window, two digits each
void BattleString_FormatLevelUpGains(StringBuf *stringBuffer, int hp, int attack, int defense, int specialAttack,
                                     int specialDefense, int speed);
// The same with three digits each
void BattleString_FormatLevelUpStats(StringBuf *stringBuffer, int hp, int attack, int defense, int specialAttack,
                                     int specialDefense, int speed);
void BattleString_FormatMovieScriptMessage(StringBuf *stringBuffer, u32 message);
void BattleString_FormatMovieMessage(StringBuf *stringBuffer, u16 message);
void BattleString_SetStudioWords(void);

#endif // POKEBW2_BATTLE_BATTLE_STRING_H
