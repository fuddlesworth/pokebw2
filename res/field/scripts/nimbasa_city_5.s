#include "asm/field_script.inc"
#include "text/script/nimbasa_city_5.h"

    ScriptEntry NimbasaCity5_Init_StadiumSetup
    ScriptEntry NimbasaCity5_Npc_Linebacker
    ScriptEntry NimbasaCity5_Npc_Linebacker_2
    ScriptEntry NimbasaCity5_Npc_Linebacker_3
    ScriptEntry NimbasaCity5_Npc_Linebacker_4
    ScriptEntry NimbasaCity5_Npc_Linebacker_5
    ScriptEntry NimbasaCity5_Npc_Linebacker_6
    ScriptEntry NimbasaCity5_Npc_Linebacker_7
    ScriptEntry NimbasaCity5_Npc_Linebacker_8
    ScriptEntry NimbasaCity5_Npc_Linebacker_9
    ScriptEntry NimbasaCity5_Npc_Linebacker_10
    ScriptEntry NimbasaCity5_Npc_Linebacker_11
    ScriptEntry NimbasaCity5_Npc_Linebacker_12
    ScriptEntry NimbasaCity5_Npc_Linebacker_13
    ScriptEntry NimbasaCity5_Npc_Linebacker_14
    ScriptEntry NimbasaCity5_Npc_Linebacker_15
    ScriptEntry NimbasaCity5_Npc_Gentleman
    ScriptEntry NimbasaCity5_Npc_PokemonCry
    ScriptEntry NimbasaCity5_Npc_PokemonCry_2
    ScriptEntry NimbasaCity5_Npc_PokemonCry_3
    ScriptEntriesEnd

NimbasaCity5_Init_StadiumSetup:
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
    VMJumpIf CMP_STACK, L_00CD
    StadiumLoadTrainerTable
    GetRandomDistinctSix EVENT_WORK_0x416d, EVENT_WORK_0x416e, EVENT_WORK_0x416f, EVENT_WORK_0x4170, EVENT_WORK_0x4171, EVENT_WORK_0x4172
    StadiumFreeTrainerTable

L_00CD:
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_BACKERS_A
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_BACKERS_B
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_WORKER_1
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_WORKER_2
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_WORKER_3
    TrainerCardHasBadge 0x8020, 4
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00FE
    FlagReset EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_BACKERS_A

L_00FE:
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0121
    FlagReset EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_BACKERS_B
    FlagReset EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_WORKER_1
    FlagReset EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_WORKER_2
    FlagReset EVENT_FLAG_NIMBASA_CITY_HIDE_STADIUM_WORKER_3

L_0121:
    StadiumLoadTrainerTable
    StadiumSetupActorSingle 9, 5, 1
    StadiumSetupActorSingle 10, 6, 1
    StadiumSetupActorSingle 11, 7, 1
    TrainerCardHasBadge 0x8020, 4
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0176
    StadiumSetupActorSingle 9, 5, 2
    StadiumSetupActorSingle 10, 6, 2
    StadiumSetupActorSingle 11, 7, 2
    StadiumSetupActorsDouble 15, 3, 23, 2

L_0176:
    TrainerCardHasBadge 0x8020, 6
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01B1
    StadiumSetupActorSingle 9, 5, 3
    StadiumSetupActorSingle 10, 6, 3
    StadiumSetupActorSingle 11, 7, 3
    StadiumSetupActorsDouble 15, 3, 23, 3

L_01B1:
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01FE
    StadiumSetupActorSingle 9, 5, 4
    StadiumSetupActorSingle 10, 6, 4
    StadiumSetupActorSingle 11, 7, 4
    StadiumSetupActorsDouble 15, 3, 23, 4
    StadiumSetupActorsDouble 16, 24, 4, 4
    StadiumSetupActorsTriple 0, 1, 2, EVENT_WORK_0x416d, EVENT_WORK_0x416e, EVENT_WORK_0x416f

L_01FE:
    StadiumFreeTrainerTable
    WorkSetConst 0x8020, 0
    VMHalt

NimbasaCity5_Npc_Linebacker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Athletes who score points, and athletes\nwho support them...[f000]븁\u0000\nDetermining their different roles is the\nkey to building a team!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_AthletesWhoScorePoints, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity5_Npc_Linebacker_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Football is a fun sport that is divided\ninto offense and defense."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_FootballFunSportDivided, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity5_Npc_Linebacker_3:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "His... Those eyes...[f000]븁\u0000\nIt looks like he's coming\nright at me!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_HisThoseEyesLooks, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity5_Npc_Linebacker_4:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "The helmet and pads weigh\n15 to 18 pounds!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_HelmetPadsWeigh15, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity5_Npc_Linebacker_5:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "I've trained and built up my muscles\nby tackling Pokémon![f000]븁\u0000\nNothing can move me!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_IveTrainedBuiltUp, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity5_Npc_Linebacker_6:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "OK! I will defend to the end with moves\nlike Protect and Detect!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_OkWillDefendEnd, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity5_Npc_Linebacker_7:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "My favorite moves?[f000]븁\u0000\n...Hmm.\nI'd say Tackle and Take Down."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_FavoriteMovesHmmId, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity5_Npc_Linebacker_8:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Reading your opponent's attack and\ndeciding your next move...[f000]븁\u0000\nBoth Pokémon battles and football have\nthe same thrill!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_ReadingOpponentsAttackDeciding, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity5_Npc_Linebacker_9:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "The appeal of football?\nLet me see...[f000]븁\u0000\nFirst, just watch a game without thinking\nabout the rules!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_AppealFootballLetSee, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity5_Npc_Linebacker_10:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "I'll protect my team with my whole body\nto avoid our opponents' interference!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_IllProtectTeamWhole, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity5_Npc_Linebacker_11:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "In football, the quarterback is the\nathlete who decides a strategy and[f000]븀\u0000\ncarries it out.[f000]븁\u0000\nHe's kind of like a Pokémon Trainer!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_FootballQuarterbackAthleteWho, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity5_Npc_Linebacker_12:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "In football, you have to learn each and\nevery formation by heart!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_FootballHaveLearnEach, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity5_Npc_Linebacker_13:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The ball used in football is oval-shaped\nand hard to throw, isn't it?[f000]븁\u0000\nBut once you get the hang of it, you can\nthrow it perfectly!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_BallUsedFootballOval, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity5_Npc_Linebacker_14:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I am a greeeeeat secret weapon![f000]븁\u0000\nThe only problem is, I am so secret that\nI've never been in a game..."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_AmGreeeeeatSecretWeapon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity5_Npc_Linebacker_15:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Yoo-hoo! Pass me the ball!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_YooHooPassBall, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity5_Npc_Gentleman:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Bodies crashing into other bodies!\nGo, go, go![f000]븁\u0000\nI am the owner. That’s what\nI like to see."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_BodiesCrashingIntoOther, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity5_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 511, 0
    // "Ook!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_Ook, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity5_Npc_PokemonCry_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 513, 0
    // "Ookiii!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_Ookiii, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity5_Npc_PokemonCry_3:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 515, 0
    // "Ook! Ook!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity5_Text_OokOok, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
