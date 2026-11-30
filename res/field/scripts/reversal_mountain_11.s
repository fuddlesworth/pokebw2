#include "asm/field_script.inc"
#include "text/script/reversal_mountain_11.h"

    ScriptEntry ReversalMountain11_Init_SetFlag
    ScriptEntry ReversalMountain11_Trigger_HeatranAppears
    ScriptEntry ReversalMountain11_Npc_HeatranBattle
    ScriptEntry ReversalMountain11_Trigger_HeatranPlace
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

ReversalMountain11_Init_SetFlag:
    VMStackPushFlag EVENT_FLAG_REVERSAL_MOUNTAIN_HIDE_HEATRAN
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_REVERSAL_MOUNTAIN_HEATRAN_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0057
    FlagSet EVENT_FLAG_REVERSAL_MOUNTAIN_HIDE_HEATRAN
    WorkSetConst EVENT_WORK_REVERSAL_MOUNTAIN_HEATRAN_STATE, 1

L_0057:
    VMHalt

ReversalMountain11_Trigger_HeatranPlace:
    ActorsPauseAll
    WordSetPlayerName 0
    ActorCommandExec 254, ReversalMountain11_Movement_HeatranPlace_Npc254_1
    VMSleep 8
    ActorCommandExec 255, ReversalMountain11_Movement_HeatranPlace_Player_1
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8023
    WorkGet 0x8022, 0x8021
    VMStackPush 0x8021
    VMStackPushConst 11
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_009F
    WorkSub 0x8021, 1
    VMJump L_00A5

L_009F:
    WorkAdd 0x8021, 1

L_00A5:
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0xa8000, 0xffff8000, 0xf8000, 32
    ActorWalkRoute 254, 0x8021, 15, 0, 8, 0
    VMSleep 16
    ActorCommandExec 255, ReversalMountain11_Movement_HeatranPlace_Player_2
    ActorCommandWait
    EvCameraWait
    // "What is this place?\nIt feels very strange.[f000]븁\u0000\nCould this be the place where\nReversal Mountain started from--[f000]븀\u0000\nthe lair of the Pokémon Heatran?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ReversalMountain11_Text_WhatPlaceFeelsVery, 254, 0, 0
    MessageWindowCloseAll
    EvCameraMoveToDefault 32
    ActorWalkRoute 254, 0x8021, 18, 0, 8, 0
    ActorCommandWait
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    PlayerGetGPosition 0x8021, 0x8023
    VMStackPush 0x8021
    VMStackPushConst 11
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0136
    ActorCommandExec 254, ReversalMountain11_Movement_HeatranPlace_Npc254_2
    ActorCommandExec 255, ReversalMountain11_Movement_HeatranPlace_Player_3
    VMJump L_0146

L_0136:
    ActorCommandExec 254, ReversalMountain11_Movement_HeatranPlace_Player_3
    ActorCommandExec 255, ReversalMountain11_Movement_HeatranPlace_Npc254_2

L_0146:
    ActorCommandWait
    // "Heatran is a Pokémon with\nmagma-like blood flowing through it![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ReversalMountain11_Text_HeatranPokemonMagmaLike, 254, 0, 0
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_REVERSAL_MOUNTAIN_BIANCA_HEATRAN_STATE, 3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ReversalMountain11_Trigger_HeatranAppears:
    ActorsPauseAll
    // "The Magma Stone is reacting\nto something...[f000]븀\u0000\nWill you set it down here?"
    SystemMessage ReversalMountain11_Text_MagmaStoneReactingSomething, 2
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01BA
    MessageWindowCloseAll
    VMSleep 8
    FlagReset EVENT_FLAG_REVERSAL_MOUNTAIN_HIDE_HEATRAN
    WorkSetConst EVENT_WORK_REVERSAL_MOUNTAIN_HEATRAN_STATE, 2
    PVPlay 485, 0
    // "Gwogobo gwobobobo!"
    InfoMessage ReversalMountain11_Text_GwogoboGwobobobo, 1
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    ActorAdd 0
    ActorFallDownToXZ 0, 10, 12, 1
    VMSleep 60
    VMJump L_01C6

L_01BA:
    MessageWindowCloseAll
    ActorCommandExec 255, ReversalMountain11_Movement_HeatranAppears_Player
    ActorCommandWait

L_01C6:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ReversalMountain11_Npc_HeatranBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 485, 0
    // "Gwogobo gwobobobo!"
    ScreamMessage ReversalMountain11_Text_GwogoboGwobobobo, 2
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    CallWildBattle 485, 68, 1
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_021A
    FlagSet EVENT_FLAG_REVERSAL_MOUNTAIN_HIDE_HEATRAN
    WorkSetConst EVENT_WORK_REVERSAL_MOUNTAIN_HEATRAN_STATE, 3
    ActorDelete 0
    CallWildBattleEnd
    VMJump L_021C

L_021A:
    CallWildLose

L_021C:
    WildBattleGetResult 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_0233
    VMJump L_023D

L_0233:
    FlagSet EVENT_FLAG_REVERSAL_MOUNTAIN_HEATRAN_ENCOUNTERED
    VMJump L_0263

L_023D:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_025D
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_025D
    VMJump L_0263

L_025D:
    VMJump L_0263

L_0263:
    VMStackPushFlag EVENT_FLAG_REVERSAL_MOUNTAIN_HEATRAN_ENCOUNTERED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0280
    // "Heatran vanished into the\ndepths of the volcano..."
    SystemMessage ReversalMountain11_Text_HeatranVanishedIntoDepths, 2
    LastKeyWait
    SystemMessageClose

L_0280:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

ReversalMountain11_Movement_HeatranAppears_Player:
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

ReversalMountain11_Movement_HeatranPlace_Player_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

ReversalMountain11_Movement_HeatranPlace_Player_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

ReversalMountain11_Movement_HeatranPlace_Player_3:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

ReversalMountain11_Movement_HeatranPlace_Npc254_2:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

ReversalMountain11_Movement_HeatranPlace_Npc254_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
