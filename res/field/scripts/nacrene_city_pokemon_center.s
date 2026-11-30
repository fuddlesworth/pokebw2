#include "asm/field_script.inc"
#include "text/script/nacrene_city_pokemon_center.h"

// Script plugin 13, from the zones that use this file

    ScriptEntry NacreneCityPokemonCenter_Npc_Nurse
    ScriptEntry NacreneCityPokemonCenter_Npc_Nurse_2
    ScriptEntry NacreneCityPokemonCenter_Npc_Lass
    ScriptEntry NacreneCityPokemonCenter_Npc_BackpackerM
    ScriptEntry NacreneCityPokemonCenter_Npc_Reader
    ScriptEntriesEnd

NacreneCityPokemonCenter_Npc_Nurse:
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

NacreneCityPokemonCenter_Npc_Nurse_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 2
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCityPokemonCenter_Npc_Lass:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Pokémon with me right now are the\nones that, out of all those I've met so[f000]븀\u0000\nfar, I've taken a particular shine to!"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCityPokemonCenter_Text_PokemonRightNowOnes, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCityPokemonCenter_Npc_BackpackerM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I hear that the bones in the museum\nwere found in Twist Mountain.[f000]븁\u0000\nThe word is you can find a lot of\nother Fossils there, too."
    ParentActorMessage MSGFILE_SCRIPT, NacreneCityPokemonCenter_Text_HearBonesMuseumWere, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCityPokemonCenter_Npc_Reader:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Phew! I just read all the articles\nin Help on the PC!"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCityPokemonCenter_Text_PhewJustReadAll, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
