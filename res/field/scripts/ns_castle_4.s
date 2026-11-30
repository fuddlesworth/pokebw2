#include "asm/field_script.inc"
#include "text/script/ns_castle_4.h"

    ScriptEntry NsCastle4_Init_Setup
    ScriptEntry NsCastle4_Init_PlaceNpcs
    ScriptEntry NsCastle4_Trigger_EnterCastle
    ScriptEntry NsCastle4_Event_Unused
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0

NsCastle4_Init_Setup:
    VMHalt

NsCastle4_Init_PlaceNpcs:
    VMStackPushFlag EVENT_FLAG_NS_CASTLE_HIDE_N_ENTER_CASTLE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0051
    ActorSetGPosition 0, 31, 0, 18, 2

L_0051:
    VMHalt

NsCastle4_Trigger_EnterCastle:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_0x0966
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0074
    VMCall L_01BC
    VMJump L_007A

L_0074:
    VMCall L_0080

L_007A:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0080:
    PlayerGetGPosition 0x8021, 0x8022
    ActorGetGPosition 0, 0x8023, 0x8024
    VMStackPush 0x8022
    VMStackPushConst 17
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 18
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00C1
    ActorCommandExec 0, NsCastle4_Movement_EnterCastle_Npc0_1
    ActorCommandWait
    VMJump L_0187

L_00C1:
    VMStackPush 0x8022
    VMStackPushConst 18
    VMStackCmp CMP_LE
    VMStackPush 0x8024
    VMStackPushConst 19
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00F4
    ActorCommandExec 0, NsCastle4_Movement_EnterCastle_Npc0_1
    ActorCommandWait
    VMJump L_0187

L_00F4:
    VMStackPush 0x8022
    VMStackPushConst 19
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 18
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0127
    ActorCommandExec 0, NsCastle4_Movement_EnterCastle_Npc0_2
    ActorCommandWait
    VMJump L_0187

L_0127:
    VMStackPush 0x8022
    VMStackPush 0x8024
    VMStackCmp CMP_NE
    VMStackPush 0x8022
    VMStackPushConst 17
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_015A
    ActorCommandExec 0, NsCastle4_Movement_EnterCastle_Npc0_1
    ActorCommandWait
    VMJump L_0187

L_015A:
    VMStackPush 0x8022
    VMStackPush 0x8024
    VMStackCmp CMP_NE
    VMStackPush 0x8022
    VMStackPushConst 19
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0187
    ActorCommandExec 0, NsCastle4_Movement_EnterCastle_Npc0_2
    ActorCommandWait

L_0187:
    // "[f000]븉\u0001\u0001I want you to go inside.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NsCastle4_Text_WantGoInside, 0, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8022
    VMStackPush 0x8024
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_01B0
    ActorCommandExec 0, NsCastle4_Movement_EnterCastle_Npc0_3

L_01B0:
    ActorCommandExec 255, NsCastle4_Movement_EnterCastle_Player
    ActorCommandWait
    VMReturn

L_01BC:
    FlagReset EVENT_FLAG_NS_CASTLE_HIDE_N_ENTER_CASTLE
    WorkSetConst EVENT_WORK_NS_CASTLE_FOLLOW_N_STATE, 4
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 4
    WorkSet 0x8001, 0
    RTCallGlobal SCRIPT_ID(ActorPair_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    PlayerGetGPosition 0x8021, 0x8022
    WorkAdd 0x8021, 1
    ActorAdd 0
    ActorSetGPosition 0, 0x8021, 0, 0x8022, 2
    ActorDelete 254
    // "[f000]븉\u0001\u0001This is our destination...\nGo inside.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NsCastle4_Text_OurDestinationGoInside, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 255, NsCastle4_Movement_EnterCastle_Player
    ActorCommandWait
    VMReturn

NsCastle4_Event_Unused:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

NsCastle4_Movement_EnterCastle_Player:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

NsCastle4_Movement_EnterCastle_Npc0_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

NsCastle4_Movement_EnterCastle_Npc0_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

NsCastle4_Movement_EnterCastle_Npc0_3:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
