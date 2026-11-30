#include "asm/field_script.inc"
#include "text/script/undella_town_gate.h"

    ScriptEntry UndellaTownGate_Event_Unused
    ScriptEntry UndellaTownGate_Event_Unused_2
    ScriptEntry UndellaTownGate_Npc_GateAttendant
    ScriptEntry UndellaTownGate_Npc_Hiker
    ScriptEntriesEnd

UndellaTownGate_Event_Unused:
    VMHalt

UndellaTownGate_Event_Unused_2:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UndellaTownGate_Npc_GateAttendant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "                                                                                                    "
    ParentActorMessage MSGFILE_SCRIPT, UndellaTownGate_Text_Empty, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UndellaTownGate_Npc_Hiker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "                                              "
    ParentActorMessage MSGFILE_SCRIPT, UndellaTownGate_Text_Empty_2, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
