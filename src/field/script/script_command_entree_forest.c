// The Entree Forest's script commands and events: its Pokémon, catching one, and the warps between its areas. Names
// from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0); the file's name is descriptive
#include "types.h"
#include "battle/entree_forest_capture/entree_forest_capture_capture.h"
#include "battle/entree_forest_capture/entree_forest_capture_event_return.h"
#include "constants/directions.h"
#include "constants/items.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/zones.h"
#include "entralink/entree_forest/entree_forest.h"
#include "field/actor/actor.h"
#include "field/event/event_map_change.h"
#include "field/map/map.h"
#include "field/map/map_symbol_map.h"
#include "field/script/script.h"
#include "field/script/script_command_entree_forest.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "nitro/fx.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_event_sound.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_word_set.h"

// The script variable that holds the actor the player talks to
#define VAR_TALK_ACTOR 0x8011
// The area of the forest that isn't one, for warps out of it
#define ENTREE_FOREST_DIRECTION_EXIT 9

// The steps of EventEntreeForestBattleCall_Callback: the battle's BGM, the encounter's effect and a step for it to
// start, the field's close, the capture and its result, the BGM's return, and the field's opening
enum {
    ENTREE_FOREST_BATTLE_STEP_BATTLE_BGM,
    ENTREE_FOREST_BATTLE_STEP_ENCOUNTER_EFFECT,
    ENTREE_FOREST_BATTLE_STEP_WAIT_ENCOUNTER_EFFECT,
    ENTREE_FOREST_BATTLE_STEP_CLOSE_FIELD,
    ENTREE_FOREST_BATTLE_STEP_START_CAPTURE,
    ENTREE_FOREST_BATTLE_STEP_FINISH_CAPTURE,
    ENTREE_FOREST_BATTLE_STEP_RESTORE_BGM,
    ENTREE_FOREST_BATTLE_STEP_OPEN_FIELD,
    ENTREE_FOREST_BATTLE_STEP_WAIT_BGM,
};

// The steps of EventEntreeForestWarp_Callback: the actors' pause, the warp's sound and way out, the map change and its
// load, the result, and the actors' resume
enum {
    ENTREE_FOREST_WARP_STEP_PAUSE_ACTORS,
    ENTREE_FOREST_WARP_STEP_FADE_OUT,
    ENTREE_FOREST_WARP_STEP_MAP_CHANGE,
    ENTREE_FOREST_WARP_STEP_WAIT_LOAD,
    ENTREE_FOREST_WARP_STEP_SET_RESULT,
    ENTREE_FOREST_WARP_STEP_RESUME_ACTORS,
};

typedef struct {
    Field *field;
    EntreeForestCaptureWork *entreeForestCaptureWork;
    EventEntreeForestCaptureReturnParam *returnWork;
    PartyPkm *pkm;
    BattleFieldStatus status;
    EntreeForestPokemon pokemon;
    u16 heapId;
    u16 *result;
    u16 crc;
    u8 unk2E[0xe];
} EntreeForestBattleData;

typedef struct {
    u16 *result;
    u16 zoneId;
    VecFx32 pos;
    u16 dir;
    u8 area;
    u32 unk18;
    BOOL playSound;
    u32 unk20;
} EntreeForestWarpData;

// Where the player arrives in the Entralink, leaving the forest by its entrance
static const VecFx32 sEntralinkArrivalPosition = { 0x1f8000, 0x20000, 0x168000 };

static FieldActor *FieldScriptEnv_FindActor(FieldScriptEnv *env, u16 actorId);
static void GetTalkActorEntreeForestPkm(FieldScriptEnv *env, EntreeForestPokemon *pokemon);
static PartyPkm *CreateEntreeForestPkmFromActor(FieldScriptEnv *env, FieldActor *actor, HeapID heapId,
                                                EntreeForestPokemon *pokemon);
static GameEvent *EventEntreeForestBattleCall_Create(GameSystem *gsys, Field *field, PartyPkm *pkm,
                                                     EntreeForestPokemon pokemon, u16 *result, HeapID heapId);
static GameEventReturnCode EventEntreeForestBattleCall_Callback(GameEvent *event, u32 *state, void *work);
static void GetEntreeForestArrivalPosition(const VecFx32 *pos, u32 dir, VecFx32 *dest);
static GameEvent *EventEntreeForestWarp_CreateToAnother(GameSystem *gsys, u32 dir, u32 area);
static GameEventReturnCode EventEntreeForestWarp_Callback(GameEvent *event, u32 *state, void *work);

BOOL ScriptCommand_EntreeForest_EntreeForestStartBattle(VM *vm, FieldScriptEnv *env) {
    u16 actorId = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);
    FieldActor *actor;
    PartyPkm *pkm;
    EntreeForestPokemon pokemon;
    ScriptWork *work;
    GameSystem *gsys;

    if ((actor = FieldScriptEnv_FindActor(env, actorId)) != NULL &&
        (pkm = CreateEntreeForestPkmFromActor(env, actor, HEAPID_GAME_EVENT, &pokemon)) != NULL) {
        work = FieldScriptEnv_GetScriptWork(env);
        gsys = FieldScriptEnv_GetGameSystem(env);
        ScriptWork_CallEvent(work, EventEntreeForestBattleCall_Create(gsys, GSYS_GetField(gsys), pkm, pokemon, result,
                                                                      HEAPID_GAME_EVENT));
    }
    return TRUE;
}

BOOL ScriptCommand_EntreeForest_EntreeForestSpawnAllPkm(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);
    u32 actorIdBase;
    SymbolMapList *list = SymbolMap_CreatePokemonList(FieldScriptEnv_GetHeapID(env), gsys, &actorIdBase);

    if (list != NULL) {
        EntreeForest_SpawnAllPokemon(field, actorIdBase, list->pokemon, list->count, list->area);
        GFL_HeapFree(list);
    }
    return FALSE;
}

BOOL ScriptCommand_EntreeForest_EntreeForestRemovePkm(VM *vm, FieldScriptEnv *env) {
    u16 actorId = ScriptReadAny(vm, env);
    AreaNPCSave *npcData = getAreaNPCData(GameData_GetSaveControl(FieldScriptEnv_GetGameData(env)));
    FieldActor *actor = FieldScriptEnv_FindActor(env, actorId);

    if (actor != NULL) {
        SymbolSave_RemoveSlot(npcData, GetActorUserParam0(actor));
    }
    return FALSE;
}

BOOL ScriptCommand_EntreeForest_EntreeForestToggleKeepPkm(VM *vm, FieldScriptEnv *env) {
    u16 actorId = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);
    AreaNPCSave *npcData = getAreaNPCData(GameData_GetSaveControl(FieldScriptEnv_GetGameData(env)));
    FieldActor *actor = FieldScriptEnv_FindActor(env, actorId);

    if (actor != NULL) {
        *result = SymbolMap_ToggleKeepPokemon(npcData, GetActorUserParam0(actor));
    } else {
        *result = FALSE;
    }
    return FALSE;
}

BOOL ScriptCommand_EntreeForest_WordSetLoadEntreeForestPkmName(VM *vm, FieldScriptEnv *env) {
    u16 actorId = ScriptReadAny(vm, env);
    u16 index = ScriptReadAny(vm, env);
    FieldActor *actor;
    PartyPkm *pkm;
    EntreeForestPokemon pokemon;

    if ((actor = FieldScriptEnv_FindActor(env, actorId)) != NULL &&
        (pkm = CreateEntreeForestPkmFromActor(env, actor, FieldScriptEnv_GetHeapID(env), &pokemon)) != NULL) {
        setPartyPokemonSpeciesNameToStringBuffer(ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env)), index, pkm);
        GFL_HeapFree(pkm);
    }
    return FALSE;
}

BOOL ScriptCommand_EntreeForest_EntreeForestGetInfo(VM *vm, FieldScriptEnv *env) {
    u16 mode = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    EntreeForestPokemon speciesPokemon;
    EntreeForestPokemon formPokemon;

    getAreaNPCData(GameData_GetSaveControl(gameData));
    GSYS_GetGameCommSystem(gsys);
    switch (mode) {
    case ENTREE_FOREST_INFO_CAN_JOIN:
        *result = TRUE;
        break;
    case ENTREE_FOREST_INFO_IS_TOP_AREA:
        *result = SymbolMap_IsTopArea(GameData_GetEntreeForestArea(gameData));
        break;
    case ENTREE_FOREST_INFO_IS_ENTRANCE:
        *result = SymbolMap_IsEntranceArea(GameData_GetEntreeForestArea(gameData));
        break;
    case ENTREE_FOREST_INFO_TALK_ACTOR_SPECIES:
        GetTalkActorEntreeForestPkm(env, &speciesPokemon);
        *result = speciesPokemon.species;
        break;
    case ENTREE_FOREST_INFO_TALK_ACTOR_FORM:
        GetTalkActorEntreeForestPkm(env, &formPokemon);
        *result = formPokemon.form;
        break;
    }
    return FALSE;
}

BOOL ScriptCommand_EntreeForest_MapChangeEntreeForest(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    u16 dir = ScriptReadAny(vm, env);
    u32 area = GameData_GetEntreeForestArea(gameData);
    GameEvent *event;
    Field *field;
    VecFx32 pos;
    VecFx32 playerPosition;

    if (dir == DIR_DOWN && SymbolMap_IsEntranceArea(area)) {
        field = GSYS_GetField(gsys);
        FieldPlayer_GetWPosition(Field_GetPlayer(field), &playerPosition);
        pos = sEntralinkArrivalPosition;
        pos.x += playerPosition.x - FX32_CONST(248);
        event = EventMapChangeWarp_CreateGrid(gsys, field, ZONE_ENTRALINK, &pos, 1, 0);
    } else {
        if (dir != ENTREE_FOREST_DIRECTION_EXIT) {
            area = SymbolMap_GetAdjacentArea(gsys, GameData_GetEntreeForestArea(gameData), dir);
        }
        event = EventEntreeForestWarp_CreateToAnother(gsys, dir, area);
    }
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

static FieldActor *FieldScriptEnv_FindActor(FieldScriptEnv *env, u16 actorId) {
    return FindFieldActor(Field_GetActorSystem(GSYS_GetField(FieldScriptEnv_GetGameSystem(env))), actorId);
}

static void GetTalkActorEntreeForestPkm(FieldScriptEnv *env, EntreeForestPokemon *pokemon) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    u16 actorId = ScriptWork_ResolveHybridValue(work, FieldScriptEnv_GetGameData(env), VAR_TALK_ACTOR);

    GetEntreeForestActorParamBits(&pokemon->raw, FieldScriptEnv_FindActor(env, actorId));
}

static PartyPkm *CreateEntreeForestPkmFromActor(FieldScriptEnv *env, FieldActor *actor, HeapID heapId,
                                                EntreeForestPokemon *pokemon) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);

    GetEntreeForestActorParamBits(&pokemon->raw, actor);
    // The heap passed is not used
    return EntreeForest_CreateSymbolMon(HEAPID_GAME_EVENT, gameData, pokemon);
}

static GameEvent *EventEntreeForestBattleCall_Create(GameSystem *gsys, Field *field, PartyPkm *pkm,
                                                     EntreeForestPokemon pokemon, u16 *result, HeapID heapId) {
    GameData *gameData = GSYS_GetGameData(gsys);
    GameEvent *event =
        GameEvent_Create(gsys, NULL, EventEntreeForestBattleCall_Callback, sizeof(EntreeForestBattleData));
    EntreeForestBattleData *data = GameEvent_GetData(event);

    MI_CpuFill8(data, 0, sizeof(EntreeForestBattleData));
    data->field = field;
    data->result = result;
    data->heapId = heapId;
    data->pkm = pkm;
    data->pokemon = pokemon;
    data->crc = getCRC16(pkm, PokemonParty_GetPkmRawSize());
    if (SymbolSave_HasPokemon(GameData_GetSaveControl(gameData), &pokemon.raw, heapId, FALSE) == FALSE) {
        data->pokemon.species = 0x2ae;
    }
    SaveBattleFieldStatus(&data->status, gameData, field);
    return event;
}

static GameEventReturnCode EventEntreeForestBattleCall_Callback(GameEvent *event, u32 *state, void *work) {
    EntreeForestBattleData *data = work;
    EntreeForestPokemon check1;
    EntreeForestPokemon check5;
    TrainerDataSave *trainerData;
    BagSave *bag;
    PlayerInfo *playerInfo;
    SaveControl *save;
    GameSystem *gsys = GameEvent_GetGameSystem(event);
    GameData *gameData = GSYS_GetGameData(gsys);
    BOOL caught;
    u16 heapId1;
    PartyPkm *pkm1;
    u16 heapId5;
    PartyPkm *pkm5;

    switch (*state) {
    case ENTREE_FOREST_BATTLE_STEP_BATTLE_BGM:
        GameEvent_ChainNext(event, EventBattleBGMPlay_Create(gsys, SEQ_BGM_VS_NORAPOKE));
        (*state)++;
        break;
    case ENTREE_FOREST_BATTLE_STEP_ENCOUNTER_EFFECT:
        pkm1 = data->pkm;
        heapId1 = data->heapId;
        check1.species = PokemonParty_GetParam(pkm1, PKM_PARAM_SPECIES, NULL);
        check1.form = PokemonParty_GetParam(pkm1, PKM_PARAM_FORM, NULL);
        if (SymbolSave_HasPokemon(GameData_GetSaveControl(gameData), &check1.raw, heapId1, TRUE) == FALSE) {
            data->pokemon.form = 12;
        }
        EncounterEffect_StartEvent(Field_GetEncounterEffect(data->field), event, 0);
        (*state)++;
        break;
    case ENTREE_FOREST_BATTLE_STEP_WAIT_ENCOUNTER_EFFECT:
        (*state)++;
        break;
    case ENTREE_FOREST_BATTLE_STEP_CLOSE_FIELD:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(gsys, data->field));
        (*state)++;
        break;
    case ENTREE_FOREST_BATTLE_STEP_START_CAPTURE:
        save = GameData_GetSaveControl(gameData);
        BagSave_AddItemAsFirst(GameData_GetBag(gameData), ITEM_DREAM_BALL, 1, data->heapId);
        GFL_OvlLoad(OVERLAY_ID(172));
        playerInfo = GetGameDataPlayerInfo(gameData);
        bag = GameData_GetBag(gameData);
        trainerData = getTrainerDataBlkAddress(save);
        data->entreeForestCaptureWork =
            EntreeForestCaptureWork_Create(gameData, data->pkm, &data->status, playerInfo, bag, trainerData,
                                           getPokedexSaveAddress(save), data->heapId);
        GSYS_QueueProcAsEvent(event, -1, &ENTREE_FOREST_CAPTURE_PROC_FUNCTIONS, data->entreeForestCaptureWork);
        (*state)++;
        break;
    case ENTREE_FOREST_BATTLE_STEP_FINISH_CAPTURE:
        caught = EntreeForestCaptureWork_IsCaught(data->entreeForestCaptureWork);
        pkm5 = data->pkm;
        heapId5 = data->heapId;
        check5.species = PokemonParty_GetParam(pkm5, PKM_PARAM_SPECIES, NULL);
        check5.form = PokemonParty_GetParam(pkm5, PKM_PARAM_FORM, NULL);
        if (SymbolSave_HasPokemon(GameData_GetSaveControl(gameData), &check5.raw, heapId5, TRUE) == FALSE ||
            SymbolSave_HasPokemon(GameData_GetSaveControl(gameData), &data->pokemon.raw, data->heapId, FALSE) ==
                FALSE) {
            caught = FALSE;
        }
        if (caught == TRUE) {
            *data->result = TRUE;
        } else {
            *data->result = FALSE;
        }
        GFL_OvlUnload(OVERLAY_ID(172));
        GFL_OvlLoad(OVERLAY_ID(330));
        data->returnWork = EventEntreeForestCaptureReturn_CreateParam(gameData, caught, data->pkm, data->heapId);
        GSYS_QueueProcAsEvent(event, -1, &EVENT_ENTREE_FOREST_CAPTURE_RETURN_PROC_FUNCTIONS, data->returnWork);
        BagSave_SubItem(GameData_GetBag(gameData), ITEM_DREAM_BALL, 1, data->heapId);
        (*state)++;
        break;
    case ENTREE_FOREST_BATTLE_STEP_RESTORE_BGM:
        EventEntreeForestCaptureReturn_FreeParam(data->returnWork);
        GFL_OvlUnload(OVERLAY_ID(330));
        GameEvent_ChainNext(event, EventBGMFadePop_Create(gsys));
        (*state)++;
        break;
    case ENTREE_FOREST_BATTLE_STEP_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(gsys));
        (*state)++;
        break;
    case ENTREE_FOREST_BATTLE_STEP_WAIT_BGM:
        GameEvent_ChainNext(event, EventBGMFadeWait_Create(gsys));
        (*state)++;
        break;
    default:
        GFL_HeapFree(data->pkm);
        GFL_HeapFree(data->entreeForestCaptureWork);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

// Where the player comes out in the area in the direction
static void GetEntreeForestArrivalPosition(const VecFx32 *pos, u32 dir, VecFx32 *dest) {
    *dest = *pos;
    switch (dir) {
    case DIR_UP:
        dest->z = FX32_CONST(392);
        break;
    case DIR_DOWN:
        dest->z = FX32_CONST(152);
        break;
    case DIR_LEFT:
        dest->x = FX32_CONST(424);
        break;
    case DIR_RIGHT:
        dest->x = FX32_CONST(88);
        break;
    case ENTREE_FOREST_DIRECTION_EXIT:
        break;
    }
}

GameEvent *EventEntreeForestWarp_Create(GameSystem *gsys, u32 playSound, const VecFx32 *position, u32 dir, u32 area) {
    GameEvent *event;
    EntreeForestWarpData *data;

    GSYS_GetGameData(gsys);
    event = GameEvent_Create(gsys, NULL, EventEntreeForestWarp_Callback, sizeof(EntreeForestWarpData));
    data = GameEvent_GetData(event);
    MI_CpuFill8(data, 0, sizeof(EntreeForestWarpData));
    data->pos = *position;
    data->dir = dir;
    data->result = NULL;
    data->area = area;
    data->playSound = playSound;
    data->unk20 = 1;
    return event;
}

static GameEvent *EventEntreeForestWarp_CreateToAnother(GameSystem *gsys, u32 dir, u32 area) {
    Field *field = GSYS_GetField(gsys);
    VecFx32 pos;

    GSYS_GetGameData(gsys);
    GetEntreeForestArrivalPosition(GetMModelWPositionPtr(FieldPlayer_GetActor(Field_GetPlayer(field))), dir, &pos);
    return EventEntreeForestWarp_Create(gsys, dir != ENTREE_FOREST_DIRECTION_EXIT, &pos, dir, area);
}

static GameEventReturnCode EventEntreeForestWarp_Callback(GameEvent *event, u32 *state, void *work) {
    EntreeForestWarpData *data = work;
    GameSystem *gsys = GameEvent_GetGameSystem(event);
    GameData *gameData = GSYS_GetGameData(gsys);
    Field *field = GSYS_GetField(gsys);

    switch (*state) {
    case ENTREE_FOREST_WARP_STEP_PAUSE_ACTORS:
        DisableAllActorsMovement(Field_GetActorSystem(field));
        (*state)++;
        break;
    case ENTREE_FOREST_WARP_STEP_FADE_OUT:
        if (data->playSound) {
            GFL_SoundSEPlay(SEQ_SE_KAIDAN);
        }
        GameEvent_ChainNext(event,
                            CallFieldMapEntranceOutTransitionDefault(gsys, field, FIELD_TRANSITION_WIPE_FACING, 0));
        (*state)++;
        break;
    case ENTREE_FOREST_WARP_STEP_MAP_CHANGE:
        data->zoneId = SymbolMap_GetZone(gsys, data->area);
        GameData_SetEntreeForestArea(gameData, data->area);
        GameEvent_ChainNext(event, EventMapChange_CreateGridDefault(gsys, field, data->zoneId, &data->pos, data->dir));
        (*state)++;
        break;
    case ENTREE_FOREST_WARP_STEP_WAIT_LOAD:
        if (FieldActorSystem_IsAsyncLoadPending(Field_GetActorSystem(GSYS_GetField(gsys))) != TRUE) {
            GameEvent_ChainNext(
                event, CallFieldMapEntranceInTransition(gsys, field, FIELD_TRANSITION_WIPE_FACING, 0, 0, 0, 0));
            (*state)++;
        }
        break;
    case ENTREE_FOREST_WARP_STEP_SET_RESULT:
        if (data->result != NULL) {
            *data->result = TRUE;
        }
        *state = 5;
        break;
    case ENTREE_FOREST_WARP_STEP_RESUME_ACTORS:
        EnableAllActorsMovement(Field_GetActorSystem(field));
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}
