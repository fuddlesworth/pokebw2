// MOVE_SCALD's animation: member 503 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Scald

Scald:
    CameraMovePreset 1, 9, 16, 0, 8
    MultiCellSpriteSetValue EFFECT_VM_ALL, 1
    Wait EFFECT_VM_WAIT_ALL
    ParticleLoad 674
    EmitterAdd 674, 2, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x1000, 0xccd, 0x1000
    WaitFrames 10
    CameraMovePreset 1, 11, 16, 0, 8
    SetYield FALSE
    PlaySE SEQ_SE_FLD_106, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W077_03, 1, EFFECT_VM_ATTACKER, 35, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W077_03, 2, EFFECT_VM_DEFENDER, 50, -1000, 127, 0, 0, 0
    PlaySE SEQ_SE_W077_03, 1, EFFECT_VM_DEFENDER, 70, 0, 127, 0, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 40, 0, 0
    SetYield TRUE
    WaitFrames 10
    EmitterAdd 674, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x800, 0x1000
    WaitFrames 40
    EmitterAdd 674, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x800, 0x1000
    WaitFrames 10
    EmitterAdd 674, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x4cd, 0x1000
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 8, 2, 0x1f
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    WaitFrames 10
    EmitterAdd 674, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x4cd, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 8, 0, 2, 0x1f
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    MultiCellSpriteSetValue EFFECT_VM_ALL, 0
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
