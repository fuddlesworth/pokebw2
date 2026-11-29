// MOVE_SKY_ATTACK's animation: member 143 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 2
    ScriptVariant SkyAttack
    ScriptVariant SkyAttack_Variant1

SkyAttack:
    PaletteFade 4, 0, 13, 0, 0
    CameraMovePreset 1, 9, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 13, 0, 0
    SetYield FALSE
    PlaySE SEQ_SE_W055_01, 1, EFFECT_VM_ATTACKER, 0, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_ATTACKER, 60, 0, 0, 0, 0, 0
    MoveSE 1, 0, 0, 0, 3000, 0, 60, 0, 0
    MoveSE 1, 0, 1, 120, 0, 0, 60, 0, 0
    SetYield TRUE
    ParticleLoad 312
    EmitterAdd 312, 0, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 13, 0, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 0, 13, 0, 0x7fff
    SetYield FALSE
    PlaySE SEQ_SE_DECIDE3, 1, EFFECT_VM_ATTACKER, 0, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_DECIDE3, 2, EFFECT_VM_ATTACKER, 30, 0, 60, 0, 0, 0
    SetYield FALSE
    Wait EFFECT_VM_WAIT_ALL
    MultiCellSpritePaletteFade EFFECT_VM_ATTACKER, 13, 0, 0, 0x7fff
    PaletteFade 4, 13, 0, 0, 0
    CameraMovePreset 1, 8, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End

SkyAttack_Variant1:
    CameraMovePreset 1, 15, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    LoadBg 159
    SetVanish 2, 0
    PaletteFade 4, 0, 16, 0, 0
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 3
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 3, 16, 0, 1, 0
    SetYield FALSE
    PlaySE SEQ_SE_W295_02, 1, EFFECT_VM_ATTACKER, 10, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_W319_02, 2, EFFECT_VM_PAN_CENTER, 10, 0, 120, 0, 0, 0
    PlaySE SEQ_SE_DUMMY5, 2, EFFECT_VM_PAN_CENTER, 80, 0, 0, 0, 0, 0
    MoveSE 2, 0, 1, 120, 0, 50, 30, 0, 0
    PanSE 2, 0, EFFECT_VM_ATTACKER, EFFECT_VM_DEFENDER, 5, 40, 0, 0
    SetYield TRUE
    SetYield FALSE
    PlaySE SEQ_SE_W306_01, 1, EFFECT_VM_DEFENDER, 45, -500, 70, 0, 0, 0
    PlaySE SEQ_SE_W011_01, 2, EFFECT_VM_DEFENDER, 45, 0, 127, 0, 0, 0
    SetYield TRUE
    ParticleLoad 313
    SetVanish 0, 1
    SetVanish 1, 1
    BgMove 4, 30, 0, 90, 0, 0
    EmitterAdd 313, 2, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 313, 4, EFFECT_VM_EMIT_ATTACKER, EFFECT_VM_EMIT_DEFENDER, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 313, 5, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    EmitterAdd 313, 1, EFFECT_VM_EMIT_ATTACKER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    WaitFrames 20
    CameraMovePreset 1, 11, 16, 0, 12
    WaitFrames 10
    EmitterAdd 313, 0, EFFECT_VM_EMIT_DEFENDER, 8, 0x2000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteCircle EFFECT_VM_DEFENDER, 2, 0, 0, 0x1000, 0x6000, 0, 0x4000, 0
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, 0x333, -0x333, 4, 2, 1
    PaletteFade 3, 0, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    SetVanish 0, 0
    SetVanish 1, 0
    PaletteFade 2, 16, 0, 0, 0
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 4
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    CameraMovePreset 1, 8, 16, 0, 12
    Wait EFFECT_VM_WAIT_ALL
    End
