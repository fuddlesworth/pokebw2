// Effect BATTLE_VIEW_EFFECT_IDLE_MESSAGE_WAIT_END (0x251): member 32 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant IdleMessageWaitEnd

IdleMessageWaitEnd:
    IfVarConst EFFECT_VM_VAR_MESSAGE_IDLE_RESTORE, EFFECT_VM_CMP_EQ, FALSE, IdleMessageWaitEnd_011A
    SetYield FALSE
    MultiCellSpriteCameraMode 0, 0
    PaletteFade 2, 0, 16, 1, 0
    MultiCellSpritePaletteFade EFFECT_VM_ALL, 0, 16, 1, 0
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    Wait EFFECT_VM_WAIT_STAGE_FIELD_FADE
    SetYield FALSE
    CameraMovePreset 1, 8, 1, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    MultiCellSpriteSetMode EFFECT_VM_ALL, 5
    SetVanish 0, 0
    PaletteFade 2, 16, 0, 1, 0
    MultiCellSpritePaletteFade EFFECT_VM_ALL, 16, 0, 1, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    Gauge 1, 2
    Wait EFFECT_VM_WAIT_ALL

IdleMessageWaitEnd_011A:
    SetVar EFFECT_VM_VAR_MESSAGE_IDLE_RESTORE, FALSE
    End
    .balign 4
