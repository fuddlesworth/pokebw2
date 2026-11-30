#include "asm/field_script.inc"

    ScriptEntry SpeciesRegistration_Global_RegisterAllowed
    ScriptEntry SpeciesRegistration_Global_RegisterAllowedB
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0

SpeciesRegistration_Global_RegisterAllowed:
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkGet 0x8022, 0x8000
    VMStackPush 0x8022
    VMStackPushConst 15
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_004D
    WorkSetConst 0x8024, 4
    VMJump L_005F

L_004D:
    WorkGet 0x8024, 0x8022
    WorkSub 0x8024, 15
    WorkAdd 0x8024, 5

L_005F:
    SystemMessage 0x8024, 2
    RegisterAllowedSpecies 0x8022, 0x8023
    WorkSetConst 0x8024, 13
    WorkAdd 0x8024, 0x8023
    SystemMessage 0x8024, 2
    SystemMessageClose
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8022, 0
    RTEndGlobal
    VMHalt
    WorkSetConst 0x8021, 0

SpeciesRegistration_Global_RegisterAllowedB:
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    WorkGet 0x8025, 0x8000
    RegisterAllowedSpecies 0x8025, 0x8026
    WorkSetConst 0x8027, 13
    WorkAdd 0x8027, 0x8026
    SystemMessage 0x8027, 2
    SystemMessageClose
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8025, 0
    RTEndGlobal
    VMHalt
    .balign 4, 0
