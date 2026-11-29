// MOVE_MUD_BOMB's animation: member 426 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant MudBomb

MudBomb:
    CameraMovePreset 1, 20, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W051_01, 1, EFFECT_VM_DEFENDER, 0, 500, 80, 0, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 48, 0, 0
    PlaySE SEQ_SE_W255_BU, 2, EFFECT_VM_DEFENDER, 0, 0, 40, 0, 0, 0
    PanSE 2, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 48, 0, 0
    SetYield TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W121_01, 1, EFFECT_VM_DEFENDER, 60, 200, 127, 0, 0, 0
    PlaySE SEQ_SE_FLD_37, 2, EFFECT_VM_DEFENDER, 60, 0, 127, 0, 0, 0
    SetYield TRUE
    ParticleLoad 605
    EmitterMove 605, 0, 2, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0x36000, 0x4000, 0xe66, 0x1000, 0
    WaitFrames 36
    MultiCellSpriteSetValue EFFECT_VM_ALL, 1
    CameraMovePreset 1, 11, 16, 0, 8
    EmitterAdd 605, 1, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 605, 2, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0xb33, 0x1000
    EmitterAdd 605, 3, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    WaitFrames 20
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x333, -0x333, 2, 1, 1
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetValue EFFECT_VM_ALL, 0
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
