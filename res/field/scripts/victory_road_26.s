#include "asm/field_script.inc"
#include "text/script/victory_road_26.h"

    ScriptEntry VictoryRoad26_Init_Reset
    ScriptEntry VictoryRoad26_Trigger_FleeingPokemon
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

VictoryRoad26_Init_Reset:
    VMStackPush EVENT_WORK_VICTORY_ROAD_FLEEING_POKEMON_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0033
    FlagReset EVENT_FLAG_VICTORY_ROAD_26_HIDE_FLEEING_POKEMON

L_0033:
    VMHalt

VictoryRoad26_Trigger_FleeingPokemon:
    ActorsPauseAll
    PVPlay 571, 0
    // "Kwaaaaan!"
    ActorMessage MSGFILE_SCRIPT, VictoryRoad26_Text_Kwaaaaan, 0, 0, 0
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorWalkRoute 0, 4, 7, 1, 6, 1
    ActorCommandWait
    ActorWalkRoute 0, 28, 7, 1, 6, 0
    ActorCommandWait
    ActorDelete 0
    WorkSetConst EVENT_WORK_VICTORY_ROAD_FLEEING_POKEMON_STATE, 4
    FlagSet EVENT_FLAG_VICTORY_ROAD_26_HIDE_FLEEING_POKEMON
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
