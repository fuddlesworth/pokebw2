#include "asm/field_script.inc"
#include "text/script/undella_gate.h"

    ScriptEntry UndellaGate_Bg_BulletinBoard
    ScriptEntry UndellaGate_Npc_GateAttendant
    ScriptEntry UndellaGate_Npc_Dancer
    ScriptEntriesEnd

UndellaGate_Bg_BulletinBoard:
    ActorsPauseAll
    GimmickGateViewBoard 36
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UndellaGate_Npc_GateAttendant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The longest road in Unova...\nI heard it's Route 13."
    ParentActorMessage MSGFILE_SCRIPT, UndellaGate_Text_LongestRoadUnovaHeard, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UndellaGate_Npc_Dancer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I love to clear my path by\nhaving Pokémon use Hidden Moves!"
    ParentActorMessage MSGFILE_SCRIPT, UndellaGate_Text_LoveClearPathBy, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
