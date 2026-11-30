#include "asm/field_script.inc"
#include "text/script/victory_road_27.h"

// Script plugin 13, from the zones that use this file

    ScriptEntry VictoryRoad27_Npc_Nurse
    ScriptEntry VictoryRoad27_Npc_Nurse_2
    ScriptEntry VictoryRoad27_Npc_AceTrainer
    ScriptEntry VictoryRoad27_Npc_Ranger
    ScriptEntriesEnd

VictoryRoad27_Npc_Nurse:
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

VictoryRoad27_Npc_Nurse_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 9
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VictoryRoad27_Npc_AceTrainer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Thanks to my Pokémon,\nI've collected eight Gym Badges![f000]븁\u0000\nBut I'm too afraid to go further.\nI'm stuck at Victory Road."
    ParentActorMessage MSGFILE_SCRIPT, VictoryRoad27_Text_ThanksPokemonIveCollected, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VictoryRoad27_Npc_Ranger:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "First of all, go through this long and\ndifficult Victory Road.[f000]븁\u0000\nThen, defeat even one of the\nElite Four.[f000]븁\u0000\nIncrease what you can do little by little,\nand get close to the Champion!"
    ParentActorMessage MSGFILE_SCRIPT, VictoryRoad27_Text_FirstAllGoThrough, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
