#include "asm/field_script.inc"
#include "text/script/bridge_gate_gate_3.h"

    ScriptEntry BridgeGateGate3_Init_PlaceActors
    ScriptEntry BridgeGateGate3_Npc_Youngster
    ScriptEntry BridgeGateGate3_Npc_BackersF
    ScriptEntry BridgeGateGate3_Npc_BackersBridgeHalted
    ScriptEntry BridgeGateGate3_Trigger_BridgeHalted
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

BridgeGateGate3_Init_PlaceActors:
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0047
    ActorSetGPosition 2, 3, 0, 8, 3

L_0047:
    VMHalt

BridgeGateGate3_Npc_Youngster:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When you've crossed\nall of the bridges in Unova,[f000]븀\u0000\nsomething really cool will appear![f000]븁\u0000\nIf I spread this rumor, I wonder\nif it'll become an urban legend..."
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate3_Text_WhenYouveCrossedAll, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate3_Npc_BackersF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Some Trainers take a Pokémon\ncalled Rotom into the storeroom[f000]븀\u0000\nof Shopping Mall Nine.[f000]븀\u0000\nI wonder what they're doing..."
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate3_Text_SomeTrainersTakePokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate3_Npc_BackersBridgeHalted:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00B0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Halt![f000]븁\u0000\nThe Tubeline Bridge is currently\nundergoing a test to see how[f000]븀\u0000\nmany people it can hold![f000]븁\u0000\nThat's right! I can't let any\nmore people in right now!"
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate3_Text_HaltTubelineBridgeCurrently, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_00C4

L_00B0:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The results of the test showed that\n4,934 people can be on the[f000]븀\u0000\nTubeline Bridge at one time."
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate3_Text_ResultsTestShowed4, 0, 0
    LastKeyWait
    ActorMessageClose

L_00C4:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate3_Trigger_BridgeHalted:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8022
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0101
    ActorCommandExec 2, BridgeGateGate3_Movement_BridgeHalted_BackersM_1
    VMSleep 40
    ActorCommandExec 255, BridgeGateGate3_Movement_BridgeHalted_Player_1
    ActorCommandWait
    VMJump L_012A

L_0101:
    VMStackPush 0x8022
    VMStackPushConst 9
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_012A
    ActorCommandExec 2, BridgeGateGate3_Movement_BridgeHalted_BackersM_2
    VMSleep 40
    ActorCommandExec 255, BridgeGateGate3_Movement_BridgeHalted_Player_2
    ActorCommandWait

L_012A:
    // "Halt![f000]븁\u0000\nThe Tubeline Bridge is currently\nundergoing a test to see how[f000]븀\u0000\nmany people it can hold![f000]븁\u0000\nThat's right! I can't let any\nmore people in right now![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, BridgeGateGate3_Text_HaltTubelineBridgeCurrently_2, 2, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 255, BridgeGateGate3_Movement_BridgeHalted_Player_3
    VMSleep 8
    ActorCommandExec 2, BridgeGateGate3_Movement_BridgeHalted_BackersM_3
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate3_Movement_BridgeHalted_BackersM_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

BridgeGateGate3_Movement_BridgeHalted_BackersM_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

BridgeGateGate3_Movement_BridgeHalted_BackersM_3:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

BridgeGateGate3_Movement_BridgeHalted_Player_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

BridgeGateGate3_Movement_BridgeHalted_Player_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

BridgeGateGate3_Movement_BridgeHalted_Player_3:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
