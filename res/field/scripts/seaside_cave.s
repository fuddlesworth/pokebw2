#include "asm/field_script.inc"
#include "text/script/seaside_cave.h"

    ScriptEntry SeasideCave_Npc_BlackBelt
    ScriptEntry SeasideCave_Trigger_RockyBattle
    ScriptEntry SeasideCave_Npc_RoggenrolaCry
    ScriptEntry SeasideCave_Npc_RoggenrolaCry_2
    ScriptEntry SeasideCave_Npc_RoggenrolaCry_3
    ScriptEntry SeasideCave_Npc_BoulderColressMachine
    ScriptEntriesEnd

SeasideCave_Npc_BlackBelt:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_OPELUCID_CITY_SHADOW_TRIAD_BATTLE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0041
    VMCall L_00A8
    VMJump L_004F

L_0041:
    // "Hm![f000]븁\u0000\nIf you want past here,\nyou have to defeat me,[f000]븀\u0000\nand my Roggenrola![f000]븀\u0000\nAnd we're as sturdy as rock![f000]븁\u0000\nBut, my Roggenrola and I\nonly battle strong Trainers.[f000]븁\u0000\nThat is my, and my Roggenrola's,\npolicy! It's as sturdy as rock!"
    ParentActorMessage MSGFILE_SCRIPT, SeasideCave_Text_HmIfWantPast, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_004F:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

SeasideCave_Trigger_RockyBattle:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_SEASIDE_CAVE_ROCKY_BATTLE_STATE, 1
    ActorCommandExec 12, SeasideCave_Movement_RockyBattle_BlackBelt_1
    ActorCommandWait
    WorkSetConst 0x8020, 0
    PlayerGetDirection 0x8020
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_008C
    ActorCommandExec 255, SeasideCave_Movement_RockyBattle_Player

L_008C:
    WorkSetConst 0x8020, 0
    ActorCommandExec 12, SeasideCave_Movement_RockyBattle_BlackBelt_2
    ActorCommandWait
    VMCall L_00A8
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_00A8:
    // "Mmm![f000]븁\u0000\nMy Roggenrola and I\nhave been waiting for[f000]븀\u0000\na strong Trainer like you![f000]븁\u0000\nIf you want to pass, you must beat\nmy Roggenrola and me![f000]븁\u0000\nCan you defeat our rock-hard will?"
    ActorMessage MSGFILE_SCRIPT, SeasideCave_Text_MmmRoggenrolaHaveBeen, 12, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0137
    // "Just to let you know, my Roggenrola and\nI are the sturdiest things that were[f000]븀\u0000\never sturdy![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, SeasideCave_Text_JustLetKnowRoggenrola, 12, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_BLACK_BELT_ROCKY, 0, 0
    VMCall L_0149
    // "Mmm![f000]븁\u0000\nYour strength is the real thing![f000]븁\u0000\nMy Roggenrola and I must\nbecome even sturdier,[f000]븀\u0000\nso we're off to continue our training![f000]븁\u0000\nFarewell!"
    ActorMessage MSGFILE_SCRIPT, SeasideCave_Text_MmmStrengthRealThing, 12, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    VMSleep 15
    FadeEx 3, 0, 16, 4
    FadeExWait
    ActorDelete 12
    ActorDelete 8
    ActorDelete 10
    ActorDelete 11
    FlagSet EVENT_FLAG_SEASIDE_CAVE_HIDE_ROGGENROLA_AND_BLACK_BELT
    WorkSetConst EVENT_WORK_SEASIDE_CAVE_ROCKY_BATTLE_STATE, 1
    FadeEx 3, 16, 0, 4
    FadeExWait
    VMSleep 30
    VMJump L_0147

L_0137:
    // "What a flimsy answer!"
    ActorMessage MSGFILE_SCRIPT, SeasideCave_Text_WhatFlimsyAnswer, 12, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0147:
    VMReturn

L_0149:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0168
    CallTrainerBattleEnd
    VMJump L_016A

L_0168:
    CallTrainerLose

L_016A:
    VMReturn

SeasideCave_Npc_RoggenrolaCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 524, 0
    // "Stur! Stur!"
    ParentActorMessage MSGFILE_SCRIPT, SeasideCave_Text_SturStur, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

SeasideCave_Npc_RoggenrolaCry_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 524, 0
    // "De deee!"
    ParentActorMessage MSGFILE_SCRIPT, SeasideCave_Text_DeDeee, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

SeasideCave_Npc_RoggenrolaCry_3:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 524, 0
    // "Rorooog!"
    ParentActorMessage MSGFILE_SCRIPT, SeasideCave_Text_Rorooog, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

SeasideCave_Npc_BoulderColressMachine:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    VMStackPushFlag EVENT_FLAG_ROUTE_22_SEEN_COLRESS_AND_TERRAKION
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01FD
    VMCall L_020D
    VMJump L_0207

L_01FD:
    // "It's a big boulder, but it doesn't\nlook like a Pokémon can move it..."
    SystemMessage SeasideCave_Text_ItsBigBoulderBut, 2
    LastKeyWait
    MessageWindowCloseAll

L_0207:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_020D:
    // "Use the Colress Machine on the\nbig boulder?"
    SystemMessage SeasideCave_Text_UseColressMachineBig, 2
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02EE
    MessageWindowCloseAll
    SEPlay SEQ_SE_SHINKA_W025
    SEWait
    WorkSetConst 0x8021, 0
    PlayerGetDirection 0x8021
    VMStackPush 0x8021
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_025D
    ActorCommandExec 9, SeasideCave_Movement_BoulderColressMachine_Npc9_1
    VMJump L_0286

L_025D:
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_027E
    ActorCommandExec 9, SeasideCave_Movement_BoulderColressMachine_Npc9_2
    VMJump L_0286

L_027E:
    ActorCommandExec 9, SeasideCave_Movement_BoulderColressMachine_Npc9_3

L_0286:
    ActorCommandWait
    WorkSetConst 0x8021, 0
    PVPlay 558, 0
    // "Crus chul!"
    InfoMessage SeasideCave_Text_CrusChul, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    CallWildBattle 558, 42, 128
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02CE
    FlagSet EVENT_FLAG_SEASIDE_CAVE_HIDE_COLRESS_MACHINE_BOULDER
    ActorDelete 9
    CallWildBattleEnd
    VMJump L_02D0

L_02CE:
    CallWildLose

L_02D0:
    // "The Colress Machine broke..."
    SystemMessage SeasideCave_Text_ColressMachineBroke, 2
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst 0x8022, 0
    ItemSub ITEM_COLRESS_MCHN, 1, 0x8022
    VMJump L_02F0

L_02EE:
    MessageWindowCloseAll

L_02F0:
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

SeasideCave_Movement_RockyBattle_BlackBelt_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

SeasideCave_Movement_RockyBattle_Player:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

SeasideCave_Movement_BoulderColressMachine_Npc9_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

SeasideCave_Movement_BoulderColressMachine_Npc9_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

SeasideCave_Movement_BoulderColressMachine_Npc9_3:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

SeasideCave_Movement_RockyBattle_BlackBelt_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
