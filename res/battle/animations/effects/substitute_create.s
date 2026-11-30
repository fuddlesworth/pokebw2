// Effect BATTLE_VIEW_EFFECT_SUBSTITUTE_CREATE (0x26e): member 61 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant SubstituteCreate

SubstituteCreate:
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W015_01, 1, EFFECT_VM_ATTACKER, 0, -800, 120, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 2, EFFECT_VM_ATTACKER, 0, 0, 100, 0, 0, 0
    PlaySE SEQ_SE_W051_01, 1, EFFECT_VM_ATTACKER, 25, 0, 50, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 1, 0, 0x1000, 8, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 1, 0, 0x8000, 1, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 0, 0x1000, 0x1000, 0, 0, 0
    MultiCellSpriteEffect 1, EFFECT_VM_ATTACKER, 1
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 1
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 1, 0, -0x8000, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 0
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
