// MOVE_STUN_SPORE's animation: member 78 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant StunSpore

StunSpore:
    CameraMovePreset 1, 11, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    ParticleLoad 246
    EmitterAdd 246, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x3000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 246, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x3000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W077_03, 1, EFFECT_VM_DEFENDER, 0, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_W077_02, 2, EFFECT_VM_DEFENDER, 40, 0, 120, 0, 0, 0
    SetYield TRUE
    WaitFrames 30
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 8, 12, 0x3de
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 8, 0, 12, 0x3de
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x52, -0x52, 1, 2, 6
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
