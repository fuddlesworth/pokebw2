// The events that the field looks for on each frame, in the grid maps, the rail maps, the maps that have both and the
// Union Room: reserved and trigger scripts, warps, what counts the player's steps (eggs, friendship, repels, the
// Hidden Grottoes), wild encounters, what the A button talks to, surfing ashore and the menus. The ROM has no string
// for the file; the name is descriptive, after fieldmap.c, which comes before it. Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0); the works' layouts, their field names and the constants are
// our own. The code was first written by mariano54 on their parallel-decomp branch.
#include "types.h"
#include "app/c_gear/c_gear.h"
#include "app/ui/ui_shortcut_menu.h"
#include "communication/union/union_actor.h"
#include "communication/union/union_main.h"
#include "communication/union/union_oneself.h"
#include "constants/abilities.h"
#include "constants/directions.h"
#include "constants/flags.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "entralink/entree_forest/entree_forest.h"
#include "entralink/funfest/funfest_event_funfest.h"
#include "entralink/hidden_hollow/hidden_hollow_generate.h"
#include "field/actor/actor.h"
#include "field/actor/actor_action_command.h"
#include "field/actor/actor_pair_system.h"
#include "field/effect/effect.h"
#include "field/encounter/encounter.h"
#include "field/encounter/encounter_event_wild_battle.h"
#include "field/event/event_abyssal_ruins.h"
#include "field/event/event_data.h"
#include "field/event/event_day_care.h"
#include "field/event/event_dive.h"
#include "field/event/event_map_change.h"
#include "field/event/event_pleasure_boat.h"
#include "field/event/event_trainer_eye.h"
#include "field/gimmick/gimmick_castelia_rush.h"
#include "field/gimmick/gimmick_chargestone_cave.h"
#include "field/gimmick/gimmick_gym_driftveil.h"
#include "field/gimmick/gimmick_gym_gimmick.h"
#include "field/gimmick/gimmick_gym_humilau.h"
#include "field/gimmick/gimmick_gym_mistralton.h"
#include "field/gimmick/gimmick_roller_coaster.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/map/map_height_extra.h"
#include "field/menu/menu.h"
#include "field/menu/menu_subscreen.h"
#include "field/pass_power/pass_power.h"
#include "field/player/player.h"
#include "field/player/player_slope_slip.h"
#include "field/player/player_state.h"
#include "field/player/player_water_current.h"
#include "field/rail/rail_field_rail.h"
#include "field/script/script.h"
#include "field/script/script_event.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/input/input_key.h"
#include "gfl/net/net_gfl_net.h"
#include "nitro/mi.h"
#include "pml/pml_pokemon_friendship.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_event_work.h"
#include "system/game/game_field_event.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/net/net_game_comm.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_encounter.h"
#include "system/save_data/save_data_high_link.h"
#include "system/save_data/save_data_misc.h"
#include "system/save_data/save_data_player.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_field_sound.h"
#include "system/system_funfest_mission.h"
#include "system/system_link_festival.h"
#include "system/ui/ui_wipe.h"
#include "system/zone/zone_data.h"
#include "system/zone/zone_field_status.h"

// The scripts that these events call
#define SCRID_NONE 0xffff
#define SCRID_EGG_HATCH 0x8ca
#define SCRID_SURF 0x2712
#define SCRID_WATERFALL 0x2716
#define SCRID_DIVE 0x271b
#define SCRID_WATERFALL_CLIMB 0x271f
// A repel has run out, with another of the same in the bag, and without one
#define SCRID_REPEL_ANOTHER 0x27a0
#define SCRID_REPEL_WORN_OFF 0x2792
// What the player reads with A in front of a PC, a TV, the bookcases, the trash cans, the shelves of odds and ends
// and a vending machine
#define SCRID_PC 0x276a
#define SCRID_TV 0x2922
#define SCRID_BOOKCASE_A 0x9c4
#define SCRID_BOOKCASE_B 0x9c5
#define SCRID_BOOKCASE_C 0x9c6
#define SCRID_BOOKCASE_D 0x9c7
#define SCRID_TRASH_CAN 0x9c8
#define SCRID_ASSORTMENT_A 0x9c9
#define SCRID_ASSORTMENT_B 0x9ca
#define SCRID_ASSORTMENT_C 0x9cb
#define SCRID_VENDING_MACHINE 0x28a0

// A grid tile's side, in world units and in fx32
#define GRID_UNITS 16
#define GRID_SIZE FX32_CONST(GRID_UNITS)

// The steps that the step counter of the game data counts to
#define STEP_TOTAL_MAX 9999
// The friendship of the party grows every so many steps
#define HAPPINESS_STEPS 128

// Each step adds to the eggs' progress (more with the Hatching pass power), and past a cycle's worth the eggs are a
// cycle closer to hatching
#define EGG_STEP_SUBSTEPS 0x100
#define EGG_CYCLE_SUBSTEPS 0x10000

#define HIDDEN_HOLLOW_COUNT 20
// Every so many steps, each empty Hidden Grotto may fill, with this chance in percent (before the pass power)
#define HIDDEN_HOLLOW_STEPS 256
#define HIDDEN_HOLLOW_CHANCE 5

// What the field's checks read of the player and the keys on this frame
typedef struct FieldInteractWork {
    HeapID heapId;
    GameSystem *gsys;
    GameData *gameData;
    EventData *eventData;
    u16 zoneId;
    Field *field;
    FieldPlayer *player;
    u32 observeStatus;
    u32 moveStatus;
    u16 faceDirection;
    u16 reserveScript;
    u32 pressed;
    u32 held;
    u16 moveDirection;
    VecFx32 *pos;
    u32 tileType;
    u32 aPressed : 1;
    u32 xPressed : 1;
    u32 stepped : 1;
    u32 stepStarted : 1;
    u32 walking : 1;
    u32 turning : 1;
    u32 directionHeld : 1;
    u32 yPressed : 1;
    u32 idle : 1;
    u32 unused9 : 1;
    u32 verticalOnly : 1;
    u32 canActor : 1;
} FieldInteractWork;

// The tiles that call a script when the player faces them and presses A, in a direction or in any
// (PLAYER_DIRECTION_NONE)
typedef struct {
    BOOL (*check)(u32 tileClass);
    u16 dir;
    u16 scrId;
} SpecialTileScript;

// The work of the event that jumps the player off the water
typedef struct {
    u32 unused;
    u16 dir;
    u16 overEdge;
    GameSystem *gsys;
    Field *field;
} SurfExitWork;

static GameEvent *FieldEventProvider_Grid_CheckForEvent(GameSystem *gsys, Field *field, BOOL *scriptCalled,
                                                        BOOL *menuOpened);
static GameEvent *FieldEventProvider_NoGrid_CheckForEvent(GameSystem *gsys, Field *field);
static void FieldEventProvider_InitCheckData(FieldInteractWork *wk, GameSystem *gsys, Field *field);
static void StopXtransceiverRinging(GameSystem *gsys, Field *field);
static void GameData_UpdateGlobalStepCounter(GameData *gameData);
static void GameData_UpdateUserStepCounter(GameData *gameData);
static GameEvent *CheckReserveEventScriptCall(FieldInteractWork *wk);
static GameEvent *CheckNoneDirectionTriggerScriptEvent(FieldInteractWork *wk);
static GameEvent *CheckTriggerScriptEvent(FieldInteractWork *wk, u16 dir);
static GameEvent *CheckMoveDirectionChangeTriggerScriptEvent(FieldInteractWork *wk);
static GameEvent *CheckDirectionChangeTriggerScriptEvent(FieldInteractWork *wk);
static GameEvent *CheckQuicksandEvent(FieldInteractWork *wk);
static GameEvent *CheckPerStepEvents(FieldInteractWork *wk, Field *field, RailPosition *railPosition);
static u32 PokemonParty_UtilGetEggHatchSpeed(PokeParty *party);
static void PokemonParty_UtilUpdateHatchSteps(PokeParty *party);
static void GameData_UpdateEggCycles(GameData *gameData, PokeParty *party);
static BOOL isEggReadyToHatch(PokeParty *party);
static GameEvent *CheckEggHatchEvent(FieldInteractWork *wk, Field *field, GameSystem *gsys, GameData *gameData);
static void UpdatePerStepHappiness(GameData *gameData, Field *field);
static GameEvent *UpdateAbyssalRuinsSteps(GameSystem *gsys, Field *field, u16 zoneId);
static GameEvent *CheckRepelEvent(Field *field, GameSystem *gsys, GameData *gameData);
static void hollowSet(GameData *gameData);
static GameEvent *CheckPhenomenonEvent(Field *field, GameSystem *gsys, GameData *gameData);
static GameEvent *CheckPassPowerDepletedEvent(GameSystem *gsys);
static GameEvent *CheckFunfestMissionEvent(GameSystem *gsys, Field *field);
static GameEvent *CheckWarpMapChangeEvent(FieldInteractWork *wk, Field *field, VecFx32 *pos);
static GameEvent *CheckExternalPushMoveEvents(FieldInteractWork *wk, Field *field);
static GameEvent *CreateWarpMapChangeEvent(FieldInteractWork *wk, Field *field, u32 warpId, VecFx32 *pos);
static void RememberOutboundWarp(FieldInteractWork *wk, u32 warpId, VecFx32 *pos);
static u32 GetWarpForWalkIn(FieldInteractWork *wk, VecFx32 *pos);
static void FieldInteractWork_CalculationPlayerFrontPosition(FieldInteractWork *wk, VecFx32 *out);
static BOOL IsStepOnWarp(ZoneWarp *warp);
static BOOL CheckWarpDirectionMatch2(const ZoneWarp *warp, u16 dir);
static GameEvent *CheckWallWarpEvent(FieldInteractWork *wk, GameSystem *gsys, Field *field);
static GameEvent *CheckAutoTileEvents(FieldInteractWork *wk, GameSystem *gsys, Field *field);
static GameEvent *CheckRailWarpMapChangeEvent(FieldInteractWork *wk, GameSystem *gsys, Field *field);
static GameEvent *CheckRailWallWarpEvent(FieldInteractWork *wk, GameSystem *gsys, Field *field, RailPosition *front);
static GameEvent *CheckCallRandomEncounter(FieldInteractWork *wk, GameSystem *gsys, Field *field);
static GameEvent *CheckRailDiveEvent(FieldInteractWork *wk, GameSystem *gsys, Field *field);
static void RememberOutboundWarpRail(FieldInteractWork *wk, u32 warpId, RailPosition *pos);
static GameEvent *CreateWarpMapChangeEventRail(FieldInteractWork *wk, Field *field, u32 warpId, RailPosition *pos);
static BOOL CanMoveOnRail(FieldPlayer *player, FieldInteractWork *wk);
static GameEventReturnCode EventSurfExit_Callback(GameEvent *event, u32 *state, void *data);
static GameEvent *EventSurfExit_Create(FieldInteractWork *wk, GameSystem *gsys, Field *field, u16 dir, BOOL overEdge);
static GameEvent *CheckSurfExitEvent(FieldInteractWork *wk, GameSystem *gsys, Field *field);
static FieldActor *FindActorForInteraction(FieldInteractWork *wk, Field *field);
static FieldActor *FindActorForInteractionRail(FieldInteractWork *wk, Field *field);
static u16 CheckFieldEnvInteraction(FieldInteractWork *wk, Field *field);
static u32 GameData_FindPartyPkmByMove(GameData *gameData, u16 move);
static BOOL IsSurfExitPathClear(FieldInteractWork *wk, Field *field, int steps);

static const SpecialTileScript SPECIAL_TILE_SCRIPTS[] = {
    { MapTile_IsPC, DIR_UP, SCRID_PC },
    { MapTile_IsUnused0xD7, PLAYER_DIRECTION_NONE, SCRID_NONE },
    { MapTile_IsTV, DIR_UP, SCRID_TV },
    { MapTile_IsBookcaseA, PLAYER_DIRECTION_NONE, SCRID_BOOKCASE_A },
    { MapTile_IsBookcaseB, PLAYER_DIRECTION_NONE, SCRID_BOOKCASE_B },
    { MapTile_IsBookcaseC, PLAYER_DIRECTION_NONE, SCRID_BOOKCASE_C },
    { MapTile_IsBookcaseD, PLAYER_DIRECTION_NONE, SCRID_BOOKCASE_D },
    { MapTile_IsTrashCanA, PLAYER_DIRECTION_NONE, SCRID_TRASH_CAN },
    { MapTile_IsTrashCanB, PLAYER_DIRECTION_NONE, SCRID_TRASH_CAN },
    { MapTile_IsAssortmentA, PLAYER_DIRECTION_NONE, SCRID_ASSORTMENT_A },
    { MapTile_IsAssortmentB, PLAYER_DIRECTION_NONE, SCRID_ASSORTMENT_B },
    { MapTile_IsAssortmentC, PLAYER_DIRECTION_NONE, SCRID_ASSORTMENT_C },
    { MapTile_IsVendingMachine, DIR_UP, SCRID_VENDING_MACHINE },
};

static GameEvent *FieldEventProvider_Grid_CheckForEvent(GameSystem *gsys, Field *field, BOOL *scriptCalled,
                                                        BOOL *menuOpened) {
    FieldInteractWork wk;
    GameEvent *event;

    *scriptCalled = FALSE;
    *menuOpened = FALSE;
    FieldEventProvider_InitCheckData(&wk, gsys, field);
    event = CheckReserveEventScriptCall(&wk);
    if (event != NULL) {
        *scriptCalled = TRUE;
        return event;
    }
    event = PleasureBoat_Update(gsys, *GameData_GetPleasureBoatPtr(wk.gameData));
    if (event != NULL) {
        return event;
    }
    if (Field_CheckGimmickID(field, GIMMICK_MISTRALTON_GYM)) {
        event = GymMistralton_CheckStep(gsys);
        if (event != NULL) {
            return event;
        }
    }
    event = EventTrainerEye_CheckAll(field);
    if (event != NULL) {
        *scriptCalled = TRUE;
        return event;
    }
    if (wk.walking) {
        EncounterSystem_Update(Field_GetEncounterSystem(field), wk.stepped, wk.verticalOnly);
    }
    if (wk.stepped) {
        GameData_UpdateGlobalStepCounter(wk.gameData);
    }
    if (wk.stepped) {
        GameData_UpdateUserStepCounter(wk.gameData);
    }
    if (wk.stepped) {
        event = CheckNoneDirectionTriggerScriptEvent(&wk);
        if (event != NULL) {
            *scriptCalled = TRUE;
            return event;
        }
        event = CheckWarpMapChangeEvent(&wk, field, wk.pos);
        if (event != NULL) {
            return event;
        }
        event = CheckExternalPushMoveEvents(&wk, field);
        if (event != NULL) {
            return event;
        }
    }
    event = CheckPerStepEvents(&wk, field, NULL);
    if (event != NULL) {
        return event;
    }
    if (wk.walking) {
        event = CheckMoveDirectionChangeTriggerScriptEvent(&wk);
        if (event != NULL) {
            return event;
        }
    }
    event = CheckDirectionChangeTriggerScriptEvent(&wk);
    if (event != NULL) {
        return event;
    }
    event = CheckCallRandomEncounter(&wk, gsys, field);
    if (event != NULL) {
        return event;
    }
    {
        u32 contactFlags = 0;

        if (EventWork_FlagGet(GameData_GetEventWork(wk.gameData), EVENT_FLAG_0x0964) == TRUE) {
            contactFlags |= OBJ_CONTACT_STRENGTH;
        }
        event = FieldPlayer_CheckObjContactEvent(wk.player, wk.pressed, wk.held, contactFlags);
        if (event != NULL) {
            return event;
        }
    }
    if (wk.aPressed) {
        u16 faceDirection = FieldPlayer_GetFaceDirection(wk.player);
        VecFx32 pos;
        FieldActor *actor;
        u16 diveZoneId;
        u16 scrId;

        FieldPlayer_GetWPosition(wk.player, &pos);
        ExpandVecInGridDirection(faceDirection, &pos, GRID_SIZE);
        actor = FindActorForInteraction(&wk, field);
        if (actor != NULL) {
            u32 actorScriptId = FieldActor_GetSCRID(actor);

            if (FieldScript_CheckSCRID(actorScriptId) == TRUE) {
                FieldActor *playerActor = FieldPlayer_GetActor(wk.player);

                FieldPlayer_ForceBrake(wk.player);
                *scriptCalled = TRUE;
                return CreatePlayerXActorScriptCall(gsys, field, actorScriptId, playerActor, actor, wk.heapId);
            }
        }
        scrId = CheckProxyEntityEventGrid(wk.eventData, GameData_GetEventWork(wk.gameData), &pos, faceDirection);
        if (scrId != SCRID_NONE) {
            return EventScriptCall_Create(gsys, scrId, NULL, wk.heapId);
        }
        scrId = CheckFieldEnvInteraction(&wk, field);
        if (scrId != SCRID_NONE) {
            return EventScriptCall_Create(gsys, scrId, NULL, wk.heapId);
        }
        if (GetAbyssalRuinsDiveZoneID(field, &diveZoneId) == TRUE) {
            return EventScriptCall_Create(gsys, SCRID_DIVE, NULL, wk.heapId);
        }
        if (IsZoneAbyssalRuinsInside(wk.zoneId)) {
            scrId = GetSCRIDOfCollidingTriggerAtLocation(wk.eventData, GameData_GetEventWork(wk.gameData), &pos);
            if (scrId != SCRID_NONE) {
                return EventScriptCall_Create(gsys, scrId, NULL, wk.heapId);
            }
        }
    }
    if (wk.observeStatus == PLAYER_OBSERVE_END || wk.observeStatus == PLAYER_OBSERVE_NONE) {
        event = CheckSurfExitEvent(&wk, gsys, field);
        if (event != NULL) {
            return event;
        }
    }
    if (wk.directionHeld) {
        event = CheckWallWarpEvent(&wk, gsys, field);
        if (event != NULL) {
            return event;
        }
        event = CheckAutoTileEvents(&wk, gsys, field);
        if (event != NULL) {
            return event;
        }
    }
    if (wk.yPressed && !IsZoneBlackTowerOrWhiteTreehollow(wk.zoneId) && GFL_WipeIsFinished()) {
        FieldSubscreen *subscreen = Field_GetSubscreen(field);

        if (IsExistAnyYShortcut(gsys) && FieldSubscreen_IsReady(subscreen)) {
            event = CallYButtonShortcutMenu(gsys, field, wk.heapId);
            if (event != NULL) {
                return event;
            }
        }
    }
    if (GSYS_IsNetErrorPending(gsys) == TRUE && GFL_WipeIsFinished() && wk.canActor) {
        return EventCommError_Create(gsys, field);
    }
    if (wk.xPressed && GFL_WipeIsFinished()) {
        if (FieldSubscreen_GetScreenID(Field_GetSubscreen(field)) == FIELD_SUBSCREEN_ID_DOWSING) {
            return NULL;
        }
        *menuOpened = TRUE;
        return EventFieldMenu_Create(gsys, field, wk.heapId);
    }
    if (GFL_WipeIsFinished()) {
        event = FieldSubscreen_CheckGameEvents(Field_GetSubscreen(field), wk.idle);
        if (event != NULL) {
            return event;
        }
    }
    if (wk.idle && GFL_WipeIsFinished()) {
        event = CheckFunfestMissionEvent(gsys, field);
        if (event != NULL) {
            return event;
        }
        event = CheckPassPowerDepletedEvent(gsys);
        if (event != NULL) {
            return event;
        }
    }
    event = CheckEntralinkForestFirstWarpEvent(field, gsys, wk.player);
    if (event != NULL) {
        return event;
    }
    return NULL;
}

GameEvent *FieldEventProvider_Grid(GameSystem *gsys, void *data) {
    BOOL scriptCalled;
    BOOL menuOpened;
    Field *field = GSYS_GetField(gsys);
    EncountSystem *encounter = Field_GetEncounterSystem(field);
    GameEvent *event;

    EncounterSystem_CancelPhenomenonIfActorHit(encounter);
    event = FieldEventProvider_Grid_CheckForEvent(gsys, data, &scriptCalled, &menuOpened);
    if (event != NULL) {
        CasteliaRush *rush;

        if (scriptCalled) {
            EncounterSystem_CancelPhenomenon(encounter);
        }
        PlaceName_Cancel(Field_GetPlaceName(field));
        FieldPlayer_InterruptCatwalkBalance(Field_GetPlayer(field), menuOpened);
        FieldPlayer_StopGridForcedMove(Field_GetPlayer(field));
        rush = Field_GetCasteliaRush(field);
        if (rush != NULL) {
            CasteliaRush_ClearBalloons(rush);
        }
        StopXtransceiverRinging(gsys, field);
    }
    return event;
}

GameEvent *FieldEventProvider_UnionRoom(GameSystem *gsys, void *data) {
    Field *field = data;
    FieldInteractWork wk;
    GameCommSys *commSystem = GSYS_GetGameCommSystem(gsys);
    UnionSystem *unisys = GameCommSystem_GetWork(commSystem);
    GameEvent *event;

    FieldEventProvider_InitCheckData(&wk, gsys, field);
    if (unisys == NULL) {
        if (GFL_NetErrCheck()) {
            if (GFL_WipeIsFinished()) {
                return EventCommError_Create(gsys, field);
            }
            return NULL;
        }
        return EventMapChangeUnionRoomExit_Create(gsys, field);
    }
    if (UnionMain_GetAtCounter(unisys) == TRUE) {
        if (UnionMain_GetExiting(unisys) == 0) {
            GameCommSystem_ExitRequest(commSystem);
        }
        return NULL;
    }
    if (wk.stepped) {
        event = CheckTriggerScriptEvent(&wk, PLAYER_DIRECTION_NONE);
        if (event != NULL) {
            return event;
        }
    }
    event = UnionOneself_CreateCommandEvent(gsys, field);
    if (event != NULL) {
        return event;
    }
    if (wk.aPressed) {
        event = UnionOneself_ReturnFalse(gsys, field);
        if (event != NULL) {
            return event;
        }
    }
    if (wk.aPressed && UnionMain_IsIdle(gsys) == TRUE) {
        FieldActor *actor = FindActorForInteraction(&wk, field);

        if (actor != NULL) {
            u32 scrId = FieldActor_GetSCRID(actor);

            if (FieldScript_CheckSCRID(scrId) == TRUE) {
                FieldActor *playerActor = FieldPlayer_GetActor(wk.player);

                if (!UnionActor_IsId(GetActorUID(actor))) {
                    FieldPlayer_ForceBrake(wk.player);
                    return CreatePlayerXActorScriptCall(gsys, field, scrId, playerActor, actor, wk.heapId);
                }
            }
        }
    }
    if (GSYS_IsNetErrorPending(gsys) == TRUE && GFL_WipeIsFinished()) {
        return EventCommError_Create(gsys, field);
    }
    if (UnionMain_IsIdle(gsys) == FALSE) {
        return NULL;
    }
    if (wk.xPressed && GFL_WipeIsFinished()) {
        return EventFieldMenu_CreateUnionRoom(gsys, field, wk.heapId);
    }
    return NULL;
}

GameEvent *FieldEventProvider_NoGrid(GameSystem *gsys, void *data) {
    GameEvent *event = FieldEventProvider_NoGrid_CheckForEvent(gsys, data);

    if (event != NULL) {
        CasteliaRush *rush;
        Field *field = GSYS_GetField(gsys);

        PlaceName_Cancel(Field_GetPlaceName(field));
        rush = Field_GetCasteliaRush(field);
        if (rush != NULL) {
            CasteliaRush_ClearBalloons(rush);
        }
        StopXtransceiverRinging(gsys, field);
    }
    return event;
}

static GameEvent *FieldEventProvider_NoGrid_CheckForEvent(GameSystem *gsys, Field *field) {
    FieldInteractWork wk;
    RailPosition frontPosition;
    RailPosition stepPosition;
    RailPosition proxyPosition;
    GameEvent *event;
    FieldActor *actor;

    FieldEventProvider_InitCheckData(&wk, gsys, field);
    actor = FieldPlayer_GetActor(wk.player);
    RailActor_GetFrontLocation(actor, &frontPosition);
    event = CheckReserveEventScriptCall(&wk);
    if (event != NULL) {
        return event;
    }
    if (wk.stepped) {
        GameData_UpdateGlobalStepCounter(wk.gameData);
    }
    if (wk.stepped) {
        FieldActor *stepActor = FieldPlayer_GetActor(wk.player);
        EventWork *eventWork = GameData_GetEventWork(wk.gameData);
        u16 scrId;

        GetActorRailPosition(stepActor, &stepPosition);
        scrId = GetTriggerSCRIDAtPositionRail(wk.eventData, eventWork, &stepPosition);
        if (scrId != SCRID_NONE) {
            return EventScriptCall_Create(gsys, scrId, NULL, wk.heapId);
        }
        event = CheckRailWarpMapChangeEvent(&wk, gsys, field);
        if (event != NULL) {
            return event;
        }
        event = CheckPerStepEvents(&wk, field, &stepPosition);
        if (event != NULL) {
            return event;
        }
    }
    event = CheckCallRandomEncounter(&wk, gsys, field);
    if (event != NULL) {
        return event;
    }
    if (wk.aPressed) {
        FieldActor *found = FindActorForInteractionRail(&wk, field);
        EventWork *eventWork;
        u16 faceDirection;
        u16 scrId;

        if (found != NULL) {
            u32 foundScriptId = FieldActor_GetSCRID(found);

            if (FieldScript_CheckSCRID(foundScriptId) == TRUE) {
                FieldActor *playerActor = FieldPlayer_GetActor(wk.player);

                FieldPlayer_ForceBrake(wk.player);
                return CreatePlayerXActorScriptCall(gsys, field, foundScriptId, playerActor, found, wk.heapId);
            }
        }
        eventWork = GameData_GetEventWork(wk.gameData);
        faceDirection = GetActorFaceDirection(actor);
        proxyPosition = frontPosition;
        scrId = CheckProxyEntityEventRail(wk.eventData, eventWork, &proxyPosition, faceDirection);
        if (scrId != SCRID_NONE) {
            return EventScriptCall_Create(gsys, scrId, NULL, wk.heapId);
        }
    }
    if (wk.directionHeld) {
        if (!CanMoveOnRail(Field_GetPlayer(field), &wk)) {
            event = CheckRailWallWarpEvent(&wk, gsys, field, &frontPosition);
            if (event != NULL) {
                return event;
            }
        }
    }
    event = CheckRailDiveEvent(&wk, gsys, field);
    if (event != NULL) {
        return event;
    }
    if (wk.yPressed && GFL_WipeIsFinished()) {
        FieldSubscreen *subscreen = Field_GetSubscreen(field);

        if (IsExistAnyYShortcut(gsys) && FieldSubscreen_IsReady(subscreen)) {
            event = CallYButtonShortcutMenu(gsys, field, wk.heapId);
            if (event != NULL) {
                return event;
            }
        }
    }
    if (GSYS_IsNetErrorPending(gsys) == TRUE && GFL_WipeIsFinished() && wk.canActor) {
        return EventCommError_Create(gsys, field);
    }
    if (wk.xPressed && GFL_WipeIsFinished()) {
        if (FieldSubscreen_GetScreenID(Field_GetSubscreen(field)) == FIELD_SUBSCREEN_ID_DOWSING) {
            return NULL;
        }
        return EventFieldMenu_Create(gsys, field, wk.heapId);
    }
    event = FieldSubscreen_CheckGameEvents(Field_GetSubscreen(field), wk.idle && GFL_WipeIsFinished());
    if (event != NULL) {
        return event;
    }
    if (wk.idle && GFL_WipeIsFinished()) {
        event = CheckFunfestMissionEvent(gsys, field);
        if (event != NULL) {
            return event;
        }
        event = CheckPassPowerDepletedEvent(gsys);
        if (event != NULL) {
            return event;
        }
    }
    return NULL;
}

GameEvent *FieldEventProvider_Hybrid(GameSystem *gsys, void *data) {
    if (Field_GetResolvedControllerTypeID(data) == 0) {
        return FieldEventProvider_Grid(gsys, data);
    }
    return FieldEventProvider_NoGrid(gsys, data);
}

static void FieldEventProvider_InitCheckData(FieldInteractWork *wk, GameSystem *gsys, Field *field) {
    FieldActor *actor;

    MI_CpuFill8(wk, 0, sizeof(FieldInteractWork));
    wk->heapId = Field_GetHeapID(field);
    wk->gsys = gsys;
    wk->gameData = GSYS_GetGameData(gsys);
    wk->eventData = GameData_GetEventData(wk->gameData);
    wk->zoneId = Field_GetPlayerStateZoneID(field);
    wk->pressed = GCTX_HIDGetPressedKeys();
    wk->held = GCTX_HIDGetHeldKeys();
    wk->moveDirection = FieldPlayer_GetMoveDirectionByKey(Field_GetPlayer(field), wk->held);
    wk->field = field;
    wk->player = Field_GetPlayer(field);
    FieldPlayer_UpdateActionStatusObserver(wk->player);
    wk->moveStatus = FieldPlayer_GetMoveStatus(wk->player);
    wk->observeStatus = FieldPlayer_GetMoveObserveStatus(wk->player);
    actor = FieldPlayer_GetActor(wk->player);
    wk->faceDirection = GetActorFaceDirection(actor);
    wk->pos = GetMModelWPositionPtr(actor);
    wk->reserveScript = FieldStatus_GetReserveScript(GameData_GetFieldStatus(wk->gameData));
    wk->tileType = FieldPlayer_GetTileTypeUnder(wk->player);
    if (wk->observeStatus == PLAYER_OBSERVE_END || wk->observeStatus == PLAYER_OBSERVE_NONE) {
        wk->canActor = TRUE;
        wk->aPressed = (wk->pressed & PAD_BUTTON_A) != 0;
        wk->xPressed = (wk->pressed & PAD_BUTTON_X) != 0;
        wk->yPressed = (wk->pressed & PAD_BUTTON_Y) != 0;
        {
            u8 count = 0;

            count += wk->aPressed;
            count += wk->xPressed;
            count += wk->yPressed;
            if (count == 0) {
                wk->idle = TRUE;
            }
        }
    }
    wk->stepped = FALSE;
    wk->verticalOnly = FALSE;
    wk->stepStarted = FALSE;
    if (wk->moveStatus == PLAYER_MOVE_STATUS_MOVE) {
        wk->stepped = wk->observeStatus == PLAYER_OBSERVE_END;
        wk->stepStarted = wk->observeStatus == PLAYER_OBSERVE_START;
    }
    if (FieldPlayer_GetVerticalMoveOnlyFlag(wk->player)) {
        wk->verticalOnly = TRUE;
    }
    wk->walking = wk->observeStatus == PLAYER_OBSERVE_END;
    wk->turning = FALSE;
    if (wk->observeStatus != PLAYER_OBSERVE_END && wk->moveStatus == PLAYER_MOVE_STATUS_TURN) {
        wk->turning = TRUE;
    }
    if ((wk->faceDirection == DIR_UP && (wk->held & PAD_KEY_UP)) ||
        (wk->faceDirection == DIR_DOWN && (wk->held & PAD_KEY_DOWN)) ||
        (wk->faceDirection == DIR_LEFT && (wk->held & PAD_KEY_LEFT)) ||
        (wk->faceDirection == DIR_RIGHT && (wk->held & PAD_KEY_RIGHT))) {
        wk->directionHeld = TRUE;
    } else {
        wk->directionHeld = FALSE;
    }
}

// Stops the Xtransceiver's ringtone, and its ringing on the C-Gear unless a call is starting
static void StopXtransceiverRinging(GameSystem *gsys, Field *field) {
    CGearSw *cgear = FieldSubscreen_GetCGear(Field_GetSubscreen(field));

    if (cgear == NULL) {
        FieldSound_StopRingtone(GameData_GetFieldSoundSystem(GSYS_GetGameData(gsys)));
    } else if (!CGearSw_IsStartingXtransceiver(cgear)) {
        FieldSound_StopRingtone(GameData_GetFieldSoundSystem(GSYS_GetGameData(gsys)));
        CGearSw_StopRinging(cgear);
    }
}

static void GameData_UpdateGlobalStepCounter(GameData *gameData) {
    int steps;

    RecordAddOne(GameData_GetRecords(gameData), 0);
    steps = getCurrentStepTotal(gameData) + 1;
    if (steps > STEP_TOTAL_MAX) {
        steps = 0;
    }
    setCurrentStepTotal(gameData, steps);
}

static void GameData_UpdateUserStepCounter(GameData *gameData) {
    PlayerSave *save = SaveControl_GetPlayerSave(GameData_GetSaveControl(gameData));

    if (PlayerSave_HasStepCounter(save)) {
        PlayerSave_IncrementStepCounter(save);
    }
}

static GameEvent *CheckReserveEventScriptCall(FieldInteractWork *wk) {
    GameEvent *event;

    if (wk->reserveScript != 0) {
        FieldStatus_ReserveScript(GameData_GetFieldStatus(wk->gameData), 0);
        return EventScriptCall_Create(wk->gsys, wk->reserveScript, NULL, wk->heapId);
    }
    event = FieldScript_CheckSceneChangeEvent(wk->gsys, wk->heapId);
    if (event != NULL) {
        return event;
    }
    return NULL;
}

static GameEvent *CheckNoneDirectionTriggerScriptEvent(FieldInteractWork *wk) {
    GameEvent *event = CheckQuicksandEvent(wk);

    if (event == NULL) {
        event = CheckTriggerScriptEvent(wk, PLAYER_DIRECTION_NONE);
    }
    return event;
}

static GameEvent *CheckTriggerScriptEvent(FieldInteractWork *wk, u16 dir) {
    VecFx32 pos;
    Field *field = GSYS_GetField(wk->gsys);
    EventWork *eventWork = GameData_GetEventWork(wk->gameData);
    u16 scrId;

    FieldPlayer_GetWPosition(wk->player, &pos);
    if (MapTile_IsQuicksand(GetTileClass(GetTileTypeAtPosition(Field_GetG3DMapper(field), &pos))) == TRUE) {
        return NULL;
    }
    scrId = GetTriggerSCRIDAtPositionGrid(wk->eventData, eventWork, &pos, dir);
    if (scrId != SCRID_NONE) {
        return EventScriptCall_Create(wk->gsys, scrId, NULL, wk->heapId);
    }
    return NULL;
}

static GameEvent *CheckMoveDirectionChangeTriggerScriptEvent(FieldInteractWork *wk) {
    GameEvent *event = CheckTriggerScriptEvent(wk, wk->faceDirection);
    u16 dir;

    if (event != NULL) {
        return event;
    }
    dir = FieldPlayer_GetMoveDirectionByKey(wk->player, wk->held);
    if (dir == PLAYER_DIRECTION_NONE || dir == wk->faceDirection) {
        return NULL;
    }
    event = CheckTriggerScriptEvent(wk, dir);
    if (event != NULL) {
        return event;
    }
    return NULL;
}

static GameEvent *CheckDirectionChangeTriggerScriptEvent(FieldInteractWork *wk) {
    u32 observeStatus = wk->observeStatus;
    u16 dir = PLAYER_DIRECTION_NONE;

    if (wk->held & PAD_KEY_UP) {
        dir = DIR_UP;
    } else if (wk->held & PAD_KEY_DOWN) {
        dir = DIR_DOWN;
    } else if (wk->held & PAD_KEY_LEFT) {
        dir = DIR_LEFT;
    } else if (wk->held & PAD_KEY_RIGHT) {
        dir = DIR_RIGHT;
    }
    if (dir == wk->faceDirection) {
        return NULL;
    }
    if (dir == PLAYER_DIRECTION_NONE) {
        return NULL;
    }
    return (observeStatus == PLAYER_OBSERVE_START || observeStatus == PLAYER_OBSERVE_MOVING)
               ? NULL
               : CheckTriggerScriptEvent(wk, dir);
}

static GameEvent *CheckQuicksandEvent(FieldInteractWork *wk) {
    VecFx32 pos;
    Field *field = GSYS_GetField(wk->gsys);
    FieldPlayer *player = Field_GetPlayer(field);
    ZoneTrigger *trigger;
    u32 exState;
    u16 actionCommand;
    u32 centerX;
    u32 centerZ;
    ZoneTriggerGridPosition *grid;

    FieldPlayer_GetWPosition(player, &pos);
    if (MapTile_IsQuicksand(GetTileClass(GetTileTypeAtPosition(Field_GetG3DMapper(field), &pos))) != TRUE) {
        return NULL;
    }
    trigger = FindQuicksandTrigger(wk->eventData, GameData_GetEventWork(wk->gameData), &pos, PLAYER_DIRECTION_NONE);
    if (trigger == NULL) {
        return NULL;
    }
    if (trigger->isRail) {
        return NULL;
    }
    grid = &trigger->pos.grid;
    centerZ = grid->z + grid->height / 2;
    centerX = grid->x + grid->width / 2;
    if (centerX == (pos.x >> FX32_SHIFT) / GRID_UNITS && centerZ == (pos.z >> FX32_SHIFT) / GRID_UNITS) {
        return EventScriptCall_Create(wk->gsys, trigger->scrId, NULL, wk->heapId);
    }
    exState = FieldPlayer_GetExState(player);
    actionCommand = FieldActor_GetActionCommand(FieldPlayer_GetActor(player));
    if (exState != FIELD_PLAYER_EXSTATE_NONE || actionCommand == ACTION_COMMAND_DASH + DIR_UP ||
        actionCommand == ACTION_COMMAND_DASH + DIR_DOWN || actionCommand == ACTION_COMMAND_DASH + DIR_LEFT ||
        actionCommand == ACTION_COMMAND_DASH + DIR_RIGHT || actionCommand == ACTION_COMMAND_DASH_UPHILL + DIR_UP ||
        actionCommand == ACTION_COMMAND_DASH_UPHILL + DIR_DOWN ||
        actionCommand == ACTION_COMMAND_DASH_UPHILL + DIR_LEFT ||
        actionCommand == ACTION_COMMAND_DASH_UPHILL + DIR_RIGHT) {
        return EventScriptCall_Create(wk->gsys, trigger->scrId, NULL, wk->heapId);
    }
    return NULL;
}

static GameEvent *CheckPerStepEvents(FieldInteractWork *wk, Field *field, RailPosition *railPosition) {
    GameEvent *event;
    GameSystem *gsys;
    GameData *gameData;

    // The original reads the heap and drops it
    Field_GetHeapID(field);
    gsys = Field_GetGameSystem(field);
    gameData = GSYS_GetGameData(gsys);
    if (wk->stepStarted && GameData_CheckPairFlag(gameData)) {
        updateFollowerModel(gameData);
    }
    if (wk->stepped || wk->verticalOnly) {
        FesGimmick *gimmick;

        event = CheckPhenomenonEvent(field, gsys, gameData);
        if (event != NULL) {
            return event;
        }
        gimmick = Field_GetFunfestGimmick(field);
        if (railPosition != NULL) {
            event = FunfestGimmick_CheckEventRail(gimmick, railPosition);
        } else {
            event = FunfestGimmick_CheckEventGrid(gimmick, wk->pos);
        }
        if (event != NULL) {
            return event;
        }
    }
    if (!wk->stepped) {
        return NULL;
    }
    UpdatePerStepHappiness(wk->gameData, field);
    event = UpdateAbyssalRuinsSteps(gsys, field, wk->zoneId);
    if (event != NULL) {
        return event;
    }
    event = CheckEggHatchEvent(wk, field, gsys, gameData);
    if (event != NULL) {
        return event;
    }
    event = CheckRepelEvent(field, gsys, gameData);
    if (event != NULL) {
        return event;
    }
    hollowSet(gameData);
    return NULL;
}

// Flame Body and Magma Armor hatch eggs twice as fast
static u32 PokemonParty_UtilGetEggHatchSpeed(PokeParty *party) {
    int count = PokemonParty_GetPkmCount(party);
    int i;

    for (i = 0; i < count; i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);
        int ability = PokemonParty_GetParam(pkm, PKM_PARAM_ABILITY, NULL);

        if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == FALSE &&
            (ability == ABILITY_FLAME_BODY || ability == ABILITY_MAGMA_ARMOR)) {
            return 2;
        }
    }
    return 1;
}

// An egg's cycles to hatch are its friendship
static void PokemonParty_UtilUpdateHatchSteps(PokeParty *party) {
    int count = PokemonParty_GetPkmCount(party);
    u32 speed = PokemonParty_UtilGetEggHatchSpeed(party);
    int i;

    for (i = 0; i < count; i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);
        int isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
        u32 cycles = PokemonParty_GetParam(pkm, PKM_PARAM_HAPPINESS, NULL);

        if (isEgg == TRUE) {
            u32 remaining = 0;

            if (cycles >= speed) {
                remaining = cycles - speed;
            }
            PokemonParty_SetParam(pkm, PKM_PARAM_HAPPINESS, remaining);
        }
    }
}

static void GameData_UpdateEggCycles(GameData *gameData, PokeParty *party) {
    u32 substeps;
    PlayerSave *save = SaveControl_GetPlayerSave(GameData_GetSaveControl(gameData));

    PlayerSave_GetEggCycleSubsteps(save, &substeps);
    substeps += PassPower_ApplyHatch(EGG_STEP_SUBSTEPS);
    if (substeps > EGG_CYCLE_SUBSTEPS) {
        PokemonParty_UtilUpdateHatchSteps(party);
        substeps = 0;
    }
    PlayerSave_SetEggCycleSubsteps(save, substeps);
}

static BOOL isEggReadyToHatch(PokeParty *party) {
    int count = PokemonParty_GetPkmCount(party);
    int i;

    for (i = 0; i < count; i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);
        int isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
        int cycles = PokemonParty_GetParam(pkm, PKM_PARAM_HAPPINESS, NULL);

        if (isEgg == TRUE && cycles == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

static GameEvent *CheckEggHatchEvent(FieldInteractWork *wk, Field *field, GameSystem *gsys, GameData *gameData) {
    HeapID heapId = Field_GetHeapID(field);
    PokeParty *party = GameData_GetParty(gameData);

    DayCare_Update(Field_GetDayCare(field));
    GameData_UpdateEggCycles(gameData, party);
    if (isEggReadyToHatch(party)) {
        return EventScriptCall_Create(gsys, SCRID_EGG_HATCH, NULL, heapId);
    }
    return NULL;
}

static void UpdatePerStepHappiness(GameData *gameData, Field *field) {
    PlayerSave *save = SaveControl_GetPlayerSave(GameData_GetSaveControl(gameData));
    BOOL reset = FALSE;
    u16 steps = PlayerSave_GetHappinesStepCounter(save) + 1;

    if (steps >= HAPPINESS_STEPS) {
        steps = 0;
        reset = TRUE;
    }
    PlayerSave_SetHappinessStepCounter(save, steps);
    if (reset) {
        PokeParty *party = GameData_GetParty(gameData);
        u16 zoneId = Field_GetPlayerStateZoneID(field);
        HeapID heapId = Field_GetHeapID(field);
        int count = PokemonParty_GetPkmCount(party);
        int i;

        for (i = 0; i < count; i++) {
            happinessAdd(PokemonParty_GetPkm(party, i), zoneId, heapId);
        }
    }
}

static GameEvent *UpdateAbyssalRuinsSteps(GameSystem *gsys, Field *field, u16 zoneId) {
    PlayerSave *save = SaveControl_GetPlayerSave(GameData_GetSaveControl(GSYS_GetGameData(gsys)));
    GameEvent *event = NULL;

    if (IsZoneAbyssalRuinsInside(zoneId)) {
        event = CheckAbyssalRuinsStepEvent(gsys, field);
        PlayerSave_SetAbyssalRuinsStepCounter(save, PlayerSave_GetAbyssalRuinsStepCounter(save) + 1);
    }
    return event;
}

static GameEvent *CheckRepelEvent(Field *field, GameSystem *gsys, GameData *gameData) {
    EncountSave *save = SaveControl_GetEncounterSave(GameData_GetSaveControl(gameData));
    u8 wornOff = EncounterSave_DecrementRepelSteps(save);

    if (wornOff) {
        u16 item = EncounterSave_GetUsedRepelItemID(save);
        BagSave *bag = GameData_GetBag(gameData);

        if (BagSave_GetItemCountByID(bag, item, Field_GetHeapID(field)) != 0) {
            return EventScriptCall_Create(gsys, SCRID_REPEL_ANOTHER, NULL, Field_GetHeapID(field));
        }
        return EventScriptCall_Create(gsys, SCRID_REPEL_WORN_OFF, NULL, Field_GetHeapID(field));
    }
    return NULL;
}

// Every HIDDEN_HOLLOW_STEPS steps, each empty Hidden Grotto may fill
static void hollowSet(GameData *gameData) {
    SaveControl *saveControl = GameData_GetSaveControl(gameData);
    int steps = getCurrentStepTotal(gameData);
    RivalDataSave *rivalData = getHollow_RivalData(saveControl);
    int i;

    if (steps % HIDDEN_HOLLOW_STEPS == 0) {
        for (i = 0; i < HIDDEN_HOLLOW_COUNT; i++) {
            if (!isHollowFilled(rivalData, i)) {
                u32 chance = PassPower_ApplyGrotto(HIDDEN_HOLLOW_CHANCE);

                if (GFL_RandomLC(100) < chance) {
                    generateHollow(rivalData, i);
                }
            }
        }
    }
}

static GameEvent *CheckPhenomenonEvent(Field *field, GameSystem *gsys, GameData *gameData) {
    EncountSystem *system;
    GameEvent *event;

    // The original reads the save and drops it
    GameData_GetSaveControl(gameData);
    system = Field_GetEncounterSystem(field);
    event = CreateRandomPhenomenonEvent(system);
    if (event != NULL) {
        return event;
    }
    UpdatePhenomenon(system);
    return NULL;
}

// The script that says a pass power has run out
static GameEvent *CheckPassPowerDepletedEvent(GameSystem *gsys) {
    if (PassPower_GetDepletedID() == PASS_POWER_NONE) {
        return NULL;
    }
    return GameEvent_CreateOverlayDelegate(gsys, OVERLAY_FIELD_PASS_POWER, EventPassPowerDepleted_Create, NULL);
}

// The Funfest mission's events: its start, and its end once it is cleared or out of time
static GameEvent *CheckFunfestMissionEvent(GameSystem *gsys, Field *field) {
    LinkFestival *festival = GSYS_GetLinkFestival(gsys);

    if (!isFunfestMissionAvailable(GetFunfestMissionCfg(festival))) {
        return NULL;
    }
    if (GSYS_IsCGearOn(gsys) == 0) {
        return GameEvent_CreateOverlayDelegate(gsys, OVERLAY_FUNFEST_MISSION, EventFunfestMissionDisconnect_Create,
                                               field);
    }
    if (LinkFestival_IsMissionOver(festival)) {
        return GameEvent_CreateOverlayDelegate(gsys, OVERLAY_FUNFEST_MISSION, EventFunfestMissionMenu_Create, field);
    }
    return NULL;
}

static GameEvent *CheckWarpMapChangeEvent(FieldInteractWork *wk, Field *field, VecFx32 *pos) {
    ZoneWarp *warp;
    u32 warpId = GetWarpForWalkIn(wk, pos);

    if (warpId == WARP_ID_NONE) {
        return NULL;
    }
    warp = GetZoneWarpByID(wk->eventData, warpId);
    if (IsWarpZoneOrWarpID0xFFFF(warp) == TRUE || !IsStepOnWarp(warp)) {
        return NULL;
    }
    RememberOutboundWarp(wk, warpId, pos);
    return CreateWarpMapChangeEvent(wk, field, warpId, pos);
}

static GameEvent *CheckExternalPushMoveEvents(FieldInteractWork *wk, Field *field) {
    VecFx32 pos;
    u16 tileClass;

    FieldPlayer_GetWPosition(wk->player, &pos);
    tileClass = GetTileClass(GetTileTypeAtPosition(Field_GetG3DMapper(field), &pos));
    if (IsTileSlopeSlip(tileClass)) {
        return EventSlopeSlip_Create(NULL, wk->gsys, field);
    }
    if (IsTileWaterCurrent(tileClass)) {
        return EventWaterCurrentMove_Create(NULL, wk->gsys, field);
    }
    return NULL;
}

static GameEvent *CreateWarpMapChangeEvent(FieldInteractWork *wk, Field *field, u32 warpId, VecFx32 *pos) {
    ZoneWarp *warp = GetZoneWarpByID(wk->eventData, warpId);
    u16 positionWeightBits;

    if (pos != NULL) {
        positionWeightBits = ZoneWarp_CalculationPositionWeightBitsGrid(warp, pos);
    } else {
        positionWeightBits = 0;
    }
    return EventMapChangeWarp_CreateFromEntity(wk->gsys, field, warp, positionWeightBits);
}

// Remembers the warp that the player leaves by
static void RememberOutboundWarp(FieldInteractWork *wk, u32 warpId, VecFx32 *pos) {
    ZoneSpawnInfo spawn;

    SetupZoneWarpArrivalGrid(&spawn, Field_GetPlayerStateZoneID(wk->field), warpId, 0, 0, pos->x, pos->y, pos->z);
    SetGameDataOutboundWarpRememberInfo(wk->gameData, &spawn);
}

static u32 GetWarpForWalkIn(FieldInteractWork *wk, VecFx32 *pos) {
    u32 warpId = GetWarpAtPosition(wk->eventData, pos);
    ZoneWarp *warp;

    if (warpId == WARP_ID_NONE) {
        return WARP_ID_NONE;
    }
    warp = GetZoneWarpByID(wk->eventData, warpId);
    if (!IsStepOnWarp(warp) && !CheckWarpDirectionMatch2(warp, wk->faceDirection)) {
        return WARP_ID_NONE;
    }
    return warpId;
}

static void FieldInteractWork_CalculationPlayerFrontPosition(FieldInteractWork *wk, VecFx32 *out) {
    *out = *wk->pos;
    switch (wk->faceDirection) {
    case DIR_UP:
        out->z -= GRID_SIZE;
        break;
    case DIR_DOWN:
        out->z += GRID_SIZE;
        break;
    case DIR_LEFT:
        out->x -= GRID_SIZE;
        break;
    case DIR_RIGHT:
        out->x += GRID_SIZE;
        break;
    }
}

// Whether the warp is taken by stepping on it, whatever the direction
static BOOL IsStepOnWarp(ZoneWarp *warp) {
    u32 type = GetWarpTransitionType(warp);

    return type == WARP_TRANSITION_NONE || type == WARP_TRANSITION_WARP_PAD || type == WARP_TRANSITION_GATE;
}

static BOOL CheckWarpDirectionMatch2(const ZoneWarp *warp, u16 dir) {
    return CheckWarpDirectionMatch(warp, dir);
}

// The warp of a wall that the player walks into: the mat under the player, or the warp in front
static GameEvent *CheckWallWarpEvent(FieldInteractWork *wk, GameSystem *gsys, Field *field) {
    VecFx32 front;
    u32 warpId;
    ZoneWarp *warp;

    FieldInteractWork_CalculationPlayerFrontPosition(wk, &front);
    if (!(GetTileFlags(GetTileTypeAtPosition(Field_GetG3DMapper(field), &front)) & TILE_FLAG_COLLISION)) {
        return NULL;
    }
    warpId = GetWarpForWalkIn(wk, wk->pos);
    if (warpId != WARP_ID_NONE) {
        warp = GetZoneWarpByID(wk->eventData, warpId);
        if (!IsWarpZoneOrWarpID0xFFFF(warp) && GetWarpTransitionType(warp) == WARP_TRANSITION_MAT) {
            RememberOutboundWarp(wk, warpId, wk->pos);
            return CreateWarpMapChangeEvent(wk, field, warpId, wk->pos);
        }
    }
    warpId = GetWarpForWalkIn(wk, &front);
    if (warpId != WARP_ID_NONE) {
        if (!IsWarpZoneOrWarpID0xFFFF(GetZoneWarpByID(wk->eventData, warpId))) {
            RememberOutboundWarp(wk, warpId, wk->pos);
            return CreateWarpMapChangeEvent(wk, field, warpId, &front);
        }
    }
    return NULL;
}

static GameEvent *CheckAutoTileEvents(FieldInteractWork *wk, GameSystem *gsys, Field *field) {
    u32 tileType;
    fx32 height;
    VecFx32 front;
    VecFx32 above;

    FieldInteractWork_CalculationPlayerFrontPosition(wk, &front);
    if (Field_CheckGimmickID(field, GIMMICK_DRIFTVEIL_GYM)) {
        return DriftveilGym_CheckPadEvent(gsys);
    }
    if (Field_CheckGimmickID(field, GIMMICK_CHARGESTONE_CAVE)) {
        return GimmickD06_CheckPush(field, wk->faceDirection);
    }
    tileType = GetTileTypeAtPosition(Field_GetG3DMapper(field), &front);
    if (!(GetTileFlags(tileType) & TILE_FLAG_COLLISION)) {
        return NULL;
    }
    if (FieldPlayer_GetExState(wk->player) == FIELD_PLAYER_EXSTATE_SURF &&
        GameData_FindPartyPkmByMove(wk->gameData, MOVE_WATERFALL) != PARTY_SIZE &&
        IsTileWaterfall(GetTileClass(tileType)) == TRUE) {
        FieldActor *actor;

        above = front;
        actor = FieldPlayer_GetActor(wk->player);
        ExpandVecInGridDirection(wk->faceDirection, &above, GRID_SIZE);
        if (GetHeightFromMap(actor, &above, &height) == TRUE && front.y > height) {
            return EventScriptCall_Create(wk->gsys, SCRID_WATERFALL_CLIMB, NULL, wk->heapId);
        }
    }
    if (GetWarpForWalkIn(wk, &front) == WARP_ID_NONE) {
        if (Field_CheckGimmickID(field, GIMMICK_CASTELIA_GYM)) {
            return GymInsect_CheckRide(gsys, wk->faceDirection);
        }
        if (Field_CheckGimmickID(field, GIMMICK_HUMILAU_GYM)) {
            return GymHumilau_CheckRide(gsys);
        }
        if (Field_CheckGimmickID(field, GIMMICK_ROLLER_COASTER)) {
            return RollerCoaster_CheckRide(gsys);
        }
    }
    return NULL;
}

// The warp under the player on a rail
static GameEvent *CheckRailWarpMapChangeEvent(FieldInteractWork *wk, GameSystem *gsys, Field *field) {
    RailPosition pos;
    u32 warpId;
    ZoneWarp *warp;

    GetActorRailPosition(FieldPlayer_GetActor(Field_GetPlayer(field)), &pos);
    warpId = GetWarpIDByPlayerPositionRail(wk->eventData, &pos);
    if (warpId == WARP_ID_NONE) {
        return NULL;
    }
    warp = GetZoneWarpByID(wk->eventData, warpId);
    if (IsWarpZoneOrWarpID0xFFFF(warp) == TRUE || !IsStepOnWarp(warp)) {
        return NULL;
    }
    RememberOutboundWarpRail(wk, warpId, &pos);
    return CreateWarpMapChangeEventRail(wk, field, warpId, &pos);
}

// The warp that the player walks into on a rail: the mat under the player, or the warp in front
static GameEvent *CheckRailWallWarpEvent(FieldInteractWork *wk, GameSystem *gsys, Field *field, RailPosition *front) {
    RailPosition pos;
    u32 warpId;
    ZoneWarp *warp;

    GetActorRailPosition(FieldPlayer_GetActor(Field_GetPlayer(field)), &pos);
    warpId = GetWarpIDByPlayerPositionRail(wk->eventData, &pos);
    if (warpId != WARP_ID_NONE) {
        warp = GetZoneWarpByID(wk->eventData, warpId);
        if (!IsWarpZoneOrWarpID0xFFFF(warp) && CheckWarpDirectionMatch2(warp, wk->faceDirection) &&
            GetWarpTransitionType(warp) == WARP_TRANSITION_MAT) {
            RememberOutboundWarpRail(wk, warpId, &pos);
            return CreateWarpMapChangeEventRail(wk, field, warpId, &pos);
        }
    }
    warpId = GetWarpIDByPlayerPositionRail(wk->eventData, front);
    if (warpId == WARP_ID_NONE) {
        return NULL;
    }
    warp = GetZoneWarpByID(wk->eventData, warpId);
    if (!IsWarpZoneOrWarpID0xFFFF(warp) && CheckWarpDirectionMatch2(warp, wk->faceDirection)) {
        // Unlike the grid's twin, which enters the warp in front at the front position, this enters it at the
        // player's own
        RememberOutboundWarpRail(wk, warpId, &pos);
        return CreateWarpMapChangeEventRail(wk, field, warpId, &pos);
    }
    return NULL;
}

static GameEvent *CheckCallRandomEncounter(FieldInteractWork *wk, GameSystem *gsys, Field *field) {
    EncountSystem *encounter = Field_GetEncounterSystem(field);

    if (wk->walking) {
        return EventWildBattleCall_CreateRandom(encounter, ENCOUNTER_MODE_NORMAL);
    }
    return NULL;
}

// The dive that the player starts by walking down off a rail's edge into deep water
static GameEvent *CheckRailDiveEvent(FieldInteractWork *wk, GameSystem *gsys, Field *field) {
    FieldPlayer *player = Field_GetPlayer(field);
    FieldActor *actor = FieldPlayer_GetActor(player);
    u16 dir = FieldPlayer_GetMoveDirectionByKey(player, wk->held);

    if (dir == DIR_DOWN && (wk->observeStatus == PLAYER_OBSERVE_NONE || wk->observeStatus == PLAYER_OBSERVE_END)) {
        if (FieldRailTilemap_IsSignBoard(GetTileClass(wk->tileType)) &&
            (RailActor_GetHitBitsDirectionNoAttribute(actor, dir) & 3) != 0) {
            return EventRailSlipdown_CreatePlayer(gsys, field, dir);
        }
    }
    return NULL;
}

static void RememberOutboundWarpRail(FieldInteractWork *wk, u32 warpId, RailPosition *pos) {
    ZoneSpawnInfo spawn;

    SetupZoneWarpArrivalRail(&spawn, Field_GetPlayerStateZoneID(wk->field), warpId, 0, 0, pos->componentId,
                             pos->positionFront, pos->positionSide);
    SetGameDataOutboundWarpRememberInfo(wk->gameData, &spawn);
}

static GameEvent *CreateWarpMapChangeEventRail(FieldInteractWork *wk, Field *field, u32 warpId, RailPosition *pos) {
    ZoneWarp *warp = GetZoneWarpByID(wk->eventData, warpId);

    return EventMapChangeWarp_CreateFromEntity(wk->gsys, field, warp,
                                               ZoneWarp_CalculationPositionWeightBitsRail(warp, pos));
}

// Whether the rail lets the player move on in the direction faced
static BOOL CanMoveOnRail(FieldPlayer *player, FieldInteractWork *wk) {
    if ((RailActor_GetHitBitsDirectionNoAttribute(FieldPlayer_GetActor(player), wk->faceDirection) & 3) == 0) {
        return TRUE;
    }
    return FALSE;
}

// The steps of the surf exit: face the shore, jump to it, land and change back, and let the actors move again
enum {
    SURF_EXIT_FACE,
    SURF_EXIT_JUMP,
    SURF_EXIT_LAND,
    SURF_EXIT_END,
};

static GameEventReturnCode EventSurfExit_Callback(GameEvent *event, u32 *state, void *data) {
    SurfExitWork *work = data;
    FieldPlayer *player = Field_GetPlayer(work->field);
    FieldActor *actor;

    // The original reads the player's state and drops it
    FieldPlayer_GetExState(player);
    actor = FieldPlayer_GetActor(player);
    switch (*state) {
    case SURF_EXIT_FACE:
        DisableAllActorsMovement(GetActorMModelSystem(actor));
        CheckSetActorFaceDirection(actor, work->dir);
        (*state)++;
        break;
    case SURF_EXIT_JUMP: {
        u16 actionCommand;

        FieldEffectSurfPokemon_SetFollowMode(FieldPlayer_GetRideEffect(player), SURF_POKEMON_FOLLOW_NONE);
        FieldPlayer_SetSpecialSequence(player, 1);
        FieldPlayer_FinishFormChange(player);
        actionCommand = GetActionCommandForDirection(work->dir, ACTION_COMMAND_JUMP_1);
        if (work->overEdge == TRUE) {
            actionCommand = GetActionCommandForDirection(work->dir, ACTION_COMMAND_JUMP_2);
        }
        FieldActor_SetActionCommand(actor, actionCommand);
        (*state)++;
        break;
    }
    case SURF_EXIT_LAND:
        if (FieldActor_CheckActionCommandEnd(actor) == TRUE) {
            FieldPlayer_ChangeToNormalForm(player);
            (*state)++;
        }
        break;
    case SURF_EXIT_END:
        EnableAllActorsMovement(GetActorMModelSystem(actor));
        FieldPlayer_SetGridHopLanded(player);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static GameEvent *EventSurfExit_Create(FieldInteractWork *wk, GameSystem *gsys, Field *field, u16 dir, BOOL overEdge) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventSurfExit_Callback, sizeof(SurfExitWork));
    SurfExitWork *work = GameEvent_GetData(event);

    work->gsys = gsys;
    work->field = field;
    work->dir = dir;
    work->overEdge = overEdge;
    return event;
}

static GameEvent *CheckSurfExitEvent(FieldInteractWork *wk, GameSystem *gsys, Field *field) {
    FieldPlayer *player = Field_GetPlayer(field);

    if (FieldPlayer_GetExState(player) == FIELD_PLAYER_EXSTATE_SURF) {
        BOOL overEdge;
        FieldG3DMapper *mapper = Field_GetG3DMapper(field);
        u16 dir = FieldPlayer_GetMoveDirectionByKey(wk->player, wk->held);
        u32 steps = 1;

        if (dir != PLAYER_DIRECTION_NONE) {
            VecFx32 pos;
            u32 tileType;
            u32 tileFlags;
            u16 tileClass;

            FieldPlayer_GetWPositionInDirection(player, dir, &pos);
            tileType = GetTileTypeAtPosition(mapper, &pos);
            tileFlags = GetTileFlags(tileType);
            tileClass = GetTileClass(tileType);
            overEdge = FALSE;
            if (MapTile_IsSurfEdge(tileClass) == TRUE) {
                ExpandVecInGridDirection(dir, &pos, GRID_SIZE);
                tileFlags = GetTileFlags(GetTileTypeAtPosition(mapper, &pos));
                overEdge = TRUE;
                steps++;
            }
            if (IsSurfExitPathClear(wk, field, steps) == TRUE && !(tileFlags & TILE_FLAG_COLLISION) &&
                !(tileFlags & TILE_FLAG_WATER)) {
                return EventSurfExit_Create(wk, gsys, field, dir, overEdge);
            }
        }
    }
    return NULL;
}

static FieldActor *FindActorForInteraction(FieldInteractWork *wk, Field *field) {
    FieldActor *actor = FieldPlayer_GetActor(wk->player);
    VecFx32 pos;
    s16 x;
    s16 y;
    s16 z;
    FieldActor *found;

    FieldPlayer_GetGPositionInFront(wk->player, &x, &y, &z);
    VecGPositionToWPosition(x, y, z, &pos);
    if (MapTile_IsReceptionCounter(GetTileClass(GetTileTypeAtPosition(Field_GetG3DMapper(field), &pos))) == TRUE) {
        AdjusGridXZByDirection(GetActorFaceDirection(actor), &x, &z, 1);
    }
    found = FindActorByGPosition(Field_GetActorSystem(field), x, z, GetActorPositionY(actor), GRID_SIZE, FALSE);
    if (found != NULL && IsActorFlag256Clear(found)) {
        return found;
    }
    return NULL;
}

// The actor in front of the player on a rail
static FieldActor *FindActorForInteractionRail(FieldInteractWork *wk, Field *field) {
    RailPosition pos;

    if (RailActor_GetFrontLocation(FieldPlayer_GetActor(wk->player), &pos)) {
        return FindActorByRailPosition(Field_GetActorSystem(field), &pos, FALSE);
    }
    return NULL;
}

// The script of the tile in front of the player, or of the water to surf on or the waterfall
static u16 CheckFieldEnvInteraction(FieldInteractWork *wk, Field *field) {
    u32 under;
    u32 front;
    u16 tileClass;
    u32 i;

    if (GameData_IsForceSeasonSync(wk->gameData) == TRUE) {
        return SCRID_NONE;
    }
    under = FieldPlayer_GetTileTypeUnder(wk->player);
    front = FieldPlayer_GetTileTypeInDirection(wk->player, wk->faceDirection);
    tileClass = GetTileClass(front);
    for (i = 0; i < NELEMS(SPECIAL_TILE_SCRIPTS); i++) {
        if (wk->faceDirection == SPECIAL_TILE_SCRIPTS[i].dir || SPECIAL_TILE_SCRIPTS[i].dir == PLAYER_DIRECTION_NONE) {
            if (SPECIAL_TILE_SCRIPTS[i].check(tileClass)) {
                return SPECIAL_TILE_SCRIPTS[i].scrId;
            }
        }
    }
    if (!IsZoneNormal(wk->zoneId) || GameData_IsForceSeasonSync(wk->gameData) == TRUE) {
        return SCRID_NONE;
    }
    if (CheckSurfHeightAllow(wk->player, wk->faceDirection) &&
        GameData_FindPartyPkmByMove(wk->gameData, MOVE_SURF) != PARTY_SIZE) {
        return SCRID_SURF;
    }
    if (CheckCanInteractWaterfall(wk->player, under, front)) {
        return SCRID_WATERFALL;
    }
    return SCRID_NONE;
}

// The first Pokémon of the party, not an egg, that knows the move, or PARTY_SIZE
static u32 GameData_FindPartyPkmByMove(GameData *gameData, u16 move) {
    int count;
    PokeParty *party;
    int i;

    party = GameData_GetParty(gameData);
    count = PokemonParty_GetPkmCount(party);
    for (i = 0; i < count; i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);

        if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == FALSE &&
            (move == PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1, NULL) ||
             move == PokemonParty_GetParam(pkm, PKM_PARAM_MOVE2, NULL) ||
             move == PokemonParty_GetParam(pkm, PKM_PARAM_MOVE3, NULL) ||
             move == PokemonParty_GetParam(pkm, PKM_PARAM_MOVE4, NULL))) {
            return i;
        }
    }
    return PARTY_SIZE;
}

// The number of the party's Pokémon that can battle
u32 FieldEventProvider_CountAlivePartyMembers(GameSystem *gsys) {
    PokeParty *party = GameData_GetParty(GSYS_GetGameData(gsys));
    int count = PokemonParty_GetPkmCount(party);
    int i = 0;
    u32 result = 0;

    for (; i < count; i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);

        if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == FALSE &&
            PokemonParty_GetParam(pkm, PKM_PARAM_HP, NULL) != 0) {
            result++;
        }
    }
    return result;
}

// Whether no actor stands on the tiles the player would jump over to leave the water
static BOOL IsSurfExitPathClear(FieldInteractWork *wk, Field *field, int steps) {
    FieldActor *actor = FieldPlayer_GetActor(wk->player);
    u16 dir = wk->moveDirection;

    s16 x = GetGPositionX(actor);
    s16 z = GetGPositionZ(actor);
    int i;

    if (steps == 0) {
        steps++;
    }
    for (i = 0; i < steps; i++) {
        x += GetDirectionVectorCompX(dir);
        z += GetDirectionVectorCompZ(dir);
        if (GetFirstActorOnGPosition(Field_GetActorSystem(field), x, z, TRUE) != NULL) {
            return FALSE;
        }
    }
    return TRUE;
}
