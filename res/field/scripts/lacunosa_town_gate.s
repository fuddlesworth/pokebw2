#include "asm/field_script.inc"
#include "text/script/lacunosa_town_gate.h"

    ScriptEntry LacunosaTownGate_Event_Unused1
    ScriptEntry LacunosaTownGate_Event_Unused2
    ScriptEntry LacunosaTownGate_Npc_Traveler
    ScriptEntry LacunosaTownGate_Npc_Trainer
    ScriptEntriesEnd

LacunosaTownGate_Event_Unused1:
    VMHalt

LacunosaTownGate_Event_Unused2:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LacunosaTownGate_Npc_Traveler:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "                                                                                         "
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTownGate_Text_Empty, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LacunosaTownGate_Npc_Trainer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "                                                                    "
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTownGate_Text_Empty_2, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
