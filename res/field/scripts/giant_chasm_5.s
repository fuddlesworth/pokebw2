#include "asm/field_script.inc"

    ScriptEntry GiantChasm5_Init_Setup
    ScriptEntry GiantChasm5_Init_SetPosition
    ScriptEntry GiantChasm5_Init_Setup2
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

L_0026:
    VMStackPushFlag EVENT_FLAG_0x016c
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0049
    ObjInitWarpGPosition 0, 25, 0, 25
    VMJump L_0053

L_0049:
    ObjInitWarpGPosition 1, 25, 0, 25

L_0053:
    VMReturn

GiantChasm5_Init_Setup:
    VMCall L_0026
    VMHalt

GiantChasm5_Init_Setup2:
    VMCall L_0026
    VMHalt

GiantChasm5_Init_SetPosition:
    VMHalt
    .balign 4, 0
