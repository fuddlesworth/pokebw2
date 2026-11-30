#include "asm/field_script.inc"
#include "text/script/dreamyard.h"

    ScriptEntry Dreamyard_Init_SetPosition
    ScriptEntry Dreamyard_Init_Setup
    ScriptEntry Dreamyard_Init_Version
    ScriptEntry Dreamyard_Trigger_LatiosLatias0
    ScriptEntry Dreamyard_Trigger_LatiosLatias1
    ScriptEntry Dreamyard_Trigger_LatiosLatias2
    ScriptEntry Dreamyard_Trigger_LatiosLatias3
    ScriptEntry Dreamyard_Trigger_LatiosLatias4
    ScriptEntry Dreamyard_Trigger_LatiosLatiasBattle
    ScriptEntry Dreamyard_Npc_HiddenItem
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

Dreamyard_Init_Version:
    VMStackPushFlag EVENT_FLAG_DREAMYARD_LATIOS_LATIAS_APPEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_DREAMYARD_LATIOS_LATIAS_STATE
    VMStackPushConst 6
    VMStackCmp CMP_NE
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_008E
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0088
    WorkSetConst EVENT_WORK_0x4020, 4510
    VMJump L_008E

L_0088:
    WorkSetConst EVENT_WORK_0x4020, 4509

L_008E:
    VMHalt

Dreamyard_Init_SetPosition:
    VMHalt

Dreamyard_Init_Setup:
    VMHalt

Dreamyard_Trigger_LatiosLatias0:
    ActorsPauseAll
    PlayerGetGPosition 0x8022, 0x8023
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00CA
    PVPlay 381, 0
    // "Shuaaan!"
    InfoMessage Dreamyard_Text_Shuaaan, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    VMJump L_00DB

L_00CA:
    PVPlay 380, 0
    // "Huaaaan!"
    InfoMessage Dreamyard_Text_Huaaaan, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll

L_00DB:
    FlagReset EVENT_FLAG_DREAMYARD_HIDE_LATIOS_LATIAS_ACTOR
    ActorAdd 7
    ActorSetGPosition 7, 19, 0, 0x8023, 2
    ActorMoveLinear 7, 13, 0, 0x8023, 24
    VMSleep 16
    ActorMoveLinear 7, 12, 0, 0x8023, 8
    VMSleep 48
    ActorMoveLinear 7, 13, 0, 0x8023, 16
    VMSleep 16
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0149
    PVPlay 381, 0
    // "Shuaaan!"
    InfoMessage Dreamyard_Text_Shuaaan, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    VMJump L_015A

L_0149:
    PVPlay 380, 0
    // "Huaaaan!"
    InfoMessage Dreamyard_Text_Huaaaan, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll

L_015A:
    ActorCommandExec 7, Dreamyard_Movement_LatiosLatias0_Work00
    ActorCommandWait
    ActorMoveLinear 7, 19, 0, 0x8023, 18
    ActorDelete 7
    FlagSet EVENT_FLAG_DREAMYARD_HIDE_LATIOS_LATIAS_ACTOR
    WorkSetConst EVENT_WORK_DREAMYARD_LATIOS_LATIAS_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Dreamyard_Trigger_LatiosLatias1:
    ActorsPauseAll
    PlayerGetGPosition 0x8022, 0x8023
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01BA
    PVPlay 381, 0
    // "Shuaaan!"
    InfoMessage Dreamyard_Text_Shuaaan, 1
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    VMJump L_01CB

L_01BA:
    PVPlay 380, 0
    // "Huaaaan!"
    InfoMessage Dreamyard_Text_Huaaaan, 1
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll

L_01CB:
    FlagReset EVENT_FLAG_DREAMYARD_HIDE_LATIOS_LATIAS_ACTOR
    ActorAdd 7
    ActorSetGPosition 7, 44, 2, 22, 2
    ActorMoveLinear 7, 26, 2, 22, 48
    ActorDelete 7
    FlagSet EVENT_FLAG_DREAMYARD_HIDE_LATIOS_LATIAS_ACTOR
    WorkSetConst EVENT_WORK_DREAMYARD_LATIOS_LATIAS_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Dreamyard_Trigger_LatiosLatias2:
    ActorsPauseAll
    PlayerGetGPosition 0x8022, 0x8023
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0235
    PVPlay 381, 0
    // "Shuaaan!"
    InfoMessage Dreamyard_Text_Shuaaan, 1
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    VMJump L_0246

L_0235:
    PVPlay 380, 0
    // "Huaaaan!"
    InfoMessage Dreamyard_Text_Huaaaan, 1
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll

L_0246:
    FlagReset EVENT_FLAG_DREAMYARD_HIDE_LATIOS_LATIAS_ACTOR
    ActorAdd 7
    VMStackPush 0x8022
    VMStackPushConst 26
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_027F
    ActorSetGPosition 7, 17, 4, 12, 3
    ActorMoveLinear 7, 35, 4, 11, 48
    VMJump L_02DB

L_027F:
    VMStackPush 0x8022
    VMStackPushConst 27
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02B0
    ActorSetGPosition 7, 18, 4, 12, 3
    ActorMoveLinear 7, 36, 4, 11, 48
    VMJump L_02DB

L_02B0:
    VMStackPush 0x8022
    VMStackPushConst 28
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02DB
    ActorSetGPosition 7, 19, 4, 12, 3
    ActorMoveLinear 7, 37, 4, 11, 48

L_02DB:
    ActorDelete 7
    FlagSet EVENT_FLAG_DREAMYARD_HIDE_LATIOS_LATIAS_ACTOR
    WorkSetConst EVENT_WORK_DREAMYARD_LATIOS_LATIAS_STATE, 3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Dreamyard_Trigger_LatiosLatias3:
    ActorsPauseAll
    PlayerGetGPosition 0x8022, 0x8023
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0325
    PVPlay 381, 0
    // "Shuaaan!"
    InfoMessage Dreamyard_Text_Shuaaan, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    VMJump L_0336

L_0325:
    PVPlay 380, 0
    // "Huaaaan!"
    InfoMessage Dreamyard_Text_Huaaaan, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll

L_0336:
    FlagReset EVENT_FLAG_DREAMYARD_HIDE_LATIOS_LATIAS_ACTOR
    ActorAdd 7
    VMStackPush 0x8022
    VMStackPushConst 35
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_036F
    ActorSetGPosition 7, 44, 4, 11, 2
    ActorMoveLinear 7, 26, 4, 11, 48
    VMJump L_039A

L_036F:
    VMStackPush 0x8022
    VMStackPushConst 36
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_039A
    ActorSetGPosition 7, 45, 4, 11, 2
    ActorMoveLinear 7, 27, 4, 11, 48

L_039A:
    ActorDelete 7
    FlagSet EVENT_FLAG_DREAMYARD_HIDE_LATIOS_LATIAS_ACTOR
    WorkSetConst EVENT_WORK_DREAMYARD_LATIOS_LATIAS_STATE, 4
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Dreamyard_Trigger_LatiosLatias4:
    ActorsPauseAll
    PlayerGetGPosition 0x8022, 0x8023
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03E4
    PVPlay 381, 0
    // "Shuaaan!"
    InfoMessage Dreamyard_Text_Shuaaan, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    VMJump L_03F5

L_03E4:
    PVPlay 380, 0
    // "Huaaaan!"
    InfoMessage Dreamyard_Text_Huaaaan, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll

L_03F5:
    FlagReset EVENT_FLAG_DREAMYARD_HIDE_LATIOS_LATIAS_ACTOR
    ActorAdd 7
    VMStackPush 0x8022
    VMStackPushConst 22
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_042E
    ActorSetGPosition 7, 13, 4, 20, 3
    ActorMoveLinear 7, 26, 4, 15, 36
    VMJump L_0459

L_042E:
    VMStackPush 0x8022
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0459
    ActorSetGPosition 7, 14, 4, 20, 3
    ActorMoveLinear 7, 27, 4, 15, 36

L_0459:
    ActorCommandExec 7, Dreamyard_Movement_LatiosLatias4_Work00
    ActorCommandWait
    VMSleep 8
    ActorCommandExec 255, Dreamyard_Movement_LatiosLatias0_Work00
    ActorCommandWait
    VMSleep 16
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_049F
    PVPlay 381, 0
    // "Shuaaan!"
    InfoMessage Dreamyard_Text_Shuaaan, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    VMJump L_04B0

L_049F:
    PVPlay 380, 0
    // "Huaaaan!"
    InfoMessage Dreamyard_Text_Huaaaan, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll

L_04B0:
    ActorCommandExec 7, Dreamyard_Movement_LatiosLatias0_Work00
    ActorCommandWait
    VMStackPush 0x8022
    VMStackPushConst 22
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04DF
    ActorMoveLinear 7, 31, 4, 15, 12
    VMJump L_04FE

L_04DF:
    VMStackPush 0x8022
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04FE
    ActorMoveLinear 7, 32, 4, 15, 12

L_04FE:
    ActorDelete 7
    FlagSet EVENT_FLAG_DREAMYARD_HIDE_LATIOS_LATIAS_ACTOR
    WorkSetConst EVENT_WORK_DREAMYARD_LATIOS_LATIAS_STATE, 5
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Dreamyard_Trigger_LatiosLatiasBattle:
    ActorsPauseAll
    PlayerGetGPosition 0x8022, 0x8023
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0548
    PVPlay 381, 0
    // "Shuaaan!"
    InfoMessage Dreamyard_Text_Shuaaan, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    VMJump L_0559

L_0548:
    PVPlay 380, 0
    // "Huaaaan!"
    InfoMessage Dreamyard_Text_Huaaaan, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll

L_0559:
    FlagReset EVENT_FLAG_DREAMYARD_HIDE_LATIOS_LATIAS_ACTOR
    ActorAdd 7
    ActorSetGPosition 7, 56, 4, 12, 2
    ActorMoveLinear 7, 50, 4, 12, 18
    VMSleep 32
    ActorMoveLinear 7, 48, 4, 12, 6
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05BB
    PVPlay 381, 0
    // "Shuaaaann!"
    ScreamMessage Dreamyard_Text_Shuaaaann, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    CallWildBattle 381, 68, 1
    VMJump L_05D4

L_05BB:
    PVPlay 380, 0
    // "Huaaaaann!"
    ScreamMessage Dreamyard_Text_Huaaaaann, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    CallWildBattle 380, 68, 1

L_05D4:
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_061C
    FlagSet EVENT_FLAG_DREAMYARD_HIDE_LATIOS_LATIAS_ACTOR
    WorkSetConst EVENT_WORK_DREAMYARD_LATIOS_LATIAS_STATE, 6
    VMStackPushFlag EVENT_FLAG_DREAMYARD_TOOK_HIDDEN_ITEM
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0610
    FlagReset EVENT_FLAG_DREAMYARD_HIDE_HIDDEN_ITEM
    ActorAdd 11

L_0610:
    ActorDelete 7
    CallWildBattleEnd
    VMJump L_061E

L_061C:
    CallWildLose

L_061E:
    WildBattleGetResult 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_0635
    VMJump L_063F

L_0635:
    FlagSet EVENT_FLAG_DREAMYARD_LATIOS_LATIAS_APPEARED
    VMJump L_0696

L_063F:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_065F
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_065F
    VMJump L_0696

L_065F:
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0686
    // "Latios flew off into\nthe distant sky..."
    SystemMessage Dreamyard_Text_LatiosFlewOffInto, 2
    LastKeyWait
    SystemMessageClose
    VMJump L_0690

L_0686:
    // "Latias flew off into\nthe distant sky..."
    SystemMessage Dreamyard_Text_LatiasFlewOffInto, 2
    LastKeyWait
    SystemMessageClose

L_0690:
    VMJump L_0696

L_0696:
    VMStackPushFlag EVENT_FLAG_DREAMYARD_LATIOS_LATIAS_BATTLE_DONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06AD
    FlagSet EVENT_FLAG_DREAMYARD_LATIOS_LATIAS_BATTLE_DONE

L_06AD:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Dreamyard_Npc_HiddenItem:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorDelete 11
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 225
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End_4)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_DREAMYARD_HIDE_HIDDEN_ITEM
    FlagSet EVENT_FLAG_DREAMYARD_TOOK_HIDDEN_ITEM
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

Dreamyard_Movement_LatiosLatias0_Work00:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

Dreamyard_Movement_LatiosLatias4_Work00:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
