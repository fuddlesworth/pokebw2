#include "asm/field_script.inc"
#include "text/script/lentimas_town_pokemon_center.h"

// Script plugin 13, from the zones that use this file

    ScriptEntry LentimasTownPokemonCenter_Npc_BattleGirl
    ScriptEntry LentimasTownPokemonCenter_Npc_Villager
    ScriptEntry LentimasTownPokemonCenter_Npc_Hiker
    ScriptEntry LentimasTownPokemonCenter_Npc_Nurse
    ScriptEntry LentimasTownPokemonCenter_Npc_Nurse_2
    ScriptEntriesEnd

LentimasTownPokemonCenter_Npc_Nurse:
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

LentimasTownPokemonCenter_Npc_Nurse_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 25
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LentimasTownPokemonCenter_Npc_BattleGirl:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "A cool mind feels no heat!"
    ParentActorMessage MSGFILE_SCRIPT, LentimasTownPokemonCenter_Text_CoolMindFeelsNo, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LentimasTownPokemonCenter_Npc_Villager:
    ActorsPauseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    VMStackPush 0x8005
    VMStackPush 0x8006
    WorkSet 0x8000, 247
    WorkSet 0x8001, 1
    WorkSet 0x8002, 294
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

LentimasTownPokemonCenter_Npc_Hiker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hmm?\nAre you going to check the volcano, too?[f000]븁\u0000\nThe volcano here is the same kind of\nvolcano as Stark Mountain in the[f000]븀\u0000\nSinnoh region."
    ParentActorMessage MSGFILE_SCRIPT, LentimasTownPokemonCenter_Text_HmmGoingCheckVolcano, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
