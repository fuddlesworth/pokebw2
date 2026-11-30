#include "asm/field_script.inc"
#include "text/script/humilau_city_pokemon_center.h"

// Script plugin 13, from the zones that use this file

    ScriptEntry HumilauCityPokemonCenter_Npc_Nurse
    ScriptEntry HumilauCityPokemonCenter_Npc_Nurse_2
    ScriptEntry HumilauCityPokemonCenter_Npc_Backers
    ScriptEntry HumilauCityPokemonCenter_Npc_Ranger
    ScriptEntriesEnd

HumilauCityPokemonCenter_Npc_Nurse:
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

HumilauCityPokemonCenter_Npc_Nurse_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 23
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCityPokemonCenter_Npc_Backers:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Humilau City was a resort known to\nonly a limited number of people.[f000]븁\u0000\nBut personally, it's more fun\nif many people come to visit the city."
    ParentActorMessage MSGFILE_SCRIPT, HumilauCityPokemonCenter_Text_HumilauCityResortKnown, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCityPokemonCenter_Npc_Ranger:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    PokemonPartyHasMoveAny 0x8020, 57
    DebugPrint 0x8020
    VMStackPush 0x8020
    VMStackPushConst 6
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_00CE
    WordSetPartyPokemonSpecies 0, 0x8020
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Wow, seriously?[f000]븁\u0000\nYour [f000]ā\u0001\u0000 can\nuse Surf![f000]븁\u0000\nCool!\nSeriously, I give mad props to you![f000]븁\u0000\nYou ride and [f000]ā\u0001\u0000 is ridden...\nThe vibe between you and your Pokémon[f000]븀\u0000\nis insanely awesome![f000]븁\u0000\n...Me?[f000]븁\u0000\nI sink like a rock, so\nseriously, no thank you[f000]븀\u0000\nto the sea and waves..."
    ParentActorMessage MSGFILE_SCRIPT, HumilauCityPokemonCenter_Text_WowSeriouslyCanUse, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_00E2

L_00CE:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Wow, seriously?\nYour Pokémon can't use Surf[f000]븀\u0000\nat all![f000]븁\u0000\nYou can't ride the real wave...\nor feel the vibe.[f000]븀\u0000\nSeriously, no thank you!"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCityPokemonCenter_Text_WowSeriouslyPokemonCant, 0, 0
    LastKeyWait
    ActorMessageClose

L_00E2:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
