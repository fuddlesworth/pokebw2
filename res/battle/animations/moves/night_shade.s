// MOVE_NIGHT_SHADE's animation: member 101 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant NightShade

NightShade:
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    CameraMovePreset 1, 14, 24, 0, 0
    PaletteFade 4, 0, 10, 1, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W464_01, 1, EFFECT_VM_ATTACKER, 0, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_W464_02, 2, EFFECT_VM_ATTACKER, 0, 0, 115, 0, 0, 0
    SetYield TRUE
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 8, 1, 0x7fff
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 1
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 1, 0x1333, 0x1333, 4, 1, 1
    WaitFrames 22
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 14, 2, 0
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x800, 0, 1, 2, 5
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 0
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 8, 0, 1, 0x7fff
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 1, 0x1000, 0x1000, 4, 1, 1
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 14, 0, 1, 0
    PaletteFade 4, 10, 0, 1, 0
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
