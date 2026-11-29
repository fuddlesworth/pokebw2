// MOVE_SMOG's animation: member 123 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Smog

Smog:
    CameraMovePreset 1, 11, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    ParticleLoad 292
    EmitterAdd 292, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x4cd, -0x4cd, 2, 1, 1
    SetYield FALSE
    PlaySE SEQ_SE_W123_01, 1, EFFECT_VM_DEFENDER, 0, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_W123_02, 2, EFFECT_VM_DEFENDER, 0, 150, 80, 0, 0, 0
    SetYield TRUE
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 10, 0, 0
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 10, 0, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 10, 0, 0
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 10, 0, 0, 0
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
