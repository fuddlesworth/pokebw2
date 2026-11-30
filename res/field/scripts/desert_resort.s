#include "asm/field_script.inc"
#include "text/script/desert_resort.h"

    ScriptEntry DesertResort_Sign_DesertResort
    ScriptEntry DesertResort_Npc_SchoolKid
    ScriptEntry DesertResort_Npc_Pokefan
    ScriptEntriesEnd

DesertResort_Sign_DesertResort:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Desert Resort Ahead\nIt's nicer than the average desert!"
    MessagePlaceSign DesertResort_Text_DesertResortAheadIts, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DesertResort_Npc_SchoolKid:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Go through the gate, and just head\nstraight. That's how you get to[f000]븀\u0000\nthe Relic Castle."
    ParentActorMessage MSGFILE_SCRIPT, DesertResort_Text_GoThroughGateJust, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DesertResort_Npc_Pokefan:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Desert Resort is vast, and\nthe Pokémon here are strong![f000]븀\u0000\nIt's an ideal place to test your skills!"
    ParentActorMessage MSGFILE_SCRIPT, DesertResort_Text_DesertResortVastPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
