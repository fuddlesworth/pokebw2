#include "types.h"
#include "constants/species.h"
#include "entralink/entralink_rival_select.h"
#include "entralink/funfest_mission/funfest_mission_data.h"
#include "entralink/funfest_mission/funfest_mission_gimmick.h"
#include "entralink/funfest_mission/funfest_mission_hollow.h"
#include "gfl/gfl_gf_standard.h"
#include "nitro/math.h"
#include "system/system_link_festival.h"

// The Pokémon of a hollow mission, by the mission's targetVariant
typedef struct {
    u16 species;
    u8 form;
} FunfestMissionHollowPerson;

static u16 FunfestMissionHollow_GetPersonSpecies(FunfestGimmick *gimmick);
static u8 FunfestMissionHollow_GetPersonForm(FunfestGimmick *gimmick);
static void FunfestMissionHollow_Shuffle(u8 *list, int count, MATHRandContext32 *rand);

// clang-format off
static const FunfestMissionHollowPerson sFunfestMissionHollowPeople[] = {
    { SPECIES_BULBASAUR, 0 }, { SPECIES_GLAMEOW, 0 },   { SPECIES_STUNKY, 0 },    { SPECIES_EEVEE, 0 },
    { SPECIES_FLAREON, 0 },   { SPECIES_VAPOREON, 0 },  { SPECIES_JOLTEON, 0 },   { SPECIES_ESPEON, 0 },
    { SPECIES_UMBREON, 0 },   { SPECIES_GLACEON, 0 },   { SPECIES_LEAFEON, 0 },   { SPECIES_TAILLOW, 0 },
    { SPECIES_SHROOMISH, 0 }, { SPECIES_NINCADA, 0 },   { SPECIES_GULPIN, 0 },    { SPECIES_SPINDA, 0 },
    { SPECIES_WHISMUR, 0 },   { SPECIES_POOCHYENA, 0 }, { SPECIES_ZIGZAGOON, 0 }, { SPECIES_LOTAD, 0 },
    { SPECIES_MAKUHITA, 0 },  { SPECIES_DRAGONAIR, 0 }, { SPECIES_MAGNETON, 0 },  { SPECIES_GABITE, 0 },
    { SPECIES_SHELGON, 0 },   { SPECIES_TOGETIC, 0 },   { SPECIES_CHANSEY, 0 },
};

// clang-format on

void FunfestMissionHollow_Setup(FunfestGimmick *gimmick) {
    FunfestMissionConfig *mission = GetFunfestMissionCfg(gimmick->festival);
    RivalEntry *entries = LinkFestival_GetMissionWork(gimmick->festival)->hollows;
    MATHRandContext32 rand;
    u8 hollows[20];
    int i;

    MI_CpuFill8(entries, 0, sizeof(RivalEntry) * 10);
    FunfestMission_InitRand(mission->seed, 0, &rand);
    for (i = 0; i < 20; i++) {
        hollows[i] = i;
    }
    FunfestMissionHollow_Shuffle(hollows, 20, &rand);
    for (i = 0; i < 10; i++) {
        RivalEntry *entry = &entries[i];

        entries[i].id = hollows[i];
        entry->female = FALSE;
        entry->selected = 1;
        entry->active = 0;
        entry->species = FunfestMissionHollow_GetPersonSpecies(gimmick);
        entry->form = FunfestMissionHollow_GetPersonForm(gimmick);
    }
    FunfestMissionHollow_Shuffle(hollows, 20, &rand);
    for (i = 0; i < 10; i++) {
        hollows[i] = i;
    }
    FunfestMissionHollow_Shuffle(hollows, 10, &rand);
    for (i = 0; i < 2; i++) {
        entries[hollows[i]].female = TRUE;
    }
}

static u16 FunfestMissionHollow_GetPersonSpecies(FunfestGimmick *gimmick) {
    FunfestMissionConfig *mission = GetFunfestMissionCfg(gimmick->festival);
    return sFunfestMissionHollowPeople[mission->info.targetVariant].species;
}

static u8 FunfestMissionHollow_GetPersonForm(FunfestGimmick *gimmick) {
    FunfestMissionConfig *mission = GetFunfestMissionCfg(gimmick->festival);
    return sFunfestMissionHollowPeople[mission->info.targetVariant].form;
}

// Shuffles the list
static void FunfestMissionHollow_Shuffle(u8 *list, int count, MATHRandContext32 *rand) {
    int i;

    for (i = 0; i < count; i++) {
        u32 j = MATH_Rand32(rand, count);
        u8 tmp = list[j];
        list[j] = list[i];
        list[i] = tmp;
    }
}

BOOL FunfestMissionHollow_IsActive(FunfestGimmick *gimmick) {
    FunfestMissionConfig *mission = GetFunfestMissionCfg(gimmick->festival);
    if (mission->info.target == FUNFEST_MISSION_TARGET_HOLLOW && mission->info.targetVariant != 0) {
        return TRUE;
    }
    return FALSE;
}
