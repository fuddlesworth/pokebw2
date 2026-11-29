// MOVE_HORN_ATTACK's animation: member 30 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant HornAttack

HornAttack:
    CameraMovePreset 1, 20, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W002_01, 1, EFFECT_VM_DEFENDER, 10, 0, 115, 0, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 5, 30, 0, 0
    SetYield TRUE
    ParticleLoad 196
    EmitterMove 196, 2, 1, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0x14000, 0, 0x1000, 0x1000, 0
    SetYield FALSE
    PlaySE SEQ_SE_W011_01, 1, EFFECT_VM_DEFENDER, 30, 0, 70, 0, 0, 0
    PlaySE SEQ_SE_W532_SASU, 2, EFFECT_VM_DEFENDER, 30, -300, 127, 0, 0, 0
    SetYield TRUE
    WaitFrames 10
    CameraMovePreset 1, 11, 16, 0, 12
    WaitFrames 10
    EmitterAdd 196, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 196, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x4cd, 0, 1, 2, 3
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    CameraMovePreset 1, 8, 10, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
