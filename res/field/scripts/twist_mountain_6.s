#include "asm/field_script.inc"
#include "text/script/twist_mountain_6.h"

    ScriptEntry TwistMountain6_Bg_Ice
    ScriptEntry TwistMountain6_Init_Flags
    ScriptEntriesEnd

TwistMountain6_Bg_Ice:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a rock covered with ice.\nTouching it could make you freeze."
    InfoMessage TwistMountain6_Text_ItsRockCoveredIce, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

TwistMountain6_Init_Flags:
    FlagSet EVENT_FLAG_0x03b6
    FlagSet EVENT_FLAG_0x03b7
    FlagSet EVENT_FLAG_0x03b9
    FlagSet EVENT_FLAG_0x03bb
    FlagSet EVENT_FLAG_0x03bd
    FlagReset EVENT_FLAG_0x03b4
    FlagReset EVENT_FLAG_0x03b5
    FlagReset EVENT_FLAG_0x03b8
    FlagReset EVENT_FLAG_0x03ba
    FlagReset EVENT_FLAG_0x03bc
    VMHalt
    .balign 4, 0
