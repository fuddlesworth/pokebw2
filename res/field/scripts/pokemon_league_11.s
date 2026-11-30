#include "asm/field_script.inc"
#include "text/script/pokemon_league_11.h"

// Script plugin 13, from the zones that use this file

    ScriptEntry PokemonLeague11_Npc_Model77A
    ScriptEntry PokemonLeague11_Npc_Model77B
    ScriptEntry PokemonLeague11_Npc_AceTrainerF
    ScriptEntry PokemonLeague11_Npc_Veteran
    ScriptEntriesEnd

PokemonLeague11_Npc_Model77A:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 255
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokemonLeague11_Npc_Model77B:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 10
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokemonLeague11_Npc_Veteran:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "No matter how many times the Elite Four\ndefeat me...[f000]븁\u0000\nI'll keep moving forward\nwith my Pokémon!"
    ParentActorMessage MSGFILE_SCRIPT, PokemonLeague11_Text_NoMatterHowMany, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokemonLeague11_Npc_AceTrainerF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Understand what type of Pokémon\neach of the Elite Four uses.[f000]븀\u0000\nThat is a shortcut for victory!"
    ParentActorMessage MSGFILE_SCRIPT, PokemonLeague11_Text_UnderstandWhatTypePokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
