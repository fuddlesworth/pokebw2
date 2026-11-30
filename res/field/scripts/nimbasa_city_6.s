#include "asm/field_script.inc"
#include "text/script/nimbasa_city_6.h"

    ScriptEntry NimbasaCity6_Init_StadiumSetup
    ScriptEntry NimbasaCity6_Npc_Infielder
    ScriptEntry NimbasaCity6_Npc_Infielder_2
    ScriptEntry NimbasaCity6_Npc_Infielder_3
    ScriptEntry NimbasaCity6_Npc_Infielder_4
    ScriptEntry NimbasaCity6_Npc_Infielder_5
    ScriptEntry NimbasaCity6_Npc_Infielder_6
    ScriptEntry NimbasaCity6_Npc_Infielder_7
    ScriptEntry NimbasaCity6_Npc_PokemonCry
    ScriptEntriesEnd

NimbasaCity6_Init_StadiumSetup:
    WorkSetConst 0x8020, 0
    VMStackPush EVENT_WORK_0x416d
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_0x416e
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_0x416f
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_0x4170
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_0x4171
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_0x4172
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMStackCmp CMP_OR
    VMStackCmp CMP_OR
    VMStackCmp CMP_OR
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_00A1
    StadiumLoadTrainerTable
    GetRandomDistinctSix EVENT_WORK_0x416d, EVENT_WORK_0x416e, EVENT_WORK_0x416f, EVENT_WORK_0x4170, EVENT_WORK_0x4171, EVENT_WORK_0x4172
    StadiumFreeTrainerTable

L_00A1:
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_BACKERS_A
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_BACKERS_B
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_WORKER_1
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_WORKER_2
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_WORKER_3
    TrainerCardHasBadge 0x8020, 4
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00D2
    FlagReset EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_BACKERS_A

L_00D2:
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00F5
    FlagReset EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_BACKERS_B
    FlagReset EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_WORKER_1
    FlagReset EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_WORKER_2
    FlagReset EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_WORKER_3

L_00F5:
    StadiumLoadTrainerTable
    StadiumSetupActorSingle 3, 15, 1
    StadiumSetupActorSingle 4, 0, 1
    StadiumSetupActorSingle 5, 1, 1
    TrainerCardHasBadge 0x8020, 4
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_014A
    StadiumSetupActorSingle 3, 15, 2
    StadiumSetupActorSingle 4, 0, 2
    StadiumSetupActorSingle 5, 1, 2
    StadiumSetupActorsDouble 17, 2, 11, 2

L_014A:
    TrainerCardHasBadge 0x8020, 6
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0185
    StadiumSetupActorSingle 3, 15, 3
    StadiumSetupActorSingle 4, 0, 3
    StadiumSetupActorSingle 5, 1, 3
    StadiumSetupActorsDouble 17, 2, 11, 3

L_0185:
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01D2
    StadiumSetupActorSingle 3, 15, 4
    StadiumSetupActorSingle 4, 0, 4
    StadiumSetupActorSingle 5, 1, 4
    StadiumSetupActorsDouble 17, 2, 11, 4
    StadiumSetupActorsDouble 18, 3, 14, 4
    StadiumSetupActorsTriple 4, 5, 6, EVENT_WORK_0x416d, EVENT_WORK_0x416e, EVENT_WORK_0x416f

L_01D2:
    StadiumFreeTrainerTable
    WorkSetConst 0x8020, 0
    VMHalt

NimbasaCity6_Npc_Infielder:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "To be good at something, you have to do\nit repeatedly, day after day after day."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity6_Text_GoodSomethingHaveRepeatedly, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity6_Npc_Infielder_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When I was a kid, I played catch with\nmy Pokémon!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity6_Text_WhenKidPlayedCatch, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity6_Npc_Infielder_3:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "It's not bad to grow up.[f000]븁\u0000\nBut it's bad to forget what it felt like\nto be a child."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity6_Text_ItsNotBadGrow, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity6_Npc_Infielder_4:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I have baseball, and I have Pokémon...\nHow happy I am!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity6_Text_HaveBaseballHavePokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity6_Npc_Infielder_5:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If you don't swing a bat, you can't hit\na ball.[f000]븁\u0000\nIf you don't do things, you won't fail...\nbut you won't succeed, either."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity6_Text_IfDontSwingBat, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity6_Npc_Infielder_6:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I give 100 percent of my energy all the\ntime! That is the only thing I can do."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity6_Text_Give100PercentEnergy, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity6_Npc_Infielder_7:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "What I brag about is my bat!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity6_Text_WhatBragAboutBat, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity6_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 507, 0
    // "Bwoof!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity6_Text_Bwoof, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
