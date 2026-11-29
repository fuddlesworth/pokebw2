// MOVE_POISON_POWDER's animation: member 77 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant PoisonPowder

PoisonPowder:
    CameraMovePreset 1, 11, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    ParticleLoad 245
    EmitterAdd 245, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x3000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 245, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x3000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W077_03, 2, EFFECT_VM_DEFENDER, 0, 100, 115, 0, 0, 0
    PlaySE SEQ_SE_W077_03, 1, EFFECT_VM_DEFENDER, 20, 100, 30, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 2, EFFECT_VM_DEFENDER, 40, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 1, EFFECT_VM_DEFENDER, 50, 0, 40, 0, 0, 0
    SetYield TRUE
    WaitFrames 30
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 8, 12, 0x7814
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 8, 0, 12, 0x7814
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x52, -0x52, 1, 2, 6
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
