// The events that run battles from the field: wild, trainer, Trial House and capture demonstration battles, and what
// the game records after them. The name is the ROM's own, from GFL_HeapAllocate's file argument.
// Function and data names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "battle/battle_event_battle_return.h"
#include "battle/battle_proc.h"
#include "battle/battle_result.h"
#include "constants/battle.h"
#include "constants/battle_bgs.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "constants/trainer_classes.h"
#include "constants/version.h"
#include "dsprot/dsprot.h"
#include "field/actor/actor.h"
#include "field/beacon/beacon_game_beacon_set.h"
#include "field/encounter/encounter.h"
#include "field/encounter/encounter_event_wild_battle.h"
#include "field/encounter/encounter_pokemon_set.h"
#include "field/event/event_battle.h"
#include "field/event/event_battle_lose.h"
#include "field/event/event_trial_house_work.h"
#include "field/gimmick/gimmick_badge_gate.h"
#include "field/gimmick/gimmick_infinity_dungeon.h"
#include "field/gimmick/gimmick_infinity_dungeon_gimmick.h"
#include "field/gimmick/gimmick_infinity_dungeon_rooms.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/player/player_state.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/os.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_trainer_tool.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/net/net_comm_player_support.h"
#include "system/save_data/save_data_encounter.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_traded_pokemon.h"
#include "system/sound/sound_event_sound.h"
#include "system/system_aeabi.h"
#include "system/system_link_festival.h"
#include "system/zone/zone_area_data.h"
#include "system/zone/zone_data.h"
#include "system/zone/zone_field_status.h"
#include "system/zone/zone_weather.h"

// EventBattleCall_Callback's steps
enum {
    BATTLE_CALL_STEP_PLAY_BGM,
    BATTLE_CALL_STEP_ENCOUNTER_EFFECT,
    BATTLE_CALL_STEP_CLOSE_FIELD,
    BATTLE_CALL_STEP_BATTLE,
    BATTLE_CALL_STEP_BATTLE_RETURN,
    BATTLE_CALL_STEP_END_BATTLE,
    BATTLE_CALL_STEP_SYNC_GAME_DATA,
    BATTLE_CALL_STEP_FADE_BGM,
    BATTLE_CALL_STEP_OPEN_FIELD,
    BATTLE_CALL_STEP_WAIT_BGM,
    BATTLE_CALL_STEP_FADE_IN,
    BATTLE_CALL_STEP_END,
};

// The kinds of trainer, by the beacons their battles send (TRAINER_BATTLE_BEACONS)
enum {
    TRAINER_BEACON_KIND_TRAINER,
    TRAINER_BEACON_KIND_LEADER,
    TRAINER_BEACON_KIND_SPECIAL,
};

// The beacon a battle sends: at its start, on a win, when the player flees, and when the foe flees (none)
enum {
    BATTLE_BEACON_START,
    BATTLE_BEACON_WIN,
    BATTLE_BEACON_ESCAPE,
    BATTLE_BEACON_FOE_FLED,
};

// The work of EventBattleCall_Callback, the battle itself
typedef struct {
    GameSystem *gsys;
    GameData *gameData;
    BattleSetup *setup;
    EventBattleReturnParam battleReturnParam;
    // Whether the caller returns to the field itself
    u32 callerReturns;
    // Whether losing doesn't black the player out
    u32 noBlackout;
    // Whether it is the Trial House's
    u32 isTrialHouse;
    // Whether the caller frees the setup
    u32 callerFreesSetup;
    u32 encounterEffect;
    u32 flags;
} EventBattleCallWork;

// The work of EventWildBattleCall_Callback
typedef struct {
    GameSystem *gsys;
    BattleSetup *setup;
    // Whether the caller returns to the field itself, and handles a loss
    u8 callerReturns;
    u8 specialIndex;
    // Whether the battle started on a fishing cast, whose start hid the player's reflection
    u8 wasFishing;
    // An ENCOUNT_MODE_*
    u32 encounterMode;
} EventWildBattleCallWork;

static GameEventReturnCode EventBattleCall_Callback(GameEvent *event, u32 *state, void *work);
static void EventBattleCall_BroadcastTrainerBattle(u16 trainerId, u32 kind);
static void EventBattleCall_BroadcastWildBattle(BattleSetup *setup, u32 kind);
static void EventBattleCall_BroadcastBattleResult(EventBattleCallWork *work);
static void EventBattleCall_RecordEnemyFled(EventBattleCallWork *work);
static BOOL EventBattleCall_IsResultDefeat(EventBattleCallWork *work);
static void EventBattleCall_SyncGameDataOnReturn(EventBattleCallWork *work, GameData *gameData);
static void EventBattleCall_Setup(EventBattleCallWork *work, GameSystem *gsys, BattleSetup *setup);
static void EventBattleCall_ReleaseBattleSetup(EventBattleCallWork *work);
static void *EventBattleCall_DSProtTamper1(void *seed, void *work);
static void *EventBattleCall_DSProtNop1(void *seed, void *work);
static void *EventBattleCall_DSProtTamper3(void *seed, void *work);
static void *EventBattleCall_DSProtNop3(void *seed, void *work);

// The result of a wild battle for each battle result, as the scripts get it; 0xff for a battle result with no wild
// result, which answers as any other end
#define WILD_BATTLE_RESULT_NONE 0xff
static const u8 WILD_BATTLE_RESULT[7] = { WILD_BATTLE_RESULT_NONE, 2, WILD_BATTLE_RESULT_NONE, 1, 1, 0, 0 };

// The beacons a trainer battle sends, for its kind of trainer and whether it starts or ends
static void (*const TRAINER_BATTLE_BEACONS[3][2])(u16 trainerId) = {
    { GameBeacon_BroadcastTrainerBattleStart, GameBeacon_BroadcastTrainerBattleWin },
    { GameBeacon_BroadcastLeaderBattleStart, GameBeacon_BroadcastLeaderBattleWin },
    { GameBeacon_BroadcastSpecialTrainerBattleStart, GameBeacon_BroadcastSpecialTrainerBattleWin },
};

// Whether each battle result is not a defeat, for each battle type
// clang-format off
static const u8 BATTLE_RESULT_LUT[7][5] = {
    {0, 0, 0, 0, 0},
    {1, 1, 1, 1, 0},
    {0, 0, 0, 0, 0},
    {1, 2, 2, 0, 0},
    {1, 2, 1, 1, 0},
    {1, 2, 2, 2, 0},
    {0, 0, 0, 0, 0},
};

// clang-format on

// The trainer classes that send the third kind of beacon
static u16 sSpecialBeaconTrainerClasses[7] = {
    TRAINER_CLASS_SUBWAY_BOSS_INGO,   TRAINER_CLASS_NO_DATA_M_156,      TRAINER_CLASS_TEAM_PLASMA_SHADOW,
    TRAINER_CLASS_PKMN_TRAINER_ROOD,  TRAINER_CLASS_PKMN_TRAINER_CHILI, TRAINER_CLASS_PKMN_TRAINER_CRESS,
    TRAINER_CLASS_PKMN_TRAINER_CILAN,
};

// EventWildBattleCall_Callback's steps: the battle, its result and the return to the field, a frame with nothing to
// do, and the end
enum {
    WILD_BATTLE_CALL_STEP_BATTLE,
    WILD_BATTLE_CALL_STEP_RESULT,
    WILD_BATTLE_CALL_STEP_IDLE,
    WILD_BATTLE_CALL_STEP_END,
};

static GameEventReturnCode EventWildBattleCall_Callback(GameEvent *event, u32 *state, void *data) {
    EventWildBattleCallWork *work = data;
    GameSystem *gsys = work->gsys;
    GameData *gameData = GSYS_GetGameData(gsys);

    switch (*state) {
    case WILD_BATTLE_CALL_STEP_BATTLE: {
        GameEvent *battle = GameEvent_Create(gsys, NULL, EventBattleCall_Callback, sizeof(EventBattleCallWork));
        EventBattleCallWork *battleWork = GameEvent_GetData(battle);
        PartyPkm *pkm;
        u32 species, form;
        Field *field;

        EventBattleCall_Setup(battleWork, gsys, work->setup);
        battleWork->callerReturns = TRUE;
        pkm = PokemonParty_GetPkm(BattleSetup_GetParty(work->setup, 1), 0);
        species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
        form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
        field = GSYS_GetField(gsys);
        EventBattleCall_DecideEnvWild(species, form, work->encounterMode, work->setup->battleStyle == BTL_STYLE_DOUBLE,
                                      field, &battleWork->encounterEffect, &battleWork->setup->fieldSituation.bgm);
        GameEvent_ChainNext(event, battle);
        (*state)++;
        break;
    }
    case WILD_BATTLE_CALL_STEP_RESULT: {
        u32 result = GameData_GetLastBattleResult(gameData);
        BOOL defeat = IsBattleResultDefeat(result, 0);

        if (result == BATTLE_RESULT_CAPTURE && work->specialIndex != N_POKEMON_NONE) {
            EncounterSave *save = SaveControl_GetEncounterSave(GameData_GetSaveControl(gameData));

            SetNPokemonCaught(save, work->specialIndex);
        }
        if (work->wasFishing) {
            FieldActor *player = FindPlayerFieldActor(GameData_GetMMSystem(gameData));

            if (IsActorReflectionHidden(player)) {
                SetActorReflectionHidden(player, 0);
            }
        }
        if (!defeat && GameData_CheckPairFlag(gameData)) {
            PokemonParty_RecoverAll(GameData_GetParty(gameData));
        }
        if (work->callerReturns == 1) {
            CommPlayerSupport_Init(GameData_GetCommPlayerSupport(gameData));
            return GAMEEVENT_DONE;
        }
        if (defeat) {
            CommPlayerSupport_Init(GameData_GetCommPlayerSupport(gameData));
            GameEvent_Replace(event, EventBattleLose_Create(gsys));
        } else {
            GameEvent_ChainNext(event, CallFieldMapEntranceInTransition(gsys, GSYS_GetField(gsys),
                                                                        FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
        }
        (*state)++;
        break;
    }
    case WILD_BATTLE_CALL_STEP_IDLE:
        (*state)++;
        break;
    case WILD_BATTLE_CALL_STEP_END:
        CommPlayerSupport_Init(GameData_GetCommPlayerSupport(gameData));
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventWildBattleCall_CreateCore(GameSystem *gsys, Field *field, BattleSetup *setup, u8 callerReturns,
                                          u32 encounterMode, u8 specialIndex) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventWildBattleCall_Callback, sizeof(EventWildBattleCallWork));
    EventWildBattleCallWork *data = GameEvent_GetData(event);

    data->gsys = gsys;
    data->setup = setup;
    data->callerReturns = callerReturns;
    data->encounterMode = encounterMode;
    data->specialIndex = specialIndex;
    data->wasFishing = BattleSetup_CheckFlag(setup, BATTLE_SETUP_FLAG_FISHING);
    if (encounterMode == ENCOUNTER_MODE_EFFECT) {
        BattleSetup_SetFlag(setup, BATTLE_SETUP_FLAG_EFFECT_ENCOUNTER);
    }
    EventBattleCall_BroadcastWildBattle(setup, BATTLE_BEACON_START);
    RecordAddOne(GameData_GetRecords(GSYS_GetGameData(gsys)), 5);
    EffectEncounter_ConsumeSpot(Field_GetEncounterSystem(field));
    return event;
}

GameEvent *EventWildBattleCall_Create(GameSystem *gsys, Field *field, BattleSetup *setup, u8 callerReturns,
                                      u32 encounterMode) {
    return EventWildBattleCall_CreateCore(gsys, field, setup, callerReturns, encounterMode, N_POKEMON_NONE);
}

GameEvent *EventTrainerBattleCall_Create(GameSystem *gsys, Field *field, u32 style, u32 partnerId, u32 trainerId,
                                         u32 trainerId2, u32 flags) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventBattleCall_Callback, sizeof(EventBattleCallWork));
    EventBattleCallWork *data = GameEvent_GetData(event);
    EncounterSystem *encounterSystem;
    GameData *gameData;
    GameRecords *records;
    BattleSetup *setup;

    data->flags = flags;
    encounterSystem = Field_GetEncounterSystem(field);
    gameData = GSYS_GetGameData(gsys);
    records = GameData_GetRecords(gameData);
    setup = BattleSetup_Create(4);
    BattleSetup_SetTrainerLocal(encounterSystem, setup, style, partnerId, trainerId, trainerId2, 4);
    adjustPkmLvForChallengeKeys(setup, gameData, Field_GetPlayerStateZoneID(field));
    EventBattleCall_BroadcastTrainerBattle(trainerId, BATTLE_BEACON_START);
    RecordAddOne(records, 6);
    RecordAddOne(records, 0x56);
    EventBattleCall_Setup(data, gsys, setup);
    data->callerReturns = TRUE;
    if (flags & 1) {
        BattleSetup_SetFlag(setup, BATTLE_SETUP_FLAG_NO_BLACKOUT);
        data->noBlackout = TRUE;
    }
    if (flags & 4) {
        PokemonParty *party = BattleSetup_GetParty(setup, 1);

        FunfestGimmick_BoostPartyLevels(Field_GetFunfestGimmick(field), party);
    }
    if (flags & 2) {
        if (AreaData_IsInfinityDungeon(ZoneData_GetAreaID(Field_GetPlayerStateZoneID(field)))) {
            u8 level = KeyDataSave_GetArea(getKeyDataBlkAddress(GameData_GetSaveControl(GSYS_GetGameData(gsys))));

            setup->fieldSituation.env.terrain =
                InfinityDungeon_GetVersion(InfinityDungeonGimmick_GetDungeon(field)) == VERSION_BLACK2 ? 0x12 : 0x13;
            setup->fieldSituation.env.bgType = level;
            setup->bagDisabled = TRUE;
            setup->noPokedexRegistration = TRUE;
        }
    }
    EventBattleCall_DecideEnvTrainer(trainerId, field, &data->encounterEffect, &data->setup->fieldSituation.bgm);
    EffectEncounter_ConsumeSpot(Field_GetEncounterSystem(field));
    return event;
}

GameEvent *EventBSubwayBattleCall_Create(GameSystem *gsys, Field *field, BattleSetup *setup) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventBattleCall_Callback, sizeof(EventBattleCallWork));
    EventBattleCallWork *data = GameEvent_GetData(event);

    EventBattleCall_Setup(data, gsys, setup);
    data->callerReturns = FALSE;
    data->noBlackout = TRUE;
    data->callerFreesSetup = TRUE;
    data->encounterEffect = 9;
    EffectEncounter_ConsumeSpot(Field_GetEncounterSystem(field));
    return event;
}

GameEvent *CreateTrialHouseBattleEvent(GameSystem *gsys, Field *field, BattleSetup *setup) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventBattleCall_Callback, sizeof(EventBattleCallWork));
    EventBattleCallWork *data = GameEvent_GetData(event);

    EventBattleCall_Setup(data, gsys, setup);
    data->callerReturns = FALSE;
    data->isTrialHouse = TRUE;
    data->noBlackout = TRUE;
    data->encounterEffect = 9;
    data->setup->fieldSituation.bgm = SEQ_BGM_VS_SUBWAY_TRAINER;
    EffectEncounter_ConsumeSpot(Field_GetEncounterSystem(field));
    return event;
}

GameEvent *EventInfinityDungeonBattleCall_Create(GameSystem *gsys, Field *field, BattleSetup *setup) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventBattleCall_Callback, sizeof(EventBattleCallWork));
    EventBattleCallWork *data;

    setup->bagDisabled = TRUE;
    setup->noPokedexRegistration = TRUE;
    data = GameEvent_GetData(event);
    EventBattleCall_Setup(data, gsys, setup);
    data->callerReturns = TRUE;
    data->noBlackout = FALSE;
    data->callerFreesSetup = FALSE;
    data->encounterEffect = 9;
    data->setup->fieldSituation.bgm = SEQ_BGM_VS_TRAINER;
    data->setup->fieldSituation.windowBgm = SEQ_BGM_WIN2;
    EffectEncounter_ConsumeSpot(Field_GetEncounterSystem(field));
    return event;
}

GameEvent *EventWorldTournamentBattleCall_Create(GameSystem *gsys, Field *field, BattleSetup *setup) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventBattleCall_Callback, sizeof(EventBattleCallWork));
    EventBattleCallWork *data = GameEvent_GetData(event);

    EventBattleCall_Setup(data, gsys, setup);
    data->callerReturns = TRUE;
    data->noBlackout = TRUE;
    data->callerFreesSetup = TRUE;
    data->encounterEffect = 0x1c;
    EffectEncounter_ConsumeSpot(Field_GetEncounterSystem(field));
    return event;
}

GameEvent *EventCaptureDemo_Create(GameSystem *gsys, Field *field, HeapID heapId) {
    HeapID tempHeapId = HEAPID_TAIL(heapId);
    GameData *gameData = GSYS_GetGameData(gsys);
    BattleSetup *setup = BattleSetup_Create(heapId);
    PokemonParty *party = PokemonParty_Create(tempHeapId);
    PokemonParty *enemyParty = PokemonParty_Create(tempHeapId);
    PartyPkm *pkm = GFL_HeapAllocate(tempHeapId, PokemonParty_GetPkmRawSize(), TRUE, "event_battle.c", 673);
    BattleFieldStatus status;
    GameEvent *event;
    EventBattleCallWork *data;

    PokemonParty_CreateTempPkm(pkm, SPECIES_LILLIPUP, 5, 0);
    PokemonParty_SetMove(pkm, MOVE_TACKLE, 0);
    PokemonParty_SetMove(pkm, MOVE_LEER, 1);
    PokemonParty_SetMove(pkm, MOVE_ODOR_SLEUTH, 2);
    PokemonParty_SetMove(pkm, 0, 3);
    PokemonParty_AddPkm(party, pkm);
    PokemonParty_CreateTempPkm(pkm, SPECIES_PURRLOIN, 2, 0);
    PokemonParty_SetMove(pkm, MOVE_SCRATCH, 0);
    PokemonParty_SetMove(pkm, MOVE_GROWL, 1);
    PokemonParty_SetMove(pkm, 0, 2);
    PokemonParty_SetMove(pkm, 0, 3);
    PokemonParty_AddPkm(enemyParty, pkm);
    SaveBattleFieldStatus(&status, gameData, field);
    status.terrain = 5;
    status.bgId = BATTLE_BG_GRASS_SEASONAL;
    BattleSetup_SetCaptureDemo(setup, gameData, party, enemyParty, &status, heapId);
    GFL_HeapFree(pkm);
    GFL_HeapFree(enemyParty);
    GFL_HeapFree(party);
    event = GameEvent_Create(gsys, NULL, EventBattleCall_Callback, sizeof(EventBattleCallWork));
    data = GameEvent_GetData(event);
    EventBattleCall_Setup(data, gsys, setup);
    data->callerReturns = TRUE;
    EventBattleCall_DecideEnvWild(SPECIES_PURRLOIN, 0, 5, FALSE, field, &data->encounterEffect,
                                  &data->setup->fieldSituation.bgm);
    data->encounterEffect = 0;
    return event;
}

GameEvent *LoadTradedPokemonBattleStats(GameSystem *gsys, Field *field, u32 style, u32 partnerId, u32 trainerId,
                                        u32 trainerId2, u32 flags, u32 index) {
    TradedPokemonSave *block = GetTradedPokemonBlock(GSYS_GetGameData(gsys));
    GameEvent *event = EventTrainerBattleCall_Create(gsys, field, style, partnerId, trainerId, trainerId2, flags);

    if (TradedPokemonSave_IsTraded(block, index)) {
        EventBattleCallWork *data = GameEvent_GetData(event);
        PartyPkm *pkm = PokemonParty_GetPkm(data->setup->party[1], 0);
        u32 species = TradedPokemonSave_GetSpecies(block, index, GAME_VERSION);
        u8 level = TradedPokemonSave_GetBattleLevel(block, index);
        u32 id = TradedPokemonSave_GetId(block, index);

        PokemonParty_CreatePkm(pkm, species, level, id, PKM_IVS_RANDOM, TradedPokemonSave_GetPersonality(block, index));
        if (TradedPokemonSave_HasAbility(block, index)) {
            PokemonParty_SetParam(pkm, 0x71, TRUE);
            PokemonParty_SetParam(pkm, PKM_PARAM_ABILITY, TradedPokemonSave_GetAbility(block, index));
        }
        PokemonParty_SetParam(pkm, PKM_PARAM_NICKNAME_RAW, (u32)TradedPokemonSave_GetNickname(block, index));
        setChangedPkmSpecies(pkm, (u16)species);
        PokemonParty_SetDefaultMoves(pkm);
    }
    return event;
}

static GameEventReturnCode EventBattleCall_Callback(GameEvent *event, u32 *state, void *data) {
    EventBattleCallWork *work = data;
    GameSystem *gsys = work->gsys;
    GameData *gameData = work->gameData;
    Field *field = GSYS_GetField(gsys);
    u32 seed = 0x13a1ab5;

    switch (*state) {
    case BATTLE_CALL_STEP_PLAY_BGM:
        GameEvent_ChainNext(event, EventBattleBGMPlay_Create(gsys, work->setup->fieldSituation.bgm));
        (*state)++;
        break;
    case BATTLE_CALL_STEP_ENCOUNTER_EFFECT:
        EncounterEffect_StartEvent(Field_GetEncounterEffect(field), event, work->encounterEffect);
        (*state)++;
        break;
    case BATTLE_CALL_STEP_CLOSE_FIELD:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(gsys, field));
        (*state)++;
        break;
    case BATTLE_CALL_STEP_BATTLE:
        FieldStatus_SetBusyFlag(GameData_GetFieldStatus(gameData), FIELD_STATUS_BUSY_BATTLE);
        CommPlayerSupport_Init(GameData_GetCommPlayerSupport(gameData));
        GSYS_QueueProcAsEvent(event, OVERLAY_ID(167), &BATTLE_PROC_FUNCTIONS, work->setup);
        (*state)++;
        break;
    case BATTLE_CALL_STEP_BATTLE_RETURN:
        if (work->setup->studioMode == BTL_STUDIO_MODE_NONE) {
            work->battleReturnParam.setup = work->setup;
            work->battleReturnParam.gameData = gameData;
            GSYS_QueueProcAsEvent(event, OVERLAY_ID(166), &EVENT_BATTLE_RETURN_PROC_FUNCTIONS,
                                  &work->battleReturnParam);
        }
        (*state)++;
        break;
    case BATTLE_CALL_STEP_END_BATTLE: {
        u32 index;

        GFL_OvlLoad(OVERLAY_ID(337));
        DSProt_Init();
        FieldStatus_SetBusyFlag(GameData_GetFieldStatus(gameData), FIELD_STATUS_BUSY_NONE);
        CommPlayerSupport_EndBattle(GameData_GetCommPlayerSupport(gameData));
        index = OS_GetVBlankCount() & 1;
        DSProt_NopIndex = index;
        DSProt_Callbacks[index] = EventBattleCall_DSProtNop1;
        DSProt_Callbacks[index ^ 1] = EventBattleCall_DSProtTamper1;
        (*state)++;
        break;
    }
    case BATTLE_CALL_STEP_SYNC_GAME_DATA: {
        u32 shift;
        u32 checksum;
        const u32 *code = (const u32 *)DSProt_CallRunChecks1;
        u32 index;

        for (shift = 0x25, checksum = 0; shift != 0; shift--) {
            checksum ^= (*code >> shift) | (*code << (32 - shift));
            code++;
        }
        if (checksum == DSPROT_CHECKSUM) {
            DSProt_CallRunChecks1(&seed, work);
        } else {
            DSProt_Callbacks[DSProt_NopIndex ^ 1](&seed, work);
        }
        EventBattleCall_SyncGameDataOnReturn(work, gameData);
        if (work->isTrialHouse) {
            SyncTrialHouseWorkStatsFromBattle(*GetTrialHouseWorkPPtr(gameData), work->setup);
        }
        (*state)++;
        index = OS_GetVBlankCount() & 1;
        DSProt_NopIndex = index;
        DSProt_Callbacks[index] = EventBattleCall_DSProtNop3;
        DSProt_Callbacks[index ^ 1] = EventBattleCall_DSProtTamper3;
        break;
    }
    case BATTLE_CALL_STEP_FADE_BGM: {
        u32 shift;
        u32 checksum;
        const u32 *code = (const u32 *)DSProt_CallRunChecks3;

        for (shift = 0x25, checksum = 0; shift != 0; shift--) {
            checksum ^= (*code >> shift) | (*code << (32 - shift));
            code++;
        }
        if (checksum == DSPROT_CHECKSUM) {
            DSProt_CallRunChecks3(&seed, work);
        } else {
            DSProt_Callbacks[DSProt_NopIndex ^ 1](&seed, work);
        }
        if (work->noBlackout == FALSE && EventBattleCall_IsResultDefeat(work) == TRUE) {
            GameEvent_ChainNext(event, EventBGMFadeStop_Create(gsys, 30));
        } else {
            GameEvent_ChainNext(event, EventBGMFadePop_Create(gsys));
        }
        GFL_OvlUnload(OVERLAY_ID(337));
        (*state)++;
        break;
    }
    case BATTLE_CALL_STEP_OPEN_FIELD:
        if (work->noBlackout == FALSE && EventBattleCall_IsResultDefeat(work) == TRUE) {
            if (work->callerReturns == TRUE) {
                EventBattleCall_ReleaseBattleSetup(work);
                return GAMEEVENT_DONE;
            }
            EventBattleCall_ReleaseBattleSetup(work);
            GameEvent_Replace(event, EventBattleLose_Create(gsys));
            return GAMEEVENT_CONTINUE;
        }
        if (GameData_CheckPairFlag(gameData)) {
            PokemonParty_RecoverAll(GameData_GetParty(gameData));
        }
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(gsys));
        (*state)++;
        break;
    case BATTLE_CALL_STEP_WAIT_BGM:
        GameEvent_ChainNext(event, EventBGMFadeWait_Create(gsys));
        (*state)++;
        break;
    case BATTLE_CALL_STEP_FADE_IN:
        if (work->callerReturns == FALSE) {
            GameEvent_ChainNext(event,
                                CallFieldMapEntranceInTransition(gsys, field, FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
        }
        (*state)++;
        break;
    case BATTLE_CALL_STEP_END:
        EventBattleCall_ReleaseBattleSetup(work);
        return GAMEEVENT_DONE;
    }
    if (seed % 0x1933 != 0) {
        GFL_VBlankTCBAdd(GetMt, NULL, 0x7f);
        g_AntiPiracyTaskCount++;
    }
    return GAMEEVENT_CONTINUE;
}

// The BGM groups of GetTrainerClassBGMGroupId that the beacon kinds tell apart: the gym leaders', the ordinary
// trainers' (every class the special table lacks) and Team Plasma's, which sends the ordinary trainers' beacon
// 1 to 14 are the other special trainers' music, which the beacon kinds don't tell apart
enum {
    TRAINER_BGM_GROUP_GYM_LEADER = 0,
    TRAINER_BGM_GROUP_PLASMA = 7,
    TRAINER_BGM_GROUP_ORDINARY = 15,
};

// The kind of beacon for the trainer: special for the classes of sSpecialBeaconTrainerClasses, and otherwise by the
// class's music group
static u32 EventBattleCall_GetTrainerBeaconKind(u16 trainerId) {
    u16 trainerClass = TrainerData_GetParam(trainerId, TRAINER_PARAM_CLASS);
    u32 group = GetTrainerClassBGMGroupId(trainerClass);
    u32 i;

    for (i = 0; i < 7; i++) {
        if (trainerClass == sSpecialBeaconTrainerClasses[i]) {
            return TRAINER_BEACON_KIND_SPECIAL;
        }
    }
    if (group == TRAINER_BGM_GROUP_ORDINARY || group == TRAINER_BGM_GROUP_PLASMA) {
        return TRAINER_BEACON_KIND_TRAINER;
    }
    if (group == TRAINER_BGM_GROUP_GYM_LEADER) {
        return TRAINER_BEACON_KIND_LEADER;
    }
    return TRAINER_BEACON_KIND_SPECIAL;
}

static void EventBattleCall_BroadcastTrainerBattle(u16 trainerId, u32 kind) {
    TRAINER_BATTLE_BEACONS[EventBattleCall_GetTrainerBeaconKind(trainerId)][kind](trainerId);
}

static void EventBattleCall_BroadcastWildBattle(BattleSetup *setup, u32 kind) {
    u16 species =
        PokemonParty_GetParam(PokemonParty_GetPkm(BattleSetup_GetParty(setup, 1), 0), PKM_PARAM_SPECIES, NULL);

    switch (kind) {
    case BATTLE_BEACON_START:
        GameBeacon_BroadcastWildBattleStart(species);
        break;
    case BATTLE_BEACON_WIN:
        GameBeacon_BroadcastWildBattleWin(species);
        break;
    case BATTLE_BEACON_ESCAPE:
        GameBeacon_BroadcastBattleEscape(species);
        break;
    }
}

static void EventBattleCall_BroadcastBattleResult(EventBattleCallWork *data) {
    BattleSetup *setup = data->setup;
    PokemonParty *party = GameData_GetParty(data->gameData);
    PartyPkm *pkm = PokemonParty_GetPkm(party, isEggInParty(party));

    if (setup->result != BATTLE_RESULT_DEFEAT && setup->result != BATTLE_RESULT_DRAW) {
        u16 species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
        StringBuf *name = GFL_StringBufCreate(12, HEAPID_TAIL(4));
        u16 hp, maxHp;
        int i;

        PokemonParty_GetParam(pkm, PKM_PARAM_NICKNAME, name);
        hp = PokemonParty_GetParam(pkm, PKM_PARAM_HP, NULL);
        maxHp = PokemonParty_GetParam(pkm, PKM_PARAM_MAX_HP, NULL);
        if (hp == 0) {
            GameBeacon_BroadcastFainted(species, name);
        } else if (hp * 2 <= maxHp) {
            GameBeacon_BroadcastLowHP(species, name);
        }
        for (i = 0; i < 4; i++) {
            if (PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + i, NULL) != 0 &&
                PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1_PP + i, NULL) == 0) {
                GameBeacon_BroadcastLowPP(species, name);
                break;
            }
        }
        if (PokemonParty_GetParam(pkm, PKM_PARAM_STATUS, NULL)) {
            GameBeacon_BroadcastStatusCondition(name);
        }
        GFL_StringBufFree(name);
    }
    switch (setup->battleType) {
    case BTL_TYPE_WILD:
        if (setup->result == BATTLE_RESULT_FLEE) {
            EventBattleCall_BroadcastWildBattle(setup, BATTLE_BEACON_ESCAPE);
        } else if (setup->result == BATTLE_RESULT_FLEE_FOE) {
            EventBattleCall_BroadcastWildBattle(setup, BATTLE_BEACON_FOE_FLED);
        } else if (setup->result == BATTLE_RESULT_VICTORY) {
            EventBattleCall_BroadcastWildBattle(setup, BATTLE_BEACON_WIN);
        }
        break;
    case BTL_TYPE_TRAINER:
        if (setup->result == BATTLE_RESULT_VICTORY && !(data->flags & 4)) {
            EventBattleCall_BroadcastTrainerBattle(setup->trainers[1]->trainerId, BATTLE_BEACON_WIN);
        }
        break;
    }
}

static void EventBattleCall_RecordEnemyFled(EventBattleCallWork *data) {
    BattleSetup *setup = data->setup;
    GameRecords *records = GameData_GetRecords(GSYS_GetGameData(data->gsys));

    if (setup->battleType == BTL_TYPE_WILD && setup->result == BATTLE_RESULT_FLEE_FOE) {
        RecordAddOne(records, 0x4f);
    }
}

BOOL IsBattleResultDefeat(u32 result, u32 battleType) {
    if (battleType == BTL_TYPE_CAPTURE_DEMO) {
        return FALSE;
    }
    if (BATTLE_RESULT_LUT[result][battleType] == 0) {
        return TRUE;
    }
    return FALSE;
}

u32 GetWildBattleResultByCombined(u32 result) {
    u8 wildResult = WILD_BATTLE_RESULT[result];

    if (wildResult == WILD_BATTLE_RESULT_NONE) {
        wildResult = 1;
    }
    return wildResult;
}

static BOOL EventBattleCall_IsResultDefeat(EventBattleCallWork *data) {
    return IsBattleResultDefeat(data->setup->result, data->setup->battleType);
}

static void EventBattleCall_SyncGameDataOnReturn(EventBattleCallWork *data, GameData *gameData) {
    GameData_SetLastBattleResult(gameData, data->setup->result);
    EventBattleCall_BroadcastBattleResult(data);
    EventBattleCall_RecordEnemyFled(data);
    ResetWeather(data->gsys, PlayerState_GetZoneID(GameData_GetPlayerState(gameData)));
}

static void EventBattleCall_Setup(EventBattleCallWork *data, GameSystem *gsys, BattleSetup *setup) {
    MIi_CpuClear32(0, data, sizeof(EventBattleCallWork));
    data->gsys = gsys;
    data->gameData = GSYS_GetGameData(gsys);
    data->setup = setup;
    data->callerReturns = FALSE;
    data->noBlackout = FALSE;
    data->isTrialHouse = FALSE;
}

static void EventBattleCall_ReleaseBattleSetup(EventBattleCallWork *data) {
    if (data->callerFreesSetup == FALSE) {
        BattleSetup_Free(data->setup);
    }
}

// The fallbacks of the anti-piracy checks
static void *EventBattleCall_DSProtTamper1(void *seed, void *data) {
    GFL_RandomMT();
    GFL_RandomMT();
    *(u32 *)seed += 0x3d1;
    return seed;
}

static void *EventBattleCall_DSProtNop1(void *seed, void *data) {
    GFL_RandomMT();
    GFL_RandomMT();
    return data;
}

static void *EventBattleCall_DSProtTamper3(void *seed, void *data) {
    GFL_RandomMT();
    GFL_RandomMT();
    *(u32 *)seed += 0x9d;
    return seed;
}

static void *EventBattleCall_DSProtNop3(void *seed, void *data) {
    return data;
}
