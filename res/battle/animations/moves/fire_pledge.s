// MOVE_FIRE_PLEDGE's animation: member 519 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant FirePledge

FirePledge:
    MultiCellSpriteSetValue EFFECT_VM_ALL, 1
    ParticleLoad 689
    CameraMovePreset 1, 11, 10, 0, 0
    SetYield FALSE
    PlaySE SEQ_SE_W216_01, 1, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_032, 2, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W216_01, 1, EFFECT_VM_DEFENDER, 28, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_032, 2, EFFECT_VM_DEFENDER, 28, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W216_01, 1, EFFECT_VM_DEFENDER, 55, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_032, 2, EFFECT_VM_DEFENDER, 55, 0, 127, 0, 0, 0
    SetYield TRUE
    EmitterAdd 689, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 689, 7, EFFECT_VM_EMIT_DEFENDER, 8, 0x800, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 689, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0xccd, 0x1000
    WaitFrames 15
    EmitterAdd 689, 5, EFFECT_VM_EMIT_DEFENDER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 689, 8, EFFECT_VM_EMIT_DEFENDER, 8, 0x800, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 689, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0xccd, 0x1000
    WaitFrames 15
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x4cd, -0x19a, 2, 1, 6
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 10, 2, 0x1f
    EmitterAdd 689, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 689, 6, EFFECT_VM_EMIT_DEFENDER, 8, 0x800, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 689, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0xccd, 0x1000
    WaitFrames 15
    EmitterAdd 689, 9, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 20
    EmitterAdd 689, 9, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 10, 0, 2, 0x1f
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetValue EFFECT_VM_ALL, 0
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
