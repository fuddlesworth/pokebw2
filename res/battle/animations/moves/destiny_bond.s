// MOVE_DESTINY_BOND's animation: member 194 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant DestinyBond

DestinyBond:
    CameraMove 2, 0x3000, 0, 0x5000, 0, 0, 0, 32, 0, 28
    PaletteFade 4, 0, 16, 2, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W124_01, 1, EFFECT_VM_ATTACKER, 0, -800, 115, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 80, -800, 0, 0, 0, 0
    MoveSE 1, 0, 1, 115, 0, 40, 40, 0, 0
    PanSE 1, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 0, 50, 0, 0
    SetYield TRUE
    ParticleLoad 364
    EmitterMove 364, 0, 1, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0x32000, 0, 0x1000, 0x1000, 0
    WaitFrames 20
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W123_01, 0, EFFECT_VM_DEFENDER, 0, 0, 40, 0, 0, 0
    PlaySE SEQ_SE_W194_01, 2, EFFECT_VM_DEFENDER, 0, 500, 120, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 2, EFFECT_VM_DEFENDER, 80, 0, 0, 0, 0, 0
    MoveSE 2, 0, 1, 120, 0, 60, 20, 0, 0
    MoveSE 2, 0, 0, 0, 1000, 0, 80, 0, 0
    SetYield TRUE
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 10, 2, 0x7bde
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 0, 10, 2, 0x7bde
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 10, 0, 2, 0x7bde
    MultiCellSpritePaletteFade EFFECT_VM_DEFENDER, 10, 0, 2, 0x7bde
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    PaletteFade 4, 16, 0, 2, 0
    CameraMovePreset 1, 8, 16, 0, 12
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
