#include "asm/field_script.inc"
#include "text/script/global_actor_pair.h"

// Script plugin 14, from the zones that start its scripts

    ScriptEntry ActorPair_Global_Start
    ScriptEntry ActorPair_Global_End
    ScriptEntry ActorPair_Global_RememberPlace
    ScriptEntry ActorPair_Global_AddWork
    ScriptEntry ActorPair_Global_RivalNameWork
    ScriptEntry ActorPair_Global_RivalNameWork_2
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

ActorPair_Global_RivalNameWork:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    WorkSetConst 0x8008, 13
    WorkAdd 0x8008, EVENT_WORK_0x4181
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ActorMessage MSGFILE_SCRIPT, 0x8008, 254, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMStackPush EVENT_WORK_0x4181
    VMStackPushConst 2
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0073
    WorkAdd EVENT_WORK_0x4181, 1

L_0073:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ActorPair_Global_RivalNameWork_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    WorkSetConst 0x8008, 23
    WorkAdd 0x8008, EVENT_WORK_0x4174
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ActorMessage MSGFILE_SCRIPT, 0x8008, 254, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMStackPush EVENT_WORK_0x4174
    VMStackPushConst 4
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_00C0
    WorkAdd EVENT_WORK_0x4174, 1

L_00C0:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ActorPair_Global_RememberPlace:
    ActorsPauseAll
    RTGetZoneID EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 273
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00F9
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "[f000]븉\u0001\u0001I remember...[f000]븁\u0000\nThis is the place where Anthea and\nConcordia took care of me as a human.[f000]븁\u0000\nThe Seven Sages all taught\nme many different things...[f000]븉\u0001\u0000"
    ParentActorMessage MSGFILE_SCRIPT, GlobalActorPair_Text_RememberPlaceWhereAnthea, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_010D

L_00F9:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "[f000]븉\u0001\u0001I...want to see things no one can see.[f000]븉\u0001\u0000"
    ParentActorMessage MSGFILE_SCRIPT, GlobalActorPair_Text_WantSeeThingsNo, 0, 0
    LastKeyWait
    ActorMessageClose

L_010D:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ActorPair_Global_AddWork:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    WordSetPlayerName 0
    WorkSetConst 0x8008, 2
    WorkAdd 0x8008, EVENT_WORK_0x4195
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ActorMessage MSGFILE_SCRIPT, 0x8008, 254, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMStackPush EVENT_WORK_0x4195
    VMStackPushConst 4
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0157
    WorkAdd EVENT_WORK_0x4195, 1

L_0157:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ActorPair_Global_Start:
    VMStackPushFlag EVENT_FLAG_0x0966
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0172
    RTEndGlobal

L_0172:
    ActorPairSet 0x8000, 0x8001, 0x8002, 0x8003, 0x8004
    SetActorZoneDeleteOff 254
    RTEndGlobal
    VMHalt

ActorPair_Global_End:
    VMStackPushFlag EVENT_FLAG_0x0966
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_019B
    RTEndGlobal

L_019B:
    ActorPairEnd 0x8000, 0x8001
    RTEndGlobal
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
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
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
