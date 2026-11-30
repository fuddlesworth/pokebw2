// The ROM names this file fieldmap.c.
// Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0).
// Additional helper and table names are our descriptive guesses.
#include "types.h"
#include "communication/union/union_effect.h"
#include "communication/union/union_main.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/zones.h"
#include "entralink/entralink_intrude_work.h"
#include "field/actor/actor.h"
#include "field/actor/actor_field_g3d_obj.h"
#include "field/camera/camera.h"
#include "field/camera/camera_scene_area.h"
#include "field/effect/effect.h"
#include "field/effect/effect_encounter_effect.h"
#include "field/effect/effect_go_out_effect.h"
#include "field/effect/effect_particle.h"
#include "field/effect/effect_skill_map_effect.h"
#include "field/effect/effect_vblank_request.h"
#include "field/encounter/encounter.h"
#include "field/event/event_data.h"
#include "field/event/event_day_care.h"
#include "field/event/event_pleasure_boat.h"
#include "field/field_internal.h"
#include "field/field_task.h"
#include "field/join_avenue/join_avenue_map_create.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/map/map_build_model.h"
#include "field/map/map_control_hybrid.h"
#include "field/map/map_controller.h"
#include "field/map/map_expansion_obj.h"
#include "field/map/map_function.h"
#include "field/map/map_g3d_mapper.h"
#include "field/map/map_no_grid_mapper.h"
#include "field/map/map_palace_system.h"
#include "field/map/map_zone_change.h"
#include "field/menu/menu_subscreen.h"
#include "field/player/player.h"
#include "field/player/player_state.h"
#include "field/rail/rail_field_rail.h"
#include "field/script/script.h"
#include "field/script/script_command_leaves.h"
#include "field/script/script_command_medal.h"
#include "field/script/script_plugin.h"
#include "field/weather/weather.h"
#include "field/weather/weather_fog.h"
#include "field/weather/weather_light.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/g3d/g3d_billboard.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_calculation_tool.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_rtc_cache.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_wm_icon.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/mi.h"
#include "system/game/game_data.h"
#include "system/game/game_field_event.h"
#include "system/game/game_main.h"
#include "system/game/game_record.h"
#include "system/game/game_rtc.h"
#include "system/game/game_system.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/join_avenue/join_avenue_work.h"
#include "system/net/net_game_beacon.h"
#include "system/net/net_game_comm.h"
#include "system/player/player_medal_box.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/interactive_sound/interactive_sound_system.h"
#include "system/sound/sound_field_sound.h"
#include "system/sound/sound_system.h"
#include "system/system_link_festival.h"
#include "system/ui/ui_gf_font.h"
#include "system/zone/zone_area_data.h"
#include "system/zone/zone_data.h"
#include "system/zone/zone_field_status.h"
#include "system/zone/zone_season.h"
#include "system/zone/zone_weather.h"
#include "tournament/world_tournament/world_tournament.h"

// What a field routine returns: run on, with the other of its pair next frame; go on to the next routine; or end the
// field
enum {
    FIELD_ROUTINE_CONTINUE,
    FIELD_ROUTINE_NEXT,
    FIELD_ROUTINE_END,
};

// The phases of FieldRoutine_MapLoad, by what they make
enum {
    MAP_LOAD_CAMERA,
    MAP_LOAD_MAPPERS,
    MAP_LOAD_MAP,
    MAP_LOAD_ACTORS,
    MAP_LOAD_PLAYER,
    MAP_LOAD_SUBSCREEN,
    MAP_LOAD_SYSTEMS,
};

// The phases of FieldRoutine_MapSpawnFinish: the map's first frame, then the zone's scripts
enum {
    MAP_SPAWN_FIRST_FRAME,
    MAP_SPAWN_SCRIPTS,
};

static const u8 sResolvedControllerTypes[4] = { FIELD_MAP_CONTROL_TYPE_GRID, FIELD_MAP_CONTROL_TYPE_NO_GRID,
                                                FIELD_MAP_CONTROL_TYPE_HYBRID, FIELD_MAP_CONTROL_TYPE_GRID };

// A kind of map: the setup of its mapper and its controller, whether it takes its chunks from the zone's map matrix,
// and the size of its heap
typedef struct {
    FieldG3DMapperConfig mapperConfig;
    const FieldMapControlVTable *controlVTable;
    BOOL useMapMatrix;
    u32 heapSize;
} FieldMapConfig;

// A step of the field: 0 to run again next frame, 1 to go on to the next routine, 2 when the field ends
typedef u32 (*FieldRoutine)(GameSystem *gsys, Field *field);
typedef void (*FieldRenderFunction)(Field *field);

// The edge colors of the area, loaded from archive 15
static GXRgb g_FieldEdgeColorTable[8];

u32 FieldRoutine_Open(GameSystem *gsys, Field *field);
u32 FieldRoutine_MapLoad(GameSystem *gsys, Field *field);
u32 FieldRoutine_MapSpawnFinish(GameSystem *gsys, Field *field);
u32 FieldRoutine_Run(GameSystem *gsys, Field *field);
u32 FieldRoutine_RunAltFrame(GameSystem *gsys, Field *field);
u32 FieldRoutine_MapUnload(GameSystem *gsys, Field *field);
u32 FieldRoutine_Close(GameSystem *gsys, Field *field);

// clang-format off
static const LightSetup sFieldLights[4] = {
    { 0, { { -0xfff, -0xfff, -0xfff }, 0x7fff } },
    { 1, { { 0xfff, -0xfff, -0xfff }, 0x7fff } },
    { 2, { { -0xfff, -0xfff, -0xfff }, 0x7fff } },
    { 3, { { -0xfff, -0xfff, -0xfff }, 0x7fff } },
};
// clang-format on

static const LightSetupList FIELD_LIGHT_SETUP = { sFieldLights, 4 };

// The tables of one size are declared in this order because MWCC lays out objects of the same size by where each was
// declared: it is one that gives the ROM's .rodata, not the original's, which is unknown
static const FieldRenderFunction FIELD_RENDER_FUNCS_PHASE1[] = {
    FieldRenderPhase1_FieldMap,
    NULL,
    NULL,
};

static const VecFx32 DEFAULT_FIELDCAMERA_TGT = { 0, 0, 0 };

static const FieldRenderFunction FIELD_RENDER_FUNCS_PHASE2[] = {
    FieldRenderPhase2_FieldMap,
    FieldRenderPhase2_FieldEffect,
    FieldRenderPhase2_EncounterEffect,
};

static const VecFx32 DEFAULT_FIELDCAMERA_POSITION = { 0, 0x40000, 0x80000 };

static const GXRgb FIELD_DEFAULT_EDGE_COLOR_TABLE[8] = {
    0x294a, 0x294a, 0x294a, 0x294a, 0x294a, 0x294a, 0x294a, 0x294a
};

static const BGSystemLCDConfig FIELD_LCD_CONFIG = { 1, 0, 0, TRUE };

static const CellActorSystemSetup FIELD_CELL_ACTOR_SETUP = {
    0, 0, 0, 0x200, 4, 0x7c, 4, 0x7c, 0, 0x48, 0x40, 0x40, 0x40, 0x10, 0x10,
};

// clang-format off
static const u32 FIELD_DEFAULT_FOG_TABLE[8] = {
    0x0c080400, 0x1c181410, 0x2c282420, 0x3c383430, 0x4c484440, 0x5c585450, 0x6c686460, 0x7c787470,
};
// clang-format on

static const GXRgb FIELD_STD_PALETTE[16] = { 0x7ffe };

static const BGSystemVRAMConfig FIELD_MAP_VRAM_CONFIG = { 8, 0, 0x80, 0, 0x10, 0, 0x100, 0, 7, 0x40, 0x100010, 0x10 };

static const FieldRoutine FIELD_MAP_ROUTINES[][2] = {
    { FieldRoutine_Open, FieldRoutine_Open },
    { FieldRoutine_MapLoad, FieldRoutine_MapLoad },
    { FieldRoutine_MapSpawnFinish, FieldRoutine_MapSpawnFinish },
    { FieldRoutine_Run, FieldRoutine_RunAltFrame },
    { FieldRoutine_MapUnload, FieldRoutine_MapUnload },
    { FieldRoutine_Close, FieldRoutine_Close },
};

// clang-format off
static const FieldMapConfig MAP_CONFIGS[] = {
    { { 0x200000, 0x400000, 2, 2, 1, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x1b008, 1 }, &FIELD_MAP_CONTROL_GRID, TRUE, 0x136800 },
    { { 0x800000, 0x800000, 2, 3, 0, 8, 2, 3, 1, NULL, FALSE, { 0, 0 }, { 0xffffffff, 0xffffffff }, 0x15004, 1 }, &FIELD_MAP_CONTROL_NO_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 2, 2, 0, 8, 2, 2, 1, NULL, FALSE, { 0, 0 }, { 0xffffffff, 0xffffffff }, 0x15004, 0 }, &FIELD_MAP_CONTROL_NO_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 2, 2, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x15004, 0 }, &FIELD_MAP_CONTROL_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 2, 2, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x15004, 1 }, &FIELD_MAP_CONTROL_GRID, TRUE, 0x136800 },
    { { 0x400000, 0x400000, 1, 1, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x54010, 0 }, &FIELD_MAP_CONTROL_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 1, 1, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x15004, 0 }, &FIELD_MAP_CONTROL_GRID, TRUE, 0x12a000 },
    { { 0x200000, 0x400000, 2, 3, 1, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x15004, 1 }, &FIELD_MAP_CONTROL_NO_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 3, 2, 1, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x15004, 0 }, &FIELD_MAP_CONTROL_NO_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 1, 1, 1, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x15004, 0 }, &FIELD_MAP_CONTROL_GRID, TRUE, 0xaa000 },
    { { 0x200000, 0x400000, 2, 2, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x15004, 0 }, &FIELD_MAP_CONTROL_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 3, 2, 1, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x1b008, 1 }, &FIELD_MAP_CONTROL_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 2, 2, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x15004, 1 }, &FIELD_MAP_CONTROL_NO_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 1, 6, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x15004, 1 }, &FIELD_MAP_CONTROL_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 2, 3, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x15004, 1 }, &FIELD_MAP_CONTROL_HYBRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 1, 1, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x1b008, 0 }, &FIELD_MAP_CONTROL_HYBRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 2, 2, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x1b008, 1 }, &FIELD_MAP_CONTROL_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 5, 1, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x15004, 1 }, &FIELD_MAP_CONTROL_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 3, 2, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x15004, 2 }, &FIELD_MAP_CONTROL_HYBRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 2, 2, 1, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x1b008, 0 }, &FIELD_MAP_CONTROL_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 2, 3, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x15004, 1 }, &FIELD_MAP_CONTROL_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 1, 6, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0xd004, 1 }, &FIELD_MAP_CONTROL_NO_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 2, 3, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0xd534, 1 }, &FIELD_MAP_CONTROL_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 1, 2, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0xa004, 1 }, &FIELD_MAP_CONTROL_HYBRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 3, 2, 1, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0xe004, 1 }, &FIELD_MAP_CONTROL_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 1, 3, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x15004, 1 }, &FIELD_MAP_CONTROL_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 1, 1, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x15004, 1 }, &FIELD_MAP_CONTROL_GRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 2, 2, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0x1b008, 1 }, &FIELD_MAP_CONTROL_HYBRID, TRUE, 0x136800 },
    { { 0x200000, 0x400000, 1, 2, 0, 8, 1, 1, 1, NULL, FALSE, { 0, 0 }, { 0, 2 }, 0xf000, 1 }, &FIELD_MAP_CONTROL_GRID, TRUE, 0x136800 },
};
// clang-format on

Field *Field_Create(GameSystem *gsys, HeapID heapId) {
    Field *field = GFL_HeapAllocate(heapId, sizeof(Field), TRUE, "fieldmap.c", 0x22b);
    u32 season = 0;
    u16 areaId;

    field->heapId = heapId;
    field->routineState = 0;
    field->gameSystem = gsys;
    field->gameData = GSYS_GetGameData(gsys);
    field->zoneId = PlayerState_GetZoneID(GSYS_GetPlayerState(gsys));
    areaId = ZoneData_GetAreaID(field->zoneId);
    if (AreaData_HasSeasons(areaId)) {
        season = GameSystem_GetSeason(gsys);
    } else if (AreaData_IsInfinityDungeon(areaId)) {
        if (!IsZoneFirstBlackTowerOrWhiteTreehollow(PlayerState_GetZoneID(GSYS_GetPlayerState(gsys)))) {
            season = KeyDataSave_GetArea(getKeyDataBlkAddress(GameData_GetSaveControl(field->gameData)));
        }
    } else if (AreaData_IsJoinAvenue(areaId)) {
        season = GameData_GetJoinAvenueSeason(field->gameData);
    } else if (AreaData_IsWorldTournament(areaId)) {
        WorldTournamentSystem **worldTournament = GameData_GetWorldTournamentSystemPtr(field->gameData);

        if (worldTournament != NULL && *worldTournament != NULL) {
            season = GetPWTSeason(*worldTournament);
        }
    }
    field->areaData = AreaData_Create(heapId, areaId, season);
    JoinAvenueWork_UpdateRecords(GameData_GetJoinAvenueWork(field->gameData), GameData_GetSaveControl(field->gameData));
    field->controlVTable = GetZoneFieldMapControlVTable(field->zoneId);
    return field;
}

void Field_Free(Field *field) {
    GameSystem *gsys = field->gameSystem;

    AreaData_Free(field->areaData);
    GFL_HeapFree(field);
    GSYS_SetField(gsys, NULL);
    WmIcon_SetPosition(0, 0);
}

u32 FieldRoutine_Open(GameSystem *gsys, Field *field) {
    HeapID heapId = field->heapId;

    GFL_BGSystemSetVRAMBanks(&FIELD_MAP_VRAM_CONFIG);
    FieldG2D_Init(field);
    CellActorSystem_Create(&FIELD_CELL_ACTOR_SETUP, &FIELD_MAP_VRAM_CONFIG, HEAPID_FIELD_CELL_ACTOR);
    GFL_BGSystemSetBGEnabledA(0x10, TRUE);
    GFL_BGSystemSetBGEnabledB(0x10, TRUE);
    BmpWindow_InitAllocator(heapId);
    GFL_TextRndInitColorIndexLUT();
    GFL_G3DSystemCreate(0, 3, 0, 1, FX32_ONE, field->heapId, FieldG3D_InitCallback);
    FieldG3D_Init(field);
    field->g3DMapper = FieldG3DMapper_Create(field->heapId, GameData_GetSeason(field->gameData));
    field->asyncActorMatLoadTCB = GFL_VBlankTCBAdd(FieldActorSystem_AsyncMatLoadTCBFunction, field, 0);
    field->tcbManagerHeap =
        GFL_HeapAllocate(heapId, GFL_TCBManagerCalculationAllocSize(0x20), FALSE, "fieldmap.c", 0x2bf);
    field->tcbManager = GFL_TCBManagerCreate(0x20, field->tcbManagerHeap);
    field->taskManager = FieldTaskManager_Create(10, field->heapId);
    field->displayControl = FieldDisplayControl_Create(field->heapId);
    if (GetZoneIsUnionRoom(field->zoneId) == TRUE || IsZone150Or151(field->zoneId) == TRUE) {
        GFL_OvlLoad(OVERLAY_ID(34));
    } else {
        GFL_OvlLoad(OVERLAY_ID(33));
    }
    GCTX_HIDChangeFPS(30);
    return FIELD_ROUTINE_NEXT;
}

u32 FieldRoutine_MapLoad(GameSystem *gsys, Field *field) {
    GameData *gameData = GSYS_GetGameData(gsys);
    BOOL loading = TRUE;

    switch (field->subroutinePhase) {
    case MAP_LOAD_CAMERA:
        ZoneChange_OnFieldLoad(gameData, field->zoneId);
        field->messageBGSystem = CreateFieldMessageBGSystem(field->heapId, field->g3dCamera);
        field->moneyWindow = NULL;
        field->placeName = FieldPlaceName_Create(gsys, HEAPID_FIELD_PLACE_NAME, field->messageBGSystem);
        field->funfestMissionInfo = FieldFunfestMissionInfo_Create(gsys, field->heapId);
        field->skillMapEffect = FieldSkillMapEffect_Create(
            FieldStatus_GetFlashPerms(GameData_GetFieldStatus(field->gameData)), field->heapId);
        field->cameraSystem = FieldCamera_Create(GetZoneDefaultCameraIndex(field->zoneId), 0, field->g3dCamera,
                                                 &field->playerPosition, field->heapId);
        field->sceneArea = FieldSceneArea_Create(field->heapId, field->cameraSystem, field);
        field->sceneAreaLoader = FieldSceneAreaLoader_Create(field->heapId);
        break;
    case MAP_LOAD_MAPPERS: {
        FieldPropSystem *propSystem;

        field->noGridMapper =
            FieldNoGridMapper_Create(field->heapId, field->cameraSystem, field->sceneArea, field->sceneAreaLoader);
        field->palaceSystem = FieldPalaceSystem_Create(field->heapId, gsys, field, field->zoneId);
        FieldColorPostFX_Set(&field->colorPostFX, FieldPalaceSystem_GetLuminanceTable(field->palaceSystem),
                             IsZoneFlashbackMemoryPostFX(field->zoneId));
        propSystem = FieldG3DMapper_GetBMSystem(field->g3DMapper);
        SetupLoadZoneMapTypeData(field->zoneId, field->areaData, &field->mapperConfig,
                                 GetMapMatrixSystem(field->gameData));
        FieldPropSystem_LoadArea(propSystem, field->zoneId, field->areaData, &field->colorPostFX);
        FieldG3DObjSystem_SetColorPostFX(field->g3DObjSystem, &field->colorPostFX);
        Field_LoadBlackCityWhiteForest(gameData, field, field->zoneId);
        Field_LoadJoinAvenue(gameData, field, field->zoneId);
        break;
    }
    case MAP_LOAD_MAP: {
        u32 railId;

        SetupZoneWarpArrivalGrid(&field->playerZoneState, field->zoneId, 0, 0, 0, field->playerPosition.x,
                                 field->playerPosition.y, field->playerPosition.z);
        FieldG3DMapper_CreateMap(field->g3DMapper, &field->mapperConfig, &field->colorPostFX);
        railId = GetRailIDForZone(field->zoneId);
        if (railId != ZONE_RAIL_NONE) {
            FieldNoGridMapper_LoadByHeader(field->noGridMapper, railId, field->heapId);
        }
        field->objectProjectionMatrixOffset = GetObjectProjectionMatrixOffset(field->zoneId);
        FieldCameraBoundary_ChangeZone(field, field->zoneId, field->heapId);
        field->funfestGimmick = FunfestGimmick_Create(gsys, field, field->heapId);
        break;
    }
    case MAP_LOAD_ACTORS:
        Field_InitActorSystem(field);
        field->fieldEffects = FieldEffects_Create(field, 0x19, field->heapId);
        FieldEffects_TCBManagerInit(field->fieldEffects, 0x5e);
        FieldEffects_SetLuminanceTable(field->fieldEffects, FieldPalaceSystem_GetLuminanceTable(field->palaceSystem));
        FieldEffects_Load(field->fieldEffects, STATIC_LOADED_FIELD_EFFECT_IDS, STATIC_LOADED_FIELD_EFFECT_COUNT);
        if (GetZoneIsUnionRoom(field->zoneId) == TRUE || IsZone150Or151(field->zoneId) == TRUE) {
            field->unionEffect = UnionEffect_Create(field->heapId);
        }
        break;
    case MAP_LOAD_PLAYER: {
        PlayerState *playerState = GSYS_GetPlayerState(gsys);
        u16 dir = PlayerState_CalculationDirection(playerState);
        VecFx32 *pos = &playerState->position;
        u8 season;

        if (FieldPlayerState_GetExState(playerState) == FIELD_PLAYER_EXSTATE_CYCLING &&
            !GetZoneFlagsEnableCycling(field->zoneId)) {
            SetPlayerSpecialState(playerState, 0);
        }
        field->player = FieldPlayer_Create(playerState, field, pos, getTrainerGender(GetGameDataPlayerInfo(gameData)),
                                           field->heapId);
        field->playerPosition = *pos;
        field->controlVTable->create(field, &field->playerPosition, dir);
        FieldG3DMapper_SetPlayerPosition(field->g3DMapper, &field->playerPosition);
        Field_InitCommonWork(&field->gimmickWork);
        field->expObjSystem = FieldExpObj_Create(0x3c, 0x60, field->heapId);
        Field_LoadEdgeColorTable(field->areaData, Field_GetPlayerStateZoneID(field));
        field->fog = FieldFog_Create(field->heapId);
        field->fogControl = FieldFogControl_Create(field->heapId);
        FieldFogControl_RequestLoad(field->fogControl, GetZoneFogIndexAll(field, field->zoneId),
                                    GetZoneStaticLightDataIndex(field->zoneId), TRUE);
        {
            u32 lightsId = AreaData_GetLightsID(field->areaData);
            u32 daySeconds = RTC_ConvertDaySecondsCached();

            field->lightSystem = FieldLight_Create(lightsId, daySeconds, GameSystem_GetSeason(gsys), field->fog,
                                                   field->g3dLights, field->heapId);
        }
        field->weatherSystem = FieldWeather_Create(field->cameraSystem, field->lightSystem, field->fog,
                                                   field->fogControl, GameData_GetFieldSoundSystem(field->gameData),
                                                   GameSystem_GetSeason(gsys), HEAPID_FIELD_WEATHER);
        SetWeatherInit(field->weatherSystem, GetNowWeather(field->gameData), HEAPID_FIELD_WEATHER);
        Field_CheckGiveDiamondDustMedal(field);
        season = GameData_GetSeason(field->gameData);
        field->lensFlare = FieldLensFlare_Create(gsys, field->gameData, field->expObjSystem, season,
                                                 Field_GetDayPeriod(field), field->heapId);
        Field_InitGimmick(field);
        SetScriptPluginByZone(field->gameData, Field_GetPlayerStateZoneID(field));
        LoadScriptPluginOverlays(field->gameData);
        break;
    }
    case MAP_LOAD_SUBSCREEN:
        field->subscreen = FieldSubscreen_Create(field->heapId, field, GameData_GetLastSubscreen(gameData));
        break;
    case MAP_LOAD_SYSTEMS:
        field->encounterSystem = EncounterSystem_Create(field);
        GameCommSystem_FieldCreate(GSYS_GetGameCommSystem(gsys), field);
        field->asyncProcManager = FieldAsyncProcManager_Create(field, field->heapId, 0x20);
        field->particleSystem = FieldParticle_Create(HEAPID_FIELD_PARTICLE);
        field->g3dCutin = Field3DCutin_Create(HEAPID_FIELD_PARTICLE, field->particleSystem);
        field->encounterEffect = EncounterEffect_Create(field->heapId, field);
        FunfestGimmick_BindPlayer(field->funfestGimmick, field->fieldEffects, field->player);
        field->dayCare =
            DayCare_Create(field->heapId, field, getDaycareBlockAddress(GameData_GetSaveControl(field->gameData)));
        Field_LoadSceneArea(field, field->zoneId);
        loading = FALSE;
        break;
    }
    field->subroutinePhase++;
    field->renderMode = 0;
    if (!loading) {
        return FIELD_ROUTINE_NEXT;
    }
    return FIELD_ROUTINE_CONTINUE;
}

u32 FieldRoutine_MapSpawnFinish(GameSystem *gsys, Field *field) {
    switch (field->subroutinePhase) {
    case MAP_SPAWN_FIRST_FRAME:
        FieldG3DMapper_UpdateSync(field->g3DMapper);
        if (field->actorSystem != NULL) {
            do {
                FieldActorSystem_Update(field->actorSystem);
                FieldActorSystem_FinishAsyncMatLoad(field->actorSystem);
            } while (FieldActorSystem_IsAsyncLoadPending(field->actorSystem) == TRUE);
        }
        while (FieldWeather_IsTaskActive(field->weatherSystem)) {
            FieldWeather_Update(field->weatherSystem, HEAPID_FIELD_WEATHER);
        }
        FieldG3D_Update(field);
        FieldG3D_RenderPhase1(field);
        FieldG3D_RenderPhase2(field);
        CellActorSystem_Draw();
        if (field->messageBGSystem != NULL) {
            MessageBGPrinter_Main(field->messageBGSystem);
        }
        FieldEffects_Update(field->fieldEffects);
        FieldAsyncProcManager_Update(field->asyncProcManager);
        field->subroutinePhase++;
    case MAP_SPAWN_SCRIPTS:
        if (FieldStatus_CheckContinueFlag(GameData_GetFieldStatus(field->gameData)) == TRUE &&
            IsZoneTwoPassLoad(field->zoneId) == TRUE && GFL_SoundIsLoadThreadRunning()) {
            return FIELD_ROUTINE_CONTINUE;
        }
        if (FieldStatus_GetNewLoadFlag(GameData_GetFieldStatus(field->gameData))) {
            FieldScript_CallOnZoneReload(field->gameSystem, field->heapId);
            FieldStatus_SetNewLoadFlag(GameData_GetFieldStatus(field->gameData), FALSE);
        } else {
            FieldScript_CallOnZoneNewLoad(field->gameSystem, field->heapId);
        }
        FieldStatus_SetContinueFlag(GameData_GetFieldStatus(field->gameData), FALSE);
        FieldG3DMapper_UpdateSync(field->g3DMapper);
        FunfestGimmick_OnZoneEnter(field->funfestGimmick);
        if (GetZoneIsUnionRoom(field->zoneId) == TRUE || IsZone150Or151(field->zoneId) == TRUE) {
            GSYS_SetEventProvider(gsys, FieldEventProvider_UnionRoom, field);
        } else if (Field_GetControllerTypeID(field) == FIELD_MAP_CONTROL_TYPE_NO_GRID) {
            GSYS_SetEventProvider(gsys, FieldEventProvider_NoGrid, field);
        } else if (Field_GetControllerTypeID(field) == FIELD_MAP_CONTROL_TYPE_HYBRID) {
            GSYS_SetEventProvider(gsys, FieldEventProvider_Hybrid, field);
        } else {
            GSYS_SetEventProvider(gsys, FieldEventProvider_Grid, field);
        }
        field->routineState = 1;
        GameData_Set30FPSMode(GSYS_GetGameData(gsys), TRUE);
        break;
    }
    return FIELD_ROUTINE_NEXT;
}

u32 FieldRoutine_Run(GameSystem *gsys, Field *field) {
    if (GSYS_GetNowEvent(field->gameSystem) == NULL) {
        FieldStatus_SetBusyFlag(GameData_GetFieldStatus(field->gameData), FIELD_STATUS_BUSY_NONE);
    }
    if (GameData_CheckEventsPaused(field->gameData)) {
        return FIELD_ROUTINE_CONTINUE;
    }
    if (field->effectRunningFlag) {
        Field_RenderStart(field);
        CellActorSystem_Draw();
        return FIELD_ROUTINE_CONTINUE;
    }
    GCTX_HIDResetFrameCount();
    Field_CheckDoRealTimeLoad(field);
    if (!GSYS_GetEventRunningFlag(gsys)) {
        field->controlVTable->update(field, &field->playerPosition);
        EvTime_Update(field->gameData);
    }
    if (field->placeName != NULL) {
        PlaceName_Main(field->placeName);
    }
    if (field->funfestMissionInfo != NULL) {
        FieldFunfestMissionInfo_Update(field->funfestMissionInfo);
    }
    FieldSkillMapEffect_Update(field->skillMapEffect);
    FieldPlayer_SyncState(field->player);
    if (GetZoneIsUnionRoom(field->zoneId) == TRUE || IsZone150Or151(field->zoneId) == TRUE) {
        UnionMain_Update(GSYS_GetGameCommSystem(gsys), field);
    }
    FieldSubscreen_Update(field->subscreen);
    if (field->actorSystem != NULL) {
        MI_SetMainMemoryPriority(MI_PROCESSOR_ARM9);
        FieldActorSystem_Update(field->actorSystem);
        MI_SetMainMemoryPriority(MI_PROCESSOR_ARM7);
    }
    Field_UpdateGimmick(field);
    FieldEffects_Update(field->fieldEffects);
    if (field->unionEffect != NULL) {
        UnionEffect_Update(field->unionEffect);
    }
    FieldAsyncProcManager_Update(field->asyncProcManager);
    if (field->messageBGSystem != NULL) {
        MessageBGPrinter_Main(field->messageBGSystem);
    }
    GFL_TCBManagerUpdate(field->tcbManager);
    FieldTaskManager_Update(field->taskManager);
    if (field->playerPositionPtr != NULL) {
        field->playerPosition = *field->playerPositionPtr;
    }
    FieldG3DMapper_SetPlayerPosition(field->g3DMapper, &field->playerPosition);
    FieldG3D_Update(field);
    PleasureBoat_AckEvent(*GameData_GetPleasureBoatPtr(field->gameData));
    CellActorSystem_Draw();
    Field_RenderStart(field);
    return FIELD_ROUTINE_CONTINUE;
}

void Field_RenderStart(Field *field) {
    GFL_G3DSystemResetGeometryCounter();
    FieldCamera_CalculationTransform(field->cameraSystem, GCTX_HIDGetHeldKeys());
    field->actorYOffset = Field_CalculationActorYOffset(field);
    MI_SetMainMemoryPriority(MI_PROCESSOR_ARM9);
    FieldG3D_RenderPhase1(field);
    MI_SetMainMemoryPriority(MI_PROCESSOR_ARM7);
}

u32 FieldRoutine_RunAltFrame(GameSystem *gsys, Field *field) {
    if (GameData_CheckEventsPaused(field->gameData)) {
        GameData_ResetSkipFrame(GSYS_GetGameData(gsys));
        return FIELD_ROUTINE_CONTINUE;
    }
    MI_SetMainMemoryPriority(MI_PROCESSOR_ARM9);
    FieldG3DMapper_CallAllLoaderUpdate(field->g3DMapper);
    MI_SetMainMemoryPriority(MI_PROCESSOR_ARM7);
    FieldSubscreen_UpdateAltFrame(field->subscreen);
    if (field->messageBGSystem != NULL) {
        MessageBGPrinter_Main(field->messageBGSystem);
    }
    if (field->placeName != NULL) {
        PlaceName_Draw(field->placeName);
    }
    if (field->funfestMissionInfo != NULL) {
        FieldFunfestMissionInfo_UpdateDisplay(field->funfestMissionInfo);
    }
    MI_SetMainMemoryPriority(MI_PROCESSOR_ARM9);
    FieldG3D_RenderPhase2(field);
    MI_SetMainMemoryPriority(MI_PROCESSOR_ARM7);
    GameData_ResetSkipFrame(GSYS_GetGameData(gsys));
    return FIELD_ROUTINE_CONTINUE;
}

u32 FieldRoutine_MapUnload(GameSystem *gsys, Field *field) {
    GameData *gameData;

    FunfestGimmick_DeleteSparkles(field->funfestGimmick);
    EncounterEffect_Free(field->encounterEffect);
    Field3DCutin_Free(field->g3dCutin);
    FieldParticle_Free(field->particleSystem);
    GSYS_SetEventProvider(gsys, NULL, NULL);
    FieldPlayer_SyncState(field->player);
    FieldAsyncProcManager_Free(field->asyncProcManager);
    GameCommSystem_FieldDelete(GSYS_GetGameCommSystem(gsys), field);
    if (field->funfestMissionInfo != NULL) {
        FieldFunfestMissionInfo_Free(field->funfestMissionInfo);
    }
    if (field->placeName != NULL) {
        FieldPlaceName_Free(field->placeName);
    }
    UnloadScriptPluginOverlays(field->gameData);
    Field_TerminateGimmick(field);
    FieldLensFlare_Free(field->lensFlare);
    FieldExpObj_Free(field->expObjSystem);
    EncounterSystem_Free(field->encounterSystem);
    gameData = GSYS_GetGameData(gsys);
    GameData_SetLastSubscreen(gameData, FieldSubscreen_Free(field->subscreen));
    FieldEffects_Free(field->fieldEffects);
    if (field->unionEffect != NULL) {
        UnionEffect_Free(field->unionEffect);
        field->unionEffect = NULL;
    }
    FieldWeather_Delete(field->weatherSystem);
    field->weatherSystem = NULL;
    FieldLight_Free(field->lightSystem);
    FieldFogControl_Free(field->fogControl);
    FieldFog_Free(field->fog);
    FieldPalaceSystem_Free(field->palaceSystem);
    FieldNoGridMapper_Free(field->noGridMapper);
    FreeFieldSceneAreaLoader(field->sceneAreaLoader);
    FreeFieldSceneArea(field->sceneArea);
    FieldCamera_Free(field->cameraSystem);
    field->controlVTable->free(field);
    Field_ResetController(field);
    Field_SuspendActorSystem(field);
    FunfestGimmick_Free(field->funfestGimmick);
    FieldPlayer_Free(field->player);
    FieldG3DMapper_FreeMap(field->g3DMapper);
    if (field->moneyWindow != NULL) {
        MessageBGPrinter_DeleteMessageWindow(field->moneyWindow);
    }
    if (field->messageBGSystem != NULL) {
        MessageBGPrinter_Delete(field->messageBGSystem);
    }
    GameData_Set30FPSMode(GSYS_GetGameData(gsys), FALSE);
    GCTX_HIDChangeFPS(60);
    DayCare_Free(field->dayCare);
    FieldSkillMapEffect_Free(field->skillMapEffect);
    return FIELD_ROUTINE_NEXT;
}

u32 FieldRoutine_Close(GameSystem *gsys, Field *field) {
    GFL_TCBManagerDelete(field->tcbManager);
    GFL_HeapFree(field->tcbManagerHeap);
    FieldDisplayControl_Free(field->displayControl);
    field->displayControl = NULL;
    FieldTaskManager_Free(field->taskManager);
    GFL_TCBRemove(field->asyncActorMatLoadTCB);
    FieldG3DMapper_Free(field->g3DMapper);
    FieldG3D_Free(field);
    CellActorSystem_Delete();
    BmpWindow_FreeAllocator();
    Field_FreeGraphicsSystems(field);
    if (GetZoneIsUnionRoom(field->zoneId) == TRUE || IsZone150Or151(field->zoneId) == TRUE) {
        GFL_OvlUnload(OVERLAY_ID(34));
    } else {
        GFL_OvlUnload(OVERLAY_ID(33));
    }
    return FIELD_ROUTINE_END;
}

BOOL Field_CallRoutines(GameSystem *gsys, Field *field) {
    u32 result = 0;
    FieldRoutine routine;

    field->framesSinceStart++;
    routine = FIELD_MAP_ROUTINES[field->routineID][field->routineAlternator];
    if (routine != NULL) {
        result = routine(gsys, field);
    }
    switch (result) {
    case FIELD_ROUTINE_CONTINUE:
        field->routineAlternator = field->routineAlternator == 0 ? 1 : 0;
        break;
    case FIELD_ROUTINE_NEXT:
        field->routineID++;
        field->subroutinePhase = 0;
        field->routineAlternator = 0;
        break;
    case FIELD_ROUTINE_END:
        return TRUE;
    }
    return FALSE;
}

void Field_RequestClose(Field *field) {
    field->routineState = 2;
    field->routineID = 4;
}

BOOL Field_CheckMapLoadFinished(Field *field) {
    return field->routineState == 1;
}

BOOL Field_ToggleCycling(Field *field) {
    BOOL changed = FALSE;
    u32 exState = FieldPlayer_GetExState(field->player);

    if (exState == FIELD_PLAYER_EXSTATE_CYCLING) {
        FieldPlayer_SetSpecialSequence(field->player, 1);
        changed = TRUE;
    } else if (exState == FIELD_PLAYER_EXSTATE_NONE) {
        changed = TRUE;
        GFL_SoundSEPlay(SEQ_SE_BICYCLE);
        FieldPlayer_SetSpecialSequence(field->player, 2);
        RecordAddOne(GameData_GetRecords(field->gameData), 3);
    }

    if (changed == TRUE) {
        FieldPlayer_StepFormChange(field->player);
    }
    return changed;
}

FieldMessageBG *Field_GetMessageBGSystem(Field *field) {
    return field->messageBGSystem;
}

FieldCamera *Field_GetCameraSystem(Field *field) {
    return field->cameraSystem;
}

NoGridMapper *Field_GetNoGridMapper(Field *field) {
    return field->noGridMapper;
}

FieldLight *Field_GetLightSystem(Field *field) {
    return field->lightSystem;
}

FieldFog *Field_GetFog(Field *field) {
    return field->fog;
}

FieldFogControl *Field_GetFogControl(Field *field) {
    return field->fogControl;
}

FieldWeather *Field_GetWeatherSystem(Field *field) {
    return field->weatherSystem;
}

u32 Field_GetWeatherForZone(Field *field, u16 zoneId) {
    return GetWeatherAll(field->gameSystem, zoneId);
}

MMSystem *Field_GetActorSystem(Field *field) {
    return field->actorSystem;
}

GameSystem *Field_GetGameSystem(Field *field) {
    return field->gameSystem;
}

u16 Field_GetHeapID(Field *field) {
    return field->heapId;
}

BillboardActorSystem *Field_GetEffectBillboardActor(Field *field) {
    return field->effectBillboardActor;
}

BillboardActorSystem *Field_GetWildEffectBillboardActor(Field *field) {
    return field->wildEffectBillboardActor;
}

FieldG3DMapper *Field_GetG3DMapper(Field *field) {
    return field->g3DMapper;
}

u16 Field_GetPlayerStateZoneID(Field *field) {
    return field->playerZoneState.zoneId;
}

void *Field_GetController(Field *field) {
    return field->controller;
}

void Field_SetController(Field *field, void *controller) {
    field->controller = controller;
}

FieldPlayer *Field_GetPlayer(Field *field) {
    return field->player;
}

BOOL Field_HasPlayer(Field *field) {
    return field->player != NULL;
}

FieldSubscreen *Field_GetSubscreen(Field *field) {
    return field->subscreen;
}

FieldEffects *Field_GetFieldEffects(Field *field) {
    return field->fieldEffects;
}

FieldG3DObjSystem *Field_GetG3DObjSystem(Field *field) {
    return field->g3DObjSystem;
}

UnionEffect *Field_GetUnionEffect(Field *field) {
    return field->unionEffect;
}

EncounterSystem *Field_GetEncounterSystem(Field *field) {
    return field->encounterSystem;
}

u32 Field_GetControllerTypeID(Field *field) {
    return field->controlVTable->typeId;
}

u32 Field_GetResolvedControllerTypeID(Field *field) {
    u32 type = sResolvedControllerTypes[field->controlVTable->typeId];
    if (type == FIELD_MAP_CONTROL_TYPE_HYBRID) {
        type = FieldMapControlHybrid_GetActiveTypeID(field->controller);
    }
    return type;
}

PlaceName *Field_GetPlaceName(Field *field) {
    return field->placeName;
}

FunfestGimmick *Field_GetFunfestGimmick(Field *field) {
    return field->funfestGimmick;
}

FieldAsyncProcManager *Field_GetAsyncProcManager(Field *field) {
    return field->asyncProcManager;
}

FieldExpObjSystem *Field_GetExpObjSystem(Field *field) {
    return field->expObjSystem;
}

TCBManager *Field_GetTCBManager(Field *field) {
    return field->tcbManager;
}

FieldTaskManager *Field_GetTaskManager(Field *field) {
    return field->taskManager;
}

void Field_SetPlayerPositionPtr(Field *field, VecFx32 *position) {
    field->playerPositionPtr = position;
}

MoneyWindow *Field_GetMoneyWindow(Field *field) {
    return field->moneyWindow;
}

void Field_SetMoneyWindow(Field *field, MoneyWindow *moneyWindow) {
    field->moneyWindow = moneyWindow;
}

DayCare *Field_GetDayCare(Field *field) {
    return field->dayCare;
}

AreaData *Field_GetAreaData(Field *field) {
    return field->areaData;
}

void FieldG2D_Init(Field *field) {
    GFL_BGSystemCreate(field->heapId);
    GFL_BGSystemUploadStdPalette(0, FIELD_STD_PALETTE, 0x20, 0);
    GFL_BGSystemUploadStdPalette(4, FIELD_STD_PALETTE, 0x20, 0);
    GFL_BGSystemSetDisplayLayout(1);
    GFL_BGSystemEnableEngines();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
}

void FieldG2D_SetLCDConfig(void) {
    GFL_BGSystemSetLCDConfig(&FIELD_LCD_CONFIG);
}

void FieldG2D_Prepare3DSurface(Field *field) {
    MtxFx22 mtx;

    MAT2_SetScaleRot(&mtx, 0, FX32_ONE, FX32_ONE, MAT2_ROT_IDX);
    G2_SetBG2Affine(&mtx, 0, 0, 0, 0);
    GFL_BGSystemSet3DBGPriority(3);
    MessageBGPrinter_SetupBg(field->messageBGSystem);
}

void FieldG2D_Prepare3DSurfaceDelayed(Field *field) {
    MtxFx22 mtx;

    MAT2_SetScaleRot(&mtx, 0, FX32_ONE, FX32_ONE, MAT2_ROT_IDX);
    G2_SetBG2Affine(&mtx, 0, 0, 0, 0);
    GFL_BGSystemSet3DBGPriority(3);
    MessageBGPrinter_SetupBgDelayed(field->messageBGSystem);
}

FieldDisplayControl *FieldG2D_GetDisplayControl(Field *field) {
    return field->displayControl;
}

void Field_FreeGraphicsSystems(Field *field) {
    GFL_BGSystemSetDisplayLayout(1);
    NNS_G3dGeFlushBuffer();
    GFL_G3DSystemFree();
    GFL_BGSystemFree();
}

void FieldG3D_InitCallback(void) {
    G3X_SetShading(GX_SHADING_TOON);
    G3X_AntiAlias(TRUE);
    G3X_AlphaTest(FALSE, 0);
    G3X_AlphaBlend(TRUE);
    G3X_SetFog(FALSE, GX_FOGBLEND_COLOR_ALPHA, GX_FOGSLOPE_0x0400, 0xe00);
    G3X_SetFogColor(GX_RGB(31, 31, 31), 0);
    G3X_SetFogTable(FIELD_DEFAULT_FOG_TABLE);
    G3X_SetClearColor(GX_RGB(0, 0, 0), 31, 0x7fff, 0, FALSE);
    G3X_SetEdgeColorTable(FIELD_DEFAULT_EDGE_COLOR_TABLE);
    G3X_EdgeMarking(FALSE);
    G3_ViewPort(0, 0, 255, 191);
    GFL_G3DSystemSetSwapBufferParams(GX_SORTMODE_MANUAL, GX_BUFFERMODE_Z);
}

// The field's camera at its default place: a 40-degree perspective at 4:3, from 1 to 1024 units
static inline G3DCamera *FieldG3D_CreateCamera(HeapID heapId) {
    VecFx32 up = { 0, FX32_ONE, 0 };

    return GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, FX_SinIdx(DEG_TO_IDX(20)), FX_CosIdx(DEG_TO_IDX(20)),
                               FX32_CONST(4.0 / 3.0), 0, FX32_ONE, FX32_CONST(1024), 0, &DEFAULT_FIELDCAMERA_POSITION,
                               &up, &DEFAULT_FIELDCAMERA_TGT, heapId);
}

void FieldG3D_Init(Field *field) {
    BillboardActorScene *scene;

    field->actorBillboardActor =
        BillboardActorSystem_Create(0x40, 0x80, FieldActorSystem_VRAMUploadFunction, field->heapId);
    scene = BillboardActorSystem_GetScene(field->actorBillboardActor);
    BillboardActorScene_SetGeomOrigin(scene, 2);
    BillboardActorScene_SetTexcoordOffset(scene, 0, -0xa00);
    field->effectBillboardActor =
        BillboardActorSystem_Create(0x3a, 0x50, FieldActorSystem_VRAMUploadFunction, field->heapId);
    field->wildEffectBillboardActor =
        BillboardActorSystem_Create(0x1e, 0x28, FieldActorSystem_VRAMUploadFunction, field->heapId);
    scene = BillboardActorSystem_GetScene(field->wildEffectBillboardActor);
    {
        VecFx32 scale = { FX32_CONST(7), FX32_CONST(7), FX32_CONST(7) };
        u8 polyId;

        BillboardActorScene_SetScale(scene, &scale);
        polyId = 0;
        BillboardActorScene_SetBasePolyID(scene, &polyId);
    }
    Field_LoadActorMatColorPreset(field);
    field->g3DObjSystem = FieldG3DObjSystem_Create(field->heapId, 0x40, 0x40);
    field->g3dCamera = FieldG3D_CreateCamera(field->heapId);
    field->g3dLights = GFL_G3DLightCreate(&FIELD_LIGHT_SETUP, field->heapId);
    GFL_G3DCameraFlush(field->g3dCamera);
    GFL_G3DLightFlush(field->g3dLights);
}

void FieldG3D_Update(Field *field) {
    BOOL loading;

    BillboardActorSystem_UpdateActors(field->actorBillboardActor);
    BillboardActorSystem_UpdateActors(field->effectBillboardActor);
    BillboardActorSystem_UpdateActors(field->wildEffectBillboardActor);
    FieldNoGridMapper_UpdateCamera(field->noGridMapper);
    FieldCameraArea_Update(field->sceneArea, &field->playerPosition);
    FieldFogControl_Update(field->fogControl, field->heapId);
    FieldWeather_Update(field->weatherSystem, HEAPID_FIELD_WEATHER);
    FieldLensFlare_Update(field->lensFlare, field->cameraSystem);
    FieldFog_Update(field->fog);
    FieldLight_Update(field->lightSystem, RTC_ConvertDaySecondsCached());
    MI_SetMainMemoryPriority(MI_PROCESSOR_ARM9);
    loading = FieldG3DMapper_Update(field->g3DMapper);
    MI_SetMainMemoryPriority(MI_PROCESSOR_ARM7);
    if (loading) {
        GFL_NetHoldScan(2);
    }
}

void FieldG3D_RenderPhase1(Field *field) {
    FieldRenderFunction render;

    GFL_G3DSystemReset();
    GFL_G3DSystemMtxViewFlush();
    render = FIELD_RENDER_FUNCS_PHASE1[field->renderMode];
    if (render != NULL) {
        render(field);
    }
}

void FieldG3D_RenderPhase2(Field *field) {
    FIELD_RENDER_FUNCS_PHASE2[field->renderMode](field);
    GFL_G3DSystemRequestSwapBuffers();
}

void FieldG3D_Free(Field *field) {
    GFL_G3DLightFree(field->g3dLights);
    GFL_G3DCameraFree(field->g3dCamera);
    BillboardActorSystem_Free(field->actorBillboardActor);
    BillboardActorSystem_Free(field->effectBillboardActor);
    BillboardActorSystem_Free(field->wildEffectBillboardActor);
    FieldG3DObjSystem_Free(field->g3DObjSystem);
}

void FieldActorSystem_AsyncMatLoadTCBFunction(TCB *tcb, void *data) {
    Field *field = data;

    if (!GFL_IRQCartDataTransferIsEnabled()) {
        if (field->actorSystem != NULL) {
            FieldActorSystem_FinishAsyncMatLoadSafe(field->actorSystem);
        }
        if (field->g3DObjSystem != NULL) {
            FieldG3DObjSystem_SetupResources(field->g3DObjSystem);
        }
    }
    CellActorSystem_VBlank();
    if (field->displayControl != NULL) {
        FieldDisplayControl_Update(field->displayControl);
    }
}

void FieldActorSystem_VRAMUploadFunction(BOOL type, u32 dest, void *src, u32 size) {
    NNS_GfdRegisterNewVramTransferTask(!type ? NNS_GFD_DST_3D_TEX_VRAM : NNS_GFD_DST_3D_TEX_PLTT, dest, src, size);
}

void Field_LoadEdgeColorTable(AreaData *area, u16 zoneId) {
    u32 tableId = AreaData_GetEdgeColorTableID(area);

    if (tableId == AREA_EDGE_COLOR_TABLE_NONE) {
        G3X_EdgeMarking(FALSE);
        return;
    }
    if (IsZoneEntralinkEdgeColorTable(zoneId)) {
        G3X_EdgeMarking(FALSE);
    } else {
        G3X_EdgeMarking(TRUE);
    }
    GFL_ArcSystemRead(g_FieldEdgeColorTable, ARCID_AREA_EDGE_COLOR_TABLES, tableId);
    g_FieldEdgeColorTable[7] = 0x4210;
    G3X_SetEdgeColorTable(g_FieldEdgeColorTable);
}

void Field_LoadActorMatColorPreset(Field *field) {
    HeapID heapId = HEAPID_TAIL(field->heapId);
    u32 presetId = AreaData_GetActorMatColorID(field->areaData);
    FieldActorMatColorPreset *preset = FieldActorMatColorPreset_Create(heapId);

    FieldActorMatColorPreset_Load(preset, presetId);
    FieldActorMatColorPreset_Apply(preset, BillboardActorSystem_GetScene(field->actorBillboardActor));
    FieldActorMatColorPreset_Free(preset);
}

void Field_InitActorSystem(Field *field) {
    GameData *gameData = GSYS_GetGameData(field->gameSystem);
    MMSystem *actorSystem = GameData_GetMMSystem(gameData);

    field->actorSystem = actorSystem;
    FieldActorSystem_AttachField(actorSystem, field->heapId, gameData, field, field->g3DMapper, field->noGridMapper,
                                 &field->colorPostFX);
    FieldActorSystem_InitBillboardActor(field->actorSystem, field->actorBillboardActor, 0x20);
    FieldActorSystem_LoadCachedBillboardActor(field->actorSystem);
    FieldActorSystem_LoadStaticBillboardActor(
        actorSystem,
        FieldPlayer_GetObjCodeByExState(getTrainerGender(GetGameDataPlayerInfo(gameData)), FIELD_PLAYER_EXSTATE_NONE));
    FunfestGimmick_BindActorSystem(field->funfestGimmick, actorSystem);
    FieldActorG3DSystem_Create(field->actorSystem, field->g3DObjSystem);
    FieldActorSystem_InitDraw(field->actorSystem, FieldCamera_GetViewYawPtr(field->cameraSystem));
    FieldActorSystem_WakeUpAllActors(field->actorSystem);
    FieldActorSystem_SetShadowsEnabled(actorSystem, IsZoneShadowsEnabled(field->zoneId));
}

void Field_SuspendActorSystem(Field *field) {
    FieldActorSystem_SuspendAllActors(field->actorSystem);
    FieldActorSystem_DetachField(field->actorSystem);
    field->actorSystem = NULL;
}

BOOL Field_CheckDoRealTimeLoad(Field *field) {
    EventData *eventData;

    if (Field_UpdateZoneStatePosition(field) == TRUE && Field_ShouldSwapZone(field) == TRUE) {
        Field_SwapZoneByMatrix(field);
        return TRUE;
    }
    eventData = GameData_GetEventData(field->gameData);
    if (!IsEncounterDataLoaded(eventData)) {
        MI_SetMainMemoryPriority(MI_PROCESSOR_ARM9);
        EventData_LoadEncounterData(eventData, field->playerZoneState.zoneId, GameData_GetSeason(field->gameData));
        MI_SetMainMemoryPriority(MI_PROCESSOR_ARM7);
    }
    return FALSE;
}

BOOL Field_UpdateZoneStatePosition(Field *field) {
    ZoneSpawnInfo *zoneState = &field->playerZoneState;
    VecFx32 *playerPosition = PlayerState_GetWPosition(GameData_GetPlayerState(GSYS_GetGameData(field->gameSystem)));
    VecFx32 statePosition;

    GetPlayerZoneStateWPosition(zoneState, &statePosition);
    if (playerPosition->x != statePosition.x || playerPosition->z != statePosition.z) {
        SetPlayerZoneStateWPosition(zoneState, playerPosition);
        return TRUE;
    }
    return FALSE;
}

BOOL Field_ShouldSwapZone(Field *field) {
    ZoneSpawnInfo *zoneState = &field->playerZoneState;
    MapMatrix *matrix = GetMapMatrixSystem(field->gameData);
    VecFx32 pos;

    GetPlayerZoneStateWPosition(zoneState, &pos);
    if (RangeCheckChunkCoordinateWorld(matrix, pos.x, pos.z) == TRUE) {
        u16 zoneId = GetZoneIDAtMatrixXZWorld(matrix, pos.x, pos.z);

        if (zoneId != MATRIX_ZONE_NONE && zoneId != zoneState->zoneId) {
            return TRUE;
        }
    }
    return FALSE;
}

void Field_SwapZoneByMatrix(Field *field) {
    ZoneSpawnInfo *zoneState = &field->playerZoneState;
    GameData *gameData = GSYS_GetGameData(field->gameSystem);
    EventData *eventData = GameData_GetEventData(gameData);
    MMSystem *actorSystem = field->actorSystem;
    MapMatrix *matrix = GetMapMatrixSystem(field->gameData);
    VecFx32 pos;
    u32 zoneId;

    GFL_NetHoldScan(2);
    EncounterSystem_CancelPhenomenon(field->encounterSystem);
    GetPlayerZoneStateWPosition(zoneState, &pos);
    zoneId = GetZoneIDAtMatrixXZWorld(matrix, pos.x, pos.z);
    MI_SetMainMemoryPriority(MI_PROCESSOR_ARM9);
    DeleteAllActors(actorSystem);
    EventData_Reset(eventData);
    EventData_LoadEntities(eventData, zoneId, GameData_GetSeason(gameData));
    MI_SetMainMemoryPriority(MI_PROCESSOR_ARM7);
    ZoneChange_OnSeamless(gameData, field);
    Field_SwapZoneBGM(field, zoneId);
    Field_SwapFog(field, zoneId);
    Field_SwapWeather(field, zoneId);
    Field_CheckGiveDiamondDustMedal(field);
    Field_SwapCameraBoundaries(field, zoneId);
    Field_UpdatePlayerStateZoneID(gameData, zoneId);
    Field_LoadSceneArea(field, zoneId);
    if (field->placeName != NULL && !GSYS_GetEventRunningFlag(field->gameSystem)) {
        PlaceName_OnZoneChange(field->placeName, zoneId);
    }
    zoneState->zoneId = zoneId;
    GameBeacon_SetZone(zoneId, gameData);
    SetTeleportZoneDiscover(gameData, zoneId);
    FieldScript_CallOnZoneInit(field->gameSystem, 4);
    resetRebattleTrainers(GameData_GetEventWork(gameData));
    MI_SetMainMemoryPriority(MI_PROCESSOR_ARM9);
    Field_HotswapSpawnActors(field, gameData, actorSystem, eventData, zoneId);
    FunfestMission_OnZoneEnter(field->gameSystem, zoneId);
    FunfestGimmick_OnZoneEnter(field->funfestGimmick);
    MI_SetMainMemoryPriority(MI_PROCESSOR_ARM7);
    Intrude_OnZoneChange(GSYS_GetGameCommSystem(field->gameSystem));
}

void Field_HotswapSpawnActors(Field *field, GameData *gameData, MMSystem *actorSystem, EventData *eventData,
                              u32 zoneId) {
    u32 count = GetZoneNPCsCount(eventData);

    if (count != 0) {
        EventWork *eventWork = GameData_GetEventWork(gameData);

        SpawnAllZoneNPCs(actorSystem, GetZoneNPCs(eventData), zoneId, count, eventWork);
    }
}

void Field_SwapZoneBGM(Field *field, u32 zoneId) {
    GameData *gameData = GSYS_GetGameData(field->gameSystem);
    InteractiveSound *interactiveSound = GameSystem_GetInteractiveSound(field->gameSystem);
    FieldSound *fieldSound = GameData_GetFieldSoundSystem(gameData);
    u32 exState = FieldPlayerState_GetExState(GameData_GetPlayerState(gameData));

    InteractiveSound_ChangeZone(interactiveSound, zoneId);
    if (exState != FIELD_PLAYER_EXSTATE_SURF) {
        FieldSound_ChangeZoneBGM(fieldSound, gameData, zoneId);
    }
}

void Field_SwapWeather(Field *field, u32 zoneId) {
    FieldWeather *weather = Field_GetWeatherSystem(field);
    u16 weatherId;

    ResetWeather(field->gameSystem, zoneId);
    weatherId = GetNowWeather(field->gameData);
    if (weatherId != WEATHER_COUNT) {
        FieldWeather_RequestChange(weather, weatherId);
    }
}

void Field_CheckGiveDiamondDustMedal(Field *field) {
    if (GetNowWeather(field->gameData) == WEATHER_DIAMOND_DUST) {
        MedalBox_GiveMedal(SaveControl_GetMedalBox(GameData_GetSaveControl(field->gameData)), 0x65);
    }
}

void Field_SwapFog(Field *field, u32 zoneId) {
    u32 fogIndex;

    FieldFogControl_Reset(Field_GetFogControl(field));
    fogIndex = GetZoneFogIndexAll(field, zoneId);
    FieldFogControl_RequestLoad(field->fogControl, fogIndex, GetZoneStaticLightDataIndex(zoneId), TRUE);
}

void Field_UpdatePlayerStateZoneID(GameData *gameData, u32 zoneId) {
    PlayerState_SetZoneID(GameData_GetPlayerState(gameData), zoneId);
}

void Field_SwapCameraBoundaries(Field *field, u32 zoneId) {
    FieldCameraBoundary_ChangeZone(field, zoneId, field->heapId);
}

void Field_ResetController(Field *field) {
    field->controller = NULL;
}

void FieldCameraBoundary_ChangeZone(Field *field, u32 zoneId, HeapID heapId) {
    u16 boundaryId = GetZoneMatrixCameraBoundIdx(zoneId);

    if (boundaryId != ZONE_CAMERA_BOUNDARY_NONE) {
        FieldCameraBoundary_ChangeID(field->cameraSystem, boundaryId, heapId);
    } else {
        FieldCameraBoundary_LoadDummy(field->cameraSystem);
    }
}

void Field_LoadBlackCityWhiteForest(GameData *gameData, Field *field, u32 zoneId) {
    FieldStatus *status = GameData_GetFieldStatus(gameData);

    if (IsZoneBlackCityOrWhiteForestLobby(field->zoneId)) {
        BOOL isOther = FieldStatus_GetInLinkedWorld(status);
        CityState *city;

        if (isOther == FALSE) {
            city = GameData_GetMyCityState(field->gameData);
        } else {
            city = GameData_GetCityState(field->gameData, 0);
        }
        FieldG3DMapper_SetupBlackCityWhiteForest(field->g3DMapper, city, isOther);
    }
}

void Field_LoadJoinAvenue(GameData *gameData, Field *field, u32 zoneId) {
    JoinAvenueMapCreateWork *joinAvenueMap = FieldG3DMapper_GetJoinAvenueMap(field->g3DMapper);
    JoinAvenueSave *joinAvenue = SaveControl_GetJoinAvenue(GameData_GetSaveControl(gameData));
    JoinAvenueInfo *info = JoinAvenue_GetInfo(joinAvenue);
    JoinAvenueOccupants *occupants = getAddressOfBeginningOfOccupants(joinAvenue);

    if (IsZoneJoinAvenue(zoneId)) {
        JoinAvenueMapCreate_Setup(joinAvenueMap, zoneId, info, occupants);
        JoinAvenueMapCreate_MoveShopEntities(joinAvenueMap, GameData_GetEventData(gameData));
    }
}

void Field_LoadSceneArea(Field *field, u32 zoneId) {
    u16 cameraId = GetCameraIDForZone(zoneId);

    if (cameraId != ZONE_CAMERA_NONE) {
        CameraArea *cameraData;
        u32 count;

        ResetSceneArea(field->sceneArea);
        ResetSceneAreaLoader(field->sceneAreaLoader);
        LoadCameraDataToSceneAreaLoader(field->sceneAreaLoader, 1, cameraId, HEAPID_FIELD_SCENE_AREA);
        cameraData = GetFieldSceneAreaLoaderCameraData(field->sceneAreaLoader);
        count = GetFieldSceneAreaLoaderCameraCount(field->sceneAreaLoader);
        BuildSceneArea(field->sceneArea, cameraData, count,
                       GetFieldSceneAreaLoaderCameraFuncsStaticOffset(field->sceneAreaLoader));
        return;
    }
    if (!GetZoneHasRailSystem(zoneId)) {
        ResetSceneArea(field->sceneArea);
        ResetSceneAreaLoader(field->sceneAreaLoader);
    }
}

u32 Field_GetCommKind(GameCommSystem *comm) {
    u32 state = GameCommSystem_BootCheck(comm);

    switch (state) {
    case GAME_COMM_NO_NULL:
        if (GFL_NetErrorCheck()) {
            state = GameCommSystem_GetLastCommNumber(comm);
        }
        return state;
    case GAME_COMM_NO_BEACON_SEARCH:
    case GAME_COMM_NO_INTRUDE:
    case GAME_COMM_NO_BEACON_SEARCH_UNUSED:
        return state;
    }
    return GAME_COMM_NO_INTRUDE;
}

BOOL Field_CheckCommExit(GameCommSystem *comm) {
    if (GameCommSystem_BootCheck(comm) == GAME_COMM_NO_NULL) {
        return TRUE;
    }
    if (!GameCommSystem_IsTransitioning(comm)) {
        GameCommSystem_ExitRequest(comm);
    }
    return FALSE;
}

void Field_InitCommonWork(FieldGimmickWorkBlock *block) {
    block->password = FIELD_GIMMICK_PASSWORD_NONE;
    block->work = NULL;
}

void *Field_AllocGimmickWorkBlock(Field *field, u32 password, HeapID heapId, u32 size) {
    FieldGimmickWorkBlock *block = &field->gimmickWork;

    if (password == FIELD_GIMMICK_PASSWORD_NONE) {
        return NULL;
    }
    if (block->password != FIELD_GIMMICK_PASSWORD_NONE) {
        return NULL;
    }
    block->password = password;
    block->work = GFL_HeapAllocate(heapId, size, TRUE, "fieldmap.c", 0xe76);
    return block->work;
}

void Field_DeleteGimmickWorkBlock(Field *field, u32 password) {
    FieldGimmickWorkBlock *block = &field->gimmickWork;

    if (password != FIELD_GIMMICK_PASSWORD_NONE) {
        GFL_HeapFree(block->work);
        block->password = FIELD_GIMMICK_PASSWORD_NONE;
    }
}

BOOL Field_CheckGimmickWorkPassword(Field *field, u32 password) {
    if (field->gimmickWork.password == password) {
        return TRUE;
    }
    return FALSE;
}

void *Field_GetGimmickWorkBlock(Field *field, u32 password) {
    FieldGimmickWorkBlock *block = &field->gimmickWork;

    if (password == FIELD_GIMMICK_PASSWORD_NONE) {
        return NULL;
    }
    if (password != block->password) {
        return NULL;
    }
    return block->work;
}

void FieldRenderPhase1_FieldMap(Field *field) {
    FieldFog_Flush(field->fog);
    FieldLight_Flush(field->lightSystem, FALSE);
    GFL_G3DCameraFlush(field->g3dCamera);
    GFL_G3DLightFlush(field->g3dLights);
    FieldG3D_RenderFieldMap(field->g3DMapper, field->g3dCamera, 0);
}

void FieldRenderPhase2_FieldMap(Field *field) {
    MtxFx44 saved;
    MtxFx44 mtx;

    if (field->messageBGSystem != NULL) {
        MessageBGPrinter_DrawTalkSystem(field->messageBGSystem);
    }
    FieldG3D_RenderFieldMap(field->g3DMapper, field->g3dCamera, 1);
    FieldSkillMapEffect_Draw(field->skillMapEffect);
    saved = NNS_G3dGlb.projMtx;
    mtx = saved;
    mtx.m[3][2] += FX_Mul(mtx.m[2][2], field->objectProjectionMatrixOffset);
    NNS_G3dGlbSetProjectionMtx(&mtx);
    NNS_G3dGlbFlushP();
    NNS_G3dGeFlushBuffer();
    FieldEffects_Draw(field->fieldEffects);
    FieldG3DObjSystem_Draw(field->g3DObjSystem);
    BillboardActorSystem_Draw(field->actorBillboardActor, field->g3dCamera, field->g3dLights);
    BillboardActorSystem_Draw(field->wildEffectBillboardActor, field->g3dCamera, field->g3dLights);
    if (field->unionEffect != NULL) {
        UnionEffect_Draw(field->unionEffect);
    }
    mtx = saved;
    mtx.m[3][2] += FX_Mul(mtx.m[2][2], field->objectProjectionMatrixOffset / 2);
    NNS_G3dGlbSetProjectionMtx(&mtx);
    NNS_G3dGlbFlushP();
    NNS_G3dGeFlushBuffer();
    BillboardActorSystem_Draw(field->effectBillboardActor, field->g3dCamera, field->g3dLights);
    NNS_G3dGlbSetProjectionMtx(&saved);
    NNS_G3dGlbFlushP();
    FieldAsyncProcManager_Draw(field->asyncProcManager);
    FieldWeather_Draw(field->weatherSystem);
    FieldExpObj_Draw(field->expObjSystem);
    FieldParticle_DrawAndUpdateAll();
    Field3DCutin_Draw(field->g3dCutin);
}

void FieldRenderPhase2_FieldEffect(Field *field) {
    G3X_SetClearColor(0, 0, 0x7fff, 0, FALSE);
    FieldParticle_DrawAndUpdateAll();
    Field3DCutin_Draw(field->g3dCutin);
}

void FieldRenderPhase2_EncounterEffect(Field *field) {
    G3X_SetClearColor(0x4210, 31, 0x7fff, 0, FALSE);
    EncounterEffect_CallRenderFunction(field->encounterEffect);
}

u32 Field_GetRenderMode(Field *field) {
    return field->renderMode;
}

void Field_SetRenderMode(Field *field, u32 mode) {
    field->renderMode = mode;
}

Field3DCutin *Field_Get3DCi(Field *field) {
    return field->g3dCutin;
}

EncounterEffect *Field_GetEncounterEffect(Field *field) {
    return field->encounterEffect;
}

FieldSkillMapEffect *Field_GetSkillMapEffect(Field *field) {
    return field->skillMapEffect;
}

FieldSceneArea *Field_GetSceneArea(Field *field) {
    return field->sceneArea;
}

void Field_SetFadeFlag(Field *field, BOOL flag) {
    field->fadeFlag = flag;
}

BOOL Field_GetFadeFlag(Field *field) {
    return field->fadeFlag;
}

BOOL Field_IsEventRunning(Field *field) {
    return GSYS_GetEventRunningFlag(field->gameSystem);
}

u16 Field_GetDayPeriod(Field *field) {
    return GetRealTimeDayPeriod(GameData_GetSeason(field->gameData));
}

BOOL Field_GetSeasonBannerOverdrawFlag(Field *field) {
    return field->seasonBannerOverdrawFlag;
}

void Field_SetSeasonBannerOverdrawFlag(Field *field, BOOL flag) {
    field->seasonBannerOverdrawFlag = flag;
}

void Field_SetEffectRunningFlag(Field *field, BOOL flag) {
    field->effectRunningFlag = flag;
}

FaceUpWork **Field_GetNDemoDataHandle(Field *field) {
    return &field->nDemoData;
}

void Field_SetCasteliaRush(Field *field, CasteliaRush *rush) {
    field->casteliaRush = rush;
}

CasteliaRush *Field_GetCasteliaRush(Field *field) {
    return field->casteliaRush;
}

FieldLensFlare *Field_GetLensFlare(Field *field) {
    return field->lensFlare;
}

FieldColorPostFX *Field_GetColorPostFX(Field *field) {
    return &field->colorPostFX;
}

fx32 Field_GetActorYOffset(Field *field) {
    return field->actorYOffset;
}

// How far below the camera the actors are drawn, from the camera's pitch
fx32 Field_CalculationActorYOffset(Field *field) {
    u16 *pitch = FieldCamera_GetViewPitchPtr(field->cameraSystem);
    fx32 cos = FX_CosIdx(*pitch);
    fx32 offset;

    if (cos < 0) {
        cos = -cos;
    }
    offset = FX_Mul(cos, FX32_CONST(4)) - FX32_CONST(4);
    if (offset < FX32_CONST(-2)) {
        offset = FX32_CONST(-2);
    }
    return offset;
}

u32 GetZoneFogIndexAll(Field *field, u16 zoneId) {
    if (zoneId == ZONE_OPELUCID_CITY && !GameData_IsMapReplaceEventSet(field->gameData, 0)) {
        return ZONE_FOG_NONE;
    }
    return GetZoneFogIndex(zoneId);
}

u32 GetObjectProjectionMatrixOffset(u16 zoneId) {
    if (ZoneData_GetObjectProjectionMatrixType(zoneId) == 1) {
        return 0x1ee;
    }
    return 0x136;
}

BOOL IsZoneShadowsEnabled(u16 zoneId) {
    if (zoneId == ZONE_NIMBASA_CITY_17) {
        return FALSE;
    }
    if (IsZone150Or151(zoneId) == TRUE) {
        return FALSE;
    }
    if (zoneId == ZONE_ABYSSAL_RUINS) {
        return FALSE;
    }
    if (zoneId == ZONE_ABYSSAL_RUINS_2) {
        return FALSE;
    }
    if (zoneId == ZONE_ABYSSAL_RUINS_3) {
        return FALSE;
    }
    if (zoneId == ZONE_ABYSSAL_RUINS_4) {
        return FALSE;
    }
    return TRUE;
}

BOOL IsZoneTwoPassLoad(u16 zoneId) {
    if (zoneId == ZONE_MISTRALTON_CITY_GYM)
        return TRUE;
    if (zoneId == ZONE_NIMBASA_CITY_17)
        return TRUE;
    if (zoneId == ZONE_POKEMON_LEAGUE_8)
        return TRUE;
    return FALSE;
}

BOOL IsZoneFirstBlackTowerOrWhiteTreehollow(u16 zoneId) {
    switch (zoneId) {
    case ZONE_WHITE_TREEHOLLOW:
    case ZONE_BLACK_TOWER:
        return TRUE;
    }
    return FALSE;
}

u32 GetZoneMapType2(u16 zoneId) {
    return GetZoneMapType(zoneId);
}

void SetupLoadZoneMapTypeData(u16 zoneId, AreaData *area, FieldG3DMapperConfig *config, MapMatrix *matrix) {
    u32 type = GetZoneMapType2(zoneId);

    *config = MAP_CONFIGS[type].mapperConfig;
    if (MAP_CONFIGS[type].useMapMatrix) {
        config->matrixWidth = GetMapMatrixWidth(matrix);
        config->matrixHeight = GetMapMatrixHeight(matrix);
        config->chunkIdCount = GetMapMatrixChunkIDCount(matrix);
        config->chunkDataIds = GetMapMatrixChunkIDs(matrix);
    }
    config->isSharedTexResource = TRUE;
    config->textures.arcId = ARCID_AREA_MAP_TEX;
    config->textures.fileId = AreaData_GetTexSetID(area);
    config->terrainAnimInfo.srtAnimId = AreaData_GetSRTAnimID(area);
    config->terrainAnimInfo.patAnimId = AreaData_GetPatAnimID(area);
}

const FieldMapControlVTable *GetZoneFieldMapControlVTable(u16 zoneId) {
    return MAP_CONFIGS[GetZoneMapType2(zoneId)].controlVTable;
}

u32 GetFieldMapZoneHeapSize(u16 zoneId) {
    return MAP_CONFIGS[GetZoneMapType2(zoneId)].heapSize;
}
