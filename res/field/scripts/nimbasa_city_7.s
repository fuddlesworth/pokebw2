#include "asm/field_script.inc"
#include "text/script/nimbasa_city_7.h"

    ScriptEntry NimbasaCity7_Init_StadiumSetup
    ScriptEntry NimbasaCity7_Npc_Striker
    ScriptEntry NimbasaCity7_Npc_Striker_2
    ScriptEntry NimbasaCity7_Npc_Striker_3
    ScriptEntry NimbasaCity7_Npc_Striker_4
    ScriptEntry NimbasaCity7_Npc_Striker_5
    ScriptEntry NimbasaCity7_Npc_Striker_6
    ScriptEntry NimbasaCity7_Npc_Striker_7
    ScriptEntry NimbasaCity7_Npc_PokemonCry
    ScriptEntry NimbasaCity7_Npc_PokemonCry_2
    ScriptEntriesEnd

NimbasaCity7_Init_StadiumSetup:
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
    VMJumpIf CMP_STACK, L_00A5
    StadiumLoadTrainerTable
    GetRandomDistinctSix EVENT_WORK_0x416d, EVENT_WORK_0x416e, EVENT_WORK_0x416f, EVENT_WORK_0x4170, EVENT_WORK_0x4171, EVENT_WORK_0x4172
    StadiumFreeTrainerTable

L_00A5:
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_BACKERS_A
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_BACKERS_B
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_WORKER_1
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_WORKER_2
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_WORKER_3
    TrainerCardHasBadge 0x8020, 4
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00D6
    FlagReset EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_BACKERS_A

L_00D6:
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00F9
    FlagReset EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_BACKERS_B
    FlagReset EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_WORKER_1
    FlagReset EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_WORKER_2
    FlagReset EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_WORKER_3

L_00F9:
    StadiumLoadTrainerTable
    StadiumSetupActorSingle 6, 9, 1
    StadiumSetupActorSingle 7, 10, 1
    StadiumSetupActorSingle 8, 11, 1
    TrainerCardHasBadge 0x8020, 4
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_014E
    StadiumSetupActorSingle 6, 9, 2
    StadiumSetupActorSingle 7, 10, 2
    StadiumSetupActorSingle 8, 11, 2
    StadiumSetupActorsDouble 19, 12, 22, 2

L_014E:
    TrainerCardHasBadge 0x8020, 6
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0189
    StadiumSetupActorSingle 6, 9, 3
    StadiumSetupActorSingle 7, 10, 3
    StadiumSetupActorSingle 8, 11, 3
    StadiumSetupActorsDouble 19, 12, 22, 3

L_0189:
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01D6
    StadiumSetupActorSingle 6, 9, 4
    StadiumSetupActorSingle 7, 10, 4
    StadiumSetupActorSingle 8, 11, 4
    StadiumSetupActorsDouble 19, 12, 22, 4
    StadiumSetupActorsDouble 20, 13, 23, 4
    StadiumSetupActorsTriple 14, 15, 16, EVENT_WORK_0x416d, EVENT_WORK_0x416e, EVENT_WORK_0x416f

L_01D6:
    StadiumFreeTrainerTable
    WorkSetConst 0x8020, 0
    VMHalt

NimbasaCity7_Npc_Striker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Everybody makes mistakes.[f000]븁\u0000\nBut goalkeepers cannot afford a mistake,\nbecause they cannot score goals to make[f000]븀\u0000\nup for it.[f000]븁\u0000\nIf one Pokémon on a team makes a\nmistake, however, the other Pokémon[f000]븀\u0000\nand their Trainer can cover for it!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity7_Text_EverybodyMakesMistakesBut, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity7_Npc_Striker_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If a Striker catches a teammate's eye,\nthey understand each other.[f000]븁\u0000\nA Pokémon and its Trainer are the same.\nDon't you agree?"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity7_Text_IfStrikerCatchesTeammates, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity7_Npc_Striker_3:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Really strong Trainers thoroughly do\nwhatever they can do!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity7_Text_ReallyStrongTrainersThoroughly, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity7_Npc_Striker_4:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Soccer is beautiful and fun!\nPokémon are also beautiful and fun!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity7_Text_SoccerBeautifulFunPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity7_Npc_Striker_5:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Soccer with Pokémon is Pokémon soccer.\nThe abbreviation is...Poker?[f000]븀\u0000\nNo, wait, that's a fireplace tool.[f000]븀\u0000\nHow about Poccer?"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity7_Text_SoccerPokemonPokemonSoccer, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity7_Npc_Striker_6:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Throw a sound pass to a team member![f000]븁\u0000\nAfter that, to receive a sound pass,\nyou'll need to move swiftly."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity7_Text_ThrowSoundPassTeam, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity7_Npc_Striker_7:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Run! Run!\nJust think about running!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity7_Text_RunRunJustThink, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity7_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 504, 0
    // "Squeeskwaa!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity7_Text_Squeeskwaa, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity7_Npc_PokemonCry_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 504, 0
    // "Meep! ♪"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity7_Text_Meep, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
