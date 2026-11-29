// MOVE_SURF's animation: member 57 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Surf

Surf:
    CameraMovePreset 1, 9, 16, 0, 12
    SetYield FALSE
    PlaySE SEQ_SE_FLD_129, 1, EFFECT_VM_ATTACKER, 30, -500, 60, 0, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 120, 0, 0
    PlaySE SEQ_SE_W323_01, 2, EFFECT_VM_ATTACKER, 0, -300, 127, 0, 0, 0
    PlaySE SEQ_SE_W323_01, 2, EFFECT_VM_ATTACKER, 50, -300, 127, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    MultiCellSpriteSetValue EFFECT_VM_ALL, 1
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x4cd, -0x4cd, 12, 1, 1
    ParticleLoad 222
    EmitterAdd 222, 3, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 222, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0xb33, 0x1000
    EmitterAdd 222, 4, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 222, 5, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 20
    CameraMovePreset 1, 9, 40, 0, 0
    WaitFrames 30
    CameraShake 0, 0x19a, 4096, 1, 1, 14
    CameraMovePreset 1, 11, 32, 0, 22
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, -0x4cd, 0x4cd, 5, 1, 1
    SetYield FALSE
    PlaySE SEQ_SE_W323_01, 1, EFFECT_VM_DEFENDER, 30, -1000, 127, 0, 0, 0
    PlaySE SEQ_SE_FLD_129, 2, EFFECT_VM_DEFENDER, 30, 200, 127, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 2, EFFECT_VM_DEFENDER, 100, 0, 0, 0, 0, 0
    SetYield TRUE
    WaitFrames 20
    EmitterAdd 222, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MoveSE 2, 0, 1, 120, 0, 20, 25, 0, 0
    WaitFrames 10
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 12, 2, 0x7fff
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x4cd, 0, 1, 2, 8
    WaitFrames 22
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 12, 0, 2, 0x7fff
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 16, 0, 12
    WaitFrames 6
    MultiCellSpriteSetValue EFFECT_VM_ALL, 0
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
