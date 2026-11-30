#include "asm/field_script.inc"
#include "text/script/nimbasa_city_gym.h"

    ScriptEntry NimbasaCityGym_Npc_ElesaBattle
    ScriptEntry NimbasaCityGym_Init_GymSetup
    ScriptEntry NimbasaCityGym_Init_PlaceNpcs
    ScriptEntry NimbasaCityGym_Trigger_BeautyNikolaBattle
    ScriptEntry NimbasaCityGym_Trigger_BeautyFlemingBattle
    ScriptEntry NimbasaCityGym_Trigger_BeautyAmpReBattle
    ScriptEntry NimbasaCityGym_Npc_GymFan
    ScriptEntry NimbasaCityGym_Npc_GymFan_2
    ScriptEntry NimbasaCityGym_Npc_GymFan_3
    ScriptEntry NimbasaCityGym_Npc_Guide
    ScriptEntry NimbasaCityGym_Sign_Gym
    ScriptEntry NimbasaCityGym_Trigger_WalkToStage
    ScriptEntry NimbasaCityGym_Init_ReapplyProgress
    ScriptEntry NimbasaCityGym_Trigger_GuideGift
    ScriptEntriesEnd

NimbasaCityGym_Init_GymSetup:
    VMStackPushFlag EVENT_FLAG_BEAT_ELESA_NIMBASA_CITY_GYM
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_005D
    WorkSetConst EVENT_WORK_NIMBASA_CITY_GYM_BEAUTY_BATTLE_STATE, 0
    GimmickSetNimbasaGym 0
    VMJump L_00F2

L_005D:
    VMStackPush EVENT_WORK_NIMBASA_CITY_GYM_BEAUTY_BATTLE_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_007A
    GimmickSetNimbasaGym 0
    VMJump L_00F2

L_007A:
    VMStackPush EVENT_WORK_NIMBASA_CITY_GYM_BEAUTY_BATTLE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0097
    GimmickSetNimbasaGym 1
    VMJump L_00F2

L_0097:
    VMStackPush EVENT_WORK_NIMBASA_CITY_GYM_BEAUTY_BATTLE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00B4
    GimmickSetNimbasaGym 2
    VMJump L_00F2

L_00B4:
    VMStackPush EVENT_WORK_NIMBASA_CITY_GYM_BEAUTY_BATTLE_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00D1
    GimmickSetNimbasaGym 3
    VMJump L_00F2

L_00D1:
    VMStackPush EVENT_WORK_NIMBASA_CITY_GYM_BEAUTY_BATTLE_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00EE
    GimmickSetNimbasaGym 4
    VMJump L_00F2

L_00EE:
    GimmickSetNimbasaGym 0

L_00F2:
    VMHalt

NimbasaCityGym_Init_PlaceNpcs:
    VMStackPush EVENT_WORK_NIMBASA_CITY_GYM_BEAUTY_BATTLE_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_010D
    VMJump L_01F5

L_010D:
    VMStackPush EVENT_WORK_NIMBASA_CITY_GYM_BEAUTY_BATTLE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0132
    ActorSetGPosition 2, 9, 6, 2, 3
    VMJump L_01F5

L_0132:
    VMStackPush EVENT_WORK_NIMBASA_CITY_GYM_BEAUTY_BATTLE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0163
    ActorSetGPosition 2, 9, 6, 2, 3
    ActorSetGPosition 3, 9, 6, 3, 3
    VMJump L_01F5

L_0163:
    VMStackPush EVENT_WORK_NIMBASA_CITY_GYM_BEAUTY_BATTLE_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01AC
    ActorSetGPosition 2, 9, 6, 2, 3
    ActorSetGPosition 3, 9, 6, 3, 3
    ActorSetGPosition 0, 21, 6, 2, 2
    ActorSetGPosition 4, 15, 6, 4, 1
    VMJump L_01F5

L_01AC:
    VMStackPush EVENT_WORK_NIMBASA_CITY_GYM_BEAUTY_BATTLE_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01F5
    ActorSetGPosition 2, 9, 6, 2, 3
    ActorSetGPosition 3, 9, 6, 3, 3
    ActorSetGPosition 0, 21, 6, 2, 2
    ActorSetGPosition 4, 15, 6, 4, 1
    VMJump L_01F5

L_01F5:
    VMHalt

NimbasaCityGym_Init_ReapplyProgress:
    FieldGetContinueFlag 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0210
    GymElecReapplyProgress

L_0210:
    VMStackPush EVENT_WORK_NIMBASA_CITY_GYM_BEAUTY_BATTLE_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_023A
    VMStackPushFlag EVENT_FLAG_BEAT_ELESA_NIMBASA_CITY_GYM
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_023A
    GymElecSetStage 6

L_023A:
    VMHalt

NimbasaCityGym_Npc_ElesaBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    TrainerCardHasBadge 0x8008, 3
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0269
    VMCall L_02F2
    VMJump L_02EC

L_0269:
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02DE
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02A3
    // "A shining example of a Trainer...[f000]븁\u0000\nSince that's what you are, you should\nbe able to collect all the Gym Badges[f000]븀\u0000\nand reach the Pokémon League![f000]븁\u0000\nThen, you and your Pokémon\nwill shine even brighter!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_ShiningExampleTrainerSince, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_02D8

L_02A3:
    VMStackPushFlag EVENT_FLAG_ROUTE_5_HIDE_TRAINERS
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02CA
    // "I want my relationship with my Pokémon\nto be less like sun and moon[f000]븀\u0000\nand more like two blazing suns![f000]븁\u0000\nThere'd be no limit to how bright\nwe could shine!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_WantRelationshipPokemonLess, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_02D8

L_02CA:
    // "What my Pokémon want to do\nand what I want to do...[f000]븀\u0000\nWhen they are the same...[f000]븁\u0000\nWe have more than twice\nthe energy to shine!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_WhatPokemonWantWhat, 0, 0
    LastKeyWait
    ActorMessageClose

L_02D8:
    VMJump L_02EC

L_02DE:
    // "Elesa: A model always has to make\nother people's dreams a reality[f000]븀\u0000\nwithout losing sight of herself.[f000]븁\u0000\nIt's similar for Trainers and Pokémon.\nTrainers have to give everything they[f000]븀\u0000\nhave to make their Pokémon feel like[f000]븀\u0000\nthey can win, no matter the situation.[f000]븁\u0000\nWhen I realized that, modeling\nbecame that much more fun."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_ElesaModelAlwaysHas, 0, 0
    LastKeyWait
    ActorMessageClose

L_02EC:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_02F2:
    // "Welcome to the main stage![f000]븁\u0000\nMy beloved Pokémon\nand your Pokémon shall compete![f000]븁\u0000\nWe're going to see whose\nstar shines brightest![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_WelcomeMainStageBeloved, 4, 2, 0
    ActorMessageClose
    WorkSetConst 0x8020, 0
    GameGetDifficulty 0x8020
    VMStackPush 0x8020
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_032B
    CallTrainerBattle TRAINER_LEADER_ELESA_2, 0, 0
    VMJump L_0333

L_032B:
    CallTrainerBattle TRAINER_LEADER_ELESA, 0, 0

L_0333:
    WorkSetConst 0x8020, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0398
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 3672, 0, 0xed000, 0xf8000, 0x6802f, 0x3f000, 1
    EvCameraWait
    ActorCommandExec 2, NimbasaCityGym_Movement_ElesaBattle_Npc2
    ActorCommandExec 3, NimbasaCityGym_Movement_ElesaBattle_Npc2
    ActorCommandExec 0, NimbasaCityGym_Movement_ElesaBattle_Npc2
    ActorCommandWait
    GymElecSetStage 4
    GymElecSetStage 5
    CallTrainerBattleEnd
    VMJump L_039A

L_0398:
    CallTrainerLose

L_039A:
    // "Well...[f000]븁\u0000\nNow, you...you're an even more wonderful\nTrainer than I expected.[f000]븁\u0000\nYour sweet fighting style\nswept me off my feet![f000]븀\u0000\nTake this![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_WellNowYoureEven, 4, 2, 0
    ActorMessageClose
    TrainerCardSaveGymVictoryParty 3
    TrainerCardAddBadge 3
    MEPlay SEQ_ME_BADGE
    WorkSetConst 0x8021, 0
    TrainerCardGetSex 0x8021
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03DB
    PlayFieldEffect FIELD_3D_CUTIN_BADGE_BOLT_MALE
    VMJump L_03DF

L_03DB:
    PlayFieldEffect FIELD_3D_CUTIN_BADGE_BOLT_FEMALE

L_03DF:
    MEWait
    WorkSetConst 0x8021, 0
    GymElecSetStage 2
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000 received the\nBolt Badge from Elesa![f000]븁\u0000"
    SystemMessage NimbasaCityGym_Text_ReceivedBoltBadgeFrom, 2
    SystemMessageClose
    // "If you have four Badges, including this\nBolt Badge, Pokémon up to Lv. 50,[f000]븀\u0000\nincluding traded Pokémon, will obey you.[f000]븁\u0000\nAlso, here's this move I like.\nFeel free to use it, um, if you want to.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_IfHaveFourBadges, 4, 2, 0
    ActorMessageClose
    GymElecSetStage 0
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 399
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    GymElecSetStage 2
    // "Volt Switch lets the Pokémon switch with\na different Pokémon after attacking.[f000]븁\u0000\nOf course, if you don't have another\nPokémon in your party, you can't switch."
    ActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_VoltSwitchLetsPokemon, 4, 2, 0
    MessageWaitAdvance
    ActorMessageClose
    EvCameraMoveToDefault 30
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    GymElecSetStage 0
    FlagSet EVENT_FLAG_BEAT_ELESA_NIMBASA_GYM
    FlagSet EVENT_FLAG_BEAT_ELESA_NIMBASA_CITY_GYM
    WorkSetConst EVENT_WORK_NIMBASA_CITY_GYM_WALK_TO_STAGE_STATE, 1
    WorkSetConst EVENT_WORK_NIMBASA_CITY_PLASMA_ENCOUNTER_STATE, 1
    FlagReset EVENT_FLAG_NIMBASA_CITY_HIDE_RIVAL_COVER
    FlagReset EVENT_FLAG_NIMBASA_CITY_HIDE_PLASMA_GRUNTS
    HollowRivalSetValue 1, 6
    VMReturn

NimbasaCityGym_Trigger_BeautyNikolaBattle:
    ActorsPauseAll
    GymElecSetFollower 1, 2, 0
    VMSleep 16
    VMStackPushFlag EVENT_FLAG_BEAT_ELESA_NIMBASA_CITY_GYM
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_055F
    TrainerBGMPlayPush TRAINER_BEAUTY_NIKOLA
    ActorCommandExec 2, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_1
    ActorCommandWait
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    PlayerGetGPosition 0x8022, 0x8023
    WorkCmpConst 0x8022, 14
    VMJumpIf CMP_EQ, L_04C2
    VMJump L_04D2

L_04C2:
    ActorCommandExec 2, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_2
    ActorCommandWait
    VMJump L_0522

L_04D2:
    WorkCmpConst 0x8022, 15
    VMJumpIf CMP_EQ, L_04E5
    VMJump L_04F5

L_04E5:
    ActorCommandExec 2, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_3
    ActorCommandWait
    VMJump L_0522

L_04F5:
    WorkCmpConst 0x8022, 16
    VMJumpIf CMP_EQ, L_0508
    VMJump L_0518

L_0508:
    ActorCommandExec 2, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_4
    ActorCommandWait
    VMJump L_0522

L_0518:
    ActorCommandExec 2, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_3
    ActorCommandWait

L_0522:
    // "Welcome to the Nimbasa Gym![f000]븁\u0000\nA stylish Pokémon battle and\nfashion show created by Pokémon[f000]븀\u0000\nand Trainers is starting now![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_WelcomeNimbasaGymStylish, 2, 0, 0
    ActorMessageClose
    CallTrainerBattle TRAINER_BEAUTY_NIKOLA, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0557
    CallTrainerBattleEnd
    VMJump L_0559

L_0557:
    CallTrainerLose

L_0559:
    VMJump L_0569

L_055F:
    ActorCommandExec 2, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_5
    ActorCommandWait

L_0569:
    GymElecSetFollower 0, 2, 0
    GymElecSetStage 1
    GymElecSetProgress 1
    GymElecSetStage 0
    VMStackPushFlag EVENT_FLAG_BEAT_ELESA_NIMBASA_CITY_GYM
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0609
    WorkCmpConst 0x8022, 14
    VMJumpIf CMP_EQ, L_05A3
    VMJump L_05B3

L_05A3:
    ActorCommandExec 2, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_6
    ActorCommandWait
    VMJump L_0603

L_05B3:
    WorkCmpConst 0x8022, 15
    VMJumpIf CMP_EQ, L_05C6
    VMJump L_05D6

L_05C6:
    ActorCommandExec 2, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_7
    ActorCommandWait
    VMJump L_0603

L_05D6:
    WorkCmpConst 0x8022, 16
    VMJumpIf CMP_EQ, L_05E9
    VMJump L_05F9

L_05E9:
    ActorCommandExec 2, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_8
    ActorCommandWait
    VMJump L_0603

L_05F9:
    ActorCommandExec 2, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_7
    ActorCommandWait

L_0603:
    VMJump L_0613

L_0609:
    ActorCommandExec 2, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_7
    ActorCommandWait

L_0613:
    ActorSetGPosition 2, 9, 6, 2, 3
    WorkSetConst EVENT_WORK_NIMBASA_CITY_GYM_BEAUTY_BATTLE_STATE, 1
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8022, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCityGym_Trigger_BeautyFlemingBattle:
    ActorsPauseAll
    GymElecSetFollower 1, 3, 0
    VMSleep 16
    VMStackPushFlag EVENT_FLAG_BEAT_ELESA_NIMBASA_CITY_GYM
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0728
    TrainerBGMPlayPush TRAINER_BEAUTY_FLEMING
    ActorCommandExec 3, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_1
    ActorCommandWait
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    PlayerGetGPosition 0x8024, 0x8025
    WorkCmpConst 0x8024, 14
    VMJumpIf CMP_EQ, L_068B
    VMJump L_069B

L_068B:
    ActorCommandExec 3, NimbasaCityGym_Movement_BeautyFlemingBattle_Npc3_1
    ActorCommandWait
    VMJump L_06EB

L_069B:
    WorkCmpConst 0x8024, 15
    VMJumpIf CMP_EQ, L_06AE
    VMJump L_06BE

L_06AE:
    ActorCommandExec 3, NimbasaCityGym_Movement_BeautyFlemingBattle_Npc3_2
    ActorCommandWait
    VMJump L_06EB

L_06BE:
    WorkCmpConst 0x8024, 16
    VMJumpIf CMP_EQ, L_06D1
    VMJump L_06E1

L_06D1:
    ActorCommandExec 3, NimbasaCityGym_Movement_BeautyFlemingBattle_Npc3_3
    ActorCommandWait
    VMJump L_06EB

L_06E1:
    ActorCommandExec 3, NimbasaCityGym_Movement_BeautyFlemingBattle_Npc3_2
    ActorCommandWait

L_06EB:
    // "Are you beautiful as a Trainer?\nSurprise me![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_BeautifulTrainerSurprise, 3, 0, 0
    ActorMessageClose
    CallTrainerBattle TRAINER_BEAUTY_FLEMING, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0720
    CallTrainerBattleEnd
    VMJump L_0722

L_0720:
    CallTrainerLose

L_0722:
    VMJump L_0732

L_0728:
    ActorCommandExec 3, NimbasaCityGym_Movement_BeautyFlemingBattle_Npc3_4
    ActorCommandWait

L_0732:
    GymElecSetFollower 0, 3, 0
    GymElecSetStage 1
    GymElecSetProgress 2
    GymElecSetStage 0
    VMStackPushFlag EVENT_FLAG_BEAT_ELESA_NIMBASA_CITY_GYM
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_07D2
    WorkCmpConst 0x8024, 14
    VMJumpIf CMP_EQ, L_076C
    VMJump L_077C

L_076C:
    ActorCommandExec 3, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_6
    ActorCommandWait
    VMJump L_07CC

L_077C:
    WorkCmpConst 0x8024, 15
    VMJumpIf CMP_EQ, L_078F
    VMJump L_079F

L_078F:
    ActorCommandExec 3, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_7
    ActorCommandWait
    VMJump L_07CC

L_079F:
    WorkCmpConst 0x8024, 16
    VMJumpIf CMP_EQ, L_07B2
    VMJump L_07C2

L_07B2:
    ActorCommandExec 3, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_8
    ActorCommandWait
    VMJump L_07CC

L_07C2:
    ActorCommandExec 3, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_7
    ActorCommandWait

L_07CC:
    VMJump L_07DC

L_07D2:
    ActorCommandExec 3, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_7
    ActorCommandWait

L_07DC:
    ActorSetGPosition 3, 9, 6, 3, 3
    WorkSetConst EVENT_WORK_NIMBASA_CITY_GYM_BEAUTY_BATTLE_STATE, 2
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8024, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCityGym_Trigger_BeautyAmpReBattle:
    ActorsPauseAll
    GymElecSetFollower 1, 0, 0
    VMSleep 16
    VMStackPushFlag EVENT_FLAG_BEAT_ELESA_NIMBASA_CITY_GYM
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0964
    TrainerBGMPlayPush TRAINER_BEAUTY_AMP_RE
    ActorCommandExec 0, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_1
    ActorCommandWait
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    PlayerGetGPosition 0x8026, 0x8027
    WorkCmpConst 0x8026, 14
    VMJumpIf CMP_EQ, L_0854
    VMJump L_0864

L_0854:
    ActorCommandExec 0, NimbasaCityGym_Movement_BeautyAmpReBattle_Npc0_1
    ActorCommandWait
    VMJump L_08B4

L_0864:
    WorkCmpConst 0x8026, 15
    VMJumpIf CMP_EQ, L_0877
    VMJump L_0887

L_0877:
    ActorCommandExec 0, NimbasaCityGym_Movement_BeautyAmpReBattle_Npc0_2
    ActorCommandWait
    VMJump L_08B4

L_0887:
    WorkCmpConst 0x8026, 16
    VMJumpIf CMP_EQ, L_089A
    VMJump L_08AA

L_089A:
    ActorCommandExec 0, NimbasaCityGym_Movement_BeautyAmpReBattle_Npc0_3
    ActorCommandWait
    VMJump L_08B4

L_08AA:
    ActorCommandExec 0, NimbasaCityGym_Movement_BeautyAmpReBattle_Npc0_2
    ActorCommandWait

L_08B4:
    // "The show is coming to its finale.\nNow, I'll see if you are worthy[f000]븀\u0000\nto stand on the same stage as Elesa![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_ShowComingItsFinale, 0, 0, 0
    ActorMessageClose
    CallTrainerBattle TRAINER_BEAUTY_AMP_RE, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_08E9
    CallTrainerBattleEnd
    VMJump L_08EB

L_08E9:
    CallTrainerLose

L_08EB:
    WorkCmpConst 0x8026, 14
    VMJumpIf CMP_EQ, L_08FE
    VMJump L_090E

L_08FE:
    ActorCommandExec 0, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_6
    ActorCommandWait
    VMJump L_095E

L_090E:
    WorkCmpConst 0x8026, 15
    VMJumpIf CMP_EQ, L_0921
    VMJump L_0931

L_0921:
    ActorCommandExec 0, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_7
    ActorCommandWait
    VMJump L_095E

L_0931:
    WorkCmpConst 0x8026, 16
    VMJumpIf CMP_EQ, L_0944
    VMJump L_0954

L_0944:
    ActorCommandExec 0, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_8
    ActorCommandWait
    VMJump L_095E

L_0954:
    ActorCommandExec 0, NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_7
    ActorCommandWait

L_095E:
    VMJump L_096E

L_0964:
    ActorCommandExec 0, NimbasaCityGym_Movement_BeautyAmpReBattle_Npc0_4
    ActorCommandWait

L_096E:
    GymElecSetFollower 0, 0, 0
    ActorSetGPosition 0, 21, 6, 2, 2
    VMCall L_0E38
    BGMAmbienceResume
    WorkSetConst EVENT_WORK_NIMBASA_CITY_GYM_BEAUTY_BATTLE_STATE, 3
    FlagSet EVENT_FLAG_BEAT_BEAUTY_AMP_REBATTLE_NIMBASA_GYM
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8026, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

NimbasaCityGym_Movement_GuideGift_Npc1_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_1:
    Move MOVEMENT_SET_ANIM10_3, 1
    MoveEnd

NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_2:
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

NimbasaCityGym_Movement_BeautyFlemingBattle_Npc3_1:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

NimbasaCityGym_Movement_BeautyAmpReBattle_Npc0_1:
    Move MOVEMENT_WALK_DOWN_16F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_3:
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 3
    MoveEnd

NimbasaCityGym_Movement_BeautyFlemingBattle_Npc3_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 3
    MoveEnd

NimbasaCityGym_Movement_BeautyAmpReBattle_Npc0_2:
    Move MOVEMENT_WALK_DOWN_16F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 3
    MoveEnd

NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_5:
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

NimbasaCityGym_Movement_BeautyFlemingBattle_Npc3_4:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

NimbasaCityGym_Movement_BeautyAmpReBattle_Npc0_4:
    Move MOVEMENT_WALK_DOWN_16F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 10
    MoveEnd

NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_4:
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

NimbasaCityGym_Movement_BeautyFlemingBattle_Npc3_3:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

NimbasaCityGym_Movement_BeautyAmpReBattle_Npc0_3:
    Move MOVEMENT_WALK_DOWN_16F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_6:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 8
    MoveEnd

NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_7:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 8
    MoveEnd

NimbasaCityGym_Movement_BeautyNikolaBattle_Npc2_8:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 8
    MoveEnd

L_0E38:
    EvCameraInit
    EvCameraUnbind
    BGMFadeOutAll 90
    EvCameraMoveTo 3672, 0, 0xed000, 0xf8000, 0x6802f, 0x3f000, 70
    EvCameraWait
    BGMPlay SEQ_BGM_ERECTRIC_GYM_02
    GymElecSetFollower 1, 4, 3
    VMSleep 12
    GymElecSetFollower 1, 4, 1
    VMSleep 12
    GymElecSetFollower 1, 4, 2
    VMSleep 12
    ActorCommandExec 4, NimbasaCityGym_Movement_BeautyAmpReBattle_Npc4
    ActorCommandWait
    GymElecSetStage 3
    FadeEx 12, 0, 16, 2
    FadeExWait
    FadeEx 12, 16, 0, 2
    VMSleep 4
    FadeExWait
    FadeEx 12, 0, 16, 2
    FadeExWait
    FadeEx 12, 16, 0, 2
    FadeExWait
    GymElecSetFollower 0, 4, 3
    GymElecSetFollower 0, 4, 1
    GymElecSetFollower 0, 4, 2
    VMStackPushFlag EVENT_FLAG_BEAT_ELESA_NIMBASA_CITY_GYM
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0EF3
    GymElecSetStage 5

L_0EF3:
    GymElecSetStage 1
    GymElecSetProgress 3
    GymElecSetStage 0
    EvCameraMoveToDefault 90
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    VMReturn
    .balign 4, 0

NimbasaCityGym_Movement_BeautyAmpReBattle_Npc4:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_32F_40F, 1
    MoveEnd

NimbasaCityGym_Trigger_WalkToStage:
    ActorsPauseAll
    VMCall L_0F26
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0F26:
    WordSetPlayerName 0
    ActorSetGPosition 2, 14, 3, 24, 1
    ActorSetGPosition 3, 15, 3, 24, 1
    ActorSetGPosition 0, 16, 3, 24, 1
    ActorSetGPosition 4, 15, 3, 26, 1
    ActorCommandExec 2, NimbasaCityGym_Movement_WalkToStage_Npc2_1
    ActorCommandExec 3, NimbasaCityGym_Movement_WalkToStage_Npc2_1
    ActorCommandExec 0, NimbasaCityGym_Movement_WalkToStage_Npc2_1
    ActorCommandExec 4, NimbasaCityGym_Movement_WalkToStage_Npc2_1
    ActorCommandWait
    ActorCommandExec 255, NimbasaCityGym_Movement_WalkToStage_Player_1
    ActorCommandWait
    // "Wait![f000]븁\u0000\nPlease walk with us.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_WaitPleaseWalkUs, 4, 0, 0
    ActorMessageClose
    WorkSetConst 0x8028, 0
    WorkSetConst 0x8029, 0
    PlayerGetGPosition 0x8028, 0x8029
    WorkCmpConst 0x8028, 14
    VMJumpIf CMP_EQ, L_0FB8
    VMJump L_0FD4

L_0FB8:
    ActorCommandExec 4, NimbasaCityGym_Movement_WalkToStage_Npc4_1
    VMSleep 16
    ActorCommandExec 255, NimbasaCityGym_Movement_WalkToStage_Player_2
    ActorCommandWait
    VMJump L_1048

L_0FD4:
    WorkCmpConst 0x8028, 15
    VMJumpIf CMP_EQ, L_0FE7
    VMJump L_1003

L_0FE7:
    ActorCommandExec 4, NimbasaCityGym_Movement_WalkToStage_Npc4_2
    VMSleep 24
    ActorCommandExec 255, NimbasaCityGym_Movement_WalkToStage_Player_3
    ActorCommandWait
    VMJump L_1048

L_1003:
    WorkCmpConst 0x8028, 16
    VMJumpIf CMP_EQ, L_1016
    VMJump L_1032

L_1016:
    ActorCommandExec 4, NimbasaCityGym_Movement_WalkToStage_Npc4_3
    VMSleep 16
    ActorCommandExec 255, NimbasaCityGym_Movement_WalkToStage_Player_4
    ActorCommandWait
    VMJump L_1048

L_1032:
    ActorCommandExec 4, NimbasaCityGym_Movement_WalkToStage_Npc4_3
    VMSleep 24
    ActorCommandExec 255, NimbasaCityGym_Movement_WalkToStage_Player_4
    ActorCommandWait

L_1048:
    GymElecSetStage 2
    MultiMessage 25, 3, 5, 1
    VMSleep 10
    MultiMessage 26, 19, 8, 2
    VMSleep 10
    MultiMessage 27, 2, 15, 3
    VMSleep 30
    MessageWindowCloseNumber 1
    VMSleep 5
    MessageWindowCloseNumber 2
    VMSleep 5
    MessageWindowCloseNumber 3
    SEWait
    ActorCommandExec 2, NimbasaCityGym_Movement_WalkToStage_Npc2_2
    ActorCommandExec 3, NimbasaCityGym_Movement_WalkToStage_Npc2_2
    ActorCommandExec 0, NimbasaCityGym_Movement_WalkToStage_Npc2_2
    ActorCommandWait
    ActorCommandExec 255, NimbasaCityGym_Movement_WalkToStage_Player_5
    VMSleep 4
    ActorCommandExec 2, NimbasaCityGym_Movement_WalkToStage_Player_5
    ActorCommandExec 3, NimbasaCityGym_Movement_WalkToStage_Player_5
    ActorCommandExec 0, NimbasaCityGym_Movement_WalkToStage_Player_5
    ActorCommandExec 4, NimbasaCityGym_Movement_WalkToStage_Player_5
    MultiMessage 28, 22, 6, 1
    VMSleep 10
    MultiMessage 29, 2, 9, 2
    VMSleep 10
    MultiMessage 30, 19, 13, 3
    VMSleep 30
    MessageWindowCloseNumber 1
    VMSleep 5
    MessageWindowCloseNumber 2
    VMSleep 5
    MessageWindowCloseNumber 3
    ActorCommandWait
    WorkCmpConst 0x8028, 14
    VMJumpIf CMP_EQ, L_1125
    VMJump L_113D

L_1125:
    ActorCommandExec 4, NimbasaCityGym_Movement_WalkToStage_Npc4_4
    ActorCommandExec 255, NimbasaCityGym_Movement_WalkToStage_Player_6
    ActorCommandWait
    VMJump L_11A5

L_113D:
    WorkCmpConst 0x8028, 15
    VMJumpIf CMP_EQ, L_1150
    VMJump L_1168

L_1150:
    ActorCommandExec 4, NimbasaCityGym_Movement_WalkToStage_Player_6
    ActorCommandExec 255, NimbasaCityGym_Movement_WalkToStage_Npc4_4
    ActorCommandWait
    VMJump L_11A5

L_1168:
    WorkCmpConst 0x8028, 16
    VMJumpIf CMP_EQ, L_117B
    VMJump L_1193

L_117B:
    ActorCommandExec 4, NimbasaCityGym_Movement_WalkToStage_Player_6
    ActorCommandExec 255, NimbasaCityGym_Movement_WalkToStage_Npc4_4
    ActorCommandWait
    VMJump L_11A5

L_1193:
    ActorCommandExec 4, NimbasaCityGym_Movement_WalkToStage_Player_6
    ActorCommandExec 255, NimbasaCityGym_Movement_WalkToStage_Npc4_4
    ActorCommandWait

L_11A5:
    // "A shining example of a Trainer...[f000]븁\u0000\nSince that's what you are, you should\nbe able to collect all the Gym Badges[f000]븀\u0000\nand reach the Pokémon League![f000]븁\u0000\nThen, you and your Pokémon\nwill shine even brighter!"
    ActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_ShiningExampleTrainerSince, 4, 0, 0
    LastKeyWait
    ActorMessageClose
    GymElecSetStage 0
    WorkSetConst EVENT_WORK_NIMBASA_CITY_GYM_WALK_TO_STAGE_STATE, 2
    WorkSetConst EVENT_WORK_LOCAL_01, 1
    WorkSetConst 0x8029, 0
    WorkSetConst 0x8028, 0
    VMReturn
    .balign 4, 0

NimbasaCityGym_Movement_WalkToStage_Npc2_1:
    Move MOVEMENT_WALK_DOWN_8F, 8
    MoveEnd

NimbasaCityGym_Movement_WalkToStage_Player_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

NimbasaCityGym_Movement_WalkToStage_Player_3:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

NimbasaCityGym_Movement_WalkToStage_Player_4:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

NimbasaCityGym_Movement_WalkToStage_Npc4_1:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

NimbasaCityGym_Movement_WalkToStage_Npc4_2:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

NimbasaCityGym_Movement_WalkToStage_Npc4_3:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

NimbasaCityGym_Movement_WalkToStage_Npc2_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

NimbasaCityGym_Movement_WalkToStage_Player_5:
    Move MOVEMENT_WALK_DOWN_8F, 18
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

NimbasaCityGym_Movement_ElesaBattle_Npc2:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

NimbasaCityGym_Movement_WalkToStage_Player_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

NimbasaCityGym_Movement_WalkToStage_Player_6:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

NimbasaCityGym_Movement_GuideGift_Npc1_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

NimbasaCityGym_Movement_WalkToStage_Npc4_4:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

NimbasaCityGym_Npc_GymFan:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_BEAT_ELESA_NIMBASA_CITY_GYM
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_12B3
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Isn't this Gym beautiful when it's lit up?[f000]븁\u0000\nThe Pokémon also look beautiful\nin this lighting!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_IsntGymBeautifulWhen, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_12C7

L_12B3:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You and your Pokémon\nsparkle and shine!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_PokemonSparkleShine, 0, 0
    LastKeyWait
    ActorMessageClose

L_12C7:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCityGym_Npc_GymFan_2:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_BEAT_ELESA_NIMBASA_CITY_GYM
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_12FC
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Ms. Elesa is strong and beautiful...[f000]븁\u0000\nDon't make the mistake of thinking\nshe's the same as us."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_MsElesaStrongBeautiful, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_1310

L_12FC:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Beauty isn't just about looks.[f000]븁\u0000\nStrength is a part of beauty,\nboth for you and for Elesa."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_BeautyIsntJustAbout, 0, 0
    LastKeyWait
    ActorMessageClose

L_1310:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCityGym_Npc_GymFan_3:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_BEAT_ELESA_NIMBASA_CITY_GYM
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1345
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Being able to see a match between\na challenger and Elesa this close...[f000]븁\u0000\nThat makes even us gleam with joy!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_BeingAbleSeeMatch, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_1359

L_1345:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "That was a beautiful Pokémon battle\nyou and Elesa had![f000]븁\u0000\nI was captivated by it!\nWhat an absolutely marvelous show!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_BeautifulPokemonBattleElesa, 0, 0
    LastKeyWait
    ActorMessageClose

L_1359:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCityGym_Npc_Guide:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    TrainerCardHasBadge 0x8008, 3
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_13EB
    VMStackPushFlag EVENT_FLAG_NIMBASA_CITY_GYM_TALKED_TO_GUIDE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_13D7
    // "What do you think? Surprised, right?[f000]븁\u0000\nThis Gym is, speaking frankly, a glittering\nfashion show and a dazzling stage![f000]븁\u0000\nWell, for now, I'll give you this![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_WhatThinkSurprisedRight, 0, 0
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 30
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "In this Pokémon Gym, we'll have you\nproceed by defeating the Trainers waiting[f000]븀\u0000\non the catwalk![f000]븁\u0000\nBy the way, Electric-type Pokémon don't\ndo well against Ground-type moves...[f000]븁\u0000\nOh![f000]븁\u0000\nBut Ground-type moves don't work\nagainst a Pokémon called Emolga,[f000]븀\u0000\nso please be careful!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_PokemonGymWellHave, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_NIMBASA_CITY_GYM_TALKED_TO_GUIDE
    VMJump L_13E5

L_13D7:
    // "In this Pokémon Gym, we'll have you\nproceed by defeating the Trainers waiting[f000]븀\u0000\non the catwalk![f000]븁\u0000\nBy the way, Electric-type Pokémon don't\ndo well against Ground-type moves...[f000]븁\u0000\nOh![f000]븁\u0000\nBut Ground-type moves don't work\nagainst a Pokémon called Emolga,[f000]븀\u0000\nso please be careful!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_PokemonGymWellHave, 0, 0
    LastKeyWait
    ActorMessageClose

L_13E5:
    VMJump L_13F9

L_13EB:
    // "Elesa uses sparkling, bright\nElectric-type attacks![f000]븁\u0000\nBut the combination of you and your\nPokémon shone even brighter![f000]븁\u0000\nWhy, you're...you're...\na supermodel![f000]븁\u0000\nWell, no. You're just a really good\nTrainer with great Pokémon!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_ElesaUsesSparklingBright, 0, 0
    LastKeyWait
    ActorMessageClose

L_13F9:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCityGym_Trigger_GuideGift:
    ActorsPauseAll
    WorkSetConst 0x802a, 0
    WorkSetConst 0x802b, 0
    PlayerGetGPosition 0x802a, 0x802b
    ActorCommandExec 1, NimbasaCityGym_Movement_GuideGift_Npc1_1
    ActorCommandWait
    ActorWalkRoute 1, 0x802a, 58, 0, 8, 0
    ActorCommandWait
    ActorCommandExec 1, NimbasaCityGym_Movement_GuideGift_Npc1_2
    ActorCommandWait
    // "What do you think? Surprised, right?[f000]븁\u0000\nThis Gym is, speaking frankly, a glittering\nfashion show and a dazzling stage![f000]븁\u0000\nWell, for now, I'll give you this![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_WhatThinkSurprisedRight, 1, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 30
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "In this Pokémon Gym, we'll have you\nproceed by defeating the Trainers waiting[f000]븀\u0000\non the catwalk![f000]븁\u0000\nBy the way, Electric-type Pokémon don't\ndo well against Ground-type moves...[f000]븁\u0000\nOh![f000]븁\u0000\nBut Ground-type moves don't work\nagainst a Pokémon called Emolga,[f000]븀\u0000\nso please be careful!"
    ActorMessage MSGFILE_SCRIPT, NimbasaCityGym_Text_PokemonGymWellHave, 1, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorWalkRoute 1, 17, 58, 0, 8, 1
    ActorCommandWait
    ActorCommandExec 1, NimbasaCityGym_Movement_GuideGift_Npc1_2
    ActorCommandWait
    FlagSet EVENT_FLAG_NIMBASA_CITY_GYM_TALKED_TO_GUIDE
    WorkSetConst EVENT_WORK_NIMBASA_CITY_GYM_GUIDE_GIFT_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCityGym_Sign_Gym:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    TrainerCardHasBadge 0x8008, 3
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_14CF
    // "Nimbasa City Pokémon Gym[f000]븁\u0000\nLeader: Elesa\nCertified Trainers:"
    InfoMessage NimbasaCityGym_Text_NimbasaCityPokemonGym, 2
    VMJump L_14F2

L_14CF:
    VMStackPushFlag EVENT_FLAG_ARRIVED_DRIFTVEIL_CITY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_14ED
    // "Nimbasa City Pokémon Gym[f000]븁\u0000\nLeader: Elesa\nCertified Trainers:[f000]븀\u0000\n[f000]Ā\u0001\u0000"
    InfoMessage NimbasaCityGym_Text_NimbasaCityPokemonGym_2, 2
    VMJump L_14F2

L_14ED:
    // "Nimbasa City Pokémon Gym[f000]븁\u0000\nLeader: Elesa\nCertified Trainers:[f000]븀\u0000\n[f000]Ā\u0001\u0000, [f000]Ā\u0001\u0001"
    InfoMessage NimbasaCityGym_Text_NimbasaCityPokemonGym_3, 2

L_14F2:
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
