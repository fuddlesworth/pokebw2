// The Trial House's events: picking the Pokémon to enter, the battle, its statistics and the results screen. Function
// names from swan; the file's name is descriptive
#include "types.h"
#include "app/party_list/party_list.h"
#include "app/trial_house/trial_house_award.h"
#include "battle/facility/facility_event.h"
#include "battle/facility/facility_tool.h"
#include "constants/pokemon.h"
#include "constants/regulations.h"
#include "field/event/event_battle.h"
#include "field/event/event_trial_house_work.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "pml/pml_pokemon_party.h"
#include "system/battle/battle_examination.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_box.h"

typedef struct {
    GameSystem *gsys;
    Field *field;
    u32 unk08;
    // Set to whether Pokémon were picked
    u16 *result;
    // The Battle Test's type, TRIAL_HOUSE_BATTLE_*
    u32 battleType;
    u32 regulationId;
    PokemonParty *party;
    // The Battle Box's party, made for the screen
    PokemonParty *battleBoxParty;
    u32 choice;
    u32 screenResult;
    u8 picked[6];
    TrialHouseWork *work;
} TrialHousePokemonSelectData;

typedef struct {
    GameSystem *gsys;
    Field *field;
    TrialHouseAwardParam param;
} TrialHouseResultsData;

static GameEventReturnCode EventTrialHouseTeamSelect_Callback(GameEvent *event, u32 *state, void *work);
static GameEventReturnCode EventTrialHouseResults_Callback(GameEvent *event, u32 *state, void *work);

// The battle type of the work, which MWCC loads before the other arguments only when it goes through a variable of an
// enum type
typedef enum {
    TRIAL_HOUSE_BATTLE_SINGLE,
    TRIAL_HOUSE_BATTLE_DOUBLE,
} TrialHouseBattleType;

// The regulations a Battle Test asks for, the single and the double: the Battle Subway's
// (REGULATION_BATTLE_SUBWAY_*), which the scripts pass and CheckPartyRegulation checks
enum {
    TRIAL_HOUSE_REGULATION_SINGLE = REGULATION_BATTLE_SUBWAY_SINGLE,
    TRIAL_HOUSE_REGULATION_DOUBLE = REGULATION_BATTLE_SUBWAY_DOUBLE,
};

GameEvent *CallTrialHouseTeamSelect(GameSystem *gsys, TrialHouseWork *work, u32 mode, BOOL battleBox, u16 *result) {
    GameEvent *event;
    GameData *gameData = GSYS_GetGameData(gsys);
    TrialHousePokemonSelectData *data;

    event = GameEvent_Create(gsys, NULL, EventTrialHouseTeamSelect_Callback, sizeof(TrialHousePokemonSelectData));
    data = GameEvent_GetData(event);

    data->gsys = gsys;
    data->field = GSYS_GetField(gsys);
    data->result = result;
    data->work = work;
    if (mode == TRIAL_HOUSE_REGULATION_SINGLE || mode == TRIAL_HOUSE_REGULATION_DOUBLE) {
        if (mode == TRIAL_HOUSE_REGULATION_SINGLE) {
            data->battleType = TRIAL_HOUSE_BATTLE_SINGLE;
            data->regulationId = TRIAL_HOUSE_REGULATION_SINGLE;
        } else {
            data->battleType = TRIAL_HOUSE_BATTLE_DOUBLE;
            data->regulationId = TRIAL_HOUSE_REGULATION_DOUBLE;
        }
    } else {
        data->battleType = TRIAL_HOUSE_BATTLE_SINGLE;
        data->regulationId = TRIAL_HOUSE_REGULATION_SINGLE;
    }
    if (battleBox == FALSE) {
        data->battleBoxParty = NULL;
        data->party = GameData_GetParty(gameData);
    } else {
        data->party = data->battleBoxParty =
            convertBoxedPokemonSetToParty(getBattleBox(GameData_GetSaveControl(gameData)), HEAPID_GAME_SYSTEM_SMALL);
    }
    return event;
}

// EventTrialHouseTeamSelect_Callback's steps: the party screen, and its result
enum {
    TRIAL_HOUSE_TEAM_SELECT_STEP_PARTY_SCREEN,
    TRIAL_HOUSE_TEAM_SELECT_STEP_RESULT,
};

static GameEventReturnCode EventTrialHouseTeamSelect_Callback(GameEvent *event, u32 *state, void *work) {
    TrialHousePokemonSelectData *data = work;
    GameSystem *gsys = data->gsys;

    switch (*state) {
    case TRIAL_HOUSE_TEAM_SELECT_STEP_PARTY_SCREEN:
        GameEvent_ChainNext(
            event, EventBattleInstPokemonSelect_Create(gsys, data->battleType, PARTY_LIST_MODE_BATTLE_INSTITUTE,
                                                       data->regulationId, data->party, data->picked, &data->choice,
                                                       &data->screenResult, data->work->party));
        *state = 1;
        break;
    case TRIAL_HOUSE_TEAM_SELECT_STEP_RESULT:
        if (data->battleBoxParty != NULL) {
            GFL_HeapFree(data->battleBoxParty);
        }
        if (data->screenResult != 0 || data->choice == PARTY_LIST_CURSOR_CANCEL ||
            data->choice == PARTY_LIST_CURSOR_CLOSE) {
            *data->result = FALSE;
        } else {
            *data->result = TRUE;
        }
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *CallTrialHouseBattle(GameSystem *gsys, TrialHouseWork *work) {
    Field *field = GSYS_GetField(gsys);
    TrialHouseBattleType type = work->battleType;
    BattleSetup *setup = SetupTrialHouseBattle(gsys, work->party, type, &work->trainer, NULL, work->capacity);

    return CreateTrialHouseBattleEvent(gsys, field, setup);
}

void SyncTrialHouseWorkStatsFromBattle(TrialHouseWork *work, BattleSetup *setup) {
    PokemonParty *party;
    int count;
    int totalHp;
    int i;

    work->stats[0] += (u16)(setup->turnCount + 1);
    work->stats[1] += setup->switchCount;
    work->stats[2] += setup->playerImmuneHitCount;
    work->stats[3] += setup->playerSuperEffectiveHitCount;
    work->stats[4] += setup->playerNotVeryEffectiveHitCount;
    work->stats[5] += setup->foeImmuneHitCount;
    work->stats[6] += setup->foeNotVeryEffectiveHitCount;
    work->stats[7] += setup->won;
    work->stats[8] += setup->foeFaintedCount;
    work->stats[9] += setup->playerFaintedCount;
    work->stats[11] += setup->usedMoveKindCount;
    party = setup->party[0];
    count = PokemonParty_GetPkmCount(party);
    totalHp = 0;
    for (i = 0; i < count; i++) {
        totalHp += PokemonParty_GetParam(PokemonParty_GetPkm(party, i), PKM_PARAM_MAX_HP, NULL);
    }
    work->stats[10] += (u16)(setup->playerHp * 100 / totalHp);
}

GameEvent *CallTrialHouseResults(GameSystem *gsys, u32 downloaded, u32 playJingle) {
    GameData *gameData = GSYS_GetGameData(gsys);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventTrialHouseResults_Callback, sizeof(TrialHouseResultsData));
    TrialHouseResultsData *data = GameEvent_GetData(event);

    data->gsys = gsys;
    data->field = GSYS_GetField(gsys);
    data->param.gender = getTrainerGender(GetGameDataPlayerInfo(gameData));
    data->param.save = TrialHouseSave_Get(GameData_GetSaveControl(gameData));
    data->param.downloaded = downloaded;
    data->param.playJingle = playJingle;
    return event;
}

// EventTrialHouseResults_Callback's steps: the results screen, and its end
enum {
    TRIAL_HOUSE_RESULTS_STEP_SCREEN,
    TRIAL_HOUSE_RESULTS_STEP_END,
};

static GameEventReturnCode EventTrialHouseResults_Callback(GameEvent *event, u32 *state, void *work) {
    TrialHouseResultsData *data = GameEvent_GetData(event);

    switch (*state) {
    case TRIAL_HOUSE_RESULTS_STEP_SCREEN:
        GSYS_QueueProcAsEvent(event, OVERLAY_TRIAL_HOUSE_AWARD, &TRIAL_HOUSE_AWARD_PROC_FUNCTIONS, &data->param);
        (*state)++;
        break;
    case TRIAL_HOUSE_RESULTS_STEP_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}
