#include "asm/field_script.inc"
#include "text/script/aspertia_city_6.h"

    ScriptEntry AspertiaCity6_Npc_NurseryAide
    ScriptEntry AspertiaCity6_Npc_HeyPokemonWhoa
    ScriptEntriesEnd

AspertiaCity6_Npc_NurseryAide:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_FIELD_MENU_HAS_POKEMON
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0039
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Since Poké Balls were invented,\nanyone can be with Pokémon![f000]븁\u0000\nWe take it for granted now, but\nif you think about it, it's amazing!"
    ParentActorMessage MSGFILE_SCRIPT, AspertiaCity6_Text_SincePokeBallsWere, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_004D

L_0039:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "What kind of relationship do you want\nwith the Pokémon you meet?[f000]븁\u0000\nI'm happy just having them by my side!"
    ParentActorMessage MSGFILE_SCRIPT, AspertiaCity6_Text_WhatKindRelationshipWant, 0, 0
    LastKeyWait
    ActorMessageClose

L_004D:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AspertiaCity6_Npc_HeyPokemonWhoa:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_FIELD_MENU_HAS_POKEMON
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0086
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hey! Is that your Pokémon?\nWhoa! Cool!"
    // "Hey! Is that your Pokémon?\nWhoa! Cool!"
    ActorMessageGendered 1024, AspertiaCity6_Text_HeyPokemonWhoaCool, AspertiaCity6_Text_HeyPokemonWhoaCool_2, 1, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_009A

L_0086:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I want to have a Pokémon battle soon!"
    ParentActorMessage MSGFILE_SCRIPT, AspertiaCity6_Text_WantHavePokemonBattle, 0, 0
    LastKeyWait
    ActorMessageClose

L_009A:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
