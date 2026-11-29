// MOVE_SHOCK_WAVE's animation: member 351 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant ShockWave

ShockWave:
    CameraMovePreset 1, 9, 16, 0, 12
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    ParticleLoad 528
    EmitterAdd 528, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 528, 3, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 528, 4, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 528, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 528, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    PaletteFade 4, 0, 12, 1, 0
    SetYield FALSE
    PlaySE SEQ_SE_W239_01, 1, EFFECT_VM_ATTACKER, 40, 0, 100, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 120, 0, 0, 0, 0, 0
    MoveSE 1, 0, 0, -2000, 2000, 0, 80, 0, 0
    PlaySE SEQ_SE_W077_02, 2, EFFECT_VM_ATTACKER, 70, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_W077_02, 2, EFFECT_VM_ATTACKER, 90, 0, 115, 0, 0, 0
    SetYield TRUE
    SetYield FALSE
    PlaySE SEQ_SE_FLD_34, 1, EFFECT_VM_ATTACKER, 130, 200, 115, 0, 0, 0
    PlaySE SEQ_SE_FLD_33, 2, EFFECT_VM_ATTACKER, 130, 300, 115, 0, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 125, 30, 0, 0
    PanSE 2, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 125, 30, 0, 0
    SetYield TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W077_02, 2, EFFECT_VM_DEFENDER, 175, -200, 115, 0, 0, 0
    SetYield TRUE
    WaitFrames 150
    CameraMovePreset 1, 11, 16, 0, 12
    WaitFrames 20
    EmitterAdd 528, 5, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 12, 1, 0x3ff
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x4cd, 0, 1, 2, 8
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 12, 0, 1, 0x3ff
    PaletteFade 4, 12, 0, 1, 0
    CameraMovePreset 1, 8, 16, 0, 12
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
