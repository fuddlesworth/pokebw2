#include "asm/field_script.inc"
#include "text/script/global_pokemon_center.h"

// Script plugin 13, from the zones that start its scripts

    ScriptEntry PokemonCenter_Global_Nurse
    ScriptEntry PokemonCenter_Global_WirelessClubClerk
    ScriptEntry PokemonCenter_Global_InitMemoryLink
    ScriptEntry PokemonCenter_Global_Empty
    ScriptEntry PokemonCenter_Global_InitMemoryLinkActor
    ScriptEntry PokemonCenter_Global_EnterAnimation
    ScriptEntry PokemonCenter_Global_EndEnter
    ScriptEntry PokemonCenter_Global_LeaveAnimation
    ScriptEntry PokemonCenter_Global_Geonet
    ScriptEntry PokemonCenter_Global_Breeder
    ScriptEntry PokemonCenter_Global_BattlePoints
    ScriptEntriesEnd

PokemonCenter_Global_InitMemoryLink:
    MemoryLinkCheckFlag 0, EVENT_WORK_LOCAL_0F
    DebugPrint 80
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_POKEMON_CENTER_BATTLE_POINTS_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0063
    DebugPrint 99
    FlagReset EVENT_FLAG_POKEMON_CENTER_HIDE_BREEDER

L_0063:
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_007E
    DebugPrint 40
    FlagSet EVENT_FLAG_POKEMON_CENTER_HIDE_BREEDER

L_007E:
    WorkSetConst EVENT_WORK_LOCAL_0F, 0
    VMHalt

PokemonCenter_Global_Empty:
    VMHalt

PokemonCenter_Global_InitMemoryLinkActor:
    MemoryLinkCheckFlag 0, EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0310
    DebugPrint 30
    RTGetZoneID EVENT_WORK_LOCAL_0C
    VMStackPushFlag EVENT_FLAG_POKEMON_CENTER_HIDE_BREEDER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0300
    WorkCmpConst EVENT_WORK_LOCAL_0C, 8
    VMJumpIf CMP_EQ, L_00CF
    VMJump L_00D9

L_00CF:
    ActorDelete 11
    VMJump L_0300

L_00D9:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 20
    VMJumpIf CMP_EQ, L_00EC
    VMJump L_00F6

L_00EC:
    ActorDelete 11
    VMJump L_0300

L_00F6:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 41
    VMJumpIf CMP_EQ, L_0109
    VMJump L_0113

L_0109:
    ActorDelete 12
    VMJump L_0300

L_0113:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 65
    VMJumpIf CMP_EQ, L_0126
    VMJump L_0130

L_0126:
    ActorDelete 11
    VMJump L_0300

L_0130:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 99
    VMJumpIf CMP_EQ, L_0143
    VMJump L_014D

L_0143:
    ActorDelete 10
    VMJump L_0300

L_014D:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 109
    VMJumpIf CMP_EQ, L_0160
    VMJump L_016A

L_0160:
    ActorDelete 11
    VMJump L_0300

L_016A:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 115
    VMJumpIf CMP_EQ, L_017D
    VMJump L_0187

L_017D:
    ActorDelete 11
    VMJump L_0300

L_0187:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 122
    VMJumpIf CMP_EQ, L_019A
    VMJump L_01A4

L_019A:
    ActorDelete 12
    VMJump L_0300

L_01A4:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 146
    VMJumpIf CMP_EQ, L_01B7
    VMJump L_01C1

L_01B7:
    ActorDelete 6
    VMJump L_0300

L_01C1:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 1
    VMJumpIf CMP_EQ, L_01D4
    VMJump L_01DE

L_01D4:
    ActorDelete 9
    VMJump L_0300

L_01DE:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 425
    VMJumpIf CMP_EQ, L_01F1
    VMJump L_01FB

L_01F1:
    ActorDelete 9
    VMJump L_0300

L_01FB:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 435
    VMJumpIf CMP_EQ, L_020E
    VMJump L_0218

L_020E:
    ActorDelete 11
    VMJump L_0300

L_0218:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 454
    VMJumpIf CMP_EQ, L_022B
    VMJump L_0235

L_022B:
    ActorDelete 11
    VMJump L_0300

L_0235:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 472
    VMJumpIf CMP_EQ, L_0248
    VMJump L_0252

L_0248:
    ActorDelete 10
    VMJump L_0300

L_0252:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 398
    VMJumpIf CMP_EQ, L_0265
    VMJump L_026F

L_0265:
    ActorDelete 10
    VMJump L_0300

L_026F:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 407
    VMJumpIf CMP_EQ, L_0282
    VMJump L_028C

L_0282:
    ActorDelete 9
    VMJump L_0300

L_028C:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 413
    VMJumpIf CMP_EQ, L_029F
    VMJump L_02A9

L_029F:
    ActorDelete 11
    VMJump L_0300

L_02A9:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 443
    VMJumpIf CMP_EQ, L_02BC
    VMJump L_02C6

L_02BC:
    ActorDelete 11
    VMJump L_0300

L_02C6:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 460
    VMJumpIf CMP_EQ, L_02D9
    VMJump L_02E3

L_02D9:
    ActorDelete 11
    VMJump L_0300

L_02E3:
    WorkCmpConst EVENT_WORK_LOCAL_0C, 602
    VMJumpIf CMP_EQ, L_02F6
    VMJump L_0300

L_02F6:
    ActorDelete 6
    VMJump L_0300

L_0300:
    FlagSet EVENT_FLAG_POKEMON_CENTER_HIDE_BREEDER
    WorkSetConst EVENT_WORK_LOCAL_0F, 0
    WorkSetConst EVENT_WORK_LOCAL_0C, 0

L_0310:
    VMHalt
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0

PokemonCenter_Global_Nurse:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    TrainerCardGetStars 0x8021
    TrainerCardGetBirthDate 0x8025, 0x8026
    RTCGetDate 0x8023, 0x8024
    VMStackPush 0x8023
    VMStackPush 0x8025
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPush 0x8026
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0389
    VMCall L_05E8
    VMJump L_03D8

L_0389:
    VMStackPush 0x8021
    VMStackPushConst 4
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_03A8
    VMCall L_04E3
    VMJump L_03D8

L_03A8:
    VMStackPushFlag EVENT_FLAG_POKEMON_CENTER_NURSE_GREETED_A
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03CB
    VMCall L_05B8
    FlagSet EVENT_FLAG_POKEMON_CENTER_NURSE_GREETED_A
    VMJump L_03D8

L_03CB:
    WordSetPlayerName 0
    // "Great to see you, [f000]Ā\u0001\u0000!\nYou want the usual, right?"
    ParentActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_GreatSeeWantUsual, 0, 0

L_03D8:
    YesNoWindow 0x8022
    ActorMessageClose
    VMStackPush 0x8022
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04A7
    VMStackPush EVENT_WORK_POKEMON_CENTER_NURSE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_040A
    WorkSetConst EVENT_WORK_POKEMON_CENTER_NURSE_STATE, 2

L_040A:
    PlayerSetSpecialSequence 64
    ActorCommandExec 255, PokemonCenter_Movement_Nurse_Player_1
    ActorCommandWait
    PlayerSetSpecialSequence 8
    ActorCommandExec 255, PokemonCenter_Movement_Nurse_Player_2
    ActorCommandWait
    // "OK, I'll take your Pokémon for\na few seconds."
    ParentActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_OkIllTakePokemon, 0, 0
    VMCall L_0625
    PokemonPartyRecoverAll
    RecordAdd 11, 1
    ActorMessageClose
    PlayerSetSpecialSequence 64
    ActorCommandExec 255, PokemonCenter_Movement_Nurse_Player_3
    ActorCommandWait
    PlayerSetSpecialSequence 8
    PokemonPartyCheckPokerus 0x8020
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_POKEMON_CENTER_NURSE_GREETED_B
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0491
    FlagSet EVENT_FLAG_POKEMON_CENTER_NURSE_GREETED_B
    // "Oh... It looks like your Pokémon may be\ninfected with the Pokérus.[f000]븁\u0000\nLittle is known about the Pokérus,\nexcept that it is a microscopic life-form[f000]븀\u0000\nthat attaches to Pokémon.[f000]븁\u0000\nWhile infected, Pokémon are said to\ngrow exceptionally well."
    ParentActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_OhLooksLikePokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_04A1

L_0491:
    // "Thank you for waiting.[f000]븁\u0000\nWe've restored your Pokémon\nto full health.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_ThankWaitingWeveRestored, 0, 0
    VMCall L_0578

L_04A1:
    VMJump L_04AD

L_04A7:
    VMCall L_0578

L_04AD:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8020, 0

L_04E3:
    WorkSetConst 0x8028, 0
    RTCGetDayPart 0x8028
    WorkCmpConst 0x8028, 0
    VMJumpIf CMP_EQ, L_0500
    VMJump L_0510

L_0500:
    // "Good morning! Welcome to\nthe Pokémon Center.[f000]븁\u0000\nWe restore your tired Pokémon\nto full health.[f000]븁\u0000\nWould you like to rest your Pokémon?"
    ParentActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_GoodMorningWelcomePokemon, 0, 0
    VMJump L_0570

L_0510:
    WorkCmpConst 0x8028, 1
    VMJumpIf CMP_EQ, L_0523
    VMJump L_0533

L_0523:
    // "Hello, and welcome to\nthe Pokémon Center.[f000]븁\u0000\nWe restore your tired Pokémon\nto full health.[f000]븁\u0000\nWould you like to rest your Pokémon?"
    ParentActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_HelloWelcomePokemonCenter_2, 0, 0
    VMJump L_0570

L_0533:
    WorkCmpConst 0x8028, 2
    VMJumpIf CMP_EQ, L_0560
    WorkCmpConst 0x8028, 3
    VMJumpIf CMP_EQ, L_0560
    WorkCmpConst 0x8028, 4
    VMJumpIf CMP_EQ, L_0560
    VMJump L_0570

L_0560:
    // "Hello, and welcome to\nthe Pokémon Center.[f000]븁\u0000\nWe restore your tired Pokémon\nto full health.[f000]븁\u0000\nWould you like to rest your Pokémon?"
    ParentActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_HelloWelcomePokemonCenter, 0, 0
    VMJump L_0570

L_0570:
    WorkSetConst 0x8028, 0
    VMReturn

L_0578:
    ActorCommandExec 0x8011, PokemonCenter_Movement_Nurse_Actor_1
    ActorCommandWait
    // "We hope to see you again!"
    ParentActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_WeHopeSeeAgain, 0, 0
    LastKeyWait
    ActorMessageClose
    VMReturn
    .balign 4, 0

PokemonCenter_Movement_Nurse_Actor_1:
    Move MOVEMENT_STAY_WALK_32F_40F, 1
    Move MOVEMENT_WAIT_15F, 1
    MoveEnd

PokemonCenter_Movement_Nurse_Player_1:
    Move MOVEMENT_STAY_WALK_16F_41F, 1
    MoveEnd

PokemonCenter_Movement_Nurse_Player_2:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

PokemonCenter_Movement_Nurse_Player_3:
    Move MOVEMENT_STEP_DOWN_FACE_RIGHT_8F, 1
    MoveEnd

L_05B8:
    // "Hello, and welcome to\nthe Pokémon Center.[f000]븁\u0000\nWe restore your tired Pokémon\nto full health.[f000]븁\u0000\nWould you like to...[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_HelloWelcomePokemonCenter_3, 0, 0
    ActorCommandExec 0x8011, PokemonCenter_Movement_Nurse_Actor_2
    ActorCommandWait
    ActorMessageClose
    WordSetPlayerName 0
    // "Th-that Trainer Card!\nThat wonderful shade! That sparkle![f000]븁\u0000\nI've seen several Trainers with\nSilver Trainer Cards already...[f000]븁\u0000\nBut you're the first to top them all with\nthat impressive Trainer Card.[f000]븁\u0000\nOh, [f000]Ā\u0001\u0000, may I please heal\nyour Pokémon?"
    ParentActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_ThTrainerCardWonderful, 0, 0
    VMReturn
    .balign 4, 0

PokemonCenter_Movement_Nurse_Actor_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

L_05E8:
    // "Welcome to the Pokémon Center.[f000]븁\u0000\nHey! Is today your birthday?"
    ParentActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_WelcomePokemonCenterHey, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0619
    // "Happy birthday![f000]븁\u0000\nPlease keep visiting the Pokémon Center\nfor many years to come.[f000]븁\u0000\nNow, would you like to rest\nyour Pokémon?"
    ParentActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_HappyBirthdayPleaseKeep, 0, 0
    VMJump L_0623

L_0619:
    // "It isn't? Oh, I must have been confused.[f000]븁\u0000\nWould you like to rest your Pokémon?"
    ParentActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_IsntOhMustHave, 0, 0

L_0623:
    VMReturn

L_0625:
    WorkSetConst 0x8029, 0
    ActorCommandExec 0x8011, PokemonCenter_Movement_Nurse_Actor_3
    ActorCommandWait
    PokemonPartyGetCount 0x8029, 1
    PokecenPlayHealingSequence 0x8029
    ActorCommandExec 0x8011, PokemonCenter_Movement_Nurse_Actor_4
    ActorCommandWait
    VMReturn
    .byte 0x28
    .byte 0x00
    .byte 0x29
    .byte 0x80
    .byte 0x00
    .byte 0x00
    .balign 4, 0

PokemonCenter_Movement_Nurse_Actor_3:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

PokemonCenter_Movement_Nurse_Actor_4:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

PokemonCenter_Global_WirelessClubClerk:
    ActorsPauseAll
    WorkSetConst 0x802a, 0
    WorkSetConst 0x802b, 0
    WorkSetConst 0x802c, 0
    WorkSetConst 0x802d, 0
    WorkSetConst 0x802e, 0
    FlagGet EVENT_FLAG_RECEIVED_RUNNING_SHOES, 0x802a
    WorkSetConst 0x802b, 0
    WorkSetConst 0x802c, 0
    PokemonPartyGetCount 0x802d, 4
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x802a
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_06C1
    // "I am sorry...\nYou can't enter the Union Room yet.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_AmSorryCantEnter, 0x8011, 4, 0

L_06C1:
    VMStackPush 0x802d
    VMStackPushConst 0
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_06E0
    // "You have at least one Pokémon\nthat can't be taken in.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_HaveLeastOnePokemon, 0x8011, 4, 0

L_06E0:
    VMStackPush 0x802a
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x802d
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0797
    // "Welcome to the Pokémon Wireless\nClub Union Room.[f000]븁\u0000\nYou may interact directly with\nmany Trainers here.[f000]븁\u0000\nWould you like to enter the room?"
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_WelcomePokemonWirelessClub, 0x8011, 4, 0
    ListMenuAnchorTopRight 31, 1, 0, 1, 32814
    ListMenuAdd 18, 65535, 18
    ListMenuAdd 20, 65535, 20
    ListMenuAdd 19, 65535, 19
    ListMenuShow
    WorkCmpConst 0x802e, 18
    VMJumpIf CMP_EQ, L_0745
    VMJump L_0759

L_0745:
    WorkSetConst 0x802b, 1
    BroadcastGameBeacon 2, 0, 0
    VMJump L_0797

L_0759:
    WorkCmpConst 0x802e, 19
    VMJumpIf CMP_EQ, L_076C
    VMJump L_0778

L_076C:
    WorkSetConst 0x802b, 0
    VMJump L_0797

L_0778:
    WorkCmpConst 0x802e, 20
    VMJumpIf CMP_EQ, L_078B
    VMJump L_0797

L_078B:
    WorkSetConst 0x802c, 1
    VMJump L_0797

L_0797:
    VMStackPush 0x802c
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_07D3
    // "The Trainers in the Union Room\nwill be those players around you[f000]븀\u0000\nwho have also entered the room.[f000]븁\u0000\nYou may trade your Pokémon here\nor have battles for two or four.[f000]븁\u0000\nAlso, you may exchange Eggs\nor draw pictures with other players.[f000]븁\u0000\nYou may also chat with other\nplayers in the room.[f000]븁\u0000\nOr you may locate friends in the room\nby touching their spoken words.[f000]븁\u0000\nWould you like to enter the room?"
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_TrainersUnionRoomWill, 0x8011, 4, 0
    YesNoWindow 0x802e
    VMStackPush 0x802e
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_07D3
    WorkSetConst 0x802b, 1

L_07D3:
    VMStackPush 0x802b
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0809
    GameCommCheckDSiWiFi 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0809
    ActorMessageClose
    RTCallGlobal SCRIPT_ID(System_Global_WirelessOff)
    WorkSetConst 0x802b, 0

L_0809:
    VMStackPush 0x802b
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0846
    GetTrainerViewGroupAndMarkSeen 0x8008, 0x8009
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0846
    WordSetTrainerClassName 0, 0x8009
    // "Wait, Trainer![f000]븁\u0000\nYour title on your Trainer Card\nis still just “Pokémon Trainer,\" isn't it?[f000]븁\u0000\nIf you change your title, you can easily\nproject your image to others when you[f000]븀\u0000\ngreet them in the Union Room.[f000]븁\u0000\nLet's see...\nHow about [f000]Ď\u0001\u0000?[f000]븀\u0000\nWhat do you think?[f000]븁\u0000\nThat is the impression I got from you.\nFirst, let's change your title.[f000]븁\u0000\nIf you don't like the new one, you can\nchange it by selecting your Trainer Card.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_WaitTrainerTitleTrainer, 0x8011, 4, 0

L_0846:
    VMStackPush 0x802b
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0882
    // "DS Wireless Communications\nwill be launched."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_DsWirelessCommunicationsWill, 0x8011, 4, 0
    YesNoWindow 0x802e
    VMStackPush 0x802e
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0882
    WorkSetConst 0x802b, 0

L_0882:
    VMStackPush 0x802b
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_08EA
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    VMStackPush 0x8005
    RTCallGlobal SCRIPT_ID(System_Global_SaveGame)
    WorkSet 0x802e, 0x8000
    VMStackPop 0x8005
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMStackPush 0x802e
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_08EA
    WorkSetConst 0x802b, 0

L_08EA:
    VMStackPush 0x802b
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0947
    VMStackPush 0x8000
    RTCallGlobal SCRIPT_ID(System_Global_EndCommunication)
    WorkSet 0x802e, 0x8000
    VMStackPop 0x8000
    VMStackPush 0x802e
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_092E
    WorkSetConst 0x802b, 0
    VMJump L_0947

L_092E:
    VMStackPush 0x802e
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0947
    WorkSetConst 0x802b, 0

L_0947:
    VMStackPush 0x802b
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_097E
    JoinAvenueRecordActivity 16
    FunfestBGMReturn
    // "I hope you enjoy your time in\nthe Union Room.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_HopeEnjoyTimeUnion, 0x8011, 4, 0
    ActorMessageClose
    VMCall L_09CD
    PokemonPartyRecoverAll
    FieldSetNextZoneHere
    FlagSet EVENT_FLAG_CONTINUE_SCRIPT
    MapChangeUnionRoom

L_097E:
    VMStackPush 0x802b
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_09A1
    // "Please do visit again."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_PleaseVisitAgain, 0x8011, 4, 0
    LastKeyWait
    ActorMessageClose

L_09A1:
    WorkSetConst 0x802e, 0
    WorkSetConst 0x802d, 0
    WorkSetConst 0x802c, 0
    WorkSetConst 0x802b, 0
    WorkSetConst 0x802a, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokemonCenter_Global_EnterAnimation:
    VMCall L_09CD
    RTEndGlobal

L_09CD:
    WorkSetConst 0x802f, 0
    WorkSetConst 0x8030, 0
    WorkSetConst 0x8031, 0
    WorkSetConst 0x8032, 0
    WorkSetConst EVENT_WORK_CONTINUE_SCRIPT, 1
    PlayerGetGPosition 0x802f, 0x8030
    WorkSub 0x8030, 3
    BMCreateHandleByGPosition 0x8031, 5, 0x802f, 0x8030
    ActorCommandExec 0x8011, PokemonCenter_Movement_EnterAnimation_Actor
    VMSleep 16
    ActorCommandExec 255, PokemonCenter_Movement_EnterAnimation_Player_1
    ActorCommandWait
    SEPlay SEQ_SE_FLD_22
    BMHndAudioVisualAnimPlay 0x8031, 0
    BMHndAnimWait 0x8031
    SEWait
    ActorCommandExec 255, PokemonCenter_Movement_EnterAnimation_Player_2
    ActorCommandWait
    SEPlay SEQ_SE_FLD_22
    BMHndAudioVisualAnimPlay 0x8031, 1
    BMHndAnimWait 0x8031
    SEWait
    BMReleaseHandle 0x8031
    EvCameraInit
    EvCameraUnbind
    BMCreateHandleByGPosition 0x8032, 6, 0x802f, 0x8030
    SEPlay SEQ_SE_FLD_23
    BMHndAudioVisualAnimPlay 0x8032, 1
    PlayerMoveToYAsync_0248 0, 40, 64, 0
    BMHndAnimWait 0x8032
    FadeOutBlackQ
    FadeWait
    SEStop
    BMReleaseHandle 0x8032
    EvCameraRebind
    EvCameraEnd
    VMReturn
    .byte 0x28
    .byte 0x00
    .byte 0x32
    .byte 0x80
    .byte 0x00
    .byte 0x00
    .byte 0x28
    .byte 0x00
    .byte 0x31
    .byte 0x80
    .byte 0x00
    .byte 0x00
    .byte 0x28
    .byte 0x00
    .byte 0x30
    .byte 0x80
    .byte 0x00
    .byte 0x00
    .byte 0x28
    .byte 0x00
    .byte 0x2f
    .byte 0x80
    .balign 4, 0

PokemonCenter_Movement_EnterAnimation_Actor:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

PokemonCenter_Movement_EnterAnimation_Player_1:
    Move MOVEMENT_WALK_UP_8F, 2
    MoveEnd

PokemonCenter_Movement_EnterAnimation_Player_2:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    WorkSetConst 0x8033, 0

PokemonCenter_Global_EndEnter:
    WorkSetConst 0x8033, 0
    VMCall L_0ADA
    RTEndGlobal

PokemonCenter_Global_LeaveAnimation:
    WorkSetConst 0x8033, 1
    VMCall L_0ADA
    RTEndGlobal

L_0ADA:
    WorkSetConst 0x8034, 0
    WorkSetConst 0x8035, 0
    WorkSetConst 0x8036, 0
    WorkSetConst 0x8037, 0
    WorkSetConst 0x8038, 0
    WorkSetConst 0x8039, 0
    WorkSetConst EVENT_WORK_CONTINUE_SCRIPT, 0
    FlagReset EVENT_FLAG_CONTINUE_SCRIPT
    PlayerGetGPosition 0x8034, 0x8035
    WorkAdd 0x8035, 3
    ActorFindByGPosition 0x8036, 0x8010, 0x8034, 3, 0x8035
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0B51
    WorkSub 0x8034, 1
    WorkSub 0x8035, 1
    ActorSetGPosition 0x8036, 0x8034, 3, 0x8035, 3
    WorkGet 0x8011, 0x8036

L_0B51:
    EvCameraInit
    EvCameraUnbind
    ActorCommandExec 255, PokemonCenter_Movement_LeaveAnimation_Player_1
    ActorCommandWait
    PlayerGetGPosition 0x8034, 0x8035
    BMCreateHandleByGPosition 0x8037, 6, 0x8034, 0x8035
    BMHndAudioVisualAnimPlay 0x8037, 0
    BMHndAnimPause 0x8037
    VMStackPush 0x8033
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0B94
    CallSeasonBanner
    VMJump L_0B96

L_0B94:
    FadeInBlackQ_01A8

L_0B96:
    FadeWait
    SEPlay SEQ_SE_FLD_23
    BMHndAudioVisualAnimPlay 0x8037, 0
    PlayerMoveToYAsync_0248 1, 40, 64, 0
    VMSleep 2
    ActorCommandExec 255, PokemonCenter_Movement_LeaveAnimation_Player_2
    ActorCommandWait
    BMHndAnimWait 0x8037
    SEStop
    BMReleaseHandle 0x8037
    BMCreateHandleByGPosition 0x8038, 5, 0x8034, 0x8035
    SEPlay SEQ_SE_FLD_22
    BMHndAudioVisualAnimPlay 0x8038, 0
    BMHndAnimWait 0x8038
    SEWait
    EvCameraRebind
    EvCameraEnd
    ActorCommandExec 255, PokemonCenter_Movement_LeaveAnimation_Player_3
    ActorCommandWait
    ActorCommandExec 0x8011, PokemonCenter_Movement_LeaveAnimation_Actor
    ActorCommandWait
    SEPlay SEQ_SE_FLD_22
    BMHndAudioVisualAnimPlay 0x8038, 1
    BMHndAnimWait 0x8038
    SEWait
    BMReleaseHandle 0x8038
    GetMatchState 4, 0x8039
    VMStackPush 0x8039
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0C29
    VMCall L_100F

L_0C29:
    VMReturn
    .byte 0x28
    .byte 0x00
    .byte 0x39
    .byte 0x80
    .byte 0x00
    .byte 0x00
    .byte 0x28
    .byte 0x00
    .byte 0x38
    .byte 0x80
    .byte 0x00
    .byte 0x00
    .byte 0x28
    .byte 0x00
    .byte 0x37
    .byte 0x80
    .byte 0x00
    .byte 0x00
    .byte 0x28
    .byte 0x00
    .byte 0x36
    .byte 0x80
    .byte 0x00
    .byte 0x00
    .byte 0x28
    .byte 0x00
    .byte 0x35
    .byte 0x80
    .byte 0x00
    .byte 0x00
    .byte 0x28
    .byte 0x00
    .byte 0x34
    .byte 0x80
    .balign 4, 0

PokemonCenter_Movement_LeaveAnimation_Player_1:
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

PokemonCenter_Movement_LeaveAnimation_Player_2:
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

PokemonCenter_Movement_LeaveAnimation_Actor:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

PokemonCenter_Movement_LeaveAnimation_Player_3:
    Move MOVEMENT_WALK_DOWN_8F, 4
    MoveEnd

PokemonCenter_Global_Geonet:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    VMStackPushFlag EVENT_FLAG_RECEIVED_RUNNING_SHOES
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0C99
    CallGeonet
    VMJump L_0CA2

L_0C99:
    // "It seems you can't use it yet."
    InfoMessage GlobalPokemonCenter_Text_SeemsCantUseYet, 2
    LastKeyWait
    InfoMessageClose

L_0CA2:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokemonCenter_Global_Breeder:
    ActorsPauseAll
    VMStackPush EVENT_WORK_POKEMON_CENTER_BATTLE_POINTS_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0CED
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh?\nYou're...[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_OhYoure, 0, 0
    MessageWindowCloseAll
    RTGetZoneID EVENT_WORK_0x4192
    FadeOutBlack
    RTReserveScript SCRIPT_ID(ChargestoneCave5_Event_TeamPlasmaNScene)
    FadeWait
    MapChangeCore ZONE_CHARGESTONE_CAVE_5, 9, 0, 19, 1
    VMJump L_0D01

L_0CED:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ParentActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 0, 0
    LastKeyWait
    ActorMessageClose

L_0D01:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokemonCenter_Global_BattlePoints:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    WorkCmpConst EVENT_WORK_0x4192, 8
    VMJumpIf CMP_EQ, L_0D20
    VMJump L_0D32

L_0D20:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 11, 0, 0
    VMJump L_0FF1

L_0D32:
    WorkCmpConst EVENT_WORK_0x4192, 20
    VMJumpIf CMP_EQ, L_0D45
    VMJump L_0D57

L_0D45:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 11, 0, 0
    VMJump L_0FF1

L_0D57:
    WorkCmpConst EVENT_WORK_0x4192, 41
    VMJumpIf CMP_EQ, L_0D6A
    VMJump L_0D7C

L_0D6A:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 12, 0, 0
    VMJump L_0FF1

L_0D7C:
    WorkCmpConst EVENT_WORK_0x4192, 65
    VMJumpIf CMP_EQ, L_0D8F
    VMJump L_0DA1

L_0D8F:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 11, 0, 0
    VMJump L_0FF1

L_0DA1:
    WorkCmpConst EVENT_WORK_0x4192, 99
    VMJumpIf CMP_EQ, L_0DB4
    VMJump L_0DC6

L_0DB4:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 10, 0, 0
    VMJump L_0FF1

L_0DC6:
    WorkCmpConst EVENT_WORK_0x4192, 109
    VMJumpIf CMP_EQ, L_0DD9
    VMJump L_0DEB

L_0DD9:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 11, 0, 0
    VMJump L_0FF1

L_0DEB:
    WorkCmpConst EVENT_WORK_0x4192, 115
    VMJumpIf CMP_EQ, L_0DFE
    VMJump L_0E10

L_0DFE:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 11, 0, 0
    VMJump L_0FF1

L_0E10:
    WorkCmpConst EVENT_WORK_0x4192, 122
    VMJumpIf CMP_EQ, L_0E23
    VMJump L_0E35

L_0E23:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 12, 0, 0
    VMJump L_0FF1

L_0E35:
    WorkCmpConst EVENT_WORK_0x4192, 146
    VMJumpIf CMP_EQ, L_0E48
    VMJump L_0E5A

L_0E48:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 6, 0, 0
    VMJump L_0FF1

L_0E5A:
    WorkCmpConst EVENT_WORK_0x4192, 1
    VMJumpIf CMP_EQ, L_0E6D
    VMJump L_0E7F

L_0E6D:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 9, 0, 0
    VMJump L_0FF1

L_0E7F:
    WorkCmpConst EVENT_WORK_0x4192, 425
    VMJumpIf CMP_EQ, L_0E92
    VMJump L_0EA4

L_0E92:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 9, 0, 0
    VMJump L_0FF1

L_0EA4:
    WorkCmpConst EVENT_WORK_0x4192, 435
    VMJumpIf CMP_EQ, L_0EB7
    VMJump L_0EC9

L_0EB7:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 11, 0, 0
    VMJump L_0FF1

L_0EC9:
    WorkCmpConst EVENT_WORK_0x4192, 454
    VMJumpIf CMP_EQ, L_0EDC
    VMJump L_0EEE

L_0EDC:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 11, 0, 0
    VMJump L_0FF1

L_0EEE:
    WorkCmpConst EVENT_WORK_0x4192, 472
    VMJumpIf CMP_EQ, L_0F01
    VMJump L_0F13

L_0F01:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 10, 0, 0
    VMJump L_0FF1

L_0F13:
    WorkCmpConst EVENT_WORK_0x4192, 398
    VMJumpIf CMP_EQ, L_0F26
    VMJump L_0F38

L_0F26:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 10, 0, 0
    VMJump L_0FF1

L_0F38:
    WorkCmpConst EVENT_WORK_0x4192, 407
    VMJumpIf CMP_EQ, L_0F4B
    VMJump L_0F5D

L_0F4B:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 9, 0, 0
    VMJump L_0FF1

L_0F5D:
    WorkCmpConst EVENT_WORK_0x4192, 413
    VMJumpIf CMP_EQ, L_0F70
    VMJump L_0F82

L_0F70:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 11, 0, 0
    VMJump L_0FF1

L_0F82:
    WorkCmpConst EVENT_WORK_0x4192, 443
    VMJumpIf CMP_EQ, L_0F95
    VMJump L_0FA7

L_0F95:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 11, 0, 0
    VMJump L_0FF1

L_0FA7:
    WorkCmpConst EVENT_WORK_0x4192, 460
    VMJumpIf CMP_EQ, L_0FBA
    VMJump L_0FCC

L_0FBA:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 11, 0, 0
    VMJump L_0FF1

L_0FCC:
    WorkCmpConst EVENT_WORK_0x4192, 602
    VMJumpIf CMP_EQ, L_0FDF
    VMJump L_0FF1

L_0FDF:
    // "Sorry...[f000]븁\u0000\nWhen I saw you,\nI just started talking for some reason."
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_SorryWhenSawJust, 6, 0, 0
    VMJump L_0FF1

L_0FF1:
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_POKEMON_CENTER_BATTLE_POINTS_STATE, 1
    WorkSetConst EVENT_WORK_0x4192, 0
    FlagSet EVENT_FLAG_POKEMON_CENTER_HIDE_BREEDER
    FlagSet EVENT_FLAG_N_POKEMON_APPEAR
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_100F:
    WorkSetConst 0x803a, 0
    WorkSetConst 0x803b, 0
    GetMatchState 0, 0x803a
    ActorCommandExec 255, PokemonCenter_Movement_BattlePoints_Player
    ActorCommandWait
    VMStackPush 0x803a
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1052
    // "I'm sorry![f000]븁\u0000\nYour system's power was turned\noff during a Random Matchup![f000]븁\u0000\nYou will not be able to participate\nin a Random Matchup[f000]븀\u0000\nor Wi-Fi Competition for an hour.[f000]븁\u0000\nPlease come back later.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokemonCenter_Text_ImSorrySystemsPower, 0x8011, 4, 0
    ActorMessageClose
    VMJump L_108F

L_1052:
    GetMatchState 3, 0x803b
    VMStackPush 0x803b
    VMStackPushConst 0
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_108F
    AddBattlePoints 0x803b
    WordSetPlayerName 0
    // "In honor of your achievement in battle,\nI present you with these Battle Points![f000]븁\u0000"
    SystemMessage GlobalPokemonCenter_Text_HonorAchievementBattlePresent, 2
    WordSetNumber 1, 0x803b, 2
    MEPlay SEQ_ME_BPGET
    // "[f000]Ā\u0001\u0000 received [f000]ȁ\u0001\u0001 BP!"
    SystemMessage GlobalPokemonCenter_Text_ReceivedBp, 2
    MEWait
    MessageWaitAdvance
    SystemMessageClose

L_108F:
    SetMatchState 4, 0
    // "Saving...\nDon't turn off the power."
    SystemMessage GlobalPokemonCenter_Text_SavingDontTurnOff, 2
    VMSleep 1
    MessageSetLoadingSpinner 0
    SaveDataWrite 0x803b
    VMStackPush 0x803a
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_10C0
    SetSoftResetBlocked 1, 0

L_10C0:
    MessageWindowCloseAll
    WorkSetConst 0x803b, 0
    WorkSetConst 0x803a, 0
    VMReturn

PokemonCenter_Movement_BattlePoints_Player:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
