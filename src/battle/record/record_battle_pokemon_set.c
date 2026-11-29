#include "battle/record/record_battle_pokemon_set.h"
#include "types.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"
#include "battle/server/server_calculation.h"
#include "battle/server/server_flow.h"
#include "gfl/gfl_gf_standard.h"

void BattleMonSet_Clear(BattleMonSet *set) {
    MI_CpuFill8(set, 0, sizeof(BattleMonSet));
}

void BattleMonSet_Add(BattleMonSet *set, BattleMon *mon) {
    u32 i;
    u8 count = set->count;

    if (count < BATTLE_POKEMON_SET_MAX) {
        for (i = 0; i < count; i++) {
            if (set->mons[i] == mon) {
                return;
            }
        }
        set->mons[set->count] = mon;
        set->damageKind[set->count] = BATTLE_POKEMON_SET_NO_DAMAGE;
        set->damage[set->count] = 0;
        set->substituteDamage[set->count] = 0;
        set->count++;
        if (set->count > set->countMax) {
            set->countMax = set->count;
        }
    }
}

void BattleMonSet_AddDamage(BattleMonSet *set, BattleMon *mon, u16 damage, BOOL substitute) {
    u32 i;

    BattleMonSet_Add(set, mon);
    for (i = 0; i < set->count; i++) {
        if (set->mons[i] == mon) {
            if (substitute) {
                set->substituteDamage[i] += damage;
                set->damageKind[i] = BATTLE_POKEMON_SET_SUBSTITUTE_DAMAGE;
            } else {
                set->damage[i] += damage;
                set->damageKind[i] = BATTLE_POKEMON_SET_HP_DAMAGE;
            }
        }
    }
}

void BattleMonSet_Remove(BattleMonSet *set, BattleMon *mon) {
    u32 count = set->count;
    u32 i;
    u32 j;

    for (i = 0; i < count; i++) {
        if (set->mons[i] == mon) {
            for (j = i + 1; j < set->count; j++) {
                set->mons[j - 1] = set->mons[j];
            }
            set->count--;
            set->getIndex--;
            return;
        }
    }
}

BattleMon *BattleMonSet_Get(BattleMonSet *set, u32 index) {
    if (index < set->count) {
        return set->mons[index];
    }
    return NULL;
}

void BattleMonSet_ResetIndex(BattleMonSet *set) {
    set->getIndex = 0;
}

BattleMon *BattleMonSet_GetNext(BattleMonSet *set) {
    u8 index = set->getIndex;

    if (index < set->count) {
        set->getIndex++;
        return set->mons[index];
    }
    return NULL;
}

BOOL BattleMonSet_GetTotalDamage(const BattleMonSet *set, BattleMon *mon, u32 *damage) {
    u32 i;

    for (i = 0; i < set->count; i++) {
        if (set->mons[i] == mon && set->damageKind[i] != BATTLE_POKEMON_SET_NO_DAMAGE) {
            *damage = set->damage[i] + set->substituteDamage[i];
            return TRUE;
        }
    }
    return FALSE;
}

BOOL BattleMonSet_GetHpDamage(const BattleMonSet *set, BattleMon *mon, u32 *damage) {
    u32 i;

    for (i = 0; i < set->count; i++) {
        if (set->mons[i] == mon && set->damageKind[i] == BATTLE_POKEMON_SET_HP_DAMAGE) {
            *damage = set->damage[i];
            return TRUE;
        }
    }
    return FALSE;
}

u32 BattleMonSet_GetCount(BattleMonSet *set) {
    return set->count;
}

u32 BattleMonSet_GetCountMax(BattleMonSet *set) {
    return set->countMax;
}

void BattleMonSet_SetNumberTargets(BattleMonSet *set, u8 numberTargets) {
    set->numberTargets = numberTargets;
}

BOOL BattleMonSet_IsEmptyAfterTargeting(BattleMonSet *set) {
    if (set->countMax != 0 || set->numberTargets != 0) {
        if (set->count == 0) {
            return TRUE;
        }
        return FALSE;
    }
    return FALSE;
}

u32 BattleMonSet_CopyNotFainted(BattleMonSet *set, BattleMonSet *dest) {
    u32 count;
    u32 i;
    BattleMon *mon;

    BattleMonSet_Clear(dest);
    count = BattleMonSet_GetCount(set);
    for (i = 0; i < count; i++) {
        mon = BattleMonSet_Get(set, i);
        if (!IsFainted(mon)) {
            BattleMonSet_Add(dest, mon);
        }
    }
    return BattleMonSet_GetCount(dest);
}

u32 BattleMonSet_CopyAllies(BattleMonSet *set, BattleMon *mon, BattleMonSet *out) {
    u32 count;
    u32 i;
    BattleMon *other;
    u8 monId;

    BattleMonSet_Clear(out);
    monId = GetMonID(mon);
    count = BattleMonSet_GetCount(set);
    for (i = 0; i < count; i++) {
        other = BattleMonSet_Get(set, i);
        if (IsAllyMonID(monId, GetMonID(other))) {
            BattleMonSet_Add(out, other);
        }
    }
    return BattleMonSet_GetCount(out);
}

u32 BattleMonSet_CopyOpponents(BattleMonSet *set, BattleMon *mon, BattleMonSet *out) {
    u32 count;
    u32 i;
    BattleMon *other;
    u8 monId;

    BattleMonSet_Clear(out);
    monId = GetMonID(mon);
    count = BattleMonSet_GetCount(set);
    for (i = 0; i < count; i++) {
        other = BattleMonSet_Get(set, i);
        if (!IsAllyMonID(monId, GetMonID(other))) {
            BattleMonSet_Add(out, other);
        }
    }
    return BattleMonSet_GetCount(out);
}

void BattleMonSet_RemoveFainted(BattleMonSet *set) {
    BattleMon *mon;

    BattleMonSet_ResetIndex(set);
    while ((mon = BattleMonSet_GetNext(set)) != NULL) {
        if (IsFainted(mon)) {
            BattleMonSet_Remove(set, mon);
        }
    }
}

void SortBySpeed(BattleMonSet *set, BattleServerFlow *flow) {
    u32 i;
    u32 j;

    if (set->count > 1) {
        for (i = 0; i < set->count; i++) {
            set->speed[i] = BattleServerFlow_CalculationSpeed(flow, set->mons[i], TRUE);
        }
        for (i = 0; i < set->count; i++) {
            for (j = i + 1; j < set->count; j++) {
                if (set->speed[j] > set->speed[i] || (set->speed[j] == set->speed[i] && BattleRandom(2))) {
                    BattleMon *mon = set->mons[i];
                    u16 damage = set->damage[i];
                    u16 speed = set->speed[i];

                    set->mons[i] = set->mons[j];
                    set->damage[i] = set->damage[j];
                    set->speed[i] = set->speed[j];
                    set->mons[j] = mon;
                    set->damage[j] = damage;
                    set->speed[j] = speed;
                }
            }
        }
    }
}
