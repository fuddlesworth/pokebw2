#include "asm/field_script.inc"

    ScriptEntry WhiteForestGate_Event_Unused
    ScriptEntry WhiteForestGate_Event_Unused_2
    ScriptEntry WhiteForestGate_Event_Unused_3
    ScriptEntriesEnd

WhiteForestGate_Event_Unused_2:
    VMHalt

WhiteForestGate_Event_Unused:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

WhiteForestGate_Event_Unused_3:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
