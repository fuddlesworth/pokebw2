#include "asm/field_script.inc"
#include "text/script/virbank_city.h"

    ScriptEntry VirbankCity_Trigger_RoxieIntro
    ScriptEntry VirbankCity_Npc_Roughneck
    ScriptEntry VirbankCity_Npc_Worker
    ScriptEntry VirbankCity_Npc_Artist
    ScriptEntry VirbankCity_Npc_Backer
    ScriptEntry VirbankCity_Npc_BandMember
    ScriptEntry VirbankCity_Npc_StudioGuard
    ScriptEntry VirbankCity_Trigger_StudioGuard
    ScriptEntry VirbankCity_Trigger_Xtransceiver
    ScriptEntry VirbankCity_Trigger_PlasmaConfrontation
    ScriptEntry VirbankCity_Npc_RoxieHelp
    ScriptEntry VirbankCity_Npc_Rival
    ScriptEntry VirbankCity_Npc_PlasmaGrunt
    ScriptEntry VirbankCity_Init_Position
    ScriptEntry VirbankCity_Sign_City
    ScriptEntry VirbankCity_Sign_PokestarStudios
    ScriptEntry VirbankCity_Sign_Gym
    ScriptEntry VirbankCity_Npc_PokemonCry
    ScriptEntry VirbankCity_Npc_MedalBacker
    ScriptEntry VirbankCity_Npc_CGearBacker
    ScriptEntry VirbankCity_Npc_CGearBacker_2
    ScriptEntry VirbankCity_Npc_Youngster
    ScriptEntry VirbankCity_Trigger_RoxieMovie
    ScriptEntry VirbankCity_Init_NpcPosition
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0

VirbankCity_Init_NpcPosition:
    VMStackPush EVENT_WORK_VIRBANK_CITY_STORY_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C3
    ObjInitNPCGPosition 8, 3, 240, 0, 671
    ObjInitNPCGPosition 7, 3, 240, 0, 669
    ObjInitNPCGPosition 9, 2, 240, 0, 670
    ObjInitNPCGPosition 11, 2, 241, 0, 671
    ObjInitNPCGPosition 10, 2, 241, 0, 669
    VMJump L_00EE

L_00C3:
    VMStackPush EVENT_WORK_VIRBANK_CITY_STORY_STATE
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00EE
    ObjInitNPCGPosition 1, 3, 241, 0, 670
    ObjInitNPCGPosition 0, 2, 243, 0, 670

L_00EE:
    VMHalt

VirbankCity_Init_Position:
    VMStackPush EVENT_WORK_VIRBANK_CITY_STORY_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_013F
    ActorSetGPosition 8, 240, 0, 671, 3
    ActorSetGPosition 7, 240, 0, 669, 3
    ActorSetGPosition 9, 240, 0, 670, 2
    ActorSetGPosition 11, 241, 0, 671, 2
    ActorSetGPosition 10, 241, 0, 669, 2

L_013F:
    VMHalt

VirbankCity_Trigger_RoxieIntro:
    ActorsPauseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0xd28000, 0, 0x28b8000, 45
    EvCameraWait
    // "???: Roxie,\ndon't try to stop me![f000]븁\u0000\nI'm off to Pokéstar Studios\nto live up to my true potential![f000]븁\u0000\nMy dream is to be a ship captain\nand a movie star![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_RoxieDontTryStop, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, VirbankCity_Movement_RoxieIntro_Npc1_1
    ActorCommandWait
    // "Roxie: Get real!\nYou're a captain already, aren't you?[f000]븁\u0000\nIf that ship doesn't move,\nyou're going to cause lots of trouble![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_RoxieGetRealYoure, 1, 4, 0
    MessageWindowCloseAll
    ActorCommandExec 0, VirbankCity_Movement_RoxieIntro_Npc0_1
    ActorCommandWait
    // "Captain: Oh, dear daughter.[f000]븁\u0000\nYou split your time between your\nresponsibilities as a Gym Leader and[f000]븀\u0000\nwith your band, right?[f000]븀\u0000\nI can do that, too![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_CaptainOhDearDaughter, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, VirbankCity_Movement_RoxieIntro_Npc0_2
    ActorCommandWait
    ActorDelete 0
    // "Roxie: AAAAAAH![f000]븁\u0000\nYou dim-witted...dense...dumb...daft...\ndippy...dorky...doltish DOOFUS![f000]븁\u0000\nDoing double duty isn't the problem!\nYou're causing problems for people![f000]븁\u0000\nKeeping people from getting where\nthey're going because of sheer[f000]븀\u0000\nselfishness is unforgivable![f000]븁\u0000\nI've HAD it!\nI'm going to the Gym![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_RoxieAaaaaahDimWitted, 1, 4, 0
    MessageWindowCloseAll
    ActorCommandExec 1, VirbankCity_Movement_RoxieIntro_Npc1_2
    ActorCommandWait
    ActorDelete 1
    EvCameraMoveToDefault 45
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    WorkSetConst EVENT_WORK_VIRBANK_CITY_STORY_STATE, 2
    FlagSet EVENT_FLAG_VIRBANK_CITY_HIDE_ROXIE_PASSERBYS
    FlagSet EVENT_FLAG_ARRIVED_VIRBANK_CITY
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

VirbankCity_Movement_RoxieIntro_Npc0_2:
    Move MOVEMENT_WALK_RIGHT_8F, 5
    Move MOVEMENT_WALK_UP_8F, 10
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_4F, 4
    MoveEnd

VirbankCity_Movement_RoxieIntro_Npc1_2:
    Move MOVEMENT_WALK_DOWN_8F, 8
    MoveEnd

VirbankCity_Movement_StudioGuard_Player_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

VirbankCity_Movement_RoxieMovie_Npc0_2:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

VirbankCity_Movement_RoxieIntro_Npc1_1:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

VirbankCity_Movement_PlasmaConfrontation_TeamPlasmaGruntM:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

VirbankCity_Movement_StudioGuard_Npc6_6:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0

VirbankCity_Movement_PlasmaGrunt_Npc8_1:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

VirbankCity_Movement_PlasmaGrunt_Npc8_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

VirbankCity_Movement_PlasmaGrunt_Player_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

VirbankCity_Movement_RoxieIntro_Npc0_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

VirbankCity_Movement_StudioGuard_Player_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

VirbankCity_Movement_RoxieMovie_Npc1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

VirbankCity_Movement_RoxieMovie_Npc0_1:
    Move MOVEMENT_DASH_UP_6F, 1
    MoveEnd
    Move MOVEMENT_STAY_IDLE_8F, 1
    MoveEnd

VirbankCity_Npc_Roughneck:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_VIRBANK_CITY_TALKED_TO_ROUGHNECK
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02B3
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Roxie's poison is intense!\nIt stings, stings, and stiiiings![f000]븁\u0000\nBut, know what I did?\nI caught a Magnemite in the complex,[f000]븀\u0000\nand I was just fine!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity_Text_RoxiesPoisonIntenseStings_2, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_02EB

L_02B3:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Roxie's poison is intense!\nIt stings, stings, and stiiiings![f000]븁\u0000\nBut, know what I did?\nI caught a Magnemite in the complex,[f000]븀\u0000\nand I was just fine![f000]븁\u0000\nHere, I'll give you these,\nso go catch a Magnemite or something![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_RoxiesPoisonIntenseStings, 2, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 4
    WorkSet 0x8001, 5
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End_3)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_VIRBANK_CITY_TALKED_TO_ROUGHNECK

L_02EB:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity_Npc_Worker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If I didn't have Pokémon, all of the work\nat the complex would make me a wreck!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity_Text_IfDidntHavePokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity_Npc_Artist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Kid!\nDo you know about the Battle Box?[f000]븁\u0000\nIt's a convenient feature you can use\non the PCs at the Pokémon Center."
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity_Text_KidKnowAboutBattle, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity_Npc_Backer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "This Watchog has been with me\nsince I was born![f000]븁\u0000\nIts Keen Eye Ability\nhas helped me so many times!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity_Text_WatchogHasBeenSince, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity_Npc_BandMember:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Roxie's band![f000]븁\u0000\nIt's getting hard to buy\ntickets to their shows lately! ♪[f000]븁\u0000\nMaybe they'll go on a world\ntour soon!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity_Text_RoxiesBandItsGetting, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity_Npc_StudioGuard:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Past here is the charming wonderland--\nPokéstar Studios![f000]븁\u0000\nIt's a movie studio, but right\nnow auditions are in progress...[f000]븁\u0000\nThey're having a look at the captain's\nacting. No unauthorized people allowed!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity_Text_PastHereCharmingWonderland, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity_Trigger_StudioGuard:
    ActorsPauseAll
    PlayerGetGPosition 0x8020, 0x8021
    WorkCmpConst 0x8020, 215
    VMJumpIf CMP_EQ, L_0396
    VMJump L_03AE

L_0396:
    ActorCommandExec 6, VirbankCity_Movement_StudioGuard_Npc6_1
    ActorCommandWait
    ActorCommandExec 255, VirbankCity_Movement_StudioGuard_Player_1
    VMJump L_042F

L_03AE:
    WorkCmpConst 0x8020, 216
    VMJumpIf CMP_EQ, L_03C1
    VMJump L_03D9

L_03C1:
    ActorCommandExec 6, VirbankCity_Movement_StudioGuard_Npc6_2
    ActorCommandWait
    ActorCommandExec 255, VirbankCity_Movement_StudioGuard_Player_1
    VMJump L_042F

L_03D9:
    WorkCmpConst 0x8020, 218
    VMJumpIf CMP_EQ, L_03EC
    VMJump L_0404

L_03EC:
    ActorCommandExec 6, VirbankCity_Movement_StudioGuard_Npc6_3
    ActorCommandWait
    ActorCommandExec 255, VirbankCity_Movement_RoxieIntro_Npc0_1
    VMJump L_042F

L_0404:
    WorkCmpConst 0x8020, 219
    VMJumpIf CMP_EQ, L_0417
    VMJump L_042F

L_0417:
    ActorCommandExec 6, VirbankCity_Movement_StudioGuard_Npc6_4
    ActorCommandWait
    ActorCommandExec 255, VirbankCity_Movement_RoxieIntro_Npc0_1
    VMJump L_042F

L_042F:
    ActorCommandWait
    // "Past here is the charming wonderland--\nPokéstar Studios![f000]븁\u0000\nIt's a movie studio, but right\nnow auditions are in progress...[f000]븁\u0000\nThey're having a look at the captain's\nacting. No unauthorized people allowed![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_PastHereCharmingWonderland_2, 6, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 255, VirbankCity_Movement_StudioGuard_Player_2
    ActorCommandWait
    WorkCmpConst 0x8020, 215
    VMJumpIf CMP_EQ, L_045C
    VMJump L_046A

L_045C:
    ActorCommandExec 6, VirbankCity_Movement_StudioGuard_Npc6_5
    VMJump L_04B9

L_046A:
    WorkCmpConst 0x8020, 216
    VMJumpIf CMP_EQ, L_048A
    WorkCmpConst 0x8020, 218
    VMJumpIf CMP_EQ, L_048A
    VMJump L_0498

L_048A:
    ActorCommandExec 6, VirbankCity_Movement_StudioGuard_Npc6_6
    VMJump L_04B9

L_0498:
    WorkCmpConst 0x8020, 219
    VMJumpIf CMP_EQ, L_04AB
    VMJump L_04B9

L_04AB:
    ActorCommandExec 6, VirbankCity_Movement_StudioGuard_Npc6_7
    VMJump L_04B9

L_04B9:
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

VirbankCity_Movement_StudioGuard_Npc6_1:
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

VirbankCity_Movement_StudioGuard_Npc6_2:
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

VirbankCity_Movement_StudioGuard_Npc6_3:
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

VirbankCity_Movement_StudioGuard_Npc6_4:
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

VirbankCity_Movement_StudioGuard_Npc6_5:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

VirbankCity_Movement_StudioGuard_Npc6_7:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

VirbankCity_Trigger_Xtransceiver:
    ActorsPauseAll
    MEPlay SEQ_ME_CALL
    // "The Xtransceiver is ringing!"
    SystemMessage VirbankCity_Text_XtransceiverRinging, 2
    MEWait
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000 picked up the\nXtransceiver![f000]븁\u0000"
    SystemMessage VirbankCity_Text_PickedUpXtransceiver, 2
    MessageWindowCloseAll
    FadeOutBlackQ
    FadeWait
    CallXTransceiver 1, 0
    FadeInBlackQ
    FadeWait
    WorkSetConst EVENT_WORK_VIRBANK_CITY_STORY_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity_Trigger_PlasmaConfrontation:
    ActorsPauseAll
    VMCall L_0555
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0555:
    BGMPlay SEQ_BGM_E_PLASMA
    // "Roxie: So, are you guys\nTeam Plasma, then?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_RoxieGuysTeamPlasma, 7, 0, 0
    MessageWindowCloseAll
    // "That's right!\nWe're Team Plasma![f000]븁\u0000\nTwo years ago...\nWe were betrayed by the man[f000]븀\u0000\nwe respected as our king and hero![f000]븁\u0000\nSo our conquest of the Unova region\nended in failure![f000]븁\u0000\nHowever! We'll never give up!\nWe will persevere![f000]븁\u0000\nWe already have another\nplan in motion.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_ThatsRightWereTeam, 9, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 8, VirbankCity_Movement_RoxieIntro_Npc1_1
    ActorCommandWait
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Shut it![f000]븁\u0000\nYou guys are the worst.\nYou talk about saving Pokémon,[f000]븀\u0000\nbut you're just Pokémon thieves![f000]븀\u0000\nDon't think I'll ever forgive you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_ShutGuysWorstTalk, 8, 0, 0
    MessageWindowCloseAll
    // "Team Plasma: In the ranch,\nwe got chased by Lillipup...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_TeamPlasmaRanchWe, 11, 0, 0
    MessageWindowCloseAll
    // "Team Plasma: And now we're getting\ninvolved in trouble. This kinda stinks.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_TeamPlasmaNowWere, 10, 0, 0
    MessageWindowCloseAll
    // "Team Plasma: Well, it's OK, isn't it?\nIf we steal their Pokémon...[f000]븁\u0000\nOK, kiddos, when you're\nready, give it your best shot![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_TeamPlasmaWellIts, 9, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 9, VirbankCity_Movement_PlasmaConfrontation_TeamPlasmaGruntM
    VMSleep 8
    ActorCommandExec 11, VirbankCity_Movement_PlasmaConfrontation_TeamPlasmaGruntM
    ActorCommandExec 10, VirbankCity_Movement_PlasmaConfrontation_TeamPlasmaGruntM
    ActorCommandWait
    VMSleep 20
    ActorCommandExec 8, VirbankCity_Movement_RoxieIntro_Npc1_1
    ActorCommandExec 7, VirbankCity_Movement_RoxieIntro_Npc1_1
    ActorCommandWait
    ActorCommandExec 8, VirbankCity_Movement_PlasmaConfrontation_Npc8
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: I'll crush you\nand your new plans![f000]븁\u0000\nI can never forgive Team Plasma![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_IllCrushNewPlans, 8, 0, 0
    MessageWindowCloseAll
    BGMChangeMap
    WorkSetConst EVENT_WORK_VIRBANK_CITY_STORY_STATE, 5
    VMReturn

VirbankCity_Npc_RoxieHelp:
    ActorsPauseAll
    VMStackPush EVENT_WORK_VIRBANK_CITY_STORY_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_064C
    WordSetPlayerName 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Roxie: [f000]Ā\u0001\u0000!\nHelp out!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity_Text_RoxieHelpOut, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 7, VirbankCity_Movement_StudioGuard_Player_1
    ActorCommandWait
    VMJump L_0666

L_064C:
    SEPlay SEQ_SE_MESSAGE
    ActorWalkRoute 255, 239, 670, 0, 8, 1
    ActorCommandWait
    VMCall L_0555

L_0666:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity_Npc_Rival:
    ActorsPauseAll
    VMStackPush EVENT_WORK_VIRBANK_CITY_STORY_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_069F
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    SEPlay SEQ_SE_MESSAGE
    // "[f000]Ā\u0001\u0001: Dirty Pokémon thieves..."
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity_Text_DirtyPokemonThieves, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    VMJump L_0703

L_069F:
    SEPlay SEQ_SE_MESSAGE
    WorkSetConst 0x8022, 0
    PlayerGetDirection 0x8022
    WorkCmpConst 0x8022, 3
    VMJumpIf CMP_EQ, L_06C0
    VMJump L_06D4

L_06C0:
    ActorWalkRoute 255, 239, 670, 0, 8, 1
    VMJump L_06FB

L_06D4:
    WorkCmpConst 0x8022, 1
    VMJumpIf CMP_EQ, L_06E7
    VMJump L_06FB

L_06E7:
    ActorWalkRoute 255, 239, 670, 0, 8, 0
    VMJump L_06FB

L_06FB:
    ActorCommandWait
    VMCall L_0555

L_0703:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity_Npc_PlasmaGrunt:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: What?\nThink you can beat me?"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity_Text_TeamPlasmaWhatThink, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_091B
    TrainerBGMPlayPush TRAINER_TEAM_PLASMA_GRUNT_47
    // "Ha ha! Your Pokémon will be\nhelping us take over the world[f000]븀\u0000\nin a few seconds![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity_Text_HaHaPokemonWill, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_TEAM_PLASMA_GRUNT_44, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0769
    CallTrainerBattleEnd
    VMJump L_076B

L_0769:
    CallTrainerLose

L_076B:
    ActorCommandExec 8, VirbankCity_Movement_PlasmaGrunt_Npc8_1
    ActorCommandExec 7, VirbankCity_Movement_PlasmaGrunt_Npc8_1
    ActorCommandWait
    ActorCommandExec 9, VirbankCity_Movement_PlasmaGrunt_TeamPlasmaGruntM_1
    VMSleep 8
    ActorCommandExec 11, VirbankCity_Movement_PlasmaGrunt_TeamPlasmaGruntM_1
    ActorCommandExec 10, VirbankCity_Movement_PlasmaGrunt_TeamPlasmaGruntM_1
    ActorCommandWait
    // "Team Plasma: I can't believe\nkids like these caught us off guard![f000]븁\u0000\nTch... Let's run![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity_Text_TeamPlasmaCantBelieve, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 9, VirbankCity_Movement_PlasmaGrunt_TeamPlasmaGruntM_2
    ActorCommandWait
    ActorCommandExec 9, VirbankCity_Movement_PlasmaGrunt_TeamPlasmaGruntM_3
    ActorCommandExec 255, VirbankCity_Movement_PlasmaGrunt_Player_1
    ActorCommandWait
    ActorWalkRoute 9, 228, 670, 1, 4, 0
    ActorWalkRoute 10, 228, 670, 1, 4, 1
    VMSleep 4
    ActorWalkRoute 11, 228, 670, 1, 4, 1
    VMSleep 16
    ActorCommandExec 255, VirbankCity_Movement_RoxieIntro_Npc0_1
    ActorCommandExec 7, VirbankCity_Movement_RoxieIntro_Npc0_1
    ActorCommandExec 8, VirbankCity_Movement_RoxieIntro_Npc0_1
    ActorCommandWait
    ActorDelete 9
    ActorDelete 10
    ActorDelete 11
    ActorCommandExec 8, VirbankCity_Movement_PlasmaConfrontation_TeamPlasmaGruntM
    ActorCommandWait
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Tsk!\nWhat a bunch of creeps![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_TskWhatBunchCreeps, 8, 0, 0
    MessageWindowCloseAll
    // "Roxie: Split up! You,\ngo check Route 20![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_RoxieSplitUpGo, 7, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 7, VirbankCity_Movement_PlasmaGrunt_Npc7
    ActorCommandWait
    ActorWalkRoute 7, 237, 669, 0, 8, 1
    ActorCommandWait
    // "If I'd lost, my precious\nPokémon would've been taken![f000]븁\u0000\nThanks, you two![f000]븁\u0000\nUse this![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_IfIdLostPrecious, 7, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 420
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    ActorWalkRoute 7, 228, 669, 0, 4, 0
    ActorCommandWait
    ActorDelete 7
    ActorWalkRoute 8, 238, 670, 0, 8, 1
    ActorCommandWait
    ActorCommandExec 8, VirbankCity_Movement_PlasmaGrunt_Npc8_2
    VMSleep 8
    ActorCommandExec 255, VirbankCity_Movement_PlasmaGrunt_Player_2
    ActorCommandWait
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: That's...\na Hidden Machine, right?[f000]븀\u0000\nIt's Cut![f000]븁\u0000\nPokémon that know Cut\ncan use it even when they're not[f000]븀\u0000\nin battle to cut down small trees![f000]븁\u0000\nOh! But more importantly,\nlet's go after Team Plasma![f000]븁\u0000\nC’mon! We’re splitting up\nand searching Route 20![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_ThatsHiddenMachineRight, 8, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 8, 228, 670, 0, 4, 0
    VMSleep 8
    ActorCommandExec 255, VirbankCity_Movement_RoxieIntro_Npc0_1
    ActorCommandWait
    ActorDelete 8
    SEWait
    WorkSetConst EVENT_WORK_VIRBANK_CITY_STORY_STATE, 6
    FlagSet EVENT_FLAG_VIRBANK_CITY_HIDE_ROXIE_HELP_SCENE_NPCS
    FlagReset EVENT_FLAG_ROUTE_20_HIDE_CHEREN
    FlagReset EVENT_FLAG_ROUTE_20_HIDE_PLASMA_GRUNT
    FlagSet EVENT_FLAG_0x09fe
    WorkSetConst EVENT_WORK_ROUTE_20_CHEREN_HIKER_STATE, 5
    VMJump L_0929

L_091B:
    // "That's right!\nDon't try opposing us!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity_Text_ThatsRightDontTry, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0929:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

VirbankCity_Movement_PlasmaGrunt_Npc7:
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_WALK_LEFT_4F, 5
    Move MOVEMENT_WALK_LEFT_16F, 1
    Move MOVEMENT_WAIT_16F, 2
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 3
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 8
    MoveEnd
    Move MOVEMENT_WALK_DOWN_3F, 2
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    VMStackDiv
    VMSleep 12
    VMHalt
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

VirbankCity_Movement_PlasmaConfrontation_Npc8:
    Move MOVEMENT_STAY_WALK_32F_40F, 1
    MoveEnd

VirbankCity_Movement_PlasmaGrunt_Player_1:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_UP_4F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

VirbankCity_Movement_PlasmaGrunt_TeamPlasmaGruntM_1:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_16F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

VirbankCity_Movement_PlasmaGrunt_TeamPlasmaGruntM_2:
    Move MOVEMENT_STAY_WALK_LEFT_4F, 4
    Move MOVEMENT_WALK_LEFT_4F, 1
    MoveEnd

VirbankCity_Movement_PlasmaGrunt_TeamPlasmaGruntM_3:
    Move MOVEMENT_WALK_LEFT_4F, 2
    MoveEnd

VirbankCity_Sign_City:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "This is Virbank City!\nCity of falling fog and rising stars!"
    MessagePlaceSign VirbankCity_Text_VirbankCityCityFalling, 1
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity_Sign_PokestarStudios:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Pokéstar Studios Ahead\nBringing a new golden age of cinema!"
    MessagePlaceSign VirbankCity_Text_PokestarStudiosAheadBringing, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity_Sign_Gym:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Virbank City Pokémon Gym\nLeader: Roxie[f000]븀\u0000\nPoison days, poison on the stage!"
    MessagePlaceSign VirbankCity_Text_VirbankCityPokemonGym, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 505, 0
    // "Hoooog!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity_Text_Hoooog, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity_Npc_MedalBacker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My Medal's really pretty, isn't it?![f000]븁\u0000\nIf you solve the Hint Medal riddles,\nyou can collect more and more of them!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity_Text_MedalsReallyPrettyIsnt, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity_Npc_CGearBacker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "First, turn the C-Gear's power on![f000]븁\u0000\nThen tap [f000][ff00]\u0001\u0001CONNECTED[f000][ff00]\u0001\u0000\nin the center of the C-Gear screen[f000]븀\u0000\nto check the Tag Log!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity_Text_FirstTurnCGears, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity_Npc_CGearBacker_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "First, turn the C-Gear's power on![f000]븁\u0000\nThen tap [f000][ff00]\u0001\u0001WIRELESS[f000][ff00]\u0001\u0000.\nFinally, tap [f000][ff00]\u0001\u0001ENTRALINK[f000][ff00]\u0001\u0000![f000]븀\u0000\nIf you have some time, give it a try![f000]븀\u0000\nIt's amazing!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity_Text_FirstTurnCGears_2, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity_Npc_Youngster:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "One, two, three, four, five, six![f000]븁\u0000\nThe number of Poké Balls\nyou can put in your belt is six.[f000]븀\u0000\nSo you can take six Pokémon with you!"
    ParentActorMessage MSGFILE_SCRIPT, VirbankCity_Text_OneTwoThreeFour, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VirbankCity_Trigger_RoxieMovie:
    ActorsPauseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0xf18000, 0, 0x29e8000, 20
    EvCameraWait
    // "Roxie: I thought your movie\nwas pretty good.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_RoxieThoughtMoviePretty, 1, 4, 0
    MessageWindowCloseAll
    ActorCommandExec 0, VirbankCity_Movement_RoxieMovie_Npc0_1
    ActorCommandWait
    // "Pop Roxie: So you saw it...[f000]븁\u0000\nThat movie was...[f000]븁\u0000\nNo, it wasn't the movie. It was me.\nI was so excited that I didn't really[f000]븀\u0000\nbecome Riolu-Man![f000]븁\u0000\nActing like that won't\nthrill or excite anyone...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_PopRoxieSawMovie, 0, 6, 0
    MessageWindowCloseAll
    // "Roxie: C'mon!\nDon't get down![f000]븁\u0000\nYou can keep trying while\nyou continue on as captain![f000]븁\u0000\nAs long as you don't cause anyone\ntrouble, I won't get mad.[f000]븁\u0000\nI don't know how the Pokéstar Studios\npeople feel about that, though![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_RoxieCmonDontGet, 1, 4, 0
    MessageWindowCloseAll
    ActorCommandExec 1, VirbankCity_Movement_RoxieIntro_Npc0_1
    ActorCommandWait
    ActorCommandExec 1, VirbankCity_Movement_RoxieMovie_Npc1
    ActorCommandWait
    PlayerGetGPosition 0x8020, 0x8021
    WorkCmpConst 0x8021, 669
    VMJumpIf CMP_EQ, L_0B37
    VMJump L_0B43

L_0B37:
    WorkSetConst 0x8021, 670
    VMJump L_0B81

L_0B43:
    WorkCmpConst 0x8021, 670
    VMJumpIf CMP_EQ, L_0B56
    VMJump L_0B62

L_0B56:
    WorkSetConst 0x8020, 240
    VMJump L_0B81

L_0B62:
    WorkCmpConst 0x8021, 671
    VMJumpIf CMP_EQ, L_0B75
    VMJump L_0B81

L_0B75:
    WorkSetConst 0x8021, 670
    VMJump L_0B81

L_0B81:
    ActorWalkRoute 1, 0x8020, 0x8021, 1, 8, 1
    ActorCommandWait
    PlayerGetGPosition 0x8020, 0x8021
    WorkCmpConst 0x8021, 669
    VMJumpIf CMP_EQ, L_0BAA
    VMJump L_0BC6

L_0BAA:
    ActorCommandExec 1, VirbankCity_Movement_PlasmaGrunt_Npc8_2
    VMSleep 8
    ActorCommandExec 255, VirbankCity_Movement_PlasmaGrunt_Player_2
    ActorCommandWait
    VMJump L_0C0E

L_0BC6:
    WorkCmpConst 0x8021, 670
    VMJumpIf CMP_EQ, L_0BD9
    VMJump L_0BDF

L_0BD9:
    VMJump L_0C0E

L_0BDF:
    WorkCmpConst 0x8021, 671
    VMJumpIf CMP_EQ, L_0BF2
    VMJump L_0C0E

L_0BF2:
    ActorCommandExec 1, VirbankCity_Movement_PlasmaGrunt_Player_2
    VMSleep 8
    ActorCommandExec 255, VirbankCity_Movement_PlasmaGrunt_Npc8_2
    ActorCommandWait
    VMJump L_0C0E

L_0C0E:
    WordSetLoadRivalName 1
    // "Oh...\nDid you hear us?[f000]븁\u0000\nWell, it looks like everyone\nfrom Team Plasma got away...[f000]븁\u0000\nI don't feel really good about it,\nbut at least they're gone.[f000]븁\u0000\nOh! There was a lot of ruckus, but\nyou can sail to Castelia City now![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_OhDidHearUs, 1, 0, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8020, 0x8021
    WorkCmpConst 0x8021, 669
    VMJumpIf CMP_EQ, L_0C38
    VMJump L_0C44

L_0C38:
    WorkSetConst 0x8021, 670
    VMJump L_0C82

L_0C44:
    WorkCmpConst 0x8021, 670
    VMJumpIf CMP_EQ, L_0C57
    VMJump L_0C63

L_0C57:
    WorkSetConst 0x8021, 669
    VMJump L_0C82

L_0C63:
    WorkCmpConst 0x8021, 671
    VMJumpIf CMP_EQ, L_0C76
    VMJump L_0C82

L_0C76:
    WorkSetConst 0x8021, 670
    VMJump L_0C82

L_0C82:
    ActorWalkRoute 1, 228, 0x8021, 1, 8, 1
    VMSleep 12
    ActorCommandExec 255, VirbankCity_Movement_RoxieIntro_Npc0_1
    ActorCommandWait
    ActorDelete 1
    // "Pop Roxie: OK! I guess\nI'll do my best as a captain![f000]븁\u0000\nI'll excite and thrill everyone\nby barreling through rough waves![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VirbankCity_Text_PopRoxieOkGuess, 0, 6, 0
    MessageWindowCloseAll
    ActorCommandExec 255, VirbankCity_Movement_StudioGuard_Player_1
    ActorWalkRoute 0, 242, 669, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 0, VirbankCity_Movement_RoxieMovie_Npc0_2
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 0
    SEWait
    EvCameraMoveToDefault 20
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    FlagSet EVENT_FLAG_VIRBANK_CITY_HIDE_ROXIE_PASSERBYS
    FlagReset EVENT_FLAG_VIRBANK_CITY_GYM_2_HIDE_ROXIE
    WorkSetConst EVENT_WORK_VIRBANK_CITY_STORY_STATE, 8
    FlagReset EVENT_FLAG_VIRBANK_CITY_5_HIDE_RIVAL_FERRY
    FlagReset EVENT_FLAG_VIRBANK_CITY_5_HIDE_FERRY_ATTENDANT
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
