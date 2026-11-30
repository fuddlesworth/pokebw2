#include "asm/field_script.inc"
#include "text/script/icirrus_city_gate.h"

    ScriptEntry IcirrusCityGate_Event_Unused1
    ScriptEntry IcirrusCityGate_Event_Unused2
    ScriptEntry IcirrusCityGate_Npc_Waitress
    ScriptEntry IcirrusCityGate_Npc_Traveler
    ScriptEntriesEnd

IcirrusCityGate_Event_Unused1:
    VMHalt

IcirrusCityGate_Event_Unused2:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCityGate_Npc_Waitress:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "                                                                       "
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCityGate_Text_Empty, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCityGate_Npc_Traveler:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "                                                                           "
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCityGate_Text_Empty_2, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
