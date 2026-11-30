#include "asm/field_script.inc"
#include "text/script/abyssal_ruins_7.h"

    ScriptEntry AbyssalRuins7_Trigger_Step1
    ScriptEntry AbyssalRuins7_Trigger_Step2
    ScriptEntry AbyssalRuins7_Trigger_Step3
    ScriptEntry AbyssalRuins7_Trigger_Step4
    ScriptEntry AbyssalRuins7_Trigger_WallPuzzleStep
    ScriptEntry AbyssalRuins7_Trigger_ClimbToRuins8Medal
    ScriptEntry AbyssalRuins7_Event_FadeInAfterClimb
    ScriptEntry AbyssalRuins7_Trigger_ClimbToAbyssalRuins6
    ScriptEntry AbyssalRuins7_Trigger_ClimbToAbyssalRuins6LooksLike
    ScriptEntry AbyssalRuins7_Event_FadeInAfterClimbDown
    ScriptEntry AbyssalRuins7_Init_PlaceActors
    ScriptEntry AbyssalRuins7_Init_EnterPlaceSign
    ScriptEntry AbyssalRuins7_Init_Setup
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0

AbyssalRuins7_Init_Setup:
    VMStackPush EVENT_WORK_ABYSSAL_RUINS_PROGRESS_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_005B
    WorkSetConst EVENT_WORK_ABYSSAL_RUINS_PROGRESS_STATE, 4

L_005B:
    VMHalt

AbyssalRuins7_Init_PlaceActors:
    VMStackPushFlag EVENT_FLAG_ABYSSAL_RUINS_WALL_B_MOVED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0088
    ActorSetGPosition 0, 44, 3, 26, 1
    ActorSetGPosition 1, 44, 3, 26, 1

L_0088:
    VMHalt

AbyssalRuins7_Init_EnterPlaceSign:
    VMStackPushFlag EVENT_FLAG_ABYSSAL_RUINS_WALL_B_MOVED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00B5
    ActorSetGPosition 0, 44, 3, 26, 1
    ActorSetGPosition 1, 44, 3, 26, 1

L_00B5:
    VMHalt

L_00B7:
    SEPlay SEQ_SE_MESSAGE
    MessagePlaceSignFont4 0x8020, 0
    VMStackPush EVENT_WORK_ABYSSAL_RUINS_PROGRESS_STATE
    VMStackPushConst 2
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_00DC
    MessagePlaceSignClose
    MessagePlaceSign 0x8021, 0

L_00DC:
    MessagePlaceSignClose
    VMReturn

AbyssalRuins7_Trigger_Step1:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 7
    VMCall L_00B7
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins7_Trigger_Step2:
    ActorsPauseAll
    WorkSetConst 0x8020, 1
    WorkSetConst 0x8021, 8
    VMCall L_00B7
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins7_Trigger_Step3:
    ActorsPauseAll
    WorkSetConst 0x8020, 2
    WorkSetConst 0x8021, 9
    VMCall L_00B7
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins7_Trigger_Step4:
    ActorsPauseAll
    WorkSetConst 0x8020, 3
    WorkSetConst 0x8021, 10
    VMCall L_00B7
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins7_Trigger_WallPuzzleStep:
    ActorsPauseAll
    WorkSetConst 0x8020, 4
    WorkSetConst 0x8021, 11
    VMCall L_00B7
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins7_Trigger_ClimbToRuins8Medal:
    ActorsPauseAll
    // "It looks like you can climb up here![f000]븁\u0000\nWill you proceed to the upper floor?"
    SystemMessage AbyssalRuins7_Text_LooksLikeCanClimb, 2
    YesNoWindow 0x8010
    SystemMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0226
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    PlayerGetGPosition 0x8022, 0x8023
    WorkCmpConst 0x8022, 41
    VMJumpIf CMP_EQ, L_01A8
    VMJump L_01B6

L_01A8:
    ActorCommandExec 255, AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_1
    VMJump L_01F8

L_01B6:
    WorkCmpConst 0x8022, 42
    VMJumpIf CMP_EQ, L_01C9
    VMJump L_01D7

L_01C9:
    ActorCommandExec 255, AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_2
    VMJump L_01F8

L_01D7:
    WorkCmpConst 0x8022, 43
    VMJumpIf CMP_EQ, L_01EA
    VMJump L_01F8

L_01EA:
    ActorCommandExec 255, AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_3
    VMJump L_01F8

L_01F8:
    ActorCommandWait
    PlayerMoveToYAsync 0, 60, 64, 1
    VMSleep 40
    FadeOutBlack
    FadeWait
    RTReserveScript SCRIPT_ID(AbyssalRuins8_Event_FadeInPlaceSign)
    MapChangeCore ZONE_ABYSSAL_RUINS_8, 13, 3, 22, 0
    MedalGive 100
    VMJump L_02BC

L_0226:
    WorkSetConst 0x8024, 0
    PlayerGetDirection 0x8024
    WorkCmpConst 0x8024, 0
    VMJumpIf CMP_EQ, L_0243
    VMJump L_0253

L_0243:
    ActorCommandExec 255, AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_4
    ActorCommandWait
    VMJump L_02BC

L_0253:
    WorkCmpConst 0x8024, 1
    VMJumpIf CMP_EQ, L_0266
    VMJump L_0276

L_0266:
    ActorCommandExec 255, AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_5
    ActorCommandWait
    VMJump L_02BC

L_0276:
    WorkCmpConst 0x8024, 2
    VMJumpIf CMP_EQ, L_0289
    VMJump L_0299

L_0289:
    ActorCommandExec 255, AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_6
    ActorCommandWait
    VMJump L_02BC

L_0299:
    WorkCmpConst 0x8024, 3
    VMJumpIf CMP_EQ, L_02AC
    VMJump L_02BC

L_02AC:
    ActorCommandExec 255, AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_7
    ActorCommandWait
    VMJump L_02BC

L_02BC:
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8022, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_1:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_2:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_3:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_4:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_5:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_6:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_7:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

AbyssalRuins7_Event_FadeInAfterClimb:
    ActorsPauseAll
    SEPlay SEQ_SE_KAIDAN
    SEWait
    ActorCommandExec 255, AbyssalRuins7_Movement_FadeInAfterClimb_Player
    FadeInBlack
    FadeExWait
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins7_Movement_FadeInAfterClimb_Player:
    Move MOVEMENT_WALK_RIGHT_16F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

AbyssalRuins7_Event_FadeInAfterClimbDown:
    ActorsPauseAll
    SEPlay SEQ_SE_KAIDAN
    SEWait
    ActorCommandExec 255, AbyssalRuins7_Movement_FadeInAfterClimbDown_Player
    FadeInBlack
    FadeExWait
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins7_Movement_FadeInAfterClimbDown_Player:
    Move MOVEMENT_WALK_DOWN_16F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

AbyssalRuins7_Trigger_ClimbToAbyssalRuins6:
    ActorsPauseAll
    // "It looks like you can climb down here![f000]븁\u0000\nWill you return to the lower floor?"
    SystemMessage AbyssalRuins7_Text_LooksLikeCanClimb_2, 2
    YesNoWindow 0x8010
    SystemMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03BF
    ActorCommandExec 255, AbyssalRuins7_Movement_ClimbToAbyssalRuins6_Player
    ActorCommandWait
    PlayerMoveToYAsync 0, 60, 64, 0
    VMSleep 40
    FadeOutBlack
    FadeWait
    RTReserveScript SCRIPT_ID(AbyssalRuins6_Event_FadeInAfterClimbDown)
    MapChangeCore ZONE_ABYSSAL_RUINS_6, 15, 3, 20, 2
    VMJump L_0455

L_03BF:
    WorkSetConst 0x8025, 0
    PlayerGetDirection 0x8025
    WorkCmpConst 0x8025, 0
    VMJumpIf CMP_EQ, L_03DC
    VMJump L_03EC

L_03DC:
    ActorCommandExec 255, AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_4
    ActorCommandWait
    VMJump L_0455

L_03EC:
    WorkCmpConst 0x8025, 1
    VMJumpIf CMP_EQ, L_03FF
    VMJump L_040F

L_03FF:
    ActorCommandExec 255, AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_5
    ActorCommandWait
    VMJump L_0455

L_040F:
    WorkCmpConst 0x8025, 2
    VMJumpIf CMP_EQ, L_0422
    VMJump L_0432

L_0422:
    ActorCommandExec 255, AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_6
    ActorCommandWait
    VMJump L_0455

L_0432:
    WorkCmpConst 0x8025, 3
    VMJumpIf CMP_EQ, L_0445
    VMJump L_0455

L_0445:
    ActorCommandExec 255, AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_7
    ActorCommandWait
    VMJump L_0455

L_0455:
    WorkSetConst 0x8025, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

AbyssalRuins7_Movement_ClimbToAbyssalRuins6_Player:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

AbyssalRuins7_Trigger_ClimbToAbyssalRuins6LooksLike:
    ActorsPauseAll
    // "It looks like you can climb down here![f000]븁\u0000\nWill you return to the lower floor?"
    SystemMessage AbyssalRuins7_Text_LooksLikeCanClimb_2, 2
    YesNoWindow 0x8010
    SystemMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04BF
    ActorCommandExec 255, AbyssalRuins7_Movement_ClimbToAbyssalRuins6_Player
    ActorCommandWait
    PlayerMoveToYAsync 0, 60, 64, 0
    VMSleep 40
    FadeOutBlack
    FadeWait
    RTReserveScript SCRIPT_ID(AbyssalRuins6_Event_FadeInAfterClimbDown)
    MapChangeCore ZONE_ABYSSAL_RUINS_6, 15, 3, 32, 2
    VMJump L_0555

L_04BF:
    WorkSetConst 0x8026, 0
    PlayerGetDirection 0x8026
    WorkCmpConst 0x8026, 0
    VMJumpIf CMP_EQ, L_04DC
    VMJump L_04EC

L_04DC:
    ActorCommandExec 255, AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_4
    ActorCommandWait
    VMJump L_0555

L_04EC:
    WorkCmpConst 0x8026, 1
    VMJumpIf CMP_EQ, L_04FF
    VMJump L_050F

L_04FF:
    ActorCommandExec 255, AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_5
    ActorCommandWait
    VMJump L_0555

L_050F:
    WorkCmpConst 0x8026, 2
    VMJumpIf CMP_EQ, L_0522
    VMJump L_0532

L_0522:
    ActorCommandExec 255, AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_6
    ActorCommandWait
    VMJump L_0555

L_0532:
    WorkCmpConst 0x8026, 3
    VMJumpIf CMP_EQ, L_0545
    VMJump L_0555

L_0545:
    ActorCommandExec 255, AbyssalRuins7_Movement_ClimbToRuins8Medal_Player_7
    ActorCommandWait
    VMJump L_0555

L_0555:
    WorkSetConst 0x8026, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
