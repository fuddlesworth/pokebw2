#include "asm/field_script.inc"
#include "text/script/humilau_city.h"

// Script plugin 15, from the zones that use this file

    ScriptEntry HumilauCity_Init_Flags
    ScriptEntry HumilauCity_Init_Actors
    ScriptEntry HumilauCity_Trigger_DnaSplicers
    ScriptEntry HumilauCity_Init_MarlonTalk
    ScriptEntry HumilauCity_Npc_DnaSplicers
    ScriptEntry HumilauCity_Npc_Lady
    ScriptEntry HumilauCity_Npc_RichBoy
    ScriptEntry HumilauCity_Npc_RichBoyFunfest
    ScriptEntry HumilauCity_Trigger_Marlon
    ScriptEntry HumilauCity_Trigger_FaceBoard
    ScriptEntry HumilauCity_Npc_LadyClothes
    ScriptEntry HumilauCity_Npc_GymLeaderFan
    ScriptEntry HumilauCity_Npc_SwimmerWaves
    ScriptEntry HumilauCity_Npc_SwimmerSeasideCave
    ScriptEntry HumilauCity_Npc_BlackBelt
    ScriptEntry HumilauCity_Sign_Town
    ScriptEntry HumilauCity_Sign_MarineTube
    ScriptEntry HumilauCity_Sign_Gym
    ScriptEntry HumilauCity_Npc_ArtistFunfest
    ScriptEntry HumilauCity_Npc_Backers
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

HumilauCity_Init_Flags:
    VMStackPushFlag EVENT_FLAG_DAILY_HUMILAU_CITY_FACE_BOARD
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_007D
    WorkSetConst EVENT_WORK_LOCAL_00, 1

L_007D:
    VMHalt

HumilauCity_Init_Actors:
    VMStackPush EVENT_WORK_HUMILAU_CITY_MARLON_TALK_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_009E
    ActorSetGPosition 0, 787, 65532, 176, 2

L_009E:
    VMStackPushFlag EVENT_FLAG_HUMILAU_CITY_TALKED_TO_RICH_BOY
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_010F
    VMStackPushFlag EVENT_FLAG_HUMILAU_CITY_HIDE_LADY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_HUMILAU_CITY_HIDE_RICH_BOY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00F4
    FlagSet EVENT_FLAG_HUMILAU_CITY_HIDE_LADY
    FlagSet EVENT_FLAG_HUMILAU_CITY_HIDE_RICH_BOY
    ActorDelete 2
    ActorDelete 3

L_00F4:
    VMStackPushFlag EVENT_FLAG_HUMILAU_CITY_HIDE_RICH_BOY_FUNFEST
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_010F
    FlagReset EVENT_FLAG_HUMILAU_CITY_HIDE_RICH_BOY_FUNFEST
    ActorAdd 5

L_010F:
    VMHalt

HumilauCity_Trigger_DnaSplicers:
    ActorsPauseAll
    PlayerGetDirection 0x8020
    ActorCommandExec 0, HumilauCity_Movement_DnaSplicers_Npc0
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_013A
    ActorCommandExec 255, HumilauCity_Movement_DnaSplicers_Player

L_013A:
    ActorCommandWait
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: We'll get the DNA Splicers\nback for sure![f000]븁\u0000\nSo you should focus on\ndefeating the Gym Leader first!"
    ActorMessage MSGFILE_SCRIPT, HumilauCity_Text_WellGetDnaSplicers, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_HUMILAU_CITY_DNA_SPLICERS_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity_Trigger_Marlon:
    ActorsPauseAll
    ActorNew 792, 100, 1, 251, 230, 0
    ShowSplash 791, 65531, 151
    JumpActorOut 251, 791, 156, 1
    // "Uihaa![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity_Text_Uihaa, 251, 0, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    ActorCommandExec 255, HumilauCity_Movement_Marlon_Player_1
    VMStackPush 0x8022
    VMStackPushConst 156
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01BA
    ActorCommandExec 251, HumilauCity_Movement_Marlon_Npc251_1
    VMJump L_01C2

L_01BA:
    ActorCommandExec 251, HumilauCity_Movement_Marlon_Npc251_2

L_01C2:
    ActorCommandWait
    // "Sup, you must be here to\nchallenge the Pokémon Gym![f000]븁\u0000\nI'm the Gym Leader, Marlon.\nSorry to make you look for me, yo.[f000]븁\u0000\nI was swimmin' with the Pokémon,\nand it felt real good,[f000]븀\u0000\nso I kept goin' and goin'.[f000]븁\u0000\nI'll be waitin' in the Gym, 'K?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity_Text_SupMustHereChallenge, 251, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8022
    VMStackPushConst 156
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01F7
    ActorCommandExec 251, HumilauCity_Movement_Marlon_Npc251_3
    VMSleep 40
    VMJump L_0203

L_01F7:
    ActorCommandExec 251, HumilauCity_Movement_Marlon_Npc251_4
    VMSleep 32

L_0203:
    ActorCommandExec 255, HumilauCity_Movement_Marlon_Player_2
    ActorCommandWait
    ActorDelete 251
    WorkSetConst EVENT_WORK_HUMILAU_CITY_MARLON_GYM_WARNING_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

HumilauCity_Movement_Marlon_Npc251_1:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    MoveEnd

HumilauCity_Movement_Marlon_Npc251_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    MoveEnd

HumilauCity_Movement_Marlon_Npc251_3:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 9
    MoveEnd

HumilauCity_Movement_Marlon_Npc251_4:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 8
    MoveEnd

HumilauCity_Init_MarlonTalk:
    ActorsPauseAll
    ActorCommandExec 0, HumilauCity_Movement_DnaSplicers_Npc0
    ActorCommandWait
    ActorWalkRoute 0, 784, 176, 1, 8, 0
    ActorCommandExec 255, HumilauCity_Movement_MarlonTalk_Player
    ActorCommandWait
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: You got all of the Badges!\nYou're really something![f000]븁\u0000\nUsually, you'd go to\nthe Pokémon League now, but...[f000]븀\u0000\ndealing with Team Plasma comes first![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity_Text_GotAllBadgesYoure, 0, 5, 0
    MessageWindowCloseAll
    FlagReset EVENT_FLAG_HUMILAU_CITY_HIDE_MARLON_CUTSCENE
    ActorAdd 1
    ActorWalkRoute 1, 783, 178, 1, 8, 1
    VMSleep 32
    ActorCommandExec 255, HumilauCity_Movement_Marlon_Player_2
    ActorCommandExec 0, HumilauCity_Movement_Marlon_Player_2
    ActorCommandWait
    // "Marlon: Sup yo![f000]븁\u0000\nWhat's this Team Plasma\nyou're talking about do?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity_Text_MarlonSupYoWhats, 1, 6, 0
    MessageWindowCloseAll
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Team Plasma does things\nlike steal my sister's...[f000]븀\u0000\nI mean people's Pokémon.[f000]븁\u0000\nThey plan on conquering Unova\nby using Pokémon to freeze it solid![f000]븀\u0000\nThey're really evil![f000]븁\u0000\nHaven't you heard of them, Marlon?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity_Text_TeamPlasmaDoesThings, 0, 5, 0
    MessageWindowCloseAll
    // "Marlon: Nope![f000]븁\u0000\nWhen the ocean's your home,\nyou don't worry about things like that.[f000]븁\u0000\n'Cause the ocean accepts all rivers![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity_Text_MarlonNopeWhenOceans, 1, 6, 0
    // "So you think Team Plasma's bad, then?"
    ActorMessage MSGFILE_SCRIPT, HumilauCity_Text_ThinkTeamPlasmasBad, 1, 6, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_030F
    // "Marlon: I get it.\nThey're bad, so you fight 'em.[f000]븁\u0000\nBut, first, you got to say\nthat in your own words.[f000]븁\u0000\nWhen you do, you'll understand\nbetter what you want to do[f000]븀\u0000\nand what you're hopin' for![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity_Text_MarlonGetTheyreBad, 1, 6, 0
    MessageWindowCloseAll
    VMJump L_031D

L_030F:
    // "Marlon: Shoots! Not bad...\nYou think that but still fight![f000]븁\u0000\nBut, first, you got to say\nthat in your own words.[f000]븁\u0000\nWhen you do, you'll understand\nbetter what you want to do[f000]븀\u0000\nand what you're hopin' for![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity_Text_MarlonShootsNotBad, 1, 6, 0
    MessageWindowCloseAll

L_031D:
    ActorCommandExec 1, HumilauCity_Movement_Marlon_Player_2
    ActorCommandWait
    // "Well then...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity_Text_WellThen, 1, 6, 0
    MessageWindowCloseAll
    ActorWalkRoute 1, 783, 184, 1, 8, 1
    ActorCommandWait
    ActorDelete 1
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Man, I don't know if that\nguy is laid back or just irresponsible.[f000]븁\u0000\nThat kinda got me down,\nbut our opponent is Team Plasma![f000]븁\u0000\nWe have to focus! But, before that,\nwe have to find where they are![f000]븁\u0000\nOK! We'll split up!\nYou check Route 22! Got it?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity_Text_ManDontKnowIf, 0, 5, 0
    MessageWindowCloseAll
    ActorWalkRoute 0, 783, 184, 1, 8, 1
    ActorCommandWait
    ActorDelete 0
    WorkSetConst EVENT_WORK_HUMILAU_CITY_MARLON_TALK_STATE, 2
    FlagSet EVENT_FLAG_HUMILAU_CITY_HIDE_DNA_SPLICERS
    FlagSet EVENT_FLAG_HUMILAU_CITY_HIDE_MARLON_CUTSCENE
    HollowRivalSetValue 1, 28
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity_Movement_MarlonTalk_Player:
    Move MOVEMENT_WALK_DOWN_8F, 3
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

HumilauCity_Npc_DnaSplicers:
    ActorsPauseAll
    VMStackPush EVENT_WORK_HUMILAU_CITY_DNA_SPLICERS_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03CE
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: We'll get the DNA Splicers\nback for sure![f000]븁\u0000\nSo you should focus on\ndefeating the Gym Leader first!"
    ActorMessage MSGFILE_SCRIPT, HumilauCity_Text_WellGetDnaSplicers, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_HUMILAU_CITY_DNA_SPLICERS_STATE, 2
    VMJump L_03E5

L_03CE:
    WordSetLoadRivalName 1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "After you get the Badge,\nwe'll look for Team Plasma![f000]븁\u0000\nI'm not gonna let the Unova region\nbecome an ice sculpture!"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity_Text_AfterGetBadgeWell, 0, 0
    LastKeyWait
    ActorMessageClose

L_03E5:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity_Npc_Lady:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Eek! Hee-hee-hee!\nJust try and catch me!"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity_Text_EekHeeHeeHee, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity_Npc_RichBoy:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "A ha ha! Hey, wait up!\nI'm gonna catch you!"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity_Text_HaHaHeyWait, 0, 0
    LastKeyWait
    ActorMessageClose
    VMStackPushFlag EVENT_FLAG_HUMILAU_CITY_HIDE_LADY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0434
    FlagSet EVENT_FLAG_HUMILAU_CITY_TALKED_TO_RICH_BOY

L_0434:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity_Npc_RichBoyFunfest:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_FUNFEST_MISSION_RICH_BOY_HUMILAU_CITY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0482
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "With Pokémon and people,\ntreasure every meeting.[f000]븀\u0000\nThere may not be another...[f000]븁\u0000\nThat's why you have to give\nit your best during that moment...[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity_Text_PokemonPeopleTreasureEvery_2, 0, 0
    MessageWindowCloseAll
    WordSetFunfestMission 0, 40, 0
    SEPlay SEQ_SE_FLD_133
    // "The Funfest Mission\n“[f000]ŀ\u0001\u0000\"[f000]븀\u0000\nhas been added to the Entralink!"
    SystemMessage HumilauCity_Text_FunfestMissionHasBeen, 0
    SEWait
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_FUNFEST_MISSION_RICH_BOY_HUMILAU_CITY
    VMJump L_0496

L_0482:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "With Pokémon and people,\ntreasure every meeting.[f000]븀\u0000\nThere may not be another...[f000]븁\u0000\nThat's why you have to give\nit your best during that moment..."
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity_Text_PokemonPeopleTreasureEvery, 0, 0
    LastKeyWait
    ActorMessageClose

L_0496:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity_Trigger_FaceBoard:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    PlayerGetDirection 0x8020
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_04C3
    ActorCommandExec 255, HumilauCity_Movement_Marlon_Player_2
    ActorCommandWait

L_04C3:
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04EF
    // "It's a face board..."
    InfoMessage HumilauCity_Text_ItsFaceBoard, 2
    LastKeyWait
    InfoMessageClose
    FlagSet EVENT_FLAG_DAILY_HUMILAU_CITY_FACE_BOARD
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    VMJump L_070A

L_04EF:
    FlagReset EVENT_FLAG_HUMILAU_CITY_HIDE_VETERAN_FACE_BOARD
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    // "There's a face board![f000]븁\u0000"
    InfoMessage HumilauCity_Text_TheresFaceBoard, 2
    InfoMessageClose
    ActorAdd 6
    Random EVENT_WORK_LOCAL_01, 4
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0531
    ActorNew 777, 182, 3, 251, 230, 0
    VMJump L_05A0

L_0531:
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0558
    ActorNew 777, 182, 3, 251, 22, 0
    VMJump L_05A0

L_0558:
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_057F
    ActorNew 777, 182, 3, 251, 52, 0
    VMJump L_05A0

L_057F:
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05A0
    ActorNew 777, 182, 3, 251, 315, 0

L_05A0:
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 786
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05CF
    ActorCommandExec 6, HumilauCity_Movement_FaceBoard_VeteranM_1
    ActorCommandExec 251, HumilauCity_Movement_FaceBoard_Npc251_1
    VMJump L_05DF

L_05CF:
    ActorCommandExec 6, HumilauCity_Movement_FaceBoard_VeteranM_2
    ActorCommandExec 251, HumilauCity_Movement_FaceBoard_Npc251_2

L_05DF:
    ActorCommandWait
    // "Say cheese!\nOne, two, three![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity_Text_SayCheeseOneTwo, 6, 0, 0
    MessageWindowCloseAll
    SEPlay SEQ_SE_GYM_E02
    FadeEx 12, 16, 0, 2
    FadeExWait
    SEWait
    VMSleep 8
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_062A
    // "This is a souvenir![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity_Text_Souvenir, 251, 0, 0
    VMJump L_069D

L_062A:
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_064F
    // "It's lonely taking it by myself![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity_Text_ItsLonelyTakingBy, 251, 0, 0
    VMJump L_069D

L_064F:
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0674
    // "I'm a superfan of face boards![f000]븁\u0000\nBy the way, some people\ncall them photo boards![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity_Text_ImSuperfanFaceBoards, 251, 0, 0
    VMJump L_069D

L_0674:
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_069D
    PVPlay 575, 0
    // "Thita! ♪"
    ActorMessage MSGFILE_SCRIPT, HumilauCity_Text_Thita, 251, 0, 0
    PVWait
    MessageWaitAdvance

L_069D:
    MessageWindowCloseAll
    VMStackPush 0x8021
    VMStackPushConst 786
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06D4
    ActorCommandExec 6, HumilauCity_Movement_FaceBoard_VeteranM_3
    ActorCommandExec 251, HumilauCity_Movement_FaceBoard_Npc251_3
    VMSleep 16
    ActorCommandExec 255, HumilauCity_Movement_Marlon_Player_1
    VMJump L_06F0

L_06D4:
    ActorCommandExec 6, HumilauCity_Movement_FaceBoard_VeteranM_4
    ActorCommandExec 251, HumilauCity_Movement_FaceBoard_Npc251_4
    VMSleep 8
    ActorCommandExec 255, HumilauCity_Movement_Marlon_Player_1

L_06F0:
    ActorCommandWait
    ActorDelete 6
    ActorDelete 251
    VMSleep 16
    MedalGive 98
    FlagSet EVENT_FLAG_HUMILAU_CITY_HIDE_VETERAN_FACE_BOARD
    FlagSet EVENT_FLAG_DAILY_HUMILAU_CITY_FACE_BOARD

L_070A:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity_Sign_Town:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Humilau City\nCalm and Sparkling Seas"
    MessagePlaceSign HumilauCity_Text_HumilauCityCalmSparkling, 1
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity_Sign_MarineTube:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Marine Tube Ahead\nThe Walk-Through Aquarium"
    MessagePlaceSign HumilauCity_Text_MarineTubeAheadWalk, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity_Sign_Gym:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Humilau City Pokémon Gym\nGym Leader: Marlon[f000]븀\u0000\nMore Splash than the Sea"
    MessagePlaceSign HumilauCity_Text_HumilauCityPokemonGym, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

HumilauCity_Movement_Marlon_Player_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

HumilauCity_Movement_DnaSplicers_Player:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

HumilauCity_Movement_Marlon_Player_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

HumilauCity_Movement_DnaSplicers_Npc0:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

HumilauCity_Movement_FaceBoard_VeteranM_1:
    Move MOVEMENT_WALK_RIGHT_8F, 7
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

HumilauCity_Movement_FaceBoard_VeteranM_2:
    Move MOVEMENT_WALK_RIGHT_8F, 7
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 3
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

HumilauCity_Movement_FaceBoard_Npc251_1:
    Move MOVEMENT_WALK_RIGHT_8F, 7
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 3
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

HumilauCity_Movement_FaceBoard_Npc251_2:
    Move MOVEMENT_WALK_RIGHT_8F, 9
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

HumilauCity_Movement_FaceBoard_VeteranM_3:
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 7
    MoveEnd

HumilauCity_Movement_FaceBoard_VeteranM_4:
    Move MOVEMENT_WALK_LEFT_8F, 3
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 7
    MoveEnd

HumilauCity_Movement_FaceBoard_Npc251_3:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 3
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 7
    MoveEnd

HumilauCity_Movement_FaceBoard_Npc251_4:
    Move MOVEMENT_WALK_LEFT_8F, 9
    MoveEnd

HumilauCity_Npc_LadyClothes:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "This dress is comfy and easy\nto wear..."
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity_Text_DressComfyEasyWear, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity_Npc_GymLeaderFan:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh, are you taking on the Gym Leader?[f000]븁\u0000\nBut can you find ol' Marlon?\nHe does whatever he wants!"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity_Text_OhTakingGymLeader, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity_Npc_SwimmerWaves:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When I float between the waves\nlike this, I'm like a mermaid.[f000]븁\u0000\nNow that I think of it,\nthere was a tomboyish-mermaid[f000]븀\u0000\nGym Leader in Kanto."
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity_Text_WhenFloatBetweenWaves, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity_Npc_SwimmerSeasideCave:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Do you know about Seaside Cave?[f000]븁\u0000\nIf you use the HM Surf\nto go down Route 21,[f000]븀\u0000\nyou'll find the cave there.[f000]븁\u0000\nIf you go through it,\nyou'll reach Undella Town."
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity_Text_KnowAboutSeasideCave, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity_Npc_BlackBelt:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Controlling the ocean...nature...\nIt's not possible.[f000]븁\u0000\nPeople and Pokémon have to\nfigure out how to live with nature!"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity_Text_ControllingOceanNatureIts, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity_Npc_Backers:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hey, thanks to you,\nthe guest rooms are all full!"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity_Text_HeyThanksGuestRooms, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity_Npc_ArtistFunfest:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_FUNFEST_MISSION_ARTIST_HUMILAU_CITY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_090A
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Ahhhhhh!\nThe weather's great today, too![f000]븁\u0000\nI wonder how many days have passed\nsince I came here on my vacation.[f000]븁\u0000\nSpending every day in such abundance\nmakes my brain a little mushy.[f000]븁\u0000\nI wonder if there will be an event\nthat will stimulate me a little.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity_Text_AhhhhhhWeathersGreatToday, 0, 0
    MessageWindowCloseAll
    WordSetFunfestMission 0, 25, 0
    SEPlay SEQ_SE_FLD_133
    // "The Funfest Mission\n“[f000]ŀ\u0001\u0000\"[f000]븀\u0000\nhas been added to the Entralink!"
    SystemMessage HumilauCity_Text_FunfestMissionHasBeen_2, 0
    SEWait
    MessageWaitAdvance
    MessageWindowCloseAll
    // "Ahhhh...\nWas today Sunday?"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity_Text_AhhhhTodaySunday, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_FUNFEST_MISSION_ARTIST_HUMILAU_CITY
    VMJump L_091E

L_090A:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Ahhhh...\nWas today Sunday?"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity_Text_AhhhhTodaySunday, 0, 0
    LastKeyWait
    ActorMessageClose

L_091E:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
