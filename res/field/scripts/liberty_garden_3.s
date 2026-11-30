#include "asm/field_script.inc"
#include "text/script/liberty_garden_3.h"

    ScriptEntry LibertyGarden3_Init_VictiniCheck
    ScriptEntry LibertyGarden3_Event_Unused1
    ScriptEntry LibertyGarden3_Event_Unused2
    ScriptEntry LibertyGarden3_Trigger_VictiniEncounter
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

LibertyGarden3_Init_VictiniCheck:
    PokemonPartyGetCount 0x8020, 0

L_002A:
    VMStackPush 0x8020
    VMStackPush 0x8022
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_006C
    PokemonPartyGetSpecies 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 494
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_005C
    WorkSetConst EVENT_WORK_LOCAL_0A, 1

L_005C:
    DebugPrint 0x8021
    WorkAdd 0x8022, 1
    VMJump L_002A

L_006C:
    VMHalt

LibertyGarden3_Event_Unused1:
    VMHalt

LibertyGarden3_Event_Unused2:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LibertyGarden3_Trigger_VictiniEncounter:
    ActorsPauseAll
    // "Victini seems to want to get out\nof the Poké Ball...[f000]븀\u0000\nWill you let it out?[f000]븁\u0000"
    InfoMessage LibertyGarden3_Text_VictiniSeemsWantGet, 1
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_019F
    MessageWindowCloseAll
    ActorWalkRoute 255, 4, 7, 0, 8, 1
    ActorCommandWait
    ActorCommandExec 255, LibertyGarden3_Movement_VictiniEncounter_Player_1
    ActorCommandWait
    ActorNew 4, 8, 1, 251, 125, 0
    PVPlay 494, 0
    // "Ta-ta-ta-tah!"
    ActorMessage MSGFILE_SCRIPT, LibertyGarden3_Text_TaTaTaTah, 251, 0, 0
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorWalkRoute 251, 4, 4, 0, 8, 0
    VMSleep 20
    ActorCommandExec 255, LibertyGarden3_Movement_VictiniEncounter_Player_2
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x48000, 0, 0x48000, 30
    EvCameraWait
    ActorCommandWait
    ActorCommandExec 251, LibertyGarden3_Movement_VictiniEncounter_Npc251_1
    ActorCommandWait
    ActorCommandExec 251, LibertyGarden3_Movement_VictiniEncounter_Npc251_2
    ActorCommandWait
    PVPlay 494, 0
    PVWait
    ActorCommandExec 251, LibertyGarden3_Movement_VictiniEncounter_Npc251_3
    ActorCommandWait
    ActorCommandExec 251, LibertyGarden3_Movement_VictiniEncounter_Npc251_4
    ActorCommandWait
    PVPlay 494, 0
    // "Ta-ta-ta-tah!"
    ActorMessage MSGFILE_SCRIPT, LibertyGarden3_Text_TaTaTaTah, 251, 0, 0
    MessageWaitAdvance
    PVWait
    MessageWindowCloseAll
    ActorWalkRoute 251, 4, 6, 0, 8, 1
    ActorCommandWait
    ActorCommandExec 251, LibertyGarden3_Movement_VictiniEncounter_Npc251_5
    ActorCommandWait
    PVPlay 494, 0
    PVWait
    ActorDelete 251
    // "Victini has returned to its Poké Ball\nwith an air of satisfaction."
    InfoMessage LibertyGarden3_Text_VictiniHasReturnedIts, 1
    LastKeyWait
    MessageWindowCloseAll
    EvCameraReturn 20
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    WorkSetConst EVENT_WORK_LOCAL_0A, 0
    VMJump L_01AE

L_019F:
    // "Victini seems lonely\nin the Poké Ball..."
    InfoMessage LibertyGarden3_Text_VictiniSeemsLonelyPoke, 1
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_LOCAL_0A, 0

L_01AE:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LibertyGarden3_Movement_VictiniEncounter_Npc251_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_IDLE_8F, 1
    MoveEnd

LibertyGarden3_Movement_VictiniEncounter_Npc251_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_JUMP_DOWN_1_G8F, 2
    MoveEnd

LibertyGarden3_Movement_VictiniEncounter_Npc251_3:
    Move MOVEMENT_WALK_LEFT_4F, 3
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_STAY_JUMP_LEFT_8F, 2
    Move MOVEMENT_STAY_IDLE_8F, 1
    MoveEnd

LibertyGarden3_Movement_VictiniEncounter_Npc251_4:
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_WALK_RIGHT_4F, 3
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_IDLE_8F, 1
    MoveEnd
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

LibertyGarden3_Movement_VictiniEncounter_Player_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

LibertyGarden3_Movement_VictiniEncounter_Player_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_JUMP_LEFT_8F, 1
    MoveEnd

LibertyGarden3_Movement_VictiniEncounter_Npc251_5:
    Move MOVEMENT_STAY_JUMP_RIGHT_8F, 1
    MoveEnd
    LastKeyWait
    VMNop2
    PokemonPartyGetSpecies 0, 51
    VMNop2
    PokemonPartyGetSpecies 0, 49
    VMHalt
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_SET_ANIM10, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd
