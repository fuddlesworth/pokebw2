// Effect BATTLE_VIEW_EFFECT_SAND_TOMB_DAMAGE (0x27c): member 75 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant SandTombDamage

SandTombDamage:
    IfVarConst EFFECT_VM_VAR_ATTACKER_VANISH, EFFECT_VM_CMP_EQ, TRUE, SandTombDamage_02AA
    ParticleLoad 502
    CameraMovePreset 1, 15, 24, 0, 0
    MultiCellSpriteSetValue EFFECT_VM_ALL, 1
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_BE_SE_038, 1, EFFECT_VM_ATTACKER, 10, -3000, 127, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_038, 1, EFFECT_VM_ATTACKER, 18, -2500, 127, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_038, 1, EFFECT_VM_ATTACKER, 26, -2000, 127, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_038, 1, EFFECT_VM_ATTACKER, 34, -1500, 127, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_038, 1, EFFECT_VM_ATTACKER, 42, -1000, 127, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_038, 1, EFFECT_VM_ATTACKER, 50, -500, 127, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_038, 1, EFFECT_VM_ATTACKER, 58, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_BE_SE_037, 2, EFFECT_VM_ATTACKER, 0, 0, 20, 0, 0, 0
    SetYield TRUE
    EmitterAddOrtho 502, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0, 0, 0x800, 0x1000, 0x800, 0x1000
    EmitterAddOrtho 502, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0, 0, 0x800, 0x1000, 0x800, 0x1000
    EmitterAddOrtho 502, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0, 0, 0x800, 0x1000, 0x800, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    WaitFrames 30
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 2, 0x4cd, 0, 3, 1, 8
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    MultiCellSpriteSetValue EFFECT_VM_ALL, 0
    Wait EFFECT_VM_WAIT_ALL

SandTombDamage_02AA:
    End
