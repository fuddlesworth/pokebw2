#include "types.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "entralink/funfest/funfest_script_command_funfest.h"
#include "field/actor/actor.h"
#include "field/beacon/beacon_game_beacon_set.h"
#include "field/effect/effect.h"
#include "field/effect/effect_surf.h"
#include "field/encounter/encounter.h"
#include "field/encounter/encounter_event_wild_battle.h"
#include "field/event/event_battle.h"
#include "field/event/event_fishing.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/map/map_g3d_mapper.h"
#include "field/player/player.h"
#include "field/script/script.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/input/input_key.h"
#include "pml/pml_pokemon_party.h"
#include "struct_decls.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/sound/sound_system.h"

// The fishing form's own animations, the draw statuses after DRAW_STATUS_STOP that the fishing gives the player: the
// line reeled in with nothing on it, a bite, and a hooked Pokémon that the battle starts with
enum {
    FISHING_ANIMATION_REEL_IN_EMPTY = 1,
    FISHING_ANIMATION_BITE,
    FISHING_ANIMATION_HOOKED,
};

BOOL CreateSurfPosition(GameData *context, Field *field, VecFx32 *position) {
    VecFx32 targetPosition;
    MapTerrainBuf terrain;
    VecFx32 actorPosition;
    FieldG3DMapper *mapper;
    FieldPlayer *player;
    FieldActor *actor;
    u8 direction;
    fx32 heightDifference;

    mapper = Field_GetG3DMapper(field);
    player = Field_GetPlayer(field);
    actor = FieldPlayer_GetActor(player);
    direction = GetActorFaceDirection(actor);
    FieldPlayer_GetWPositionInDirection(player, direction, &targetPosition);
    if (Field_GetResolvedControllerTypeID(field) == 1) {
        return FALSE;
    }
    if (FieldG3DMapper_GetTerrain(mapper, &targetPosition, &terrain) == FALSE) {
        return FALSE;
    }
    if (MapTile_IsSurfEdge(GetTileClass(terrain.tileType)) == TRUE) {
        ExpandVecInGridDirection(direction, &targetPosition, 1 << 16);
        if (FieldG3DMapper_GetTerrain(mapper, &targetPosition, &terrain) == FALSE) {
            return FALSE;
        }
    }
    if (IsTileSurfWater(GetTileClass(terrain.tileType)) == FALSE) {
        return FALSE;
    }
    CopyActorWPosition(actor, &actorPosition);
    heightDifference = actorPosition.y - terrain.height;
    if (heightDifference < 0 || heightDifference >= (5 << 14)) {
        return FALSE;
    }
    if (position != NULL) {
        position->x = targetPosition.x;
        position->y = terrain.height;
        position->z = targetPosition.z;
    }
    return TRUE;
}

GameEvent *EventFieldFishing_Create(Field *field, GameSystem *gsys) {
    GameEvent *event;
    FishingEventWork *work;
    MapTerrainBuf terrain;
    VecFx32 position;
    u32 hideReflection;

    event = GameEvent_Create(gsys, NULL, EventFieldFishing_Callback, sizeof(FishingEventWork));
    work = GameEvent_GetData(event);
    MI_CpuFill8(work, 0, sizeof(FishingEventWork));
    work->gsys = gsys;
    work->field = field;
    work->gameData = GSYS_GetGameData(gsys);
    work->encounterSystem = Field_GetEncounterSystem(work->field);
    work->records = GameData_GetRecords(work->gameData);
    work->actorSystem = Field_GetActorSystem(work->field);
    work->player = Field_GetPlayer(field);
    work->actor = FieldPlayer_GetActor(work->player);
    work->faceDirection = GetActorFaceDirection(work->actor);
    FieldPlayer_GetWPosition(work->player, &work->playerPosition);
    work->playerExState = FieldPlayer_DeriveExState(work->player);
    if (!CreateSurfPosition(work->gameData, work->field, &work->fishingPosition)) {
        work->noFishing = 1;
    }
    work->gridX = (work->fishingPosition.x >> 4) / 4096;
    work->gridY = (work->fishingPosition.y >> 4) / 4096;
    work->gridZ = (work->fishingPosition.z >> 4) / 4096;
    position = work->playerPosition;
    ExpandVecInGridDirection(1, &position, 0x10000);
    hideReflection = 1;
    if (!FieldG3DMapper_GetTerrain(Field_GetG3DMapper(field), &position, &terrain)) {
        work->hideReflection = hideReflection;
    } else {
        if (GetTileFlags(terrain.tileType) & 0x40) {
            hideReflection = 0;
        }
        work->hideReflection = hideReflection;
    }
    if (EncounterState_CheckSpecialEncounterPosition(work->encounterSystem, &work->gridX)) {
        work->isPhenomenon = TRUE;
        work->battleSetup = BattleSetup_CreateFishing(work->encounterSystem, TRUE);
    } else {
        work->isPhenomenon = FALSE;
        work->battleSetup = BattleSetup_CreateFishing(work->encounterSystem, FALSE);
    }
    DisableAllActorsMovement(work->actorSystem);
    return event;
}

// The steps of fishing: the form change, casting the line, waiting for a bite and for A to hook it, the scripts of no
// bite, of A pressed before the bite and of A not pressed in time, the form change back, and the battle
enum {
    FISHING_STEP_START,
    FISHING_STEP_WAIT_FORM_CHANGE,
    FISHING_STEP_CAST,
    FISHING_STEP_WAIT_BITE,
    FISHING_STEP_WAIT_HOOK,
    FISHING_STEP_NO_BITE,
    FISHING_STEP_TOO_EARLY,
    FISHING_STEP_TOO_LATE,
    FISHING_STEP_RETURN_FORM,
    FISHING_STEP_WAIT_RETURN_FORM,
    FISHING_STEP_BATTLE,
};

GameEventReturnCode EventFieldFishing_Callback(GameEvent *event, u32 *state, void *data) {
    FishingEventWork *work;
    PokemonParty *party;
    PartyPkm *pkm;
    GameEvent *next;
    u32 result;
    u32 species;
    u8 battleMode;

    work = data;
    switch (*state) {
    case FISHING_STEP_START:
        if (work->noFishing != 0) {
            *state = FISHING_STEP_RETURN_FORM;
            break;
        }
        FieldPlayer_SetSpecialSequence(work->player, 0x200);
        ++*state;
    case FISHING_STEP_WAIT_FORM_CHANGE:
        if (FieldPlayer_StepFormChange(work->player) == TRUE) {
            FieldActor_SetDrawStatus(work->actor, DRAW_STATUS_STOP);
            SetActorReflectionHidden(work->actor, work->hideReflection);
            GFL_SoundSEPlay(SEQ_SE_FLD_19);
            ++*state;
        }
        break;
    case FISHING_STEP_CAST:
        if (Fishing_StepCounter(work, 15) != 0) {
            Fishing_StartLine(work);
            if (work->battleSetup == NULL) {
                *state = FISHING_STEP_NO_BITE;
            } else {
                work->timer = GFL_RandomLCAlt(90) + 30;
                ++*state;
            }
        }
        break;
    case FISHING_STEP_WAIT_BITE:
        result = Fishing_WaitBite(work, work->timer);
        if (result == FISHING_WAIT_PRESSED) {
            *state = FISHING_STEP_TOO_EARLY;
        } else if (result == FISHING_WAIT_TIMEOUT) {
            Fishing_ShowBite(work);
            ++*state;
        }
        break;
    case FISHING_STEP_WAIT_HOOK:
        result = Fishing_WaitBite(work, 30);
        if (result != FISHING_WAIT_NONE) {
            Fishing_DeleteBubble(work);
            if (result == FISHING_WAIT_PRESSED) {
                Fishing_DeleteLine(work);
                FieldActor_SetDrawStatus(work->actor, FISHING_ANIMATION_HOOKED);
                party = BattleSetup_GetParty(work->battleSetup, 1);
                pkm = PokemonParty_GetPkm(party, 0);
                species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
                GameBeacon_BroadcastMission(0x1c, species);
                EventScriptCall_Start(event, 0x2796, NULL, 0, HEAPID_FIELD_MAP);
                *state = FISHING_STEP_BATTLE;
            } else if (result == FISHING_WAIT_TIMEOUT) {
                RecordAddOne(work->records, 0x50);
                *state = FISHING_STEP_TOO_LATE;
            }
        }
        break;
    case FISHING_STEP_NO_BITE:
        result = Fishing_WaitBite(work, 120);
        if (result != FISHING_WAIT_TIMEOUT) {
            if (result == FISHING_WAIT_PRESSED) {
                *state = FISHING_STEP_TOO_EARLY;
            }
            break;
        }
    case FISHING_STEP_TOO_EARLY:
    case FISHING_STEP_TOO_LATE:
        Fishing_DeleteLine(work);
        if (work->battleSetup != NULL) {
            if (work->isPhenomenon == 1) {
                EncounterSystem_CancelPhenomenon(work->encounterSystem);
            }
            BattleSetup_Free(work->battleSetup);
        }
        FieldActor_SetDrawStatus(work->actor, FISHING_ANIMATION_REEL_IN_EMPTY);
        EventScriptCall_Start(event, 0x2792 + *state, NULL, 0, HEAPID_FIELD_MAP);
        *state = FISHING_STEP_RETURN_FORM;
        break;
    case FISHING_STEP_RETURN_FORM:
        FieldPlayer_SetSpecialSequence(work->player, 8);
        *state = FISHING_STEP_WAIT_RETURN_FORM;
    case FISHING_STEP_WAIT_RETURN_FORM:
        if (FieldPlayer_StepFormChange(work->player) != TRUE) {
            break;
        }
        SetActorReflectionHidden(work->actor, 0);
        return GAMEEVENT_DONE;
    case FISHING_STEP_BATTLE:
        RecordAddOne(work->records, 8);
        JoinAvenue_RecordActivity(13);
        battleMode = work->isPhenomenon == 1 ? ENCOUNTER_MODE_EFFECT : ENCOUNTER_MODE_FISHING;
        next = EventWildBattleCall_Create(work->gsys, work->field, work->battleSetup, 0, battleMode);
        GameEvent_Replace(event, next);
        return GAMEEVENT_CONTINUE;
    }
    return GAMEEVENT_CONTINUE;
}

u32 Fishing_StepCounter(FishingEventWork *work, u32 value) {
    u32 elapsed;

    elapsed = work->elapsed++;
    if (elapsed < value) {
        return 0;
    }
    work->elapsed = 0;
    return 1;
}

u32 Fishing_WaitBite(FishingEventWork *work, u32 value) {
    u32 elapsed;

    elapsed = work->elapsed++;
    if (elapsed < value) {
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            work->elapsed = 0;
            return FISHING_WAIT_PRESSED;
        }
    } else {
        work->elapsed = 0;
        return FISHING_WAIT_TIMEOUT;
    }
    return FISHING_WAIT_NONE;
}

void Fishing_ShowBite(FishingEventWork *work) {
    void *effects;

    effects = Field_GetFieldEffects(work->field);
    FieldActor_SetDrawStatus(work->actor, FISHING_ANIMATION_BITE);
    work->bubble = FieldEffectEmotionBubble_SetActor(effects, work->actor, 0, 1);
    FieldEffectFishing_SetAnimSpeed(work->line, 1);
}

void Fishing_DeleteBubble(FishingEventWork *work) {
    if (work->bubble != NULL) {
        FieldEffects_DeleteObject(work->bubble);
        work->bubble = NULL;
    }
}

void Fishing_StartLine(FishingEventWork *work) {
    void *effects;
    u32 sameHeight;

    effects = Field_GetFieldEffects(work->field);
    sameHeight = 1;
    if (work->fishingPosition.y != work->playerPosition.y) {
        sameHeight = 0;
    }
    work->line = FieldEffectFishing_Start(effects, &work->fishingPosition, work->faceDirection, sameHeight);
}

void Fishing_DeleteLine(FishingEventWork *work) {
    if (work->line != NULL) {
        FieldEffects_DeleteObject(work->line);
        work->line = NULL;
    }
}
