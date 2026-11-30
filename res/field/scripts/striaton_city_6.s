#include "asm/field_script.inc"
#include "text/script/striaton_city_6.h"

    ScriptEntry StriatonCity6_Npc_NicknameGentleman
    ScriptEntry StriatonCity6_Npc_Traveler
    ScriptEntry StriatonCity6_Npc_Aide
    ScriptEntriesEnd

StriatonCity6_Npc_NicknameGentleman:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "What sort of nicknames\ndo you give your Pokémon?[f000]븁\u0000\nWhat I like to do is give all my Pokémon\nnames that end with “-ington\"!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity6_Text_WhatSortNicknamesGive, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StriatonCity6_Npc_Traveler:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "So I plan on going abroad again\nand doing some Pokémon battling.[f000]븁\u0000\nIn other regions, you discover a lot\nabout things you took for granted."
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity6_Text_PlanGoingAbroadAgain, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StriatonCity6_Npc_Aide:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Traveling Trainer, does your family\ncall you often on the Xtransceiver,[f000]븀\u0000\nor do they wait for you to call?"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity6_Text_TravelingTrainerDoesFamily, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
