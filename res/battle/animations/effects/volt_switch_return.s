// Effect BATTLE_VIEW_EFFECT_VOLT_SWITCH_RETURN (0x284): member 83 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant VoltSwitchReturn

VoltSwitchReturn:
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 1
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 1, -0x1e000, 0xa000, 60, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
