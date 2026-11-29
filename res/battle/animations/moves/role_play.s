// MOVE_ROLE_PLAY's animation: member 272 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant RolePlay

RolePlay:
    CameraMovePreset 1, 15, 24, 0, 0
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    PaletteFade 4, 0, 12, 1, 0
    WaitFrames 30
    SetYield FALSE
    PlaySE SEQ_SE_W002_01, 1, EFFECT_VM_ATTACKER, 0, 1000, 115, 0, 0, 0
    PlaySE SEQ_SE_W002_01, 2, EFFECT_VM_ATTACKER, 5, 1000, 115, 0, 0, 0
    PlaySE SEQ_SE_W002_01, 1, EFFECT_VM_ATTACKER, 10, 1000, 115, 0, 0, 0
    PlaySE SEQ_SE_W002_01, 2, EFFECT_VM_ATTACKER, 15, 1000, 115, 0, 0, 0
    PlaySE SEQ_SE_W002_01, 1, EFFECT_VM_ATTACKER, 20, 1000, 115, 0, 0, 0
    PlaySE SEQ_SE_W002_01, 2, EFFECT_VM_ATTACKER, 25, 1000, 115, 0, 0, 0
    PlaySE SEQ_SE_W002_01, 1, EFFECT_VM_ATTACKER, 30, 1000, 115, 0, 0, 0
    PlaySE SEQ_SE_W002_01, 2, EFFECT_VM_ATTACKER, 35, 1000, 115, 0, 0, 0
    PlaySE SEQ_SE_W096_01, 1, EFFECT_VM_ATTACKER, 43, 0, 120, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 2, -0x2800, 0, 1, 0, 24
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 12, 1, 0x7fff
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 12, 1, 0x7fff
    WaitFrames 30
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 3, 0x333, -0x666, 3, 1, 1
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 12, 0, 1, 0x7fff
    CameraMovePreset 1, 16, 24, 0, 0
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 12, 0, 1, 0x7fff
    WaitFrames 30
    PaletteFade 4, 12, 0, 1, 0
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
