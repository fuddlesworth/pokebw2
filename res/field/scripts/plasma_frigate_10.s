#include "asm/field_script.inc"
#include "text/script/plasma_frigate_10.h"

// Script plugin 12, from the zones that use this file

    ScriptEntry PlasmaFrigate10_Init_SetFlag
    ScriptEntry PlasmaFrigate10_Init_SetPosition
    ScriptEntry PlasmaFrigate10_Init_SetLights
    ScriptEntry PlasmaFrigate10_Trigger_WarpPad3
    ScriptEntry PlasmaFrigate10_Trigger_WarpPad4
    ScriptEntry PlasmaFrigate10_Trigger_WarpPad6
    ScriptEntry PlasmaFrigate10_Trigger_SwitchA
    ScriptEntry PlasmaFrigate10_Trigger_SwitchB
    ScriptEntry PlasmaFrigate10_Trigger_SwitchC
    ScriptEntry PlasmaFrigate10_Trigger_SwitchD
    ScriptEntry PlasmaFrigate10_Trigger_ElectrifiedBarriers
    ScriptEntry PlasmaFrigate10_Bg_PasswordDevice
    ScriptEntry PlasmaFrigate10_Init_GruntSpying
    ScriptEntry PlasmaFrigate10_Npc_GruntTroubles
    ScriptEntry PlasmaFrigate10_Trigger_ZinzolinBattle
    ScriptEntry PlasmaFrigate10_Bg_TemperatureControl
    ScriptEntry PlasmaFrigate10_Bg_ShipControl
    ScriptEntry PlasmaFrigate10_Npc_GruntKyurem
    ScriptEntry PlasmaFrigate10_Npc_GruntShipDesign
    ScriptEntry PlasmaFrigate10_Npc_GruntFColress
    ScriptEntry PlasmaFrigate10_Trigger_ContinueWarning
    ScriptEntry PlasmaFrigate10_Trigger_BeatColress
    ScriptEntry PlasmaFrigate10_Npc_GruntBlocker
    ScriptEntry PlasmaFrigate10_Npc_Zinzolin
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

PlasmaFrigate10_Init_SetFlag:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0091
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_10_HIDE_GRUNT_TROUBLES

L_0091:
    VMHalt

PlasmaFrigate10_Init_SetPosition:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_LT
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_10_ZINZOLIN_BATTLE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00C2
    ActorSetGPosition 10, 15, 0, 16, 0

L_00C2:
    VMCall L_00D2
    VMHalt

PlasmaFrigate10_Init_SetLights:
    VMCall L_00D2
    VMHalt

L_00D2:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_10_PASSWORD_DEVICE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00FD
    SetLightsState 0, 1
    SetLightsState 1, 1
    SetLightsState 2, 1
    SetLightsState 3, 1

L_00FD:
    VMReturn

PlasmaFrigate10_Init_GruntSpying:
    ActorsPauseAll
    ActorCommandExec 11, PlasmaFrigate10_Movement_GruntSpying_TeamPlasmaGruntM_1
    ActorCommandExec 255, PlasmaFrigate10_Movement_GruntSpying_Player
    ActorCommandWait
    ActorCommandExec 11, PlasmaFrigate10_Movement_GruntSpying_TeamPlasmaGruntM_2
    ActorCommandWait
    // "Team Plasma: At last, we meet again![f000]븁\u0000\nRemember me? Formerly of Team Plasma?\nI've been waiting for you.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate10_Text_TeamPlasmaLastWe, 11, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 11, PlasmaFrigate10_Movement_GruntSpying_TeamPlasmaGruntM_3
    ActorCommandWait
    // "Gah! Spying is such a rotten job.\nI contacted Rood of the Seven Sages,[f000]븀\u0000\nbut nobody showed up to help me.[f000]븁\u0000\nI can't stand it. Everybody around me is\nalways saying bad stuff about Lord N.[f000]븁\u0000\nBut Lord N learned the error of his ways\nand changed course to a better path.[f000]븁\u0000\nYet they call him a betrayer!\nPeople really stink sometimes.[f000]븁\u0000\nThey selfishly counted on him, and\nnow they selfishly make a big fuss[f000]븀\u0000\nabout being betrayed.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate10_Text_GahSpyingSuchRotten, 11, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 11, PlasmaFrigate10_Movement_GruntSpying_TeamPlasmaGruntM_4
    ActorCommandWait
    // "Oh! I nearly forgot to tell you!\nThis floor is a maze of pipes.[f000]븁\u0000\nYou've got to step on switches\nto connect or disconnect the pipes.[f000]븁\u0000\nIt's a good thing you can walk\non the pipes.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate10_Text_OhNearlyForgotTell, 11, 0, 0
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_10_GRUNT_SPYING_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate10_Npc_GruntTroubles:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You know what troubles me...[f000]븁\u0000\nHow come all of us who were in\nTeam Plasma together--thinking we[f000]븀\u0000\nknew what was right--are now divided[f000]븀\u0000\ninto former Team Plasma members and[f000]븀\u0000\ncontinuing Team Plasma members,[f000]븀\u0000\nboth with opposing points of view?[f000]븁\u0000\nWhere's the line between friend and foe?\nI spend a lot of time asking myself that.[f000]븁\u0000\nAs for you, on this floor, you'll need\nto enter a password to continue on.[f000]븀\u0000\nAnd that password is...[f000]븁\u0000\nHa! You didn't think I was just going\nto tell you the password, did you?[f000]븁\u0000\nYou'll have to figure it out\nfrom the others!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate10_Text_KnowWhatTroublesHow, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate10_Npc_Zinzolin:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Zinzolin: Beaten again?![f000]븁\u0000\nNo matter!\nTeam Plasma will get the last laugh!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate10_Text_ZinzolinBeatenAgainNo, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate10_Trigger_ZinzolinBattle:
    ActorsPauseAll
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_10_HIDE_ZINZOLIN
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0xf8000, 0, 0xaf000, 28
    EvCameraWait
    // "Zinzolin: The device is indestructible![f000]븁\u0000\nYou will never be able to release Kyurem![f000]븁\u0000"
    InfoMessage PlasmaFrigate10_Text_ZinzolinDeviceIndestructibleWill, 2
    MessageWindowCloseAll
    ActorAdd 10
    BGMPlayPush SEQ_BGM_E_7_SAGE
    PlayerGetGPosition 0x8022, 0x8023
    WorkAdd 0x8023, 2
    ActorWalkRoute 10, 0x8022, 0x8023, 1, 16, 0
    ActorCommandExec 255, PlasmaFrigate10_Movement_GruntSpying_TeamPlasmaGruntM_3
    EvCameraMoveToDefault 20
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    ActorCommandWait
    // "You don't have the sense to know\nwhen to quit, it seems.[f000]븁\u0000\nIt's an act of mercy on my part\nto bring this to an end now![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate10_Text_DontHaveSenseKnow, 10, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_TEAM_PLASMA_ZINZOLIN_2, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0235
    CallTrainerBattleEnd
    VMJump L_023B

L_0235:
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_10_HIDE_ZINZOLIN
    CallTrainerLose

L_023B:
    ActorCommandExec 10, PlasmaFrigate10_Movement_ZinzolinBattle_Npc10
    ActorCommandWait
    // "Zinzolin: Beaten again?![f000]븁\u0000\nNo matter!\nTeam Plasma will get the last laugh!"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate10_Text_ZinzolinBeatenAgainNo, 10, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_10_ZINZOLIN_BATTLE_STATE, 1
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_4_COLRESS_BATTLE_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PlasmaFrigate10_Movement_ZinzolinBattle_Npc10:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_16F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

PlasmaFrigate10_Bg_TemperatureControl:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It looks like it controls the\ntemperature inside the ship."
    SystemMessage PlasmaFrigate10_Text_LooksLikeControlsTemperature, 2
    VMStackPushFlag EVENT_FLAG_0x038d
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02A1
    MessageWaitAdvance
    MessageWindowCloseAll
    VMJump L_02A5

L_02A1:
    LastKeyWait
    MessageWindowCloseAll

L_02A5:
    VMStackPushFlag EVENT_FLAG_0x038d
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02C9
    PVPlay 646, 0
    // "Haahra..."
    InfoMessage PlasmaFrigate10_Text_Haahra, 2
    PVWait
    LastKeyWait
    MessageWindowCloseAll

L_02C9:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate10_Bg_ShipControl:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a device to control\nthe ship's energy system."
    SystemMessage PlasmaFrigate10_Text_ItsDeviceControlShips, 2
    VMStackPushFlag EVENT_FLAG_0x038d
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02F8
    MessageWaitAdvance
    MessageWindowCloseAll
    VMJump L_02FC

L_02F8:
    LastKeyWait
    MessageWindowCloseAll

L_02FC:
    VMStackPushFlag EVENT_FLAG_0x038d
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0320
    PVPlay 646, 0
    // "Haahra..."
    InfoMessage PlasmaFrigate10_Text_Haahra, 2
    PVWait
    LastKeyWait
    MessageWindowCloseAll

L_0320:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate10_Trigger_ContinueWarning:
    ActorsPauseAll
    ActorCommandExec 9, PlasmaFrigate10_Movement_GruntSpying_TeamPlasmaGruntM_1
    ActorCommandWait
    ActorCommandExec 9, PlasmaFrigate10_Movement_GruntSpying_TeamPlasmaGruntM_3
    ActorCommandExec 255, PlasmaFrigate10_Movement_ContinueWarning_Player_1
    ActorCommandWait
    // "Humph! If you intend to continue,\nstep on the other warp panel.[f000]븁\u0000\nKeep in mind that you're going\nto get beaten up if you do!"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate10_Text_HumphIfIntendContinue, 9, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 9, PlasmaFrigate10_Movement_GruntSpying_Player
    ActorCommandExec 255, PlasmaFrigate10_Movement_ContinueWarning_Player_2
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate10_Trigger_BeatColress:
    ActorsPauseAll
    ActorCommandExec 9, PlasmaFrigate10_Movement_GruntSpying_TeamPlasmaGruntM_1
    ActorCommandWait
    ActorCommandExec 9, PlasmaFrigate10_Movement_GruntSpying_TeamPlasmaGruntM_3
    ActorCommandExec 255, PlasmaFrigate10_Movement_ContinueWarning_Player_1
    ActorCommandWait
    // "What?! You beat Colress?![f000]븁\u0000\nWaaah! I pretended to be strong,\nbut I don't have any Pokémon![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate10_Text_WhatBeatColressWaaah, 9, 0, 0
    MessageWindowCloseAll
    VMCall L_03FB
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate10_Npc_GruntBlocker:
    ActorsPauseAll
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_COLRESS_CONTINUE_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03D3
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Humph! If you intend to continue,\nstep on the other warp panel.[f000]븁\u0000\nKeep in mind that you're going\nto get beaten up if you do!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate10_Text_HumphIfIntendContinue, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_03F5

L_03D3:
    SEPlay SEQ_SE_MESSAGE
    ActorCommandExec 9, PlasmaFrigate10_Movement_GruntSpying_TeamPlasmaGruntM_1
    ActorCommandWait
    // "What?! You beat Colress?![f000]븁\u0000\nWaaah! I pretended to be strong,\nbut I don't have any Pokémon![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate10_Text_WhatBeatColressWaaah, 9, 0, 0
    MessageWindowCloseAll
    VMCall L_03FB

L_03F5:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_03FB:
    PlayerGetGPosition 0x8022, 0x8023
    VMStackPush 0x8022
    VMStackPushConst 9
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0422
    ActorCommandExec 9, PlasmaFrigate10_Movement_GruntBlocker_TeamPlasmaGruntM
    VMJump L_0430

L_0422:
    ActorWalkRoute 9, 13, 19, 0, 4, 0

L_0430:
    VMSleep 8
    ActorCommandExec 255, PlasmaFrigate10_Movement_GruntSpying_Player
    ActorCommandWait
    ActorDelete 9
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_10_HIDE_GRUNT_BLOCKER
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_COLRESS_CONTINUE_STATE, 2
    VMReturn
    .balign 4, 0

PlasmaFrigate10_Movement_GruntBlocker_TeamPlasmaGruntM:
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_WALK_RIGHT_4F, 5
    Move MOVEMENT_WALK_DOWN_4F, 7
    MoveEnd

PlasmaFrigate10_Npc_GruntKyurem:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh, poor Kyurem.\nIt was cruelly forced to work.[f000]븁\u0000\nIt must have felt terrible."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate10_Text_OhPoorKyuremCruelly, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate10_Npc_GruntShipDesign:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Plasma Frigate is a ship designed\nto be ecological. It runs on[f000]븀\u0000\nKyurem's ice energy and solar panels.[f000]븁\u0000\nYou've got to keep the environment in\nmind when ruling a region like Unova."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate10_Text_PlasmaFrigateShipDesigned, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate10_Npc_GruntFColress:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Colress doesn't know N.\nI wonder how he'll react if he meets him."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate10_Text_ColressDoesntKnowN, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate10_Trigger_WarpPad3:
    ActorsPauseAll
    PlayerGetDirection 0x8021
    MapChangeWarpPad ZONE_PLASMA_FRIGATE_3, 11, 5, 32801
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate10_Trigger_WarpPad4:
    ActorsPauseAll
    PlayerGetDirection 0x8021
    MapChangeWarpPad ZONE_PLASMA_FRIGATE_4, 7, 14, 32801
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate10_Trigger_WarpPad6:
    ActorsPauseAll
    PlayerGetDirection 0x8021
    MapChangeWarpPad ZONE_PLASMA_FRIGATE_6, 8, 9, 32801
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate10_Trigger_SwitchA:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    WorkSetConst EVENT_WORK_LOCAL_01, 0
    WorkSetConst EVENT_WORK_LOCAL_02, 0
    WorkSetConst EVENT_WORK_LOCAL_03, 0
    PressSwitch 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate10_Trigger_SwitchB:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_01, 1
    WorkSetConst EVENT_WORK_LOCAL_00, 0
    WorkSetConst EVENT_WORK_LOCAL_02, 0
    WorkSetConst EVENT_WORK_LOCAL_03, 0
    PressSwitch 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate10_Trigger_SwitchC:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_02, 1
    WorkSetConst EVENT_WORK_LOCAL_00, 0
    WorkSetConst EVENT_WORK_LOCAL_01, 0
    WorkSetConst EVENT_WORK_LOCAL_03, 0
    PressSwitch 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate10_Trigger_SwitchD:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_LOCAL_03, 1
    WorkSetConst EVENT_WORK_LOCAL_00, 0
    WorkSetConst EVENT_WORK_LOCAL_01, 0
    WorkSetConst EVENT_WORK_LOCAL_02, 0
    PressSwitch 3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate10_Bg_PasswordDevice:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    VMStackPushFlag EVENT_FLAG_PLASMA_FRIGATE_FEMALE_GRUNT_DEFEATED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05AF
    // "There is a device...[f000]븁\u0000\nIt seems that a card key is necessary\nto enter a password."
    SystemMessage PlasmaFrigate10_Text_ThereDeviceSeemsCard, 2
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_067A

L_05AF:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_10_PASSWORD_DEVICE_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0670
    GetPasswordIndex EVENT_WORK_LOCAL_0A
    DebugPrint EVENT_WORK_LOCAL_0A
    SEPlay SEQ_SE_SW_PLAZMASHIP_01
    SEWait
    // "There is a device...\nIt seems to be for entering a password.[f000]븁\u0000\nWill you enter a password?"
    SystemMessage PlasmaFrigate10_Text_ThereDeviceSeemsEntering, 2
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0668
    MessageWindowCloseAll
    WorkSetConst 0x8024, 0
    EnterPassword 0x8024
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0652
    SEPlay SEQ_SE_SW_PLAZMASHIP_02
    // "You succeeded in\nentering the password!"
    SystemMessage PlasmaFrigate10_Text_SucceededEnteringPassword, 2
    SEWait
    MessageWaitAdvance
    MessageWindowCloseAll
    PlayGroupASecond 0
    VMSleep 8
    PlayGroupASecond 1
    VMSleep 8
    PlayGroupASecond 2
    VMSleep 8
    PlayGroupASecond 3
    // "All barriers were deactivated,\nand you can proceed now."
    SystemMessage PlasmaFrigate10_Text_AllBarriersWereDeactivated, 2
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_10_PASSWORD_DEVICE_STATE, 1
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_PASSWORD_DEVICE_USED
    VMJump L_0662

L_0652:
    SEPlay SEQ_SE_SW_PLAZMASHIP_03
    SEWait
    // "The password is not correct."
    SystemMessage PlasmaFrigate10_Text_PasswordNotCorrect, 2
    LastKeyWait
    MessageWindowCloseAll

L_0662:
    VMJump L_066A

L_0668:
    MessageWindowCloseAll

L_066A:
    VMJump L_067A

L_0670:
    // "All barriers were deactivated,\nand you can proceed now."
    SystemMessage PlasmaFrigate10_Text_AllBarriersWereDeactivated, 2
    LastKeyWait
    MessageWindowCloseAll

L_067A:
    WorkSetConst 0x8024, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate10_Trigger_ElectrifiedBarriers:
    ActorsPauseAll
    ActorCommandExec 255, PlasmaFrigate10_Movement_ElectrifiedBarriers_Player_1
    ActorCommandWait
    SEPlay SEQ_SE_SW_PLAZMASHIP_08
    ActorCommandExec 255, PlasmaFrigate10_Movement_ElectrifiedBarriers_Player_2
    ActorCommandWait
    SEWait
    // "Be careful!\nThe barriers are electrified!"
    InfoMessage PlasmaFrigate10_Text_CarefulBarriersElectrified, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06D0
    CallTrainerBattleEnd
    VMJump L_06D2

L_06D0:
    CallTrainerLose

L_06D2:
    VMReturn

PlasmaFrigate10_Movement_ElectrifiedBarriers_Player_1:
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

PlasmaFrigate10_Movement_ElectrifiedBarriers_Player_2:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_STAY_WALK_UP_4F, 2
    Move MOVEMENT_WALK_DOWN_4F, 2
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate10_Movement_ContinueWarning_Player_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

PlasmaFrigate10_Movement_GruntSpying_TeamPlasmaGruntM_2:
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

PlasmaFrigate10_Movement_ContinueWarning_Player_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate10_Movement_GruntSpying_TeamPlasmaGruntM_3:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PlasmaFrigate10_Movement_GruntSpying_TeamPlasmaGruntM_4:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PlasmaFrigate10_Movement_GruntSpying_Player:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PlasmaFrigate10_Movement_GruntSpying_TeamPlasmaGruntM_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
