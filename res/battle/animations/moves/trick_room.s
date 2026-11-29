// MOVE_TRICK_ROOM's animation: member 433 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant TrickRoom

TrickRoom:
    CameraMovePreset 1, 14, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    PaletteFade 4, 0, 15, 1, 0
    Wait EFFECT_VM_WAIT_ALL
    LoadBg 165
    SetVanish 2, 0
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 4, 15, 0, 1, 0
    SetVanish 1, 1
    SetVanish 0, 1
    PlaySE SEQ_SE_W295_02, 1, EFFECT_VM_ATTACKER, 0, 0, 115, 0, 0, 0
    WaitFrames 50
    PaletteFade 4, 0, 15, 1, 0
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 4, 15, 0, 1, 0
    SetVanish 1, 0
    SetVanish 0, 0
    SetVanish 2, 1
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    CameraMovePreset 1, 17, 24, 0, 0
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
