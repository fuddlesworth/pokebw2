#include "asm/field_script.inc"
#include "text/script/bridge_gate_gate_6.h"

    ScriptEntry BridgeGateGate6_Npc_VeteranF
    ScriptEntry BridgeGateGate6_Npc_PokemonCryMwaan
    ScriptEntry BridgeGateGate6_Npc_ScientistM
    ScriptEntriesEnd

BridgeGateGate6_Npc_VeteranF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I searched many other places\nbesides Route 13 and, finally,[f000]븀\u0000\nI met my partner here!"
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate6_Text_SearchedManyOtherPlaces, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate6_Npc_PokemonCryMwaan:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 575, 0
    // "Mwaan! ♪"
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate6_Text_Mwaan, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate6_Npc_ScientistM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "What do people buy from the\nvending machine?[f000]븁\u0000\nI've diligently checked this...\nAnd I learned something.[f000]븁\u0000\nThe chance of getting an extra\nitem is three percent!"
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate6_Text_WhatPeopleBuyFrom, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
