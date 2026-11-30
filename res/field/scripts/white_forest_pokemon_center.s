#include "asm/field_script.inc"
#include "text/script/white_forest_pokemon_center.h"

// Script plugin 13, from the zones that use this file

    ScriptEntry WhiteForestPokemonCenter_Npc_Nurse
    ScriptEntry WhiteForestPokemonCenter_Npc_Nurse_2
    ScriptEntry WhiteForestPokemonCenter_Npc_Backpacker
    ScriptEntriesEnd

WhiteForestPokemonCenter_Npc_Nurse:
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

WhiteForestPokemonCenter_Npc_Nurse_2:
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

WhiteForestPokemonCenter_Npc_Backpacker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Do you enjoy spending time\nin undisturbed nature?[f000]븁\u0000\nOr do you prefer nature sculpted into\na shape that pleases people?[f000]븁\u0000\nWhich suits you better?"
    ParentActorMessage MSGFILE_SCRIPT, WhiteForestPokemonCenter_Text_EnjoySpendingTimeUndisturbed, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
