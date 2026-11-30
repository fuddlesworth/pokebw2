#include "asm/field_script.inc"
#include "text/script/strange_house_5.h"

    ScriptEntry StrangeHouse5_Npc_LunarWing
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0

StrangeHouse5_Npc_LunarWing:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    FlagSet EVENT_FLAG_0x0383
    ActorDelete 0
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 453
    WorkSet 0x8001, 1
    RTCallGlobal 2814
    VMStackPop 0x8001
    VMStackPop 0x8000
    PlayerGetGPosition 0x8020, 0x8021
    PlayerGetDirection 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_005D
    VMJump L_0069

L_005D:
    WorkAdd 0x8021, 2
    VMJump L_00C6

L_0069:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_007C
    VMJump L_0088

L_007C:
    WorkSub 0x8021, 2
    VMJump L_00C6

L_0088:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_009B
    VMJump L_00A7

L_009B:
    WorkSub 0x8020, 2
    VMJump L_00C6

L_00A7:
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_00BA
    VMJump L_00C6

L_00BA:
    WorkAdd 0x8020, 2
    VMJump L_00C6

L_00C6:
    ActorNew 0x8020, 0x8021, 0x8010, 251, 15, 0
    ActorCommandExec 251, Movement_01CC
    ActorCommandWait
    VMSleep 16
    ActorCommandExec 255, Movement_01A4
    ActorCommandWait
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_00FF
    VMJump L_010D

L_00FF:
    ActorCommandExec 255, Movement_01B4
    VMJump L_0170

L_010D:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_0120
    VMJump L_012E

L_0120:
    ActorCommandExec 255, Movement_01AC
    VMJump L_0170

L_012E:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_0141
    VMJump L_014F

L_0141:
    ActorCommandExec 255, Movement_01BC
    VMJump L_0170

L_014F:
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0162
    VMJump L_0170

L_0162:
    ActorCommandExec 255, Movement_01C4
    VMJump L_0170

L_0170:
    ActorCommandWait
    // "Oh... The Lunar Wing...\nI can't take it now...[f000]븀\u0000\nBut it'll be OK...[f000]븁\u0000\nPlease return the wing\nto the Pokémon...[f000]븁\u0000\nI was waiting on the bridge\nso I could return it myself...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StrangeHouse5_Text_OhLunarWingCant, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 251, Movement_0220
    ActorCommandWait
    ActorDelete 251
    WorkSetConst EVENT_WORK_0x4073, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_16F_FAST_ANIM, 1
    MoveEnd

Movement_01A4:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

Movement_01AC:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Movement_01B4:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Movement_01BC:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Movement_01C4:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

Movement_01CC:
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 2
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 2
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 2
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 3
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 3
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 4
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

Movement_0220:
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 4
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 3
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 3
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 2
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 2
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 2
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd
