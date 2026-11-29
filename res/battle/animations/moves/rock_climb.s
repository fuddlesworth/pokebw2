// MOVE_ROCK_CLIMB's animation: member 431 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant RockClimb

RockClimb:
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W157_01, 1, EFFECT_VM_ATTACKER, 0, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 40, 0, 0, 0, 0, 0
    MoveSE 1, 0, 1, 120, 0, 10, 30, 0, 0
    SetYield TRUE
    ParticleLoad 611
    EmitterAddOrtho 611, 3, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x1000, 0, 0x800, 0xc00, 0x800, 0xc00
    EmitterAddOrtho 611, 4, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x1000, 0, 0x800, 0xc00, 0x800, 0xc00
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x4cd, -0x4cd, 2, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    Wait EFFECT_VM_WAIT_SE
    SetYield FALSE
    PlaySE SEQ_SE_W157_01, 1, EFFECT_VM_ATTACKER, 0, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 40, 0, 0, 0, 0, 0
    MoveSE 1, 0, 1, 120, 0, 10, 30, 0, 0
    SetYield TRUE
    EmitterAddOrtho 611, 3, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x1000, 0, 0x800, 0xc00, 0x800, 0xc00
    EmitterAddOrtho 611, 4, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x1000, 0, 0x800, 0xc00, 0x800, 0xc00
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x4cd, -0x4cd, 2, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    Wait EFFECT_VM_WAIT_SE
    SetYield FALSE
    PlaySE SEQ_SE_W157_01, 1, EFFECT_VM_ATTACKER, 0, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 40, 0, 0, 0, 0, 0
    MoveSE 1, 0, 1, 120, 0, 10, 30, 0, 0
    SetYield TRUE
    EmitterAddOrtho 611, 3, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x1000, 0, 0x800, 0xc00, 0x800, 0xc00
    EmitterAddOrtho 611, 4, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x1000, 0, 0x800, 0xc00, 0x800, 0xc00
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x4cd, -0x4cd, 2, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    Wait EFFECT_VM_WAIT_SE
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 2, 0x1000, 0, 2, 2, 1
    SetYield FALSE
    PlaySE SEQ_SE_W015_01, 1, EFFECT_VM_ATTACKER, 0, -1000, 120, 0, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 20, 0, 0
    SetYield TRUE
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 16, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x800, 0, 1, 1, 4
    EmitterAddOrtho 611, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0x1000, 0, 0x800, 0x800, 0x800, 0x1000
    EmitterAddOrtho 611, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0x2000, 0, 0x800, 0x800, 0x800, 0x1000
    EmitterAddOrtho 611, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0x2000, 0, 0x800, 0x800, 0x800, 0x1000
    SetYield FALSE
    PlaySE SEQ_SE_W001_01, 1, EFFECT_VM_DEFENDER, 0, -1000, 110, 0, 0, 0
    PlaySE SEQ_SE_W121_01, 2, EFFECT_VM_DEFENDER, 0, 0, 120, 0, 0, 0
    SetYield TRUE
    Wait EFFECT_VM_WAIT_ALL
    Wait EFFECT_VM_WAIT_SE
    CameraMovePreset 1, 17, 24, 0, 0
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
