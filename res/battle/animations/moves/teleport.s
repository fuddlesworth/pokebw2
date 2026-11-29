// MOVE_TELEPORT's animation: member 100 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Teleport

Teleport:
    PaletteFade 2, 0, 15, 0, 0
    CameraMovePreset 1, 15, 24, 0, 0
    SetYield FALSE
    PlaySE SEQ_SE_W179_03, 1, EFFECT_VM_ATTACKER, 0, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 50, 0, 0, 0, 0, 0
    MoveSE 1, 0, 0, 0, 2000, 0, 50, 0, 0
    MoveSE 1, 0, 1, 120, 0, 30, 20, 0, 0
    SetYield TRUE
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W100_02, 2, EFFECT_VM_ATTACKER, 20, 200, 75, 0, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_ATTACKER, 0, 60, 0, 0
    SetYield TRUE
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 1, 0x19a, 0x1000, 6, 0, 0
    WaitFrames 3
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 2, 0x666, 0, 2, 0, 2
    WaitFrames 8
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 1, 0, 0xa000, 20, 0, 0
    ParticleLoad 272
    EmitterAdd 272, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 3
    MultiCellSpriteMoveXY EFFECT_VM_ATTACKER, 5, 0, 0, 20, 0, 0
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_SE_PLAYER_1
    PaletteFade 2, 15, 0, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
