// Effect BATTLE_VIEW_EFFECT_FIRST + 52 (0x265): member 52 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Effect052

Effect052:
    IfVarConst EFFECT_VM_VAR_ATTACKER_VANISH, EFFECT_VM_CMP_EQ, TRUE, Effect052_00F0
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 1, -0xc000, 0, 12, 0, 0
    PlaySE SEQ_SE_BE_SE_015, 5, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteEffect 1, EFFECT_VM_ATTACKER, 0
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 1, 0xc000, 0, 12, 0, 0
    PlaySE SEQ_SE_BE_SE_015, 5, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    Wait EFFECT_VM_WAIT_ALL

Effect052_00F0:
    End
    .balign 4
