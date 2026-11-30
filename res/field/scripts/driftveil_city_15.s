#include "asm/field_script.inc"
#include "text/script/driftveil_city_15.h"

    ScriptEntry DriftveilCity15_Npc_VeteranF
    ScriptEntry DriftveilCity15_Npc_Pokemon
    ScriptEntry DriftveilCity15_Npc_BackersF
    ScriptEntry DriftveilCity15_Npc_Youngster
    ScriptEntriesEnd

DriftveilCity15_Npc_VeteranF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh? By any chance, was your mother\nworking in a Pokémon Center[f000]븀\u0000\nas a receptionist?[f000]븁\u0000\nYou look very similar to her."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity15_Text_OhByAnyChance, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity15_Npc_Pokemon:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 559, 0
    // "Garcs!\nGarcs!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity15_Text_GarcsGarcs, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity15_Npc_BackersF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When things change, I prefer the way\nit was, and when things don't change,[f000]븀\u0000\nI get bored...[f000]븀\u0000\nI have a twisted mind."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity15_Text_WhenThingsChangePrefer, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity15_Npc_Youngster:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Pokémon next door...\nI feel like it's intimidating me..."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity15_Text_PokemonNextDoorFeel, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
