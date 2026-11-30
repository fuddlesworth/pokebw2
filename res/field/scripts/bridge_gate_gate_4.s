#include "asm/field_script.inc"
#include "text/script/bridge_gate_gate_4.h"

    ScriptEntry BridgeGateGate4_Bg_GateBoard
    ScriptEntry BridgeGateGate4_Npc_GateAttendant
    ScriptEntry BridgeGateGate4_Npc_BackersM
    ScriptEntriesEnd

BridgeGateGate4_Bg_GateBoard:
    ActorsPauseAll
    GimmickGateViewBoard 36
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate4_Npc_GateAttendant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "As its name suggests, Village Bridge\nis a bridge with a village on it![f000]븁\u0000\nThat's right! No matter what anyone\nelse says, that's what I think it is!"
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate4_Text_ItsNameSuggestsVillage, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate4_Npc_BackersM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Dark musicians of\nVillage Bridge aren't too bad..."
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate4_Text_DarkMusiciansVillageBridge, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
