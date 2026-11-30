#include "asm/field_script.inc"

    ScriptEntry BlackCityGate_Event_Placeholder
    ScriptEntry BlackCityGate_Event_PlaceholderB
    ScriptEntry BlackCityGate_Event_PlaceholderC
    ScriptEntriesEnd

BlackCityGate_Event_PlaceholderB:
    VMHalt

BlackCityGate_Event_Placeholder:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackCityGate_Event_PlaceholderC:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
