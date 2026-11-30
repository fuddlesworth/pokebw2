#include "asm/field_script.inc"

    ScriptEntry VictoryRoad18_Init_Setup
    ScriptEntry VictoryRoad18_Init_Load
    ScriptEntriesEnd

L_000A:
    WorkSetConst 0x8020, 0
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0045
    ObjInitWarpGPosition 3, 65288, 0, 248
    ObjInitWarpGPosition 2, 65288, 0, 232
    FlagSet EVENT_FLAG_VICTORY_ROAD_18_HIDE_ACE_TRAINERS_A
    VMJump L_005D

L_0045:
    ObjInitWarpGPosition 0, 65288, 0, 248
    ObjInitWarpGPosition 1, 65288, 0, 232
    FlagSet EVENT_FLAG_VICTORY_ROAD_18_HIDE_ACE_TRAINERS_B

L_005D:
    VMReturn

VictoryRoad18_Init_Setup:
    VMCall L_000A
    VMHalt

VictoryRoad18_Init_Load:
    VMCall L_000A
    VMHalt
    .balign 4, 0
