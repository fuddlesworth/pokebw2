#include "asm/field_script.inc"
#include "text/script/village_bridge_9.h"

    ScriptEntry VillageBridge9_Init_Cutscene
    ScriptEntriesEnd

VillageBridge9_Init_Cutscene:
    ActorsPauseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x98000, 0, 0x98000, 30
    EvCameraWait
    MultiMessage 0, 8, 6, 1
    VMSleep 60
    MessageWindowCloseNumber 1
    MultiMessage 1, 18, 13, 2
    VMSleep 60
    MessageWindowCloseNumber 2
    VMSleep 30
    ActorCommandExec 0, VillageBridge9_Movement_Cutscene_Lady_1
    ActorCommandWait
    VMSleep 30
    ActorCommandExec 0, VillageBridge9_Movement_Cutscene_Lady_2
    ActorCommandWait
    // "Eeek![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VillageBridge9_Text_Eeek, 0, 1, 0
    MessageWindowCloseAll
    EvCameraReturn 20
    ActorWalkRoute 0, 14, 9, 1, 4, 0
    ActorCommandWait
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    ActorCommandExec 0, VillageBridge9_Movement_Cutscene_Lady_3
    ActorCommandWait
    // "I'm practicing.\nGet out!![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VillageBridge9_Text_ImPracticingGetOut, 0, 1, 0
    MessageWindowCloseAll
    ActorCommandExec 0, VillageBridge9_Movement_Cutscene_Lady_4
    ActorCommandExec 255, VillageBridge9_Movement_Cutscene_Lady_4
    ActorCommandWait
    MapChangeWarp ZONE_VILLAGE_BRIDGE, 31, 39, 3
    FlagSet EVENT_FLAG_VILLAGE_BRIDGE_9_SEEN_CUTSCENE
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0

VillageBridge9_Movement_Cutscene_Lady_1:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

VillageBridge9_Movement_Cutscene_Lady_3:
    Move MOVEMENT_JUMP_DOWN_1_G8F, 2
    MoveEnd

VillageBridge9_Movement_Cutscene_Lady_4:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

VillageBridge9_Movement_Cutscene_Lady_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
