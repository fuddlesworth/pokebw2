#ifndef POKEBW2_BATTLE_BATTLE_STRING_H
#define POKEBW2_BATTLE_BATTLE_STRING_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"

// Overlay 167's btl_string.c, a guessed name: the battle's message strings, which it loads and fills with the
// names and numbers their arguments give

void BattleString_Init(BtlMainModule *mainModule, u8 clientId, const BtlPokeCon *pokemonCon, HeapID heapId);
void BattleString_Exit(void);
// A standard message with count arguments that follow
void BattleString_FormatStdMessage(StrBuf *stringBuffer, u16 message, u32 count, ...);
void BattleString_FormatStdMessageArgs(StrBuf *stringBuffer, u16 message, const u32 *args);
void BattleString_FormatSetMessage(StrBuf *stringBuffer, u16 message, const u32 *args);
// "<Pokémon> used <move>!"
void BattleString_FormatMoveMessage(StrBuf *stringBuffer, u8 monId, u16 move);
void BattleString_LoadTrainerWinLoseMessage(StrBuf *stringBuffer, u16 trainerId, u32 result);
void BattleString_LoadUIMessage(StrBuf *stringBuffer, u16 message);
void BattleString_FormatLearnMessage(StrBuf *stringBuffer, u16 message, const u32 *args);
void BattleString_FormatYesNoMessage(StrBuf *stringBuffer, u16 message, const u32 *args);
// The six values of a level up's stat window, two digits each
void BattleString_FormatLevelUpGains(StrBuf *stringBuffer, int hp, int attack, int defense, int specialAttack,
                                     int specialDefense, int speed);
// The same with three digits each
void BattleString_FormatLevelUpStats(StrBuf *stringBuffer, int hp, int attack, int defense, int specialAttack,
                                     int specialDefense, int speed);
void BattleString_FormatMovieScriptMessage(StrBuf *stringBuffer, u32 message);
void BattleString_FormatMovieMessage(StrBuf *stringBuffer, u16 message);
void BattleString_SetStudioWords(void);

#endif // POKEBW2_BATTLE_BATTLE_STRING_H
