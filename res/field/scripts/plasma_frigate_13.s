#include "asm/field_script.inc"
#include "text/script/plasma_frigate_13.h"

// Script plugin 12, from the zones that use this file

    ScriptEntry PlasmaFrigate13_Init_SetFlag
    ScriptEntry PlasmaFrigate13_Init_SetPosition
    ScriptEntry PlasmaFrigate13_Init_SetLights
    ScriptEntry PlasmaFrigate13_Trigger_WarpPad3
    ScriptEntry PlasmaFrigate13_Trigger_WarpPad4
    ScriptEntry PlasmaFrigate13_Trigger_WarpPad6
    ScriptEntry PlasmaFrigate13_Trigger_SwitchA
    ScriptEntry PlasmaFrigate13_Trigger_SwitchB
    ScriptEntry PlasmaFrigate13_Trigger_SwitchC
    ScriptEntry PlasmaFrigate13_Trigger_SwitchD
    ScriptEntry PlasmaFrigate13_Trigger_ElectrifiedBarriers
    ScriptEntry PlasmaFrigate13_Trigger_BarrierA
    ScriptEntry PlasmaFrigate13_Trigger_BarrierB
    ScriptEntry PlasmaFrigate13_Trigger_BarrierC
    ScriptEntry PlasmaFrigate13_Trigger_BarrierD
    ScriptEntry PlasmaFrigate13_Init_GruntSpying
    ScriptEntry PlasmaFrigate13_Npc_GruntTroubles
    ScriptEntry PlasmaFrigate13_Trigger_ZinzolinBattle
    ScriptEntry PlasmaFrigate13_Bg_TemperatureControl
    ScriptEntry PlasmaFrigate13_Bg_ShipControl
    ScriptEntry PlasmaFrigate13_Npc_GruntKyurem
    ScriptEntry PlasmaFrigate13_Npc_GruntShipDesign
    ScriptEntry PlasmaFrigate13_Npc_GruntFColress
    ScriptEntry PlasmaFrigate13_Trigger_ContinueWarning
    ScriptEntry PlasmaFrigate13_Trigger_BeatColress
    ScriptEntry PlasmaFrigate13_Npc_GruntBlocker
    ScriptEntry PlasmaFrigate13_Trigger_Empty1
    ScriptEntry PlasmaFrigate13_Trigger_Empty2
    ScriptEntry PlasmaFrigate13_Trigger_Empty3
    ScriptEntry PlasmaFrigate13_Trigger_Empty4
    ScriptEntry PlasmaFrigate13_Trigger_Empty5
    ScriptEntry PlasmaFrigate13_Trigger_Empty6
    ScriptEntry PlasmaFrigate13_Trigger_Empty7
    ScriptEntry PlasmaFrigate13_Trigger_Empty8
    ScriptEntry PlasmaFrigate13_Trigger_Empty9
    ScriptEntry PlasmaFrigate13_Trigger_Empty10
    ScriptEntry PlasmaFrigate13_Trigger_Empty11
    ScriptEntry PlasmaFrigate13_Trigger_Empty12
    ScriptEntry PlasmaFrigate13_Trigger_Empty13
    ScriptEntry PlasmaFrigate13_Trigger_SetPosition
    ScriptEntry PlasmaFrigate13_Npc_Zinzolin
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0

PlasmaFrigate13_Init_SetFlag:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00E7
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_13_HIDE_GRUNT_TROUBLES

L_00E7:
    VMHalt

PlasmaFrigate13_Init_SetPosition:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_LT
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_13_ZINZOLIN_BATTLE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0118
    ActorSetGPosition 10, 15, 0, 16, 0

L_0118:
    VMCall L_0128
    VMHalt

PlasmaFrigate13_Init_SetLights:
    VMCall L_0128
    VMHalt

L_0128:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_A_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0147
    SetLightsState 0, 0
    VMJump L_014D

L_0147:
    SetLightsState 0, 1

L_014D:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_B_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_016C
    SetLightsState 1, 0
    VMJump L_0172

L_016C:
    SetLightsState 1, 1

L_0172:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_C_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0191
    SetLightsState 2, 0
    VMJump L_0197

L_0191:
    SetLightsState 2, 1

L_0197:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_D_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01B6
    SetLightsState 3, 0
    VMJump L_01BC

L_01B6:
    SetLightsState 3, 1

L_01BC:
    VMReturn

PlasmaFrigate13_Init_GruntSpying:
    ActorsPauseAll
    ActorCommandExec 9, PlasmaFrigate13_Movement_GruntSpying_TeamPlasmaGruntM_1
    ActorCommandExec 255, PlasmaFrigate13_Movement_GruntSpying_Player
    ActorCommandWait
    ActorCommandExec 9, PlasmaFrigate13_Movement_GruntSpying_TeamPlasmaGruntM_2
    ActorCommandWait
    // "Team Plasma: At last, we meet again![f000]븁\u0000\nRemember me? Formerly of Team Plasma?\nI've been waiting for you.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate13_Text_TeamPlasmaLastWe, 9, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 9, PlasmaFrigate13_Movement_GruntSpying_TeamPlasmaGruntM_3
    ActorCommandWait
    // "Gah! Spying is such a rotten job.\nI contacted Rood of the Seven Sages,[f000]븀\u0000\nbut nobody showed up to help me.[f000]븁\u0000\nI can't stand it. Everybody around me is\nalways saying bad stuff about Lord N.[f000]븁\u0000\nBut Lord N learned the error of his ways\nand changed course to a better path.[f000]븁\u0000\nYet they call him a betrayer!\nPeople really stink sometimes.[f000]븁\u0000\nThey selfishly counted on him, and\nnow they selfishly make a big fuss[f000]븀\u0000\nabout being betrayed.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate13_Text_GahSpyingSuchRotten, 9, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 9, PlasmaFrigate13_Movement_GruntSpying_TeamPlasmaGruntM_4
    ActorCommandWait
    // "Oh! I nearly forgot to tell you!\nThis floor is a maze of pipes.[f000]븁\u0000\nYou've got to step on switches\nto connect or disconnect the pipes.[f000]븁\u0000\nIt's a good thing you can walk\non the pipes.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate13_Text_OhNearlyForgotTell, 9, 0, 0
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_13_GRUNT_SPYING_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Npc_GruntTroubles:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You know what troubles me...[f000]븁\u0000\nHow come all of us who were in\nTeam Plasma together--thinking we[f000]븀\u0000\nknew what was right--are now divided[f000]븀\u0000\ninto former Team Plasma members and[f000]븀\u0000\ncontinuing Team Plasma members,[f000]븀\u0000\nboth with opposing points of view?[f000]븁\u0000\nWhere's the line between friend and foe?\nI spend a lot of time asking myself that.[f000]븁\u0000\nAs for you, on this floor, you'll need\nto deactivate barriers to continue on.[f000]븀\u0000\nDeactivate them by stepping on switches.[f000]븁\u0000\nMove around by stepping on warp panels,\nand you'll find four switches."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate13_Text_KnowWhatTroublesHow, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Npc_Zinzolin:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Zinzolin: Beaten again?![f000]븁\u0000\nNo matter!\nTeam Plasma will get the last laugh!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate13_Text_ZinzolinBeatenAgainNo, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_ZinzolinBattle:
    ActorsPauseAll
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_13_HIDE_ZINZOLIN
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0xf8000, 0, 0xaf000, 28
    EvCameraWait
    // "Zinzolin: The device is indestructible![f000]븁\u0000\nYou will never be able to release Kyurem![f000]븁\u0000"
    InfoMessage PlasmaFrigate13_Text_ZinzolinDeviceIndestructibleWill, 2
    MessageWindowCloseAll
    ActorAdd 10
    BGMPlayPush SEQ_BGM_E_7_SAGE
    PlayerGetGPosition 0x8022, 0x8023
    WorkAdd 0x8023, 2
    ActorWalkRoute 10, 0x8022, 0x8023, 1, 16, 0
    ActorCommandExec 255, PlasmaFrigate13_Movement_GruntSpying_TeamPlasmaGruntM_3
    EvCameraMoveToDefault 20
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    ActorCommandWait
    // "You don't have the sense to know\nwhen to quit, it seems.[f000]븁\u0000\nIt's an act of mercy on my part\nto bring this to an end now![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate13_Text_DontHaveSenseKnow, 10, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_TEAM_PLASMA_ZINZOLIN_2, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02F4
    CallTrainerBattleEnd
    VMJump L_02FA

L_02F4:
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_13_HIDE_ZINZOLIN
    CallTrainerLose

L_02FA:
    ActorCommandExec 10, PlasmaFrigate13_Movement_ZinzolinBattle_Npc10
    ActorCommandWait
    // "Zinzolin: Beaten again?![f000]븁\u0000\nNo matter!\nTeam Plasma will get the last laugh!"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate13_Text_ZinzolinBeatenAgainNo, 10, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_13_ZINZOLIN_BATTLE_STATE, 1
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_4_COLRESS_BATTLE_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PlasmaFrigate13_Movement_ZinzolinBattle_Npc10:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_16F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

PlasmaFrigate13_Bg_TemperatureControl:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It looks like it controls the\ntemperature inside the ship."
    SystemMessage PlasmaFrigate13_Text_LooksLikeControlsTemperature, 2
    VMStackPushFlag EVENT_FLAG_0x038d
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0361
    MessageWaitAdvance
    MessageWindowCloseAll
    VMJump L_0365

L_0361:
    LastKeyWait
    MessageWindowCloseAll

L_0365:
    VMStackPushFlag EVENT_FLAG_0x038d
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0389
    PVPlay 646, 0
    // "Haahra..."
    InfoMessage PlasmaFrigate13_Text_Haahra, 2
    PVWait
    LastKeyWait
    MessageWindowCloseAll

L_0389:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Bg_ShipControl:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a device to control\nthe ship's energy system."
    SystemMessage PlasmaFrigate13_Text_ItsDeviceControlShips, 2
    VMStackPushFlag EVENT_FLAG_0x038d
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03B8
    MessageWaitAdvance
    MessageWindowCloseAll
    VMJump L_03BC

L_03B8:
    LastKeyWait
    MessageWindowCloseAll

L_03BC:
    VMStackPushFlag EVENT_FLAG_0x038d
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03E0
    PVPlay 646, 0
    // "Haahra..."
    InfoMessage PlasmaFrigate13_Text_Haahra, 2
    PVWait
    LastKeyWait
    MessageWindowCloseAll

L_03E0:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_ContinueWarning:
    ActorsPauseAll
    ActorCommandExec 11, PlasmaFrigate13_Movement_GruntSpying_TeamPlasmaGruntM_1
    ActorCommandWait
    ActorCommandExec 11, PlasmaFrigate13_Movement_GruntSpying_TeamPlasmaGruntM_3
    ActorCommandExec 255, PlasmaFrigate13_Movement_ContinueWarning_Player_1
    ActorCommandWait
    // "Humph! If you intend to continue,\nstep on the other warp panel.[f000]븁\u0000\nKeep in mind that you're going\nto get beaten up if you do!"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate13_Text_HumphIfIntendContinue, 11, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 11, PlasmaFrigate13_Movement_GruntSpying_Player
    ActorCommandExec 255, PlasmaFrigate13_Movement_ContinueWarning_Player_2
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_BeatColress:
    ActorsPauseAll
    ActorCommandExec 11, PlasmaFrigate13_Movement_GruntSpying_TeamPlasmaGruntM_1
    ActorCommandWait
    ActorCommandExec 11, PlasmaFrigate13_Movement_GruntSpying_TeamPlasmaGruntM_3
    ActorCommandExec 255, PlasmaFrigate13_Movement_ContinueWarning_Player_1
    ActorCommandWait
    // "What?! You beat Colress?![f000]븁\u0000\nWaaah! I pretended to be strong,\nbut I don't have any Pokémon![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate13_Text_WhatBeatColressWaaah, 11, 0, 0
    MessageWindowCloseAll
    VMCall L_04BB
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Npc_GruntBlocker:
    ActorsPauseAll
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_COLRESS_CONTINUE_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0493
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Humph! If you intend to continue,\nstep on the other warp panel.[f000]븁\u0000\nKeep in mind that you're going\nto get beaten up if you do!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate13_Text_HumphIfIntendContinue, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_04B5

L_0493:
    SEPlay SEQ_SE_MESSAGE
    ActorCommandExec 11, PlasmaFrigate13_Movement_GruntSpying_TeamPlasmaGruntM_1
    ActorCommandWait
    // "What?! You beat Colress?![f000]븁\u0000\nWaaah! I pretended to be strong,\nbut I don't have any Pokémon![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate13_Text_WhatBeatColressWaaah, 11, 0, 0
    MessageWindowCloseAll
    VMCall L_04BB

L_04B5:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_04BB:
    PlayerGetGPosition 0x8022, 0x8023
    VMStackPush 0x8022
    VMStackPushConst 9
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04E2
    ActorCommandExec 11, PlasmaFrigate13_Movement_GruntBlocker_TeamPlasmaGruntM
    VMJump L_04F0

L_04E2:
    ActorWalkRoute 11, 13, 19, 0, 4, 0

L_04F0:
    VMSleep 8
    ActorCommandExec 255, PlasmaFrigate13_Movement_GruntSpying_Player
    ActorCommandWait
    ActorDelete 11
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_13_HIDE_GRUNT_BLOCKER
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_COLRESS_CONTINUE_STATE, 2
    VMReturn
    .balign 4, 0

PlasmaFrigate13_Movement_GruntBlocker_TeamPlasmaGruntM:
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_WALK_RIGHT_4F, 5
    Move MOVEMENT_WALK_DOWN_4F, 7
    MoveEnd

PlasmaFrigate13_Npc_GruntKyurem:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh, poor Kyurem. Ghetsis's device\ncruelly forced it to work.[f000]븁\u0000\nIt must have felt terrible."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate13_Text_OhPoorKyuremGhetsiss, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Npc_GruntShipDesign:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Plasma Frigate is a ship designed\nto be ecological. It runs on[f000]븀\u0000\nKyurem's ice energy and solar panels.[f000]븁\u0000\nYou've got to keep the environment in\nmind when ruling a region like Unova."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate13_Text_PlasmaFrigateShipDesigned, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Npc_GruntFColress:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Colress doesn't know N.\nI wonder how he'll react if he meets him."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate13_Text_ColressDoesntKnowN, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_WarpPad3:
    ActorsPauseAll
    PlayerGetDirection 0x8021
    MapChangeWarpPad ZONE_PLASMA_FRIGATE_3, 11, 5, 32801
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_WarpPad4:
    ActorsPauseAll
    PlayerGetDirection 0x8021
    MapChangeWarpPad ZONE_PLASMA_FRIGATE_4, 7, 14, 32801
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_WarpPad6:
    ActorsPauseAll
    PlayerGetDirection 0x8021
    MapChangeWarpPad ZONE_PLASMA_FRIGATE_6, 8, 9, 32801
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_BarrierA:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_BARRIER_A_STATE, 1
    SEPlay SEQ_SE_SW_PLAZMASHIP_04
    // "A barrier was deactivated!"
    InfoMessage PlasmaFrigate13_Text_BarrierDeactivated, 2
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_A_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_B_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_C_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_D_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0612
    MessageWaitAdvance
    VMJump L_0614

L_0612:
    LastKeyWait

L_0614:
    MessageWindowCloseAll
    SEWait
    PlayGroupBSecond 0
    PlayGroupASecond 0
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_A_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_B_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_C_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_D_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_066C
    // "All barriers were deactivated,\nand you can proceed now."
    InfoMessage PlasmaFrigate13_Text_AllBarriersWereDeactivated, 2
    LastKeyWait
    MessageWindowCloseAll

L_066C:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_BarrierB:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_BARRIER_B_STATE, 1
    SEPlay SEQ_SE_SW_PLAZMASHIP_04
    // "A barrier was deactivated!"
    InfoMessage PlasmaFrigate13_Text_BarrierDeactivated, 2
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_A_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_B_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_C_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_D_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_06CE
    MessageWaitAdvance
    VMJump L_06D0

L_06CE:
    LastKeyWait

L_06D0:
    MessageWindowCloseAll
    SEWait
    PlayGroupBSecond 1
    PlayGroupASecond 1
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_A_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_B_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_C_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_D_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0728
    // "All barriers were deactivated,\nand you can proceed now."
    InfoMessage PlasmaFrigate13_Text_AllBarriersWereDeactivated, 2
    LastKeyWait
    MessageWindowCloseAll

L_0728:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_BarrierC:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_BARRIER_C_STATE, 1
    SEPlay SEQ_SE_SW_PLAZMASHIP_04
    // "A barrier was deactivated!"
    InfoMessage PlasmaFrigate13_Text_BarrierDeactivated, 2
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_A_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_B_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_C_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_D_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_078A
    MessageWaitAdvance
    VMJump L_078C

L_078A:
    LastKeyWait

L_078C:
    MessageWindowCloseAll
    SEWait
    PlayGroupBSecond 2
    PlayGroupASecond 2
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_A_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_B_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_C_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_D_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_07E4
    // "All barriers were deactivated,\nand you can proceed now."
    InfoMessage PlasmaFrigate13_Text_AllBarriersWereDeactivated, 2
    LastKeyWait
    MessageWindowCloseAll

L_07E4:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_BarrierD:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_BARRIER_D_STATE, 1
    SEPlay SEQ_SE_SW_PLAZMASHIP_04
    // "A barrier was deactivated!"
    InfoMessage PlasmaFrigate13_Text_BarrierDeactivated, 2
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_A_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_B_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_C_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_D_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0846
    MessageWaitAdvance
    VMJump L_0848

L_0846:
    LastKeyWait

L_0848:
    MessageWindowCloseAll
    SEWait
    PlayGroupBSecond 3
    PlayGroupASecond 3
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_A_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_B_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_C_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_D_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_08A0
    // "All barriers were deactivated,\nand you can proceed now."
    InfoMessage PlasmaFrigate13_Text_AllBarriersWereDeactivated, 2
    LastKeyWait
    MessageWindowCloseAll

L_08A0:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_SwitchA:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    WorkSetConst EVENT_WORK_LOCAL_01, 0
    WorkSetConst EVENT_WORK_LOCAL_02, 0
    WorkSetConst EVENT_WORK_LOCAL_03, 0
    PressSwitch 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_SwitchB:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_01, 1
    WorkSetConst EVENT_WORK_LOCAL_00, 0
    WorkSetConst EVENT_WORK_LOCAL_02, 0
    WorkSetConst EVENT_WORK_LOCAL_03, 0
    PressSwitch 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_SwitchC:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_02, 1
    WorkSetConst EVENT_WORK_LOCAL_00, 0
    WorkSetConst EVENT_WORK_LOCAL_01, 0
    WorkSetConst EVENT_WORK_LOCAL_03, 0
    PressSwitch 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_SwitchD:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_03, 1
    WorkSetConst EVENT_WORK_LOCAL_00, 0
    WorkSetConst EVENT_WORK_LOCAL_01, 0
    WorkSetConst EVENT_WORK_LOCAL_02, 0
    PressSwitch 3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0955
    CallTrainerBattleEnd
    VMJump L_0957

L_0955:
    CallTrainerLose

L_0957:
    VMReturn

PlasmaFrigate13_Trigger_ElectrifiedBarriers:
    ActorsPauseAll
    ActorCommandExec 255, PlasmaFrigate13_Movement_ElectrifiedBarriers_Player_1
    ActorCommandWait
    SEPlay SEQ_SE_SW_PLAZMASHIP_08
    ActorCommandExec 255, PlasmaFrigate13_Movement_ElectrifiedBarriers_Player_2
    ActorCommandWait
    SEWait
    // "Be careful!\nThe barriers are electrified!"
    InfoMessage PlasmaFrigate13_Text_CarefulBarriersElectrified, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_Empty1:
    ActorsPauseAll
    WorkSetConst 0x8024, 11
    WorkSetConst 0x8025, 65533
    WorkSetConst 0x8026, 48
    VMCall L_0B44
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_Empty2:
    ActorsPauseAll
    WorkSetConst 0x8024, 7
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 16
    VMCall L_0B44
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_Empty3:
    ActorsPauseAll
    WorkSetConst 0x8024, 5
    WorkSetConst 0x8025, 65533
    WorkSetConst 0x8026, 41
    VMCall L_0B44
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_Empty4:
    ActorsPauseAll
    WorkSetConst 0x8024, 7
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 21
    VMCall L_0B44
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_Empty5:
    ActorsPauseAll
    WorkSetConst 0x8024, 25
    WorkSetConst 0x8025, 65533
    WorkSetConst 0x8026, 41
    VMCall L_0B44
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_Empty6:
    ActorsPauseAll
    WorkSetConst 0x8024, 23
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 16
    VMCall L_0B44
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_Empty7:
    ActorsPauseAll
    WorkSetConst 0x8024, 19
    WorkSetConst 0x8025, 65533
    WorkSetConst 0x8026, 48
    VMCall L_0B44
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_Empty8:
    ActorsPauseAll
    WorkSetConst 0x8024, 23
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 21
    VMCall L_0B44
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_Empty9:
    ActorsPauseAll
    WorkSetConst 0x8024, 5
    WorkSetConst 0x8025, 65533
    WorkSetConst 0x8026, 54
    VMCall L_0B44
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_Empty10:
    ActorsPauseAll
    WorkSetConst 0x8024, 11
    WorkSetConst 0x8025, 65533
    WorkSetConst 0x8026, 41
    VMCall L_0B44
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_Empty11:
    ActorsPauseAll
    WorkSetConst 0x8024, 25
    WorkSetConst 0x8025, 65533
    WorkSetConst 0x8026, 54
    VMCall L_0B44
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_Empty12:
    ActorsPauseAll
    WorkSetConst 0x8024, 11
    WorkSetConst 0x8025, 65533
    WorkSetConst 0x8026, 54
    VMCall L_0B44
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_Empty13:
    ActorsPauseAll
    WorkSetConst 0x8024, 19
    WorkSetConst 0x8025, 65533
    WorkSetConst 0x8026, 54
    VMCall L_0B44
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate13_Trigger_SetPosition:
    ActorsPauseAll
    WorkSetConst 0x8024, 19
    WorkSetConst 0x8025, 65533
    WorkSetConst 0x8026, 41
    VMCall L_0B44
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0B44:
    WorkSetConst 0x8027, 0
    DebugPrint 0x8024
    DebugPrint 0x8026
    SEPlay SEQ_SE_SW_PLAZMASHIP_10
    PlayerGetDirection 0x8027
    FadeEx 3, 0, 16, 2
    FadeExWait
    VMSleep 6
    ActorSetGPosition 255, 0x8024, 0x8025, 0x8026, 0x8027
    FadeEx 3, 16, 0, 2
    FadeExWait
    WorkSetConst 0x8027, 0
    VMReturn
    .balign 4, 0

PlasmaFrigate13_Movement_ElectrifiedBarriers_Player_1:
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

PlasmaFrigate13_Movement_ElectrifiedBarriers_Player_2:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_STAY_WALK_UP_4F, 2
    Move MOVEMENT_WALK_DOWN_4F, 2
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate13_Movement_ContinueWarning_Player_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

PlasmaFrigate13_Movement_GruntSpying_TeamPlasmaGruntM_2:
    Move MOVEMENT_WALK_LEFT_8F, 1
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

PlasmaFrigate13_Movement_ContinueWarning_Player_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate13_Movement_GruntSpying_TeamPlasmaGruntM_3:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PlasmaFrigate13_Movement_GruntSpying_TeamPlasmaGruntM_4:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PlasmaFrigate13_Movement_GruntSpying_Player:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PlasmaFrigate13_Movement_GruntSpying_TeamPlasmaGruntM_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
