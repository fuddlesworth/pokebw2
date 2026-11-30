#include "asm/field_script.inc"
#include "text/script/plasma_frigate.h"

    ScriptEntry PlasmaFrigate_Init_SetPosition
    ScriptEntry PlasmaFrigate_Init_WarpPosition
    ScriptEntry PlasmaFrigate_Init_ResetFlags
    ScriptEntry PlasmaFrigate_Trigger_ExitToFrigate12
    ScriptEntry PlasmaFrigate_Trigger_ExitToFrigate2
    ScriptEntry PlasmaFrigate_Npc_CherenMultiBattle
    ScriptEntry PlasmaFrigate_Npc_ZinzolinCheren
    ScriptEntry PlasmaFrigate_Npc_GruntGoGo
    ScriptEntry PlasmaFrigate_Npc_GruntWhatsTrainer
    ScriptEntry PlasmaFrigate_Npc_GruntGymLeader
    ScriptEntry PlasmaFrigate_Npc_GruntTchIts
    ScriptEntry PlasmaFrigate_Npc_GruntGuyMore
    ScriptEntry PlasmaFrigate_Npc_GruntLookAround
    ScriptEntry PlasmaFrigate_Npc_GruntStrong
    ScriptEntry PlasmaFrigate_Npc_GruntLittlePunk
    ScriptEntry PlasmaFrigate_Npc_GruntImNot
    ScriptEntry PlasmaFrigate_Npc_GruntWhatsGym
    ScriptEntry PlasmaFrigate_Npc_GruntDidntStand
    ScriptEntry PlasmaFrigate_Npc_GruntFSniff
    ScriptEntry PlasmaFrigate_Npc_GruntIntruders
    ScriptEntry PlasmaFrigate_Npc_GruntLetThemThrough
    ScriptEntry PlasmaFrigate_Init_CherenDisguise
    ScriptEntry PlasmaFrigate_Init_GruntBattle
    ScriptEntry PlasmaFrigate_Npc_GruntSleeping
    ScriptEntry PlasmaFrigate_Npc_GruntSky
    ScriptEntry PlasmaFrigate_Npc_GruntBattle
    ScriptEntry PlasmaFrigate_Npc_GruntDontTryToLeave
    ScriptEntry PlasmaFrigate_Npc_GruntSwimsuit
    ScriptEntry PlasmaFrigate_Npc_ColressBattle
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

PlasmaFrigate_Init_ResetFlags:
    VMCall L_0277
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00AD
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_LOCATION, 3

L_00AD:
    VMStackPushFlag EVENT_FLAG_PLASMA_FRIGATE_4_COLRESS_REMATCH_DONE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_DAILY_PLASMA_FRIGATE_COLRESS_BATTLE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00D8
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_HIDE_COLRESS_BATTLE
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_4_HIDE_COLRESS_REMATCH

L_00D8:
    VMHalt

PlasmaFrigate_Init_SetPosition:
    GameGetVersion 0x8020
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_EXIT_TO_FRIGATE_12_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_EXIT_TO_FRIGATE_2_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_011D
    DebugPrint 12
    ActorSetGPosition 0, 12, 0, 29, 3
    ActorSetGPosition 255, 8, 0, 30, 3

L_011D:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_CHEREN_DISGUISE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_013C
    ActorSetGPosition 255, 9, 0, 30, 3

L_013C:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_CHEREN_DISGUISE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_CHEREN_DISGUISE_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_020B
    DebugPrint 22
    ActorSetGPosition 0, 13, 0, 34, 1
    ActorSetGPosition 1, 11, 0, 28, 0
    ActorSetGPosition 2, 10, 0, 31, 3
    ActorSetGPosition 4, 14, 0, 31, 2
    ActorSetGPosition 5, 12, 0, 27, 1
    ActorSetGPosition 6, 11, 0, 27, 1
    ActorSetGPosition 7, 13, 0, 35, 0
    ActorSetGPosition 8, 12, 0, 35, 0
    ActorSetGPosition 3, 14, 0, 36, 0
    ActorSetGPosition 9, 11, 0, 36, 0
    ActorSetGPosition 10, 15, 0, 35, 2
    ActorSetGPosition 11, 14, 0, 28, 2
    ActorSetGPosition 12, 13, 0, 26, 1
    ActorSetGPosition 13, 14, 0, 27, 2

L_020B:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_EXIT_TO_FRIGATE_12_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0248
    ActorSetGPosition 14, 18, 0, 45, 0
    ActorSetGPosition 15, 19, 0, 46, 0
    ActorSetGPosition 0, 18, 0, 16, 0
    VMJump L_0267

L_0248:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_EXIT_TO_FRIGATE_2_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0267
    ActorSetGPosition 0, 18, 0, 16, 0

L_0267:
    VMCall L_0277
    VMHalt

PlasmaFrigate_Init_WarpPosition:
    VMCall L_0277
    VMHalt

L_0277:
    WorkSetConst 0x8024, 0
    GameGetVersion 0x8024
    VMStackPush 0x8024
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02AE
    ObjInitWarpGPosition 2, 0, 0, 0
    ObjInitWarpGPosition 3, 0, 0, 0
    VMJump L_02D5

L_02AE:
    VMStackPush 0x8024
    VMStackPushConst 22
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02D5
    ObjInitWarpGPosition 1, 0, 0, 0
    ObjInitWarpGPosition 0, 0, 0, 0

L_02D5:
    VMStackPush EVENT_WORK_PWT_CLAY_BUILDING_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0302
    ObjInitWarpGPosition 6, 0, 0, 0
    ObjInitWarpGPosition 7, 0, 0, 0
    VMJump L_0343

L_0302:
    VMStackPush EVENT_WORK_ROUTE_21_GANGPLANK_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_032F
    ObjInitWarpGPosition 4, 0, 0, 0
    ObjInitWarpGPosition 7, 0, 0, 0
    VMJump L_0343

L_032F:
    ObjInitWarpGPosition 4, 0, 0, 0
    ObjInitWarpGPosition 6, 0, 0, 0

L_0343:
    WorkSetConst 0x8024, 0
    VMReturn

PlasmaFrigate_Init_CherenDisguise:
    ActorsPauseAll
    DebugPrint 8
    ActorWalkRoute 255, 12, 31, 1, 8, 1
    ActorWalkRoute 0, 13, 32, 1, 8, 1
    ActorWalkRoute 1, 14, 31, 1, 8, 1
    ActorCommandWait
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    ActorCommandExec 0, PlasmaFrigate_Movement_CherenDisguise_Npc0_1
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: This ship...[f000]븁\u0000\nWhy is it so cold?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_ShipWhyCold, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, PlasmaFrigate_Movement_CherenDisguise_Npc1_1
    ActorCommandWait
    // "Cheren: And...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_Cheren, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, PlasmaFrigate_Movement_CherenDisguise_Npc1_2
    ActorCommandWait
    // "It seems like it's disguised\nas an old sailboat...[f000]븀\u0000\nBut that can't be it, right?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_SeemsLikeItsDisguised, 1, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 2, 13, 29, 1, 8, 1
    VMSleep 16
    ActorCommandExec 0, PlasmaFrigate_Movement_CherenDisguise_Npc0_2
    ActorCommandExec 1, PlasmaFrigate_Movement_CherenDisguise_Npc0_2
    ActorCommandExec 255, PlasmaFrigate_Movement_CherenDisguise_Npc0_2
    ActorCommandWait
    ActorCommandWait
    // "Team Plasma: Why should you care?[f000]븁\u0000\nBy the time we're done with you,\nit won't matter anyway![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaWhyShould, 2, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 5, 12, 27, 1, 8, 1
    ActorWalkRoute 6, 11, 27, 1, 8, 1
    ActorWalkRoute 11, 14, 28, 1, 8, 1
    ActorWalkRoute 12, 13, 26, 1, 8, 1
    ActorWalkRoute 13, 14, 27, 1, 8, 1
    ActorCommandWait
    WordSetLoadRivalName 1
    BGMPlay SEQ_BGM_SW_D_27_F_AJITO
    FlagReset EVENT_FLAG_0x0a00
    BGMAmbienceResume
    // "[f000]Ā\u0001\u0001: You guys...\nSeriously, this is Team Plasma's base?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_GuysSeriouslyTeamPlasmas, 0, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 4, 14, 33, 1, 8, 1
    VMSleep 32
    ActorCommandExec 1, PlasmaFrigate_Movement_CherenDisguise_Npc1_3
    VMSleep 8
    ActorCommandExec 0, PlasmaFrigate_Movement_CherenDisguise_Npc1_3
    ActorCommandExec 255, PlasmaFrigate_Movement_CherenDisguise_Npc1_3
    ActorCommandWait
    // "Team Plasma: Correct answer![f000]븁\u0000\nSo that's why, as you can see...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaCorrectAnswer, 4, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 8, 12, 35, 1, 8, 1
    ActorWalkRoute 7, 13, 35, 1, 8, 1
    ActorWalkRoute 3, 14, 36, 1, 8, 1
    ActorWalkRoute 9, 11, 36, 1, 8, 1
    ActorWalkRoute 10, 15, 35, 1, 8, 1
    ActorCommandWait
    // "There are so many of us here![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_ThereManyUsHere, 4, 0, 0
    MessageWindowCloseAll
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Is this all?\nI think you need more backup.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_AllThinkNeedMore, 0, 0, 0
    MessageWindowCloseAll
    // "Team Plasma: Ha ha ha! Oooh, I'm\nso scared, big tough guy![f000]븁\u0000\nOK!\nPulverize these punks![f000]븀\u0000\nPlasmaaaa![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaHaHa, 2, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, PlasmaFrigate_Movement_CherenDisguise_Npc0_2
    ActorCommandExec 1, PlasmaFrigate_Movement_CherenDisguise_Npc1_1
    ActorCommandExec 255, PlasmaFrigate_Movement_CherenDisguise_Player_1
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: Hey, just to let you know...[f000]븁\u0000\nI'm about to unleash my rage![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_HeyJustLetKnow, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 2, PlasmaFrigate_Movement_CherenDisguise_TeamPlasmaGruntM_1
    ActorCommandExec 4, PlasmaFrigate_Movement_CherenDisguise_TeamPlasmaGruntM_2
    ActorCommandExec 0, PlasmaFrigate_Movement_CherenDisguise_Npc0_3
    ActorCommandExec 1, PlasmaFrigate_Movement_CherenDisguise_Npc1_4
    ActorCommandExec 255, PlasmaFrigate_Movement_CherenDisguise_Player_2
    VMSleep 16
    ActorCommandExec 13, PlasmaFrigate_Movement_CherenDisguise_Npc1_1
    ActorCommandExec 10, PlasmaFrigate_Movement_CherenDisguise_Npc1_1
    ActorCommandExec 11, PlasmaFrigate_Movement_CherenDisguise_Npc1_1
    ActorCommandWait
    // "Team Plasma: You're first![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaYoureFirst, 2, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 2, PlasmaFrigate_Movement_CherenDisguise_TeamPlasmaGruntM_3
    ActorCommandExec 255, PlasmaFrigate_Movement_CherenDisguise_Npc1_1
    ActorCommandWait
    CallTrainerBattle TRAINER_TEAM_PLASMA_GRUNT_5, 0, 0
    VMCall L_1268
    ActorCommandExec 2, PlasmaFrigate_Movement_CherenDisguise_TeamPlasmaGruntM_4
    ActorCommandWait
    // "Team Plasma: Next! Next!\nHurry up already![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaNextNext, 2, 0, 0
    MessageWindowCloseAll
    // "Team Plasma: It's my turn!\nActually, it's Trubbish time![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaItsTurn, 4, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 4, PlasmaFrigate_Movement_CherenDisguise_TeamPlasmaGruntM_5
    ActorCommandExec 255, PlasmaFrigate_Movement_CherenDisguise_Player_1
    ActorCommandWait
    CallTrainerBattle TRAINER_TEAM_PLASMA_GRUNT_6, 0, 0
    VMCall L_1268
    // "Team Plasma: What's with this Trainer?![f000]븁\u0000\nThis reminds me of that Trainer who\nmessed with us two years ago...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaWhatsTrainer, 4, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 4, PlasmaFrigate_Movement_CherenDisguise_TeamPlasmaGruntM_6
    ActorCommandWait
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_CHEREN_DISGUISE_STATE, 2
    HollowRivalSetValue 0, 0
    HollowRivalSetValue 1, 16
    HollowRivalSetValue 2, 4
    HollowRivalSetValue 4, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PlasmaFrigate_Movement_CherenDisguise_Npc1_2:
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 9
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 8
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 9
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 8
    MoveEnd

PlasmaFrigate_Movement_CherenDisguise_TeamPlasmaGruntM_1:
    Move MOVEMENT_WALK_LEFT_8F, 3
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PlasmaFrigate_Movement_CherenDisguise_TeamPlasmaGruntM_2:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PlasmaFrigate_Movement_CherenDisguise_Npc1_4:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 3
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate_Movement_CherenDisguise_Npc0_3:
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

PlasmaFrigate_Movement_CherenDisguise_TeamPlasmaGruntM_4:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

PlasmaFrigate_Movement_CherenDisguise_TeamPlasmaGruntM_6:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

PlasmaFrigate_Npc_CherenMultiBattle:
    ActorsPauseAll
    WordSetLoadRivalName 1
    WordSetPlayerName 0
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_CHEREN_DISGUISE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0701
    SEPlay SEQ_SE_MESSAGE
    // "[f000]Ā\u0001\u0001: This is a piece of cake!\nGo back up Cheren!"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_PieceCakeGoBack, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_08AF

L_0701:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_CHEREN_DISGUISE_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0852
    SEPlay SEQ_SE_MESSAGE
    // "[f000]Ā\u0001\u0001: I'm gonna end this,\nso back me up![f000]븁\u0000\nOK, Plasma punk, are YOU the thief\nwho stole a Purrloin in Aspertia[f000]븀\u0000\nfive years back?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_ImGonnaEndBack, 0, 0, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8022, 0x8023
    VMStackPush 0x8022
    VMStackPushConst 14
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 34
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_075D
    ActorCommandExec 255, PlasmaFrigate_Movement_CherenMultiBattle_Player_1
    VMJump L_0796

L_075D:
    VMStackPush 0x8022
    VMStackPushConst 13
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 33
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_078E
    ActorCommandExec 255, PlasmaFrigate_Movement_CherenMultiBattle_Player_2
    VMJump L_0796

L_078E:
    ActorCommandExec 255, PlasmaFrigate_Movement_CherenDisguise_Player_2

L_0796:
    ActorCommandExec 7, PlasmaFrigate_Movement_CherenMultiBattle_TeamPlasmaGruntM
    ActorCommandExec 8, PlasmaFrigate_Movement_CherenMultiBattle_TeamPlasmaGruntM
    ActorCommandWait
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_07CB
    CallTrainerMultiBattle 368, 376, 377, 0
    VMJump L_07F8

L_07CB:
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_07EE
    CallTrainerMultiBattle 369, 376, 377, 0
    VMJump L_07F8

L_07EE:
    CallTrainerMultiBattle 370, 376, 377, 0

L_07F8:
    VMCall L_1268
    WordSetLoadRivalName 1
    WordSetPlayerName 0
    VMCall L_0A60
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_CHEREN_DISGUISE_STATE, 4
    WorkSetConst EVENT_WORK_PWT_CLAY_BUILDING_STATE, 4
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_HIDE_CHEREN_MULTI_BATTLE
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_HIDE_CORRIDOR_GRUNTS
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_HIDE_ZINZOLIN_CHEREN
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_HIDE_ZINZOLIN_CUTSCENE
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_HIDE_SHADOW_TRIAD_CUTSCENE
    FlagReset EVENT_FLAG_PWT_HIDE_RIVAL_PASSERBY
    FlagReset EVENT_FLAG_PWT_HIDE_CHEREN_PASSERBY
    FlagSet EVENT_FLAG_PWT_HIDE_COLRESS
    MapReplaceSetEvent 4, 0, 0
    RTReserveScript SCRIPT_ID(PWT_Event_ShadowTriadChase)
    MapChangeWarp ZONE_PWT, 197, 491, 0
    VMJump L_08AF

L_0852:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_EXIT_TO_FRIGATE_12_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_EXIT_TO_FRIGATE_12_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_0895
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "[f000]Ā\u0001\u0001: Take care of that guy!\nHe's no problem for you, right?[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TakeCareGuyHes, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_08AF

L_0895:
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "[f000]Ā\u0001\u0001: I'm fine...\nLet's try to find a way inside."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_ImFineLetsTry, 0, 0
    LastKeyWait
    ActorMessageClose

L_08AF:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PlasmaFrigate_Movement_CherenMultiBattle_Player_1:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

PlasmaFrigate_Movement_CherenMultiBattle_Player_2:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

PlasmaFrigate_Npc_ZinzolinCheren:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_CHEREN_DISGUISE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0A28
    SEPlay SEQ_SE_MESSAGE
    // "Team Plasma: Tch!\nIt's two against one now![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaTchIts, 5, 0, 0
    MessageWindowCloseAll
    PlayerGetDirection 0x8021
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0926
    ActorCommandExec 1, PlasmaFrigate_Movement_CherenDisguise_Player_2
    VMJump L_094F

L_0926:
    VMStackPush 0x8021
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0947
    ActorCommandExec 1, PlasmaFrigate_Movement_CherenDisguise_Npc1_1
    VMJump L_094F

L_0947:
    ActorCommandExec 1, PlasmaFrigate_Movement_CherenDisguise_Player_1

L_094F:
    ActorCommandWait
    // "Cheren: [f000]Ā\u0001\u0000![f000]븁\u0000\nI'd like to show them what the two of us\ncan do, so could you help me out?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_CherenIdLikeShow, 1, 0, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8022, 0x8023
    VMStackPush 0x8022
    VMStackPushConst 10
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 28
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0996
    ActorCommandExec 255, PlasmaFrigate_Movement_ZinzolinCheren_Player_1
    VMJump L_09CF

L_0996:
    VMStackPush 0x8022
    VMStackPushConst 11
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 29
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_09C7
    ActorCommandExec 255, PlasmaFrigate_Movement_ZinzolinCheren_Player_2
    VMJump L_09CF

L_09C7:
    ActorCommandExec 255, PlasmaFrigate_Movement_CherenDisguise_Npc0_2

L_09CF:
    ActorCommandExec 5, PlasmaFrigate_Movement_ZinzolinCheren_TeamPlasmaGruntM_1
    ActorCommandExec 6, PlasmaFrigate_Movement_ZinzolinCheren_TeamPlasmaGruntM_1
    ActorCommandExec 1, PlasmaFrigate_Movement_CherenDisguise_Npc0_2
    ActorCommandWait
    CallTrainerMultiBattle 371, 374, 375, 0
    VMCall L_1268
    WordSetPlayerName 0
    ActorCommandExec 255, PlasmaFrigate_Movement_CherenDisguise_Npc1_1
    ActorCommandExec 1, PlasmaFrigate_Movement_CherenDisguise_Player_1
    ActorCommandWait
    // "Cheren: Thanks!\nYou've really become much stronger![f000]븁\u0000\nHelp out [f000]Ā\u0001\u0001\nnext, OK?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_CherenThanksYouveReally, 1, 0, 0
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_CHEREN_DISGUISE_STATE, 3
    VMJump L_0A3C

L_0A28:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Cheren: There are so many of them.\nWhat a bother!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_CherenThereManyThem, 0, 0
    LastKeyWait
    ActorMessageClose

L_0A3C:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PlasmaFrigate_Movement_ZinzolinCheren_Player_1:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate_Movement_ZinzolinCheren_Player_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

L_0A60:
    WordSetLoadRivalName 1
    WordSetPlayerName 0
    MultiMessage 63, 6, 20, 1
    VMSleep 26
    MultiMessage 64, 4, 11, 2
    VMSleep 26
    MessageWindowCloseNumber 1
    MultiMessage 65, 13, 2, 3
    VMSleep 26
    MessageWindowCloseNumber 2
    MultiMessage 66, 18, 14, 4
    VMSleep 26
    MessageWindowCloseNumber 3
    VMSleep 26
    MessageWindowCloseNumber 4
    // "[f000]Ā\u0001\u0001: That's the last of 'em![f000]븁\u0000\nWell now... Why don't you tell me\neverything you know about Purrloin?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_ThatsLastEmWell, 0, 3, 0
    MessageWindowCloseAll
    ActorCommandExec 1, PlasmaFrigate_Movement_CherenDisguise_Npc1_1
    ActorCommandWait
    // "Cheren: Good idea...[f000]븁\u0000\nThere are a lot of things I want\nto ask about as well.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_CherenGoodIdeaThere, 1, 5, 0
    MessageWindowCloseAll
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_HIDE_ZINZOLIN_CUTSCENE
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_HIDE_SHADOW_TRIAD_CUTSCENE
    SEPlay SEQ_SE_KAIDAN
    ActorAdd 16
    SEWait
    BGMPlay SEQ_BGM_E_7_SAGE
    // "???: What is going on?[f000]븁\u0000"
    InfoMessage PlasmaFrigate_Text_WhatGoing, 1
    MessageWindowCloseAll
    ActorCommandExec 1, PlasmaFrigate_Movement_CherenDisguise_Npc0_2
    ActorWalkRoute 16, 13, 30, 1, 8, 1
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0xd8000, 0, 0x1f9000, 30
    ActorCommandExec 5, PlasmaFrigate_Movement_ZinzolinCheren_TeamPlasmaGruntM_2
    ActorCommandExec 12, PlasmaFrigate_Movement_ZinzolinCheren_TeamPlasmaGruntM_3
    VMSleep 10
    ActorCommandExec 6, PlasmaFrigate_Movement_CherenDisguise_Player_1
    ActorCommandExec 11, PlasmaFrigate_Movement_CherenDisguise_Npc1_1
    ActorCommandExec 13, PlasmaFrigate_Movement_CherenDisguise_Npc1_1
    ActorCommandWait
    EvCameraWait
    ActorCommandExec 16, PlasmaFrigate_Movement_ZinzolinCheren_Npc16_1
    ActorCommandWait
    // "Cheren: Oh, good grief...[f000]븁\u0000\nYou're the person who was\nshivering in the Cold Storage, right?[f000]븁\u0000\nWasn't your name Zinzolin?[f000]븁\u0000\nYou're going to have to tell me what\nyou're planning to do with this ship.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_CherenOhGoodGrief, 1, 6, 0
    MessageWindowCloseAll
    // "Zinzolin: YOU![f000]븁\u0000\nOnce again, we will use the\nlegendary Dragon-type Pokémon[f000]븀\u0000\nand we will rule the Unova region![f000]븁\u0000\nCurious Trainers, we shall not\nlet you run around as you please![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_ZinzolinOnceAgainWe, 16, 5, 0
    MessageWindowCloseAll
    ActorCommandExec 16, PlasmaFrigate_Movement_ZinzolinCheren_Npc16_2
    ActorCommandWait
    // "Shadow Triad!\nGet them out of here![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_ShadowTriadGetThem, 16, 5, 0
    MessageWindowCloseAll
    BGMChangeMap
    EvCameraMoveToDefault 24
    ActorAdd 17
    ActorCommandExec 17, PlasmaFrigate_Movement_ZinzolinCheren_Npc17
    ActorAdd 18
    ActorAdd 19
    ActorCommandExec 18, PlasmaFrigate_Movement_ZinzolinCheren_Npc17
    ActorCommandExec 19, PlasmaFrigate_Movement_ZinzolinCheren_Npc17
    ActorCommandWait
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    // "Shadow Triad: By the way,\nwe are not your...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_ShadowTriadByWay, 17, 4, 0
    MessageWindowCloseAll
    ActorCommandExec 16, PlasmaFrigate_Movement_CherenDisguise_Player_2
    ActorCommandWait
    // "Zinzolin: I know!\nBut kick them out of here now![f000]븁\u0000"
    InfoMessage PlasmaFrigate_Text_ZinzolinKnowButKick, 1
    MessageWindowCloseAll
    // "Shadow Triad: Move.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_ShadowTriadMove, 17, 4, 0
    MessageWindowCloseAll
    VMReturn
    .balign 4, 0

PlasmaFrigate_Movement_ZinzolinCheren_TeamPlasmaGruntM_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

PlasmaFrigate_Movement_ZinzolinCheren_TeamPlasmaGruntM_3:
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

PlasmaFrigate_Movement_ZinzolinCheren_Npc16_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

PlasmaFrigate_Movement_ZinzolinCheren_Npc16_2:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PlasmaFrigate_Movement_ZinzolinCheren_Npc17:
    Move MOVEMENT_ANIM_WAIT_END_INIT12_ANIM_WAIT_END_STOP, 1
    MoveEnd
    Move MOVEMENT_ANIM_WAIT_END_INIT12_ANIM_WAIT_END, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

PlasmaFrigate_Npc_GruntGoGo:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: Go! Go![f000]븁\u0000\nSomebody avenge me\nand take these guys out!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaGoGo, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_GruntWhatsTrainer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: What's with this Trainer?![f000]븁\u0000\nThis reminds me of that Trainer who\nmessed with us two years ago..."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaWhatsTrainer_2, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_GruntGymLeader:
    ActorsPauseAll
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_CHEREN_DISGUISE_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0CCB
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: The Gym Leader is\nirritating, but you...[f000]븀\u0000\nYou are a horrible little brat!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaGymLeader, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0CDF

L_0CCB:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: Hey, I remember you!\nYou're gonna pay for Virbank![f000]븁\u0000\nYou and the Gym Leader are going\ndown, so you'd better brace yourself!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaHeyRemember, 0, 0
    LastKeyWait
    ActorMessageClose

L_0CDF:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_GruntTchIts:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: Tch!\nIt's two against one now![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaTchIts, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_GruntGuyMore:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Team Plasma: This guy...\nMore than strong, he's scary![f000]븀\u0000\nHe's really cheesed off!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaGuyMore, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_GruntLookAround:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: Look around you![f000]븁\u0000\nSee how many of us there are?\nJust surrender already!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaLookAround, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_GruntStrong:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: Ooogz...\nStrong for such a little brat!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaOoogzStrong, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_GruntLittlePunk:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: That little punk\nwas too intense![f000]븁\u0000\nEspecially for someone whose head\nlooks like a Qwilfish!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaLittlePunk, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_GruntImNot:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: I'm not losing![f000]븁\u0000\nWell, actually, I haven't\nreceived a Pokémon yet!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaImNot, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_GruntWhatsGym:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: What's this?[f000]븁\u0000\nAre the Gym Leaders\ngoing to interfere with us again?"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaWhatsGym, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_GruntDidntStand:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: I didn't stand a chance...[f000]븁\u0000\nAnd I bullied--I mean trained--my\nPokémon for two whole years, too!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaDidntStand, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_GruntFSniff:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: Sniff...\nOur plans might fail again..."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaSniffOur, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_GruntIntruders:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Intruders!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_Intruders, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_GruntLetThemThrough:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "For now, let them through!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_NowLetThemThrough, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_GruntDontTryToLeave:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Don't try to get out of your\nwatch with stupid talk like that!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_DontTryGetOut, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_GruntSwimsuit:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "And, um, did you find the swimsuit\nguy who lowered the gangplank?"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_UmDidFindSwimsuit, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Init_GruntBattle:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    ActorCommandExec 0, PlasmaFrigate_Movement_CherenDisguise_Npc1_1
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: Take care of that guy!\nHe's no problem for you, right?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TakeCareGuyHes, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, PlasmaFrigate_Movement_CherenDisguise_Player_1
    ActorWalkRoute 14, 10, 30, 1, 8, 1
    ActorCommandWait
    // "Team Plasma: You![f000]븁\u0000\nYou must be friends of Smiley Swimsuit,\nthat guy who lowered the gangplank![f000]븁\u0000\nAaargh! You even got the roadblock\nCrustle out of the way![f000]븁\u0000\nHere I come!\nPlasmaaaa![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaMustFriends, 14, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_TEAM_PLASMA_GRUNT_40, 0, 0
    VMCall L_1268
    ActorCommandExec 14, PlasmaFrigate_Movement_GruntBattle_TeamPlasmaGruntM
    ActorCommandWait
    // "Team Plasma: Oh no!\nThe hatch is still open![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaOhNo, 14, 0, 0
    MessageWindowCloseAll
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0F04
    ActorWalkRoute 14, 13, 20, 1, 4, 0
    ActorWalkRoute 15, 13, 20, 1, 4, 0
    ActorCommandWait
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_EXIT_TO_FRIGATE_2_STATE, 2
    ActorDelete 14
    ActorDelete 15
    ActorDelete 23
    ActorDelete 24
    VMJump L_0F40

L_0F04:
    ActorWalkRoute 14, 13, 38, 1, 4, 0
    ActorWalkRoute 15, 14, 38, 1, 4, 0
    ActorCommandWait
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_EXIT_TO_FRIGATE_12_STATE, 2
    ActorSetGPosition 14, 18, 0, 45, 0
    ActorSetGPosition 15, 19, 0, 46, 0

L_0F40:
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    ActorCommandExec 0, PlasmaFrigate_Movement_CherenDisguise_Npc1_1
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: OK!\nThis time we'll check out the ship![f000]븁\u0000\nWhen we were in Driftveil City,\nZinzolin came from this direction![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_OkTimeWellCheck, 0, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 0, 12, 20, 1, 4, 0
    ActorCommandExec 255, PlasmaFrigate_Movement_CherenDisguise_Npc0_2
    ActorCommandWait
    ActorSetGPosition 0, 18, 0, 16, 0
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0F99
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_HIDE_ALERT_GRUNTS

L_0F99:
    HollowRivalSetValue 0, 6
    HollowRivalSetValue 1, 31
    HollowRivalSetValue 2, 7
    HollowRivalSetValue 3, 7
    HollowRivalSetValue 4, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PlasmaFrigate_Movement_GruntBattle_TeamPlasmaGruntM:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 4
    Move MOVEMENT_WALK_UP_8F, 10
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 4
    Move MOVEMENT_WALK_RIGHT_8F, 3
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 4
    Move MOVEMENT_WALK_UP_8F, 10
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 3
    Move MOVEMENT_WALK_RIGHT_8F, 3
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate_Trigger_ExitToFrigate12:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    PlayerGetGPosition 0x8022, 0x8023
    VMStackPush 0x8022
    VMStackPushConst 16
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_104B
    ActorCommandExec 0, PlasmaFrigate_Movement_CherenDisguise_Npc1_1
    VMJump L_1053

L_104B:
    ActorCommandExec 0, PlasmaFrigate_Movement_CherenDisguise_Player_1

L_1053:
    ActorCommandWait
    // "This is the place...[f000]븁\u0000\nOK! I'm going![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_PlaceOkImGoing, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, PlasmaFrigate_Movement_ExitToFrigate12_Npc0
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 0
    SEWait
    ActorWalkRoute 255, 18, 15, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 255, PlasmaFrigate_Movement_ExitToFrigate12_Player
    ActorCommandWait
    RTReserveScript SCRIPT_ID(PlasmaFrigate12_Event_GruntMultiBattle)
    MapChangeWarp ZONE_PLASMA_FRIGATE_12, 11, 15, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PlasmaFrigate_Movement_ExitToFrigate12_Npc0:
    Move MOVEMENT_WALK_UP_8F, 2
    MoveEnd

PlasmaFrigate_Trigger_ExitToFrigate2:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    PlayerGetGPosition 0x8022, 0x8023
    VMStackPush 0x8022
    VMStackPushConst 16
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_10DF
    ActorCommandExec 0, PlasmaFrigate_Movement_CherenDisguise_Npc1_1
    VMJump L_10E7

L_10DF:
    ActorCommandExec 0, PlasmaFrigate_Movement_CherenDisguise_Player_1

L_10E7:
    ActorCommandWait
    // "This is the place...[f000]븁\u0000\nOK! I'm going![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_PlaceOkImGoing, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, PlasmaFrigate_Movement_ExitToFrigate12_Npc0
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 0
    SEWait
    ActorWalkRoute 255, 18, 15, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 255, PlasmaFrigate_Movement_ExitToFrigate12_Player
    ActorCommandWait
    RTReserveScript SCRIPT_ID(PlasmaFrigate2_Event_GruntMultiBattle)
    MapChangeWarp ZONE_PLASMA_FRIGATE_2, 11, 15, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_GruntSleeping:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorCommandExec 22, PlasmaFrigate_Movement_GruntSleeping_TeamPlasmaGruntM
    ActorCommandWait
    // "Zzz...\nZzz...[f000]븁\u0000\nLooks like he's asleep."
    InfoMessage PlasmaFrigate_Text_ZzzZzzLooksLike, 1
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_ColressBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_DAILY_PLASMA_FRIGATE_COLRESS_BATTLE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_121C
    VMStackPushFlag EVENT_FLAG_PLASMA_FRIGATE_COLRESS_BATTLE_DONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_119A
    // "Even the same Pokémon\ncan exhibit different strengths[f000]븀\u0000\ndepending on the Trainer![f000]븁\u0000\nIt's so interesting!\nVery, very interesting![f000]븁\u0000\nWell, now!\nGive me but a moment of your time!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_EvenSamePokemonCan, 0, 0
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_COLRESS_BATTLE_DONE
    VMJump L_11A4

L_119A:
    // "Well, now!\nGive me but a moment of your time!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_WellNowGiveBut, 0, 0

L_11A4:
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1208
    // "The invisible force that exists between\nyou and Pokémon...[f000]븀\u0000\nThis time I will determine what it is![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_InvisibleForceExistsBetween, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_COLRESS_2, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_11EE
    CallTrainerBattleEnd
    VMJump L_11F0

L_11EE:
    CallTrainerLose

L_11F0:
    // "The things you and your Pokémon\nhave seen and felt...[f000]븀\u0000\nDo they belong to you and you alone?[f000]븁\u0000\nIf you would, please have another\nPokémon battle with me.[f000]븁\u0000\nBy facing you, I feel as if I can see\nwhat I should do from now on."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_ThingsPokemonHaveSeen, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_DAILY_PLASMA_FRIGATE_COLRESS_BATTLE
    VMJump L_1216

L_1208:
    // "And I went to all the\ntrouble to come here, too...[f000]븀\u0000\nYou're an unkind person."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_WentAllTroubleCome, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_1216:
    VMJump L_122A

L_121C:
    // "The things you and your Pokémon\nhave seen and felt...[f000]븀\u0000\nDo they belong to you and you alone?[f000]븁\u0000\nIf you would, please have another\nPokémon battle with me.[f000]븁\u0000\nBy facing you, I feel as if I can see\nwhat I should do from now on."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_ThingsPokemonHaveSeen, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_122A:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_GruntSky:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: The sky sure is vast."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaSkySure, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Npc_GruntBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: I knew...[f000]븁\u0000\nI knew that Ghetsis\nwas using me...[f000]븁\u0000\nBut I had friends here..."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate_Text_TeamPlasmaKnewKnew, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_1268:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1371
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_CHEREN_DISGUISE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1298
    VMCall L_1375

L_1298:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_CHEREN_DISGUISE_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1369
    VMCall L_1375
    ActorSetGPosition 2, 10, 0, 30, 3
    ActorSetGPosition 4, 10, 0, 32, 3
    ActorSetGPosition 5, 12, 0, 27, 1
    ActorSetGPosition 6, 11, 0, 27, 1
    ActorSetGPosition 7, 13, 0, 35, 0
    ActorSetGPosition 8, 12, 0, 35, 0
    ActorSetGPosition 3, 14, 0, 36, 0
    ActorSetGPosition 9, 11, 0, 36, 0
    ActorSetGPosition 10, 15, 0, 35, 0
    ActorSetGPosition 11, 14, 0, 28, 1
    ActorSetGPosition 12, 13, 0, 26, 1
    ActorSetGPosition 13, 14, 0, 27, 1
    ActorSetGPosition 0, 12, 0, 32, 0
    ActorSetGPosition 1, 14, 0, 32, 0
    ActorSetGPosition 255, 13, 0, 33, 0
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_HIDE_CORRIDOR_GRUNTS

L_1369:
    CallTrainerBattleEnd
    VMJump L_1373

L_1371:
    CallTrainerLose

L_1373:
    VMReturn

L_1375:
    PokemonPartyGetCount 0x8008, 2
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1390
    PokemonPartyRecoverAll

L_1390:
    VMReturn
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

PlasmaFrigate_Movement_ExitToFrigate12_Player:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate_Movement_CherenDisguise_TeamPlasmaGruntM_3:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

PlasmaFrigate_Movement_CherenDisguise_TeamPlasmaGruntM_5:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

PlasmaFrigate_Movement_CherenMultiBattle_TeamPlasmaGruntM:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

PlasmaFrigate_Movement_ZinzolinCheren_TeamPlasmaGruntM_1:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

PlasmaFrigate_Movement_CherenDisguise_Npc0_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate_Movement_CherenDisguise_Player_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PlasmaFrigate_Movement_CherenDisguise_Npc1_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PlasmaFrigate_Movement_CherenDisguise_Player_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PlasmaFrigate_Movement_CherenDisguise_Npc1_3:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

PlasmaFrigate_Movement_CherenDisguise_Npc0_1:
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

PlasmaFrigate_Movement_GruntSleeping_TeamPlasmaGruntM:
    Move MOVEMENT_DASH_UP_6F, 1
    MoveEnd
