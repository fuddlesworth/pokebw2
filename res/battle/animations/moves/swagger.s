// MOVE_SWAGGER's animation: member 207 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Swagger

Swagger:
    CameraMovePreset 1, 20, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W051_01, 1, EFFECT_VM_ATTACKER, 0, 0, 120, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, 0x666, 0x666, 10, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 11, 16, 0, 12
    SetYield FALSE
    PlaySE SEQ_SE_W018_02, 1, EFFECT_VM_DEFENDER, 0, -300, 120, 0, 0, 0
    PlaySE SEQ_SE_W018_02, 2, EFFECT_VM_DEFENDER, 30, -300, 120, 0, 0, 0
    PlaySE SEQ_SE_W099_01, 3, EFFECT_VM_DEFENDER, 0, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 3, EFFECT_VM_DEFENDER, 80, 0, 0, 0, 0, 0
    MoveSE 3, 0, 0, 0, 2000, 0, 80, 0, 0
    SetYield TRUE
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    ParticleLoad 377
    EmitterAdd 377, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x333, 0, 1, 2, 6
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 12, 1, 0x1f
    WaitFrames 30
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 12, 0, 1, 0x1f
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    CameraMovePreset 1, 8, 16, 0, 12
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
