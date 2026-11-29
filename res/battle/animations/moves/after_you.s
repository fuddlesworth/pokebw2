// MOVE_AFTER_YOU's animation: member 495 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant AfterYou

AfterYou:
    CameraMovePreset 1, 9, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_FLD_52, 1, EFFECT_VM_ATTACKER, 0, -500, 127, 0, 0, 0
    PlaySE SEQ_SE_FLD_52, 1, EFFECT_VM_ATTACKER, 60, -500, 127, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x4cd, -0x4cd, 4, 0, 1
    WaitFrames 4
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 1
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 2, 0, 0x3000, 16, 0, 1
    MultiCellSpriteRotate EFFECT_VM_ATTACKER, 2, 0x71c6ab, 8, 0, 2
    WaitFrames 30
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x4cd, -0x4cd, 4, 0, 1
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 0
    Wait EFFECT_VM_WAIT_ALL
    WaitFrames 6
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x4cd, -0x4cd, 4, 0, 1
    WaitFrames 4
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 1
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 2, 0, 0x4000, 20, 0, 1
    MultiCellSpriteRotate EFFECT_VM_ATTACKER, 2, 0x71c6ab, 8, 0, 2
    WaitFrames 40
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 0
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x4cd, -0x4cd, 4, 0, 1
    Wait EFFECT_VM_WAIT_ALL
    WaitFrames 10
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
