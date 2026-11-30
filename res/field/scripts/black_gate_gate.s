#include "asm/field_script.inc"
#include "text/script/black_gate_gate.h"

    ScriptEntry BlackGateGate_Bg_GateBoard
    ScriptEntry BlackGateGate_Npc_GateAttendant
    ScriptEntry BlackGateGate_Npc_BackpackerF
    ScriptEntry BlackGateGate_Npc_PokefanMBlackTower
    ScriptEntriesEnd

BlackGateGate_Bg_GateBoard:
    ActorsPauseAll
    GimmickGateViewBoard 36
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackGateGate_Npc_GateAttendant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If you pass through this gate...\nWhere could it be connected to?"
    ParentActorMessage MSGFILE_SCRIPT, BlackGateGate_Text_IfPassThroughGate, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackGateGate_Npc_BackpackerF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "People come and go from\nthe cities and the country while[f000]븀\u0000\nsearching for a place where they belong."
    ParentActorMessage MSGFILE_SCRIPT, BlackGateGate_Text_PeopleComeGoFrom, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackGateGate_Npc_PokefanMBlackTower:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Unova's Challenge...\nBlack Tower or White Treehollow...[f000]븀\u0000\nWhat in the world are they like?"
    ParentActorMessage MSGFILE_SCRIPT, BlackGateGate_Text_UnovasChallengeBlackTower, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
