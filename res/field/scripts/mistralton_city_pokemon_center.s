#include "asm/field_script.inc"
#include "text/script/mistralton_city_pokemon_center.h"

// Script plugin 13, from the zones that use this file

    ScriptEntry MistraltonCityPokemonCenter_Npc_Nurse
    ScriptEntry MistraltonCityPokemonCenter_Npc_Nurse_2
    ScriptEntry MistraltonCityPokemonCenter_Npc_Pilot
    ScriptEntry MistraltonCityPokemonCenter_Npc_PokemonCry
    ScriptEntry MistraltonCityPokemonCenter_Npc_SchoolKidF
    ScriptEntriesEnd

MistraltonCityPokemonCenter_Npc_Nurse:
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

MistraltonCityPokemonCenter_Npc_Nurse_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 6
    WorkSet 0x8001, 2
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCityPokemonCenter_Npc_Pilot:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Entralink... Some say it's the source\nof the special powers in Unova.[f000]븁\u0000\nThe Entree and Pass Powers...\nEven now, they're very mysterious."
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCityPokemonCenter_Text_EntralinkSomeSayIts, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCityPokemonCenter_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 580, 0
    // "Kwack!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCityPokemonCenter_Text_Kwack, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCityPokemonCenter_Npc_SchoolKidF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "After our Pokémon battle,\nI felt a little burned out.[f000]븁\u0000\nBut, as long as my dear Litwick is\nwith me, I'll be OK anytime, anywhere!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCityPokemonCenter_Text_AfterOurPokemonBattle, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
