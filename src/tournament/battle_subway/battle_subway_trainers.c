#include "types.h"
#include "battle/facility/facility_tool.h"
#include "constants/pokemon.h"
#include "field/player/player_state.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "pml/pml_pokemon_party.h"
#include "struct_decls.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_data.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/game/game_version.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_battle_subway.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_save_control.h"
#include "tournament/battle_subway/battle_subway_script.h"

// Battle Subway trainer selection and team construction. The file name is descriptive; the ROM gives none here.

static inline u16 BSubwayScript_PickTrainerInRanges(BSubwayScriptWork *bsw, const BSubwayTrainerRange *ranges,
                                                    u16 level);

BattleSetup *BattleSubwayScript_CreateBattleSetup(BSubwayScriptWork *bsw, GameSystem *gsys) {
    PokemonParty *party;
    PokemonParty *source;
    PartyPkm *pkm;
    BattleSetup *result;
    s32 i;

    party = PokemonParty_Create(0x8004);
    source = BattleSubwayScript_GetParty(bsw);
    PokemonParty_InitCore(party, bsw->memberCount);
    for (i = 0; i < bsw->memberCount; i++) {
        pkm = PokemonParty_GetPkm(source, bsw->memberSlots[i]);
        PokemonParty_AddPkm(party, pkm);
    }
    result = SetupTrialHouseBattle(gsys, party, bsw->playMode, bsw->trainers, &bsw->partners[bsw->partnerIndex],
                                   bsw->memberCount);
    GFL_HeapFree(party);
    return result;
}

// The legacy getter forwards opaque storage to the wireless-battle proc, which currently ignores it.
void *BattleSubwayScript_GetNameInputEncounterWork(BSubwayScriptWork *bsw) {
    return bsw->nameInputEncounterWork;
}

// The trainers of the super trains from the fifth streak on
static const BSubwayTrainerRange sSuperTopTrainerRange[1] = {
    { 200, 299 },
};

// The trainers of a normal train's last car, by streak
static const BSubwayTrainerRange sNormalLastTrainerRanges[2] = {
    { 50, 69 },
    { 70, 89 },
};

// The trainers of a normal train's first six cars, by streak
static const BSubwayTrainerRange sNormalTrainerRanges[3] = {
    { 0, 49 },
    { 30, 69 },
    { 50, 109 },
};

// The trainers of a super train's first six cars, by streak
static const BSubwayTrainerRange sSuperTrainerRanges[4] = {
    { 110, 159 },
    { 140, 179 },
    { 160, 199 },
    { 180, 219 },
};

// The trainers of a super train's last car, by streak
static const BSubwayTrainerRange sSuperLastTrainerRanges[4] = {
    { 160, 179 },
    { 180, 199 },
    { 200, 219 },
    { 220, 239 },
};

static inline u16 BSubwayScript_PickTrainerInRanges(BSubwayScriptWork *bsw, const BSubwayTrainerRange *ranges,
                                                    u16 level) {
    const BSubwayTrainerRange *range = ranges + level;
    u16 count = range->max - range->min + 1;

    return range->min + randFFFFFFFFdivFFFF(bsw) % count;
}

u16 BattleSubwayScreen_DrawTrainerNumber(BSubwayScriptWork *bsw, u16 level, u8 index, u32 mode, u8 side) {
    BOOL super;
    s32 boss;
    u16 trainerId;

    trainerId = 0;
    super = FALSE;
    boss = -1;
    switch (mode) {
    case BATTLE_SUBWAY_MODE_SUPER_SINGLE:
    case BATTLE_SUBWAY_MODE_SUPER_DOUBLE:
    case BATTLE_SUBWAY_MODE_SUPER_MULTI:
    case BATTLE_SUBWAY_MODE_SUPER_COMM_MULTI:
        super = TRUE;
        break;
    }
    if (index == 6) {
        if (!super) {
            if (level == 2) {
                boss = 0;
            }
        } else if (level == 6) {
            boss = 1;
        }
    }
    if (boss != -1) {
        switch (mode) {
        case BATTLE_SUBWAY_MODE_SINGLE:
        case BATTLE_SUBWAY_MODE_SUPER_SINGLE:
            if (boss == 0) {
                trainerId = 0x132;
            } else if (boss == 1) {
                trainerId = 0x133;
            }
            break;
        case BATTLE_SUBWAY_MODE_DOUBLE:
        case BATTLE_SUBWAY_MODE_SUPER_DOUBLE:
            if (boss == 0) {
                trainerId = 0x134;
            } else if (boss == 1) {
                trainerId = 0x135;
            }
            break;
        case BATTLE_SUBWAY_MODE_MULTI:
        case BATTLE_SUBWAY_MODE_COMM_MULTI:
        case BATTLE_SUBWAY_MODE_SUPER_MULTI:
        case BATTLE_SUBWAY_MODE_SUPER_COMM_MULTI:
            if (boss == 0) {
                if (side == 0) {
                    trainerId = 0x137;
                } else {
                    trainerId = 0x136;
                }
            } else if (boss == 1) {
                if (side == 0) {
                    trainerId = 0x139;
                } else {
                    trainerId = 0x138;
                }
            }
            break;
        }
    } else if (!super) {
        if (level < 3) {
            if (index < 6) {
                trainerId = BSubwayScript_PickTrainerInRanges(bsw, sNormalTrainerRanges, level);
            } else if (level < 2) {
                trainerId = BSubwayScript_PickTrainerInRanges(bsw, sNormalLastTrainerRanges, level);
            }
        }
    } else if (level < 4) {
        if (index < 6) {
            trainerId = BSubwayScript_PickTrainerInRanges(bsw, sSuperTrainerRanges, level);
        } else {
            trainerId = BSubwayScript_PickTrainerInRanges(bsw, sSuperLastTrainerRanges, level);
        }
    } else {
        trainerId = sSuperTopTrainerRange[0].min +
                    randFFFFFFFFdivFFFF(bsw) % (sSuperTopTrainerRange[0].max - sSuperTopTrainerRange[0].min + 1);
    }
    return trainerId;
}

BOOL BattleSubwayScript_CreateTrainer(BSubwayScriptWork *bsw, BSubwayTrainer *trainer, u16 trainerId, u32 count,
                                      const u16 *species, const u16 *items, BSubwayTeamConfig *config, HeapID heapId) {
    return BattleInst_MakeRomTrainerAndTeam(trainer, trainerId, count, species, items, config, heapId);
}

u8 BattleSubwayScript_GetMonIv(u32 value) {
    if (value < 100) {
        return 3;
    }
    if (value < 120) {
        return 6;
    }
    if (value < 140) {
        return 9;
    }
    if (value < 160) {
        return 12;
    }
    if (value < 180) {
        return 15;
    }
    if (value < 200) {
        return 18;
    }
    if (value < 220) {
        return 21;
    }
    return 31;
}

void BattleSubwayScript_CreatePartnerMons(BSubwayScriptWork *bsw, BSubwayTrainer *trainer, u16 trainerId, u32 count,
                                          const BSubwayTeamConfig *config, HeapID heapId) {
    u8 iv;
    void *temp;
    s32 i;

    temp = BattleInst_MakeRomTrainer(trainer, 0xd4, trainerId, 15, heapId);
    iv = BattleSubwayScript_GetMonIv(trainerId);
    for (i = 0; i < 2; i++) {
        BattleInst_MakeRomPokemon(&trainer->pokemon[i], 0xd3, config->files[i], config->id, config->pids[i], iv, i,
                                  count, heapId);
    }
    GFL_HeapFree(temp);
}

u16 randFFFFFFFFdivFFFF(BSubwayScriptWork *bsw) {
    return GFL_RandomLC(0xffffffff) / 0xffff;
}
