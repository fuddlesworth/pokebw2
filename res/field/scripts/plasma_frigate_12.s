#include "asm/field_script.inc"
#include "text/script/plasma_frigate_12.h"

// Script plugin 12, from the zones that use this file

    ScriptEntry PlasmaFrigate12_Trigger_ElectrifiedBarriers
    ScriptEntry PlasmaFrigate12_Bg_PasswordDevice
    ScriptEntry PlasmaFrigate12_Init_Empty
    ScriptEntry PlasmaFrigate12_Init_EmptySecond
    ScriptEntry PlasmaFrigate12_Init_SwitchLight
    ScriptEntry PlasmaFrigate12_Event_GruntMultiBattle
    ScriptEntriesEnd

L_001A:
    VMStackPushFlag EVENT_FLAG_0x016c
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_003D
    ObjInitWarpGPosition 0, 0, 0, 0
    VMJump L_0047

L_003D:
    ObjInitWarpGPosition 2, 0, 0, 0

L_0047:
    VMReturn

PlasmaFrigate12_Init_Empty:
    VMCall L_001A
    VMHalt

PlasmaFrigate12_Init_EmptySecond:
    VMCall L_0067
    VMHalt

PlasmaFrigate12_Init_SwitchLight:
    VMCall L_0067
    VMCall L_001A
    VMHalt

L_0067:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_12_PASSWORD_DEVICE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0092
    SetSwitchLightState 0, 1
    SetSwitchLightState 1, 1
    SetSwitchLightState 2, 1
    SetSwitchLightState 3, 1

L_0092:
    VMReturn

PlasmaFrigate12_Event_GruntMultiBattle:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    ActorCommandExec 0, PlasmaFrigate12_Movement_GruntMultiBattle_Npc0_1
    ActorWalkRoute 255, 11, 12, 1, 8, 0
    ActorCommandWait
    // "Team Plasma: Who are you?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate12_Text_TeamPlasmaWho, 2, 5, 0
    MessageWindowCloseAll
    ActorCommandExec 0, PlasmaFrigate12_Movement_GruntMultiBattle_Npc0_2
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: Just to let you know...\nYou're about to feel my rage![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate12_Text_JustLetKnowYoure, 0, 6, 0
    MessageWindowCloseAll
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00FD
    CallTrainerMultiBattle 794, 798, 799, 0
    VMJump L_012A

L_00FD:
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0120
    CallTrainerMultiBattle 795, 798, 799, 0
    VMJump L_012A

L_0120:
    CallTrainerMultiBattle 796, 798, 799, 0

L_012A:
    VMCall L_03EC
    ActorCommandExec 2, PlasmaFrigate12_Movement_GruntMultiBattle_TeamPlasmaGruntM_1
    ActorCommandExec 1, PlasmaFrigate12_Movement_GruntMultiBattle_TeamPlasmaGruntF_1
    ActorCommandWait
    // "Team Plasma: Ugh...!\nWe have to tell the others.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate12_Text_TeamPlasmaUghWe, 2, 5, 0
    MessageWindowCloseAll
    // "Team Plasma: Oh no! At this rate,\nthey'll get through our barriers![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate12_Text_TeamPlasmaOhNo, 1, 3, 0
    MessageWindowCloseAll
    ActorCommandExec 2, PlasmaFrigate12_Movement_GruntMultiBattle_TeamPlasmaGruntM_2
    ActorCommandExec 1, PlasmaFrigate12_Movement_GruntMultiBattle_TeamPlasmaGruntF_2
    VMSleep 6
    ActorCommandExec 255, PlasmaFrigate12_Movement_GruntMultiBattle_Player_1
    ActorCommandExec 0, PlasmaFrigate12_Movement_GruntMultiBattle_Player_1
    ActorCommandWait
    ActorDelete 1
    ActorCommandExec 2, PlasmaFrigate12_Movement_GruntMultiBattle_TeamPlasmaGruntM_3
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 2
    SEWait
    // "[f000]Ā\u0001\u0001: They didn't have\nPurrloin with them![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate12_Text_TheyDidntHavePurrloin, 0, 6, 0
    MessageWindowCloseAll
    ActorCommandExec 255, PlasmaFrigate12_Movement_GruntMultiBattle_Player_2
    ActorCommandExec 0, PlasmaFrigate12_Movement_GruntMultiBattle_Player_2
    ActorCommandWait
    // "Barriers, huh...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate12_Text_BarriersHuh, 0, 0, 0
    MessageWindowCloseAll
    // "And there's a device where\nyou enter a password here...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate12_Text_TheresDeviceWhereEnter, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, PlasmaFrigate12_Movement_GruntMultiBattle_TeamPlasmaGruntF_1
    ActorCommandWait
    VMSleep 16
    ActorCommandExec 0, PlasmaFrigate12_Movement_GruntMultiBattle_TeamPlasmaGruntM_1
    ActorCommandExec 255, PlasmaFrigate12_Movement_GruntMultiBattle_TeamPlasmaGruntF_1
    ActorCommandWait
    // "That means...[f000]븁\u0000\nWe either have to find the password,\nor get it out of Team Plasma,[f000]븀\u0000\nto deactivate the barriers.[f000]븁\u0000\n[f000]Ā\u0001\u0000!\nLet's split up and find that password![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate12_Text_MeansWeEitherHave, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, PlasmaFrigate12_Movement_GruntMultiBattle_Npc0_3
    VMSleep 4
    ActorCommandExec 255, PlasmaFrigate12_Movement_GruntMultiBattle_Player_1
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 0
    SEWait
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_12_HIDE_MULTI_BATTLE_ACTORS
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_7_DISGUISE_SCENE_STATE, 1
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_5_ZINZOLIN_SCENE_STATE, 1
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_EXIT_TO_FRIGATE_12_STATE, 3
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_HIDE_CHEREN_MULTI_BATTLE
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_HIDE_ALERT_GRUNTS
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PlasmaFrigate12_Movement_GruntMultiBattle_Npc0_1:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate12_Movement_GruntMultiBattle_Npc0_2:
    Move MOVEMENT_STAY_WALK_UP_4F, 2
    MoveEnd

PlasmaFrigate12_Movement_GruntMultiBattle_TeamPlasmaGruntF_2:
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_WALK_DOWN_4F, 3
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_WALK_DOWN_4F, 2
    MoveEnd

PlasmaFrigate12_Movement_GruntMultiBattle_TeamPlasmaGruntM_2:
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_WALK_DOWN_4F, 4
    Move MOVEMENT_WALK_LEFT_4F, 2
    MoveEnd

PlasmaFrigate12_Movement_GruntMultiBattle_TeamPlasmaGruntM_3:
    Move MOVEMENT_WALK_DOWN_4F, 1
    MoveEnd

PlasmaFrigate12_Movement_GruntMultiBattle_Npc0_3:
    Move MOVEMENT_WALK_DOWN_4F, 2
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_WALK_DOWN_4F, 2
    MoveEnd

PlasmaFrigate12_Bg_PasswordDevice:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    VMStackPushFlag EVENT_FLAG_PLASMA_FRIGATE_FEMALE_GRUNT_DEFEATED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02C9
    // "There is a device...[f000]븁\u0000\nIt seems that a card key is necessary\nto enter a password."
    SystemMessage PlasmaFrigate12_Text_ThereDeviceSeemsCard, 2
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0394

L_02C9:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_12_PASSWORD_DEVICE_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_038A
    GetPasswordIndex EVENT_WORK_LOCAL_0A
    DebugPrint EVENT_WORK_LOCAL_0A
    SEPlay SEQ_SE_SW_PLAZMASHIP_01
    SEWait
    // "There is a device...\nIt seems to be for entering a password.[f000]븁\u0000\nWill you enter a password?"
    SystemMessage PlasmaFrigate12_Text_ThereDeviceSeemsEntering, 2
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0382
    MessageWindowCloseAll
    WorkSetConst 0x8020, 0
    EnterPassword 0x8020
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_036C
    SEPlay SEQ_SE_SW_PLAZMASHIP_02
    // "You succeeded in\nentering the password!"
    SystemMessage PlasmaFrigate12_Text_SucceededEnteringPassword, 2
    SEWait
    MessageWaitAdvance
    MessageWindowCloseAll
    PlaySwitchLightAnim 0
    VMSleep 8
    PlaySwitchLightAnim 1
    VMSleep 8
    PlaySwitchLightAnim 2
    VMSleep 8
    PlaySwitchLightAnim 3
    // "All the barriers were deactivated,\nand now you can proceed!"
    SystemMessage PlasmaFrigate12_Text_AllBarriersWereDeactivated, 2
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_12_PASSWORD_DEVICE_STATE, 1
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_PASSWORD_DEVICE_USED
    VMJump L_037C

L_036C:
    SEPlay SEQ_SE_SW_PLAZMASHIP_03
    SEWait
    // "The password is not correct."
    SystemMessage PlasmaFrigate12_Text_PasswordNotCorrect, 2
    LastKeyWait
    MessageWindowCloseAll

L_037C:
    VMJump L_0384

L_0382:
    MessageWindowCloseAll

L_0384:
    VMJump L_0394

L_038A:
    // "All the barriers were deactivated,\nand now you can proceed!"
    SystemMessage PlasmaFrigate12_Text_AllBarriersWereDeactivated, 2
    LastKeyWait
    MessageWindowCloseAll

L_0394:
    WorkSetConst 0x8020, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate12_Trigger_ElectrifiedBarriers:
    ActorsPauseAll
    ActorCommandExec 255, PlasmaFrigate12_Movement_ElectrifiedBarriers_Player_1
    ActorCommandWait
    SEPlay SEQ_SE_SW_PLAZMASHIP_08
    ActorCommandExec 255, PlasmaFrigate12_Movement_ElectrifiedBarriers_Player_2
    ActorCommandWait
    SEWait
    // "Be careful!\nThe barriers are electrified!"
    InfoMessage PlasmaFrigate12_Text_CarefulBarriersElectrified, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PlasmaFrigate12_Movement_ElectrifiedBarriers_Player_1:
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

PlasmaFrigate12_Movement_ElectrifiedBarriers_Player_2:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_STAY_WALK_UP_4F, 2
    Move MOVEMENT_WALK_DOWN_4F, 2
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

L_03EC:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0426
    PokemonPartyGetCount 0x8008, 2
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_041E
    PokemonPartyRecoverAll

L_041E:
    CallTrainerBattleEnd
    VMJump L_0428

L_0426:
    CallTrainerLose

L_0428:
    VMReturn
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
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

PlasmaFrigate12_Movement_GruntMultiBattle_Player_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate12_Movement_GruntMultiBattle_Player_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PlasmaFrigate12_Movement_GruntMultiBattle_TeamPlasmaGruntM_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PlasmaFrigate12_Movement_GruntMultiBattle_TeamPlasmaGruntF_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
