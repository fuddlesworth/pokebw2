#include "asm/field_script.inc"
#include "text/script/lentimas_town_3.h"

    ScriptEntry LentimasTown3_Npc_BattleGirl
    ScriptEntry LentimasTown3_Npc_Artist
    ScriptEntry LentimasTown3_Npc_Villager
    ScriptEntriesEnd

LentimasTown3_Npc_BattleGirl:
    ActorsPauseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    VMStackPush 0x8005
    VMStackPush 0x8006
    WorkSet 0x8000, 384
    WorkSet 0x8001, 1
    WorkSet 0x8002, 118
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

LentimasTown3_Npc_Artist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I was born here and will die here.[f000]븁\u0000\nLentimas Town is a country town,\nbut I don't mind, because I don't know[f000]븀\u0000\nanywhere else."
    ParentActorMessage MSGFILE_SCRIPT, LentimasTown3_Text_BornHereWillDie, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LentimasTown3_Npc_Villager:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "There is nothing but beauty here,\nbut Skyla delivers things[f000]븀\u0000\nwe don't have."
    ParentActorMessage MSGFILE_SCRIPT, LentimasTown3_Text_ThereNothingButBeauty, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
