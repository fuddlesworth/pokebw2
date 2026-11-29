// MOVE_FLAME_CHARGE's animation: member 488 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant FlameCharge

FlameCharge:
    CameraMovePreset 1, 9, 16, 0, 8
    SetYield FALSE
    PlaySE SEQ_SE_W464_01, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_032, 2, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W464_01, 1, EFFECT_VM_ATTACKER, 50, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_032, 2, EFFECT_VM_ATTACKER, 50, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_032, 1, EFFECT_VM_ATTACKER, 100, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W102_02, 2, EFFECT_VM_ATTACKER, 130, 0, 127, 0, 0, 0
    SetYield TRUE
    ParticleLoad 663
    EmitterAdd 663, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1333, 0x800
    EmitterAdd 663, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1333, 0x800
    EmitterAdd 663, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1333, 0x800
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 8, 2, 0x1f
    WaitFrames 120
    MultiCellSpriteCircle EFFECT_VM_ATTACKER, 2, 1, 0, 0x4000, 0x12000, 0, 0x1000, 0
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    CameraMovePreset 1, 11, 16, 0, 8
    WaitFrames 20
    SetYield FALSE
    PlaySE SEQ_SE_W011_01, 1, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W310_01, 2, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    EmitterAdd 663, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 663, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x4cd, -0x4cd, 3, 0, 3
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 8, 0, 2, 0x1f
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
