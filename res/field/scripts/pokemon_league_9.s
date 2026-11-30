#include "asm/field_script.inc"
#include "text/script/pokemon_league_9.h"

// Script plugin 3, from the zones that use this file

    ScriptEntry PokemonLeague9_Trigger_ChampionEntrance
    ScriptEntry PokemonLeague9_Npc_IrisBattle
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0

PokemonLeague9_Trigger_ChampionEntrance:
    ActorsPauseAll
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0093
    VMSleep 30
    // "Welcome, challenger![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague9_Text_WelcomeChallenger, 0, 1, 0
    MessageWindowCloseAll
    CallChampionChangeEvent
    HideChampionActorShadow 0
    HideChampionActorShadow 255
    SEPlay SEQ_SE_SW_CHAMPIRIS_01
    VMSleep 60
    ActorCommandExec 0, PokemonLeague9_Movement_ChampionEntrance_Npc0
    ActorCommandWait
    // "I've been waiting for this!"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague9_Text_IveBeenWaiting, 0, 1, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_LOCAL_01, 1
    VMJump L_00A1

L_0093:
    // "Whaa?!\nWhere are you going?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague9_Text_WhaaWhereGoing, 0, 1, 0
    MessageWindowCloseAll

L_00A1:
    ActorCommandExec 255, PokemonLeague9_Movement_ChampionEntrance_Player
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokemonLeague9_Npc_IrisBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    FunfestBGMReturn
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 10317, 0, 0x72000, 0x108000, 0xd00cf, 0x31b000, 60
    PlayerGetDirection 0x8010
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_00EE
    VMJump L_00FC

L_00EE:
    ActorCommandExec 255, PokemonLeague9_Movement_IrisBattle_Player_1
    VMJump L_013E

L_00FC:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_010F
    VMJump L_011D

L_010F:
    ActorCommandExec 255, PokemonLeague9_Movement_IrisBattle_Player_2
    VMJump L_013E

L_011D:
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_0130
    VMJump L_013E

L_0130:
    ActorCommandExec 255, PokemonLeague9_Movement_IrisBattle_Player_3
    VMJump L_013E

L_013E:
    VMSleep 24
    ActorWalkRoute 0, 18, 40, 0, 8, 0
    EvCameraWait
    ActorCommandWait
    EvCameraEnd
    ActorCommandExec 0, PokemonLeague9_Movement_IrisBattle_Npc0_1
    ActorCommandWait
    VMSleep 30
    SetChampionRoomOpen
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01FF
    // "Know what?[f000]븁\u0000\nI really look forward to having\nserious battles with strong Trainers![f000]븁\u0000\nI mean, come on! The Trainers who\nmake it here are Trainers who desire[f000]븀\u0000\nvictory with every fiber of their being![f000]븁\u0000\nAnd they are battling alongside\nPokémon that have been through[f000]븀\u0000\ncountless difficult battles![f000]븁\u0000\nIf I battle with people like that,\nnot only will I get stronger,[f000]븀\u0000\nmy Pokémon will, too![f000]븁\u0000\nAnd we'll get to know\neach other even better![f000]븁\u0000\nOK! Brace yourself![f000]븁\u0000\nI'm Iris, the Pokémon League Champion,\nand I'm going to defeat you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague9_Text_KnowWhatReallyLook, 0, 1, 0
    MessageWindowCloseAll
    ActorCommandExec 0, PokemonLeague9_Movement_IrisBattle_Npc0_2
    ActorCommandExec 255, PokemonLeague9_Movement_IrisBattle_Player_4
    ActorCommandWait
    WorkSetConst 0x8027, 0
    GameGetDifficulty 0x8027
    VMStackPush 0x8027
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01C4
    CallTrainerBattle TRAINER_CHAMPION_IRIS_3, 0, 0
    VMJump L_01CC

L_01C4:
    CallTrainerBattle TRAINER_CHAMPION_IRIS, 0, 0

L_01CC:
    WorkSetConst 0x8027, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01F7
    VMCall L_036B
    CallTrainerBattleEnd
    VMJump L_01F9

L_01F7:
    CallTrainerLose

L_01F9:
    VMJump L_027F

L_01FF:
    // "The Trainers who come here\nare Trainers who desire victory[f000]븀\u0000\nwith every fiber of their being![f000]븁\u0000\nAnd they are battling alongside\nPokémon that have been through[f000]븀\u0000\ncountless difficult battles![f000]븁\u0000\nIf I battle with people like that,\nnot only will I get stronger,[f000]븀\u0000\nmy Pokémon will, too![f000]븁\u0000\nAnd we'll get to know\neach other even better![f000]븁\u0000\nOK! Brace yourself![f000]븁\u0000\nI'm Iris, the Pokémon League Champion,\nand I'm going to defeat you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague9_Text_TrainersWhoComeHere, 0, 1, 0
    MessageWindowCloseAll
    ActorCommandExec 0, PokemonLeague9_Movement_IrisBattle_Npc0_2
    ActorCommandExec 255, PokemonLeague9_Movement_IrisBattle_Player_4
    ActorCommandWait
    WorkSetConst 0x8028, 0
    GameGetDifficulty 0x8028
    VMStackPush 0x8028
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_024A
    CallTrainerBattle TRAINER_CHAMPION_IRIS_4, 0, 0
    VMJump L_0252

L_024A:
    CallTrainerBattle TRAINER_CHAMPION_IRIS_2, 0, 0

L_0252:
    WorkSetConst 0x8028, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_027D
    VMCall L_036B
    CallTrainerBattleEnd
    VMJump L_027F

L_027D:
    CallTrainerLose

L_027F:
    VMSleep 8
    // "Iris: I'm upset I couldn't win![f000]븁\u0000\nBut you know what?\nMore than that, I'm happy![f000]븁\u0000\nI mean, come on.\nBy having a serious battle,[f000]븀\u0000\nyou and your Pokémon,[f000]븀\u0000\nand me and my Pokémon,[f000]븀\u0000\nwe all got to know one another[f000]븀\u0000\nbetter than before![f000]븁\u0000\nYep, we sure did!\nOK, let's go![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague9_Text_IrisImUpsetCouldnt, 0, 1, 0
    MessageWindowCloseAll
    EvCameraReturn 60
    ActorCommandExec 0, PokemonLeague9_Movement_IrisBattle_Npc0_3
    VMSleep 8
    ActorCommandExec 251, PokemonLeague9_Movement_IrisBattle_Npc0_3
    ActorCommandWait
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    CallChampionOpenEvent
    SEPlay SEQ_SE_SW_CHAMPIRIS_02
    SEPlay SEQ_SE_SW_CHAMPIRIS_06
    VMSleep 130
    SEPlay SEQ_SE_SW_CHAMPIRIS_03
    VMSleep 105
    SEPlay SEQ_SE_SW_CHAMPIRIS_04
    VMSleep 77
    SEPlay SEQ_SE_SW_CHAMPIRIS_05
    VMSleep 58
    VMSleep 16
    ActorCommandExec 0, PokemonLeague9_Movement_IrisBattle_Npc0_2
    VMSleep 8
    ActorCommandExec 251, PokemonLeague9_Movement_IrisBattle_Npc251_1
    ActorCommandWait
    // "OK! Go on ahead! Hurry![f000]븁\u0000"
    // "OK! Go on ahead! Hurry![f000]븁\u0000"
    ActorMessageGendered 1024, PokemonLeague9_Text_OkGoAheadHurry, PokemonLeague9_Text_OkGoAheadHurry_2, 0, 1, 0
    MessageWindowCloseAll
    ActorCommandExec 0, PokemonLeague9_Movement_IrisBattle_Npc0_4
    VMSleep 2
    ActorCommandExec 251, PokemonLeague9_Movement_IrisBattle_Npc0_4
    ActorCommandWait
    ActorCommandExec 0, PokemonLeague9_Movement_IrisBattle_Npc0_5
    VMSleep 6
    ActorCommandExec 251, PokemonLeague9_Movement_IrisBattle_Npc251_2
    ActorCommandWait
    ActorCommandExec 251, PokemonLeague9_Movement_IrisBattle_Npc251_3
    ActorCommandExec 255, PokemonLeague9_Movement_IrisBattle_Npc251_3
    VMSleep 2
    ActorCommandExec 0, PokemonLeague9_Movement_IrisBattle_Npc0_6
    ActorCommandWait
    ShowChampionActorShadow 0
    ShowChampionActorShadow 255
    ShowChampionActorShadow 251
    RTReserveScript SCRIPT_ID(PokemonLeague10_Event_HallOfFame)
    MapChangeWarp ZONE_POKEMON_LEAGUE_10, 8, 19, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_036B:
    ActorSetGPosition 255, 16, 13, 40, 3
    ActorCommandExec 255, PokemonLeague9_Movement_IrisBattle_Player_5
    ActorCommandWait
    TrainerCardGetSex 0x8026
    WorkCmpConst 0x8026, 0
    VMJumpIf CMP_EQ, L_0398
    VMJump L_03AC

L_0398:
    ActorNew 15, 40, 3, 251, 231, 0
    VMJump L_03D3

L_03AC:
    WorkCmpConst 0x8026, 1
    VMJumpIf CMP_EQ, L_03BF
    VMJump L_03D3

L_03BF:
    ActorNew 15, 40, 3, 251, 240, 0
    VMJump L_03D3

L_03D3:
    HideChampionActorShadow 251
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 10317, 0, 0x72000, 0x108000, 0xd00cf, 0x31b000, 1
    EvCameraWait
    VMReturn
    .balign 4, 0
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

PokemonLeague9_Movement_IrisBattle_Player_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PokemonLeague9_Movement_IrisBattle_Player_1:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 3
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PokemonLeague9_Movement_IrisBattle_Player_3:
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 21
    MoveEnd

PokemonLeague9_Movement_IrisBattle_Npc251_3:
    Move MOVEMENT_WALK_UP_8F, 21
    MoveEnd

PokemonLeague9_Movement_ChampionEntrance_Npc0:
    Move MOVEMENT_WALK_DOWN_8F, 4
    MoveEnd
    VMStackDiv
    VMNop2
    VMStackSub
    VMHalt
    FieldGetContinueFlag 1
    PokemonPartyGetSpecies 0, 13
    VMHalt
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PokemonLeague9_Movement_IrisBattle_Npc0_6:
    Move MOVEMENT_WALK_UP_8F, 20
    MoveEnd

PokemonLeague9_Movement_IrisBattle_Npc0_5:
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PokemonLeague9_Movement_IrisBattle_Npc0_4:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_16F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

PokemonLeague9_Movement_IrisBattle_Npc0_3:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PokemonLeague9_Movement_IrisBattle_Npc251_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PokemonLeague9_Movement_IrisBattle_Npc0_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PokemonLeague9_Movement_IrisBattle_Npc251_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

PokemonLeague9_Movement_ChampionEntrance_Player:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

PokemonLeague9_Movement_IrisBattle_Player_4:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

PokemonLeague9_Movement_IrisBattle_Npc0_2:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

PokemonLeague9_Movement_IrisBattle_Player_5:
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd
