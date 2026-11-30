#include "asm/field_script.inc"
#include "text/script/bridge_gate_2.h"

    ScriptEntry BridgeGate2_Bg_GateBoard
    ScriptEntry BridgeGate2_Npc_GateAttendant
    ScriptEntry BridgeGate2_Npc_Hiker
    ScriptEntry BridgeGate2_Npc_ClerkF
    ScriptEntriesEnd

BridgeGate2_Bg_GateBoard:
    ActorsPauseAll
    GimmickGateViewBoard 36
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGate2_Npc_GateAttendant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hello! If you cross the Skyarrow Bridge\nfrom here, you'll reach Castelia City."
    ParentActorMessage MSGFILE_SCRIPT, BridgeGate2_Text_HelloIfCrossSkyarrow, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGate2_Npc_Hiker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "They say the Skyarrow Bridge was built\nas a result of the tireless pursuit[f000]븀\u0000\nof a safe and sturdy structure.[f000]븁\u0000\nI wonder what kind of Pokémon built it\nand how they felt while building it."
    ParentActorMessage MSGFILE_SCRIPT, BridgeGate2_Text_TheySaySkyarrowBridge, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGate2_Npc_ClerkF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Use Fly, and you'll be there in no time![f000]븁\u0000\nBut some people prefer to cross\nthat bridge to go to Castelia City."
    ParentActorMessage MSGFILE_SCRIPT, BridgeGate2_Text_UseFlyYoullThere, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
