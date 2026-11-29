#ifndef POKEBW2_BATTLE_RECORD_RECORD_BATTLE_POKEMON_SET_H
#define POKEBW2_BATTLE_RECORD_RECORD_BATTLE_POKEMON_SET_H

// Overlay 169's btl_monset.c, named descriptively: a set of up to 6 battle Pokemon that a move or an effect picks
// (the targets of a move, the mons that were hit, the allies of a mon), with the damage each one took and the order
// of the set by speed. btl_handler.h's "mon sets in overlay 169's format" are these. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0) where it has them

#include "types.h"
#include "struct_decls.h"

#define BATTLE_POKEMON_SET_MAX 6

// What a mon of the set has taken, for BattleMonSet.damageKind
enum {
    BATTLE_POKEMON_SET_NO_DAMAGE,
    BATTLE_POKEMON_SET_HP_DAMAGE,
    BATTLE_POKEMON_SET_SUBSTITUTE_DAMAGE,
};

typedef struct BattleMonSet {
    BattleMon *mons[BATTLE_POKEMON_SET_MAX];
    u16 damage[BATTLE_POKEMON_SET_MAX];
    u16 substituteDamage[BATTLE_POKEMON_SET_MAX];
    // A BTL_MONSET_*_DAMAGE for each mon
    u8 damageKind[BATTLE_POKEMON_SET_MAX];
    u16 speed[BATTLE_POKEMON_SET_MAX];
    u8 count;
    u8 countMax;
    u8 getIndex;
    u8 numberTargets;
} BattleMonSet;

// Empties the set
void BattleMonSet_Clear(BattleMonSet *set);
// Adds a mon unless it is in the set already or the set is full
void BattleMonSet_Add(BattleMonSet *set, BattleMon *mon);
// Adds a mon and records damage it took, to its substitute if that flag is set
void BattleMonSet_AddDamage(BattleMonSet *set, BattleMon *mon, u16 damage, BOOL substitute);
// Removes a mon from the set
void BattleMonSet_Remove(BattleMonSet *set, BattleMon *mon);
BattleMon *BattleMonSet_Get(BattleMonSet *set, u32 index);
// Restarts BattleMonSet_GetNext
void BattleMonSet_ResetIndex(BattleMonSet *set);
// The next mon of the set, or NULL after the last
BattleMon *BattleMonSet_GetNext(BattleMonSet *set);
// The damage a mon took, HP and substitute together; FALSE when it took none
BOOL BattleMonSet_GetTotalDamage(const BattleMonSet *set, BattleMon *mon, u32 *damage);
// The HP damage a mon took; FALSE when it took none
BOOL BattleMonSet_GetHpDamage(const BattleMonSet *set, BattleMon *mon, u32 *damage);
u32 BattleMonSet_GetCount(BattleMonSet *set);
u32 BattleMonSet_GetCountMax(BattleMonSet *set);
void BattleMonSet_SetNumberTargets(BattleMonSet *set, u8 numberTargets);
// Whether the move had targets (it was aimed at some mon) and every one of them is gone
BOOL BattleMonSet_IsEmptyAfterTargeting(BattleMonSet *set);
// Copies the mons that haven't fainted into dest and returns how many there are
u32 BattleMonSet_CopyNotFainted(BattleMonSet *set, BattleMonSet *dest);
// Copies the mons that are allies of a mon (it too) into out, and returns how many there are
u32 BattleMonSet_CopyAllies(BattleMonSet *set, BattleMon *mon, BattleMonSet *out);
// Copies the mons that are not allies of a mon into out, and returns how many there are
u32 BattleMonSet_CopyOpponents(BattleMonSet *set, BattleMon *mon, BattleMonSet *out);
// Removes the fainted mons
void BattleMonSet_RemoveFainted(BattleMonSet *set);
// Sorts the set by speed, fastest first, with a coin flip for ties
void SortBySpeed(BattleMonSet *set, BattleServerFlow *flow);

#endif // POKEBW2_BATTLE_RECORD_RECORD_BATTLE_POKEMON_SET_H
