#include "asm/field_script.inc"
#include "text/script/victory_road_22.h"

    ScriptEntry VictoryRoad22_Init_Setup
    ScriptEntry VictoryRoad22_Trigger_FleeingPokemon
    ScriptEntry VictoryRoad22_Init_Position
    ScriptEntry VictoryRoad22_Npc_BlockingPokemon
    ScriptEntry VictoryRoad22_Trigger_FleeingPokemon_2
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

VictoryRoad22_Init_Setup:
    VMHalt

VictoryRoad22_Init_Position:
    VMStackPush EVENT_WORK_VICTORY_ROAD_FLEEING_POKEMON_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_004F
    ActorSetGPosition 9, 35, 2, 32, 1
    VMJump L_006E

L_004F:
    VMStackPush EVENT_WORK_VICTORY_ROAD_FLEEING_POKEMON_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_006E
    ActorSetGPosition 9, 30, 2, 33, 2

L_006E:
    VMHalt

VictoryRoad22_Trigger_FleeingPokemon:
    ActorsPauseAll
    ActorCommandExec 255, VictoryRoad22_Movement_FleeingPokemon_Player
    ActorCommandWait
    PVPlay 571, 0
    // "Kwaaaaan!"
    ActorMessage MSGFILE_SCRIPT, VictoryRoad22_Text_Kwaaaaan, 9, 0, 0
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorWalkRoute 9, 44, 19, 1, 6, 0
    ActorCommandWait
    ActorCommandExec 9, VictoryRoad22_Movement_FleeingPokemon_Npc9
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 9
    SEWait
    WorkSetConst EVENT_WORK_VICTORY_ROAD_FLEEING_POKEMON_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VictoryRoad22_Trigger_FleeingPokemon_2:
    ActorsPauseAll
    PVPlay 571, 0
    // "Kwaaaaan!"
    ActorMessage MSGFILE_SCRIPT, VictoryRoad22_Text_Kwaaaaan, 9, 0, 0
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorWalkRoute 9, 35, 32, 1, 6, 0
    ActorCommandWait
    ActorCommandExec 9, VictoryRoad22_Movement_FleeingPokemon_Npc9
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 9
    SEWait
    WorkSetConst EVENT_WORK_VICTORY_ROAD_FLEEING_POKEMON_STATE, 3
    FlagSet EVENT_FLAG_VICTORY_ROAD_22_HIDE_BLOCKING_POKEMON
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

VictoryRoad22_Movement_FleeingPokemon_Npc9:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

VictoryRoad22_Movement_FleeingPokemon_Player:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

VictoryRoad22_Npc_BlockingPokemon:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 571, 0
    // "Kwaaan!"
    ActorMessage MSGFILE_SCRIPT, VictoryRoad22_Text_Kwaaan, 9, 0, 0
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    // "The Pokémon won't move.\nIt might be protecting something..."
    SystemMessage VictoryRoad22_Text_PokemonWontMoveMight, 2
    LastKeyWait
    SystemMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
