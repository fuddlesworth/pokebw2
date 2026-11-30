#include "asm/field_script.inc"
#include "text/script/plasma_frigate_2.h"

// Script plugin 12, from the zones that use this file

    ScriptEntry PlasmaFrigate2_Trigger_ElectrifiedBarriers
    ScriptEntry PlasmaFrigate2_Init_Empty
    ScriptEntry PlasmaFrigate2_Init_EmptySecond
    ScriptEntry PlasmaFrigate2_Trigger_SwitchA
    ScriptEntry PlasmaFrigate2_Trigger_SwitchB
    ScriptEntry PlasmaFrigate2_Trigger_SwitchC
    ScriptEntry PlasmaFrigate2_Trigger_SwitchD
    ScriptEntry PlasmaFrigate2_Init_SwitchLight
    ScriptEntry PlasmaFrigate2_Event_GruntMultiBattle
    ScriptEntriesEnd

PlasmaFrigate2_Init_Empty:
    VMCall L_0044
    VMHalt

PlasmaFrigate2_Init_EmptySecond:
    VMCall L_0073
    VMHalt

PlasmaFrigate2_Init_SwitchLight:
    VMCall L_0073
    VMCall L_0044
    VMHalt

L_0044:
    VMStackPushFlag EVENT_FLAG_0x016c
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0067
    ObjInitWarpGPosition 0, 0, 0, 0
    VMJump L_0071

L_0067:
    ObjInitWarpGPosition 6, 0, 0, 0

L_0071:
    VMReturn

L_0073:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_A_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0092
    SetSwitchLightState 0, 0
    VMJump L_0098

L_0092:
    SetSwitchLightState 0, 1

L_0098:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_B_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00B7
    SetSwitchLightState 1, 0
    VMJump L_00BD

L_00B7:
    SetSwitchLightState 1, 1

L_00BD:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_C_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00DC
    SetSwitchLightState 2, 0
    VMJump L_00E2

L_00DC:
    SetSwitchLightState 2, 1

L_00E2:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_BARRIER_D_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0101
    SetSwitchLightState 3, 0
    VMJump L_0107

L_0101:
    SetSwitchLightState 3, 1

L_0107:
    VMReturn

PlasmaFrigate2_Event_GruntMultiBattle:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    ActorCommandExec 0, PlasmaFrigate2_Movement_GruntMultiBattle_Npc0_1
    ActorWalkRoute 255, 11, 12, 1, 8, 0
    ActorCommandWait
    // "Team Plasma: Who are you?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate2_Text_TeamPlasmaWho, 2, 5, 0
    MessageWindowCloseAll
    ActorCommandExec 0, PlasmaFrigate2_Movement_GruntMultiBattle_Npc0_2
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: Just to let you know...\nYou're about to feel my rage![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate2_Text_JustLetKnowYoure, 0, 6, 0
    MessageWindowCloseAll
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0172
    CallTrainerMultiBattle 794, 798, 799, 0
    VMJump L_019F

L_0172:
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0195
    CallTrainerMultiBattle 795, 798, 799, 0
    VMJump L_019F

L_0195:
    CallTrainerMultiBattle 796, 798, 799, 0

L_019F:
    VMCall L_060F
    // "Team Plasma: Ugh!\nWe have to tell the others.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate2_Text_TeamPlasmaUghWe, 2, 5, 0
    MessageWindowCloseAll
    // "Team Plasma: Oh no!\nWe have to protect the switches![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate2_Text_TeamPlasmaOhNo, 1, 3, 0
    MessageWindowCloseAll
    ActorCommandExec 2, PlasmaFrigate2_Movement_GruntMultiBattle_TeamPlasmaGruntM_1
    ActorCommandExec 1, PlasmaFrigate2_Movement_GruntMultiBattle_TeamPlasmaGruntF_1
    ActorCommandWait
    ActorCommandExec 2, PlasmaFrigate2_Movement_GruntMultiBattle_TeamPlasmaGruntM_2
    ActorCommandExec 1, PlasmaFrigate2_Movement_GruntMultiBattle_TeamPlasmaGruntF_2
    VMSleep 6
    ActorCommandExec 255, PlasmaFrigate2_Movement_GruntMultiBattle_Player_1
    ActorCommandExec 0, PlasmaFrigate2_Movement_GruntMultiBattle_Player_1
    ActorCommandWait
    ActorDelete 1
    ActorCommandExec 2, PlasmaFrigate2_Movement_GruntMultiBattle_TeamPlasmaGruntM_3
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 2
    SEWait
    // "[f000]Ā\u0001\u0001: They didn't have\nPurrloin with them![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate2_Text_TheyDidntHavePurrloin, 0, 6, 0
    MessageWindowCloseAll
    ActorCommandExec 255, PlasmaFrigate2_Movement_GruntMultiBattle_Player_2
    ActorCommandExec 0, PlasmaFrigate2_Movement_GruntMultiBattle_Player_2
    ActorCommandWait
    // "Barriers, huh...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate2_Text_BarriersHuh, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, PlasmaFrigate2_Movement_GruntMultiBattle_TeamPlasmaGruntM_1
    ActorCommandExec 255, PlasmaFrigate2_Movement_GruntMultiBattle_TeamPlasmaGruntF_1
    ActorCommandWait
    // "The Team Plasma member was saying...[f000]븁\u0000\nOh, I got it. We should press the\nswitches to deactivate the barriers![f000]븁\u0000\n[f000]Ā\u0001\u0000! Let's split up and\nlook for them![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate2_Text_TeamPlasmaMemberSaying, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, PlasmaFrigate2_Movement_GruntMultiBattle_Npc0_3
    VMSleep 4
    ActorCommandExec 255, PlasmaFrigate2_Movement_GruntMultiBattle_Player_1
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 0
    SEWait
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_2_HIDE_MULTI_BATTLE_ACTORS
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_7_DISGUISE_SCENE_STATE, 1
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_5_ZINZOLIN_SCENE_STATE, 1
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_EXIT_TO_FRIGATE_2_STATE, 3
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_HIDE_CHEREN_MULTI_BATTLE
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PlasmaFrigate2_Movement_GruntMultiBattle_Npc0_1:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate2_Movement_GruntMultiBattle_Npc0_2:
    Move MOVEMENT_STAY_WALK_UP_4F, 2
    MoveEnd

PlasmaFrigate2_Movement_GruntMultiBattle_TeamPlasmaGruntF_2:
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_WALK_DOWN_4F, 3
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_WALK_DOWN_4F, 2
    MoveEnd

PlasmaFrigate2_Movement_GruntMultiBattle_TeamPlasmaGruntM_2:
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_WALK_DOWN_4F, 4
    Move MOVEMENT_WALK_LEFT_4F, 2
    MoveEnd

PlasmaFrigate2_Movement_GruntMultiBattle_TeamPlasmaGruntM_3:
    Move MOVEMENT_WALK_DOWN_4F, 1
    MoveEnd

PlasmaFrigate2_Movement_GruntMultiBattle_Npc0_3:
    Move MOVEMENT_WALK_DOWN_4F, 2
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_WALK_DOWN_4F, 2
    MoveEnd

PlasmaFrigate2_Trigger_SwitchA:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_BARRIER_A_STATE, 1
    SEPlay SEQ_SE_SW_PLAZMASHIP_04
    // "From behind the wall,\nyou heard the sound[f000]븀\u0000\nof a barrier being deactivated!"
    InfoMessage PlasmaFrigate2_Text_FromBehindWallHeard, 2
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
    VMJumpIf CMP_STACK, L_0350
    MessageWaitAdvance
    VMJump L_0352

L_0350:
    LastKeyWait

L_0352:
    MessageWindowCloseAll
    SEWait
    PlaySwitchAnim 0
    PlaySwitchLightAnim 0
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
    VMJumpIf CMP_STACK, L_03AA
    // "All the barriers were deactivated,\nand now you can proceed!"
    InfoMessage PlasmaFrigate2_Text_AllBarriersWereDeactivated, 2
    LastKeyWait
    MessageWindowCloseAll

L_03AA:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate2_Trigger_SwitchB:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_BARRIER_B_STATE, 1
    SEPlay SEQ_SE_SW_PLAZMASHIP_04
    // "From behind the wall,\nyou heard the sound[f000]븀\u0000\nof a barrier being deactivated!"
    InfoMessage PlasmaFrigate2_Text_FromBehindWallHeard, 2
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
    VMJumpIf CMP_STACK, L_040C
    MessageWaitAdvance
    VMJump L_040E

L_040C:
    LastKeyWait

L_040E:
    MessageWindowCloseAll
    SEWait
    PlaySwitchAnim 1
    PlaySwitchLightAnim 1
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
    VMJumpIf CMP_STACK, L_0466
    // "All the barriers were deactivated,\nand now you can proceed!"
    InfoMessage PlasmaFrigate2_Text_AllBarriersWereDeactivated, 2
    LastKeyWait
    MessageWindowCloseAll

L_0466:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate2_Trigger_SwitchC:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_BARRIER_C_STATE, 1
    SEPlay SEQ_SE_SW_PLAZMASHIP_04
    // "From behind the wall,\nyou heard the sound[f000]븀\u0000\nof a barrier being deactivated!"
    InfoMessage PlasmaFrigate2_Text_FromBehindWallHeard, 2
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
    VMJumpIf CMP_STACK, L_04C8
    MessageWaitAdvance
    VMJump L_04CA

L_04C8:
    LastKeyWait

L_04CA:
    MessageWindowCloseAll
    SEWait
    PlaySwitchAnim 2
    PlaySwitchLightAnim 2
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
    VMJumpIf CMP_STACK, L_0522
    // "All the barriers were deactivated,\nand now you can proceed!"
    InfoMessage PlasmaFrigate2_Text_AllBarriersWereDeactivated, 2
    LastKeyWait
    MessageWindowCloseAll

L_0522:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate2_Trigger_SwitchD:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_BARRIER_D_STATE, 1
    SEPlay SEQ_SE_SW_PLAZMASHIP_04
    // "From behind the wall,\nyou heard the sound[f000]븀\u0000\nof a barrier being deactivated!"
    InfoMessage PlasmaFrigate2_Text_FromBehindWallHeard, 2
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
    VMJumpIf CMP_STACK, L_0584
    MessageWaitAdvance
    VMJump L_0586

L_0584:
    LastKeyWait

L_0586:
    MessageWindowCloseAll
    SEWait
    PlaySwitchAnim 3
    PlaySwitchLightAnim 3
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
    VMJumpIf CMP_STACK, L_05DE
    // "All the barriers were deactivated,\nand now you can proceed!"
    InfoMessage PlasmaFrigate2_Text_AllBarriersWereDeactivated, 2
    LastKeyWait
    MessageWindowCloseAll

L_05DE:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate2_Trigger_ElectrifiedBarriers:
    ActorsPauseAll
    ActorCommandExec 255, PlasmaFrigate2_Movement_ElectrifiedBarriers_Player_1
    ActorCommandWait
    SEPlay SEQ_SE_SW_PLAZMASHIP_08
    ActorCommandExec 255, PlasmaFrigate2_Movement_ElectrifiedBarriers_Player_2
    ActorCommandWait
    SEWait
    // "Be careful!\nThe barriers are electrified!"
    InfoMessage PlasmaFrigate2_Text_CarefulBarriersElectrified, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_060F:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0649
    PokemonPartyGetCount 0x8008, 2
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0641
    PokemonPartyRecoverAll

L_0641:
    CallTrainerBattleEnd
    VMJump L_064B

L_0649:
    CallTrainerLose

L_064B:
    VMReturn
    .balign 4, 0

PlasmaFrigate2_Movement_ElectrifiedBarriers_Player_1:
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

PlasmaFrigate2_Movement_ElectrifiedBarriers_Player_2:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_STAY_WALK_UP_4F, 2
    Move MOVEMENT_WALK_DOWN_4F, 2
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd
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

PlasmaFrigate2_Movement_GruntMultiBattle_Player_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate2_Movement_GruntMultiBattle_Player_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PlasmaFrigate2_Movement_GruntMultiBattle_TeamPlasmaGruntM_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PlasmaFrigate2_Movement_GruntMultiBattle_TeamPlasmaGruntF_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
