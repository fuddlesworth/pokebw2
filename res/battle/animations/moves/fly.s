// MOVE_FLY's animation: member 19 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 2
    ScriptVariant Fly
    ScriptVariant Fly_Variant1

Fly:
    CameraMovePreset 1, 9, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W216_01, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_W239_01, 1, EFFECT_VM_ATTACKER, 60, 0, 60, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 110, 0, 0, 0, 0, 0
    PlaySE SEQ_SE_W019_01, 2, EFFECT_VM_ATTACKER, 70, -200, 120, 0, 0, 0
    MoveSE 1, 0, 0, -1000, 2000, 60, 40, 0, 0
    MoveSE 1, 0, 1, 110, 0, 90, 20, 0, 0
    SetYield TRUE
    Wait EFFECT_VM_WAIT_ALL
    ParticleLoad 184
    EmitterAdd 184, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 184, 4, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 184, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 184, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 184, 3, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 3
    WaitFrames 50
    CameraMove 2, 0, 0, 0, 0, 0xa000, 0, 12, 0, 10
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 32, 0, 28
    Wait EFFECT_VM_WAIT_ALL
    End

Fly_Variant1:
    CameraMove 2, 0, 0, 0, 0, 0x4000, 0, 16, 0, 12
    WaitFrames 16
    SetYield FALSE
    PlaySE SEQ_SE_W239_01, 1, EFFECT_VM_DEFENDER, 0, 2000, 110, 0, 0, 0
    MoveSE 1, 0, 0, 2000, -1000, 0, 30, 0, 0
    PlaySE SEQ_SE_W001_01, 1, EFFECT_VM_DEFENDER, 40, -300, 115, 0, 0, 0
    PanSE 2, 0, EFFECT_VM_DEFENDER, EFFECT_VM_DEFENDER, 0, 60, 0, 0
    SetYield TRUE
    ParticleLoad 185
    EmitterAdd 185, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 185, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 185, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 13
    CameraMovePreset 1, 11, 12, 0, 10
    WaitFrames 13
    CameraShake 0, 0x333, 0, 1, 1, 4
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x99a, -0x99a, 4, 0, 1
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 1, 0, 0x2000, 1, 0, 0
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 1
    MultiCellSpriteAlpha EFFECT_VM_ATTACKER, 1, 1, 1, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 16, 0, 12
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 4
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 0
    MultiCellSpriteAlpha EFFECT_VM_ATTACKER, 1, 31, 12, 0, 0
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 5, 0, 0, 12, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
