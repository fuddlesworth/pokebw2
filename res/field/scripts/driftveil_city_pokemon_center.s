#include "asm/field_script.inc"
#include "text/script/driftveil_city_pokemon_center.h"

// Script plugin 13, from the zones that use this file

    ScriptEntry DriftveilCityPokemonCenter_Npc_Nurse
    ScriptEntry DriftveilCityPokemonCenter_Npc_Clerk
    ScriptEntry DriftveilCityPokemonCenter_Npc_Attendant
    ScriptEntry DriftveilCityPokemonCenter_Npc_PokefanF
    ScriptEntriesEnd

DriftveilCityPokemonCenter_Npc_Nurse:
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

DriftveilCityPokemonCenter_Npc_Clerk:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 5
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityPokemonCenter_Npc_Attendant:
    ActorsPauseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    VMStackPush 0x8005
    VMStackPush 0x8006
    WorkSet 0x8000, 11
    WorkSet 0x8001, 3
    WorkSet 0x8002, 122
    WorkSet 0x8003, 1
    WorkSet 0x8004, 2
    WorkSet 0x8005, 2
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

DriftveilCityPokemonCenter_Npc_PokefanF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hotels now line Driftveil.[f000]븁\u0000\nI guess Driftveil's heartbreaker,\nCharles, isn't the big attraction now..."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityPokemonCenter_Text_HotelsNowLineDriftveil, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
