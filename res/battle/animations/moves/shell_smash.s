// MOVE_SHELL_SMASH's animation: member 504 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant ShellSmash

ShellSmash:
    SetYield FALSE
    PlaySE SEQ_SE_W179_03, 1, EFFECT_VM_ATTACKER, 20, 0, 80, 0, 0, 0
    SetYield TRUE
    CameraMovePreset 1, 9, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 1, 0x19a, 0x19a, 20, 0, 0
    ParticleLoad 675
    EmitterAdd 675, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x1666, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    EmitterAdd 675, 3, EFFECT_VM_EMIT_ATTACKER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 675, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    EmitterAdd 675, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 675, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 675, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 2, 0x19a, 0, 2, 0, 16
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 1, 0x1333, 0x1333, 8, 0, 1
    WaitFrames 10
    SetYield FALSE
    PlaySE SEQ_SE_W155_02, 1, EFFECT_VM_ATTACKER, 0, -200, 127, 0, 0, 0
    PlaySE SEQ_SE_W043_01, 2, EFFECT_VM_ATTACKER, 5, -200, 127, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 1, 0x1000, 0x1000, 2, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
