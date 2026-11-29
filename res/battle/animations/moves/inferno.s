// MOVE_INFERNO's animation: member 517 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Inferno

Inferno:
    LoadBg 201
    SetVanish 2, 0
    PaletteFade 4, 0, 16, 1, 0
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 11, 16, 0, 8
    SetVanish 0, 1
    SetVanish 1, 1
    PaletteFade 3, 16, 0, 1, 0
    BgMove 4, 0, 4, 180, 0, 0
    BgWave 0, 0x2000, 16, 160, 0, 0
    MultiCellSpriteSetValue EFFECT_VM_ALL, 1
    ParticleLoad 687
    EmitterAdd 687, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0xb33, 0x1000
    SetYield FALSE
    PlaySE SEQ_SE_W464_02, 1, EFFECT_VM_DEFENDER, 0, 200, 127, 0, 0, 0
    PlaySE SEQ_SE_W464_02, 2, EFFECT_VM_DEFENDER, 25, -200, 100, 0, 0, 0
    PlaySE SEQ_SE_W464_02, 1, EFFECT_VM_DEFENDER, 50, 100, 90, 0, 0, 0
    PlaySE SEQ_SE_W464_02, 2, EFFECT_VM_DEFENDER, 75, -400, 127, 0, 0, 0
    PlaySE SEQ_SE_W464_02, 1, EFFECT_VM_DEFENDER, 100, -800, 100, 0, 0, 0
    PlaySE SEQ_SE_W077_03, 2, EFFECT_VM_DEFENDER, 125, -500, 127, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, -0x4cd, 0x4cd, 4, 2, 6
    EmitterAdd 687, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0xb33, 0x1000
    WaitFrames 16
    EmitterAdd 687, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0xb33, 0x1000
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 10, 1, 0x1f
    WaitFrames 16
    EmitterAdd 687, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0xb33, 0x1000
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 10, 0, 1, 0x1f
    WaitFrames 16
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 10, 1, 0x1c
    EmitterAdd 687, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0xb33, 0x1000
    Wait EFFECT_VM_WAIT_PARTICLES
    EmitterAdd 687, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    PaletteFade 3, 0, 16, 1, 0
    Wait EFFECT_VM_WAIT_PARTICLES
    SetVanish 0, 0
    SetVanish 1, 0
    PaletteFade 4, 16, 0, 1, 0
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 10, 0, 1, 0x1f
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    MultiCellSpriteSetValue EFFECT_VM_ALL, 0
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
