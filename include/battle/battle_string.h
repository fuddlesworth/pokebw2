#ifndef POKEBW2_BATTLE_BATTLE_STRING_H
#define POKEBW2_BATTLE_BATTLE_STRING_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"

// Overlay 167's btl_string.c, a guessed name: the battle's message strings, which it loads and fills with the
// names and numbers their arguments give

void BtlString_Init(BtlMainModule *mainModule, u8 clientId, const BtlPokeCon *pokeCon, HeapID heapId);
void BtlString_Exit(void);
// A standard message with count arguments that follow
void BtlString_FormatStdMsg(StrBuf *stringBuffer, u16 message, u32 count, ...);
void BtlString_FormatStdMsgArgs(StrBuf *stringBuffer, u16 message, const u32 *args);
void BtlString_FormatSetMsg(StrBuf *stringBuffer, u16 message, const u32 *args);
// "<Pokémon> used <move>!"
void BtlString_FormatMoveMsg(StrBuf *stringBuffer, u8 monId, u16 move);
void BtlString_LoadTrainerWinLoseMsg(StrBuf *stringBuffer, u16 trainerId, u32 result);
void BtlString_LoadUIMsg(StrBuf *stringBuffer, u16 message);
void BtlString_FormatLearnMsg(StrBuf *stringBuffer, u16 message, const u32 *args);
void BtlString_FormatYesNoMsg(StrBuf *stringBuffer, u16 message, const u32 *args);
// The six values of a level up's stat window, two digits each
void BtlString_FormatLevelUpGains(StrBuf *stringBuffer, int hp, int attack, int defense, int spAttack, int spDefense,
                                  int speed);
// The same with three digits each
void BtlString_FormatLevelUpStats(StrBuf *stringBuffer, int hp, int attack, int defense, int spAttack, int spDefense,
                                  int speed);
void BtlString_FormatMovieScriptMsg(StrBuf *stringBuffer, u32 message);
void BtlString_FormatMovieMsg(StrBuf *stringBuffer, u16 message);
void BtlString_SetStudioWords(void);

#endif // POKEBW2_BATTLE_BATTLE_STRING_H
