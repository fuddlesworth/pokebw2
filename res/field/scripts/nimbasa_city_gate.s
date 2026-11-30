#include "asm/field_script.inc"
#include "text/script/nimbasa_city_gate.h"

    ScriptEntry NimbasaCityGate_Event_Unused1
    ScriptEntry NimbasaCityGate_Event_Unused2
    ScriptEntry NimbasaCityGate_Npc_Clerk
    ScriptEntry NimbasaCityGate_Npc_Infielder
    ScriptEntriesEnd

NimbasaCityGate_Event_Unused1:
    VMHalt

NimbasaCityGate_Event_Unused2:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCityGate_Npc_Clerk:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "                                                              "
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCityGate_Text_Empty, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCityGate_Npc_Infielder:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "                                                                         "
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCityGate_Text_Empty_2, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
