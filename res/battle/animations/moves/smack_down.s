// MOVE_SMACK_DOWN's animation: member 479 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant SmackDown

SmackDown:
    CameraMovePreset 1, 20, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 11, 24, 0, 8
    ParticleLoad 654
    SetYield FALSE
    PlaySE SEQ_SE_W088_01, 1, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 15, 0, 0
    SetYield TRUE
    EmitterAdd 654, 2, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x59a, 0x1000, 0x1800
    WaitFrames 10
    SetYield FALSE
    PlaySE SEQ_SE_W001_01, 2, EFFECT_VM_DEFENDER, 0, -500, 127, 0, 0, 0
    PlaySE SEQ_SE_W377_02, 1, EFFECT_VM_DEFENDER, 0, 0, 100, 0, 0, 0
    SetYield TRUE
    LoadBg 36
    SetVanish 2, 0
    EmitterAdd 654, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 654, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    SetYield FALSE
    PlaySE SEQ_SE_FLD_127, 2, EFFECT_VM_DEFENDER, 0, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W001_01, 1, EFFECT_VM_DEFENDER, 40, 0, 127, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteCircle EFFECT_VM_DEFENDER, 3, 2, 0, 0x1000, 0x8000, 0, 0x1000, 0
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x19a, -0x19a, 6, 0, 1
    PaletteFade 4, 0, 16, 0, 0
    WaitFrames 2
    MultiCellSpriteSetValue EFFECT_VM_DEFENDER, 1
    SetVanish 0, 1
    SetVanish 1, 1
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 3, 16, 0, 0, 0
    BgMove 4, 0, 30, 30, 0, 0
    WaitFrames 20
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0xccd, -0xccd, 6, 0, 1
    PaletteFade 3, 0, 16, 0, 0
    EmitterAdd 654, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x800, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 654, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 2
    SetVanish 0, 0
    SetVanish 1, 0
    PaletteFade 4, 16, 0, 0, 0
    MultiCellSpriteSetValue EFFECT_VM_DEFENDER, 0
    WaitFrames 10
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
