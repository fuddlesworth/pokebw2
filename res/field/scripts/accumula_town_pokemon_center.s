#include "asm/field_script.inc"
#include "text/script/accumula_town_pokemon_center.h"

// Script plugin 13, from the zones that use this file

    ScriptEntry AccumulaTownPokemonCenter_Npc_NurseCounterRight
    ScriptEntry AccumulaTownPokemonCenter_Npc_NurseCounterLeft
    ScriptEntry AccumulaTownPokemonCenter_Npc_PersonPcBoxes
    ScriptEntry AccumulaTownPokemonCenter_Npc_LassPokedex
    ScriptEntriesEnd

AccumulaTownPokemonCenter_Npc_NurseCounterRight:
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

AccumulaTownPokemonCenter_Npc_NurseCounterLeft:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 0
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AccumulaTownPokemonCenter_Npc_PersonPcBoxes:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm looking at my PC Boxes and\ngoing over my journey so far.[f000]븁\u0000\nYou know, remembering when I met this\nPokémon or where I caught that one.[f000]븁\u0000\n...Just mulling over things like that.[f000]븁\u0000\nMaybe I'll change my party Pokémon\nand go back to one of those places again."
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTownPokemonCenter_Text_ImLookingPcBoxes, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AccumulaTownPokemonCenter_Npc_LassPokedex:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh wow! A Pokédex!\nHey! How full is your Habitat List?"
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTownPokemonCenter_Text_OhWowPokedexHey, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
