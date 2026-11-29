// MOVE_HYPER_BEAM's animation: member 63 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant HyperBeam

HyperBeam:
    LoadBg 33
    SetYield FALSE
    PlaySE SEQ_SE_SDEMO_03, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    SetYield TRUE
    PaletteFade 2, 0, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 3, 16, 0, 0, 0
    CameraMovePreset 1, 9, 16, 0, 12
    SetVanish 0, 1
    SetVanish 1, 1
    SetVanish 2, 0
    BgMove 4, -30, 0, 140, 1, 0
    WaitFrames 6
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    WaitFrames 20
    CameraMovePreset 1, 11, 58, 0, 50
    SetYield FALSE
    PlaySE SEQ_SE_W011_01, 1, EFFECT_VM_ATTACKER, 0, -300, 120, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 100, 0, 0, 0, 0, 0
    PlaySE SEQ_SE_W063_BEEMB, 2, EFFECT_VM_ATTACKER, 0, 0, 100, 0, 0, 0
    PlaySE SEQ_SE_W001_01, 2, EFFECT_VM_DEFENDER, 50, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W001_01, 1, EFFECT_VM_DEFENDER, 55, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W001_01, 2, EFFECT_VM_DEFENDER, 60, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W001_01, 1, EFFECT_VM_DEFENDER, 65, 0, 127, 0, 0, 0
    MoveSE 1, 0, 0, 0, 2000, 0, 50, 0, 0
    MoveSE 1, 0, 1, 120, 0, 80, 20, 0, 0
    MoveSE 2, 0, 1, 125, 0, 60, 40, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 50, 0, 0
    PanSE 2, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 50, 0, 0
    SetYield TRUE
    ParticleLoad 228
    EmitterAdd 228, 0, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 228, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 228, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 228, 3, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 14
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x4cd, 0, 1, 2, 8
    WaitFrames 58
    PaletteFade 3, 0, 16, 1, 0
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 2, 16, 0, 0, 0
    SetVanish 0, 0
    SetVanish 1, 0
    SetVanish 2, 1
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    CameraMovePreset 1, 8, 16, 0, 12
    Wait EFFECT_VM_WAIT_ALL
    End
