// MOVE_METAL_SOUND's animation: member 319 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant MetalSound

MetalSound:
    MultiCellSpriteSetValue EFFECT_VM_ALL, 1
    CameraMovePreset 1, 9, 12, 0, 8
    PaletteFade 4, 0, 12, 3, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W319_SWARD, 1, EFFECT_VM_ATTACKER, 10, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W319_SWARD, 1, EFFECT_VM_ATTACKER, 18, -500, 80, 0, 0, 0
    PlaySE SEQ_SE_W319_SWARD, 1, EFFECT_VM_ATTACKER, 26, -2000, 100, 0, 0, 0
    PlaySE SEQ_SE_W319_SWARD, 1, EFFECT_VM_ATTACKER, 34, -200, 80, 0, 0, 0
    PlaySE SEQ_SE_W319_SWARD, 1, EFFECT_VM_DEFENDER, 42, -50, 127, 2000, 100, 0
    PlaySE SEQ_SE_SYS_58, 0, EFFECT_VM_DEFENDER, 42, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W014_02, 2, EFFECT_VM_ATTACKER, 10, 0, 110, 0, 0, 0
    MoveSE 2, 0, 1, 127, 0, 40, 30, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 80, 0, 0
    PanSE 2, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 80, 0, 0
    SetYield TRUE
    ParticleLoad 493
    EmitterMove 493, 0, 1, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0x2e000, 0, 0x1000, 0x1000, 0
    WaitFrames 15
    CameraMovePreset 1, 11, 10, 0, 8
    WaitFrames 15
    EmitterAdd 493, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 4, 12, 0, 3, 0
    CameraMovePreset 1, 8, 12, 0, 8
    MultiCellSpriteSetValue EFFECT_VM_ALL, 0
    Wait EFFECT_VM_WAIT_ALL
    End
