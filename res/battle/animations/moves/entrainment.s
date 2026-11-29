// MOVE_ENTRAINMENT's animation: member 494 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Entrainment

Entrainment:
    SetYield FALSE
    PlaySE SEQ_SE_FLD_52, 1, EFFECT_VM_ATTACKER, 10, -500, 70, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_06, 2, EFFECT_VM_ATTACKER, 10, -200, 50, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_06, 2, EFFECT_VM_ATTACKER, 22, -200, 50, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_06, 2, EFFECT_VM_ATTACKER, 34, -200, 50, 0, 0, 0
    SetYield TRUE
    CameraMovePreset 1, 9, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, -0x19a, 0x19a, 15, 0, 2
    WaitFrames 4
    MultiCellSpriteRotate EFFECT_VM_ATTACKER, 2, 0xff555600, 15, 0, 1
    WaitFrames 30
    MultiCellSpriteRotate EFFECT_VM_ATTACKER, 2, 0xaaaa00, 15, 0, 1
    WaitFrames 4
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    WaitFrames 10
    CameraMovePreset 1, 11, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, -0x19a, 0x19a, 10, 0, 2
    WaitFrames 4
    MultiCellSpriteRotate EFFECT_VM_DEFENDER, 2, 0xff555600, 15, 0, 1
    SetYield FALSE
    PlaySE SEQ_SE_FLD_52, 1, EFFECT_VM_DEFENDER, 0, -500, 70, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_06, 2, EFFECT_VM_DEFENDER, 0, -200, 50, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_06, 2, EFFECT_VM_DEFENDER, 12, -200, 50, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_06, 2, EFFECT_VM_DEFENDER, 24, -200, 50, 0, 0, 0
    SetYield TRUE
    WaitFrames 30
    MultiCellSpriteRotate EFFECT_VM_DEFENDER, 2, 0xaaaa00, 15, 0, 1
    WaitFrames 10
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
