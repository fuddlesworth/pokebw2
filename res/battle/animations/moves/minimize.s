// MOVE_MINIMIZE's animation: member 107 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Minimize

Minimize:
    CameraMovePreset 1, 9, 16, 0, 12
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 1
    SetYield FALSE
    PlaySE SEQ_SE_W075_05, 1, EFFECT_VM_ATTACKER, 0, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_W075_05, 1, EFFECT_VM_ATTACKER, 40, 0, 120, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, -0x800, -0x800, 8, 1, 2
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W129_04, 1, EFFECT_VM_ATTACKER, 0, 0, 120, 0, 0, 0
    MoveSE 1, 0, 0, 0, -2000, 0, 50, 0, 0
    MoveSE 1, 0, 1, 120, 0, 0, 40, 0, 0
    PanSE 2, 0, EFFECT_VM_ATTACKER, EFFECT_VM_ATTACKER, 0, 50, 0, 0
    SetYield TRUE
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, -0xe66, -0xe66, 16, 1, 1
    WaitFrames 32
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    CameraMovePreset 1, 8, 16, 0, 12
    Wait EFFECT_VM_WAIT_ALL
    End
