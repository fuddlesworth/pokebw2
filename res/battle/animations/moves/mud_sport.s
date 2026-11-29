// MOVE_MUD_SPORT's animation: member 300 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant MudSport

MudSport:
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W300_BESYO, 1, EFFECT_VM_ATTACKER, 0, -700, 80, 0, 0, 0
    PlaySE SEQ_SE_W123_02, 2, EFFECT_VM_ATTACKER, 0, 200, 30, 0, 0, 0
    PlaySE SEQ_SE_W300_BESYO, 1, EFFECT_VM_ATTACKER, 30, -1000, 80, 0, 0, 0
    PlaySE SEQ_SE_W123_02, 2, EFFECT_VM_ATTACKER, 30, -200, 30, 0, 0, 0
    PlaySE SEQ_SE_W123_02, 1, EFFECT_VM_ATTACKER, 50, -200, 70, 0, 0, 0
    SetYield TRUE
    MultiCellSpriteScale EFFECT_VM_ATTACKER, 2, -0x4cd, 0x4cd, 4, 2, 3
    ParticleLoad 470
    EmitterAddOrtho 470, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0, 0, 0x800, 0x1000, 0x800, 0x1000
    EmitterAddOrtho 470, 2, EFFECT_VM_EMIT_ATTACKER, 8, 0, 0, 0, 0x800, 0x1000, 0x800, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 14, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetYield FALSE
    PlaySE SEQ_SE_W300_PITYA, 2, EFFECT_VM_DEFENDER, 5, -300, 127, 0, 0, 0
    PlaySE SEQ_SE_W123_02, 1, EFFECT_VM_DEFENDER, 0, 0, 50, 0, 0, 0
    PlaySE SEQ_SE_W300_PITYA, 2, EFFECT_VM_DEFENDER, 15, 0, 127, 0, 0, 0
    MoveSE 1, 0, 1, 127, 0, 25, 10, 0, 0
    MoveSE 2, 0, 1, 127, 0, 25, 10, 0, 0
    SetYield TRUE
    EmitterAddOrtho 470, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0, 0, 0, 0x800, 0x1000, 0x800, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 1, 0x10cd, 0xe66, 2, 0, 1
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 1, 0x1000, 0x1000, 2, 0, 1
    CameraMovePreset 1, 17, 24, 0, 0
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    Wait EFFECT_VM_WAIT_ALL
    End
