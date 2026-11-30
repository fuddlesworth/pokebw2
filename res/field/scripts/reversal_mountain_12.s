#include "asm/field_script.inc"

    ScriptEntry ReversalMountain12_Init_SetRivalValue
    ScriptEntriesEnd

ReversalMountain12_Init_SetRivalValue:
    VMStackPushFlag EVENT_FLAG_0x0966
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_001F
    HollowRivalSetValue 3, 4

L_001F:
    VMHalt
    .balign 4, 0
