#include "asm/field_script.inc"
#include "text/script/driftveil_city_gym.h"

    ScriptEntry DriftveilCityGym_Npc_LeaderClay
    ScriptEntry DriftveilCityGym_Event_FreightSetup
    ScriptEntry DriftveilCityGym_Npc_Guide
    ScriptEntry DriftveilCityGym_Bg_ElevatorSwitchA
    ScriptEntry DriftveilCityGym_Bg_ElevatorSwitchB
    ScriptEntry DriftveilCityGym_Bg_ElevatorSwitchC
    ScriptEntry DriftveilCityGym_Bg_ElevatorSwitchD
    ScriptEntry DriftveilCityGym_Bg_ElevatorSwitchToLift
    ScriptEntry DriftveilCityGym_Init_Setup
    ScriptEntry DriftveilCityGym_Init_SetPosition
    ScriptEntry DriftveilCityGym_Npc_WorkerNoel
    ScriptEntry DriftveilCityGym_Npc_WorkerTavarius
    ScriptEntry DriftveilCityGym_Npc_WorkerTibor
    ScriptEntry DriftveilCityGym_Npc_WorkerNiel
    ScriptEntry DriftveilCityGym_Npc_WorkerPasqual
    ScriptEntry DriftveilCityGym_Npc_WorkerMaynard
    ScriptEntry DriftveilCityGym_Npc_WorkerFriedrich
    ScriptEntry DriftveilCityGym_Trigger_WorkerNoel
    ScriptEntry DriftveilCityGym_Trigger_WorkerTavarius
    ScriptEntry DriftveilCityGym_Trigger_WorkerTibor
    ScriptEntry DriftveilCityGym_Trigger_WorkerNiel
    ScriptEntry DriftveilCityGym_Trigger_WorkerPasqual
    ScriptEntry DriftveilCityGym_Trigger_WorkerMaynard
    ScriptEntry DriftveilCityGym_Trigger_WorkerFriedrich
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0

DriftveilCityGym_Init_Setup:
    VMHalt

DriftveilCityGym_Init_SetPosition:
    TrainerCardHasBadge 0x8008, 4
    VMStackPush 0x8008
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00AE
    ActorSetGPosition 0, 9, 0, 84, 1
    VMStackPushFlag EVENT_FLAG_DRIFTVEIL_CITY_GYM_HIDE_CLAY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00AE
    ActorSetGPosition 7, 11, 1, 72, 1

L_00AE:
    VMHalt

DriftveilCityGym_Event_FreightSetup:
    ActorsPauseAll
    DriftveilGymPrepareFreight
    FadeInBlack
    DriftveilGymCallFreight 0
    FadeWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Npc_LeaderClay:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    TrainerCardHasBadge 0x8008, 4
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02E9
    // "Harrumph! Kept me waitin', didn't ya, kid?[f000]븁\u0000\nAll right, time to see what\nya can do![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_HarrumphKeptWaitinDidnt, 7, 0, 0
    ActorMessageClose
    WorkSetConst 0x8021, 0
    GameGetDifficulty 0x8021
    VMStackPush 0x8021
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_011C
    CallTrainerBattle TRAINER_LEADER_CLAY_2, 0, 0
    VMJump L_0124

L_011C:
    CallTrainerBattle TRAINER_LEADER_CLAY, 0, 0

L_0124:
    WorkSetConst 0x8021, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0149
    CallTrainerBattleEnd
    VMJump L_014B

L_0149:
    CallTrainerLose

L_014B:
    // "Phew...\nYou're really somethin'![f000]븁\u0000\nLi'l whippersnapper Trainers\nwho pack a real punch keep[f000]븀\u0000\nshowin' up one after another.[f000]븁\u0000\nMrmph.\nHere! Take this![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_PhewYoureReallySomethin, 7, 0, 0
    ActorMessageClose
    TrainerCardSaveGymVictoryParty 4
    TrainerCardAddBadge 4
    MEPlay SEQ_ME_BADGE
    WorkSetConst 0x8022, 0
    TrainerCardGetSex 0x8022
    VMStackPush 0x8022
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_018C
    PlayFieldEffect FIELD_3D_CUTIN_BADGE_QUAKE_MALE
    VMJump L_0190

L_018C:
    PlayFieldEffect FIELD_3D_CUTIN_BADGE_QUAKE_FEMALE

L_0190:
    MEWait
    WorkSetConst 0x8022, 0
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000 received the Quake Badge\nfrom Clay![f000]븁\u0000"
    SystemMessage DriftveilCityGym_Text_ReceivedQuakeBadgeFrom, 0
    SystemMessageClose
    // "So this is yer fifth Badge, huh?[f000]븁\u0000\nIf that's so, Pokémon up to Lv. 60\nwill obey ya.[f000]븁\u0000\nHere!\nTake this, too![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_YerFifthBadgeHuh, 7, 0, 0
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 405
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    TrainerFlagSet TRAINER_WORKER_MAYNARD
    TrainerFlagSet TRAINER_WORKER_PASQUAL
    TrainerFlagSet TRAINER_WORKER_TIBOR
    TrainerFlagSet TRAINER_WORKER_NIEL
    TrainerFlagSet TRAINER_WORKER_TAVARIUS
    TrainerFlagSet TRAINER_WORKER_NOEL
    TrainerFlagSet TRAINER_WORKER_FRIEDRICH
    FlagSet EVENT_FLAG_BEAT_CLAY_DRIFTVEIL_GYM
    ActorCommandExec 7, DriftveilCityGym_Movement_LeaderClay_Npc7_1
    ActorCommandWait
    VMSleep 30
    PlayerGetDirection 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_0216
    VMJump L_0224

L_0216:
    ActorCommandExec 7, DriftveilCityGym_Movement_LeaderClay_Npc7_2
    VMJump L_0245

L_0224:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_0237
    VMJump L_0245

L_0237:
    ActorCommandExec 7, DriftveilCityGym_Movement_LeaderClay_Npc7_3
    VMJump L_0245

L_0245:
    ActorCommandWait
    // "Well, I suppose...\nCome thisaway![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_WellSupposeComeThisaway, 7, 0, 0
    ActorMessageClose
    ActorCommandExec 7, DriftveilCityGym_Movement_LeaderClay_Npc7_4
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_0270
    VMJump L_028C

L_0270:
    ActorCommandExec 255, DriftveilCityGym_Movement_LeaderClay_Player
    ActorCommandWait
    VMSleep 10
    ActorCommandExec 255, DriftveilCityGym_Movement_LeaderClay_Npc7_2
    VMJump L_02B1

L_028C:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_029F
    VMJump L_02B1

L_029F:
    VMSleep 10
    ActorCommandExec 255, DriftveilCityGym_Movement_LeaderClay_Npc7_4
    VMJump L_02B1

L_02B1:
    ActorCommandWait
    FadeOutBlack
    DriftveilGymCallFreight 2
    FadeWait
    SEPlay SEQ_SE_FLD_59
    VMSleep 40
    SEStop
    SEPlay SEQ_SE_FLD_59
    VMSleep 40
    SEStop
    SEPlay SEQ_SE_FLD_59
    RTReserveScript SCRIPT_ID(DriftveilCityGym2_Event_LiftArriveClay)
    MapChangeCore ZONE_DRIFTVEIL_CITY_GYM_2, 6, 0, 4, 1
    VMJump L_0322

L_02E9:
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0312
    // "Clay: Mrrmph! You, huh?\nRemember what I done told ya?[f000]븁\u0000\nIf ya think ya can go, go wherever,\nand if ya think ya can do somethin',[f000]븀\u0000\nkeep doin' it.[f000]븁\u0000\nDo things how ya want!\nDecide yer own limits."
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_ClayMrrmphHuhRemember, 7, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0322

L_0312:
    // "I don't know how much potential ya got,\nbut if ya think ya can go, go wherever,[f000]븀\u0000\nand if ya think ya can do somethin',[f000]븀\u0000\nkeep doin' it.[f000]븁\u0000\nDo things how ya want!\nDecide yer own limits."
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_DontKnowHowMuch, 7, 0, 0
    LastKeyWait
    ActorMessageClose

L_0322:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Npc_Guide:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    TrainerCardHasBadge 0x8008, 4
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03B4
    VMStackPushFlag EVENT_FLAG_DRIFTVEIL_CITY_GYM_TALKED_TO_GUIDE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03A0
    // "Welcome to the Driftveil Gym!\nThis is for you![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_WelcomeDriftveilGym, 0, 0
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 30
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "Gym Leader Clay uses\nGround-type Pokémon![f000]븁\u0000\nWell, just between you and me,\nGround-type Pokémon aren't good against[f000]븀\u0000\nWater-type attacks.[f000]븁\u0000\nThey also don't like Grass-\nor Ice-type attacks![f000]븁\u0000\nOh, and in this Gym, the area you\nwalk on will light up.[f000]븁\u0000\nWhere you've been is a hint\nfor where you need to go!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_GymLeaderClayUses, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_GYM_TALKED_TO_GUIDE
    VMJump L_03AE

L_03A0:
    // "Gym Leader Clay uses\nGround-type Pokémon![f000]븁\u0000\nWell, just between you and me,\nGround-type Pokémon aren't good against[f000]븀\u0000\nWater-type attacks.[f000]븁\u0000\nThey also don't like Grass-\nor Ice-type attacks![f000]븁\u0000\nOh, and in this Gym, the area you\nwalk on will light up.[f000]븁\u0000\nWhere you've been is a hint\nfor where you need to go!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_GymLeaderClayUses, 0, 0
    LastKeyWait
    ActorMessageClose

L_03AE:
    VMJump L_03C2

L_03B4:
    // "Every now and again, I hope you look at\nthe Quake Badge you won here and[f000]븀\u0000\nremember your battle with Clay!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_EveryNowAgainHope, 0, 0
    LastKeyWait
    ActorMessageClose

L_03C2:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Bg_ElevatorSwitchA:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    VMCall L_04B0
    SEPlay SEQ_SE_FLD_61
    SEWait
    VMCall L_04C2
    DriftveilGymCallElevator 0, 0
    VMCall L_058C
    DriftveilGymCallElevator 0, 1
    VMCall L_0656
    SEWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Bg_ElevatorSwitchB:
    ActorsPauseAll
    WorkSetConst 0x8020, 1
    VMCall L_04B0
    SEPlay SEQ_SE_FLD_61
    SEWait
    VMCall L_04C2
    DriftveilGymCallElevator 1, 0
    VMCall L_058C
    DriftveilGymCallElevator 1, 1
    VMCall L_0656
    SEWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Bg_ElevatorSwitchC:
    ActorsPauseAll
    WorkSetConst 0x8020, 2
    VMCall L_04B0
    SEPlay SEQ_SE_FLD_61
    SEWait
    VMCall L_04C2
    DriftveilGymCallElevator 2, 0
    VMCall L_058C
    DriftveilGymCallElevator 2, 1
    VMCall L_0656
    SEWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Bg_ElevatorSwitchD:
    ActorsPauseAll
    WorkSetConst 0x8020, 3
    VMCall L_04B0
    SEPlay SEQ_SE_FLD_61
    SEWait
    VMCall L_04C2
    DriftveilGymCallElevator 3, 0
    VMCall L_058C
    DriftveilGymCallElevator 3, 1
    VMCall L_0656
    SEWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_04B0:
    SEPlay SEQ_SE_MESSAGE
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000 pressed the\nswitch on the elevator!"
    InfoMessage DriftveilCityGym_Text_PressedSwitchElevator, 2
    MessageWaitAdvance
    MessageWindowCloseAll
    VMReturn

L_04C2:
    EvCameraInit
    EvCameraUnbind
    WorkCmpConst 0x8020, 0
    VMJumpIf CMP_EQ, L_04D9
    VMJump L_04F7

L_04D9:
    EvCameraMoveTo 10840, 0, 0xed000, 0x110000, 0xc6000, 0x1be000, 30
    VMJump L_058A

L_04F7:
    WorkCmpConst 0x8020, 1
    VMJumpIf CMP_EQ, L_050A
    VMJump L_0528

L_050A:
    EvCameraMoveTo 10840, 0, 0xed000, 0x2f0000, 0xc6000, 0x1be000, 30
    VMJump L_058A

L_0528:
    WorkCmpConst 0x8020, 2
    VMJumpIf CMP_EQ, L_053B
    VMJump L_0559

L_053B:
    EvCameraMoveTo 10840, 0, 0xed000, 0x110000, 0xc6000, 0x3ce000, 30
    VMJump L_058A

L_0559:
    WorkCmpConst 0x8020, 3
    VMJumpIf CMP_EQ, L_056C
    VMJump L_058A

L_056C:
    EvCameraMoveTo 10840, 0, 0xed000, 0x2f0000, 0xc6000, 0x3ce000, 30
    VMJump L_058A

L_058A:
    VMReturn

L_058C:
    EvCameraWait
    LastKeyWait
    WorkCmpConst 0x8020, 0
    VMJumpIf CMP_EQ, L_05A3
    VMJump L_05C1

L_05A3:
    EvCameraMoveTo 9688, 0, 0xed000, 0x118000, 0, 0x1d8000, 30
    VMJump L_0654

L_05C1:
    WorkCmpConst 0x8020, 1
    VMJumpIf CMP_EQ, L_05D4
    VMJump L_05F2

L_05D4:
    EvCameraMoveTo 9688, 0, 0xed000, 0x2f8000, 0, 0x1d8000, 30
    VMJump L_0654

L_05F2:
    WorkCmpConst 0x8020, 2
    VMJumpIf CMP_EQ, L_0605
    VMJump L_0623

L_0605:
    EvCameraMoveTo 9688, 0, 0xed000, 0x118000, 0, 0x3e8000, 30
    VMJump L_0654

L_0623:
    WorkCmpConst 0x8020, 3
    VMJumpIf CMP_EQ, L_0636
    VMJump L_0654

L_0636:
    EvCameraMoveTo 9688, 0, 0xed000, 0x2f8000, 0, 0x3e8000, 30
    VMJump L_0654

L_0654:
    VMReturn

L_0656:
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    VMReturn

DriftveilCityGym_Bg_ElevatorSwitchToLift:
    ActorsPauseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_FLD_61
    // "[f000]Ā\u0001\u0000 pressed the\nswitch on the elevator!"
    InfoMessage DriftveilCityGym_Text_PressedSwitchElevator, 2
    SEWait
    MessageWaitAdvance
    MessageWindowCloseAll
    FadeOutBlack
    DriftveilGymCallFreight 1
    FadeWait
    RTReserveScript SCRIPT_ID(DriftveilCityGym2_Event_LiftArrive)
    MapChangeCore ZONE_DRIFTVEIL_CITY_GYM_2, 8, 0, 4, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Movement_LeaderClay_Player:
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_UP_6F, 1
    MoveEnd

DriftveilCityGym_Movement_LeaderClay_Npc7_4:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

DriftveilCityGym_Movement_WorkerTavarius_Worker26:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

DriftveilCityGym_Movement_WorkerNoel_Worker26_3:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    VMStackMul
    VMNop2
    PokemonPartyGetSpecies 0, 13
    VMHalt
    PokemonPartyGetSpecies 0, 12
    VMHalt
    .byte 0xfe
    .balign 4, 0

DriftveilCityGym_Movement_WorkerNoel_Worker26_4:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    MoveEnd
    VMStackMul
    VMHalt
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 3
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 3
    MoveEnd

DriftveilCityGym_Movement_WorkerNoel_Worker26_5:
    Move MOVEMENT_WALK_RIGHT_8F, 3
    MoveEnd

DriftveilCityGym_Movement_WorkerFriedrich_Worker26:
    Move MOVEMENT_WALK_LEFT_8F, 3
    MoveEnd

DriftveilCityGym_Movement_WorkerTibor_Player:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

DriftveilCityGym_Movement_WorkerTavarius_Player:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

DriftveilCityGym_Movement_WorkerNoel_Player:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

DriftveilCityGym_Movement_WorkerNoel_Worker26_2:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

DriftveilCityGym_Movement_WorkerNoel_Worker26_6:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

DriftveilCityGym_Movement_LeaderClay_Npc7_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

DriftveilCityGym_Movement_LeaderClay_Npc7_3:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

DriftveilCityGym_Movement_LeaderClay_Npc7_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

DriftveilCityGym_Movement_WorkerNoel_Worker26_1:
    Move MOVEMENT_SET_ANIM10_3, 1
    MoveEnd

DriftveilCityGym_Npc_WorkerNoel:
    ActorsPauseAll
    VMStackPush EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_NOEL_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_07C4
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ActorCommandExec 6, DriftveilCityGym_Movement_WorkerNoel_Worker26_1
    TrainerBGMPlayPush TRAINER_WORKER_NOEL
    ActorCommandWait
    // "My Pokémon dig because they\nbelieve they're gonna find something,[f000]븀\u0000\nand they battle because they believe[f000]븀\u0000\nthey're gonna win![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_PokemonDigBecauseThey, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_WORKER_NOEL, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_07A8
    CallTrainerBattleEnd
    VMJump L_07AA

L_07A8:
    CallTrainerLose

L_07AA:
    // "Clay's awesome!\nHe can just tell if minerals will be there![f000]븁\u0000\nGot it? Another way to say it is\nthat Clay will be wherever[f000]븀\u0000\nthere are oodles of ores!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_ClaysAwesomeHeCan, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_NOEL_STATE, 1
    VMJump L_07D8

L_07C4:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Clay's awesome!\nHe can just tell if minerals will be there![f000]븁\u0000\nGot it? Another way to say it is\nthat Clay will be wherever[f000]븀\u0000\nthere are oodles of ores!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_ClaysAwesomeHeCan, 0, 0
    LastKeyWait
    ActorMessageClose

L_07D8:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Trigger_WorkerNoel:
    ActorsPauseAll
    ActorCommandExec 6, DriftveilCityGym_Movement_WorkerNoel_Worker26_1
    TrainerBGMPlayPush TRAINER_WORKER_NOEL
    ActorCommandWait
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    PlayerGetGPosition 0x8023, 0x8024
    WorkCmpConst 0x8023, 5
    VMJumpIf CMP_EQ, L_0813
    VMJump L_0821

L_0813:
    ActorCommandExec 6, DriftveilCityGym_Movement_WorkerNoel_Worker26_2
    VMJump L_088C

L_0821:
    WorkCmpConst 0x8023, 6
    VMJumpIf CMP_EQ, L_0834
    VMJump L_0842

L_0834:
    ActorCommandExec 6, DriftveilCityGym_Movement_WorkerNoel_Worker26_3
    VMJump L_088C

L_0842:
    WorkCmpConst 0x8023, 7
    VMJumpIf CMP_EQ, L_0855
    VMJump L_0863

L_0855:
    ActorCommandExec 6, DriftveilCityGym_Movement_WorkerNoel_Worker26_4
    VMJump L_088C

L_0863:
    WorkCmpConst 0x8023, 8
    VMJumpIf CMP_EQ, L_0876
    VMJump L_0884

L_0876:
    ActorCommandExec 6, DriftveilCityGym_Movement_WorkerNoel_Worker26_5
    VMJump L_088C

L_0884:
    ActorCommandExec 6, DriftveilCityGym_Movement_WorkerNoel_Worker26_6

L_088C:
    ActorCommandWait
    ActorCommandExec 255, DriftveilCityGym_Movement_WorkerNoel_Player
    ActorCommandWait
    // "My Pokémon dig because they\nbelieve they're gonna find something,[f000]븀\u0000\nand they battle because they believe[f000]븀\u0000\nthey're gonna win![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_PokemonDigBecauseThey, 6, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_WORKER_NOEL, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_08CD
    CallTrainerBattleEnd
    VMJump L_08CF

L_08CD:
    CallTrainerLose

L_08CF:
    // "Clay's awesome!\nHe can just tell if minerals will be there![f000]븁\u0000\nGot it? Another way to say it is\nthat Clay will be wherever[f000]븀\u0000\nthere are oodles of ores!"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_ClaysAwesomeHeCan, 6, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_NOEL_STATE, 1
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Npc_WorkerTavarius:
    ActorsPauseAll
    VMStackPush EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_TAVARIUS_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_096F
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ActorCommandExec 1, DriftveilCityGym_Movement_WorkerNoel_Worker26_1
    TrainerBGMPlayPush TRAINER_WORKER_TAVARIUS
    ActorCommandWait
    // "The one you meet when you get on this\nconveyor is none other than me![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_OneMeetWhenGet, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_WORKER_TAVARIUS, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0953
    CallTrainerBattleEnd
    VMJump L_0955

L_0953:
    CallTrainerLose

L_0955:
    // "Have you used the elevator?[f000]븁\u0000\nIf you get on the elevator,\nyou can figure out where you[f000]븀\u0000\nhaven't been, right?"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_HaveUsedElevatorIf, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_TAVARIUS_STATE, 1
    VMJump L_0983

L_096F:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Have you used the elevator?[f000]븁\u0000\nIf you get on the elevator,\nyou can figure out where you[f000]븀\u0000\nhaven't been, right?"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_HaveUsedElevatorIf, 0, 0
    LastKeyWait
    ActorMessageClose

L_0983:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Trigger_WorkerTavarius:
    ActorsPauseAll
    ActorCommandExec 1, DriftveilCityGym_Movement_WorkerNoel_Worker26_1
    TrainerBGMPlayPush TRAINER_WORKER_TAVARIUS
    ActorCommandWait
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    PlayerGetGPosition 0x8025, 0x8026
    WorkCmpConst 0x8026, 61
    VMJumpIf CMP_EQ, L_09BE
    VMJump L_09CC

L_09BE:
    ActorCommandExec 1, DriftveilCityGym_Movement_WorkerTavarius_Worker26
    VMJump L_09D4

L_09CC:
    ActorCommandExec 1, DriftveilCityGym_Movement_WorkerNoel_Worker26_6

L_09D4:
    ActorCommandWait
    ActorCommandExec 255, DriftveilCityGym_Movement_WorkerTavarius_Player
    ActorCommandWait
    // "The one you meet when you get on this\nconveyor is none other than me![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_OneMeetWhenGet, 1, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_WORKER_TAVARIUS, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0A15
    CallTrainerBattleEnd
    VMJump L_0A17

L_0A15:
    CallTrainerLose

L_0A17:
    // "Have you used the elevator?[f000]븁\u0000\nIf you get on the elevator,\nyou can figure out where you[f000]븀\u0000\nhaven't been, right?"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_HaveUsedElevatorIf, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_TAVARIUS_STATE, 1
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8025, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Npc_WorkerTibor:
    ActorsPauseAll
    VMStackPush EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_TIBOR_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0AB7
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ActorCommandExec 2, DriftveilCityGym_Movement_WorkerNoel_Worker26_1
    TrainerBGMPlayPush TRAINER_WORKER_TIBOR
    ActorCommandWait
    // "I have a riddle for you!\nDo you know what is distant but close?[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_HaveRiddleKnowWhat, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_WORKER_TIBOR, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0A9B
    CallTrainerBattleEnd
    VMJump L_0A9D

L_0A9B:
    CallTrainerLose

L_0A9D:
    // "Something distant but close...[f000]븁\u0000\nI'm talking about Clay, who is near here\nbut is rather reserved.[f000]븁\u0000\nSorry... I think you were expecting\nsomething more interesting!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_SomethingDistantButClose, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_TIBOR_STATE, 1
    VMJump L_0ACB

L_0AB7:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Something distant but close...[f000]븁\u0000\nI'm talking about Clay, who is near here\nbut is rather reserved.[f000]븁\u0000\nSorry... I think you were expecting\nsomething more interesting!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_SomethingDistantButClose, 0, 0
    LastKeyWait
    ActorMessageClose

L_0ACB:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Trigger_WorkerTibor:
    ActorsPauseAll
    ActorCommandExec 2, DriftveilCityGym_Movement_WorkerNoel_Worker26_1
    TrainerBGMPlayPush TRAINER_WORKER_TIBOR
    ActorCommandWait
    ActorCommandExec 255, DriftveilCityGym_Movement_WorkerTibor_Player
    ActorCommandWait
    // "I have a riddle for you!\nDo you know what is distant but close?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_HaveRiddleKnowWhat, 2, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_WORKER_TIBOR, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0B20
    CallTrainerBattleEnd
    VMJump L_0B22

L_0B20:
    CallTrainerLose

L_0B22:
    // "Something distant but close...[f000]븁\u0000\nI'm talking about Clay, who is near here\nbut is rather reserved.[f000]븁\u0000\nSorry... I think you were expecting\nsomething more interesting!"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_SomethingDistantButClose, 2, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_TIBOR_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Npc_WorkerNiel:
    ActorsPauseAll
    VMStackPush EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_NIEL_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0BB6
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ActorCommandExec 3, DriftveilCityGym_Movement_WorkerNoel_Worker26_1
    TrainerBGMPlayPush TRAINER_WORKER_NIEL
    ActorCommandWait
    // "Just because you work hard doesn't\nmean you're gonna get what you want![f000]븁\u0000\nBut if you don't work hard,\nthere are many things you can't do.[f000]븁\u0000\nLet me show you how tough\nmy hard work has made me![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_JustBecauseWorkHard, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_WORKER_NIEL, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0B9A
    CallTrainerBattleEnd
    VMJump L_0B9C

L_0B9A:
    CallTrainerLose

L_0B9C:
    // "Driftveil City's Pokémon Gym is soaked in\nthe sweat and tears of the Pokémon that[f000]븀\u0000\nworked so hard to dig it out of the rock.[f000]븀\u0000\nSo...well...it smells kinda funny!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_DriftveilCitysPokemonGym, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_NIEL_STATE, 1
    VMJump L_0BCA

L_0BB6:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Driftveil City's Pokémon Gym is soaked in\nthe sweat and tears of the Pokémon that[f000]븀\u0000\nworked so hard to dig it out of the rock.[f000]븀\u0000\nSo...well...it smells kinda funny!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_DriftveilCitysPokemonGym, 0, 0
    LastKeyWait
    ActorMessageClose

L_0BCA:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Trigger_WorkerNiel:
    ActorsPauseAll
    ActorCommandExec 3, DriftveilCityGym_Movement_WorkerNoel_Worker26_1
    TrainerBGMPlayPush TRAINER_WORKER_NIEL
    ActorCommandWait
    ActorCommandExec 3, DriftveilCityGym_Movement_WorkerNoel_Worker26_5
    ActorCommandWait
    // "Just because you work hard doesn't\nmean you're gonna get what you want![f000]븁\u0000\nBut if you don't work hard,\nthere are many things you can't do.[f000]븁\u0000\nLet me show you how tough\nmy hard work has made me![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_JustBecauseWorkHard, 3, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_WORKER_NIEL, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0C1F
    CallTrainerBattleEnd
    VMJump L_0C21

L_0C1F:
    CallTrainerLose

L_0C21:
    // "Driftveil City's Pokémon Gym is soaked in\nthe sweat and tears of the Pokémon that[f000]븀\u0000\nworked so hard to dig it out of the rock.[f000]븀\u0000\nSo...well...it smells kinda funny!"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_DriftveilCitysPokemonGym, 3, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_NIEL_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Npc_WorkerPasqual:
    ActorsPauseAll
    VMStackPush EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_PASQUAL_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0CB5
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ActorCommandExec 4, DriftveilCityGym_Movement_WorkerNoel_Worker26_1
    TrainerBGMPlayPush TRAINER_WORKER_PASQUAL
    ActorCommandWait
    // "Me and my Pokémon are\nprofessional tunnelers![f000]븁\u0000\nMy Pokémon can't be outdug\nor outburrowed! We have no rival![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_PokemonProfessionalTunnelersPokemon, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_WORKER_PASQUAL, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0C99
    CallTrainerBattleEnd
    VMJump L_0C9B

L_0C99:
    CallTrainerLose

L_0C9B:
    // "Drilbur and Excadrill know the move\nDrill Run![f000]븁\u0000\nWhen I order them to use that move,\nI get all wound up!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_DrilburExcadrillKnowMove, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_PASQUAL_STATE, 1
    VMJump L_0CC9

L_0CB5:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Drilbur and Excadrill know the move\nDrill Run![f000]븁\u0000\nWhen I order them to use that move,\nI get all wound up!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_DrilburExcadrillKnowMove, 0, 0
    LastKeyWait
    ActorMessageClose

L_0CC9:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Trigger_WorkerPasqual:
    ActorsPauseAll
    ActorCommandExec 4, DriftveilCityGym_Movement_WorkerNoel_Worker26_1
    TrainerBGMPlayPush TRAINER_WORKER_PASQUAL
    ActorCommandWait
    ActorCommandExec 255, DriftveilCityGym_Movement_WorkerTavarius_Player
    ActorCommandWait
    // "Me and my Pokémon are\nprofessional tunnelers![f000]븁\u0000\nMy Pokémon can't be outdug\nor outburrowed! We have no rival![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_PokemonProfessionalTunnelersPokemon, 4, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_WORKER_PASQUAL, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0D1E
    CallTrainerBattleEnd
    VMJump L_0D20

L_0D1E:
    CallTrainerLose

L_0D20:
    // "Drilbur and Excadrill know the move\nDrill Run![f000]븁\u0000\nWhen I order them to use that move,\nI get all wound up!"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_DrilburExcadrillKnowMove, 4, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_PASQUAL_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Npc_WorkerMaynard:
    ActorsPauseAll
    VMStackPush EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_MAYNARD_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0DB4
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ActorCommandExec 5, DriftveilCityGym_Movement_WorkerNoel_Worker26_1
    TrainerBGMPlayPush TRAINER_WORKER_MAYNARD
    ActorCommandWait
    // "Here in the darkness...[f000]븁\u0000\nI proceeded step by step\nwhile feeling my Pokémon's every breath![f000]븁\u0000\nI'll show you the power of the bonds\nmy Pokémon and I built in this way![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_HereDarknessProceededStep, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_WORKER_MAYNARD, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0D98
    CallTrainerBattleEnd
    VMJump L_0D9A

L_0D98:
    CallTrainerLose

L_0D9A:
    // "Isn't darkness great?[f000]븁\u0000\nIt's the space of dreams where\nyou don't know what's even there!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_IsntDarknessGreatIts, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_MAYNARD_STATE, 1
    VMJump L_0DC8

L_0DB4:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Isn't darkness great?[f000]븁\u0000\nIt's the space of dreams where\nyou don't know what's even there!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_IsntDarknessGreatIts, 0, 0
    LastKeyWait
    ActorMessageClose

L_0DC8:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Trigger_WorkerMaynard:
    ActorsPauseAll
    ActorCommandExec 5, DriftveilCityGym_Movement_WorkerNoel_Worker26_1
    TrainerBGMPlayPush TRAINER_WORKER_MAYNARD
    ActorCommandWait
    ActorCommandExec 255, DriftveilCityGym_Movement_WorkerTibor_Player
    ActorCommandWait
    // "Here in the darkness...[f000]븁\u0000\nI proceeded step by step\nwhile feeling my Pokémon's every breath![f000]븁\u0000\nI'll show you the power of the bonds\nmy Pokémon and I built in this way![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_HereDarknessProceededStep, 5, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_WORKER_MAYNARD, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0E1D
    CallTrainerBattleEnd
    VMJump L_0E1F

L_0E1D:
    CallTrainerLose

L_0E1F:
    // "Isn't darkness great?[f000]븁\u0000\nIt's the space of dreams where\nyou don't know what's even there!"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_IsntDarknessGreatIts, 5, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_MAYNARD_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Npc_WorkerFriedrich:
    ActorsPauseAll
    VMStackPush EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_FRIEDRICH_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0EB3
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ActorCommandExec 8, DriftveilCityGym_Movement_WorkerNoel_Worker26_1
    TrainerBGMPlayPush TRAINER_WORKER_FRIEDRICH
    ActorCommandWait
    // "When I say dig,\nyou say, “How low?\"[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_WhenSayDigSay, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_WORKER_FRIEDRICH, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0E97
    CallTrainerBattleEnd
    VMJump L_0E99

L_0E97:
    CallTrainerLose

L_0E99:
    // "Life is filled with pitfalls!\nIf you fall in, do your best to crawl out!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_LifeFilledPitfallsIf, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_FRIEDRICH_STATE, 1
    VMJump L_0EC7

L_0EB3:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Life is filled with pitfalls!\nIf you fall in, do your best to crawl out!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_LifeFilledPitfallsIf, 0, 0
    LastKeyWait
    ActorMessageClose

L_0EC7:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym_Trigger_WorkerFriedrich:
    ActorsPauseAll
    ActorCommandExec 8, DriftveilCityGym_Movement_WorkerNoel_Worker26_1
    TrainerBGMPlayPush TRAINER_WORKER_FRIEDRICH
    ActorCommandWait
    ActorCommandExec 8, DriftveilCityGym_Movement_WorkerFriedrich_Worker26
    ActorCommandWait
    // "When I say dig,\nyou say, “How low?\"[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_WhenSayDigSay, 8, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_WORKER_FRIEDRICH, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0F1C
    CallTrainerBattleEnd
    VMJump L_0F1E

L_0F1C:
    CallTrainerLose

L_0F1E:
    // "Life is filled with pitfalls!\nIf you fall in, do your best to crawl out!"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym_Text_LifeFilledPitfallsIf, 8, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_GYM_WORKER_FRIEDRICH_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
