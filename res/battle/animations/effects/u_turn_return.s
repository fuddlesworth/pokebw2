// Effect BATTLE_VIEW_EFFECT_U_TURN_RETURN (0x283): member 82 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant UTurnReturn

UTurnReturn:
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W295_02, 1, EFFECT_VM_ATTACKER, 0, 0, 115, 0, 0, 0
    PlaySE SEQ_SE_W002_01, 2, EFFECT_VM_ATTACKER, 20, -800, 120, 0, 0, 0
    SetYield TRUE
    ParticleLoad 548
    EmitterAdd 548, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 10
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 3
    EmitterAdd 548, 1, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER_MIRRORED, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
