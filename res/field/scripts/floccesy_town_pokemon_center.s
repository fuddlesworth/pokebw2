#include "asm/field_script.inc"
#include "text/script/floccesy_town_pokemon_center.h"

// Script plugin 13, from the zones that use this file

    ScriptEntry FloccesyTownPokemonCenter_Npc_Nurse
    ScriptEntry FloccesyTownPokemonCenter_Npc_Clerk
    ScriptEntry FloccesyTownPokemonCenter_Npc_Advice
    ScriptEntry FloccesyTownPokemonCenter_Npc_SchoolKidGender
    ScriptEntry FloccesyTownPokemonCenter_Npc_BackersM
    ScriptEntriesEnd

FloccesyTownPokemonCenter_Npc_Advice:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Here is a little advice!\nKeep a lot of Potions![f000]븁\u0000\nHere is some more advice!\nKeep a lot of Poké Balls, too!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyTownPokemonCenter_Text_HereLittleAdviceKeep, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyTownPokemonCenter_Npc_SchoolKidGender:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkSetConst 0x8020, 0
    PokemonPartyGetMemberByType 0x8020, 2
    WordSetPartyPokemonSpecies 0, 0x8020
    WorkSetConst 0x8021, 0
    PokemonPartyGetParam 0x8021, 0x8020, 110
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0082
    // "Your [f000]ā\u0001\u0000 is male![f000]븁\u0000\nI wonder what the difference is\nbetween male and female Pokémon."
    ActorMessage MSGFILE_SCRIPT, FloccesyTownPokemonCenter_Text_MaleWonderWhatDifference, 9, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_00BB

L_0082:
    VMStackPush 0x8021
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00AB
    // "Your [f000]ā\u0001\u0000 is female![f000]븁\u0000\nI wonder what the difference is\nbetween male and female Pokémon."
    ActorMessage MSGFILE_SCRIPT, FloccesyTownPokemonCenter_Text_FemaleWonderWhatDifference, 9, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_00BB

L_00AB:
    // "Your [f000]ā\u0001\u0000...\nIts gender is unknown.[f000]븁\u0000\nI wonder what the difference is between\nmale and female Pokémon."
    ActorMessage MSGFILE_SCRIPT, FloccesyTownPokemonCenter_Text_ItsGenderUnknownWonder, 9, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_00BB:
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8020, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyTownPokemonCenter_Npc_BackersM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I read the Help on the PC.\nI feel I became smarter!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyTownPokemonCenter_Text_ReadHelpPcFeel, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyTownPokemonCenter_Npc_Nurse:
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

FloccesyTownPokemonCenter_Npc_Clerk:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 24
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
