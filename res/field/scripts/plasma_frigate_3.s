#include "asm/field_script.inc"

    ScriptEntry PlasmaFrigate3_Trigger_WarpPad
    ScriptEntry PlasmaFrigate3_Init_Empty
    ScriptEntry PlasmaFrigate3_Init_EmptySecond
    ScriptEntry PlasmaFrigate3_Init_EmptyThird
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

L_002A:
    VMStackPushFlag EVENT_FLAG_0x016c
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_004D
    ObjInitWarpGPosition 1, 23, 0, 1
    VMJump L_0057

L_004D:
    ObjInitWarpGPosition 0, 23, 0, 1

L_0057:
    VMReturn

PlasmaFrigate3_Init_Empty:
    VMCall L_002A
    VMHalt

PlasmaFrigate3_Init_EmptySecond:
    VMHalt

PlasmaFrigate3_Init_EmptyThird:
    VMCall L_002A
    VMHalt

PlasmaFrigate3_Trigger_WarpPad:
    ActorsPauseAll
    GameGetVersion 0x8020
    PlayerGetDirection 0x8021
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0098
    MapChangeWarpPad ZONE_PLASMA_FRIGATE_10, 15, 21, 32801
    VMJump L_00A2

L_0098:
    MapChangeWarpPad ZONE_PLASMA_FRIGATE_13, 15, 21, 32801

L_00A2:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
