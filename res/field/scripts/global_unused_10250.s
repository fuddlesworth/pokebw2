#include "asm/field_script.inc"

    ScriptEntry Unused10250_Global_Empty
    ScriptEntriesEnd

Unused10250_Global_Empty:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
