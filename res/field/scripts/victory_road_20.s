#include "asm/field_script.inc"

    ScriptEntry VictoryRoad20_Init_Setup
    ScriptEntry VictoryRoad20_Init_Position
    ScriptEntry VictoryRoad20_Init_Load
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0

L_0014:
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0053
    ObjInitWarpGPosition 6, 65288, 80, 248
    ObjInitWarpGPosition 7, 65288, 80, 232
    ObjInitWarpGPosition 8, 65288, 80, 216
    FlagSet EVENT_FLAG_VICTORY_ROAD_HIDE_BOULDER_AND_ACE_TRAINERS_B
    VMJump L_0075

L_0053:
    ObjInitWarpGPosition 3, 65288, 80, 248
    ObjInitWarpGPosition 4, 65288, 80, 232
    ObjInitWarpGPosition 5, 65288, 80, 216
    FlagSet EVENT_FLAG_VICTORY_ROAD_HIDE_BOULDER_AND_ACE_TRAINERS_A

L_0075:
    VMReturn

VictoryRoad20_Init_Setup:
    VMCall L_0014
    VMHalt

VictoryRoad20_Init_Load:
    VMCall L_0014
    VMHalt

VictoryRoad20_Init_Position:
    VMHalt
    .balign 4, 0
