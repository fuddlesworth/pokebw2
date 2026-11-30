// Effect BATTLE_VIEW_EFFECT_NIGHTMARE_DAMAGE (0x274): member 67 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant NightmareDamage

NightmareDamage:
    IfVarConst EFFECT_VM_VAR_ATTACKER_VANISH, EFFECT_VM_CMP_EQ, TRUE, NightmareDamage_019C
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 2, 0, 12, 3, 0
    Wait EFFECT_VM_WAIT_ALL
    LoadBg 69
    SetYield FALSE
    PlaySE SEQ_SE_BE_SE_028, 1, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    SetYield TRUE
    SetVanish 0, 1
    SetVanish 1, 1
    SetVanish 2, 0
    BgMove 2, 4, 4, 16, 0, 4
    WaitFrames 30
    PaletteFade 3, 0, 12, 3, 0
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 10, 2, 0x7fff
    WaitFrames 30
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 10, 0, 2, 0x7fff
    Wait EFFECT_VM_WAIT_ALL
    SetVanish 0, 0
    SetVanish 1, 0
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 2, 12, 0, 3, 0
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL

NightmareDamage_019C:
    End
    .balign 4
