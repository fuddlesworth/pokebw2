// MOVE_COTTON_SPORE's animation: member 178 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant CottonSpore

CottonSpore:
    CameraMovePreset 1, 11, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    ParticleLoad 349
    EmitterAdd 349, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x800, 0x1000, 0x1000
    EmitterAdd 349, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x800, 0x1000, 0x1000
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 13, 1, 0x7bde
    SetYield FALSE
    PlaySE SEQ_SE_W077_03, 1, EFFECT_VM_DEFENDER, 0, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_W017_01, 2, EFFECT_VM_DEFENDER, 0, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_W099_01, 2, EFFECT_VM_DEFENDER, 30, 0, 120, 0, 0, 0
    MoveSE 2, 0, 1, 120, 0, 80, 20, 0, 0
    MoveSE 2, 0, 0, 2500, -1500, 20, 110, 0, 0
    SetYield TRUE
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 13, 0, 1, 0x7bde
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0xcd, -0xcd, 2, 1, 4
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
