#include "asm/field_script.inc"
#include "text/script/icirrus_city.h"

    ScriptEntry IcirrusCity_Sign_Town
    ScriptEntry IcirrusCity_Sign_FanClub
    ScriptEntry IcirrusCity_Sign_Gym
    ScriptEntry IcirrusCity_Npc_LassLegend
    ScriptEntry IcirrusCity_Npc_ParasolLadyTower
    ScriptEntry IcirrusCity_Npc_BackersLegend
    ScriptEntry IcirrusCity_Npc_BlackBeltBrycen
    ScriptEntry IcirrusCity_Npc_PlasmaTruth
    ScriptEntry IcirrusCity_Npc_PlasmaWorld
    ScriptEntry IcirrusCity_Npc_PlasmaSplicers
    ScriptEntry IcirrusCity_Npc_PlasmaIdeals
    ScriptEntry IcirrusCity_Npc_ParasolLadyWetlands
    ScriptEntry IcirrusCity_Trigger_GhetsisBattle
    ScriptEntry IcirrusCity_Init_Season
    ScriptEntriesEnd

IcirrusCity_Init_Season:
    WorkSetConst 0x8020, 0
    RTCGetSeason 0x8020
    WorkCmpConst EVENT_WORK_ICIRRUS_CITY_GHETSIS_BATTLE_STATE, 1
    VMJumpIf CMP_EQ, L_0057
    VMJump L_0076

L_0057:
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0070
    WorkSetConst EVENT_WORK_ICIRRUS_CITY_GHETSIS_BATTLE_STATE, 0

L_0070:
    VMJump L_010C

L_0076:
    WorkCmpConst EVENT_WORK_ICIRRUS_CITY_GHETSIS_BATTLE_STATE, 2
    VMJumpIf CMP_EQ, L_0089
    VMJump L_00A8

L_0089:
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_00A2
    WorkSetConst EVENT_WORK_ICIRRUS_CITY_GHETSIS_BATTLE_STATE, 0

L_00A2:
    VMJump L_010C

L_00A8:
    WorkCmpConst EVENT_WORK_ICIRRUS_CITY_GHETSIS_BATTLE_STATE, 3
    VMJumpIf CMP_EQ, L_00BB
    VMJump L_00DA

L_00BB:
    VMStackPush 0x8020
    VMStackPushConst 2
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_00D4
    WorkSetConst EVENT_WORK_ICIRRUS_CITY_GHETSIS_BATTLE_STATE, 0

L_00D4:
    VMJump L_010C

L_00DA:
    WorkCmpConst EVENT_WORK_ICIRRUS_CITY_GHETSIS_BATTLE_STATE, 4
    VMJumpIf CMP_EQ, L_00ED
    VMJump L_010C

L_00ED:
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0106
    WorkSetConst EVENT_WORK_ICIRRUS_CITY_GHETSIS_BATTLE_STATE, 0

L_0106:
    VMJump L_010C

L_010C:
    FlagReset EVENT_FLAG_0x09ff
    WorkSetConst 0x8020, 0
    VMHalt

IcirrusCity_Sign_Town:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Icirrus City\nSky Glittering with Flowers of Snow"
    MessagePlaceSign IcirrusCity_Text_IcirrusCitySkyGlittering, 1
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity_Sign_FanClub:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Fans of Everything Pokémon\nThe Pokémon Fan Club"
    MessagePlaceSign IcirrusCity_Text_FansEverythingPokemonPokemon, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity_Sign_Gym:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Former Icirrus City\nPokémon Gym"
    MessagePlaceSign IcirrusCity_Text_FormerIcirrusCityPokemon, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity_Npc_LassLegend:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The legendary Pokémon Reshiram\nshared its wisdom with the hero[f000]븀\u0000\nand defied foes with columns of fire.[f000]븁\u0000\nThe hero and that Pokémon were as\nclose as a parent and child.[f000]븁\u0000\nIt was indeed awe inspiring\nto see them!"
    // "The legendary Pokémon Zekrom\nshared its wisdom with the hero[f000]븀\u0000\nand defied foes with fierce lightning.[f000]븁\u0000\nThe hero and that Pokémon were as\nclose as a parent and child.[f000]븁\u0000\nIt was indeed awe inspiring\nto see them!"
    ActorMessageVersioned 1024, IcirrusCity_Text_LegendaryPokemonReshiramShared, IcirrusCity_Text_LegendaryPokemonZekromShared, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity_Npc_ParasolLadyTower:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Always, the tower looms,\ndisdainful of the wind and snow.[f000]븁\u0000\nPerhaps its presence is telling us\nnot to forget dreams and ideals..."
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_AlwaysTowerLoomsDisdainful, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity_Npc_BackersLegend:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The legendary Pokémon gave help\nto the hero who sought truth.[f000]븀\u0000\nBecause of that, a region was created.[f000]븁\u0000\nThen, when its physical form was lost,\nthe Pokémon became the Light Stone,[f000]븀\u0000\nwaiting patiently for a new hero.[f000]븁\u0000\nThe story I heard when I was little\nturned out to be true."
    // "The legendary Pokémon gave help\nto the hero who sought ideals.[f000]븀\u0000\nBecause of that, a region was created.[f000]븁\u0000\nThen, when its physical form was lost,\nthe Pokémon became the Dark Stone,[f000]븀\u0000\nwaiting patiently for a new hero.[f000]븁\u0000\nThe story I heard when I was little\nturned out to be true."
    ActorMessageVersioned 1024, IcirrusCity_Text_LegendaryPokemonGaveHelp, IcirrusCity_Text_LegendaryPokemonGaveHelp_2, 2, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity_Npc_BlackBeltBrycen:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Brycen has been surrounded by\nIce-type Pokémon and has trained in the[f000]븀\u0000\nmartial arts ever since he was a child.[f000]븁\u0000\nHe's become an action star\nusing that experience!"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_BrycenHasBeenSurrounded, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity_Npc_PlasmaTruth:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Truth! Ideals!\nTwo dragons!"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_TruthIdealsTwoDragons, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity_Npc_PlasmaWorld:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When one is divided, ♪\nthe world will broaden. ♪"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_WhenOneDividedWorld, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity_Npc_PlasmaSplicers:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Fused by splicers.\nDivided by splicers."
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_FusedBySplicersDivided, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity_Npc_PlasmaIdeals:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Truth and ideals.\nMove forward hand in hand. ♪"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_TruthIdealsMoveForward, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity_Npc_ParasolLadyWetlands:
    ActorsPauseAll
    WorkSetConst 0x8021, 0
    RTCGetSeason 0x8021
    VMStackPush 0x8021
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0287
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When the wetlands freeze, it's slippery.\nI wonder how wetland Pokémon manage?"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_WhenWetlandsFreezeIts, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_029B

L_0287:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If you walk in the wetlands, you might\nsurprise wild Pokémon into popping out!"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_IfWalkWetlandsMight, 0, 0
    LastKeyWait
    ActorMessageClose

L_029B:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity_Trigger_GhetsisBattle:
    ActorsPauseAll
    FlagReset EVENT_FLAG_ICIRRUS_CITY_HIDE_SHADOW_TRIAD_A
    FlagReset EVENT_FLAG_ICIRRUS_CITY_HIDE_SHADOW_TRIAD_B
    FlagReset EVENT_FLAG_ICIRRUS_CITY_HIDE_SHADOW_TRIAD_C
    ActorAdd 10
    ActorAdd 11
    ActorAdd 12
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    PlayerGetGPosition 0x8022, 0x8023
    WorkCmpConst 0x8023, 195
    VMJumpIf CMP_EQ, L_02E0
    VMJump L_030A

L_02E0:
    ActorSetGPosition 10, 219, 3, 195, 2
    ActorSetGPosition 11, 221, 3, 196, 2
    ActorSetGPosition 12, 221, 3, 195, 2
    VMJump L_0347

L_030A:
    WorkCmpConst 0x8023, 196
    VMJumpIf CMP_EQ, L_031D
    VMJump L_0347

L_031D:
    ActorSetGPosition 10, 219, 3, 196, 2
    ActorSetGPosition 11, 221, 3, 195, 2
    ActorSetGPosition 12, 221, 3, 196, 2
    VMJump L_0347

L_0347:
    ActorCommandExec 10, IcirrusCity_Movement_GhetsisBattle_Npc10_1
    ActorCommandExec 11, IcirrusCity_Movement_GhetsisBattle_Npc10_1
    ActorCommandExec 12, IcirrusCity_Movement_GhetsisBattle_Npc10_1
    ActorCommandWait
    ActorCommandExec 255, IcirrusCity_Movement_GhetsisBattle_Player_1
    ActorCommandWait
    BGMPlay SEQ_BGM_DARK_TRINITY
    VMStackPushFlag EVENT_FLAG_ICIRRUS_CITY_GHETSIS_BATTLE_DONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0398
    // "You...\nCongratulations.[f000]븁\u0000\nGhetsis won't do anything anymore...[f000]븁\u0000\nNo, to be more precise,\nhe can't do anything anymore...[f000]븁\u0000\nThat's why we won't forgive you.\nBattle us!"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_CongratulationsGhetsisWontAnything, 10, 0, 0
    FlagSet EVENT_FLAG_ICIRRUS_CITY_GHETSIS_BATTLE_DONE
    VMJump L_03A4

L_0398:
    // "Battle us!"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_BattleUs, 10, 0, 0

L_03A4:
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06C4
    VMCall L_070A
    // "I'll win! That is the only way\nto regain his lost heart![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_IllWinOnlyWay, 10, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 10, IcirrusCity_Movement_GhetsisBattle_Npc10_2
    ActorCommandWait
    CallTrainerBattle TRAINER_TEAM_PLASMA_SHADOW_5, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0400
    CallTrainerBattleEnd
    VMJump L_0408

L_0400:
    VMCall L_0792
    CallTrainerLose

L_0408:
    ActorCommandExec 10, IcirrusCity_Movement_GhetsisBattle_Npc10_3
    ActorCommandWait
    ActorDelete 10
    ActorCommandExec 11, IcirrusCity_Movement_GhetsisBattle_Npc10_3
    ActorCommandWait
    WorkCmpConst 0x8023, 195
    VMJumpIf CMP_EQ, L_0433
    VMJump L_0445

L_0433:
    ActorSetGPosition 11, 219, 3, 195, 2
    VMJump L_046A

L_0445:
    WorkCmpConst 0x8023, 196
    VMJumpIf CMP_EQ, L_0458
    VMJump L_046A

L_0458:
    ActorSetGPosition 11, 219, 3, 196, 2
    VMJump L_046A

L_046A:
    ActorCommandExec 11, IcirrusCity_Movement_GhetsisBattle_Npc11
    ActorCommandWait
    FlagSet EVENT_FLAG_ICIRRUS_CITY_HIDE_SHADOW_TRIAD_A
    WorkSetConst 0x8024, 0
    PokemonPartyGetCount 0x8024, 2
    VMStackPush 0x8024
    VMStackPushConst 3
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_068E
    // "What do you want?\nDo you want to keep battling?"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_WhatWantWantKeep, 11, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0658
    // "Battle for Ghetsis![f000]븁\u0000\nThat is the only proof\nthat I'm living now.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_BattleGhetsisOnlyProof, 11, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 11, IcirrusCity_Movement_GhetsisBattle_Npc10_2
    ActorCommandWait
    CallTrainerBattle TRAINER_TEAM_PLASMA_SHADOW_6, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04F9
    CallTrainerBattleEnd
    VMJump L_0501

L_04F9:
    VMCall L_0792
    CallTrainerLose

L_0501:
    ActorCommandExec 11, IcirrusCity_Movement_GhetsisBattle_Npc10_3
    ActorCommandWait
    ActorDelete 11
    FlagSet EVENT_FLAG_ICIRRUS_CITY_HIDE_SHADOW_TRIAD_B
    ActorCommandExec 12, IcirrusCity_Movement_GhetsisBattle_Npc10_3
    ActorCommandWait
    WorkCmpConst 0x8023, 195
    VMJumpIf CMP_EQ, L_0530
    VMJump L_0542

L_0530:
    ActorSetGPosition 12, 219, 3, 195, 2
    VMJump L_0567

L_0542:
    WorkCmpConst 0x8023, 196
    VMJumpIf CMP_EQ, L_0555
    VMJump L_0567

L_0555:
    ActorSetGPosition 12, 219, 3, 196, 2
    VMJump L_0567

L_0567:
    ActorCommandExec 12, IcirrusCity_Movement_GhetsisBattle_Npc11
    ActorCommandWait
    PokemonPartyGetCount 0x8024, 2
    VMStackPush 0x8024
    VMStackPushConst 3
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0632
    // "What do you want?\nDo you want to keep battling?"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_WhatWantWantKeep_2, 12, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_060C
    // "We, the Shadow Triad,\nwere, are, and will be the[f000]븀\u0000\nroyal servants of Ghetsis![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_WeShadowTriadWere, 12, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 12, IcirrusCity_Movement_GhetsisBattle_Npc10_2
    ActorCommandWait
    CallTrainerBattle TRAINER_TEAM_PLASMA_SHADOW_7, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05EC
    CallTrainerBattleEnd
    VMJump L_05F4

L_05EC:
    VMCall L_0792
    CallTrainerLose

L_05F4:
    ActorCommandExec 12, IcirrusCity_Movement_GhetsisBattle_Npc10_3
    ActorCommandWait
    ActorDelete 12
    FlagSet EVENT_FLAG_ICIRRUS_CITY_HIDE_SHADOW_TRIAD_C
    VMJump L_062C

L_060C:
    // "I see...[f000]븁\u0000\nWhen the season changes,\nI'll battle you.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_SeeWhenSeasonChanges_2, 12, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 12, IcirrusCity_Movement_GhetsisBattle_Npc10_3
    ActorCommandWait
    ActorDelete 12
    FlagSet EVENT_FLAG_ICIRRUS_CITY_HIDE_SHADOW_TRIAD_C

L_062C:
    VMJump L_0652

L_0632:
    // "The next is me...[f000]븁\u0000\nBut you don't have enough Pokémon\nfor a Rotation Battle.[f000]븁\u0000\nI'll battle you when the season changes.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_NextButDontHave_2, 12, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 12, IcirrusCity_Movement_GhetsisBattle_Npc10_3
    ActorCommandWait
    ActorDelete 12
    FlagSet EVENT_FLAG_ICIRRUS_CITY_HIDE_SHADOW_TRIAD_C

L_0652:
    VMJump L_0688

L_0658:
    // "I see...[f000]븁\u0000\nWhen the season changes,\nI'll battle you.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_SeeWhenSeasonChanges, 11, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 11, IcirrusCity_Movement_GhetsisBattle_Npc10_3
    ActorCommandExec 12, IcirrusCity_Movement_GhetsisBattle_Npc10_3
    ActorCommandWait
    ActorDelete 11
    ActorDelete 12
    FlagSet EVENT_FLAG_ICIRRUS_CITY_HIDE_SHADOW_TRIAD_B
    FlagSet EVENT_FLAG_ICIRRUS_CITY_HIDE_SHADOW_TRIAD_C

L_0688:
    VMJump L_06BE

L_068E:
    // "The next is me...[f000]븁\u0000\nBut you don't have enough Pokémon\nfor a Triple Battle.[f000]븁\u0000\nI'll battle you when the season changes.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity_Text_NextButDontHave, 11, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 11, IcirrusCity_Movement_GhetsisBattle_Npc10_3
    ActorCommandExec 12, IcirrusCity_Movement_GhetsisBattle_Npc10_3
    ActorCommandWait
    ActorDelete 11
    ActorDelete 12
    FlagSet EVENT_FLAG_ICIRRUS_CITY_HIDE_SHADOW_TRIAD_B
    FlagSet EVENT_FLAG_ICIRRUS_CITY_HIDE_SHADOW_TRIAD_C

L_06BE:
    VMJump L_0702

L_06C4:
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_ICIRRUS_CITY_HIDE_SHADOW_TRIAD_A
    FlagSet EVENT_FLAG_ICIRRUS_CITY_HIDE_SHADOW_TRIAD_B
    FlagSet EVENT_FLAG_ICIRRUS_CITY_HIDE_SHADOW_TRIAD_C
    ActorCommandExec 10, IcirrusCity_Movement_GhetsisBattle_Npc10_3
    ActorCommandExec 11, IcirrusCity_Movement_GhetsisBattle_Npc10_3
    ActorCommandExec 12, IcirrusCity_Movement_GhetsisBattle_Npc10_3
    ActorCommandWait
    ActorDelete 10
    ActorDelete 11
    ActorDelete 12
    ActorCommandExec 255, IcirrusCity_Movement_GhetsisBattle_Player_2
    ActorCommandWait

L_0702:
    BGMChangeMap
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_070A:
    WorkSetConst 0x8025, 0
    RTCGetSeason 0x8025
    WorkCmpConst 0x8025, 0
    VMJumpIf CMP_EQ, L_0727
    VMJump L_0733

L_0727:
    WorkSetConst EVENT_WORK_ICIRRUS_CITY_GHETSIS_BATTLE_STATE, 1
    VMJump L_0790

L_0733:
    WorkCmpConst 0x8025, 1
    VMJumpIf CMP_EQ, L_0746
    VMJump L_0752

L_0746:
    WorkSetConst EVENT_WORK_ICIRRUS_CITY_GHETSIS_BATTLE_STATE, 2
    VMJump L_0790

L_0752:
    WorkCmpConst 0x8025, 2
    VMJumpIf CMP_EQ, L_0765
    VMJump L_0771

L_0765:
    WorkSetConst EVENT_WORK_ICIRRUS_CITY_GHETSIS_BATTLE_STATE, 3
    VMJump L_0790

L_0771:
    WorkCmpConst 0x8025, 3
    VMJumpIf CMP_EQ, L_0784
    VMJump L_0790

L_0784:
    WorkSetConst EVENT_WORK_ICIRRUS_CITY_GHETSIS_BATTLE_STATE, 4
    VMJump L_0790

L_0790:
    VMReturn

L_0792:
    FlagSet EVENT_FLAG_ICIRRUS_CITY_HIDE_SHADOW_TRIAD_A
    FlagSet EVENT_FLAG_ICIRRUS_CITY_HIDE_SHADOW_TRIAD_B
    FlagSet EVENT_FLAG_ICIRRUS_CITY_HIDE_SHADOW_TRIAD_C
    VMReturn
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

IcirrusCity_Movement_GhetsisBattle_Player_2:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

IcirrusCity_Movement_GhetsisBattle_Npc10_2:
    Move MOVEMENT_WALK_LEFT_4F, 1
    MoveEnd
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
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

IcirrusCity_Movement_GhetsisBattle_Player_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_STAY_WALK_22F_INIT, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

IcirrusCity_Movement_GhetsisBattle_Npc10_1:
    Move MOVEMENT_ANIM_WAIT_END_INIT12_ANIM_WAIT_END_STOP, 1
    MoveEnd
    Move MOVEMENT_ANIM_WAIT_END_INIT12_ANIM_WAIT_END, 1
    MoveEnd

IcirrusCity_Movement_GhetsisBattle_Npc11:
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_ANIM_WAIT_END_INIT12_ANIM_WAIT_END_STOP, 1
    MoveEnd

IcirrusCity_Movement_GhetsisBattle_Npc10_3:
    Move MOVEMENT_ANIM_WAIT_END_INIT12_ANIM_WAIT_END, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd
