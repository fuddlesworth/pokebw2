// MOVE_FAKE_TEARS's animation: member 313 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant FakeTears

FakeTears:
    CameraMovePreset 1, 9, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, TRUE
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W310_02, 1, EFFECT_VM_ATTACKER, 0, 100, 120, 0, 0, 0
    PlaySE SEQ_SE_W310_02, 2, EFFECT_VM_ATTACKER, 25, 100, 120, 0, 0, 0
    PlaySE SEQ_SE_W310_02, 2, EFFECT_VM_ATTACKER, 50, 100, 120, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteRotate EFFECT_VM_ATTACKER, 3, 0xaaaa00, 3, 1, 3
    ParticleLoad 488
    EmitterAdd 488, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 488, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 8, 16, 0, 8
    MultiCellSpriteSetVanish EFFECT_VM_ATTACKER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
