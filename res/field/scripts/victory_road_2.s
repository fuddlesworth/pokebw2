#include "asm/field_script.inc"

    ScriptEntry VictoryRoad2_Trigger_EnterLeague
    ScriptEntriesEnd

VictoryRoad2_Trigger_EnterLeague:
    ActorsPauseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 6043, 65423, 0x158000, 0x2026c1, 0x196000, 0xfff53c61, 56
    ActorCommandExec 255, VictoryRoad2_Movement_EnterLeague_Player
    VMSleep 48
    FadeOutBlack
    FadeWait
    ActorCommandWait
    EvCameraWait
    EvCameraEnd
    RTReserveScript SCRIPT_ID(PokemonLeague_Event_CameraPlaceName)
    MapChangeCore ZONE_POKEMON_LEAGUE, 32, 0, 60, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VictoryRoad2_Movement_EnterLeague_Player:
    Move MOVEMENT_WALK_UP_8F, 8
    MoveEnd
