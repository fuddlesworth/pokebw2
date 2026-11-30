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
    WorkSetConst EVENT_WORK_0x400a, 1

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
    ActorCommandExec 255, Movement_0298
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
    ActorCommandExec 255, Movement_0290
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x48000, 0, 0x48000, 30
    EvCameraWait
    ActorCommandWait
    ActorCommandExec 251, Movement_01B4
    ActorCommandWait
    ActorCommandExec 251, Movement_01C8
    ActorCommandWait
    PVPlay 494, 0
    PVWait
    ActorCommandExec 251, Movement_01DC
    ActorCommandWait
    ActorCommandExec 251, Movement_01F0
    ActorCommandWait
    PVPlay 494, 0
    // "Ta-ta-ta-tah!"
    ActorMessage MSGFILE_SCRIPT, LibertyGarden3_Text_TaTaTaTah, 251, 0, 0
    MessageWaitAdvance
    PVWait
    MessageWindowCloseAll
    ActorWalkRoute 251, 4, 6, 0, 8, 1
    ActorCommandWait
    ActorCommandExec 251, Movement_02B8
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
    WorkSetConst EVENT_WORK_0x400a, 0
    VMJump L_01AE

L_019F:
    // "Victini seems lonely\nin the Poké Ball..."
    InfoMessage LibertyGarden3_Text_VictiniSeemsLonelyPoke, 1
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_0x400a, 0

L_01AE:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Movement_01B4:
    Move 35, 1
    Move 34, 1
    Move 33, 1
    Move 160, 1
    MoveEnd

Movement_01C8:
    Move 15, 1
    Move 12, 1
    Move 35, 1
    Move 51, 2
    MoveEnd

Movement_01DC:
    Move 18, 3
    Move 32, 1
    Move 48, 2
    Move 160, 1
    MoveEnd

Movement_01F0:
    Move 17, 1
    Move 3, 1
    Move 61, 1
    Move 0, 1
    Move 61, 1
    Move 2, 1
    Move 61, 1
    Move 1, 1
    Move 61, 1
    Move 3, 1
    Move 61, 1
    Move 0, 1
    Move 61, 1
    Move 2, 1
    Move 61, 1
    Move 1, 1
    Move 61, 1
    Move 19, 3
    Move 34, 1
    Move 35, 1
    Move 32, 1
    Move 33, 1
    Move 160, 1
    MoveEnd
    Move 13, 1
    MoveEnd
    Move 12, 1
    MoveEnd
    Move 15, 1
    MoveEnd
    Move 14, 1
    MoveEnd
    Move 0, 1
    MoveEnd
    Move 1, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move 3, 1
    MoveEnd

Movement_0290:
    Move 32, 1
    MoveEnd

Movement_0298:
    Move 33, 1
    MoveEnd
    Move 34, 1
    MoveEnd
    Move 35, 1
    MoveEnd
    Move 48, 1
    MoveEnd

Movement_02B8:
    Move 49, 1
    MoveEnd
    LastKeyWait
    VMNop2
    PokemonPartyGetSpecies 0, 51
    VMNop2
    PokemonPartyGetSpecies 0, 49
    VMHalt
    .byte 0xfe
    .balign 4, 0
    Move 75, 1
    MoveEnd
    Move 159, 1
    MoveEnd
    Move 71, 1
    Move 170, 1
    Move 72, 1
    MoveEnd
