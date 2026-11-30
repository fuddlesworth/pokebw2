#include "asm/field_script.inc"

// Script plugin 14, from the zones that use this file

    ScriptEntry PokemonLeague4_Event_CenterAnimation
    ScriptEntriesEnd

PokemonLeague4_Event_CenterAnimation:
    ActorsPauseAll
    FlagReset EVENT_FLAG_ASPERTIA_CITY_HIDE_CUTSCENE_LEAGUE_MEMBERS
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
    ActorCommandExec 255, PokemonLeague4_Movement_CenterAnimation_Player_1
    ActorCommandWait
    VMSleep 16
    ActorAdd 4
    ActorCommandExec 4, PokemonLeague4_Movement_CenterAnimation_Npc4_1
    VMSleep 16
    ActorCommandExec 255, PokemonLeague4_Movement_CenterAnimation_Player_2
    ActorCommandWait
    ActorCommandExec 4, PokemonLeague4_Movement_CenterAnimation_Npc4_2
    VMSleep 8
    ActorCommandExec 255, PokemonLeague4_Movement_CenterAnimation_Player_3
    ActorCommandWait
    VMSleep 30
    EvCameraMoveTo 5080, 0, 0xdd000, 0x1f8000, 0x278213, 0xf8000, 120
    ActorWalkRoute 255, 31, 14, 0, 16, 1
    VMSleep 4
    ActorWalkRoute 4, 31, 13, 0, 16, 1
    ActorCommandWait
    ActorCommandExec 4, PokemonLeague4_Movement_CenterAnimation_Npc4_3
    ActorCommandWait
    EvCameraWait
    ActorCommandExec 0, PokemonLeague4_Movement_CenterAnimation_Npc0
    VMSleep 8
    ActorCommandExec 255, PokemonLeague4_Movement_CenterAnimation_Npc4_2
    ActorCommandWait
    VMSleep 30
    ActorCommandExec 2, PokemonLeague4_Movement_CenterAnimation_Npc2
    VMSleep 8
    ActorCommandExec 255, PokemonLeague4_Movement_CenterAnimation_Player_3
    ActorCommandWait
    VMSleep 30
    ActorWalkRoute 255, 31, 16, 0, 16, 1
    VMSleep 8
    ActorCommandExec 0, PokemonLeague4_Movement_CenterAnimation_Npc4_3
    ActorCommandExec 2, PokemonLeague4_Movement_CenterAnimation_Npc4_3
    ActorCommandWait
    ActorCommandExec 1, PokemonLeague4_Movement_CenterAnimation_Npc0
    VMSleep 8
    ActorCommandExec 255, PokemonLeague4_Movement_CenterAnimation_Npc4_2
    ActorCommandWait
    VMSleep 30
    ActorCommandExec 3, PokemonLeague4_Movement_CenterAnimation_Npc2
    VMSleep 8
    ActorCommandExec 255, PokemonLeague4_Movement_CenterAnimation_Player_3
    ActorCommandWait
    VMSleep 30
    EvCameraMoveTo 8536, 0, 0xed000, 0x1f8000, 0x260213, 0x11e000, 30
    ActorWalkRoute 255, 31, 18, 0, 16, 1
    VMSleep 8
    ActorCommandExec 1, PokemonLeague4_Movement_CenterAnimation_Npc4_3
    ActorCommandExec 3, PokemonLeague4_Movement_CenterAnimation_Npc4_3
    ActorCommandWait
    EvCameraWait
    ActorCommandExec 255, PokemonLeague4_Movement_CenterAnimation_Player_2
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
    ActorCommandExec 255, PokemonLeague4_Movement_CenterAnimation_Player_4
    ActorCommandWait
    FadeExWait
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PokemonLeague4_Movement_CenterAnimation_Player_1:
    Move MOVEMENT_WALK_RIGHT_12F, 6
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_16F, 9
    MoveEnd

PokemonLeague4_Movement_CenterAnimation_Npc4_1:
    Move MOVEMENT_WALK_RIGHT_12F, 7
    MoveEnd

PokemonLeague4_Movement_CenterAnimation_Player_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PokemonLeague4_Movement_CenterAnimation_Npc4_3:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PokemonLeague4_Movement_CenterAnimation_Npc4_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PokemonLeague4_Movement_CenterAnimation_Player_3:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_16F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_16F, 1
    MoveEnd

PokemonLeague4_Movement_CenterAnimation_Npc0:
    Move MOVEMENT_WALK_RIGHT_16F, 1
    MoveEnd

PokemonLeague4_Movement_CenterAnimation_Npc2:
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

PokemonLeague4_Movement_CenterAnimation_Player_4:
    Move MOVEMENT_DASH_RIGHT_6F, 10
    MoveEnd
