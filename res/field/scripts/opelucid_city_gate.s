#include "asm/field_script.inc"
#include "text/script/opelucid_city_gate.h"

    ScriptEntry OpelucidCityGate_Event_Unused
    ScriptEntry OpelucidCityGate_Event_UnusedSecond
    ScriptEntry OpelucidCityGate_Npc_Twins
    ScriptEntry OpelucidCityGate_Npc_Harlequin
    ScriptEntriesEnd

OpelucidCityGate_Event_Unused:
    VMHalt

OpelucidCityGate_Event_UnusedSecond:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCityGate_Npc_Twins:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "                                                                                             "
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCityGate_Text_Empty, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCityGate_Npc_Harlequin:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "                                                    "
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCityGate_Text_Empty_2, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
