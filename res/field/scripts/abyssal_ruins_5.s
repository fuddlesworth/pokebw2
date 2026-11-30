#include "asm/field_script.inc"
#include "text/script/abyssal_ruins_5.h"

// Script plugin 5, from the zones that use this file

    ScriptEntry AbyssalRuins5_Trigger_Step1
    ScriptEntry AbyssalRuins5_Trigger_Step2
    ScriptEntry AbyssalRuins5_Trigger_Step3
    ScriptEntry AbyssalRuins5_Trigger_Step4
    ScriptEntry AbyssalRuins5_Trigger_Step5
    ScriptEntry AbyssalRuins5_Trigger_Step6
    ScriptEntry AbyssalRuins5_Trigger_Step7
    ScriptEntry AbyssalRuins5_Trigger_Step8
    ScriptEntry AbyssalRuins5_Trigger_Step9
    ScriptEntry AbyssalRuins5_Trigger_Step10
    ScriptEntry AbyssalRuins5_Trigger_Step11
    ScriptEntry AbyssalRuins5_Trigger_Step12
    ScriptEntry AbyssalRuins5_Trigger_Step13
    ScriptEntry AbyssalRuins5_Trigger_Step14
    ScriptEntry AbyssalRuins5_Trigger_Step15
    ScriptEntry AbyssalRuins5_Trigger_Step16
    ScriptEntry AbyssalRuins5_Trigger_Step17
    ScriptEntry AbyssalRuins5_Trigger_Step18
    ScriptEntry AbyssalRuins5_Trigger_WallPuzzleSign
    ScriptEntry AbyssalRuins5_Trigger_ClimbToAbyssalRuins6
    ScriptEntry AbyssalRuins5_Event_FadeInAfterClimb
    ScriptEntry AbyssalRuins5_Init_PlaceActors
    ScriptEntry AbyssalRuins5_Init_EnterPlaceSign
    ScriptEntry AbyssalRuins5_Init_Setup
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0

AbyssalRuins5_Init_Setup:
    VMStackPush EVENT_WORK_ABYSSAL_RUINS_PROGRESS_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0087
    WorkSetConst EVENT_WORK_ABYSSAL_RUINS_PROGRESS_STATE, 2

L_0087:
    VMHalt

AbyssalRuins5_Init_PlaceActors:
    VMStackPush EVENT_WORK_ABYSSAL_RUINS_5_WALL_PUZZLE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00B4
    ActorSetGPosition 0, 77, 3, 77, 1
    ActorSetGPosition 1, 77, 3, 77, 1

L_00B4:
    VMHalt

AbyssalRuins5_Init_EnterPlaceSign:
    VMStackPush EVENT_WORK_ABYSSAL_RUINS_5_WALL_PUZZLE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00E1
    ActorSetGPosition 0, 77, 3, 77, 1
    ActorSetGPosition 1, 77, 3, 77, 1

L_00E1:
    VMHalt

L_00E3:
    SEPlay SEQ_SE_MESSAGE
    MessagePlaceSignFont4 0x8020, 0
    VMStackPush EVENT_WORK_ABYSSAL_RUINS_PROGRESS_STATE
    VMStackPushConst 2
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0108
    MessagePlaceSignClose
    MessagePlaceSign 0x8021, 0

L_0108:
    MessagePlaceSignClose
    VMReturn

AbyssalRuins5_Trigger_Step1:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 22
    VMCall L_00E3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Trigger_Step2:
    ActorsPauseAll
    WorkSetConst 0x8020, 1
    WorkSetConst 0x8021, 23
    VMCall L_00E3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Trigger_Step3:
    ActorsPauseAll
    WorkSetConst 0x8020, 2
    WorkSetConst 0x8021, 24
    VMCall L_00E3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Trigger_Step4:
    ActorsPauseAll
    WorkSetConst 0x8020, 3
    WorkSetConst 0x8021, 25
    VMCall L_00E3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Trigger_Step5:
    ActorsPauseAll
    WorkSetConst 0x8020, 4
    WorkSetConst 0x8021, 26
    VMCall L_00E3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Trigger_Step6:
    ActorsPauseAll
    WorkSetConst 0x8020, 5
    WorkSetConst 0x8021, 27
    VMCall L_00E3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Trigger_Step7:
    ActorsPauseAll
    WorkSetConst 0x8020, 6
    WorkSetConst 0x8021, 28
    VMCall L_00E3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Trigger_Step8:
    ActorsPauseAll
    WorkSetConst 0x8020, 7
    WorkSetConst 0x8021, 29
    VMCall L_00E3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Trigger_Step9:
    ActorsPauseAll
    WorkSetConst 0x8020, 8
    WorkSetConst 0x8021, 30
    VMCall L_00E3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Trigger_Step10:
    ActorsPauseAll
    WorkSetConst 0x8020, 9
    WorkSetConst 0x8021, 31
    VMCall L_00E3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Trigger_Step11:
    ActorsPauseAll
    WorkSetConst 0x8020, 10
    WorkSetConst 0x8021, 32
    VMCall L_00E3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Trigger_Step12:
    ActorsPauseAll
    WorkSetConst 0x8020, 11
    WorkSetConst 0x8021, 33
    VMCall L_00E3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Trigger_Step13:
    ActorsPauseAll
    WorkSetConst 0x8020, 12
    WorkSetConst 0x8021, 34
    VMCall L_00E3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Trigger_Step14:
    ActorsPauseAll
    WorkSetConst 0x8020, 13
    WorkSetConst 0x8021, 35
    VMCall L_00E3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Trigger_Step15:
    ActorsPauseAll
    WorkSetConst 0x8020, 14
    WorkSetConst 0x8021, 36
    VMCall L_00E3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Trigger_Step16:
    ActorsPauseAll
    WorkSetConst 0x8020, 15
    WorkSetConst 0x8021, 37
    VMCall L_00E3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Trigger_Step17:
    ActorsPauseAll
    WorkSetConst 0x8020, 16
    WorkSetConst 0x8021, 38
    VMCall L_00E3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Trigger_Step18:
    ActorsPauseAll
    WorkSetConst 0x8020, 17
    WorkSetConst 0x8021, 39
    VMCall L_00E3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Trigger_WallPuzzleSign:
    ActorsPauseAll
    WorkSetConst 0x8022, 0
    GetStepCounter 0x8022
    VMStackPush EVENT_WORK_ABYSSAL_RUINS_5_WALL_PUZZLE_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_030B
    VMCall L_0338
    VMJump L_0332

L_030B:
    SEPlay SEQ_SE_MESSAGE
    // "HOJLFWBSCOPPH[f000]븁\u0000"
    MessagePlaceSignFont4 AbyssalRuins5_Text_Hojlfwbscopph, 0
    VMStackPush EVENT_WORK_ABYSSAL_RUINS_PROGRESS_STATE
    VMStackPushConst 2
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0330
    MessagePlaceSignClose
    // "GNIKEVARBNOOG"
    MessagePlaceSign AbyssalRuins5_Text_Gnikevarbnoog, 0

L_0330:
    MessagePlaceSignClose

L_0332:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0338:
    VMStackPush 0x8022
    VMStackPushConst 190
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_03B2
    SEPlay SEQ_SE_MESSAGE
    // "HOJLFWBSCOPPH[f000]븁\u0000"
    MessagePlaceSignFont4 AbyssalRuins5_Text_Hojlfwbscopph, 0
    VMStackPush EVENT_WORK_ABYSSAL_RUINS_PROGRESS_STATE
    VMStackPushConst 2
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0370
    MessagePlaceSignClose
    // "GNIKEVARBNOOG"
    MessagePlaceSign AbyssalRuins5_Text_Gnikevarbnoog, 0

L_0370:
    MessagePlaceSignClose
    EvCameraShake 0, 1, 3, 6, 1, 0, 1, 5
    SEPlay SEQ_SE_FLD_126
    ActorCommandExec 0, AbyssalRuins5_Movement_WallPuzzleSign_Npc0
    ActorCommandExec 1, AbyssalRuins5_Movement_WallPuzzleSign_Npc0
    ActorCommandWait
    SEWait
    // "The wall moved, and you can proceed now!"
    SystemMessage AbyssalRuins5_Text_WallMovedCanProceed, 2
    LastKeyWait
    SystemMessageClose
    WorkSetConst EVENT_WORK_ABYSSAL_RUINS_5_WALL_PUZZLE_STATE, 1
    VMJump L_03DB

L_03B2:
    SEPlay SEQ_SE_MESSAGE
    // "UTPMTUFHHOJLPO"
    MessagePlaceSignFont4 AbyssalRuins5_Text_Utpmtufhhojlpo, 0
    VMStackPush EVENT_WORK_ABYSSAL_RUINS_PROGRESS_STATE
    VMStackPushConst 2
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_03D7
    MessagePlaceSignClose
    // "TSOLSTEGGNIKON"
    MessagePlaceSign AbyssalRuins5_Text_Tsolsteggnikon, 0

L_03D7:
    LastKeyWait
    MessagePlaceSignClose

L_03DB:
    VMReturn
    .balign 4, 0

AbyssalRuins5_Movement_WallPuzzleSign_Npc0:
    Move MOVEMENT_WALK_LEFT_32F, 1
    Move MOVEMENT_WALK_LEFT_16F, 2
    MoveEnd

AbyssalRuins5_Trigger_ClimbToAbyssalRuins6:
    ActorsPauseAll
    // "It looks like you can climb up here![f000]븁\u0000\nWill you proceed to the upper floor?"
    SystemMessage AbyssalRuins5_Text_LooksLikeCanClimb, 2
    YesNoWindow 0x8010
    SystemMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04AC
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    PlayerGetGPosition 0x8023, 0x8024
    WorkCmpConst 0x8023, 80
    VMJumpIf CMP_EQ, L_0432
    VMJump L_0440

L_0432:
    ActorCommandExec 255, AbyssalRuins5_Movement_ClimbToAbyssalRuins6_Player_1
    VMJump L_0482

L_0440:
    WorkCmpConst 0x8023, 81
    VMJumpIf CMP_EQ, L_0453
    VMJump L_0461

L_0453:
    ActorCommandExec 255, AbyssalRuins5_Movement_ClimbToAbyssalRuins6_Player_2
    VMJump L_0482

L_0461:
    WorkCmpConst 0x8023, 82
    VMJumpIf CMP_EQ, L_0474
    VMJump L_0482

L_0474:
    ActorCommandExec 255, AbyssalRuins5_Movement_ClimbToAbyssalRuins6_Player_3
    VMJump L_0482

L_0482:
    ActorCommandWait
    PlayerMoveToYAsync 0, 60, 64, 1
    VMSleep 20
    FadeOutBlack
    FadeWait
    RTReserveScript SCRIPT_ID(AbyssalRuins6_Event_FadeInAfterClimb)
    MapChangeCore ZONE_ABYSSAL_RUINS_6, 30, 3, 32, 1
    VMJump L_0542

L_04AC:
    WorkSetConst 0x8025, 0
    PlayerGetDirection 0x8025
    WorkCmpConst 0x8025, 0
    VMJumpIf CMP_EQ, L_04C9
    VMJump L_04D9

L_04C9:
    ActorCommandExec 255, AbyssalRuins5_Movement_ClimbToAbyssalRuins6_Player_4
    ActorCommandWait
    VMJump L_0542

L_04D9:
    WorkCmpConst 0x8025, 1
    VMJumpIf CMP_EQ, L_04EC
    VMJump L_04FC

L_04EC:
    ActorCommandExec 255, AbyssalRuins5_Movement_ClimbToAbyssalRuins6_Player_5
    ActorCommandWait
    VMJump L_0542

L_04FC:
    WorkCmpConst 0x8025, 2
    VMJumpIf CMP_EQ, L_050F
    VMJump L_051F

L_050F:
    ActorCommandExec 255, AbyssalRuins5_Movement_ClimbToAbyssalRuins6_Player_6
    ActorCommandWait
    VMJump L_0542

L_051F:
    WorkCmpConst 0x8025, 3
    VMJumpIf CMP_EQ, L_0532
    VMJump L_0542

L_0532:
    ActorCommandExec 255, AbyssalRuins5_Movement_ClimbToAbyssalRuins6_Player_7
    ActorCommandWait
    VMJump L_0542

L_0542:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Movement_ClimbToAbyssalRuins6_Player_4:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

AbyssalRuins5_Movement_ClimbToAbyssalRuins6_Player_5:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

AbyssalRuins5_Movement_ClimbToAbyssalRuins6_Player_6:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

AbyssalRuins5_Movement_ClimbToAbyssalRuins6_Player_7:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

AbyssalRuins5_Movement_ClimbToAbyssalRuins6_Player_1:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

AbyssalRuins5_Movement_ClimbToAbyssalRuins6_Player_2:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

AbyssalRuins5_Movement_ClimbToAbyssalRuins6_Player_3:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

AbyssalRuins5_Event_FadeInAfterClimb:
    ActorsPauseAll
    SEPlay SEQ_SE_KAIDAN
    SEWait
    FadeInBlackQ
    FadeWait
    ActorCommandExec 255, AbyssalRuins5_Movement_FadeInAfterClimb_Player
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins5_Movement_FadeInAfterClimb_Player:
    Move MOVEMENT_WALK_DOWN_16F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
