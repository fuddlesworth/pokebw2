// MOVE_FAINT_ATTACK's animation: member 185 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant FaintAttack

FaintAttack:
    CameraMovePreset 1, 15, 24, 0, 0
    PaletteFade 4, 0, 13, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W027_01, 1, EFFECT_VM_ATTACKER, 0, 400, 120, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 50, 400, 0, 0, 0, 0
    MoveSE 1, 0, 1, 120, 0, 30, 20, 0, 0
    SetYield TRUE
    MultiCellSpriteCircle EFFECT_VM_ATTACKER, 2, 0, 0x1000, 0x1000, 0xa000, 0x2000, 0x2000, 0
    WaitFrames 30
    CameraMovePreset 1, 16, 24, 0, 0
    WaitFrames 30
    SetYield FALSE
    PlaySE SEQ_SE_W001_01, 2, EFFECT_VM_DEFENDER, 15, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_W001_01, 2, EFFECT_VM_DEFENDER, 19, 0, 120, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 3
    ParticleLoad 355
    EmitterAddOrtho 355, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    WaitFrames 10
    EmitterAddOrtho 355, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x4cd, -0x4cd, 2, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 4
    PaletteFade 4, 13, 0, 0, 0
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
