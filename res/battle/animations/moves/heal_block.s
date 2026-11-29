// MOVE_HEAL_BLOCK's animation: member 377 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant HealBlock

HealBlock:
    CameraMovePreset 1, 11, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W377_01, 1, EFFECT_VM_DEFENDER, 0, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_W377_02, 2, EFFECT_VM_DEFENDER, 45, 100, 90, 0, 0, 0
    SetYield TRUE
    ParticleLoad 556
    EmitterAdd 556, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 30
    PaletteFade 4, 0, 12, 0, 15855
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 10, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 10, 0, 0, 0
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    PaletteFade 4, 12, 0, 0, 15855
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
