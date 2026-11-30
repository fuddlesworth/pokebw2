#include "asm/field_script.inc"
#include "text/script/plasma_frigate_14.h"

    ScriptEntry PlasmaFrigate14_Npc_GruntFSorry
    ScriptEntry PlasmaFrigate14_Npc_PokemonCry
    ScriptEntriesEnd

PlasmaFrigate14_Npc_GruntFSorry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "This Pokémon... I feel sorry for it\nbecause it's been left alone.[f000]븁\u0000\nWhat should I do? Should I ask the guys\nin Driftveil City to take care of it...?"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate14_Text_PokemonFeelSorryBecause, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate14_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 505, 0
    // "Squuu..."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate14_Text_Squuu, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
