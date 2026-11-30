#include "asm/field_script.inc"

    ScriptEntry TwistMountain4_Init_SeasonFlags
    ScriptEntriesEnd

TwistMountain4_Init_SeasonFlags:
    FlagSet EVENT_FLAG_TWIST_MOUNTAIN_HIDE_PASSERBY
    WorkSetConst 0x8020, 0
    RTCGetSeason 0x8020
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_002B
    FlagReset EVENT_FLAG_TWIST_MOUNTAIN_HIDE_PASSERBY

L_002B:
    WorkSetConst 0x8020, 0
    VMHalt
    .balign 4, 0
