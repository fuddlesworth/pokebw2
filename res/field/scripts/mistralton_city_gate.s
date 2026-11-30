#include "asm/field_script.inc"
#include "text/script/mistralton_city_gate.h"

    ScriptEntry MistraltonCityGate_Event_Unused1
    ScriptEntry MistraltonCityGate_Event_Unused2
    ScriptEntry MistraltonCityGate_Npc_Roughneck
    ScriptEntry MistraltonCityGate_Npc_Pilot
    ScriptEntriesEnd

MistraltonCityGate_Event_Unused1:
    VMHalt

MistraltonCityGate_Event_Unused2:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCityGate_Npc_Roughneck:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "                                                             "
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCityGate_Text_Empty, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCityGate_Npc_Pilot:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "                                     "
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCityGate_Text_Empty_2, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
