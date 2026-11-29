#include "app/party_list/party_list.h"
#include "constants/battle.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "gfl/heap/heap.h"
#include "pml/pml_item.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"

// What an item from the bag does to a Pokémon: whether it can be used, and using it. The ROM doesn't name this file;
// the name is a guess, after the file that does this in HeartGold and SoulSilver

// Special amounts stored in an item's HP restore field
enum {
    HP_RESTORE_QUARTER = 253,
    HP_RESTORE_HALF = 254,
    HP_RESTORE_ALL = 255,
};

static BOOL StatusRecover_PPUp(PartyPkm *pkm, u32 slot, u32 count);
static void StatusRecover_RestoreHp(PartyPkm *pkm, u32 hp, u32 maxHp, u32 amount);
static s32 StatusRecover_AddEffort(s32 effort, s32 total, s32 add, s32 noLimit);
static BOOL StatusRecover_CanChangeFriendship(PartyPkm *pkm, ItemData *data);
static BOOL StatusRecover_ChangeFriendship(PartyPkm *pkm, s32 friendship, s32 add, u16 item, u16 zoneId, u32 heapId);

BOOL StatusRecover_CanUseItem(PartyPkm *pkm, u16 item, u16 pos, u32 heapId) {
    void *data;
    u32 status;
    u32 hp;
    int i;
    s32 atkEffort;
    s32 defEffort;
    s32 speedEffort;
    s32 specialAtkEffort;
    s32 specialDefEffort;
    s32 hpEffort;
    s32 noLimit;
    s32 effort;

    data = PML_ItemReadDataFile(item, ITEM_FILE_DATA, heapId);
    if (PML_ItemGetParam(data, ITEM_PARAM_WORK_TYPE) != ITEM_WORK_PARAMS) {
        GFL_HeapFree(data);
        return FALSE;
    }

    status = GetStatusCond(pkm);
    if (PML_ItemGetParam(data, ITEM_PARAM_SLEEP_HEAL) != 0 && status == CONDITION_SLEEP) {
        GFL_HeapFree(data);
        return TRUE;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_POISON_HEAL) != 0 && status == CONDITION_POISON) {
        GFL_HeapFree(data);
        return TRUE;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_BURN_HEAL) != 0 && status == CONDITION_BURN) {
        GFL_HeapFree(data);
        return TRUE;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_FREEZE_HEAL) != 0 && status == CONDITION_FREEZE) {
        GFL_HeapFree(data);
        return TRUE;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_PARALYSIS_HEAL) != 0 && status == CONDITION_PARALYSIS) {
        GFL_HeapFree(data);
        return TRUE;
    }

    hp = PokemonParty_GetParam(pkm, PKM_PARAM_HP, NULL);
    if ((PML_ItemGetParam(data, ITEM_PARAM_REVIVE) != 0 || PML_ItemGetParam(data, ITEM_PARAM_REVIVE_ALL) != 0) &&
        PML_ItemGetParam(data, ITEM_PARAM_LEVEL_UP) == 0) {
        if (hp == 0) {
            GFL_HeapFree(data);
            return TRUE;
        }
    } else if (PML_ItemGetParam(data, ITEM_PARAM_HP_RESTORE) != 0 && hp != 0 &&
               hp < PokemonParty_GetParam(pkm, PKM_PARAM_MAX_HP, NULL)) {
        GFL_HeapFree(data);
        return TRUE;
    }

    if (PML_ItemGetParam(data, ITEM_PARAM_LEVEL_UP) != 0 && PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL) < 100) {
        GFL_HeapFree(data);
        return TRUE;
    }

    if ((PML_ItemGetParam(data, ITEM_PARAM_PP_UP) != 0 || PML_ItemGetParam(data, ITEM_PARAM_PP_MAX) != 0) &&
        PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1_PP_UP + pos, NULL) < 3 &&
        PML_MoveGetMaxPP(PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + pos, NULL), 0) >= 5) {
        GFL_HeapFree(data);
        return TRUE;
    }

    if (PML_ItemGetParam(data, ITEM_PARAM_PP_RESTORE) != 0 && PokemonParty_CheckPPNeedsReplenish(pkm, pos) == TRUE) {
        GFL_HeapFree(data);
        return TRUE;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_PP_RESTORE_ALL) != 0) {
        for (i = 0; i < 4; i++) {
            if (PokemonParty_CheckPPNeedsReplenish(pkm, i) == TRUE) {
                GFL_HeapFree(data);
                return TRUE;
            }
        }
    }

    hpEffort = PokemonParty_GetParam(pkm, PKM_PARAM_EV_HP, NULL);
    atkEffort = PokemonParty_GetParam(pkm, PKM_PARAM_EV_HP + 1, NULL);
    defEffort = PokemonParty_GetParam(pkm, PKM_PARAM_EV_HP + 2, NULL);
    speedEffort = PokemonParty_GetParam(pkm, PKM_PARAM_EV_HP + 3, NULL);
    specialAtkEffort = PokemonParty_GetParam(pkm, PKM_PARAM_EV_HP + 4, NULL);
    specialDefEffort = PokemonParty_GetParam(pkm, PKM_PARAM_EV_HP + 5, NULL);
    noLimit = PML_ItemGetParam(data, ITEM_PARAM_FRIENDSHIP_UP_1);

    if (PML_ItemGetParam(data, ITEM_PARAM_HP_EV_UP) != 0) {
        effort = PML_ItemGetParam(data, ITEM_PARAM_HP_EV);
        if (effort > 0 && PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL) != SPECIES_SHEDINJA) {
            if ((hpEffort < 100 || noLimit != 0) && hpEffort < 255 &&
                hpEffort + atkEffort + defEffort + speedEffort + specialAtkEffort + specialDefEffort < 510) {
                GFL_HeapFree(data);
                return TRUE;
            }
        } else if (effort < 0) {
            if (hpEffort > 0) {
                GFL_HeapFree(data);
                return TRUE;
            }
            if (StatusRecover_CanChangeFriendship(pkm, data) == TRUE) {
                GFL_HeapFree(data);
                return TRUE;
            }
        }
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_ATTACK_EV_UP) != 0) {
        effort = PML_ItemGetParam(data, ITEM_PARAM_ATTACK_EV);
        if (effort > 0) {
            if ((atkEffort < 100 || noLimit != 0) && atkEffort < 255 &&
                hpEffort + atkEffort + defEffort + speedEffort + specialAtkEffort + specialDefEffort < 510) {
                GFL_HeapFree(data);
                return TRUE;
            }
        } else if (effort < 0) {
            if (atkEffort > 0) {
                GFL_HeapFree(data);
                return TRUE;
            }
            if (StatusRecover_CanChangeFriendship(pkm, data) == TRUE) {
                GFL_HeapFree(data);
                return TRUE;
            }
        }
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_DEFENSE_EV_UP) != 0) {
        effort = PML_ItemGetParam(data, ITEM_PARAM_DEFENSE_EV);
        if (effort > 0) {
            if ((defEffort < 100 || noLimit != 0) && defEffort < 255 &&
                hpEffort + atkEffort + defEffort + speedEffort + specialAtkEffort + specialDefEffort < 510) {
                GFL_HeapFree(data);
                return TRUE;
            }
        } else if (effort < 0) {
            if (defEffort > 0) {
                GFL_HeapFree(data);
                return TRUE;
            }
            if (StatusRecover_CanChangeFriendship(pkm, data) == TRUE) {
                GFL_HeapFree(data);
                return TRUE;
            }
        }
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_SPEED_EV_UP) != 0) {
        effort = PML_ItemGetParam(data, ITEM_PARAM_SPEED_EV);
        if (effort > 0) {
            if ((speedEffort < 100 || noLimit != 0) && speedEffort < 255 &&
                hpEffort + atkEffort + defEffort + speedEffort + specialAtkEffort + specialDefEffort < 510) {
                GFL_HeapFree(data);
                return TRUE;
            }
        } else if (effort < 0) {
            if (speedEffort > 0) {
                GFL_HeapFree(data);
                return TRUE;
            }
            if (StatusRecover_CanChangeFriendship(pkm, data) == TRUE) {
                GFL_HeapFree(data);
                return TRUE;
            }
        }
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_SPECIAL_ATTACK_EV_UP) != 0) {
        effort = PML_ItemGetParam(data, ITEM_PARAM_SPECIAL_ATTACK_EV);
        if (effort > 0) {
            if ((specialAtkEffort < 100 || noLimit != 0) && specialAtkEffort < 255 &&
                hpEffort + atkEffort + defEffort + speedEffort + specialAtkEffort + specialDefEffort < 510) {
                GFL_HeapFree(data);
                return TRUE;
            }
        } else if (effort < 0) {
            if (specialAtkEffort > 0) {
                GFL_HeapFree(data);
                return TRUE;
            }
            if (StatusRecover_CanChangeFriendship(pkm, data) == TRUE) {
                GFL_HeapFree(data);
                return TRUE;
            }
        }
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_SPECIAL_DEFENSE_EV_UP) != 0) {
        effort = PML_ItemGetParam(data, ITEM_PARAM_SPECIAL_DEFENSE_EV);
        if (effort > 0) {
            if ((specialDefEffort < 100 || noLimit != 0) && specialDefEffort < 255 &&
                hpEffort + atkEffort + defEffort + speedEffort + specialAtkEffort + specialDefEffort < 510) {
                GFL_HeapFree(data);
                return TRUE;
            }
        } else if (effort < 0) {
            if (specialDefEffort > 0) {
                GFL_HeapFree(data);
                return TRUE;
            }
            if (StatusRecover_CanChangeFriendship(pkm, data) == TRUE) {
                GFL_HeapFree(data);
                return TRUE;
            }
        }
    }

    GFL_HeapFree(data);
    return FALSE;
}

BOOL StatusRecover_UseItem(PartyPkm *pkm, u16 item, u16 pos, u16 zoneId, u32 heapId) {
    void *data;
    BOOL changed = FALSE;
    BOOL hasEffect;
    u32 status;
    u32 newStatus;
    s32 specialAtkEffort;
    s32 specialDefEffort;
    s32 noLimit;
    s32 add;
    s32 hpEffort;
    s32 hp;
    s32 atkEffort;
    s32 maxHp;
    s32 defEffort;
    s32 speedEffort;
    s32 level;
    int i;
    s32 friendship;
    s32 effort;

    data = PML_ItemReadDataFile(item, ITEM_FILE_DATA, heapId);
    if (PML_ItemGetParam(data, ITEM_PARAM_WORK_TYPE) != ITEM_WORK_PARAMS) {
        GFL_HeapFree(data);
        return changed;
    }

    hasEffect = FALSE;
    status = PokemonParty_GetParam(pkm, PKM_PARAM_STATUS, NULL);
    newStatus = status;
    if (PML_ItemGetParam(data, ITEM_PARAM_SLEEP_HEAL) != 0) {
        newStatus = 0;
        hasEffect = TRUE;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_POISON_HEAL) != 0) {
        newStatus = 0;
        hasEffect = TRUE;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_BURN_HEAL) != 0) {
        newStatus = 0;
        hasEffect = TRUE;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_FREEZE_HEAL) != 0) {
        newStatus = 0;
        hasEffect = TRUE;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_PARALYSIS_HEAL) != 0) {
        newStatus = 0;
        hasEffect = TRUE;
    }
    if (status != newStatus) {
        PokemonParty_SetParam(pkm, PKM_PARAM_STATUS, newStatus);
        changed = TRUE;
    }

    hp = PokemonParty_GetParam(pkm, PKM_PARAM_HP, NULL);
    maxHp = PokemonParty_GetParam(pkm, PKM_PARAM_MAX_HP, NULL);
    if ((PML_ItemGetParam(data, ITEM_PARAM_REVIVE) != 0 || PML_ItemGetParam(data, ITEM_PARAM_REVIVE_ALL) != 0) &&
        PML_ItemGetParam(data, ITEM_PARAM_LEVEL_UP) == 0) {
        if (hp == 0) {
            StatusRecover_RestoreHp(pkm, hp, maxHp, PML_ItemGetParam(data, ITEM_PARAM_HP_RESTORE_AMOUNT));
            changed = TRUE;
        }
        hasEffect = TRUE;
    } else if (PML_ItemGetParam(data, ITEM_PARAM_HP_RESTORE) != 0) {
        if (hp < maxHp) {
            StatusRecover_RestoreHp(pkm, hp, maxHp, PML_ItemGetParam(data, ITEM_PARAM_HP_RESTORE_AMOUNT));
            changed = TRUE;
        }
        hasEffect = TRUE;
    }

    level = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);
    if (PML_ItemGetParam(data, ITEM_PARAM_LEVEL_UP) != 0) {
        if (level < 100) {
            PokemonParty_SetParam(pkm, PKM_PARAM_EXP,
                                  PML_UtilGetPkmLvExp(PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL),
                                                      PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL), level + 1));
            PokemonParty_RecalcStats(pkm);
            // A fainted Pokémon gets back the HP its maximum rose by
            if (hp == 0) {
                u32 newMaxHp = PokemonParty_GetParam(pkm, PKM_PARAM_MAX_HP, NULL);

                StatusRecover_RestoreHp(pkm, hp, newMaxHp, newMaxHp - maxHp);
            }
            changed = TRUE;
        }
        hasEffect = TRUE;
    }

    if (PML_ItemGetParam(data, ITEM_PARAM_EVOLVE) != 0) {
        hasEffect = TRUE;
    }

    if (PML_ItemGetParam(data, ITEM_PARAM_PP_UP) != 0) {
        if (StatusRecover_PPUp(pkm, pos, 1) == TRUE) {
            changed = TRUE;
        }
        hasEffect = TRUE;
    } else if (PML_ItemGetParam(data, ITEM_PARAM_PP_MAX) != 0) {
        if (StatusRecover_PPUp(pkm, pos, 3) == TRUE) {
            changed = TRUE;
        }
        hasEffect = TRUE;
    }

    if (PML_ItemGetParam(data, ITEM_PARAM_PP_RESTORE) != 0) {
        if (PokemonParty_AddPP(pkm, pos, PML_ItemGetParam(data, ITEM_PARAM_PP_RESTORE_AMOUNT)) == TRUE) {
            changed = TRUE;
        }
        hasEffect = TRUE;
    } else if (PML_ItemGetParam(data, ITEM_PARAM_PP_RESTORE_ALL) != 0) {
        for (i = 0; i < 4; i++) {
            if (PokemonParty_AddPP(pkm, i, PML_ItemGetParam(data, ITEM_PARAM_PP_RESTORE_AMOUNT)) == TRUE) {
                changed = TRUE;
            }
        }
        hasEffect = TRUE;
    }

    hpEffort = PokemonParty_GetParam(pkm, PKM_PARAM_EV_HP, NULL);
    atkEffort = PokemonParty_GetParam(pkm, PKM_PARAM_EV_HP + 1, NULL);
    defEffort = PokemonParty_GetParam(pkm, PKM_PARAM_EV_HP + 2, NULL);
    speedEffort = PokemonParty_GetParam(pkm, PKM_PARAM_EV_HP + 3, NULL);
    specialAtkEffort = PokemonParty_GetParam(pkm, PKM_PARAM_EV_HP + 4, NULL);
    specialDefEffort = PokemonParty_GetParam(pkm, PKM_PARAM_EV_HP + 5, NULL);
    noLimit = PML_ItemGetParam(data, ITEM_PARAM_FRIENDSHIP_UP_1);

    if (PML_ItemGetParam(data, ITEM_PARAM_HP_EV_UP) != 0) {
        add = PML_ItemGetParam(data, ITEM_PARAM_HP_EV);
        if (add > 0 && PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL) == SPECIES_SHEDINJA) {
            GFL_HeapFree(data);
            return FALSE;
        }
        effort = StatusRecover_AddEffort(
            hpEffort, atkEffort + defEffort + speedEffort + specialAtkEffort + specialDefEffort, add, noLimit);
        if (effort != -1) {
            hpEffort = effort;
            PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP, hpEffort);
            PokemonParty_RecalcStats(pkm);
            changed = TRUE;
        }
        if (add > 0) {
            hasEffect = TRUE;
        }
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_ATTACK_EV_UP) != 0) {
        add = PML_ItemGetParam(data, ITEM_PARAM_ATTACK_EV);
        effort = StatusRecover_AddEffort(
            atkEffort, hpEffort + defEffort + speedEffort + specialAtkEffort + specialDefEffort, add, noLimit);

        if (effort != -1) {
            atkEffort = effort;
            PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP + 1, atkEffort);
            PokemonParty_RecalcStats(pkm);
            changed = TRUE;
        }
        if (add > 0) {
            hasEffect = TRUE;
        }
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_DEFENSE_EV_UP) != 0) {
        add = PML_ItemGetParam(data, ITEM_PARAM_DEFENSE_EV);
        effort = StatusRecover_AddEffort(
            defEffort, hpEffort + atkEffort + speedEffort + specialAtkEffort + specialDefEffort, add, noLimit);

        if (effort != -1) {
            defEffort = effort;
            PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP + 2, defEffort);
            PokemonParty_RecalcStats(pkm);
            changed = TRUE;
        }
        if (add > 0) {
            hasEffect = TRUE;
        }
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_SPEED_EV_UP) != 0) {
        add = PML_ItemGetParam(data, ITEM_PARAM_SPEED_EV);
        effort = StatusRecover_AddEffort(
            speedEffort, hpEffort + atkEffort + defEffort + specialAtkEffort + specialDefEffort, add, noLimit);

        if (effort != -1) {
            speedEffort = effort;
            PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP + 3, speedEffort);
            PokemonParty_RecalcStats(pkm);
            changed = TRUE;
        }
        if (add > 0) {
            hasEffect = TRUE;
        }
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_SPECIAL_ATTACK_EV_UP) != 0) {
        add = PML_ItemGetParam(data, ITEM_PARAM_SPECIAL_ATTACK_EV);
        effort = StatusRecover_AddEffort(
            specialAtkEffort, hpEffort + atkEffort + defEffort + speedEffort + specialDefEffort, add, noLimit);

        if (effort != -1) {
            specialAtkEffort = effort;
            PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP + 4, specialAtkEffort);
            PokemonParty_RecalcStats(pkm);
            changed = TRUE;
        }
        if (add > 0) {
            hasEffect = TRUE;
        }
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_SPECIAL_DEFENSE_EV_UP) != 0) {
        add = PML_ItemGetParam(data, ITEM_PARAM_SPECIAL_DEFENSE_EV);
        effort = StatusRecover_AddEffort(
            specialDefEffort, hpEffort + atkEffort + defEffort + speedEffort + specialAtkEffort, add, noLimit);

        if (effort != -1) {
            specialDefEffort = effort;
            PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP + 5, specialDefEffort);
            PokemonParty_RecalcStats(pkm);
            changed = TRUE;
        }
        if (add > 0) {
            hasEffect = TRUE;
        }
    }

    if (changed == FALSE && hasEffect == TRUE) {
        GFL_HeapFree(data);
        return FALSE;
    }

    friendship = PokemonParty_GetParam(pkm, PKM_PARAM_HAPPINESS, NULL);
    if (friendship < 100) {
        if (PML_ItemGetParam(data, ITEM_PARAM_FRIENDSHIP_UP_2) != 0) {
            StatusRecover_ChangeFriendship(pkm, friendship, PML_ItemGetParam(data, ITEM_PARAM_FRIENDSHIP_1), item,
                                           zoneId, heapId);
            GFL_HeapFree(data);
            return changed;
        }
    } else if (friendship >= 100 && friendship < 200) {
        if (PML_ItemGetParam(data, ITEM_PARAM_FRIENDSHIP_UP_3) != 0) {
            StatusRecover_ChangeFriendship(pkm, friendship, PML_ItemGetParam(data, ITEM_PARAM_FRIENDSHIP_2), item,
                                           zoneId, heapId);
            GFL_HeapFree(data);
            return changed;
        }
    } else if (friendship >= 200 && friendship <= 255) {
        if (PML_ItemGetParam(data, ITEM_PARAM_FRIENDSHIP_UP_4) != 0) {
            StatusRecover_ChangeFriendship(pkm, friendship, PML_ItemGetParam(data, ITEM_PARAM_FRIENDSHIP_3), item,
                                           zoneId, heapId);
            GFL_HeapFree(data);
            return changed;
        }
    }

    GFL_HeapFree(data);
    return changed;
}

// Raises a move's PP Ups by count, up to 3, and its PP by as much as its maximum rose
static BOOL StatusRecover_PPUp(PartyPkm *pkm, u32 slot, u32 count) {
    u8 ppUp;
    u8 pp;
    u16 move;
    u32 maxPP;

    ppUp = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1_PP_UP + slot, NULL);
    if (ppUp == 3) {
        return FALSE;
    }
    move = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + slot, NULL);
    if (PML_MoveGetMaxPP(move, 0) < 5) {
        return FALSE;
    }
    pp = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1_PP + slot, NULL);
    maxPP = PML_MoveGetMaxPP(move, ppUp);
    if (ppUp + count > 3) {
        ppUp = 3;
    } else {
        ppUp = ppUp + count;
    }
    pp = pp + PML_MoveGetMaxPP(move, ppUp) - maxPP;
    PokemonParty_SetParam(pkm, PKM_PARAM_MOVE1_PP_UP + slot, ppUp);
    PokemonParty_SetParam(pkm, PKM_PARAM_MOVE1_PP + slot, pp);
    return TRUE;
}

// Restores amount HP, or all of it for 255, half for 254 and a quarter for 253
static void StatusRecover_RestoreHp(PartyPkm *pkm, u32 hp, u32 maxHp, u32 amount) {
    if (maxHp == 1) {
        amount = 1;
    } else if (amount == HP_RESTORE_ALL) {
        amount = maxHp;
    } else if (amount == HP_RESTORE_HALF) {
        amount = maxHp / 2;
    } else if (amount == HP_RESTORE_QUARTER) {
        amount = maxHp / 4;
    }
    hp += amount;
    if (hp > maxHp) {
        hp = maxHp;
    }
    PokemonParty_SetParam(pkm, PKM_PARAM_HP, hp);
}

// The effort value after adding add, within 0 to 255, 100 unless noLimit is set, and 510 for all of them with the
// others' total, or -1 if it can't change
static s32 StatusRecover_AddEffort(s32 effort, s32 total, s32 add, s32 noLimit) {
    if (effort == 0 && add < 0) {
        return -1;
    }
    if (effort == 255 && add > 0) {
        return -1;
    }
    if (effort >= 100 && noLimit == 0 && add > 0) {
        return -1;
    }
    if (effort + total >= 510 && add > 0) {
        return -1;
    }
    effort += add;
    if (add > 0 && effort > 100 && noLimit == 0) {
        effort = 100;
    } else if (effort < 0) {
        effort = 0;
    }
    if (effort + total > 510) {
        effort = 510 - total;
    }
    return effort;
}

// Whether the item raises the Pokémon's friendship, by the amount for its range
static BOOL StatusRecover_CanChangeFriendship(PartyPkm *pkm, ItemData *data) {
    s32 friendship = PokemonParty_GetParam(pkm, PKM_PARAM_HAPPINESS, NULL);

    if (friendship >= 255) {
        return FALSE;
    }
    if (friendship < 100) {
        if (PML_ItemGetParam(data, ITEM_PARAM_FRIENDSHIP_UP_2) != 0 &&
            PML_ItemGetParam(data, ITEM_PARAM_FRIENDSHIP_1) > 0) {
            return TRUE;
        }
        return FALSE;
    }
    if (friendship >= 100 && friendship < 200) {
        if (PML_ItemGetParam(data, ITEM_PARAM_FRIENDSHIP_UP_3) != 0 &&
            PML_ItemGetParam(data, ITEM_PARAM_FRIENDSHIP_2) > 0) {
            return TRUE;
        }
        return FALSE;
    }
    if (friendship >= 200 && friendship < 255) {
        if (PML_ItemGetParam(data, ITEM_PARAM_FRIENDSHIP_UP_4) != 0 &&
            PML_ItemGetParam(data, ITEM_PARAM_FRIENDSHIP_3) > 0) {
            return TRUE;
        }
        return FALSE;
    }
    return FALSE;
}

static BOOL StatusRecover_ChangeFriendship(PartyPkm *pkm, s32 friendship, s32 add, u16 item, u16 zoneId, u32 heapId) {
    if (friendship == 255 && add > 0) {
        return FALSE;
    }
    if (friendship == 0 && add < 0) {
        return FALSE;
    }
    FriendshipManagerCalculationItem(pkm, item, zoneId, heapId);
    return TRUE;
}
