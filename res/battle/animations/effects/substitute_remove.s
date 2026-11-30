// Effect BATTLE_VIEW_EFFECT_SUBSTITUTE_REMOVE (0x26f): member 62 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant SubstituteRemove

SubstituteRemove:
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W051_01, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    PlaySE SEQ_SE_FLD_01, 1, EFFECT_VM_ATTACKER, 30, 0, 100, 0, 0, 0
    SetYield TRUE
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 16, 0, 0
    MultiCellSpriteAlpha EFFECT_VM_ATTACKER, 1, 1, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 1, -0x8000, 0, 1, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteEffect 0, EFFECT_VM_ATTACKER, 1
    MultiCellSpriteAlpha EFFECT_VM_ATTACKER, 1, 31, 1, 0, 0
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 1, 0x8000, 0, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
