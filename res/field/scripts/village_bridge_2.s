#include "asm/field_script.inc"
#include "text/script/village_bridge_2.h"

    ScriptEntry VillageBridge2_Npc_Artist
    ScriptEntry VillageBridge2_Npc_Man
    ScriptEntry VillageBridge2_Npc_Aide
    ScriptEntriesEnd

VillageBridge2_Npc_Artist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My great-great-great-grandfather and\nhis Gurdurr worked together and built[f000]븀\u0000\nthis Village Bridge."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge2_Text_GreatGreatGreatGrandfather, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge2_Npc_Man:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'll be a stonecutter like my grandpa!\nI can get help from powerful Pokémon!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge2_Text_IllStonecutterLikeGrandpa, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge2_Npc_Aide:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If Team Plasma had tricked everyone\ninto releasing all their Pokémon,[f000]븀\u0000\nit would have been impossible[f000]븀\u0000\nto build a bridge like this.[f000]븁\u0000\nPeople and Pokémon are inseparable...[f000]븁\u0000\nThe relationship is not more or less\nthan that. That's what I believe."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge2_Text_IfTeamPlasmaHad, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
