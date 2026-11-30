#include "asm/field_script.inc"
#include "text/script/unity_tower_3.h"

    ScriptEntry UnityTower3_Init_VisitorFlags
    ScriptEntry UnityTower3_Npc_Policeman
    ScriptEntry UnityTower3_Npc_Visitor
    ScriptEntry UnityTower3_Npc_Visitor_2
    ScriptEntry UnityTower3_Npc_Visitor_3
    ScriptEntry UnityTower3_Npc_Visitor_4
    ScriptEntry UnityTower3_Npc_Visitor_5
    ScriptEntry UnityTower3_Bg_Exit
    ScriptEntry UnityTower3_Event_ElevatorArrive
    ScriptEntry UnityTower3_Npc_Attendant
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0

UnityTower3_Init_VisitorFlags:
    WorkSetConst 0x8021, 0
    UnityTowerGetTrainerClass 0, EVENT_WORK_0x4020
    UnityTowerGetTrainerClass 1, EVENT_WORK_0x4021
    UnityTowerGetTrainerClass 2, EVENT_WORK_0x4022
    UnityTowerGetTrainerClass 3, EVENT_WORK_0x4023
    UnityTowerGetTrainerClass 4, EVENT_WORK_0x4024
    FlagSet EVENT_FLAG_HIDE_UNITY_TOWER_VISITOR_1
    FlagSet EVENT_FLAG_HIDE_UNITY_TOWER_VISITOR_2
    FlagSet EVENT_FLAG_HIDE_UNITY_TOWER_VISITOR_3
    FlagSet EVENT_FLAG_HIDE_UNITY_TOWER_VISITOR_4
    FlagSet EVENT_FLAG_HIDE_UNITY_TOWER_VISITOR_5
    UnityTowerGetStateParam 0, 0x8021
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_0085
    FlagReset EVENT_FLAG_HIDE_UNITY_TOWER_VISITOR_1

L_0085:
    VMStackPush 0x8021
    VMStackPushConst 1
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_009C
    FlagReset EVENT_FLAG_HIDE_UNITY_TOWER_VISITOR_2

L_009C:
    VMStackPush 0x8021
    VMStackPushConst 2
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_00B3
    FlagReset EVENT_FLAG_HIDE_UNITY_TOWER_VISITOR_3

L_00B3:
    VMStackPush 0x8021
    VMStackPushConst 3
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_00CA
    FlagReset EVENT_FLAG_HIDE_UNITY_TOWER_VISITOR_4

L_00CA:
    VMStackPush 0x8021
    VMStackPushConst 4
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_00E1
    FlagReset EVENT_FLAG_HIDE_UNITY_TOWER_VISITOR_5

L_00E1:
    VMHalt

UnityTower3_Event_ElevatorArrive:
    ActorsPauseAll
    VMCall L_03CC
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UnityTower3_Bg_Exit:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorCommandExec 6, UnityTower3_Movement_Exit_Npc6
    ActorCommandWait
    ActorCommandExec 255, UnityTower3_Movement_Exit_Player
    ActorCommandWait
    VMCall L_0117
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0117:
    WorkSetConst 0x8022, 0
    // "Return to the entrance?"
    ActorMessage MSGFILE_SCRIPT, UnityTower3_Text_ReturnEntrance, 6, 2, 0
    ListMenuAnchorTopRight 31, 1, 0, 1, 32802
    ListMenuAdd 65, 65535, 0
    ListMenuAdd 66, 65535, 1
    ListMenuAdd 67, 65535, 2
    ListMenuShow
    ActorMessageClose
    VMStackPush 0x8022
    VMStackPushConst 65534
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_024E
    WorkCmpConst 0x8022, 0
    VMJumpIf CMP_EQ, L_0174
    VMJump L_01A8

L_0174:
    VMCall L_03FA
    RTReserveScript SCRIPT_ID(UnityTower2_Event_ElevatorArrive)
    SEPlay SEQ_SE_FLD_23
    FadeOutBlackQ
    FadeWait
    MapChangeCore ZONE_UNITY_TOWER_2, 14, 0, 5, 1
    FadeInBlackQ
    FadeWait
    VMSleep 60
    SEStop
    SEPlay SEQ_SE_FLD_87
    SEWait
    VMJump L_024E

L_01A8:
    WorkCmpConst 0x8022, 1
    VMJumpIf CMP_EQ, L_01BB
    VMJump L_024E

L_01BB:
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    UnityTowerGetStateParam 2, 0x8023
    FadeOutBlackQ
    FadeWait
    FieldClose
    UnityTowerCallFloorSelect 0x8023, 0x8024, 0x8025, 0x8010
    FieldOpen
    FadeInBlackQ
    FadeWait
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0236
    VMCall L_03FA
    UnityTowerSetFloor 0x8025, 0x8024
    WorkSetConst EVENT_WORK_UNITY_TOWER_ELEVATOR_STATE, 1
    RTReserveScript SCRIPT_ID(UnityTower3_Event_ElevatorArrive)
    SEPlay SEQ_SE_FLD_23
    FadeOutBlackQ
    FadeWait
    MapChangeCore ZONE_UNITY_TOWER_3, 10, 0, 5, 1
    FadeInBlackQ
    FadeWait
    VMSleep 60
    SEStop
    SEPlay SEQ_SE_FLD_87
    SEWait

L_0236:
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    VMJump L_024E

L_024E:
    VMReturn

UnityTower3_Npc_Policeman:
    ActorsPauseAll
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8028, 0
    WorkSetConst 0x8029, 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    UnityTowerGetStateParam 0, 0x8026
    UnityTowerGetStateParam 2, 0x8028
    UnityTowerGetStateParam 1, 0x8029
    WordSetCountry 0, 0x8029
    VMStackPush 0x8026
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_02C5
    VMStackPush 0x8028
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02B9
    WorkSetConst 0x8027, 1
    VMJump L_02BF

L_02B9:
    WorkSetConst 0x8027, 0

L_02BF:
    VMJump L_02EA

L_02C5:
    VMStackPush 0x8028
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02E4
    WorkSetConst 0x8027, 3
    VMJump L_02EA

L_02E4:
    WorkSetConst 0x8027, 2

L_02EA:
    WordSetNumber 2, 0x8028, 3
    ParentActorMessage MSGFILE_SCRIPT, 0x8027, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UnityTower3_Npc_Attendant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMCall L_0117
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UnityTower3_Npc_Visitor:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 0
    VMCall L_037D
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UnityTower3_Npc_Visitor_2:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    VMCall L_037D
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UnityTower3_Npc_Visitor_3:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 2
    VMCall L_037D
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UnityTower3_Npc_Visitor_4:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 3
    VMCall L_037D
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UnityTower3_Npc_Visitor_5:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 4
    VMCall L_037D
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_037D:
    WorkSetConst 0x802a, 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    UnityTowerGetVisitorParam EVENT_WORK_LOCAL_00, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03B4
    MarkPartnerCandidate EVENT_WORK_LOCAL_00
    UnityTowerInitVisitorMessage EVENT_WORK_LOCAL_00, 1, 0x802a
    VMJump L_03BC

L_03B4:
    UnityTowerInitVisitorMessage EVENT_WORK_LOCAL_00, 0, 0x802a

L_03BC:
    ParentActorMessage MSGFILE_SCRIPT, 0x802a, 0, 0
    LastKeyWait
    ActorMessageClose
    VMReturn

L_03CC:
    BMCreateHandleByGPosition 0x8020, 1, 10, 6
    BMHndAudioVisualAnimPlay 0x8020, 0
    BMHndAnimWait 0x8020
    ActorCommandExec 255, UnityTower3_Movement_Visitor_5_Player_1
    ActorCommandWait
    BMHndAudioVisualAnimPlay 0x8020, 1
    BMHndAnimWait 0x8020
    BMReleaseHandle 0x8020
    VMReturn

L_03FA:
    BMCreateHandleByGPosition 0x8020, 1, 10, 6
    BMHndAudioVisualAnimPlay 0x8020, 0
    BMHndAnimWait 0x8020
    WorkSetConst 0x802b, 0
    WorkSetConst 0x802c, 0
    PlayerGetGPosition 0x802b, 0x802c
    WorkCmpConst 0x802b, 8
    VMJumpIf CMP_EQ, L_0433
    VMJump L_0441

L_0433:
    ActorCommandExec 255, UnityTower3_Movement_Visitor_5_Player_2
    VMJump L_0483

L_0441:
    WorkCmpConst 0x802b, 9
    VMJumpIf CMP_EQ, L_0454
    VMJump L_0462

L_0454:
    ActorCommandExec 255, UnityTower3_Movement_Visitor_5_Player_3
    VMJump L_0483

L_0462:
    WorkCmpConst 0x802b, 10
    VMJumpIf CMP_EQ, L_0475
    VMJump L_0483

L_0475:
    ActorCommandExec 255, UnityTower3_Movement_Visitor_5_Player_4
    VMJump L_0483

L_0483:
    WorkSetConst 0x802c, 0
    WorkSetConst 0x802b, 0
    ActorCommandWait
    BMHndAudioVisualAnimPlay 0x8020, 1
    BMHndAnimWait 0x8020
    BMReleaseHandle 0x8020
    VMReturn
    .balign 4, 0

UnityTower3_Movement_Visitor_5_Player_1:
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

UnityTower3_Movement_Visitor_5_Player_4:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

UnityTower3_Movement_Visitor_5_Player_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 3
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

UnityTower3_Movement_Visitor_5_Player_3:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 3
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

UnityTower3_Movement_Exit_Npc6:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

UnityTower3_Movement_Exit_Player:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
