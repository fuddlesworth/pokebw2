#include "asm/field_script.inc"
#include "text/script/nimbasa_gate.h"

    ScriptEntry NimbasaGate_Bg_ViewBoard
    ScriptEntry NimbasaGate_Event_TravelerTalk
    ScriptEntry NimbasaGate_Event_KnowAboutTalk
    ScriptEntry NimbasaGate_Init_Setup
    ScriptEntry NimbasaGate_Init_PlaceNpcs
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

NimbasaGate_Init_Setup:
    GameGetVersion 0x8020
    VMHalt

NimbasaGate_Init_PlaceNpcs:
    VMHalt

NimbasaGate_Bg_ViewBoard:
    ActorsPauseAll
    GimmickGateViewBoard 36
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaGate_Event_TravelerTalk:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If you've come from Route 4,\nNimbasa City is ahead.[f000]븁\u0000\nNext! If you've come from Nimbasa City,\nRoute 4 is ahead!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaGate_Text_IfYouveComeFrom, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaGate_Event_KnowAboutTalk:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm always in the know about Nimbasa City\nthanks to this electric bulletin board!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaGate_Text_ImAlwaysKnowAbout, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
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
