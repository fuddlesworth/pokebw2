#include "asm/field_script.inc"

// Script plugin 14, from the zones that use this file

    ScriptEntry PokemonLeague4_Event_CenterAnimation
    ScriptEntriesEnd

PokemonLeague4_Event_CenterAnimation:
    ActorsPauseAll
    FlagReset EVENT_FLAG_0x03ef
    ActorAdd 1
    ActorAdd 0
    ActorAdd 3
    ActorAdd 2
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 64216, 0, 0xed000, 0x200000, 0x4892ef, 0x78000, 1
    EvCameraWait
    GameGetVersion 0x8010
    VMStackPush 0x8010
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0061
    FadeEx 1, 16, 0, 2
    VMJump L_006B

L_0061:
    FadeEx 4, 16, 0, 2

L_006B:
    SEPlay SEQ_SE_SW_ENDING_01
    SEPlay SEQ_SE_SW_ENDING_02
    SEPlay SEQ_SE_SW_ENDING_03
    FadeExWait
    StartLeagueCenterAnimations
    VMSleep 90
    EvCameraMoveTo 5080, 0, 0xdd000, 0x1f8000, 0x3192ef, 0x78000, 120
    FadeOutSequence 2406
    FadeOutSequence 2407
    FadeOutSequence 2408
    EvCameraWait
    ActorCommandExec 255, Movement_0294
    ActorCommandWait
    VMSleep 16
    ActorAdd 4
    ActorCommandExec 4, Movement_02AC
    VMSleep 16
    ActorCommandExec 255, Movement_02B4
    ActorCommandWait
    ActorCommandExec 4, Movement_02C4
    VMSleep 8
    ActorCommandExec 255, Movement_02CC
    ActorCommandWait
    VMSleep 30
    EvCameraMoveTo 5080, 0, 0xdd000, 0x1f8000, 0x278213, 0xf8000, 120
    ActorWalkRoute 255, 31, 14, 0, 16, 1
    VMSleep 4
    ActorWalkRoute 4, 31, 13, 0, 16, 1
    ActorCommandWait
    ActorCommandExec 4, Movement_02BC
    ActorCommandWait
    EvCameraWait
    ActorCommandExec 0, Movement_02E4
    VMSleep 8
    ActorCommandExec 255, Movement_02C4
    ActorCommandWait
    VMSleep 30
    ActorCommandExec 2, Movement_02EC
    VMSleep 8
    ActorCommandExec 255, Movement_02CC
    ActorCommandWait
    VMSleep 30
    ActorWalkRoute 255, 31, 16, 0, 16, 1
    VMSleep 8
    ActorCommandExec 0, Movement_02BC
    ActorCommandExec 2, Movement_02BC
    ActorCommandWait
    ActorCommandExec 1, Movement_02E4
    VMSleep 8
    ActorCommandExec 255, Movement_02C4
    ActorCommandWait
    VMSleep 30
    ActorCommandExec 3, Movement_02EC
    VMSleep 8
    ActorCommandExec 255, Movement_02CC
    ActorCommandWait
    VMSleep 30
    EvCameraMoveTo 8536, 0, 0xed000, 0x1f8000, 0x260213, 0x11e000, 30
    ActorWalkRoute 255, 31, 18, 0, 16, 1
    VMSleep 8
    ActorCommandExec 1, Movement_02BC
    ActorCommandExec 3, Movement_02BC
    ActorCommandWait
    EvCameraWait
    ActorCommandExec 255, Movement_02B4
    ActorCommandWait
    ActorWalkRoute 0, 29, 15, 0, 16, 0
    ActorWalkRoute 2, 33, 15, 0, 16, 0
    ActorWalkRoute 4, 31, 17, 0, 16, 1
    ActorCommandWait
    VMSleep 45
    EvCameraMoveTo 9688, 0, 0xed000, 0x1f8000, 0x1e8213, 0x188000, 30
    GameGetVersion 0x8010
    VMStackPush 0x8010
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0270
    FadeEx 1, 0, 16, 4
    VMJump L_027A

L_0270:
    FadeEx 4, 0, 16, 4

L_027A:
    ActorCommandExec 255, Movement_0314
    ActorCommandWait
    FadeExWait
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

Movement_0294:
    Move MOVEMENT_WALK_RIGHT_12F, 6
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_16F, 9
    MoveEnd

Movement_02AC:
    Move MOVEMENT_WALK_RIGHT_12F, 7
    MoveEnd

Movement_02B4:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Movement_02BC:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Movement_02C4:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Movement_02CC:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_16F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_16F, 1
    MoveEnd

Movement_02E4:
    Move MOVEMENT_WALK_RIGHT_16F, 1
    MoveEnd

Movement_02EC:
    Move MOVEMENT_WALK_LEFT_16F, 1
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

Movement_0314:
    Move MOVEMENT_DASH_RIGHT_6F, 10
    MoveEnd
