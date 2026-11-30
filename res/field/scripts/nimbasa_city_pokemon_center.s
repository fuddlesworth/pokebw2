#include "asm/field_script.inc"
#include "text/script/nimbasa_city_pokemon_center.h"

// Script plugin 13, from the zones that use this file

    ScriptEntry NimbasaCityPokemonCenter_Npc_Nurse
    ScriptEntry NimbasaCityPokemonCenter_Npc_Nurse_2
    ScriptEntry NimbasaCityPokemonCenter_Npc_Gentleman
    ScriptEntry NimbasaCityPokemonCenter_Npc_Lady
    ScriptEntry NimbasaCityPokemonCenter_Npc_PokemonCry
    ScriptEntriesEnd

NimbasaCityPokemonCenter_Npc_Nurse:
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

NimbasaCityPokemonCenter_Npc_Nurse_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 4
    WorkSet 0x8001, 2
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCityPokemonCenter_Npc_Gentleman:
    ActorsPauseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    VMStackPush 0x8005
    VMStackPush 0x8006
    WorkSet 0x8000, 72
    WorkSet 0x8001, 10
    WorkSet 0x8002, 305
    WorkSet 0x8003, 0
    WorkSet 0x8004, 1
    WorkSet 0x8005, 1
    RTGetTextFile 0x8006
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpaceFlag)
    VMStackPop 0x8006
    VMStackPop 0x8005
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCityPokemonCenter_Npc_Lady:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My beauteous Minccino!\nI met it on Route 5.[f000]븁\u0000\nI'm pretty sure it will be popular\nin musicals!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCityPokemonCenter_Text_BeauteousMinccinoMetRoute, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCityPokemonCenter_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 572, 0
    // "Chulululucha!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCityPokemonCenter_Text_Chulululucha, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
