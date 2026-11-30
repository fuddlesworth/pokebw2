#include "asm/field_script.inc"
#include "text/script/black_city_pokemon_center.h"

// Script plugin 13, from the zones that use this file

    ScriptEntry BlackCityPokemonCenter_Npc_NurseCounterRight
    ScriptEntry BlackCityPokemonCenter_Npc_NurseCounterLeft
    ScriptEntry BlackCityPokemonCenter_Npc_BackpackerM
    ScriptEntriesEnd

BlackCityPokemonCenter_Npc_NurseCounterRight:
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

BlackCityPokemonCenter_Npc_NurseCounterLeft:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 13
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackCityPokemonCenter_Npc_BackpackerM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Have you heard about the keys? They can\nswitch between black and white..."
    ParentActorMessage MSGFILE_SCRIPT, BlackCityPokemonCenter_Text_HaveHeardAboutKeys, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
