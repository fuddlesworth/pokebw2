#include "asm/field_script.inc"
#include "text/script/global_black_tower.h"

// Script plugin 9, from the zones that start its scripts

    ScriptEntry BlackTower_Global_CreateWalls
    ScriptEntry BlackTower_Global_ChangeRoom1
    ScriptEntry BlackTower_Global_ChangeRoom2
    ScriptEntry BlackTower_Global_ChangeRoom3
    ScriptEntry BlackTower_Global_ChangeRoom4
    ScriptEntry BlackTower_Global_Receptionist
    ScriptEntry BlackTower_Global_Elevator
    ScriptEntry BlackTower_Global_ElevatorGuide
    ScriptEntry BlackTower_Global_AreaSelect
    ScriptEntry BlackTower_Global_TrainerClash
    ScriptEntry BlackTower_Global_SpecialTrainer
    ScriptEntry BlackTower_Global_AreaTrainer
    ScriptEntry BlackTower_Global_WalkAwayDoor
    ScriptEntry BlackTower_Global_WalkAway
    ScriptEntry BlackTower_Global_WalkAway_2
    ScriptEntry BlackTower_Global_WalkAway_3
    ScriptEntry BlackTower_Global_WalkAway_4
    ScriptEntry BlackTower_Global_AreaComplete
    ScriptEntry BlackTower_Global_ChangeRoomReserve
    ScriptEntry BlackTower_Global_ChangeRoomReserve_2
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8028, 0
    WorkSetConst 0x8029, 0
    WorkSetConst 0x802a, 0
    WorkSetConst 0x802b, 0
    WorkSetConst 0x802c, 0
    WorkSetConst 0x802d, 0
    WorkSetConst 0x802e, 0
    WorkSetConst 0x802f, 0
    WorkSetConst 0x8030, 0
    WorkSetConst 0x8031, 0

BlackTower_Global_ChangeRoomReserve:
    ActorsPauseAll
    ChangeRoom 4, 8, 7
    VMCall L_2454
    RTReserveScript SCRIPT_ID(BlackTower_Global_ElevatorGuide)
    SEStop
    WorkSetConst EVENT_WORK_BLACK_TOWER_ROOM_CHANGE_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_00E0:
    ChangeRoom 4, 7, 7
    VMCall L_2454
    RTReserveScript SCRIPT_ID(BlackTower_Global_ElevatorGuide)
    SEStop
    VMReturn

BlackTower_Global_ChangeRoomReserve_2:
    ActorsPauseAll
    FadeEx 3, 16, 0, 2
    FadeExWait
    ChangeRoom 4, 8, 7
    VMCall L_2454
    RTReserveScript SCRIPT_ID(BlackTower_Global_ElevatorGuide)
    SEStop

BlackTower_Global_CreateWalls:
    CreateWalls
    VMHalt

BlackTower_Global_ChangeRoom1:
    ActorsPauseAll
    ActorCommandExec 255, BlackTower_Movement_ChangeRoom1_Player
    ActorCommandWait
    VMCall L_242D
    VMCall L_2611
    ChangeRoom 0, 8, 7
    VMCall L_247B
    FadeEx 3, 16, 0, 2
    FadeExWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackTower_Global_ChangeRoom2:
    ActorsPauseAll
    ActorCommandExec 255, BlackTower_Movement_ChangeRoom2_Player
    ActorCommandWait
    VMCall L_242D
    ChangeRoom 1, 8, 7
    VMCall L_247B
    FadeEx 3, 16, 0, 2
    FadeExWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackTower_Global_ChangeRoom3:
    ActorsPauseAll
    ActorCommandExec 255, BlackTower_Movement_ChangeRoom3_Player
    ActorCommandWait
    VMCall L_242D
    ChangeRoom 2, 8, 7
    VMCall L_247B
    FadeEx 3, 16, 0, 2
    FadeExWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackTower_Global_ChangeRoom4:
    ActorsPauseAll
    ActorCommandExec 255, BlackTower_Movement_ChangeRoom4_Player
    ActorCommandWait
    VMCall L_242D
    ChangeRoom 3, 8, 7
    VMCall L_247B
    FadeEx 3, 16, 0, 2
    FadeExWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackTower_Global_Elevator:
    ActorsPauseAll
    WorkSetConst 0x8032, 0
    WorkSetConst 0x8033, 0
    WorkSetConst 0x8034, 0
    WorkSetConst 0x8035, 0
    WorkSetConst 0x8036, 0
    GetVersion 0x8020
    EvCameraInit
    EvCameraUnbind
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0243
    EvCameraMoveTo 3672, 0, 0xed000, 0x68000, 0x20000, 0xfffe0000, 20
    VMJump L_025B

L_0243:
    EvCameraMoveTo 4056, 0, 0xed000, 0x68000, 0x10000, 0xfffed000, 20

L_025B:
    CallDoorEvent 0, 1
    ActorCommandExec 255, BlackTower_Movement_Elevator_Player_1
    ActorCommandWait
    CallDoorEvent 0, 0
    EvCameraWait
    // "Where would you like to go to?"
    SystemMessage GlobalBlackTower_Text_WhereWouldLikeGo, 2
    GetFloorInArea 0x8035
    GetArea 0x8021
    BlackTower_GetInfo 0, 0x8021, 0x8033
    BlackTower_GetInfo 1, 0x8021, 0x8034
    WorkAdd 0x8034, 0x8033
    WorkSetConst 0x8032, 0
    DebugPrint 0x8033
    DebugPrint 0x8034
    ListMenuAnchorTopRight 31, 1, 0, 1, 32815

L_02AE:
    VMStackPush 0x8033
    VMStackPush 0x8034
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_032E
    VMStackPush 0x8035
    VMStackPush 0x8032
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0316
    WorkGet 0x802d, 0x8033
    WorkAdd 0x802d, 1
    WordSetNumber 0, 0x802d, 2
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0308
    ListMenuAdd 134, 65535, 0x8033
    VMJump L_0310

L_0308:
    ListMenuAdd 135, 65535, 0x8033

L_0310:
    VMJump L_031C

L_0316:
    WorkGet 0x8036, 0x8033

L_031C:
    WorkAdd 0x8033, 1
    WorkAdd 0x8032, 1
    VMJump L_02AE

L_032E:
    ListMenuAdd 136, 65535, 240
    ListMenuAdd 137, 65535, 255
    ListMenuShow
    SystemMessageClose
    VMStackPush 0x802f
    VMStackPushConst 65534
    VMStackCmp CMP_NE
    VMStackPush 0x802f
    VMStackPushConst 255
    VMStackCmp CMP_NE
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0509
    VMStackPush 0x802f
    VMStackPushConst 240
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0457
    VMStackPush 0x802f
    VMStackPush 0x8036
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_03E6
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03C2
    EvCameraMoveTo 3672, 0, 0xed000, 0x68000, 0x9a120, 0xfffe0000, 40
    WorkSetConst EVENT_WORK_BLACK_TOWER_ELEVATOR_STATE, 1
    VMJump L_03E0

L_03C2:
    EvCameraMoveTo 4056, 0, 0xed000, 0x68000, 0xfff95ee0, 0xfffed000, 40
    WorkSetConst EVENT_WORK_BLACK_TOWER_ELEVATOR_STATE, 0

L_03E0:
    VMJump L_043B

L_03E6:
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_041D
    EvCameraMoveTo 3672, 0, 0xed000, 0x68000, 0xfffa5ee0, 0xfffe0000, 40
    WorkSetConst EVENT_WORK_BLACK_TOWER_ELEVATOR_STATE, 0
    VMJump L_043B

L_041D:
    EvCameraMoveTo 4056, 0, 0xed000, 0x68000, 0x8a120, 0xfffed000, 40
    WorkSetConst EVENT_WORK_BLACK_TOWER_ELEVATOR_STATE, 1

L_043B:
    VMCall L_2454
    RTReserveScript SCRIPT_ID(BlackTower_Global_AreaSelect)
    ChangeFloor 0x802f
    SEStop
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    VMJump L_0503

L_0457:
    // "If you return to the lobby, you will\nquit your challenge of this area.[f000]븁\u0000\nWould you like to return to the lobby?[f000]븁\u0000"
    SystemMessage GlobalBlackTower_Text_IfReturnLobbyWill, 2
    YesNoWindow 0x8010
    SystemMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04E3
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04A7
    EvCameraMoveTo 3672, 0, 0xed000, 0x68000, 0xfffa5ee0, 0xfffe0000, 40
    VMJump L_04BF

L_04A7:
    EvCameraMoveTo 4056, 0, 0xed000, 0x68000, 0x8a120, 0xfffed000, 40

L_04BF:
    VMCall L_2454
    ChangeRoom 4, 8, 7
    RTReserveScript SCRIPT_ID(BlackTower_Global_ElevatorGuide)
    SEStop
    WorkSetConst EVENT_WORK_BLACK_TOWER_ROOM_CHANGE_STATE, 1
    EvCameraRebind
    EvCameraEnd
    VMJump L_0503

L_04E3:
    CallDoorEvent 0, 1
    ActorCommandExec 255, BlackTower_Movement_Elevator_Player_2
    ActorCommandWait
    EvCameraMoveToDefault 20
    CallDoorEvent 0, 0
    EvCameraWait
    EvCameraRebind
    EvCameraEnd

L_0503:
    VMJump L_0529

L_0509:
    CallDoorEvent 0, 1
    ActorCommandExec 255, BlackTower_Movement_Elevator_Player_2
    ActorCommandWait
    EvCameraMoveToDefault 20
    CallDoorEvent 0, 0
    EvCameraWait
    EvCameraRebind
    EvCameraEnd

L_0529:
    WorkSetConst 0x8036, 0
    WorkSetConst 0x8035, 0
    WorkSetConst 0x8034, 0
    WorkSetConst 0x8033, 0
    WorkSetConst 0x8032, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackTower_Global_Receptionist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkSetConst 0x8010, 1

L_055B:
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0580
    WorkSetConst 0x8010, 0
    VMCall L_0586
    VMJump L_055B

L_0580:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0586:
    WorkSetConst 0x8037, 0
    WorkSetConst 0x8010, 0
    GetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05BB
    // "Welcome![f000]븁\u0000\nThis is Unova's Challenge--\nthe Black Tower![f000]븁\u0000\nPlease, let me know what you would\nlike to do."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_WelcomeUnovasChallengeBlack, 0x8011, 4, 0
    VMJump L_05C7

L_05BB:
    // "Hey! Welcome! Welcome![f000]븁\u0000\nThis is Unova's Challenge--\nthe White Treehollow![f000]븁\u0000\nWhat would you like to do today?"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_HeyWelcomeWelcomeUnovas, 0x8011, 4, 0

L_05C7:
    ListMenuAnchorTopRight 31, 1, 0, 1, 32823
    ListMenuAdd 131, 65535, 1
    ListMenuAdd 130, 65535, 0
    ListMenuAdd 132, 65535, 2
    ListMenuShow
    VMStackPush 0x8037
    VMStackPushConst 65534
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0718
    WorkCmpConst 0x8037, 0
    VMJumpIf CMP_EQ, L_0610
    VMJump L_0668

L_0610:
    WordSetPlayerName 0
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0644
    // "This facility was made to provide a\nplace where Trainers could come to[f000]븀\u0000\nfocus on training.[f000]븁\u0000\nInside, you will find many other\nTrainers who also came to this facility[f000]븀\u0000\nto challenge themselves.[f000]븁\u0000\nWhen you run into another Trainer,\nthey will surely challenge you to[f000]븀\u0000\na battle.[f000]븁\u0000\nDefeat all of the Trainers that block\nyour way to complete an area.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_FacilityMadeProvidePlace, 0x8011, 4, 0
    // "In order to complete an area, you must\nfind the Boss Trainer of the area and[f000]븀\u0000\ndefeat him or her in battle.[f000]븁\u0000\nBy defeating the Boss Trainer, you can\nadvance on to the next area.[f000]븁\u0000\nIf you'd like, you can simply battle with\nother Trainers to improve your skills.[f000]븁\u0000\nYou can also focus on finding the Boss\nTrainer to complete the area.[f000]븁\u0000\nSo how about it? Would you like to\nchallenge yourself and find out just[f000]븀\u0000\nhow strong you really are?[f000]븁\u0000\nA word of warning: once you enter the\nfacility, usage of items inside your[f000]븀\u0000\nBag is prohibited.[f000]븁\u0000\nWe thank you for your cooperation.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_OrderCompleteAreaMust, 0x8011, 4, 0
    VMJump L_065C

L_0644:
    // "This facility was made so that you\nTrainers can come and train to your[f000]븀\u0000\nheart's content.[f000]븁\u0000\nInside, you'll find lots of other\nTrainers who also came here to[f000]븀\u0000\nchallenge themselves.[f000]븁\u0000\nWhen you run into another Trainer,\nthey'll surely challenge you to a battle.[f000]븁\u0000\nDefeat all of the Trainers that are in\nyour way to complete an area.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_FacilityMadeTrainersCan, 0x8011, 4, 0
    // "If you want to complete an area, you've\ngot to find and defeat the Boss Trainer[f000]븀\u0000\nof that area.[f000]븁\u0000\nBy defeating the Boss Trainer, you can\nadvance on to the next area.[f000]븁\u0000\nIf you want, you can simply battle with\nother Trainers to improve your skills.[f000]븁\u0000\nYou can also focus on finding the Boss\nTrainer to complete the area.[f000]븁\u0000\nWell, what are you waiting for? Get in\nthere and test your strength![f000]븁\u0000\nThere's a ton of powerful\nTrainers inside![f000]븁\u0000\nOh yeah! Once you're inside, you can't\nuse any of the items in your Bag.[f000]븀\u0000\nDon't you forget it![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_IfWantCompleteArea, 0x8011, 4, 0

L_065C:
    WorkSetConst 0x8010, 1
    VMJump L_0712

L_0668:
    WorkCmpConst 0x8037, 1
    VMJumpIf CMP_EQ, L_067B
    VMJump L_06BE

L_067B:
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06A0
    // "Which area would you like to challenge?"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_WhichAreaWouldLike, 0x8011, 4, 0
    VMJump L_06AC

L_06A0:
    // "Which area do you want to challenge?"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_WhichAreaWantChallenge, 0x8011, 4, 0

L_06AC:
    VMCall L_075B
    WorkSetConst 0x8010, 0
    VMJump L_0712

L_06BE:
    WorkCmpConst 0x8037, 2
    VMJumpIf CMP_EQ, L_06D1
    VMJump L_0712

L_06D1:
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06F6
    // "Thank you. Please come again."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ThankPleaseComeAgain, 0x8011, 4, 0
    VMJump L_0702

L_06F6:
    // "You come back, now."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ComeBackNow, 0x8011, 4, 0

L_0702:
    LastKeyWait
    ActorMessageClose
    WorkSetConst 0x8010, 0
    VMJump L_0712

L_0712:
    VMJump L_0753

L_0718:
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_073D
    // "Thank you. Please come again."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ThankPleaseComeAgain, 0x8011, 4, 0
    VMJump L_0749

L_073D:
    // "You come back, now."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ComeBackNow, 0x8011, 4, 0

L_0749:
    LastKeyWait
    ActorMessageClose
    WorkSetConst 0x8010, 0

L_0753:
    WorkSetConst 0x8037, 0
    VMReturn

L_075B:
    WorkSetConst 0x8038, 0
    WorkSetConst 0x8039, 0
    WorkSetConst 0x803a, 0
    WorkSetConst 0x803b, 0
    GetVersion 0x8020
    KeyInfoGetMyCityProgress 0x803b
    VMStackPush 0x803b
    VMStackPushConst 9
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_0794
    WorkSetConst 0x803b, 9

L_0794:
    ListMenuAnchorTopRight 31, 1, 0, 1, 32802
    WorkSetConst 0x803a, 0

L_07A3:
    VMStackPush 0x803a
    VMStackPush 0x803b
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_07DD
    WorkGet 0x8039, 0x803a
    WorkAdd 0x8039, 1
    WordSetNumber 0, 0x8039, 2
    ListMenuAdd 139, 65535, 0x803a
    WorkAdd 0x803a, 1
    VMJump L_07A3

L_07DD:
    ListMenuAdd 137, 65535, 255
    ListMenuShow
    VMStackPush 0x8022
    VMStackPushConst 65534
    VMStackCmp CMP_NE
    VMStackPush 0x8022
    VMStackPushConst 255
    VMStackCmp CMP_NE
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0B76
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_082F
    // "Would you like to challenge this area?"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_WouldLikeChallengeArea, 0x8011, 4, 0
    VMJump L_083B

L_082F:
    // "Do you want to challenge this area?"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_WantChallengeArea, 0x8011, 4, 0

L_083B:
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0B37
    BroadcastGameBeacon 12, 0x8022, 0
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0877
    JoinAvenueRecordActivity 22
    VMJump L_087B

L_0877:
    JoinAvenueRecordActivity 32

L_087B:
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_08A0
    // "We will recover your Pokémon before\nyou begin your challenge."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_WeWillRecoverPokemon, 0x8011, 4, 0
    VMJump L_08AC

L_08A0:
    // "We'll recover your Pokémon before\nyou start your challenge."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_WellRecoverPokemonBefore, 0x8011, 4, 0

L_08AC:
    PokemonPartyRecoverAll
    MEPlay SEQ_SE_RECOVERY
    MEWait
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_08D9
    // "Are you all ready to go?\nGood luck to you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_AllReadyGoGood, 0x8011, 4, 0
    VMJump L_08E5

L_08D9:
    // "You look all ready to go!\nBest of luck in there![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_LookAllReadyGo, 0x8011, 4, 0

L_08E5:
    ActorMessageClose
    VMStackPush 0x8022
    VMStackPushConst 5
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0908
    ActorCommandExec 0x8011, BlackTower_Movement_Receptionist_Actor_1
    VMJump L_0910

L_0908:
    ActorCommandExec 0x8011, BlackTower_Movement_Receptionist_Actor_2

L_0910:
    ActorCommandWait
    EvCameraInit
    EvCameraUnbind
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0978
    VMStackPush 0x8022
    VMStackPushConst 5
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_095A
    EvCameraMoveTo 2776, 0, 0xed000, 0x78000, 0x22000, 0x17000, 40
    VMJump L_0972

L_095A:
    EvCameraMoveTo 2776, 0, 0xed000, 0xb8000, 0x22000, 0x17000, 40

L_0972:
    VMJump L_09C1

L_0978:
    VMStackPush 0x8022
    VMStackPushConst 5
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_09A9
    EvCameraMoveTo 3544, 0, 0xed000, 0x78000, 0x19000, 0x15000, 40
    VMJump L_09C1

L_09A9:
    EvCameraMoveTo 3544, 0, 0xed000, 0xb8000, 0x19000, 0x15000, 40

L_09C1:
    VMStackPush 0x8022
    VMStackPushConst 5
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_09E2
    ActorCommandExec 255, BlackTower_Movement_Receptionist_Player_1
    VMJump L_09EA

L_09E2:
    ActorCommandExec 255, BlackTower_Movement_Receptionist_Player_2

L_09EA:
    ActorCommandWait
    VMStackPush 0x8022
    VMStackPushConst 5
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0A0B
    CallDoorEvent 0, 1
    VMJump L_0A11

L_0A0B:
    CallDoorEvent 1, 1

L_0A11:
    ActorCommandExec 255, BlackTower_Movement_Elevator_Player_1
    ActorCommandWait
    EvCameraWait
    VMStackPush 0x8022
    VMStackPushConst 5
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0A3C
    CallDoorEvent 0, 0
    VMJump L_0A42

L_0A3C:
    CallDoorEvent 1, 0

L_0A42:
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0AB0
    VMStackPush 0x8022
    VMStackPushConst 5
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0A8C
    EvCameraMoveTo 2776, 0, 0xed000, 0x78000, 0x9c120, 0x17000, 40
    WorkSetConst EVENT_WORK_BLACK_TOWER_ELEVATOR_STATE, 1
    VMJump L_0AAA

L_0A8C:
    EvCameraMoveTo 2776, 0, 0xed000, 0xb8000, 0x9c120, 0x17000, 40
    WorkSetConst EVENT_WORK_BLACK_TOWER_ELEVATOR_STATE, 1

L_0AAA:
    VMJump L_0B05

L_0AB0:
    VMStackPush 0x8022
    VMStackPushConst 5
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0AE7
    EvCameraMoveTo 3544, 0, 0xed000, 0x78000, 0xfff9eee0, 0x15000, 40
    WorkSetConst EVENT_WORK_BLACK_TOWER_ELEVATOR_STATE, 0
    VMJump L_0B05

L_0AE7:
    EvCameraMoveTo 3544, 0, 0xed000, 0xb8000, 0xfff9eee0, 0x15000, 40
    WorkSetConst EVENT_WORK_BLACK_TOWER_ELEVATOR_STATE, 0

L_0B05:
    VMCall L_2454
    StartRun
    BlackTower_GetInfo 0, 0x8022, 0x8038
    ChangeFloor 0x8038
    SEStop
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    GetAreaValue EVENT_WORK_0x4020
    RTReserveScript SCRIPT_ID(BlackTower_Global_AreaSelect)
    WorkSetConst EVENT_WORK_BLACK_TOWER_ROOM_CHANGE_STATE, 0
    PedometerStart
    VMJump L_0B70

L_0B37:
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0B60
    // "Thank you. Please come again."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ThankPleaseComeAgain, 0x8011, 4, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0B70

L_0B60:
    // "You come back, now."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ComeBackNow, 0x8011, 4, 0
    LastKeyWait
    ActorMessageClose

L_0B70:
    VMJump L_0BAF

L_0B76:
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0B9F
    // "Thank you. Please come again."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ThankPleaseComeAgain, 0x8011, 4, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0BAF

L_0B9F:
    // "You come back, now."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ComeBackNow, 0x8011, 4, 0
    LastKeyWait
    ActorMessageClose

L_0BAF:
    WorkSetConst 0x803b, 0
    WorkSetConst 0x803a, 0
    WorkSetConst 0x8039, 0
    WorkSetConst 0x8038, 0
    VMReturn

BlackTower_Global_ElevatorGuide:
    ActorsPauseAll
    WorkSetConst 0x803c, 0
    WorkSetConst 0x803d, 0
    GetArea 0x8021
    GetVersion 0x8020
    GameGetVersion 0x802c
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0C02
    WorkSetConst 0x8023, 0
    VMJump L_0C08

L_0C02:
    WorkSetConst 0x8023, 0

L_0C08:
    VMCall L_2454
    EvCameraInit
    EvCameraUnbind
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0C74
    VMStackPush 0x8021
    VMStackPushConst 5
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0C56
    EvCameraMoveTo 2776, 0, 0xed000, 0x78000, 0x5f090, 0x17000, 1
    VMJump L_0C6E

L_0C56:
    EvCameraMoveTo 2776, 0, 0xed000, 0xb8000, 0x5f090, 0x17000, 1

L_0C6E:
    VMJump L_0CBD

L_0C74:
    VMStackPush 0x8021
    VMStackPushConst 5
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0CA5
    EvCameraMoveTo 3544, 0, 0xed000, 0x78000, 0xfffdbf70, 0x15000, 1
    VMJump L_0CBD

L_0CA5:
    EvCameraMoveTo 3544, 0, 0xed000, 0xb8000, 0xfffdbf70, 0x15000, 1

L_0CBD:
    EvCameraWait
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0D21
    VMStackPush 0x8021
    VMStackPushConst 5
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0D03
    EvCameraMoveTo 2776, 0, 0xed000, 0x78000, 0x22000, 0x17000, 25
    VMJump L_0D1B

L_0D03:
    EvCameraMoveTo 2776, 0, 0xed000, 0xb8000, 0x22000, 0x17000, 25

L_0D1B:
    VMJump L_0D6A

L_0D21:
    VMStackPush 0x8021
    VMStackPushConst 5
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0D52
    EvCameraMoveTo 3544, 0, 0xed000, 0x78000, 0x19000, 0x15000, 25
    VMJump L_0D6A

L_0D52:
    EvCameraMoveTo 3544, 0, 0xed000, 0xb8000, 0x19000, 0x15000, 25

L_0D6A:
    FadeEx 3, 16, 0, 2
    EvCameraWait
    SEStop
    VMCall L_26B6
    SEWait
    EvCameraWait
    FadeExWait
    EvCameraMoveToDefault 20
    VMStackPush 0x8021
    VMStackPushConst 5
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0DA7
    CallDoorEvent 0, 1
    VMJump L_0DAD

L_0DA7:
    CallDoorEvent 1, 1

L_0DAD:
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    ActorCommandExec 255, BlackTower_Movement_Elevator_Player_2
    ActorCommandWait
    VMStackPush 0x8021
    VMStackPushConst 5
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0DF8
    CallDoorEvent 0, 0
    ActorCommandExec 0x8023, BlackTower_Movement_Receptionist_Actor_1
    ActorCommandExec 255, BlackTower_Movement_ElevatorGuide_Player_1
    ActorCommandWait
    ActorCommandExec 0x8023, BlackTower_Movement_ElevatorGuide_Actor_1
    ActorCommandWait
    VMJump L_0E1A

L_0DF8:
    CallDoorEvent 1, 0
    ActorCommandExec 0x8023, BlackTower_Movement_Receptionist_Actor_2
    ActorCommandExec 255, BlackTower_Movement_ElevatorGuide_Player_2
    ActorCommandWait
    ActorCommandExec 0x8023, BlackTower_Movement_ElevatorGuide_Actor_2
    ActorCommandWait

L_0E1A:
    IsInChallenge 0x803d
    KeyInfoGetMyCityProgress 0x8024
    VMStackPush 0x803d
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1148
    WorkGet 0x8025, 0x8021
    BroadcastGameBeacon 13, 0x8025, 0
    VMCall L_2A32
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_GE
    VMStackPush 0x8025
    VMStackPushConst 4
    VMStackCmp CMP_LE
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0EC5
    PedometerGet 0x8010
    VMStackPush 0x8010
    VMStackPushConst 100
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_0E87
    MedalGive 158

L_0E87:
    BlackTower_GetInfo 3, 0, 0x8008
    BlackTower_GetInfo 4, 0, 0x8009
    VMStackPush 0x8009
    VMStackPushConst 3
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_0EAE
    MedalGive 156

L_0EAE:
    VMStackPush 0x8008
    VMStackPush 0x8009
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0EC5
    MedalGive 154

L_0EC5:
    VMStackPush 0x8025
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0EE4
    MedalDiscover 154
    MedalDiscover 156
    MedalDiscover 158

L_0EE4:
    VMStackPush 0x8025
    VMStackPushConst 9
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0F03
    MedalDiscover 155
    MedalDiscover 157
    MedalDiscover 159

L_0F03:
    VMStackPush 0x8025
    VMStackPushConst 5
    VMStackCmp CMP_GE
    VMStackPush 0x8025
    VMStackPushConst 9
    VMStackCmp CMP_LE
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0F7F
    PedometerGet 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1000
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_0F41
    MedalGive 159

L_0F41:
    BlackTower_GetInfo 3, 0, 0x8008
    BlackTower_GetInfo 4, 0, 0x8009
    VMStackPush 0x8009
    VMStackPushConst 5
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_0F68
    MedalGive 157

L_0F68:
    VMStackPush 0x8008
    VMStackPush 0x8009
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0F7F
    MedalGive 155

L_0F7F:
    VMStackPush 0x8021
    VMStackPush 0x8024
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1103
    WorkAdd 0x8024, 1
    SetProgress 0x8024
    EvCameraInit
    EvCameraUnbind
    VMStackPush 0x8021
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_10B1
    VMCall L_2214
    WordSetPlayerName 0
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_101D
    // "[f000]Ā\u0001\u0000! Excuse me![f000]븁\u0000\nWe keep this a secret from the general\npublic, but this facility contains some[f000]븀\u0000\nvery special areas.[f000]븁\u0000\nAreas 6 and beyond are these\nspecial areas![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ExcuseWeKeepSecret, 0x8023, 2, 0
    EvCameraMoveTo 9688, 0, 0xed000, 0xb5000, 0, 0x39000, 30
    // "Did you notice this elevator?[f000]븁\u0000\nRide this elevator if you want to\nchallenge Areas 6 and beyond.[f000]븁\u0000\nBut, be careful! Areas 6 and beyond\nare outside of our administration.[f000]븁\u0000\nWe don't actually know what kind of\nTrainers are in there...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_DidNoticeElevatorRide, 0x8023, 2, 0
    // "Furthermore, it's rumored that Areas 6\nand beyond contain more floors per[f000]븀\u0000\narea than the earlier areas.[f000]븁\u0000\nIf you can't find the Trainer you're\nlooking for, try a different floor.[f000]븁\u0000\nJust use the elevator to move between\nthe floors of an area.[f000]븁\u0000\nAnyway, if you're thinking about\nchallenging Areas 6 and beyond, make[f000]븀\u0000\nsure you've trained your Pokémon[f000]븀\u0000\nsufficiently and are fully prepared![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_FurthermoreItsRumoredAreas, 0x8023, 2, 0
    // "Thank you. Please come again."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ThankPleaseComeAgain, 0x8023, 4, 0
    VMJump L_1065

L_101D:
    // "Hey! [f000]Ā\u0001\u0000![f000]븁\u0000\nI'm letting you in on a secret here, but\nthis facility actually contains some very[f000]븀\u0000\nspecial areas.[f000]븁\u0000\nI'm talking about Areas 6 and beyond![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_HeyImLettingSecret, 0x8023, 2, 0
    EvCameraMoveTo 9688, 0, 0xed000, 0xb5000, 0, 0x39000, 30
    // "Did you ever wonder about this elevator?[f000]븁\u0000\nTake a ride on it if you want to\nchallenge Areas 6 and beyond.[f000]븁\u0000\nBut, be careful! Areas 6 and beyond\nare outside of our administration.[f000]븁\u0000\nWe don't actually know what kind of\nTrainers are in there...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_DidEverWonderAbout, 0x8023, 2, 0
    // "Furthermore, it's rumored that Areas 6\nand beyond contain more floors per[f000]븀\u0000\narea than the earlier areas.[f000]븁\u0000\nIf you can't find the Trainer you're\nlooking for, try a different floor.[f000]븁\u0000\nJust use the elevator to move between\nthe floors of an area.[f000]븁\u0000\nAnyway, if you're thinking about\nchallenging Areas 6 and beyond, make[f000]븀\u0000\nsure you've trained your Pokémon[f000]븀\u0000\nsufficiently and are fully prepared![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_FurthermoreItsRumoredAreas_2, 0x8023, 2, 0
    // "You come back, now."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ComeBackNow, 0x8023, 4, 0

L_1065:
    MessageWaitAdvance
    ActorMessageClose
    EvCameraWait
    CallMachineEvent
    EvCameraMoveToDefault 20
    EvCameraWait
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1090
    MedalGive 146
    VMJump L_1094

L_1090:
    MedalGive 148

L_1094:
    VMStackPush 0x802c
    VMStackPush 0x8020
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_10AB
    CallUnovaLinkKeyUnlock 2

L_10AB:
    VMJump L_10FD

L_10B1:
    VMStackPush 0x8021
    VMStackPushConst 9
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_10F1
    VMCall L_22F5
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_10E7
    MedalGive 147
    VMJump L_10EB

L_10E7:
    MedalGive 149

L_10EB:
    VMJump L_10FD

L_10F1:
    VMCall L_2214
    VMCall L_23C9

L_10FD:
    VMJump L_113E

L_1103:
    VMCall L_2214
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_112E
    // "Thank you. Please come again."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ThankPleaseComeAgain, 0x8023, 2, 0
    VMJump L_113A

L_112E:
    // "You come back, now."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ComeBackNow, 0x8023, 2, 0

L_113A:
    LastKeyWait
    ActorMessageClose

L_113E:
    EvCameraRebind
    EvCameraEnd
    VMJump L_121C

L_1148:
    WordSetPlayerName 0
    VMStackPush EVENT_WORK_BLACK_TOWER_ROOM_CHANGE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_11E7
    HasEarnedMoney 0x803c
    VMStackPush 0x803c
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_11B0
    TakeEarnedMoney 1
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_119E
    // "Excuse me, [f000]Ā\u0001\u0000.\nYou've decided to quit, then?[f000]븁\u0000\nI am quite sorry about this, but I'm\nafraid I have to take back the prize[f000]븀\u0000\nmoney you won during your challenge.[f000]븁\u0000\nThe total amount comes to $[f000]Ȇ\u0001\u0001.[f000]븁\u0000\nI wish you better luck next time!"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ExcuseYouveDecidedQuit, 0x8023, 4, 0
    VMJump L_11AA

L_119E:
    // "Hey! [f000]Ā\u0001\u0000!\nYou quit, eh?[f000]븁\u0000\nI'm sorry it's got to be like this, but\nI have to take back the prize money[f000]븀\u0000\nyou won during your challenge.[f000]븁\u0000\nThe total comes out to $[f000]Ȇ\u0001\u0001.[f000]븁\u0000\nBetter luck next time, huh?"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_HeyQuitEhIm, 0x8023, 4, 0

L_11AA:
    VMJump L_11E1

L_11B0:
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_11D5
    // "So, you've decided to quit, [f000]Ā\u0001\u0000?[f000]븁\u0000\nToo bad, but better luck next time!"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_YouveDecidedQuitToo, 0x8023, 4, 0
    VMJump L_11E1

L_11D5:
    // "[f000]Ā\u0001\u0000! You quit?[f000]븁\u0000\nToo bad, but better luck next time!"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_QuitTooBadBut, 0x8023, 4, 0

L_11E1:
    VMJump L_1218

L_11E7:
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_120C
    // "[f000]Ā\u0001\u0000! Excuse me!\nAre you OK?[f000]븁\u0000\nIt's too bad things didn't work out,\nbut better luck next time!"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ExcuseOkItsToo, 0x8023, 4, 0
    VMJump L_1218

L_120C:
    // "Hey! [f000]Ā\u0001\u0000!\nYou OK?[f000]븁\u0000\nIt's too bad things didn't work out,\nbut better luck next time!"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_HeyOkItsToo, 0x8023, 4, 0

L_1218:
    LastKeyWait
    ActorMessageClose

L_121C:
    SetInChallenge 0
    PedometerEnd
    PokemonPartyRecoverAll
    WorkSetConst 0x803d, 0
    WorkSetConst 0x803c, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackTower_Global_AreaSelect:
    ActorsPauseAll
    WorkSetConst 0x803e, 0
    WorkSetConst 0x803f, 0
    GetVersion 0x8020
    VMCall L_1E4C
    GetArea 0x8021
    BlackTower_GetInfo 0, 0x8021, 0x803f
    BlackTower_GetInfo 6, 0x8021, 0x803e
    EvCameraInit
    EvCameraUnbind
    VMStackPush EVENT_WORK_BLACK_TOWER_ELEVATOR_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_12C8
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_12AA
    EvCameraMoveTo 3672, 0, 0xed000, 0x68000, 0xfffe2f70, 0xfffe0000, 1
    VMJump L_12C2

L_12AA:
    EvCameraMoveTo 4056, 0, 0xed000, 0x68000, 0xfffd2f70, 0xfffed000, 1

L_12C2:
    VMJump L_1311

L_12C8:
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_12F9
    EvCameraMoveTo 3672, 0, 0xed000, 0x68000, 0x5d090, 0xfffe0000, 1
    VMJump L_1311

L_12F9:
    EvCameraMoveTo 4056, 0, 0xed000, 0x68000, 0x4d090, 0xfffed000, 1

L_1311:
    EvCameraWait
    FadeEx 3, 16, 0, 2
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_134E
    EvCameraMoveTo 3672, 0, 0xed000, 0x68000, 0x20000, 0xfffe0000, 20
    VMJump L_1366

L_134E:
    EvCameraMoveTo 4056, 0, 0xed000, 0x68000, 0x10000, 0xfffed000, 20

L_1366:
    EvCameraWait
    FadeExWait
    WorkGet 0x802d, 0x803f
    WorkAdd 0x802d, 0x803e
    WorkAdd 0x802d, 1
    WorkGet 0x802e, 0x8021
    WorkAdd 0x802e, 1
    WordSetNumber 0, 0x802e, 2
    WordSetNumber 1, 0x802d, 2
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_13B5
    // "[f000]봂\u0000Black Tower\n[f000]봂\u0000Area [f000]ȁ\u0001\u0000: [f000]ȁ\u0001\u0001F"
    SystemMessage GlobalBlackTower_Text_BlackTowerAreaF, 2
    VMJump L_13BB

L_13B5:
    // "[f000]봂\u0000White Treehollow\n[f000]봂\u0000Area [f000]ȁ\u0001\u0000: B[f000]ȁ\u0001\u0001"
    SystemMessage GlobalBlackTower_Text_WhiteTreehollowAreaB, 2

L_13BB:
    VMCall L_26B6
    SEWait
    SystemMessageClose
    EvCameraMoveToDefault 20
    CallDoorEvent 0, 1
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    ActorCommandExec 255, BlackTower_Movement_Elevator_Player_2
    ActorCommandWait
    CallDoorEvent 0, 0
    WorkSetConst 0x803f, 0
    WorkSetConst 0x803e, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackTower_Global_SpecialTrainer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkGet 0x8028, 0x8011
    GetTrainerId 0x8028, 0x8026
    GetTrainerClass 0x8026, 0x802b
    IsTrainerDefeated 0x8028, 0x8029
    IsTargetSlot 0x8028, 0x8030
    VMStackPush 0x8029
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_14BF
    TrainerClassBGMPlayPush 0x802b
    VMCall L_14EE
    CallBattleEvent
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_14B1
    CallTrainerBattleEnd
    SetTrainerDefeated 0x8028, 1
    RecordAdd 49, 1
    VMStackPush 0x8030
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1482
    VMCall L_158F
    ActorMessageClose
    VMCall L_2A2E

L_1482:
    GetNpcKind 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_14A5
    VMCall L_26DD
    VMJump L_14AB

L_14A5:
    VMCall L_2113

L_14AB:
    VMJump L_14B9

L_14B1:
    FieldOpenRestoreLCD
    VMCall L_00E0

L_14B9:
    VMJump L_14E8

L_14BF:
    GetNpcKind 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_14E2
    VMCall L_26DD
    VMJump L_14E8

L_14E2:
    VMCall L_2113

L_14E8:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_14EE:
    WorkSetConst 0x8040, 0
    KeyInfoGetMyCityProgress 0x8024
    GetArea 0x8021
    GetVersion 0x8020
    VMStackPush 0x8030
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_157D
    BlackTower_GetInfo 11, 0, 0x8040
    VMStackPush 0x8040
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1565
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1553
    // "Hey, newcomer. You finally made it.\nI've been waiting for you.[f000]븁\u0000\nYou know what you have to do to\nopen that gate, right?[f000]븁\u0000\nLet's get this started, then!\nI'll determine whether you have the[f000]븀\u0000\nstrength to face the Boss Trainer[f000]븀\u0000\nor not![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_HeyNewcomerFinallyMade, 0x8011, 0, 0
    VMJump L_155F

L_1553:
    // "Hey, newcomer. You finally made it.\nI've been waiting for you.[f000]븁\u0000\nYou know what you have to do to\nopen that gate, right?[f000]븁\u0000\nLet's get this started, then!\nI'll determine whether you have the[f000]븀\u0000\nstrength to face the Boss Trainer[f000]븀\u0000\nor not![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_HeyNewcomerFinallyMade_2, 0x8011, 0, 0

L_155F:
    VMJump L_1577

L_1565:
    GetNpcScriptByResult 1, 0x8031
    ActorMessage MSGFILE_SCRIPT, 0x8031, 0x8011, 0, 0

L_1577:
    VMJump L_1585

L_157D:
    TrainerSayMessage 0x8026, TRAINER_NONE, 0x8011

L_1585:
    ActorMessageClose
    WorkSetConst 0x8040, 0
    VMReturn

L_158F:
    WorkSetConst 0x8041, 0
    KeyInfoGetMyCityProgress 0x8024
    GetArea 0x8021
    GetVersion 0x8020
    BlackTower_GetInfo 11, 0, 0x8041
    VMStackPush 0x8041
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_15F3
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_15E1
    // "I lost! You're pretty good![f000]븁\u0000\nWith that kind of strength, you\nshould be OK![f000]븁\u0000\nI'll open the gate for you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_LostYourePrettyGood, 0x8011, 0, 0
    VMJump L_15ED

L_15E1:
    // "I lost...\nYou're pretty good, you know?[f000]븁\u0000\nWith that kind of strength, you\nshould be OK![f000]븁\u0000\nI'll open the gate for you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_LostYourePrettyGood_2, 0x8011, 0, 0

L_15ED:
    VMJump L_1605

L_15F3:
    GetNpcScriptByResult 0, 0x8031
    ActorMessage MSGFILE_SCRIPT, 0x8031, 0x8011, 0, 0

L_1605:
    WorkSetConst 0x8041, 0
    VMReturn

BlackTower_Global_TrainerClash:
    ActorsPauseAll
    TrainerEyeGetTrainerID 0, 0x8028
    GetTrainerId 0x8028, 0x8026
    GetTrainerClass 0x8026, 0x802b
    IsTrainerDefeated 0x8028, 0x8029
    IsTargetSlot 0x8028, 0x8030
    VMStackPush 0x8029
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_16D5
    TrainerClassBGMPlayPush 0x802b
    TrainerEyeEventInit 0
    TrainerEyeEventStart
    TrainerGetActorID 0, 0x8027
    VMCall L_14EE
    CallBattleEvent
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_16CD
    CallTrainerBattleEnd
    SetTrainerDefeated 0x8028, 1
    RecordAdd 49, 1
    VMStackPush 0x8030
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_169E
    VMCall L_158F
    ActorMessageClose
    VMCall L_2A2E

L_169E:
    GetNpcKind 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_16C1
    VMCall L_26DD
    VMJump L_16C7

L_16C1:
    VMCall L_2113

L_16C7:
    VMJump L_16D5

L_16CD:
    FieldOpenRestoreLCD
    VMCall L_00E0

L_16D5:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackTower_Global_AreaTrainer:
    ActorsPauseAll
    WorkSetConst 0x8042, 0
    WorkSetConst 0x8043, 0
    WorkSetConst 0x8044, 0
    WorkSetConst 0x8045, 0
    WorkSetConst 0x8046, 0
    WorkSetConst 0x8047, 0
    WorkSetConst 0x8048, 0
    GameGetVersion 0x802c
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    KeyInfoGetMyCityProgress 0x8024
    GetArea 0x8021
    GetVersion 0x8020
    GetAreaTrainerCode 0x8046
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_176B
    VMStackPush 0x8021
    VMStackPush 0x8024
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1759
    WorkSetConst 0x8044, 33
    WorkSetConst 0x8045, 66
    VMJump L_1765

L_1759:
    WorkSetConst 0x8044, 11
    WorkSetConst 0x8045, 55

L_1765:
    VMJump L_179C

L_176B:
    VMStackPush 0x8021
    VMStackPush 0x8024
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1790
    WorkSetConst 0x8044, 22
    WorkSetConst 0x8045, 77
    VMJump L_179C

L_1790:
    WorkSetConst 0x8044, 0
    WorkSetConst 0x8045, 44

L_179C:
    WorkAdd 0x8044, 0x8021
    WorkAdd 0x8045, 0x8021
    VMStackPush 0x8021
    VMStackPushConst 9
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_17DA
    VMStackPush 0x8020
    VMStackPush 0x802c
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_17DA
    WorkAdd 0x8044, 1
    WorkAdd 0x8045, 1

L_17DA:
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_17FF
    ActorMessage MSGFILE_SCRIPT, 0x8044, 0, 2, 0
    VMJump L_180B

L_17FF:
    ActorMessage MSGFILE_SCRIPT, 0x8044, 1, 2, 0

L_180B:
    ActorMessageClose
    CallTrainerBattle 0x8046, 0, 2
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1943
    CallTrainerBattleEnd
    RecordAdd 49, 1
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1859
    ActorMessage MSGFILE_SCRIPT, 0x8045, 0, 2, 0
    VMJump L_1865

L_1859:
    ActorMessage MSGFILE_SCRIPT, 0x8045, 1, 2, 0

L_1865:
    ActorMessageClose
    SetInChallenge 1
    PlayerGetGPosition 0x8047, 0x8048
    VMStackPush 0x8048
    VMStackPushConst 6
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_18BF
    ActorCommandExec 255, BlackTower_Movement_AreaTrainer_Player
    VMSleep 8
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_18B1
    ActorCommandExec 0, BlackTower_Movement_AreaTrainer_Npc0_1
    VMJump L_18B9

L_18B1:
    ActorCommandExec 1, BlackTower_Movement_AreaTrainer_Npc0_1

L_18B9:
    VMJump L_190D

L_18BF:
    VMStackPush 0x8048
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_190D
    ActorWalkRoute 255, 5, 8, 0, 8, 0
    VMSleep 8
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1905
    ActorCommandExec 0, BlackTower_Movement_AreaTrainer_Npc0_2
    VMJump L_190D

L_1905:
    ActorCommandExec 1, BlackTower_Movement_AreaTrainer_Npc0_2

L_190D:
    ActorCommandWait
    ActorWalkRoute 255, 6, 14, 0, 8, 0
    ActorCommandWait
    ActorCommandExec 255, BlackTower_Movement_ChangeRoom2_Player
    ActorCommandWait
    VMCall L_242D
    ChangeRoom 4, 8, 7
    RTReserveScript SCRIPT_ID(BlackTower_Global_ElevatorGuide)
    SEStop
    VMJump L_194B

L_1943:
    FieldOpenRestoreLCD
    VMCall L_00E0

L_194B:
    WorkSetConst 0x8048, 0
    WorkSetConst 0x8047, 0
    WorkSetConst 0x8046, 0
    WorkSetConst 0x8045, 0
    WorkSetConst 0x8044, 0
    WorkSetConst 0x8043, 0
    WorkSetConst 0x8042, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackTower_Global_WalkAway:
    ActorsPauseAll
    WorkSetConst 0x8049, 0
    GetVersion 0x8020
    GetArea 0x8021
    ActorCommandExec 255, BlackTower_Movement_WalkAway_Player_1
    ActorCommandWait
    ActorCommandExec 255, BlackTower_Movement_WalkAway_Player_2
    ActorCommandWait
    ActorCommandExec 251, BlackTower_Movement_WalkAway_Npc251
    ActorCommandWait
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_19DA
    WorkSetConst 0x8049, 140
    WorkAdd 0x8049, 0x8021
    ActorMessage MSGFILE_SCRIPT, 0x8049, 251, 2, 0
    VMJump L_19F2

L_19DA:
    WorkSetConst 0x8049, 146
    WorkAdd 0x8049, 0x8021
    ActorMessage MSGFILE_SCRIPT, 0x8049, 251, 2, 0

L_19F2:
    ActorMessageClose
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1A1B
    ActorWalkRoute 251, 6, 14, 4, 8, 1
    VMJump L_1A29

L_1A1B:
    ActorWalkRoute 251, 14, 7, 4, 8, 1

L_1A29:
    ActorCommandWait
    ActorDelete 251
    VMCall L_242D
    SEWait
    WorkSetConst 0x8049, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackTower_Global_WalkAwayDoor:
    ActorsPauseAll
    WorkSetConst 0x804a, 0
    GetVersion 0x8020
    GetArea 0x8021
    ActorCommandExec 255, BlackTower_Movement_WalkAway_Player_1
    ActorCommandWait
    ActorCommandExec 255, BlackTower_Movement_WalkAway_Player_2
    ActorCommandWait
    ActorCommandExec 251, BlackTower_Movement_WalkAway_Npc251
    ActorCommandWait
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1AA2
    WorkSetConst 0x804a, 140
    WorkAdd 0x804a, 0x8021
    ActorMessage MSGFILE_SCRIPT, 0x804a, 251, 2, 0
    VMJump L_1ABA

L_1AA2:
    WorkSetConst 0x804a, 146
    WorkAdd 0x804a, 0x8021
    ActorMessage MSGFILE_SCRIPT, 0x804a, 251, 2, 0

L_1ABA:
    ActorMessageClose
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1ADD
    ActorCommandExec 255, BlackTower_Movement_WalkAwayDoor_Player_1
    VMJump L_1AE5

L_1ADD:
    ActorCommandExec 255, BlackTower_Movement_WalkAwayDoor_Player_2

L_1AE5:
    ActorCommandWait
    ActorWalkRoute 251, 6, 2, 4, 8, 1
    ActorCommandWait
    CallDoorEvent 0, 1
    ActorCommandExec 251, BlackTower_Movement_WalkAwayDoor_Npc251
    ActorCommandWait
    CallDoorEvent 0, 0
    ActorDelete 251
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1B32
    ActorCommandExec 255, BlackTower_Movement_WalkAwayDoor_Player_3
    VMJump L_1B3A

L_1B32:
    ActorCommandExec 255, BlackTower_Movement_WalkAwayDoor_Player_4

L_1B3A:
    ActorCommandWait
    WorkSetConst 0x804a, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackTower_Global_WalkAway_2:
    ActorsPauseAll
    GetVersion 0x8020
    ActorCommandExec 255, BlackTower_Movement_WalkAway_2_Player
    ActorWalkRoute 251, 6, 1, 4, 8, 1
    ActorCommandWait
    ActorCommandExec 255, BlackTower_Movement_WalkAway_Player_2
    ActorCommandWait
    ActorWalkRoute 251, 3, 7, 4, 8, 1
    ActorCommandWait
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1B9F
    WorkSetConst 0x8031, 153
    VMJump L_1BA5

L_1B9F:
    WorkSetConst 0x8031, 156

L_1BA5:
    ActorMessage MSGFILE_SCRIPT, 0x8031, 251, 2, 0
    ActorMessageClose
    ActorWalkRoute 251, 6, 0, 4, 8, 0
    ActorCommandWait
    ActorCommandExec 251, BlackTower_Movement_WalkAway_2_Npc251
    ActorCommandWait
    ActorDelete 251
    VMCall L_242D
    SEWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackTower_Global_WalkAway_3:
    ActorsPauseAll
    GetVersion 0x8020
    ActorCommandExec 255, BlackTower_Movement_WalkAway_2_Player
    ActorCommandWait
    ActorCommandExec 255, BlackTower_Movement_WalkAway_Player_2
    ActorCommandWait
    ActorWalkRoute 251, 3, 7, 4, 8, 1
    ActorCommandWait
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1C28
    WorkSetConst 0x8031, 152
    VMJump L_1C2E

L_1C28:
    WorkSetConst 0x8031, 155

L_1C2E:
    ActorMessage MSGFILE_SCRIPT, 0x8031, 251, 2, 0
    ActorMessageClose
    ActorWalkRoute 251, 6, 13, 4, 8, 0
    ActorCommandWait
    ActorCommandExec 251, BlackTower_Movement_WalkAway_3_Npc251
    ActorCommandWait
    ActorDelete 251
    VMCall L_242D
    SEWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackTower_Global_WalkAway_4:
    ActorsPauseAll
    GetVersion 0x8020
    ActorWalkRoute 251, 1, 7, 0, 8, 0
    ActorCommandExec 255, BlackTower_Movement_WalkAway_Player_1
    ActorCommandWait
    ActorCommandExec 255, BlackTower_Movement_WalkAway_Player_2
    ActorCommandWait
    ActorWalkRoute 251, 6, 4, 0, 8, 0
    ActorCommandWait
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1CBF
    WorkSetConst 0x8031, 154
    VMJump L_1CC5

L_1CBF:
    WorkSetConst 0x8031, 157

L_1CC5:
    ActorMessage MSGFILE_SCRIPT, 0x8031, 251, 2, 0
    ActorMessageClose
    ActorWalkRoute 251, 0, 7, 0, 8, 1
    ActorCommandWait
    ActorCommandExec 251, BlackTower_Movement_WalkAway_4_Npc251
    ActorCommandWait
    ActorDelete 251
    VMCall L_242D
    SEWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackTower_Global_AreaComplete:
    ActorsPauseAll
    GetVersion 0x8020
    ActorCommandExec 255, BlackTower_Movement_WalkAway_Player_2
    ActorCommandWait
    ActorCommandExec 255, BlackTower_Movement_AreaComplete_Player_1
    ActorCommandWait
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1D40
    ActorWalkRoute 1, 6, 10, 4, 8, 1
    VMJump L_1D4E

L_1D40:
    ActorWalkRoute 0, 6, 10, 4, 8, 1

L_1D4E:
    ActorCommandWait
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1D6F
    WorkSetConst 0x8031, 158
    VMJump L_1D75

L_1D6F:
    WorkSetConst 0x8031, 159

L_1D75:
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1D9A
    ActorMessage MSGFILE_SCRIPT, 0x8031, 1, 2, 0
    VMJump L_1DA6

L_1D9A:
    ActorMessage MSGFILE_SCRIPT, 0x8031, 0, 2, 0

L_1DA6:
    ActorCommandWait
    ActorMessageClose
    ActorWalkRoute 255, 7, 11, 0, 8, 1
    ActorCommandWait
    ActorCommandExec 255, BlackTower_Movement_ChangeRoom3_Player
    ActorCommandWait
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1DE5
    ActorCommandExec 1, BlackTower_Movement_AreaComplete_Npc1
    VMJump L_1DED

L_1DE5:
    ActorCommandExec 0, BlackTower_Movement_AreaComplete_Npc1

L_1DED:
    VMSleep 5
    ActorCommandExec 255, BlackTower_Movement_AreaComplete_Player_2
    ActorCommandWait
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1E18
    ActorDelete 1
    VMJump L_1E1C

L_1E18:
    ActorDelete 0

L_1E1C:
    VMCall L_242D
    SEWait
    ActorWalkRoute 255, 6, 11, 0, 8, 1
    ActorCommandWait
    ActorCommandExec 255, BlackTower_Movement_ChangeRoom1_Player
    ActorCommandWait
    FlagSet EVENT_FLAG_0x0352
    FlagSet EVENT_FLAG_0x0353
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_1E4C:
    GetVersion 0x8020
    GetArea 0x8021
    GameGetVersion 0x802c
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1EC7
    FlagGet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_01, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1EC1
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1EAB
    ActorNew 6, 8, 0, 251, 48, 0
    VMJump L_1EB9

L_1EAB:
    ActorNew 6, 8, 0, 251, 47, 0

L_1EB9:
    RTReserveScript SCRIPT_ID(BlackTower_Global_WalkAway)
    FlagSet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_01

L_1EC1:
    VMJump L_2111

L_1EC7:
    VMStackPush 0x8021
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1F36
    FlagGet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_02, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1F30
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1F1A
    ActorNew 6, 8, 0, 251, 74, 0
    VMJump L_1F28

L_1F1A:
    ActorNew 6, 8, 0, 251, 64, 0

L_1F28:
    RTReserveScript SCRIPT_ID(BlackTower_Global_WalkAway)
    FlagSet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_02

L_1F30:
    VMJump L_2111

L_1F36:
    VMStackPush 0x8021
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1FB8
    VMStackPush 0x802c
    VMStackPush 0x8020
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1FB2
    FlagGet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_03, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1FB2
    RTReserveScript SCRIPT_ID(BlackTower_Global_WalkAwayDoor)
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1FA0
    ActorNew 6, 8, 0, 251, 73, 0
    VMJump L_1FAE

L_1FA0:
    ActorNew 6, 8, 0, 251, 46, 0

L_1FAE:
    FlagSet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_03

L_1FB2:
    VMJump L_2111

L_1FB8:
    VMStackPush 0x8021
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_203A
    VMStackPush 0x802c
    VMStackPush 0x8020
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2034
    FlagGet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_04, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2034
    RTReserveScript SCRIPT_ID(BlackTower_Global_WalkAwayDoor)
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2022
    ActorNew 6, 8, 0, 251, 73, 0
    VMJump L_2030

L_2022:
    ActorNew 6, 8, 0, 251, 46, 0

L_2030:
    FlagSet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_04

L_2034:
    VMJump L_2111

L_203A:
    VMStackPush 0x8021
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_20BC
    VMStackPush 0x802c
    VMStackPush 0x8020
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_20B6
    FlagGet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_05, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_20B6
    RTReserveScript SCRIPT_ID(BlackTower_Global_WalkAwayDoor)
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_20A4
    ActorNew 6, 8, 0, 251, 73, 0
    VMJump L_20B2

L_20A4:
    ActorNew 6, 8, 0, 251, 46, 0

L_20B2:
    FlagSet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_05

L_20B6:
    VMJump L_2111

L_20BC:
    VMStackPush 0x8021
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2111
    VMStackPush 0x802c
    VMStackPush 0x8020
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2111
    FlagGet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_09, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2111
    ActorNew 6, 8, 0, 251, 304, 0
    RTReserveScript SCRIPT_ID(BlackTower_Global_WalkAwayDoor)
    FlagSet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_09

L_2111:
    VMReturn

L_2113:
    WorkSetConst 0x804b, 0
    WorkSetConst 0x804c, 0
    WorkSetConst 0x804d, 0
    WorkSetConst 0x804e, 0
    WorkGet 0x8028, 0x8011
    VMStackPush 0x8010
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_215C
    WorkSetConst 0x804b, 88
    WorkSetConst 0x804c, 89
    WorkSetConst 0x804d, 90
    VMJump L_216E

L_215C:
    WorkSetConst 0x804b, 91
    WorkSetConst 0x804c, 92
    WorkSetConst 0x804d, 93

L_216E:
    GetTrainerId 0x8028, 0x8026
    GetSpecialTrainerFlag 0x8026, 0x804e
    VMStackPush 0x804e
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_21EA
    ActorMessage MSGFILE_SCRIPT, 0x804b, 0x8011, 2, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_21D4
    ActorMessageClose
    VMCall L_2A0C
    ActorMessage MSGFILE_SCRIPT, 0x804d, 0x8011, 2, 0
    LastKeyWait
    ActorMessageClose
    SetSpecialTrainerFlag 0x8026, 1
    VMJump L_21E4

L_21D4:
    ActorMessage MSGFILE_SCRIPT, 0x804c, 0x8011, 2, 0
    LastKeyWait
    ActorMessageClose

L_21E4:
    VMJump L_21FA

L_21EA:
    ActorMessage MSGFILE_SCRIPT, 0x804d, 0x8011, 2, 0
    LastKeyWait
    ActorMessageClose

L_21FA:
    WorkSetConst 0x804e, 0
    WorkSetConst 0x804d, 0
    WorkSetConst 0x804c, 0
    WorkSetConst 0x804b, 0
    VMReturn

L_2214:
    WorkSetConst 0x804f, 0
    WorkSetConst 0x8050, 0
    BlackTower_GetInfo 9, 0, 0x804f
    BlackTower_GetInfo 10, 0, 0x8050
    GetVersion 0x8020
    WorkGet 0x8021, 0x8025
    WorkAdd 0x8021, 1
    WordSetPlayerName 0
    WordSetNumber 1, 0x8021, 2
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_226F
    // "[f000]Ā\u0001\u0000! Excuse me![f000]븁\u0000\nCongratulations on completing Area [f000]ȁ\u0001\u0001![f000]븁\u0000\nPlease accept this prize in honor of\nyour accomplishment![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ExcuseCongratulationsCompletingArea, 0x8023, 2, 0
    VMJump L_227B

L_226F:
    // "Hey! [f000]Ā\u0001\u0000![f000]븁\u0000\nLooks like you completed Area [f000]ȁ\u0001\u0001![f000]븁\u0000\nHere's a prize to commemorate\nyour success![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_HeyLooksLikeCompleted, 0x8023, 2, 0

L_227B:
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 0x804f
    WorkSet 0x8001, 0x8050
    RTCallGlobal SCRIPT_ID(ItemGet_Global_ObtainNumber)
    VMStackPop 0x8001
    VMStackPop 0x8000
    WorkSetConst 0x8050, 0
    WorkSetConst 0x804f, 0
    VMReturn

L_22AB:
    WorkSetConst 0x8051, 0
    WorkSetConst 0x8052, 0
    BlackTower_GetInfo 9, 0, 0x8051
    BlackTower_GetInfo 10, 0, 0x8052
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 0x8051
    WorkSet 0x8001, 0x8052
    RTCallGlobal SCRIPT_ID(ItemGet_Global_ObtainNumber)
    VMStackPop 0x8001
    VMStackPop 0x8000
    WorkSetConst 0x8052, 0
    WorkSetConst 0x8051, 0
    VMReturn

L_22F5:
    VMStackPush 0x802c
    VMStackPush 0x8020
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_238C
    WorkSetConst EVENT_WORK_BLACK_TOWER_AREA_COMPLETE, 1
    FlagReset EVENT_FLAG_FLOCCESY_TOWN_2_HIDE_GIFT_POKEMON
    WordSetPlayerName 0
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_235A
    // "[f000]Ā\u0001\u0000! Excuse me![f000]븁\u0000\n...All of the areas? Can that be true?[f000]븁\u0000\nIncredible!\nCongratulations![f000]븁\u0000\nTo commemorate your conquering the\nareas, please accept this prize![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ExcuseAllAreasCan, 0x8023, 2, 0
    ActorMessageClose
    VMCall L_22AB
    // "Please continue aiming to become\nthe top Trainer in the land! Good luck![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_PleaseContinueAimingBecome, 0x8023, 2, 0
    // "Thank you. Please come again."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ThankPleaseComeAgain, 0x8023, 4, 0
    VMJump L_2386

L_235A:
    // "Hey! [f000]Ā\u0001\u0000![f000]븁\u0000\n...All of the areas? Can that be true?[f000]븁\u0000\nYou sure know how to impress!\nCongratulations![f000]븁\u0000\nTo commemorate your conquering the\nareas, please accept this prize![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_HeyAllAreasCan, 0x8023, 2, 0
    ActorMessageClose
    VMCall L_22AB
    // "Don't get complacent, though![f000]븁\u0000\nKeep on aiming to become the top Trainer\nin the land![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_DontGetComplacentThough, 0x8023, 2, 0
    // "You come back, now."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ComeBackNow, 0x8023, 4, 0

L_2386:
    VMJump L_23C3

L_238C:
    VMCall L_2214
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_23B7
    // "Thank you. Please come again."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ThankPleaseComeAgain, 0x8023, 2, 0
    VMJump L_23C3

L_23B7:
    // "You come back, now."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ComeBackNow, 0x8023, 2, 0

L_23C3:
    LastKeyWait
    ActorMessageClose
    VMReturn

L_23C9:
    GetVersion 0x8020
    KeyInfoGetMyCityProgress 0x8024
    WorkAdd 0x8024, 1
    WordSetNumber 0, 0x8024, 2
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_240F
    // "In addition, you will now be able to\nchallenge Area [f000]ȁ\u0001\u0000![f000]븁\u0000\nWe look forward to your continued\nsuccess in future challenges.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_AdditionWillNowAble, 0x8023, 2, 0
    // "Thank you. Please come again."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ThankPleaseComeAgain, 0x8023, 4, 0
    VMJump L_2427

L_240F:
    // "Oh yeah, you can also challenge\nArea [f000]ȁ\u0001\u0000 now![f000]븁\u0000\nGood luck in your future challenges.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_OhYeahCanAlso, 0x8023, 2, 0
    // "You come back, now."
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_ComeBackNow, 0x8023, 4, 0

L_2427:
    LastKeyWait
    ActorMessageClose
    VMReturn

L_242D:
    GetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_244E
    SEPlay SEQ_SE_SW_MDUN_BL_05
    VMJump L_2452

L_244E:
    SEPlay SEQ_SE_SW_MDUN_WH_05

L_2452:
    VMReturn

L_2454:
    GetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2475
    SEPlay SEQ_SE_SW_MDUN_BL_03
    VMJump L_2479

L_2475:
    SEPlay SEQ_SE_SW_MDUN_WH_03

L_2479:
    VMReturn

L_247B:
    WorkSetConst 0x8053, 0
    BlackTower_GetInfo 2, 0, 0x8053
    GetVersion 0x8020
    GameGetVersion 0x802c
    GetArea 0x8021
    VMStackPush 0x8053
    VMStackPushConst 10
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2511
    FlagGet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_06, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2511
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2511
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_24FB
    ActorNew 6, 65535, 2, 251, 48, 0
    VMJump L_2509

L_24FB:
    ActorNew 6, 65535, 2, 251, 47, 0

L_2509:
    RTReserveScript SCRIPT_ID(BlackTower_Global_WalkAway_2)
    FlagSet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_06

L_2511:
    VMStackPush 0x8053
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_258D
    FlagGet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_10, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_258D
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_258D
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2577
    ActorNew 6, 7, 2, 251, 48, 0
    VMJump L_2585

L_2577:
    ActorNew 6, 7, 2, 251, 47, 0

L_2585:
    RTReserveScript SCRIPT_ID(BlackTower_Global_WalkAway_3)
    FlagSet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_10

L_258D:
    VMStackPush 0x8053
    VMStackPushConst 6
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2609
    FlagGet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_08, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2609
    VMStackPush 0x8021
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2609
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_25F3
    ActorNew 65535, 7, 2, 251, 74, 0
    VMJump L_2601

L_25F3:
    ActorNew 65535, 7, 2, 251, 64, 0

L_2601:
    RTReserveScript SCRIPT_ID(BlackTower_Global_WalkAway_4)
    FlagSet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_08

L_2609:
    WorkSetConst 0x8053, 0
    VMReturn

L_2611:
    WorkSetConst 0x8054, 0
    BlackTower_GetInfo 5, 0, 0x8054
    FlagSet EVENT_FLAG_0x0352
    FlagSet EVENT_FLAG_0x0353
    FlagGet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_07, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_26AE
    VMStackPush 0x8054
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_26AE
    GetVersion 0x8020
    GameGetVersion 0x802c
    VMStackPush 0x8020
    VMStackPush 0x802c
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_26AE
    GetArea 0x8021
    VMStackPush 0x8021
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_26AE
    RTReserveScript SCRIPT_ID(BlackTower_Global_AreaComplete)
    FlagSet EVENT_FLAG_BLACK_TOWER_AREA_COMPLETE_07
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_26AA
    FlagReset EVENT_FLAG_0x0352
    VMJump L_26AE

L_26AA:
    FlagReset EVENT_FLAG_0x0353

L_26AE:
    WorkSetConst 0x8054, 0
    VMReturn

L_26B6:
    GetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_26D7
    SEPlay SEQ_SE_SW_MDUN_BL_04
    VMJump L_26DB

L_26D7:
    SEPlay SEQ_SE_SW_MDUN_WH_04

L_26DB:
    VMReturn

L_26DD:
    WorkSetConst 0x8055, 0
    WorkSetConst 0x8056, 0
    WorkSetConst 0x8057, 0
    KeyInfoGetMyCityProgress 0x8024
    GetNpcScript 0x802a
    GetGoalFloor 0x8055
    WordSetNumber 0, 0x8055, 2
    GetRoomNpcCount 0x8056
    WordSetNumber 2, 0x8056, 1
    GetArea 0x8021
    GetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_285A
    WorkCmpConst 0x8021, 0
    VMJumpIf CMP_EQ, L_273B
    VMJump L_2746

L_273B:
    WordSetPokemonSpeciesWithArticle 1, 521
    VMJump L_2854

L_2746:
    WorkCmpConst 0x8021, 1
    VMJumpIf CMP_EQ, L_2759
    VMJump L_2764

L_2759:
    WordSetPokemonSpeciesWithArticle 1, 505
    VMJump L_2854

L_2764:
    WorkCmpConst 0x8021, 2
    VMJumpIf CMP_EQ, L_2777
    VMJump L_2782

L_2777:
    WordSetPokemonSpeciesWithArticle 1, 626
    VMJump L_2854

L_2782:
    WorkCmpConst 0x8021, 3
    VMJumpIf CMP_EQ, L_2795
    VMJump L_27A0

L_2795:
    WordSetPokemonSpeciesWithArticle 1, 526
    VMJump L_2854

L_27A0:
    WorkCmpConst 0x8021, 4
    VMJumpIf CMP_EQ, L_27B3
    VMJump L_27BE

L_27B3:
    WordSetPokemonSpeciesWithArticle 1, 437
    VMJump L_2854

L_27BE:
    WorkCmpConst 0x8021, 5
    VMJumpIf CMP_EQ, L_27D1
    VMJump L_27DC

L_27D1:
    WordSetPokemonSpeciesWithArticle 1, 474
    VMJump L_2854

L_27DC:
    WorkCmpConst 0x8021, 6
    VMJumpIf CMP_EQ, L_27EF
    VMJump L_27FA

L_27EF:
    WordSetPokemonSpeciesWithArticle 1, 130
    VMJump L_2854

L_27FA:
    WorkCmpConst 0x8021, 7
    VMJumpIf CMP_EQ, L_280D
    VMJump L_2818

L_280D:
    WordSetPokemonSpeciesWithArticle 1, 392
    VMJump L_2854

L_2818:
    WorkCmpConst 0x8021, 8
    VMJumpIf CMP_EQ, L_282B
    VMJump L_2836

L_282B:
    WordSetPokemonSpeciesWithArticle 1, 635
    VMJump L_2854

L_2836:
    WorkCmpConst 0x8021, 9
    VMJumpIf CMP_EQ, L_2849
    VMJump L_2854

L_2849:
    WordSetPokemonSpeciesWithArticle 1, 381
    VMJump L_2854

L_2854:
    VMJump L_2986

L_285A:
    WorkCmpConst 0x8021, 0
    VMJumpIf CMP_EQ, L_286D
    VMJump L_2878

L_286D:
    WordSetPokemonSpeciesWithArticle 1, 505
    VMJump L_2986

L_2878:
    WorkCmpConst 0x8021, 1
    VMJumpIf CMP_EQ, L_288B
    VMJump L_2896

L_288B:
    WordSetPokemonSpeciesWithArticle 1, 521
    VMJump L_2986

L_2896:
    WorkCmpConst 0x8021, 2
    VMJumpIf CMP_EQ, L_28A9
    VMJump L_28B4

L_28A9:
    WordSetPokemonSpeciesWithArticle 1, 508
    VMJump L_2986

L_28B4:
    WorkCmpConst 0x8021, 3
    VMJumpIf CMP_EQ, L_28C7
    VMJump L_28D2

L_28C7:
    WordSetPokemonSpeciesWithArticle 1, 560
    VMJump L_2986

L_28D2:
    WorkCmpConst 0x8021, 4
    VMJumpIf CMP_EQ, L_28E5
    VMJump L_28F0

L_28E5:
    WordSetPokemonSpeciesWithArticle 1, 344
    VMJump L_2986

L_28F0:
    WorkCmpConst 0x8021, 5
    VMJumpIf CMP_EQ, L_2903
    VMJump L_290E

L_2903:
    WordSetPokemonSpeciesWithArticle 1, 468
    VMJump L_2986

L_290E:
    WorkCmpConst 0x8021, 6
    VMJumpIf CMP_EQ, L_2921
    VMJump L_292C

L_2921:
    WordSetPokemonSpeciesWithArticle 1, 350
    VMJump L_2986

L_292C:
    WorkCmpConst 0x8021, 7
    VMJumpIf CMP_EQ, L_293F
    VMJump L_294A

L_293F:
    WordSetPokemonSpeciesWithArticle 1, 389
    VMJump L_2986

L_294A:
    WorkCmpConst 0x8021, 8
    VMJumpIf CMP_EQ, L_295D
    VMJump L_2968

L_295D:
    WordSetPokemonSpeciesWithArticle 1, 373
    VMJump L_2986

L_2968:
    WorkCmpConst 0x8021, 9
    VMJumpIf CMP_EQ, L_297B
    VMJump L_2986

L_297B:
    WordSetPokemonSpeciesWithArticle 1, 380
    VMJump L_2986

L_2986:
    BlackTower_GetInfo 11, 0, 0x8057
    VMStackPush 0x8057
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8030
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_29E8
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_29D6
    // "The real battle awaits you.[f000]븁\u0000\nThe Boss Trainer is the strongest\nTrainer in this area.[f000]븁\u0000\nThe Boss Trainer is to the west\nof here.[f000]븁\u0000\nGo through the gate, and give it\nyour best!"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_RealBattleAwaitsBoss, 0x8011, 2, 0
    VMJump L_29E2

L_29D6:
    // "The real battle awaits you.[f000]븁\u0000\nThe Boss Trainer is the strongest\nTrainer in this area.[f000]븁\u0000\nThe Boss Trainer is to the west\nof here.[f000]븁\u0000\nGo through the gate, and give it\nyour best!"
    ActorMessage MSGFILE_SCRIPT, GlobalBlackTower_Text_RealBattleAwaitsBoss_2, 0x8011, 2, 0

L_29E2:
    VMJump L_29F4

L_29E8:
    ActorMessage MSGFILE_SCRIPT, 0x802a, 0x8011, 2, 0

L_29F4:
    LastKeyWait
    ActorMessageClose
    WorkSetConst 0x8057, 0
    WorkSetConst 0x8056, 0
    WorkSetConst 0x8055, 0
    VMReturn

L_2A0C:
    FadeEx 3, 0, 16, 2
    FadeExWait
    PokemonPartyRecoverAll
    MEPlay SEQ_ME_ASA
    MEWait
    FadeEx 3, 16, 0, 2
    FadeExWait
    VMReturn

L_2A2E:
    CallLiftEvent
    VMReturn

L_2A32:
    GetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2ABD
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2A66
    FlagReset EVENT_FLAG_BLACK_CITY_5_HIDE_SHOP_CLERK_A
    VMJump L_2AB7

L_2A66:
    VMStackPush 0x8025
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2A83
    FlagReset EVENT_FLAG_BLACK_CITY_5_HIDE_SHOP_CLERK_B
    VMJump L_2AB7

L_2A83:
    VMStackPush 0x8025
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2AA0
    FlagReset EVENT_FLAG_BLACK_CITY_5_HIDE_SHOP_CLERK_C
    VMJump L_2AB7

L_2AA0:
    VMStackPush 0x8025
    VMStackPushConst 9
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2AB7
    FlagReset EVENT_FLAG_BLACK_CITY_5_HIDE_SHOP_CLERK_D

L_2AB7:
    VMJump L_2B2B

L_2ABD:
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2ADA
    FlagReset EVENT_FLAG_WHITE_FOREST_HIDE_CLERK_1
    VMJump L_2B2B

L_2ADA:
    VMStackPush 0x8025
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2AF7
    FlagReset EVENT_FLAG_WHITE_FOREST_HIDE_CLERK_2
    VMJump L_2B2B

L_2AF7:
    VMStackPush 0x8025
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2B14
    FlagReset EVENT_FLAG_WHITE_FOREST_HIDE_CLERK_3
    VMJump L_2B2B

L_2B14:
    VMStackPush 0x8025
    VMStackPushConst 9
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2B2B
    FlagReset EVENT_FLAG_WHITE_FOREST_HIDE_CLERK_4

L_2B2B:
    VMReturn
    .balign 4, 0

BlackTower_Movement_Receptionist_Actor_2:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

BlackTower_Movement_Receptionist_Actor_1:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

BlackTower_Movement_ElevatorGuide_Actor_1:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

BlackTower_Movement_ElevatorGuide_Actor_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

BlackTower_Movement_Receptionist_Player_1:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

BlackTower_Movement_Receptionist_Player_2:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

BlackTower_Movement_Elevator_Player_1:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

BlackTower_Movement_ChangeRoom1_Player:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

BlackTower_Movement_ChangeRoom2_Player:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

BlackTower_Movement_ChangeRoom4_Player:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

BlackTower_Movement_ChangeRoom3_Player:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

BlackTower_Movement_ElevatorGuide_Player_1:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

BlackTower_Movement_ElevatorGuide_Player_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

BlackTower_Movement_Elevator_Player_2:
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

BlackTower_Movement_WalkAway_Npc251:
    Move MOVEMENT_WALK_UP_8F, 3
    MoveEnd

BlackTower_Movement_WalkAway_Player_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

BlackTower_Movement_WalkAwayDoor_Player_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

BlackTower_Movement_WalkAwayDoor_Player_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

BlackTower_Movement_WalkAwayDoor_Npc251:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

BlackTower_Movement_WalkAwayDoor_Player_3:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

BlackTower_Movement_WalkAwayDoor_Player_4:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 3
    MoveEnd

BlackTower_Movement_AreaComplete_Player_1:
    Move MOVEMENT_WALK_UP_8F, 2
    MoveEnd

BlackTower_Movement_WalkAway_2_Npc251:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

BlackTower_Movement_WalkAway_3_Npc251:
    Move MOVEMENT_WALK_DOWN_8F, 3
    MoveEnd

BlackTower_Movement_AreaComplete_Npc1:
    Move MOVEMENT_WALK_DOWN_8F, 6
    MoveEnd

BlackTower_Movement_WalkAway_Player_1:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

BlackTower_Movement_AreaTrainer_Player:
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

BlackTower_Movement_WalkAway_2_Player:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

BlackTower_Movement_WalkAway_4_Npc251:
    Move MOVEMENT_WALK_LEFT_8F, 3
    MoveEnd

BlackTower_Movement_AreaComplete_Player_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

BlackTower_Movement_AreaTrainer_Npc0_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

BlackTower_Movement_AreaTrainer_Npc0_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
