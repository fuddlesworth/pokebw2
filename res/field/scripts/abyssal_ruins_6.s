#include "asm/field_script.inc"
#include "text/script/abyssal_ruins_6.h"

    ScriptEntry AbyssalRuins6_Trigger_Step1
    ScriptEntry AbyssalRuins6_Trigger_Step2
    ScriptEntry AbyssalRuins6_Trigger_Step3
    ScriptEntry AbyssalRuins6_Trigger_Step4
    ScriptEntry AbyssalRuins6_Trigger_Step5
    ScriptEntry AbyssalRuins6_Trigger_Step6
    ScriptEntry AbyssalRuins6_Trigger_Step7
    ScriptEntry AbyssalRuins6_Trigger_WallPuzzleStep
    ScriptEntry AbyssalRuins6_Trigger_ClimbToAbyssalRuins7
    ScriptEntry AbyssalRuins6_Trigger_ClimbToAbyssalRuins7LooksLike
    ScriptEntry AbyssalRuins6_Event_FadeInAfterClimb
    ScriptEntry AbyssalRuins6_Trigger_ClimbToAbyssalRuins5
    ScriptEntry AbyssalRuins6_Event_FadeInAfterClimbDown
    ScriptEntry AbyssalRuins6_Init_PlaceActors
    ScriptEntry AbyssalRuins6_Init_EnterPlaceSign
    ScriptEntry AbyssalRuins6_Init_Setup
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0

AbyssalRuins6_Init_Setup:
    VMStackPush EVENT_WORK_ABYSSAL_RUINS_PROGRESS_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0067
    WorkSetConst EVENT_WORK_ABYSSAL_RUINS_PROGRESS_STATE, 3

L_0067:
    VMHalt

AbyssalRuins6_Init_PlaceActors:
    VMStackPushFlag EVENT_FLAG_ABYSSAL_RUINS_WALL_A_MOVED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0094
    ActorSetGPosition 0, 13, 3, 24, 1
    ActorSetGPosition 1, 11, 3, 23, 1

L_0094:
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_UP_2F, 3
    MoveEnd

AbyssalRuins6_Init_EnterPlaceSign:
    VMStackPushFlag EVENT_FLAG_ABYSSAL_RUINS_WALL_A_MOVED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00CB
    ActorSetGPosition 0, 13, 3, 24, 1
    ActorSetGPosition 1, 11, 3, 23, 1

L_00CB:
    VMHalt

L_00CD:
    SEPlay SEQ_SE_MESSAGE
    MessagePlaceSignFont4 0x8020, 0
    VMStackPush EVENT_WORK_ABYSSAL_RUINS_PROGRESS_STATE
    VMStackPushConst 2
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_00F2
    MessagePlaceSignClose
    MessagePlaceSign 0x8021, 0

L_00F2:
    MessagePlaceSignClose
    VMReturn

AbyssalRuins6_Trigger_Step1:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 10
    VMCall L_00CD
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins6_Trigger_Step2:
    ActorsPauseAll
    WorkSetConst 0x8020, 1
    WorkSetConst 0x8021, 11
    VMCall L_00CD
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins6_Trigger_Step3:
    ActorsPauseAll
    WorkSetConst 0x8020, 2
    WorkSetConst 0x8021, 12
    VMCall L_00CD
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins6_Trigger_Step4:
    ActorsPauseAll
    WorkSetConst 0x8020, 3
    WorkSetConst 0x8021, 13
    VMCall L_00CD
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins6_Trigger_Step5:
    ActorsPauseAll
    WorkSetConst 0x8020, 4
    WorkSetConst 0x8021, 14
    VMCall L_00CD
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins6_Trigger_Step6:
    ActorsPauseAll
    WorkSetConst 0x8020, 5
    WorkSetConst 0x8021, 15
    VMCall L_00CD
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins6_Trigger_Step7:
    ActorsPauseAll
    WorkSetConst 0x8020, 6
    WorkSetConst 0x8021, 16
    VMCall L_00CD
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins6_Trigger_WallPuzzleStep:
    ActorsPauseAll
    WorkSetConst 0x8020, 7
    WorkSetConst 0x8021, 17
    VMCall L_00CD
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins6_Trigger_ClimbToAbyssalRuins7:
    ActorsPauseAll
    // "It looks like you can climb up here![f000]븁\u0000\nWill you proceed to the upper floor?"
    SystemMessage AbyssalRuins6_Text_LooksLikeCanClimb, 2
    YesNoWindow 0x8010
    SystemMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0265
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    PlayerGetGPosition 0x8022, 0x8023
    WorkCmpConst 0x8023, 20
    VMJumpIf CMP_EQ, L_020C
    VMJump L_021A

L_020C:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_1
    VMJump L_023B

L_021A:
    WorkCmpConst 0x8023, 21
    VMJumpIf CMP_EQ, L_022D
    VMJump L_023B

L_022D:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_2
    VMJump L_023B

L_023B:
    ActorCommandWait
    PlayerMoveToYAsync 0, 60, 64, 1
    VMSleep 40
    FadeOutBlack
    FadeWait
    RTReserveScript SCRIPT_ID(AbyssalRuins7_Event_FadeInAfterClimb)
    MapChangeCore ZONE_ABYSSAL_RUINS_7, 12, 3, 20, 3
    VMJump L_02FB

L_0265:
    WorkSetConst 0x8024, 0
    PlayerGetDirection 0x8024
    WorkCmpConst 0x8024, 0
    VMJumpIf CMP_EQ, L_0282
    VMJump L_0292

L_0282:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_3
    ActorCommandWait
    VMJump L_02FB

L_0292:
    WorkCmpConst 0x8024, 1
    VMJumpIf CMP_EQ, L_02A5
    VMJump L_02B5

L_02A5:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_4
    ActorCommandWait
    VMJump L_02FB

L_02B5:
    WorkCmpConst 0x8024, 2
    VMJumpIf CMP_EQ, L_02C8
    VMJump L_02D8

L_02C8:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_5
    ActorCommandWait
    VMJump L_02FB

L_02D8:
    WorkCmpConst 0x8024, 3
    VMJumpIf CMP_EQ, L_02EB
    VMJump L_02FB

L_02EB:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_6
    ActorCommandWait
    VMJump L_02FB

L_02FB:
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8022, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_1:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

AbyssalRuins6_Trigger_ClimbToAbyssalRuins7LooksLike:
    ActorsPauseAll
    // "It looks like you can climb up here![f000]븁\u0000\nWill you proceed to the upper floor?"
    SystemMessage AbyssalRuins6_Text_LooksLikeCanClimb, 2
    YesNoWindow 0x8010
    SystemMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03CB
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    PlayerGetGPosition 0x8025, 0x8026
    WorkCmpConst 0x8026, 32
    VMJumpIf CMP_EQ, L_0372
    VMJump L_0380

L_0372:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins7LooksLike_Player_1
    VMJump L_03A1

L_0380:
    WorkCmpConst 0x8026, 33
    VMJumpIf CMP_EQ, L_0393
    VMJump L_03A1

L_0393:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins7LooksLike_Player_2
    VMJump L_03A1

L_03A1:
    ActorCommandWait
    PlayerMoveToYAsync 0, 60, 64, 1
    VMSleep 40
    FadeOutBlack
    FadeWait
    RTReserveScript SCRIPT_ID(AbyssalRuins7_Event_FadeInAfterClimb)
    MapChangeCore ZONE_ABYSSAL_RUINS_7, 12, 3, 32, 3
    VMJump L_0461

L_03CB:
    WorkSetConst 0x8027, 0
    PlayerGetDirection 0x8027
    WorkCmpConst 0x8027, 0
    VMJumpIf CMP_EQ, L_03E8
    VMJump L_03F8

L_03E8:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_3
    ActorCommandWait
    VMJump L_0461

L_03F8:
    WorkCmpConst 0x8027, 1
    VMJumpIf CMP_EQ, L_040B
    VMJump L_041B

L_040B:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_4
    ActorCommandWait
    VMJump L_0461

L_041B:
    WorkCmpConst 0x8027, 2
    VMJumpIf CMP_EQ, L_042E
    VMJump L_043E

L_042E:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_5
    ActorCommandWait
    VMJump L_0461

L_043E:
    WorkCmpConst 0x8027, 3
    VMJumpIf CMP_EQ, L_0451
    VMJump L_0461

L_0451:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_6
    ActorCommandWait
    VMJump L_0461

L_0461:
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8025, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_3:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_4:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_5:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_6:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

AbyssalRuins6_Movement_ClimbToAbyssalRuins7LooksLike_Player_1:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

AbyssalRuins6_Movement_ClimbToAbyssalRuins7LooksLike_Player_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

AbyssalRuins6_Event_FadeInAfterClimb:
    ActorsPauseAll
    SEPlay SEQ_SE_KAIDAN
    SEWait
    ActorCommandExec 255, AbyssalRuins6_Movement_FadeInAfterClimb_Player
    FadeInBlack
    FadeWait
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins6_Movement_FadeInAfterClimb_Player:
    Move MOVEMENT_WALK_DOWN_16F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

AbyssalRuins6_Event_FadeInAfterClimbDown:
    ActorsPauseAll
    SEPlay SEQ_SE_KAIDAN
    SEWait
    ActorCommandExec 255, AbyssalRuins6_Movement_FadeInAfterClimbDown_Player
    FadeInBlack
    FadeWait
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins6_Movement_FadeInAfterClimbDown_Player:
    Move MOVEMENT_WALK_LEFT_16F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

AbyssalRuins6_Trigger_ClimbToAbyssalRuins5:
    ActorsPauseAll
    // "It looks like you can climb down here![f000]븁\u0000\nWill you return to the lower floor?"
    SystemMessage AbyssalRuins6_Text_LooksLikeCanClimb_2, 2
    YesNoWindow 0x8010
    SystemMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05E5
    WorkSetConst 0x8028, 0
    WorkSetConst 0x8029, 0
    PlayerGetGPosition 0x8028, 0x8029
    WorkCmpConst 0x8028, 29
    VMJumpIf CMP_EQ, L_054A
    VMJump L_0558

L_054A:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins5_Player_1
    VMJump L_05BB

L_0558:
    WorkCmpConst 0x8028, 30
    VMJumpIf CMP_EQ, L_056B
    VMJump L_0579

L_056B:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins5_Player_2
    VMJump L_05BB

L_0579:
    WorkCmpConst 0x8028, 31
    VMJumpIf CMP_EQ, L_058C
    VMJump L_05BB

L_058C:
    VMStackPush 0x8029
    VMStackPushConst 32
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05AD
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins5_Player_3
    VMJump L_05B5

L_05AD:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins5_Player_4

L_05B5:
    VMJump L_05BB

L_05BB:
    ActorCommandWait
    PlayerMoveToYAsync 0, 60, 64, 0
    VMSleep 40
    FadeOutBlack
    FadeWait
    RTReserveScript SCRIPT_ID(AbyssalRuins5_Event_FadeInAfterClimb)
    MapChangeCore ZONE_ABYSSAL_RUINS_5, 81, 3, 75, 1
    VMJump L_067B

L_05E5:
    WorkSetConst 0x802a, 0
    PlayerGetDirection 0x802a
    WorkCmpConst 0x802a, 0
    VMJumpIf CMP_EQ, L_0602
    VMJump L_0612

L_0602:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_3
    ActorCommandWait
    VMJump L_067B

L_0612:
    WorkCmpConst 0x802a, 1
    VMJumpIf CMP_EQ, L_0625
    VMJump L_0635

L_0625:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_4
    ActorCommandWait
    VMJump L_067B

L_0635:
    WorkCmpConst 0x802a, 2
    VMJumpIf CMP_EQ, L_0648
    VMJump L_0658

L_0648:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_5
    ActorCommandWait
    VMJump L_067B

L_0658:
    WorkCmpConst 0x802a, 3
    VMJumpIf CMP_EQ, L_066B
    VMJump L_067B

L_066B:
    ActorCommandExec 255, AbyssalRuins6_Movement_ClimbToAbyssalRuins7_Player_6
    ActorCommandWait
    VMJump L_067B

L_067B:
    WorkSetConst 0x802a, 0
    WorkSetConst 0x8029, 0
    WorkSetConst 0x8028, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

AbyssalRuins6_Movement_ClimbToAbyssalRuins5_Player_1:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

AbyssalRuins6_Movement_ClimbToAbyssalRuins5_Player_2:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

AbyssalRuins6_Movement_ClimbToAbyssalRuins5_Player_3:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

AbyssalRuins6_Movement_ClimbToAbyssalRuins5_Player_4:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
