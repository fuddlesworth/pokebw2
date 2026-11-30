// Effect BATTLE_VIEW_EFFECT_SHOOTER_ITEM_USE (0x282): member 81 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant ShooterItemUse

ShooterItemUse:
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetVar EFFECT_VM_VAR_CAMERA_LOCKED, TRUE
    ParticleLoad 162
    IfVarConst EFFECT_VM_VAR_ATTACKER_SIDE, EFFECT_VM_CMP_EQ, 1, ShooterItemUse_00C2
    IfVarConst EFFECT_VM_VAR_ATTACKER_VANISH, EFFECT_VM_CMP_EQ, TRUE, ShooterItemUse_00C2
    EmitterMoveFromOrtho 162, 0, 2, 0, -0x2000, 0x14000, EFFECT_VM_EMIT_ATTACKER, 0x4000, 0x20000, 0x3000, 0x1000, 0x1000, 0x1000

ShooterItemUse_00C2:
    PlaySE SEQ_SE_SHOOTER, 5, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    WaitFrames 28
    IfVarConst EFFECT_VM_VAR_ATTACKER_VANISH, EFFECT_VM_CMP_EQ, TRUE, ShooterItemUse_01BA
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 16, -1, 0x7fff
    EmitterAddOrtho 162, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    EmitterAddOrtho 162, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0x2000, 0, 0x800, 0x1000, 0x800, 0x1000
    PlaySE SEQ_SE_W100_01, 5, EFFECT_VM_ATTACKER, 0, 0, 120, 0, 0, 0
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 16, 0, -1, 0x7fff
    Wait EFFECT_VM_WAIT_ALL

ShooterItemUse_01BA:
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
