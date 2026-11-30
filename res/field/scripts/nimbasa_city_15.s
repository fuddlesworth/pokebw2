#include "asm/field_script.inc"
#include "text/script/nimbasa_city_15.h"

    ScriptEntry NimbasaCity15_Npc_AceTrainerM
    ScriptEntry NimbasaCity15_Npc_AceTrainerF
    ScriptEntry NimbasaCity15_Npc_PokemonCry
    ScriptEntriesEnd

NimbasaCity15_Npc_AceTrainerM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Shiny Krokorok...\nWow. Those colors blew my mind!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity15_Text_ShinyKrokorokWowThose, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity15_Npc_AceTrainerF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I hear the Pokémon that\nlook like they're gleaming when[f000]븀\u0000\nthey come out of the grass[f000]븀\u0000\nare called Shiny Pokémon!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity15_Text_HearPokemonLookLike, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity15_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 552, 0
    // "Nuha nuha nuhaha!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity15_Text_NuhaNuhaNuhaha, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
