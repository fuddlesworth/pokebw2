#include "asm/field_script.inc"
#include "text/script/driftveil_city_gate.h"

    ScriptEntry DriftveilCityGate_Event_A
    ScriptEntry DriftveilCityGate_Event_B
    ScriptEntry DriftveilCityGate_Npc_PokefanF
    ScriptEntry DriftveilCityGate_Npc_Roughneck
    ScriptEntriesEnd

DriftveilCityGate_Event_A:
    VMHalt

DriftveilCityGate_Event_B:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGate_Npc_PokefanF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "                                                                               "
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGate_Text_Empty, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGate_Npc_Roughneck:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "                                                                  "
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGate_Text_Empty_2, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
