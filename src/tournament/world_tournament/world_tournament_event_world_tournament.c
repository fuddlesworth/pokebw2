// The Pokémon World Tournament's events, which the script plugins of its entrance (overlay 56) and stadium (overlay 57)
// and overlay 55's commands start: picking the Pokémon to enter, the list of Trainers, a round's battle, and the
// records and downloaded tournaments. The name is descriptive
#include "tournament/world_tournament/world_tournament_event_world_tournament.h"
#include "app/party_list/party_list.h"
#include "app/pokemon_status/pokemon_status.h"
#include "field/event/event_battle.h"
#include "gfl/gfl_gf_standard.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/sound/sound_system.h"
#include "tournament/world_tournament/world_tournament.h"
#include "tournament/world_tournament/world_tournament_battle.h"
#include "tournament/world_tournament/world_tournament_download.h"
#include "tournament/world_tournament/world_tournament_list.h"
#include "tournament/world_tournament/world_tournament_make_match.h"
#include "tournament/world_tournament/world_tournament_win_record.h"

// The steps of picking the Pokémon to enter
enum {
    POKEMON_SELECT_FADE_OUT,
    POKEMON_SELECT_CLOSE_FIELD,
    POKEMON_SELECT_START_LIST,
    POKEMON_SELECT_OPEN_FIELD,
    POKEMON_SELECT_FADE_IN,
    POKEMON_SELECT_END,
};

// The steps of the events that run one thing: start it, then clean up after it
enum {
    RUN_START,
    RUN_END,
};

typedef struct {
    GameSystem *gsys;
    Field *field;
    WorldTournamentSystem *sys;
    PokemonStatusParam summaryParam;
    PokemonListParam partyParam;
} WorldTournamentPokemonSelectWork;

typedef struct {
    GameSystem *gsys;
    Field *field;
    WorldTournamentSetup *setup;
    // Whether the list runs through EventFieldSubprocessTransition_Create
    u32 useTransition;
} WorldTournamentListWork;

typedef struct {
    GameSystem *gsys;
    WorldTournamentSystem *sys;
    BattleSetup *setup;
} WorldTournamentBattleWork;

typedef struct {
    GameSystem *gsys;
    Field *field;
    void *param;
} WorldTournamentProcWork;

static GameEventReturnCode EventWorldTournamentPokemonSelect_Callback(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventWorldTournamentList_Callback(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventWorldTournamentBattle_Callback(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventWorldTournamentWinRecord_Callback(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventWorldTournamentDownloadNet_Callback(GameEvent *event, u32 *state, void *data);

static GameEventReturnCode EventWorldTournamentPokemonSelect_Callback(GameEvent *event, u32 *state, void *data) {
    WorldTournamentPokemonSelectWork *work = data;
    GameSystem *gsys = work->gsys;

    switch (*state) {
    case POKEMON_SELECT_FADE_OUT:
        GameEvent_ChainNext(
            event, CallFieldMapEntranceOutTransitionDefault(gsys, work->field, FIELD_TRANSITION_FADE_BLACK, 0));
        (*state)++;
        break;
    case POKEMON_SELECT_CLOSE_FIELD:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(gsys, work->field));
        (*state)++;
        break;
    case POKEMON_SELECT_START_LIST:
        GameEvent_ChainNext(event, EventPokemonList_Create(gsys, work->field, &work->partyParam, &work->summaryParam));
        (*state)++;
        break;
    case POKEMON_SELECT_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(gsys));
        (*state)++;
        break;
    case POKEMON_SELECT_FADE_IN:
        GameEvent_ChainNext(
            event, CallFieldMapEntranceInTransition(gsys, work->field, FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
        (*state)++;
        break;
    case POKEMON_SELECT_END:
        WorldTournamentMakeMatch_ReadPick(work->sys, &work->partyParam);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventWorldTournamentPokemonSelect_Create(GameSystem *gsys, void *args) {
    WorldTournamentSystem *sys = args;
    GameData *gameData = GSYS_GetGameData(gsys);
    Field *field = GSYS_GetField(gsys);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventWorldTournamentPokemonSelect_Callback,
                                        sizeof(WorldTournamentPokemonSelectWork));
    WorldTournamentPokemonSelectWork *work = GameEvent_GetData(event);

    work->gsys = gsys;
    work->field = field;
    work->sys = sys;
    WorldTournamentMakeMatch_SetupPokemonList(sys, gameData, &work->partyParam);
    WorldTournamentMakeMatch_SetupPokemonStatus(sys, gameData, &work->summaryParam);
    return event;
}

GameEvent *EventWorldTournamentList_Create(GameSystem *gsys, void *args) {
    WorldTournamentSetup *setup = args;
    Field *field = GSYS_GetField(gsys);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventWorldTournamentList_Callback, sizeof(WorldTournamentListWork));
    WorldTournamentListWork *work = GameEvent_GetData(event);

    MI_CpuFill8(work, 0, sizeof(WorldTournamentListWork));
    work->gsys = gsys;
    work->field = field;
    work->setup = setup;
    work->useTransition = setup->useTransition;
    return event;
}

static GameEventReturnCode EventWorldTournamentList_Callback(GameEvent *event, u32 *state, void *data) {
    WorldTournamentListWork *work = data;
    GameEvent *next;

    switch (*state) {
    case RUN_START:
        GFL_SoundPlayerSetVolume(2, 63);
        if (work->useTransition) {
            next = EventFieldSubprocessTransition_Create(work->gsys, work->field, OVERLAY_WORLD_TOURNAMENT_LIST,
                                                         &WORLD_TOURNAMENT_LIST_PROC_FUNCTIONS, work->setup);
        } else {
            next = EventFieldSubprocessCall_Create(work->gsys, work->field, OVERLAY_WORLD_TOURNAMENT_LIST,
                                                   &WORLD_TOURNAMENT_LIST_PROC_FUNCTIONS, work->setup);
        }
        GameEvent_ChainNext(event, next);
        *state = RUN_END;
        break;
    case RUN_END:
        WorldTournamentSetup_Free(work->setup);
        GFL_SoundPlayerSetVolume(2, 127);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static GameEventReturnCode EventWorldTournamentBattle_Callback(GameEvent *event, u32 *state, void *data) {
    WorldTournamentBattleWork *work = data;
    GameSystem *gsys = work->gsys;
    WorldTournamentSystem *sys = work->sys;
    Field *field;

    switch (*state) {
    case RUN_START:
        field = GSYS_GetField(gsys);
        work->setup = WorldTournamentBattle_SetupBattle(sys, gsys);
        GameEvent_ChainNext(event, EventWorldTournamentBattleCall_Create(gsys, field, work->setup));
        *state = RUN_END;
        break;
    case RUN_END:
        WorldTournamentBattle_EndBattle(sys, GSYS_GetGameData(gsys), work->setup);
        WorldTournamentBattle_FreeBattle(sys, work->setup);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventWorldTournamentBattle_Create(GameSystem *gsys, void *args) {
    GameEvent *event =
        GameEvent_Create(gsys, NULL, EventWorldTournamentBattle_Callback, sizeof(WorldTournamentBattleWork));
    WorldTournamentBattleWork *work = GameEvent_GetData(event);

    work->gsys = gsys;
    work->sys = args;
    return event;
}

GameEvent *EventWorldTournamentWinRecord_Create(GameSystem *gsys, void *args) {
    Field *field = GSYS_GetField(gsys);
    GameEvent *event =
        GameEvent_Create(gsys, NULL, EventWorldTournamentWinRecord_Callback, sizeof(WorldTournamentProcWork));
    WorldTournamentProcWork *work = GameEvent_GetData(event);

    MI_CpuFill8(work, 0, sizeof(WorldTournamentProcWork));
    work->gsys = gsys;
    work->field = field;
    work->param = args;
    return event;
}

static GameEventReturnCode EventWorldTournamentWinRecord_Callback(GameEvent *event, u32 *state, void *data) {
    WorldTournamentProcWork *work = data;

    switch (*state) {
    case RUN_START:
        GameEvent_ChainNext(event, EventFieldSubprocessTransition_Create(work->gsys, work->field, OVERLAY_WIN_RECORD,
                                                                         &WIN_RECORD_PROC_FUNCTIONS, work->param));
        *state = RUN_END;
        break;
    case RUN_END:
        WorldTournamentSetup_FreeWinRecordParam(work->param);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventWorldTournamentDownloadNet_Create(GameSystem *gsys, void *args) {
    Field *field = GSYS_GetField(gsys);
    GameEvent *event =
        GameEvent_Create(gsys, NULL, EventWorldTournamentDownloadNet_Callback, sizeof(WorldTournamentProcWork));
    WorldTournamentProcWork *work = GameEvent_GetData(event);

    MI_CpuFill8(work, 0, sizeof(WorldTournamentProcWork));
    work->gsys = gsys;
    work->field = field;
    work->param = args;
    return event;
}

static GameEventReturnCode EventWorldTournamentDownloadNet_Callback(GameEvent *event, u32 *state, void *data) {
    WorldTournamentProcWork *work = data;

    switch (*state) {
    case RUN_START:
        GameEvent_ChainNext(
            event, EventFieldSubprocessTransition_Create(work->gsys, work->field, OVERLAY_WORLD_TOURNAMENT_DOWNLOAD,
                                                         &WORLD_TOURNAMENT_DOWNLOAD_PROC_FUNCTIONS, work->param));
        *state = RUN_END;
        break;
    case RUN_END:
        WorldTournamentSetup_FreeDownloadParam(work->param);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}
