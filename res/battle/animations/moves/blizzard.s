// MOVE_BLIZZARD's animation: member 59 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Blizzard

Blizzard:
    CameraMovePreset 1, 11, 16, 0, 12
    PaletteFade 2, 0, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 3, 16, 0, 1, 0
    ParticleLoad 224
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    LoadBg 30
    SetVanish 0, 1
    SetVanish 1, 1
    SetVanish 2, 0
    BgMove 4, -16, 0, 120, 0, 0
    SetYield FALSE
    PlaySE SEQ_SE_W239_01, 1, EFFECT_VM_DEFENDER, 0, 200, 70, 127, 127, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_DEFENDER, 50, 0, 0, 0, 0, 0
    PlaySE SEQ_SE_W319_01, 1, EFFECT_VM_DEFENDER, 70, 0, 120, 0, 0, 0
    PanSE 1, 0, EFFECT_VM_DEFENDER, EFFECT_VM_DEFENDER, 0, 100, 0, 0
    PlaySE SEQ_SE_W059_01, 2, EFFECT_VM_DEFENDER, 0, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 2, EFFECT_VM_DEFENDER, 80, 0, 0, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_04R, 0, EFFECT_VM_DEFENDER, 10, 0, 127, 0, 0, 0
    MoveSE 2, 0, 0, 0, 1000, 0, 20, 0, 0
    MoveSE 2, 0, 0, 1000, 0, 40, 30, 0, 0
    MoveSE 2, 0, 1, 0, 120, 0, 30, 0, 0
    MoveSE 2, 0, 1, 120, 0, 40, 40, 0, 0
    SetYield TRUE
    IfVarConst EFFECT_VM_VAR_ATTACKER_SIDE, EFFECT_VM_CMP_EQ, 1, Blizzard_04B4
    EmitterAdd 224, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    EmitterAdd 224, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    EmitterAdd 224, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    EmitterAdd 224, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 224, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 224, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 224, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    EmitterAdd 224, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    EmitterAdd 224, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    EmitterAdd 224, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x4cd, -0x4cd, 2, 1, 1
    WaitFrames 10
    IfVarConst EFFECT_VM_VAR_ATTACKER_SIDE, EFFECT_VM_CMP_EQ, 0, Blizzard_06C8

Blizzard_04B4:
    EmitterAdd 224, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    EmitterAdd 224, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    EmitterAdd 224, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    EmitterAdd 224, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 224, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 224, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 224, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    EmitterAdd 224, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    EmitterAdd 224, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    EmitterAdd 224, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x4cd, -0x4cd, 2, 1, 1
    WaitFrames 10

Blizzard_06C8:
    WaitFrames 20
    PaletteFade 3, 0, 16, 0, 0
    WaitFrames 2
    PaletteFade 2, 16, 0, 0, 0
    SetVanish 0, 0
    SetVanish 1, 0
    SetVanish 2, 1
    Wait EFFECT_VM_WAIT_PARTICLES
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    CameraMovePreset 1, 8, 16, 0, 12
    Wait EFFECT_VM_WAIT_ALL
    End
