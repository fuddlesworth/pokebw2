#include "asm/field_script.inc"
#include "text/script/global_pass_power.h"

    ScriptEntry PassPower_Global_UsePower
    ScriptEntry PassPower_Global_PopDepleted
    ScriptEntriesEnd

PassPower_Global_UsePower:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkGet 0x8020, 0x8000
    WorkGet 0x8021, 0x8001
    WordSetPlayerName 0
    WordSetPassPowerName 2, 0x8020
    // "[f000]Ā\u0001\u0000 used the Pass Power\n“[f000]Ĝ\u0001\u0002!\"[f000]븁\u0000"
    SystemMessage GlobalPassPower_Text_UsedPassPower, 2
    SystemMessageClose
    CallPassPowerFlash
    WorkAdd 0x8021, 8
    SystemMessage 0x8021, 2
    LastKeyWait
    SystemMessageClose
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8020, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PassPower_Global_PopDepleted:
    ActorsPauseAll
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8025, 1

L_007E:
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00B4
    PassPowerPopDepletedID 0x8023, 0x8024
    WorkGet 0x8025, 0x8024
    WordSetPassPowerName 2, 0x8023
    WorkAdd 0x8024, 1
    SystemMessage 0x8024, 2
    VMJump L_007E

L_00B4:
    LastKeyWait
    SystemMessageClose
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
