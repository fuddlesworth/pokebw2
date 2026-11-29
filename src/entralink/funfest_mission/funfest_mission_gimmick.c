#include "types.h"
#include "constants/items.h"
#include "constants/pokemon.h"
#include "entralink/funfest_mission/funfest_mission_gimmick.h"
#include "entralink/funfest_mission/funfest_mission_people.h"
#include "field/actor/actor.h"
#include "field/script/script.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "nitro/fx.h"
#include "nitro/mi.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "system/system_link_festival.h"
#include "system/zone/zone_data.h"

// What the Pokémon quiz's answerChoice holds while the answer isn't among the choices
#define QUIZ_NO_ANSWER_CHOICE 0xff

// What GetTriggerSCRIDAtPositionGrid and GetTriggerSCRIDAtPositionRail return where no trigger is

static BOOL FunfestMissionGimmick_IsInList(u16 value, const u16 *list, int count);
static u16 FunfestMissionGimmick_RandomNotInList(u16 max, const u16 *list, int count);
static BOOL FunfestMissionGimmick_DeleteBlockedPeople(FunfestGimmick *gimmick, FunfestMissionWork *work);
static BOOL FunfestMissionGimmick_IsGridPlaceBlocked(FunfestGimmick *gimmick, FunfestMissionWork *work, int index,
                                                     const VecFx32 *position);
static BOOL FunfestMissionGimmick_IsRailPlaceBlocked(FunfestGimmick *gimmick, FunfestMissionWork *work, int index,
                                                     const RailPosition *position);
static void FunfestMissionGimmick_DeletePersonActor(FunfestMissionWork *work, int index);

void FunfestMissionGimmick_LoadActorResource(FunfestGimmick *gimmick, FunfestMissionWork *work) {
    FieldActorSystem_LoadStaticBillboardActor(gimmick->actors, FunfestMissionPeople_GetObjCode(work, gimmick->mission));
}

void FunfestMissionGimmick_RemoveBlockedPeople(FunfestGimmick *gimmick, FunfestMissionWork *work) {
    if (work->actorCount != 0) {
        FunfestMissionGimmick_DeleteBlockedPeople(gimmick, work);
    }
}

void FunfestMissionGimmick_RemovePerson(FunfestGimmick *gimmick, FunfestMissionWork *work, u16 zoneId, int index) {
    if (work->actorCount != 0) {
        FunfestMissionPeople_GetZone(work, zoneId)->removed[index] = TRUE;
        SetActorHidden(work->actors[index], TRUE);
        FunfestMissionGimmick_DeletePersonActor(work, index);
    }
}

BOOL FunfestMissionGimmick_End(FunfestGimmick *gimmick, FunfestMissionWork *work) {
    BOOL result = TRUE;
    int i;

    if (work->placeCount == 0) {
        result = FALSE;
    }
    if (work->actorCount != 0) {
        for (i = 0; i < 4; i++) {
            FunfestMissionGimmick_DeletePersonActor(work, i);
        }
    }
    MI_CpuClear32(work, sizeof(FunfestMissionWork));
    return result;
}

void FunfestMissionGimmick_BoostPartyLevels(FunfestGimmick *gimmick, PokemonParty *party) {
    int count;
    int bonus;
    int i;
    PartyPkm *pkm;
    int level;
    u32 species;

    if (gimmick->mission->info.target == FUNFEST_MISSION_TARGET_BATTLE) {
        count = PokemonParty_GetPkmCount(party);
        bonus = LinkFestival_GetTotalScore(gimmick->festival);
        if (bonus > 30) {
            bonus = 30;
        }
        for (i = 0; i < count; i++) {
            pkm = PokemonParty_GetPkm(party, i);
            level = bonus + PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);
            if (level > 100) {
                level = 100;
            }
            species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
            PokemonParty_SetParam(
                pkm, PKM_PARAM_EXP,
                PML_UtilGetPkmLvExp(species, PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL), level));
            PokemonParty_RecalcStats(pkm);
        }
    }
}

void FunfestMissionGimmick_GetItemExchangeInfo(FunfestGimmick *gimmick, FieldActor *actor, u16 slot0, u16 slot1,
                                               u16 *item0, u16 *item1) {
    const FunfestMissionAnswers *answers;

    if (gimmick->mission->info.target != FUNFEST_MISSION_TARGET_ITEM_EXCHANGE) {
        *item0 = ITEM_POTION;
        *item1 = ITEM_SUPER_POTION;
        return;
    }
    answers = &FunfestMissionPeople_Answers[gimmick->mission->info.targetVariant];
    *item0 = answers->values[GetActorUserParam(actor, 0)][slot0];
    *item1 = answers->values[GetActorUserParam(actor, 1)][slot1];
}

void FunfestMissionGimmick_GetItemSaleInfo(FunfestGimmick *gimmick, FieldActor *actor, u16 *item, u16 *price) {
    u8 onSale = FunfestMissionPeople_IsOnSale(gimmick->mission);
    int value;

    if (gimmick->mission->info.target != FUNFEST_MISSION_TARGET_ITEM_SALE) {
        *item = ITEM_POTION;
        *price = 300;
        return;
    }
    *item = GetActorUserParam(actor, 0);
    value = GetActorUserParam(actor, 2);
    if (onSale) {
        // In tenths of the price: 80% to 490%
        u32 rate = GFL_RandomLC(42) + 8;
        value = value / 10 * rate;
    }
    if (value > 59800) {
        value = 59800;
    }
    *price = value;
}

void FunfestMissionGimmick_MakePokemonQuiz(FunfestGimmick *gimmick, u16 *count, u16 *answer, u16 *answerChoice) {
    u16 picked[10];
    u8 order[10];
    FunfestMissionQuiz *quiz = &gimmick->quiz;
    FunfestMissionWork *work = &gimmick->work->people;
    u32 max;
    const u16 *species;
    u8 total;
    int i;
    u8 temp;
    u8 j;

    MI_CpuFill8(quiz, 0, sizeof(FunfestMissionQuiz));
    quiz->count = LinkFestival_GetScore(gimmick->festival);
    if (quiz->count < 3) {
        quiz->count = 3;
    } else if (quiz->count > 10) {
        quiz->count = 10;
    }

    total = quiz->count;
    if (total < 5) {
        total = 5;
    }
    max = work->speciesCount / 2;
    species = work->species;
    for (i = 0; i < total; i++) {
        order[i] = i;
        picked[i] = FunfestMissionGimmick_RandomNotInList(max, picked, i);
        quiz->species[i] = species[picked[i]];
    }

    quiz->answer = GFL_RandomLC(quiz->count);
    for (i = 0; i < total; i++) {
        temp = order[i];
        j = GFL_RandomLC(total);
        order[i] = order[j];
        order[j] = temp;
    }

    quiz->answerChoice = QUIZ_NO_ANSWER_CHOICE;
    for (i = 0; i < 5; i++) {
        quiz->choices[i] = quiz->species[order[i]];
        if (order[i] == quiz->answer) {
            quiz->answerChoice = i;
        }
    }
    if (quiz->answerChoice == QUIZ_NO_ANSWER_CHOICE) {
        quiz->answerChoice = GFL_RandomLC(5);
        quiz->choices[quiz->answerChoice] = quiz->species[quiz->answer];
    }

    *count = quiz->count;
    *answer = quiz->answer;
    *answerChoice = quiz->answerChoice;
}

u16 FunfestMissionGimmick_GetQuizSpecies(FunfestGimmick *gimmick, u8 index) {
    return gimmick->quiz.species[index];
}

u16 FunfestMissionGimmick_GetQuizChoice(FunfestGimmick *gimmick, u8 index) {
    return gimmick->quiz.choices[index];
}

static BOOL FunfestMissionGimmick_IsInList(u16 value, const u16 *list, int count) {
    int i;

    for (i = 0; i < count; i++) {
        if (value == list[i]) {
            return TRUE;
        }
    }
    return FALSE;
}

static u16 FunfestMissionGimmick_RandomNotInList(u16 max, const u16 *list, int count) {
    u16 value;

    do {
        value = GFL_RandomLC(max);
    } while (FunfestMissionGimmick_IsInList(value, list, count));
    return value;
}

static BOOL FunfestMissionGimmick_DeleteBlockedPeople(FunfestGimmick *gimmick, FunfestMissionWork *work) {
    FunfestMissionZone *zone = FunfestMissionPeople_GetZone(work, work->zoneId);
    int i;

    for (i = 0; i < work->actorCount; i++) {
        const ZoneBGEntity *place = &work->places[work->placeIndex[i]];

        if (zone->removed[i] == FALSE && work->actors[i] != NULL) {
            if (place->isRail == FALSE) {
                VecFx32 position;

                GetBGEntityCenterPositionGrid(place, &position);
                if (FunfestMissionGimmick_IsGridPlaceBlocked(gimmick, work, i, &position)) {
                    zone->removed[i] = TRUE;
                    FunfestMissionGimmick_DeletePersonActor(work, i);
                }
            } else {
                RailPosition position;

                GetBGEntityPositionRail(place, &position);
                if (FunfestMissionGimmick_IsRailPlaceBlocked(gimmick, work, i, &position)) {
                    zone->removed[i] = TRUE;
                    FunfestMissionGimmick_DeletePersonActor(work, i);
                }
            }
        }
    }
    return TRUE;
}

static BOOL FunfestMissionGimmick_IsGridPlaceBlocked(FunfestGimmick *gimmick, FunfestMissionWork *work, int index,
                                                     const VecFx32 *position) {
    BOOL result;

    if (FindActorByGPosition_(gimmick->actors, (position->x >> 4) / FX32_ONE, (position->z >> 4) / FX32_ONE,
                              position->y, FX32_CONST(20), FALSE, work->actors[index]) != NULL) {
        return TRUE;
    }
    result = FALSE;
    if (GetTriggerSCRIDAtPositionGrid(gimmick->eventData, gimmick->eventWork, position, 8) != SCRIPT_ID_NONE) {
        result = TRUE;
    }
    return result;
}

static BOOL FunfestMissionGimmick_IsRailPlaceBlocked(FunfestGimmick *gimmick, FunfestMissionWork *work, int index,
                                                     const RailPosition *position) {
    BOOL result = FALSE;

    if (FindActorByRailPositionExcluding(gimmick->actors, position, FALSE, work->actors[index]) != NULL) {
        return TRUE;
    }
    if (GetTriggerSCRIDAtPositionRail(gimmick->eventData, gimmick->eventWork, position) != SCRIPT_ID_NONE) {
        result = TRUE;
    }
    return result;
}

static void FunfestMissionGimmick_DeletePersonActor(FunfestMissionWork *work, int index) {
    if (work->actors[index] != NULL) {
        DeleteActor(work->actors[index]);
        work->actors[index] = NULL;
    }
}
