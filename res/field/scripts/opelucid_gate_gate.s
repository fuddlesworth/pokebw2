#include "asm/field_script.inc"

    ScriptEntry OpelucidGateGate_Event_ViewBoard
    ScriptEntriesEnd

OpelucidGateGate_Event_ViewBoard:
    ActorsPauseAll
    GimmickGateViewBoard 36
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
