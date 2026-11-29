// MOVE_EARTH_POWER's animation: member 414 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant EarthPower

EarthPower:
    PaletteFade 4, 0, 12, 0, 0
    CameraMovePreset 1, 11, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W157_03, 3, EFFECT_VM_DEFENDER, 0, 0, 60, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 3, EFFECT_VM_DEFENDER, 180, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W157_02, 1, EFFECT_VM_DEFENDER, 0, 0, 115, 0, 0, 0
    MoveSE 1, 0, 1, 115, 0, 160, 40, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_DEFENDER, 205, 0, 0, 0, 0, 0
    PlaySE SEQ_SE_W121_01, 2, EFFECT_VM_DEFENDER, 10, -200, 120, 0, 0, 0
    PlaySE SEQ_SE_W121_01, 2, EFFECT_VM_DEFENDER, 70, -200, 120, 0, 0, 0
    PlaySE SEQ_SE_W121_01, 2, EFFECT_VM_DEFENDER, 120, -200, 120, 0, 0, 0
    SetYield TRUE
    ParticleLoad 593
    EmitterAdd 593, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 593, 4, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 593, 7, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 593, 10, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 593, 13, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    CameraShake 0, 0x4cd, 0, 2, 0, 10
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x800, 0, 2, 1, 2
    WaitFrames 50
    EmitterAdd 593, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 593, 5, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 593, 8, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 593, 11, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 593, 14, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x800, 0, 2, 1, 2
    CameraShake 0, 0x4cd, 0, 2, 0, 10
    WaitFrames 50
    EmitterAdd 593, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 593, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 593, 6, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 593, 9, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 593, 12, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x800, 0, 2, 1, 2
    CameraShake 0, 0x4cd, 0, 2, 0, 10
    WaitFrames 50
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 4, 12, 0, 0, 0
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
