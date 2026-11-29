// MOVE_GLACIATE's animation: member 549 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Glaciate

Glaciate:
    SetYield FALSE
    PlaySE SEQ_SE_W018_02, 1, EFFECT_VM_ATTACKER, 20, -300, 127, 0, 0, 0
    SetYield TRUE
    CameraMovePreset 1, 9, 16, 0, 8
    MultiCellSpriteSetValue EFFECT_VM_ALL, 1
    ParticleLoad 722
    EmitterAdd 722, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0xb33, 0x1000
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x4cd, -0x4cd, 30, 0, 1
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 11, 16, 0, 8
    SetYield FALSE
    PlaySE SEQ_SE_W018_02, 1, EFFECT_VM_DEFENDER, 30, -500, 127, 0, 0, 0
    PlaySE SEQ_SE_FLD_108, 2, EFFECT_VM_DEFENDER, 40, -500, 127, 0, 0, 0
    PlaySE SEQ_SE_W181_01, 2, EFFECT_VM_DEFENDER, 100, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W181_01, 2, EFFECT_VM_DEFENDER, 170, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W043_01, 1, EFFECT_VM_DEFENDER, 90, -100, 70, 0, 0, 0
    PlaySE SEQ_SE_W043_01, 1, EFFECT_VM_DEFENDER, 200, -300, 50, 0, 0, 0
    SetYield TRUE
    PaletteFade 2, 0, 8, 2, 0
    WaitFrames 30
    EmitterAdd 722, 6, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 722, 7, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 20
    EmitterAdd 722, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x3000, 0, 0, 0x1000, 0x1b33, 0x1000, 0x1000
    WaitFrames 40
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 8, 2, 0x7fff
    EmitterAdd 722, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0x2800, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 20
    EmitterAdd 722, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 722, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0x2800, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 2, 8, 0, 2, 0
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x19a, -0x19a, 2, 0, 1
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 8, 0, 2, 0x7fff
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetValue EFFECT_VM_ALL, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
