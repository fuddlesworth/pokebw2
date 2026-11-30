#include "asm/field_script.inc"
#include "text/script/black_city_4.h"
#include "text/script/global_elevator.h"

    ScriptEntry Elevator_Global_CasteliaTable1
    ScriptEntry Elevator_Global_CasteliaTable2
    ScriptEntry Elevator_Global_CasteliaTable3
    ScriptEntry Elevator_Global_CasteliaTable4
    ScriptEntry Elevator_Global_CasteliaTable5
    ScriptEntry Elevator_Global_CasteliaTable6
    ScriptEntry Elevator_Global_CasteliaTable7
    ScriptEntry Elevator_Global_CasteliaMenu1
    ScriptEntry Elevator_Global_CasteliaMenu2
    ScriptEntry Elevator_Global_CasteliaMenu3
    ScriptEntry Elevator_Global_CasteliaMenu4
    ScriptEntry Elevator_Global_CasteliaMenu5
    ScriptEntry Elevator_Global_CasteliaMenu6
    ScriptEntry Elevator_Global_CasteliaMenu7
    ScriptEntry Elevator_Global_DriftveilTable1
    ScriptEntry Elevator_Global_DriftveilTable2
    ScriptEntry Elevator_Global_DriftveilTable3
    ScriptEntry Elevator_Global_DriftveilTable4
    ScriptEntry Elevator_Global_DriftveilMenu1
    ScriptEntry Elevator_Global_DriftveilMenu2
    ScriptEntry Elevator_Global_DriftveilMenu3
    ScriptEntry Elevator_Global_DriftveilMenu4
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

Elevator_Global_DriftveilTable1:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    ElevatorSetTablePtr Data_00A8
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Elevator_Global_DriftveilMenu1:
    ActorsPauseAll
    WorkSetConst 0x8020, 1
    ElevatorSetTablePtr Data_00A8
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    VMNop

Data_00A8:
    VMNop2
    ActorCommandExec 3, Elevator_Movement_DriftveilMenu1_Npc3

Elevator_Movement_DriftveilMenu1_Npc3:
    VMReturn
    .byte 0x1f
    .byte 0x02
    .byte 0x03
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x0a
    .byte 0x00
    .byte 0x20
    .byte 0x02
    .byte 0x03
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0xff
    .byte 0xff

Elevator_Global_DriftveilTable2:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    ElevatorSetTablePtr Data_00FC
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Elevator_Global_DriftveilMenu2:
    ActorsPauseAll
    WorkSetConst 0x8020, 1
    ElevatorSetTablePtr Data_00FC
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Data_00FC:
    .byte 0x01
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x03
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x06
    .byte 0x00
    .byte 0x21
    .byte 0x02
    .byte 0x03
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x07
    .byte 0x00
    .byte 0x22
    .byte 0x02
    .byte 0x03
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0xff
    .byte 0xff

Elevator_Global_DriftveilTable3:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    ElevatorSetTablePtr Data_0150
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Elevator_Global_DriftveilMenu3:
    ActorsPauseAll
    WorkSetConst 0x8020, 1
    ElevatorSetTablePtr Data_0150
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Data_0150:
    .byte 0x01
    .byte 0x00
    .byte 0x66
    .byte 0x00
    .byte 0x03
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x07
    .byte 0x00
    .byte 0x23
    .byte 0x02
    .byte 0x03
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x09
    .byte 0x00
    .byte 0x24
    .byte 0x02
    .byte 0x03
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0xff
    .byte 0xff

Elevator_Global_DriftveilTable4:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    ElevatorSetTablePtr Data_01A4
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Elevator_Global_DriftveilMenu4:
    ActorsPauseAll
    WorkSetConst 0x8020, 1
    ElevatorSetTablePtr Data_01A4
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Data_01A4:
    .byte 0x01
    .byte 0x00
    .byte 0x67
    .byte 0x00
    .byte 0x03
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x09
    .byte 0x00
    .byte 0x25
    .byte 0x02
    .byte 0x03
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x0a
    .byte 0x00
    .byte 0x26
    .byte 0x02
    .byte 0x03
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0xff
    .byte 0xff

Elevator_Global_CasteliaTable1:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    ElevatorSetTablePtr Data_01F8
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Elevator_Global_CasteliaMenu1:
    ActorsPauseAll
    WorkSetConst 0x8020, 1
    ElevatorSetTablePtr Data_01F8
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Data_01F8:
    .byte 0x01
    .byte 0x00
    .byte 0x2c
    .byte 0x00
    .byte 0x07
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x0c
    .byte 0x00
    .byte 0x2d
    .byte 0x00
    .byte 0x07
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x0d
    .byte 0x00
    .byte 0x2e
    .byte 0x00
    .byte 0x07
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0xff
    .byte 0xff

Elevator_Global_CasteliaTable2:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    ElevatorSetTablePtr Data_024C
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Elevator_Global_CasteliaMenu2:
    ActorsPauseAll
    WorkSetConst 0x8020, 1
    ElevatorSetTablePtr Data_024C
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Data_024C:
    .byte 0x01
    .byte 0x00
    .byte 0x2f
    .byte 0x00
    .byte 0x07
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x08
    .byte 0x00
    .byte 0x30
    .byte 0x00
    .byte 0x07
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0xff
    .byte 0xff

Elevator_Global_CasteliaTable3:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    ElevatorSetTablePtr Data_0298
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Elevator_Global_CasteliaMenu3:
    ActorsPauseAll
    WorkSetConst 0x8020, 1
    ElevatorSetTablePtr Data_0298
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    VMNop

Data_0298:
    VMNop2
    ABKeyWait
    DebugStack 0
    VMNop
    VMReturn
    .byte 0x32
    .byte 0x00
    .byte 0x07
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0xff
    .byte 0xff

Elevator_Global_CasteliaTable4:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    ElevatorSetTablePtr Data_02E4
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Elevator_Global_CasteliaMenu4:
    ActorsPauseAll
    WorkSetConst 0x8020, 1
    ElevatorSetTablePtr Data_02E4
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    VMNop

Data_02E4:
    VMNop2
    SystemMessageClose
    DebugStack 0
    VMNop
    VMReturn
    .byte 0x37
    .byte 0x00
    .byte 0x07
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0xff
    .byte 0xff

Elevator_Global_CasteliaTable5:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    ElevatorSetTablePtr Data_0330
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Elevator_Global_CasteliaMenu5:
    ActorsPauseAll
    WorkSetConst 0x8020, 1
    ElevatorSetTablePtr Data_0330
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .byte 0x00
    .byte 0x00

Data_0330:
    .byte 0x01
    .byte 0x00
    .byte 0x38
    .byte 0x00
    DebugStack 0
    VMNop
    VMHalt
    .byte 0x39
    .byte 0x00
    .byte 0x07
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x03
    .byte 0x00
    .byte 0xee
    .byte 0x01
    .byte 0x07
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0xff
    .byte 0xff

Elevator_Global_CasteliaTable6:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    ElevatorSetTablePtr Data_0384
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Elevator_Global_CasteliaMenu6:
    ActorsPauseAll
    WorkSetConst 0x8020, 1
    ElevatorSetTablePtr Data_0384
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Data_0384:
    .byte 0x01
    .byte 0x00
    .byte 0x3a
    .byte 0x00
    .byte 0x07
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x0c
    .byte 0x00
    .byte 0x3b
    .byte 0x00
    .byte 0x07
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0xff
    .byte 0xff

Elevator_Global_CasteliaTable7:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    ElevatorSetTablePtr Data_03D0
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Elevator_Global_CasteliaMenu7:
    ActorsPauseAll
    WorkSetConst 0x8020, 1
    ElevatorSetTablePtr Data_03D0
    VMCall L_03E6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .byte 0x00
    .byte 0x00

Data_03D0:
    .byte 0x01
    .byte 0x00
    .byte 0x3c
    .byte 0x00
    DebugStack 0
    VMNop
    VMStackAdd
    // "                                            "
    ParentActorMessage 7, BlackCity4_Text_Empty, 0, 65535

L_03E6:
    SEPlay SEQ_SE_MESSAGE
    VMCall L_045C
    // "Which floor would you like to go to?"
    SystemMessage GlobalElevator_Text_WhichFloorWouldLike, 2
    ListMenuAnchorTopRight 31, 1, 0, 1, 32784
    ElevatorBuildListMenu
    ListMenuAdd 0, 65535, 255
    ListMenuShow
    SystemMessageClose
    DebugPrint 0x8010
    VMStackPush 0x8010
    VMStackPushConst 255
    VMStackCmp CMP_NE
    VMStackPush 0x8010
    VMStackPushConst 65534
    VMStackCmp CMP_NE
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0454
    VMSleep 10
    SEPlay SEQ_SE_FLD_23
    FadeOutBlackQ
    FadeWait
    ElevatorChangeMap 0x8010
    FadeInBlackQ
    FadeWait
    VMSleep 15
    SEStop
    SEPlay SEQ_SE_FLD_87
    SEWait

L_0454:
    VMCall L_04E8
    VMReturn

L_045C:
    VMSleep 15
    PlayerGetGPosition 0x8021, 0x8022
    WorkAdd 0x8021, 2
    WorkSub 0x8022, 1
    BMCreateHandleByGPosition 0x8023, 1, 0x8021, 0x8022
    BMHndAudioVisualAnimPlay 0x8023, 0
    BMHndAnimWait 0x8023
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04A7
    ActorCommandExec 255, Elevator_Movement_CasteliaMenu7_Player_1
    VMJump L_04AF

L_04A7:
    ActorCommandExec 255, Elevator_Movement_CasteliaMenu7_Player_2

L_04AF:
    ActorCommandWait
    BMHndAudioVisualAnimPlay 0x8023, 1
    BMHndAnimWait 0x8023
    BMReleaseHandle 0x8023
    ActorCommandExec 255, Elevator_Movement_CasteliaMenu7_Player_3
    ActorCommandWait
    VMReturn
    .balign 4, 0

Elevator_Movement_CasteliaMenu7_Player_2:
    Move MOVEMENT_WALK_UP_8F, 2
    MoveEnd

Elevator_Movement_CasteliaMenu7_Player_1:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 2
    MoveEnd

Elevator_Movement_CasteliaMenu7_Player_3:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

L_04E8:
    PlayerGetGPosition 0x8021, 0x8022
    WorkAdd 0x8022, 1
    BMCreateHandleByGPosition 0x8023, 1, 0x8021, 0x8022
    BMHndAudioVisualAnimPlay 0x8023, 0
    BMHndAnimWait 0x8023
    ActorCommandExec 255, Elevator_Movement_CasteliaMenu7_Player_4
    ActorCommandWait
    BMHndAudioVisualAnimPlay 0x8023, 1
    BMHndAnimWait 0x8023
    BMReleaseHandle 0x8023
    VMReturn
    .balign 4, 0

Elevator_Movement_CasteliaMenu7_Player_4:
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd
