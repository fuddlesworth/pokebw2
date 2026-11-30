#include "asm/field_script.inc"
#include "text/script/virbank_city_4.h"

    ScriptEntry VirbankCity4_Npc_Kid
    ScriptEntry VirbankCity4_Npc_Artist
    ScriptEntry VirbankCity4_Npc_Elder
    ScriptEntriesEnd

VirbankCity4_Npc_Kid:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I will be a hero and become friends\nwith Reshiram![f000]븁\u0000\nReshiram is a legendary Pokémon!\nBut, I don't know it very well..."
    // "I will be a hero and become friends\nwith Zekrom![f000]븁\u0000\nZekrom is a legendary Pokémon!\nBut, I don't know it very well..."
    ActorMessageVersioned 1024, VirbankCity4_Text_WillHeroBecomeFriends_2, VirbankCity4_Text_WillHeroBecomeFriends, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity4_Npc_Artist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "It was two years ago...\nA bunch of people who identified[f000]븀\u0000\nthemselves as Team Plasma tried[f000]븀\u0000\nto control Unova under the hero[f000]븀\u0000\nwho was with the legendary white[f000]븀\u0000\nPokémon, Reshiram."
    // "It was two years ago...\nA bunch of people who identified[f000]븀\u0000\nthemselves as Team Plasma tried[f000]븀\u0000\nto control Unova under the hero[f000]븀\u0000\nwho was with the legendary black[f000]븀\u0000\nPokémon, Zekrom."
    ActorMessageVersioned 1024, VirbankCity4_Text_TwoYearsAgoBunch_2, VirbankCity4_Text_TwoYearsAgoBunch, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity4_Npc_Elder:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh?\nAre you a Pokémon Trainer?[f000]븁\u0000\nMy grandchild was also visiting\nPokémon Gyms with his Pokémon[f000]븀\u0000\nin various places and collecting Badges."
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity4_Text_OhPokemonTrainerGrandchild, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
