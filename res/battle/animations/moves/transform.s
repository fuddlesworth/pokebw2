// MOVE_TRANSFORM's animation: member 144 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Transform

Transform:
    End
    MultiCellSpriteAlpha EFFECT_VM_ATTACKER, 0, 16, 0, 0, 0
    SetYield FALSE
    PlaySE SEQ_SE_W048_01, 1, EFFECT_VM_ATTACKER, 0, -500, 127, 0, 0, 0
    MoveSE 1, 0, 1, 127, 0, 30, 10, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 40, 0, 0, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteMosaic EFFECT_VM_ATTACKER, 1, 8, 8, 1, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSwap
    MultiCellSpriteMosaic EFFECT_VM_ATTACKER, 1, 0, 8, 1, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteAlpha EFFECT_VM_ATTACKER, 0, 31, 0, 0, 0
    End
