// MOVE_PURSUIT's animation: member 228 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Pursuit

Pursuit:
    PaletteFade 4, 0, 12, 2, 0
    CameraMovePreset 1, 11, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W123_01, 2, EFFECT_VM_DEFENDER, 0, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_W113_01, 1, EFFECT_VM_DEFENDER, 0, 0, 100, 0, 0, 0
    PlaySE SEQ_SE_W001_01, 1, EFFECT_VM_DEFENDER, 40, 0, 120, 0, 0, 0
    SetYield TRUE
    ParticleLoad 398
    EmitterAdd 398, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 12
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    EmitterAdd 398, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 398, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x333, -0x333, 2, 1, 2
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    PaletteFade 4, 12, 0, 2, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
