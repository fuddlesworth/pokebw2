// MOVE_HURRICANE's animation: member 542 of a/0/6/5

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant Hurricane

Hurricane:
    LoadBg 159
    SetVanish 2, 0
    PaletteFade 4, 0, 16, 1, 0
    Wait EFFECT_VM_WAIT_ALL
    CameraMovePreset 1, 11, 16, 0, 8
    SetYield FALSE
    PlaySE SEQ_SE_W542_BOUFU, 1, EFFECT_VM_DEFENDER, 0, 0, 127, 70, 20, 0
    PlaySE SEQ_SE_DUMMY5, 1, EFFECT_VM_DEFENDER, 250, 0, 0, 100, 20, 0
    MoveSE 1, 0, 1, 127, 0, 150, 40, 0, 0
    PlaySE SEQ_SE_W239_01, 2, EFFECT_VM_DEFENDER, 0, 0, 0, 0, 0, 0
    MoveSE 2, 0, 1, 0, 127, 0, 50, 0, 0
    MoveSE 2, 0, 1, 127, 0, 100, 100, 0, 0
    SetYield TRUE
    SetVanish 0, 1
    SetVanish 1, 1
    PaletteFade 3, 16, 0, 1, 0
    BgMove 4, 24, 0, 230, 0, 0
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 1
    MultiCellSpriteSetValue EFFECT_VM_DEFENDER, 1
    ParticleLoad 711
    OrbitEmitters 711, 2, 2, 0x2000, 0x2000, -0x1000, 120, 0, 1, 0
    OrbitEmitters 711, 4, 2, 0x2000, 0x2000, -0x1000, 120, 0, 1, 0
    OrbitEmitters 711, 1, 2, 0x2000, 0x2000, -0x1000, 120, 0, 1, 0
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, TRUE
    MultiCellSpriteMoveXY EFFECT_VM_DEFENDER, 2, 0x2000, 0, 6, 0, 13
    MultiCellSpriteScale EFFECT_VM_DEFENDER, 2, -0x4cd, 0x4cd, 4, 2, 6
    WaitFrames 20
    OrbitEmitters 711, 2, 2, 0x2000, 0x2000, -0x1000, 120, 0, 1, 0
    OrbitEmitters 711, 4, 2, 0x2000, 0x2000, -0x1000, 120, 0, 1, 0
    OrbitEmitters 711, 1, 2, 0x2000, 0x2000, -0x1000, 120, 0, 1, 0
    WaitFrames 20
    OrbitEmitters 711, 2, 2, 0x2000, 0x2000, -0x1000, 120, 0, 1, 0
    OrbitEmitters 711, 4, 2, 0x2000, 0x2000, -0x1000, 120, 0, 1, 0
    OrbitEmitters 711, 1, 2, 0x2000, 0x2000, -0x1000, 120, 0, 1, 0
    WaitFrames 20
    OrbitEmitters 711, 2, 2, 0x2000, 0x2000, -0x1000, 120, 0, 1, 0
    OrbitEmitters 711, 4, 2, 0x2000, 0x2000, -0x1000, 120, 0, 1, 0
    OrbitEmitters 711, 1, 2, 0x2000, 0x2000, -0x1000, 120, 0, 1, 0
    WaitFrames 20
    Wait EFFECT_VM_WAIT_PARTICLES
    PaletteFade 4, 0, 16, 1, 0
    Wait EFFECT_VM_WAIT_ALL
    SetVanish 0, 0
    SetVanish 1, 0
    Wait EFFECT_VM_WAIT_ALL
    PaletteFade 4, 16, 0, 1, 0
    MultiCellSpriteSetVanish EFFECT_VM_DEFENDER, FALSE
    MultiCellSpriteSetValue EFFECT_VM_ATTACKER, 0
    MultiCellSpriteSetValue EFFECT_VM_DEFENDER, 0
    CameraMovePreset 1, 8, 16, 0, 8
    Wait EFFECT_VM_WAIT_ALL
    End
