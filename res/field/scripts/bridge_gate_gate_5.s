#include "asm/field_script.inc"
#include "text/script/bridge_gate_gate_5.h"

    ScriptEntry BridgeGateGate5_Bg_GateBoard
    ScriptEntry BridgeGateGate5_Npc_PersonSorry
    ScriptEntry BridgeGateGate5_Npc_Artist
    ScriptEntry BridgeGateGate5_Npc_Lass
    ScriptEntry BridgeGateGate5_Npc_PokemonCryChichino
    ScriptEntriesEnd

BridgeGateGate5_Bg_GateBoard:
    ActorsPauseAll
    GimmickGateViewBoard 36
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate5_Npc_PersonSorry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "...I'm sorry.\nI ended up losing my uniform."
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate5_Text_ImSorryEndedUp, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate5_Npc_Artist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I did my best to choose a Pokémon\nwho was both cute and strong!"
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate5_Text_DidBestChoosePokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate5_Npc_Lass:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My Minccino!\nMy grandpa caught it for me![f000]븀\u0000\nTail Slap is its specialty!"
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate5_Text_MinccinoGrandpaCaughtTail, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate5_Npc_PokemonCryChichino:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 572, 0
    // "Chichino! ♪"
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate5_Text_Chichino, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
