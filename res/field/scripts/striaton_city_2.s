#include "asm/field_script.inc"
#include "text/script/striaton_city_2.h"

    ScriptEntry StriatonCity2_Npc_MemoryLink
    ScriptEntry StriatonCity2_Npc_MemoryLink_2
    ScriptEntry StriatonCity2_Npc_Chili
    ScriptEntry StriatonCity2_Npc_RestaurantGuide
    ScriptEntry StriatonCity2_Npc_Waitress
    ScriptEntry StriatonCity2_Npc_ShowHost
    ScriptEntry StriatonCity2_Npc_ShowStaff
    ScriptEntry StriatonCity2_Npc_ShowStaff_2
    ScriptEntry StriatonCity2_Npc_ShowQuiz
    ScriptEntry StriatonCity2_Npc_PokemonCry
    ScriptEntry StriatonCity2_Npc_PokemonCry_2
    ScriptEntry StriatonCity2_Npc_Spectator
    ScriptEntry StriatonCity2_Npc_Triplets
    ScriptEntry StriatonCity2_Init_Random
    ScriptEntry StriatonCity2_Event_TrioBadgeTalk
    ScriptEntry StriatonCity2_Init_SetActorPosition
    ScriptEntry StriatonCity2_Event_Unused
    ScriptEntry StriatonCity2_Trigger_ShowStart
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

StriatonCity2_Init_Random:
    Random EVENT_WORK_0x418e, 3
    WorkCmpConst EVENT_WORK_0x418e, 0
    VMJumpIf CMP_EQ, L_0075
    VMJump L_0093

L_0075:
    WorkSetConst EVENT_WORK_0x4020, 309
    WorkSetConst EVENT_WORK_0x4021, 309
    WorkSetConst EVENT_WORK_0x4022, 309
    WorkSetConst EVENT_WORK_0x4023, 310
    VMJump L_00F5

L_0093:
    WorkCmpConst EVENT_WORK_0x418e, 1
    VMJumpIf CMP_EQ, L_00A6
    VMJump L_00C4

L_00A6:
    WorkSetConst EVENT_WORK_0x4020, 310
    WorkSetConst EVENT_WORK_0x4021, 310
    WorkSetConst EVENT_WORK_0x4022, 310
    WorkSetConst EVENT_WORK_0x4023, 311
    VMJump L_00F5

L_00C4:
    WorkCmpConst EVENT_WORK_0x418e, 2
    VMJumpIf CMP_EQ, L_00D7
    VMJump L_00F5

L_00D7:
    WorkSetConst EVENT_WORK_0x4020, 311
    WorkSetConst EVENT_WORK_0x4021, 311
    WorkSetConst EVENT_WORK_0x4022, 311
    WorkSetConst EVENT_WORK_0x4023, 309
    VMJump L_00F5

L_00F5:
    DebugPrint EVENT_WORK_0x418e
    VMStackPushFlag EVENT_FLAG_DAILY_STRIATON_CITY_2_CHILI
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0112
    WorkSetConst EVENT_WORK_STRIATON_CITY_2_CHILI_STATE, 0

L_0112:
    VMStackPushFlag EVENT_FLAG_DAILY_STRIATON_CITY_2_SHOW_QUIZ
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_012B
    WorkSetConst EVENT_WORK_LOCAL_0C, 2

L_012B:
    VMHalt

StriatonCity2_Init_SetActorPosition:
    VMStackPush EVENT_WORK_STRIATON_CITY_2_CHILI_TRIO_BADGE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_015E
    ActorSetGPosition 255, 6, 0, 8, 2
    ActorSetGPosition 10, 5, 0, 8, 3
    VMJump L_01BA

L_015E:
    VMStackPush EVENT_WORK_STRIATON_CITY_2_CHILI_TRIO_BADGE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_018F
    ActorSetGPosition 255, 15, 0, 14, 3
    ActorSetGPosition 9, 16, 0, 14, 2
    VMJump L_01BA

L_018F:
    VMStackPush EVENT_WORK_STRIATON_CITY_2_CHILI_TRIO_BADGE_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01BA
    ActorSetGPosition 255, 12, 0, 10, 3
    ActorSetGPosition 11, 13, 0, 10, 2

L_01BA:
    VMHalt

StriatonCity2_Npc_MemoryLink:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_0A, 1
    MemoryLinkCheckFlag 8, EVENT_WORK_LOCAL_0F
    DebugPrint EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_STRIATON_CITY_TRIO_BADGE_TALK
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_01FD
    VMCall L_0BA4
    VMJump L_0203

L_01FD:
    VMCall L_029B

L_0203:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StriatonCity2_Npc_MemoryLink_2:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_0A, 2
    MemoryLinkCheckFlag 8, EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_STRIATON_CITY_TRIO_BADGE_TALK
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0246
    VMCall L_0BA4
    VMJump L_024C

L_0246:
    VMCall L_029B

L_024C:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StriatonCity2_Npc_Chili:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_0A, 3
    MemoryLinkCheckFlag 8, EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_STRIATON_CITY_TRIO_BADGE_TALK
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_028F
    VMCall L_0BA4
    VMJump L_0295

L_028F:
    VMCall L_029B

L_0295:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_029B:
    VMStackPushFlag EVENT_FLAG_DAILY_STRIATON_CITY_2_CHILI
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03C2
    WorkCmpConst EVENT_WORK_LOCAL_0A, 1
    VMJumpIf CMP_EQ, L_02C1
    VMJump L_0308

L_02C1:
    VMStackPush EVENT_WORK_STRIATON_CITY_2_CHILI_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02EE
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Eeeooow! You're intense![f000]븁\u0000\nBattling together with you\ngot me all fired up, man![f000]븀\u0000\nCome battle again sometime!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_EeeooowYoureIntenseBattling, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0302

L_02EE:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You look like you'd be fun to\nbattle together with![f000]븀\u0000\nAll right! Team up with me tomorrow!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_LookLikeYoudFun, 0, 0
    LastKeyWait
    ActorMessageClose

L_0302:
    VMJump L_03BC

L_0308:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 2
    VMJumpIf CMP_EQ, L_031B
    VMJump L_0362

L_031B:
    VMStackPush EVENT_WORK_STRIATON_CITY_2_CHILI_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0348
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Battling together with you helped\nme find new potential in myself.[f000]븀\u0000\nThat's what I think.[f000]븁\u0000\nI'd like it if you were to team up\nwith me tomorrow as well."
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_BattlingTogetherHelpedFind, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_035C

L_0348:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Losing made me realize something.[f000]븁\u0000\nIf I were to team up with you,\nour onslaught would be like a torrent!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_LosingMadeRealizeSomething, 0, 0
    LastKeyWait
    ActorMessageClose

L_035C:
    VMJump L_03BC

L_0362:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 3
    VMJumpIf CMP_EQ, L_0375
    VMJump L_03BC

L_0375:
    VMStackPush EVENT_WORK_STRIATON_CITY_2_CHILI_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03A2
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "...What a surprise.\nYou...are very strong.[f000]븁\u0000\nWould you team up with me again sometime?\nThere's still much I want to learn."
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_WhatSurpriseVeryStrong, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_03B6

L_03A2:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "During the battle I was so\ntaken with your fighting style,[f000]븁\u0000\nI almost lost the timing for\ngiving my Pokémon directions![f000]븁\u0000\nNext time, I would like to\nteam up with you."
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_DuringBattleTakenFighting, 0, 0
    LastKeyWait
    ActorMessageClose

L_03B6:
    VMJump L_03BC

L_03BC:
    VMJump L_0B3F

L_03C2:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkCmpConst EVENT_WORK_LOCAL_0A, 1
    VMJumpIf CMP_EQ, L_03DB
    VMJump L_0412

L_03DB:
    VMStackPushFlag EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_1
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0402
    // "I'm Chili! My Fire-type Pokémon\nand I are too hot to handle![f000]븁\u0000\nWhat it boils down to is\nI want you to be my partner!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_ImChiliFireType, 0, 0
    FlagSet EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_1
    VMJump L_040C

L_0402:
    // "C'mon! What it boils down to is\nI want you to be my partner!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_CmonWhatBoilsDown, 0, 0

L_040C:
    VMJump L_04A6

L_0412:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 2
    VMJumpIf CMP_EQ, L_0425
    VMJump L_045C

L_0425:
    VMStackPushFlag EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_2
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_044C
    // "I'm a Water-type specialist,\nand my name is Cress.[f000]븀\u0000\nPleased to make your acquaintance.[f000]븁\u0000\nYou there. Would you be so kind\nas to be my partner in a battle[f000]븀\u0000\nwith my siblings?"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_ImWaterTypeSpecialist, 0, 0
    FlagSet EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_2
    VMJump L_0456

L_044C:
    // "What do you think?\nWill you partner up with me[f000]븀\u0000\nand compete against my siblings?"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_WhatThinkWillPartner, 0, 0

L_0456:
    VMJump L_04A6

L_045C:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 3
    VMJumpIf CMP_EQ, L_046F
    VMJump L_04A6

L_046F:
    VMStackPushFlag EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_3
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0496
    // "Um. My name is Cilan.\nI like Grass-type Pokémon.[f000]븁\u0000\nWe were Gym Leaders, but\nin order to improve ourselves further,[f000]븀\u0000\nwe are working at this Restaurant[f000]븀\u0000\nand spending every day with Pokémon.[f000]븁\u0000\nHow about it? Would you team up with me\nand take part in a Double Battle?"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_UmNameCilanLike, 0, 0
    FlagSet EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_3
    VMJump L_04A0

L_0496:
    // "How about it? Would you team up with me\nand take part in a Double Battle?"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_HowAboutWouldTeam, 0, 0

L_04A0:
    VMJump L_04A6

L_04A6:
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0AD2
    WorkCmpConst EVENT_WORK_LOCAL_0A, 1
    VMJumpIf CMP_EQ, L_04D0
    VMJump L_04E0

L_04D0:
    // "Yeeeeooow![f000]븁\u0000\nI'm the strongest of us brothers,\nand I'll make sure you win![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_YeeeeooowImStrongestUs, 0, 0
    VMJump L_0526

L_04E0:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 2
    VMJumpIf CMP_EQ, L_04F3
    VMJump L_0503

L_04F3:
    // "That's wonderful. With me, Cress,\nas your partner, victory is assured.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_ThatsWonderfulCressPartner, 0, 0
    VMJump L_0526

L_0503:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 3
    VMJumpIf CMP_EQ, L_0516
    VMJump L_0526

L_0516:
    // "OK. If you're fine with me,\nI will put everything I have into[f000]븀\u0000\nbeing your partner in battle![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_OkIfYoureFine, 0, 0
    VMJump L_0526

L_0526:
    MessageWindowCloseAll
    FadeEx 3, 0, 16, 2
    FadeExWait
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0xb8000, 0x1000f, 0x28000, 1
    EvCameraWait
    FlagReset EVENT_FLAG_STRIATON_CITY_2_HIDE_SHOW_STAFF
    ActorAdd 1
    ActorAdd 2
    ActorAdd 3
    ActorSetGPosition 255, 9, 1, 1, 3
    ActorSetGPosition 0, 9, 0, 5, 0
    ActorSetGPosition 1, 10, 0, 5, 0
    ActorSetGPosition 2, 11, 0, 5, 0
    ActorSetGPosition 3, 12, 0, 5, 0
    ActorSetGPosition 7, 13, 0, 5, 0
    ActorSetGPosition 8, 8, 0, 5, 0
    WorkCmpConst EVENT_WORK_LOCAL_0A, 1
    VMJumpIf CMP_EQ, L_05C9
    VMJump L_05F3

L_05C9:
    ActorSetGPosition 10, 9, 1, 2, 3
    ActorSetGPosition 9, 13, 1, 1, 2
    ActorSetGPosition 11, 13, 1, 2, 2
    VMJump L_066D

L_05F3:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 2
    VMJumpIf CMP_EQ, L_0606
    VMJump L_0630

L_0606:
    ActorSetGPosition 9, 9, 1, 2, 3
    ActorSetGPosition 10, 13, 1, 1, 2
    ActorSetGPosition 11, 13, 1, 2, 2
    VMJump L_066D

L_0630:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 3
    VMJumpIf CMP_EQ, L_0643
    VMJump L_066D

L_0643:
    ActorSetGPosition 11, 9, 1, 2, 3
    ActorSetGPosition 9, 13, 1, 1, 2
    ActorSetGPosition 10, 13, 1, 2, 2
    VMJump L_066D

L_066D:
    VMSleep 30
    FadeEx 3, 16, 0, 2
    FadeExWait
    WorkCmpConst EVENT_WORK_LOCAL_0A, 1
    VMJumpIf CMP_EQ, L_0690
    VMJump L_06BA

L_0690:
    // "That's that, then!\nI'm going to show you what[f000]븀\u0000\nme and my blazing Fire types can do![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_ThatsThenImGoing, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 10, StriatonCity2_Movement_Chili_Npc10_1
    ActorCommandExec 9, StriatonCity2_Movement_Chili_Npc9_1
    ActorCommandExec 11, StriatonCity2_Movement_Chili_Npc9_1
    VMJump L_0734

L_06BA:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 2
    VMJumpIf CMP_EQ, L_06CD
    VMJump L_06F7

L_06CD:
    // "That is correct![f000]븁\u0000\nIt shall be I and my esteemed Water\ntypes that you must face in battle![f000]븁\u0000\nLet us begin, then![f000]븁\u0000\nEn garde, user of Grass-type Pokémon--\nCilan--and of Fire-type Pokémon--Chili![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_CorrectShallEsteemedWater, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 9, StriatonCity2_Movement_Chili_Npc10_1
    ActorCommandExec 10, StriatonCity2_Movement_Chili_Npc9_1
    ActorCommandExec 11, StriatonCity2_Movement_Chili_Npc9_1
    VMJump L_0734

L_06F7:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 3
    VMJumpIf CMP_EQ, L_070A
    VMJump L_0734

L_070A:
    // "OK... So, um,\nI'm Cilan, I like Grass-type Pokémon,[f000]븀\u0000\nand this is my partner here![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_OkUmImCilan, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 11, StriatonCity2_Movement_Chili_Npc10_1
    ActorCommandExec 10, StriatonCity2_Movement_Chili_Npc9_1
    ActorCommandExec 9, StriatonCity2_Movement_Chili_Npc9_1
    VMJump L_0734

L_0734:
    ActorCommandExec 255, StriatonCity2_Movement_Chili_Npc10_1
    ActorCommandWait
    WorkCmpConst EVENT_WORK_LOCAL_0A, 1
    VMJumpIf CMP_EQ, L_0751
    VMJump L_0761

L_0751:
    CallTrainerMultiBattle 494, 496, 495, 0
    VMJump L_07A7

L_0761:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 2
    VMJumpIf CMP_EQ, L_0774
    VMJump L_0784

L_0774:
    CallTrainerMultiBattle 495, 496, 494, 0
    VMJump L_07A7

L_0784:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 3
    VMJumpIf CMP_EQ, L_0797
    VMJump L_07A7

L_0797:
    CallTrainerMultiBattle 496, 494, 495, 0
    VMJump L_07A7

L_07A7:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_07E1
    PokemonPartyGetCount 0x8008, 2
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_07D9
    PokemonPartyRecoverAll

L_07D9:
    CallTrainerBattleEnd
    VMJump L_07E7

L_07E1:
    FlagSet EVENT_FLAG_STRIATON_CITY_2_HIDE_SHOW_STAFF
    CallTrainerLose

L_07E7:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 1
    VMJumpIf CMP_EQ, L_07FA
    VMJump L_0810

L_07FA:
    ActorCommandExec 9, StriatonCity2_Movement_Chili_Npc9_2
    ActorCommandExec 11, StriatonCity2_Movement_Chili_Npc9_2
    VMJump L_0862

L_0810:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 2
    VMJumpIf CMP_EQ, L_0823
    VMJump L_0839

L_0823:
    ActorCommandExec 10, StriatonCity2_Movement_Chili_Npc9_2
    ActorCommandExec 11, StriatonCity2_Movement_Chili_Npc9_2
    VMJump L_0862

L_0839:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 3
    VMJumpIf CMP_EQ, L_084C
    VMJump L_0862

L_084C:
    ActorCommandExec 10, StriatonCity2_Movement_Chili_Npc9_2
    ActorCommandExec 9, StriatonCity2_Movement_Chili_Npc9_2
    VMJump L_0862

L_0862:
    ActorCommandWait
    VMSleep 20
    WorkCmpConst EVENT_WORK_LOCAL_0A, 1
    VMJumpIf CMP_EQ, L_087B
    VMJump L_0895

L_087B:
    ActorCommandExec 10, StriatonCity2_Movement_Chili_Npc10_2
    ActorCommandWait
    // "I was good, too,\nbut you aren't half bad![f000]븁\u0000\nHow about it,\nCilan and Cress?[f000]븁\u0000\nOut of the three of us,\nI'm the strongest Trainer, right?!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_GoodTooButArent, 0, 0
    VMJump L_08EF

L_0895:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 2
    VMJumpIf CMP_EQ, L_08A8
    VMJump L_08C2

L_08A8:
    ActorCommandExec 9, StriatonCity2_Movement_Chili_Npc10_2
    ActorCommandWait
    // "My attacks flow like water.[f000]븁\u0000\nYou were blessed with an\namazing partner."
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_AttacksFlowLikeWater, 0, 0
    VMJump L_08EF

L_08C2:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 3
    VMJumpIf CMP_EQ, L_08D5
    VMJump L_08EF

L_08D5:
    ActorCommandExec 11, StriatonCity2_Movement_Chili_Npc11
    ActorCommandWait
    // "OK... So, um,\nI'm Cilan, I like Grass-type Pokémon,[f000]븀\u0000\nand this was my partner here!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_OkUmImCilan_2, 0, 0
    VMJump L_08EF

L_08EF:
    MessageWaitAdvance
    MessageWindowCloseAll
    FadeEx 3, 0, 16, 2
    FadeExWait
    WorkCmpConst EVENT_WORK_LOCAL_0A, 1
    VMJumpIf CMP_EQ, L_0912
    VMJump L_0924

L_0912:
    ActorSetGPosition 255, 5, 0, 9, 0
    VMJump L_096E

L_0924:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 2
    VMJumpIf CMP_EQ, L_0937
    VMJump L_0949

L_0937:
    ActorSetGPosition 255, 15, 0, 14, 3
    VMJump L_096E

L_0949:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 3
    VMJumpIf CMP_EQ, L_095C
    VMJump L_096E

L_095C:
    ActorSetGPosition 255, 13, 0, 11, 0
    VMJump L_096E

L_096E:
    ActorSetGPosition 0, 9, 1, 2, 1
    ActorSetGPosition 1, 11, 1, 1, 1
    ActorSetGPosition 2, 11, 1, 1, 1
    ActorSetGPosition 3, 11, 1, 1, 1
    ActorSetGPosition 7, 13, 0, 5, 0
    ActorSetGPosition 8, 4, 0, 14, 3
    ActorSetGPosition 10, 5, 0, 8, 1
    ActorSetGPosition 9, 16, 0, 14, 2
    ActorSetGPosition 11, 13, 0, 10, 1
    FlagSet EVENT_FLAG_STRIATON_CITY_2_HIDE_SHOW_STAFF
    ActorDelete 1
    ActorDelete 2
    ActorDelete 3
    VMSleep 30
    FadeEx 3, 16, 0, 2
    FadeExWait
    EvCameraRebind
    EvCameraEnd
    WorkCmpConst EVENT_WORK_LOCAL_0A, 1
    VMJumpIf CMP_EQ, L_0A11
    VMJump L_0A21

L_0A11:
    // "Eeeooow! You're intense![f000]븁\u0000\nBattling together with you\ngot me all fired up, man![f000]븀\u0000\nCome battle again sometime!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_EeeooowYoureIntenseBattling, 0, 0
    VMJump L_0A67

L_0A21:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 2
    VMJumpIf CMP_EQ, L_0A34
    VMJump L_0A44

L_0A34:
    // "Battling together with you helped\nme find new potential in myself.[f000]븀\u0000\nThat's what I think.[f000]븁\u0000\nI'd like it if you were to team up\nwith me tomorrow as well."
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_BattlingTogetherHelpedFind, 0, 0
    VMJump L_0A67

L_0A44:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 3
    VMJumpIf CMP_EQ, L_0A57
    VMJump L_0A67

L_0A57:
    // "...What a surprise.\nYou...are very strong.[f000]븁\u0000\nWould you team up with me again sometime?\nThere's still much I want to learn."
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_WhatSurpriseVeryStrong, 0, 0
    VMJump L_0A67

L_0A67:
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_DAILY_STRIATON_CITY_2_CHILI
    WorkCmpConst EVENT_WORK_LOCAL_0A, 1
    VMJumpIf CMP_EQ, L_0A82
    VMJump L_0A8E

L_0A82:
    WorkSetConst EVENT_WORK_STRIATON_CITY_2_CHILI_STATE, 1
    VMJump L_0ACC

L_0A8E:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 2
    VMJumpIf CMP_EQ, L_0AA1
    VMJump L_0AAD

L_0AA1:
    WorkSetConst EVENT_WORK_STRIATON_CITY_2_CHILI_STATE, 2
    VMJump L_0ACC

L_0AAD:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 3
    VMJumpIf CMP_EQ, L_0AC0
    VMJump L_0ACC

L_0AC0:
    WorkSetConst EVENT_WORK_STRIATON_CITY_2_CHILI_STATE, 3
    VMJump L_0ACC

L_0ACC:
    VMJump L_0B3F

L_0AD2:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 1
    VMJumpIf CMP_EQ, L_0AE5
    VMJump L_0AF5

L_0AE5:
    // "Aww, man!\nI was all fired up, too!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_AwwManAllFired, 0, 0
    VMJump L_0B3B

L_0AF5:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 2
    VMJumpIf CMP_EQ, L_0B08
    VMJump L_0B18

L_0B08:
    // "Oh, what's this?\nI'm amazed you turned me, Cress, down."
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_OhWhatsImAmazed, 0, 0
    VMJump L_0B3B

L_0B18:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 3
    VMJumpIf CMP_EQ, L_0B2B
    VMJump L_0B3B

L_0B2B:
    // "...Ah, hmm. I must've timed...\nmy invitation poorly...[f000]븁\u0000\nTrue enough, I did want to...\nto have a Pokémon battle with you."
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_AhHmmMustveTimed, 0, 0
    VMJump L_0B3B

L_0B3B:
    LastKeyWait
    MessageWindowCloseAll

L_0B3F:
    WorkSetConst EVENT_WORK_LOCAL_0A, 0
    VMReturn
    .balign 4, 0

StriatonCity2_Movement_Chili_Npc10_2:
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

StriatonCity2_Movement_Chili_Npc11:
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_STAY_WALK_32F_40F, 1
    MoveEnd

L_0BA4:
    VMStackPush EVENT_WORK_LOCAL_0A
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0C6A
    VMStackPushFlag EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_4
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_5
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_6
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0C0C
    WorkSetConst EVENT_WORK_STRIATON_CITY_2_CHILI_TRIO_BADGE_STATE, 1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Let us tell you why the Trio Badge\nno longer exists![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_LetUsTellWhy, 0, 0
    VMCall L_0DF8
    VMJump L_0C64

L_0C0C:
    VMStackPushFlag EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_4
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0C3D
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hey! You've got the...\nOh yeah...[f000]븀\u0000\nThere's no Trio Badge now!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_HeyYouveGotOh, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_4
    VMJump L_0C64

L_0C3D:
    VMStackPushFlag EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_4
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0C64
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hey! You've got the...\nOh yeah...[f000]븀\u0000\nThere's no Trio Badge now!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_HeyYouveGotOh, 0, 0
    LastKeyWait
    ActorMessageClose

L_0C64:
    VMJump L_0DF0

L_0C6A:
    VMStackPush EVENT_WORK_LOCAL_0A
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0D30
    VMStackPushFlag EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_4
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_5
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_6
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0CD2
    WorkSetConst EVENT_WORK_STRIATON_CITY_2_CHILI_TRIO_BADGE_STATE, 2
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "A day that's important to me, Cress...[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_DayThatsImportantCress, 0, 0
    VMCall L_0DF8
    VMJump L_0D2A

L_0CD2:
    VMStackPushFlag EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_5
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0D03
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I hope today is a special day for you."
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_HopeTodaySpecialDay, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_5
    VMJump L_0D2A

L_0D03:
    VMStackPushFlag EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_5
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0D2A
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I hope today is a special day for you."
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_HopeTodaySpecialDay, 0, 0
    LastKeyWait
    ActorMessageClose

L_0D2A:
    VMJump L_0DF0

L_0D30:
    VMStackPush EVENT_WORK_LOCAL_0A
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0DF0
    VMStackPushFlag EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_4
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_5
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_6
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0D98
    WorkSetConst EVENT_WORK_STRIATON_CITY_2_CHILI_TRIO_BADGE_STATE, 3
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Well, why don't I tell you\nwhat happened...[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_WellWhyDontTell, 0, 0
    VMCall L_0DF8
    VMJump L_0DF0

L_0D98:
    VMStackPushFlag EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_6
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0DC9
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Welcome to Striaton Restaurant![f000]븁\u0000\nThis place used to be a\nPokémon Gym, but a lot happened..."
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_WelcomeStriatonRestaurantPlace, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_6
    VMJump L_0DF0

L_0DC9:
    VMStackPushFlag EVENT_FLAG_STRIATON_CITY_2_CHILI_STEP_6
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0DF0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Welcome to Striaton Restaurant![f000]븁\u0000\nThis place used to be a\nPokémon Gym, but a lot happened..."
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_WelcomeStriatonRestaurantPlace, 0, 0
    LastKeyWait
    ActorMessageClose

L_0DF0:
    WorkSetConst EVENT_WORK_LOCAL_0A, 0
    VMReturn

L_0DF8:
    MessageWindowCloseAll
    FadeOutBlack
    RTReserveScript SCRIPT_ID(StriatonCity10_Event_GymLeadersTalk)
    FadeWait
    MapChangeCore ZONE_STRIATON_CITY_10, 7, 0, 3, 1
    VMReturn

StriatonCity2_Event_TrioBadgeTalk:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    VMStackPush EVENT_WORK_STRIATON_CITY_2_CHILI_TRIO_BADGE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0E3B
    // "The unobtainable Trio Badge...[f000]븁\u0000\nNo! One day we will make the\nTrio Badge shine again!"
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_UnobtainableTrioBadgeNo, 10, 0, 0
    VMJump L_0E7F

L_0E3B:
    VMStackPush EVENT_WORK_STRIATON_CITY_2_CHILI_TRIO_BADGE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0E60
    // "Part of my past I want to forget...\nNo, I mustn't forget it."
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_PartPastWantForget, 9, 0, 0
    VMJump L_0E7F

L_0E60:
    VMStackPush EVENT_WORK_STRIATON_CITY_2_CHILI_TRIO_BADGE_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0E7F
    // "Because of that day, we can\ntruly aim for the top!"
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_BecauseDayWeCan, 11, 0, 0

L_0E7F:
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_STRIATON_CITY_TRIO_BADGE_TALK, 1
    WorkSetConst EVENT_WORK_STRIATON_CITY_2_CHILI_TRIO_BADGE_STATE, 4
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StriatonCity2_Npc_RestaurantGuide:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hello! I'm giving out water!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_HelloImGivingOut, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StriatonCity2_Npc_Waitress:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Welcome![f000]븁\u0000\nThis is a lively restaurant where\nyou can enjoy a show!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_WelcomeLivelyRestaurantWhere, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StriatonCity2_Event_Unused:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StriatonCity2_Trigger_ShowStart:
    ActorsPauseAll
    WorkCmpConst EVENT_WORK_0x418e, 0
    VMJumpIf CMP_EQ, L_0EEA
    VMJump L_0EF5

L_0EEA:
    WordSetPokemonSpecies 1, 511
    VMJump L_0F31

L_0EF5:
    WorkCmpConst EVENT_WORK_0x418e, 1
    VMJumpIf CMP_EQ, L_0F08
    VMJump L_0F13

L_0F08:
    WordSetPokemonSpecies 1, 513
    VMJump L_0F31

L_0F13:
    WorkCmpConst EVENT_WORK_0x418e, 2
    VMJumpIf CMP_EQ, L_0F26
    VMJump L_0F31

L_0F26:
    WordSetPokemonSpecies 1, 515
    VMJump L_0F31

L_0F31:
    DebugPrint EVENT_WORK_0x418e
    ActorCommandExec 0, StriatonCity2_Movement_ShowStart_BackersF_1
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    WorkSub 0x8022, 1
    ActorWalkRoute 0, 0x8021, 0x8022, 0, 8, 0
    VMSleep 16
    ActorCommandExec 255, StriatonCity2_Movement_ShowStart_Player_1
    ActorCommandWait
    // "Huh? Aren't you going to guess which\n[f000]ā\u0001\u0001 has the Big Mushroom?"
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_HuhArentGoingGuess, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_102E
    // "I see... Well, come talk to me\nif you change your mind![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_SeeWellComeTalk, 0, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 0, 9, 2, 0, 8, 0
    ActorCommandExec 1, StriatonCity2_Movement_ShowStart_Work00_1
    ActorCommandExec 2, StriatonCity2_Movement_ShowStart_Work00_1
    ActorCommandExec 3, StriatonCity2_Movement_ShowStart_Work00_1
    ActorCommandWait
    ActorSetGPosition 1, 10, 1, 1, 1
    ActorSetGPosition 2, 11, 1, 1, 1
    ActorSetGPosition 3, 12, 1, 1, 1
    ActorCommandExec 1, StriatonCity2_Movement_ShowStart_Work00_2
    ActorCommandExec 3, StriatonCity2_Movement_ShowStart_Work02
    VMSleep 16
    ActorCommandExec 2, StriatonCity2_Movement_ShowStart_Work01
    ActorCommandWait
    ActorDelete 1
    ActorDelete 2
    ActorDelete 3
    ActorCommandExec 0, StriatonCity2_Movement_ShowStart_BackersF_2
    ActorCommandWait
    FlagSet EVENT_FLAG_STRIATON_CITY_2_HIDE_SHOW_STAFF
    WorkSetConst EVENT_WORK_LOCAL_0C, 0
    WorkSetConst EVENT_WORK_LOCAL_0B, 0
    VMJump L_1060

L_102E:
    // "OK! Find the [f000]ā\u0001\u0001 that\nI asked you to follow!"
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_OkFindAskedFollow, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorWalkRoute 0, 9, 2, 0, 8, 1
    ActorCommandWait
    ActorCommandExec 0, StriatonCity2_Movement_ShowStart_BackersF_2
    ActorCommandExec 255, StriatonCity2_Movement_ShowStart_Player_2
    ActorCommandWait

L_1060:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StriatonCity2_Npc_ShowHost:
    ActorsPauseAll
    WorkCmpConst EVENT_WORK_0x418e, 0
    VMJumpIf CMP_EQ, L_107B
    VMJump L_1086

L_107B:
    WordSetPokemonSpecies 1, 511
    VMJump L_10C2

L_1086:
    WorkCmpConst EVENT_WORK_0x418e, 1
    VMJumpIf CMP_EQ, L_1099
    VMJump L_10A4

L_1099:
    WordSetPokemonSpecies 1, 513
    VMJump L_10C2

L_10A4:
    WorkCmpConst EVENT_WORK_0x418e, 2
    VMJumpIf CMP_EQ, L_10B7
    VMJump L_10C2

L_10B7:
    WordSetPokemonSpecies 1, 515
    VMJump L_10C2

L_10C2:
    VMStackPushFlag EVENT_FLAG_DAILY_STRIATON_CITY_2_SHOW_QUIZ
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_10EF
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You want to see the [f000]ā\u0001\u0001 again?[f000]븁\u0000\nThere are a lot of preparations and\nsuch to make, so come back tomorrow!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_WantSeeAgainThere, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_11BF

L_10EF:
    VMStackPush EVENT_WORK_LOCAL_0C
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_11AB
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkCmpConst EVENT_WORK_0x418e, 0
    VMJumpIf CMP_EQ, L_111B
    VMJump L_1126

L_111B:
    WordSetPokemonSpecies 1, 511
    VMJump L_1162

L_1126:
    WorkCmpConst EVENT_WORK_0x418e, 1
    VMJumpIf CMP_EQ, L_1139
    VMJump L_1144

L_1139:
    WordSetPokemonSpecies 1, 513
    VMJump L_1162

L_1144:
    WorkCmpConst EVENT_WORK_0x418e, 2
    VMJumpIf CMP_EQ, L_1157
    VMJump L_1162

L_1157:
    WordSetPokemonSpecies 1, 515
    VMJump L_1162

L_1162:
    DebugPrint EVENT_WORK_0x418e
    // "Will you come see Striaton Restaurant's\nfamous [f000]ā\u0001\u0001 show?"
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_WillComeSeeStriaton, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1195
    VMCall L_11C5
    VMJump L_11A5

L_1195:
    // "That's too bad...\nI guarantee it's great, though."
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_ThatsTooBadGuarantee, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_11A5:
    VMJump L_11BF

L_11AB:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "OK! Find the [f000]ā\u0001\u0001 that\nI asked you to follow!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_OkFindAskedFollow, 0, 0
    LastKeyWait
    ActorMessageClose

L_11BF:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_11C5:
    // "OK!\nI'm going to get all fired up![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_OkImGoingGet, 0, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 255, 11, 3, 0, 8, 1
    ActorCommandWait
    ActorCommandExec 255, StriatonCity2_Movement_ShowStart_Player_1
    ActorCommandExec 0, StriatonCity2_Movement_ShowHost_BackersF
    ActorCommandWait
    // "Ready all [f000]ā\u0001\u0001!\nEveryone, gather up![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_ReadyAllEveryoneGather, 0, 0, 1
    ActorMessageClose
    ActorCommandExec 0, StriatonCity2_Movement_ShowHost_BackersF
    VMSleep 10
    VMCall L_1389
    FlagReset EVENT_FLAG_STRIATON_CITY_2_HIDE_SHOW_STAFF
    ActorAdd 1
    ActorAdd 2
    ActorAdd 3
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_1
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work01_1
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work02_1
    PVWait
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_2
    VMSleep 8
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_2
    VMSleep 8
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_2
    ActorCommandWait
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xdd000, 0xb8000, 0x1000f, 49152, 30
    EvCameraWait
    // "The [f000]ā\u0001\u0001 that I will have you\nfollow today is...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_WillHaveFollowToday, 0, 0, 0
    MessageWindowCloseAll
    WorkSetConst 0x8023, 0
    Random 0x8023, 3
    WordSetItemName 0, 87
    WorkCmpConst 0x8023, 0
    VMJumpIf CMP_EQ, L_12B3
    VMJump L_12E9

L_12B3:
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_3
    ActorCommandWait
    // "This--the [f000]ā\u0001\u0001 that's\nabsolutely raring to go![f000]븁\u0000\nIt's holding a [f000]ĉ\u0001\u0000!\nReady, set, go![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_ThatsAbsolutelyRaringGo, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_4
    ActorCommandWait
    VMCall L_1389
    PVWait
    WorkSetConst EVENT_WORK_LOCAL_0B, 10
    VMJump L_137B

L_12E9:
    WorkCmpConst 0x8023, 1
    VMJumpIf CMP_EQ, L_12FC
    VMJump L_1332

L_12FC:
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_3
    ActorCommandWait
    // "This--the [f000]ā\u0001\u0001 with the\ncute round eyes![f000]븁\u0000\nIt's holding a [f000]ĉ\u0001\u0000!\nReady, set, go![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_CuteRoundEyesIts, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_4
    ActorCommandWait
    VMCall L_1389
    PVWait
    WorkSetConst EVENT_WORK_LOCAL_0B, 20
    VMJump L_137B

L_1332:
    WorkCmpConst 0x8023, 2
    VMJumpIf CMP_EQ, L_1345
    VMJump L_137B

L_1345:
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_3
    ActorCommandWait
    // "This--the [f000]ā\u0001\u0001 with the\npretty tail![f000]븁\u0000\nIt's holding a [f000]ĉ\u0001\u0000!\nReady, set, go![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_PrettyTailItsHolding, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_4
    ActorCommandWait
    VMCall L_1389
    PVWait
    WorkSetConst EVENT_WORK_LOCAL_0B, 30
    VMJump L_137B

L_137B:
    VMCall L_1447
    WorkSetConst EVENT_WORK_LOCAL_0C, 1
    VMReturn

L_1389:
    WorkCmpConst EVENT_WORK_0x418e, 0
    VMJumpIf CMP_EQ, L_139C
    VMJump L_13A8

L_139C:
    PVPlay 511, 0
    VMJump L_13E6

L_13A8:
    WorkCmpConst EVENT_WORK_0x418e, 1
    VMJumpIf CMP_EQ, L_13BB
    VMJump L_13C7

L_13BB:
    PVPlay 513, 0
    VMJump L_13E6

L_13C7:
    WorkCmpConst EVENT_WORK_0x418e, 2
    VMJumpIf CMP_EQ, L_13DA
    VMJump L_13E6

L_13DA:
    PVPlay 515, 0
    VMJump L_13E6

L_13E6:
    VMReturn

L_13E8:
    WorkCmpConst EVENT_WORK_0x418e, 0
    VMJumpIf CMP_EQ, L_13FB
    VMJump L_1407

L_13FB:
    PVPlay 513, 0
    VMJump L_1445

L_1407:
    WorkCmpConst EVENT_WORK_0x418e, 1
    VMJumpIf CMP_EQ, L_141A
    VMJump L_1426

L_141A:
    PVPlay 515, 0
    VMJump L_1445

L_1426:
    WorkCmpConst EVENT_WORK_0x418e, 2
    VMJumpIf CMP_EQ, L_1439
    VMJump L_1445

L_1439:
    PVPlay 511, 0
    VMJump L_1445

L_1445:
    VMReturn

L_1447:
    WorkSetConst 0x8024, 0
    Random 0x8024, 3
    WorkCmpConst 0x8024, 0
    VMJumpIf CMP_EQ, L_1466
    VMJump L_1556

L_1466:
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_5
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_5
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work02_2
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_6
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work02_2
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work02_3
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_7
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work02_3
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_7
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_8
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work01_2
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work02_4
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_9
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work02_4
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work02_5
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work02_4
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_8
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work01_2
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_10
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_10
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work02_6
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work02_6
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_10
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_10
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_10
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work02_6
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_10
    ActorCommandWait
    VMJump L_175C

L_1556:
    WorkCmpConst 0x8024, 1
    VMJumpIf CMP_EQ, L_1569
    VMJump L_1659

L_1569:
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_6
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_5
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_7
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work02_3
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_7
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_7
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_7
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_7
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work02_3
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work02_4
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_8
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work01_2
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_9
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work02_4
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work02_5
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_8
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work01_2
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work02_4
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_10
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work02_6
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_10
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_10
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_10
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work02_6
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work02_6
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_10
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_10
    ActorCommandWait
    VMJump L_175C

L_1659:
    WorkCmpConst 0x8024, 2
    VMJumpIf CMP_EQ, L_166C
    VMJump L_175C

L_166C:
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work02_3
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_6
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work02_2
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work02_2
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_5
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_5
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work02_3
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_7
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_7
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work01_2
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work02_4
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_8
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_8
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work02_4
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work01_2
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work01_2
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work02_4
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_8
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_11
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_11
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work02_7
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_11
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work02_7
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_11
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work02_7
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_11
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_11
    ActorCommandWait
    VMJump L_175C

L_175C:
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_12
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_12
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_12
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_2
    VMSleep 8
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_2
    VMSleep 8
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_2
    ActorCommandWait
    // "OK! Find the [f000]ā\u0001\u0001 that\nI asked you to follow!"
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_OkFindAskedFollow, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    EvCameraMoveToDefault 30
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    VMReturn

StriatonCity2_Npc_ShowStaff:
    ActorsPauseAll
    WorkSetConst 0x8020, 10
    VMCall L_17F0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StriatonCity2_Npc_ShowStaff_2:
    ActorsPauseAll
    WorkSetConst 0x8020, 20
    VMCall L_17F0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StriatonCity2_Npc_ShowQuiz:
    ActorsPauseAll
    WorkSetConst 0x8020, 30
    VMCall L_17F0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_17F0:
    VMStackPushFlag EVENT_FLAG_DAILY_STRIATON_CITY_2_SHOW_QUIZ
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1919
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkCmpConst EVENT_WORK_0x418e, 0
    VMJumpIf CMP_EQ, L_181C
    VMJump L_1827

L_181C:
    WordSetPokemonSpecies 1, 511
    VMJump L_1863

L_1827:
    WorkCmpConst EVENT_WORK_0x418e, 1
    VMJumpIf CMP_EQ, L_183A
    VMJump L_1845

L_183A:
    WordSetPokemonSpecies 1, 513
    VMJump L_1863

L_1845:
    WorkCmpConst EVENT_WORK_0x418e, 2
    VMJumpIf CMP_EQ, L_1858
    VMJump L_1863

L_1858:
    WordSetPokemonSpecies 1, 515
    VMJump L_1863

L_1863:
    WordSetItemName 0, 87
    ActorCommandExec 0, StriatonCity2_Movement_ShowQuiz_BackersF
    ActorCommandWait
    // "That [f000]ā\u0001\u0001 is holding\na [f000]ĉ\u0001\u0000, right?"
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_HoldingRight, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1917
    MessageWindowCloseAll
    ActorWalkRoute 255, 11, 3, 0, 8, 1
    VMSleep 16
    ActorCommandExec 0, StriatonCity2_Movement_ShowStart_BackersF_2
    ActorCommandExec 1, StriatonCity2_Movement_ShowStart_BackersF_2
    ActorCommandExec 2, StriatonCity2_Movement_ShowStart_BackersF_2
    ActorCommandExec 3, StriatonCity2_Movement_ShowStart_BackersF_2
    ActorCommandWait
    PlayerGetDirection 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_18EC
    ActorCommandExec 255, StriatonCity2_Movement_ShowStart_Player_1
    ActorCommandWait

L_18EC:
    VMStackPush EVENT_WORK_LOCAL_0B
    VMStackPush 0x8020
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_190B
    VMCall L_191B
    VMJump L_1911

L_190B:
    VMCall L_1A04

L_1911:
    VMJump L_1919

L_1917:
    MessageWindowCloseAll

L_1919:
    VMReturn

L_191B:
    WorkCmpConst EVENT_WORK_0x418e, 0
    VMJumpIf CMP_EQ, L_192E
    VMJump L_1939

L_192E:
    WordSetPokemonSpecies 1, 513
    VMJump L_1975

L_1939:
    WorkCmpConst EVENT_WORK_0x418e, 1
    VMJumpIf CMP_EQ, L_194C
    VMJump L_1957

L_194C:
    WordSetPokemonSpecies 1, 515
    VMJump L_1975

L_1957:
    WorkCmpConst EVENT_WORK_0x418e, 2
    VMJumpIf CMP_EQ, L_196A
    VMJump L_1975

L_196A:
    WordSetPokemonSpecies 1, 511
    VMJump L_1975

L_1975:
    WordSetItemName 0, 87
    // "You are...\n...[f000]븀\u0000\ntotally correct![f000]븁\u0000\nReceive your prize, a [f000]ĉ\u0001\u0000,\nfrom that [f000]ā\u0001\u0001![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_TotallyCorrectReceivePrize, 0, 0, 0
    MessageWindowCloseAll
    ActorAdd 13
    VMCall L_13E8
    ActorWalkRoute 13, 10, 3, 0, 4, 1
    VMSleep 16
    ActorCommandExec 255, StriatonCity2_Movement_ShowQuiz_Player
    ActorCommandWait
    PVWait
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 87
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMCall L_13E8
    ActorCommandExec 13, StriatonCity2_Movement_ShowQuiz_Work03
    VMSleep 16
    ActorCommandExec 255, StriatonCity2_Movement_ShowStart_Player_1
    ActorCommandWait
    PVWait
    ActorDelete 13
    WorkSetConst EVENT_WORK_LOCAL_0B, 77
    VMCall L_1AF7
    FlagSet EVENT_FLAG_DAILY_STRIATON_CITY_2_SHOW_QUIZ
    VMReturn

L_1A04:
    WorkCmpConst EVENT_WORK_0x418e, 0
    VMJumpIf CMP_EQ, L_1A17
    VMJump L_1A22

L_1A17:
    WordSetPokemonSpecies 1, 511
    VMJump L_1A5E

L_1A22:
    WorkCmpConst EVENT_WORK_0x418e, 1
    VMJumpIf CMP_EQ, L_1A35
    VMJump L_1A40

L_1A35:
    WordSetPokemonSpecies 1, 513
    VMJump L_1A5E

L_1A40:
    WorkCmpConst EVENT_WORK_0x418e, 2
    VMJumpIf CMP_EQ, L_1A53
    VMJump L_1A5E

L_1A53:
    WordSetPokemonSpecies 1, 515
    VMJump L_1A5E

L_1A5E:
    // "You are...\n...[f000]븀\u0000\ninconceivably incorrect! I'm sorry...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_InconceivablyIncorrectImSorry, 0, 0, 0
    MessageWindowCloseAll
    WorkCmpConst EVENT_WORK_LOCAL_0B, 10
    VMJumpIf CMP_EQ, L_1A7F
    VMJump L_1A97

L_1A7F:
    ActorCommandExec 1, StriatonCity2_Movement_ShowStart_Work00_1
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_3
    VMJump L_1AED

L_1A97:
    WorkCmpConst EVENT_WORK_LOCAL_0B, 20
    VMJumpIf CMP_EQ, L_1AAA
    VMJump L_1AC2

L_1AAA:
    ActorCommandExec 2, StriatonCity2_Movement_ShowStart_Work00_1
    ActorCommandWait
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_3
    VMJump L_1AED

L_1AC2:
    WorkCmpConst EVENT_WORK_LOCAL_0B, 30
    VMJumpIf CMP_EQ, L_1AD5
    VMJump L_1AED

L_1AD5:
    ActorCommandExec 3, StriatonCity2_Movement_ShowStart_Work00_1
    ActorCommandWait
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_3
    VMJump L_1AED

L_1AED:
    ActorCommandWait
    VMCall L_1AF7
    VMReturn

L_1AF7:
    WorkCmpConst EVENT_WORK_0x418e, 0
    VMJumpIf CMP_EQ, L_1B0A
    VMJump L_1B15

L_1B0A:
    WordSetPokemonSpecies 1, 511
    VMJump L_1B51

L_1B15:
    WorkCmpConst EVENT_WORK_0x418e, 1
    VMJumpIf CMP_EQ, L_1B28
    VMJump L_1B33

L_1B28:
    WordSetPokemonSpecies 1, 513
    VMJump L_1B51

L_1B33:
    WorkCmpConst EVENT_WORK_0x418e, 2
    VMJumpIf CMP_EQ, L_1B46
    VMJump L_1B51

L_1B46:
    WordSetPokemonSpecies 1, 515
    VMJump L_1B51

L_1B51:
    // "That marks the grand finale of\nour [f000]ā\u0001\u0001 show![f000]븀\u0000\nThank you, one and all![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_MarksGrandFinaleOur, 0, 0, 0
    MessageWindowCloseAll
    WorkCmpConst EVENT_WORK_LOCAL_0B, 10
    VMJumpIf CMP_EQ, L_1B72
    VMJump L_1B88

L_1B72:
    ActorCommandExec 2, StriatonCity2_Movement_ShowStart_Work00_1
    ActorCommandExec 3, StriatonCity2_Movement_ShowStart_Work00_1
    VMJump L_1C0B

L_1B88:
    WorkCmpConst EVENT_WORK_LOCAL_0B, 20
    VMJumpIf CMP_EQ, L_1B9B
    VMJump L_1BB1

L_1B9B:
    ActorCommandExec 1, StriatonCity2_Movement_ShowStart_Work00_1
    ActorCommandExec 3, StriatonCity2_Movement_ShowStart_Work00_1
    VMJump L_1C0B

L_1BB1:
    WorkCmpConst EVENT_WORK_LOCAL_0B, 30
    VMJumpIf CMP_EQ, L_1BC4
    VMJump L_1BDA

L_1BC4:
    ActorCommandExec 1, StriatonCity2_Movement_ShowStart_Work00_1
    ActorCommandExec 2, StriatonCity2_Movement_ShowStart_Work00_1
    VMJump L_1C0B

L_1BDA:
    WorkCmpConst EVENT_WORK_LOCAL_0B, 77
    VMJumpIf CMP_EQ, L_1BED
    VMJump L_1C0B

L_1BED:
    ActorCommandExec 1, StriatonCity2_Movement_ShowStart_Work00_1
    ActorCommandExec 2, StriatonCity2_Movement_ShowStart_Work00_1
    ActorCommandExec 3, StriatonCity2_Movement_ShowStart_Work00_1
    VMJump L_1C0B

L_1C0B:
    ActorCommandWait
    ActorSetGPosition 1, 10, 1, 1, 1
    ActorSetGPosition 2, 11, 1, 1, 1
    ActorSetGPosition 3, 12, 1, 1, 1
    ActorCommandExec 1, StriatonCity2_Movement_ShowHost_Work00_2
    ActorCommandExec 2, StriatonCity2_Movement_ShowHost_Work00_2
    ActorCommandExec 3, StriatonCity2_Movement_ShowHost_Work00_2
    ActorCommandWait
    ActorCommandExec 1, StriatonCity2_Movement_ShowStart_Work00_2
    ActorCommandExec 3, StriatonCity2_Movement_ShowStart_Work02
    VMSleep 16
    ActorCommandExec 2, StriatonCity2_Movement_ShowStart_Work01
    ActorCommandWait
    ActorDelete 1
    ActorDelete 2
    ActorDelete 3
    FlagSet EVENT_FLAG_STRIATON_CITY_2_HIDE_SHOW_STAFF
    WorkSetConst EVENT_WORK_LOCAL_0C, 0
    WorkSetConst EVENT_WORK_LOCAL_0B, 0
    VMReturn

StriatonCity2_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 505, 0
    // "Waaatch!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_Waaatch, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StriatonCity2_Npc_PokemonCry_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 505, 0
    // "Tch-hooog!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_TchHooog, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StriatonCity2_Npc_Spectator:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh? This show doesn't\nfeature Patrat..."
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_OhShowDoesntFeature, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StriatonCity2_Npc_Triplets:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Striaton City's triplets\nmake a fantastic combination![f000]븁\u0000\nThe user of Grass-type Pokémon, Cilan,\ncan pick the finest leaves.[f000]븁\u0000\nThe user of Water-type Pokémon, Cress,\ncan bring the finest water.[f000]븁\u0000\nThe user of Fire-type Pokémon, Chili, can\nheat water to the perfect temperature.[f000]븁\u0000\nNow I get it!\nThey can make the perfect tea!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity2_Text_StriatonCitysTripletsMake, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

StriatonCity2_Movement_ShowStart_Work00_1:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

StriatonCity2_Movement_ShowStart_Player_2:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

StriatonCity2_Movement_Chili_Npc10_1:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

StriatonCity2_Movement_Chili_Npc9_1:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

StriatonCity2_Movement_ShowQuiz_BackersF:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

StriatonCity2_Movement_ShowStart_Player_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

StriatonCity2_Movement_ShowStart_BackersF_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

StriatonCity2_Movement_ShowQuiz_Player:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_JUMP_LEFT_8F, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work00_3:
    Move MOVEMENT_STAY_JUMP_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_JUMP_UP_1_G8F, 1
    MoveEnd
    Move MOVEMENT_JUMP_DOWN_1_G8F, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work00_4:
    Move MOVEMENT_STAY_JUMP_RIGHT_8F, 2
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

StriatonCity2_Movement_Chili_Npc9_2:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_SET_ANIM10, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work00_12:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_JUMP_RIGHT_8F, 1
    MoveEnd
    // "Yeeeeooow![f000]븁\u0000\nI'm the strongest of us brothers,\nand I'll make sure you win![f000]븁\u0000"
    CheckerMessage StriatonCity2_Text_YeeeeooowImStrongestUs, 254, 0, 0
    VMStackMul
    VMHalt
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_BackersF:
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
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work00_2:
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
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_STAY_JUMP_RIGHT_8F, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work00_1:
    Move MOVEMENT_WAIT_16F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work01_1:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work02_1:
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WAIT_2F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

StriatonCity2_Movement_ShowStart_Work00_2:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

StriatonCity2_Movement_ShowStart_Work01:
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

StriatonCity2_Movement_ShowStart_Work02:
    Move MOVEMENT_WAIT_1F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

StriatonCity2_Movement_ShowQuiz_Work03:
    Move MOVEMENT_WALK_LEFT_4F, 2
    Move MOVEMENT_WALK_UP_4F, 2
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work02_3:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 2
    Move MOVEMENT_WAIT_2F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work02_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 2
    Move MOVEMENT_WAIT_1F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work00_5:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 2
    Move MOVEMENT_JUMP_DOWN_2_G16F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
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
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work00_7:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 2
    Move MOVEMENT_JUMP_UP_2_G16F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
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
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work00_6:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 4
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
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work02_4:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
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
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work00_8:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work01_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work02_5:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work00_9:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work02_6:
    Move MOVEMENT_WAIT_2F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work02_7:
    Move MOVEMENT_WAIT_1F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work00_11:
    Move MOVEMENT_JUMP_DOWN_2_G16F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

StriatonCity2_Movement_ShowHost_Work00_10:
    Move MOVEMENT_JUMP_UP_2_G16F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

StriatonCity2_Movement_ShowStart_BackersF_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
