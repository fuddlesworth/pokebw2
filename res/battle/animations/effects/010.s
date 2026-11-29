// Effect BATTLE_VIEW_EFFECT_FIRST + 10 (0x23b): member 10 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Effect010

Effect010:
    IfVarConst EFFECT_VM_VAR_BATTLE_STYLE, EFFECT_VM_CMP_NE, 2, Effect010_007E
    CameraMove 1, 0x8b33, 0x7b33, 0x17ccd, 0x2000, 0x399a, 0x6800, 10, 0, 3
    Wait EFFECT_VM_WAIT_ALL

Effect010_007E:
    PlayCry EFFECT_VM_ATTACKER, -5120, 0, 0, 0, 0, 0
    Wait EFFECT_VM_WAIT_CRY
    PlaySE SEQ_SE_DEAD, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    SetYield FALSE
    MultiCellSpriteCameraMode 1, 1
    MultiCellSpriteBlink EFFECT_VM_ATTACKER, 3, 0, 0
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 16, 0, 0
    MultiCellSpriteAlpha EFFECT_VM_ATTACKER, 1, 1, 16, 0, 0
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 1, 0, -0xa000, 32, 0, 0
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 1
    Wait EFFECT_VM_WAIT_ALL
    GaugeHide EFFECT_VM_ATTACKER
    IfVarConst EFFECT_VM_VAR_BATTLE_STYLE, EFFECT_VM_CMP_NE, 2, Effect010_017C
    CameraMovePreset 1, 8, 10, 0, 8
    Wait EFFECT_VM_WAIT_ALL

Effect010_017C:
    End
    .balign 4
