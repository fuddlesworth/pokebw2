// MOVE_DISABLE's animation: member 50 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Disable

Disable:
    CameraMovePreset 1, 9, 16, 0, 8
    PaletteFade 4, 0, 12, 4, 21140
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W319_01, 1, EFFECT_VM_ATTACKER, 0, 0, 110, 0, 0, 0
    SetYield TRUE
    ParticleLoad 215
    EmitterAdd 215, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 215, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W050_01, 2, EFFECT_VM_DEFENDER, 0, 0, 120, 0, 0, 0
    SetYield TRUE
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 12, 3, 0
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x4cd, 0x4cd, 10, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 12, 0, 3, 0
    PaletteFade 4, 12, 0, 4, 21140
    Wait EFFECT_VM_WAIT_ALL
    End
