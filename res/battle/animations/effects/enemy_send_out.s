// Effect BATTLE_VIEW_EFFECT_ENEMY_SEND_OUT (0x239): member 8 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant EnemySendOut

EnemySendOut:
    SetYield FALSE
    SetValue 3
    IfPokemonExists 1, FALSE, EnemySendOut_00DA
    MultiCellSpriteScale 1, 0, 0, 0, 0, 0, 0
    MultiCellSpriteSetMode 1, 3
    MultiCellSpriteSetVanish 1, TRUE
    MultiCellSpriteSetValue 1, 1
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 1, EFFECT_VM_CMP_EQ, TRUE, EnemySendOut_00DA
    MultiCellSpriteMoveXY 1, 1, 0, 0x4000, 1, 0, 0
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 1, EFFECT_VM_CMP_EQ, 1, EnemySendOut_00DA
    SetValue 0

EnemySendOut_00DA:
    IfPokemonExists 3, FALSE, EnemySendOut_016C
    MultiCellSpriteScale 3, 0, 0, 0, 0, 0, 0
    MultiCellSpriteSetMode 3, 3
    MultiCellSpriteSetVanish 3, TRUE
    MultiCellSpriteSetValue 3, 1
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 3, EFFECT_VM_CMP_EQ, TRUE, EnemySendOut_016C
    MultiCellSpriteMoveXY 3, 1, 0, 0x4000, 1, 0, 0
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 3, EFFECT_VM_CMP_EQ, 1, EnemySendOut_016C
    SetValue 0

EnemySendOut_016C:
    IfPokemonExists 5, FALSE, EnemySendOut_01FE
    MultiCellSpriteScale 5, 0, 0, 0, 0, 0, 0
    MultiCellSpriteSetMode 5, 3
    MultiCellSpriteSetVanish 5, TRUE
    MultiCellSpriteSetValue 5, 1
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 5, EFFECT_VM_CMP_EQ, TRUE, EnemySendOut_01FE
    MultiCellSpriteMoveXY 5, 1, 0, 0x4000, 1, 0, 0
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 5, EFFECT_VM_CMP_EQ, 1, EnemySendOut_01FE
    SetValue 0

EnemySendOut_01FE:
    IfPokemonExists 7, FALSE, EnemySendOut_0290
    MultiCellSpriteScale 7, 0, 0, 0, 0, 0, 0
    MultiCellSpriteSetMode 7, 3
    MultiCellSpriteSetVanish 7, TRUE
    MultiCellSpriteSetValue 7, 1
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 7, EFFECT_VM_CMP_EQ, TRUE, EnemySendOut_0290
    MultiCellSpriteMoveXY 7, 1, 0, 0x4000, 1, 0, 0
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 7, EFFECT_VM_CMP_EQ, 1, EnemySendOut_0290
    SetValue 0

EnemySendOut_0290:
    WaitFrames 6
    PlaySE SEQ_SE_NAGERU, 5, EFFECT_VM_PAN_CENTER, 0, 0, 127, 0, 0, 0
    SetYield FALSE
    IfPokemonExists 1, FALSE, EnemySendOut_030A
    SetBallSource 1
    ParticleLoad 48
    EmitterAdd 48, 0, 1, 8, 0x4000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000

EnemySendOut_030A:
    IfPokemonExists 3, FALSE, EnemySendOut_0352
    SetBallSource 3
    ParticleLoad 48
    EmitterAdd 48, 0, 3, 8, 0x4000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000

EnemySendOut_0352:
    IfPokemonExists 5, FALSE, EnemySendOut_039A
    SetBallSource 5
    ParticleLoad 48
    EmitterAdd 48, 0, 5, 8, 0x4000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000

EnemySendOut_039A:
    IfPokemonExists 7, FALSE, EnemySendOut_03E2
    SetBallSource 7
    ParticleLoad 48
    EmitterAdd 48, 0, 7, 8, 0x4000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000

EnemySendOut_03E2:
    IfPokemonExists 9, FALSE, EnemySendOut_0446
    MultiCellSpriteScale 9, 1, 0xccd, 0xccd, 20, 0, 0
    MultiCellSpriteMoveXY 9, 1, -0x1000, 0x1000, 20, 0, 0
    MultiCellSpriteAlpha 9, 1, 2, 20, 0, 0

EnemySendOut_0446:
    IfPokemonExists 11, FALSE, EnemySendOut_04AA
    MultiCellSpriteScale 11, 1, 0xccd, 0xccd, 20, 0, 0
    MultiCellSpriteMoveXY 11, 1, -0x1000, 0x1000, 20, 0, 0
    MultiCellSpriteAlpha 11, 1, 2, 20, 0, 0

EnemySendOut_04AA:
    IfPokemonExists 13, FALSE, EnemySendOut_050E
    MultiCellSpriteScale 13, 1, 0xccd, 0xccd, 20, 0, 0
    MultiCellSpriteMoveXY 13, 1, -0x1000, 0x1000, 20, 0, 0
    MultiCellSpriteAlpha 13, 1, 2, 20, 0, 0

EnemySendOut_050E:
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    IfPokemonExists 9, FALSE, EnemySendOut_0528
    DeleteMultiCellSprite 9

EnemySendOut_0528:
    IfPokemonExists 11, FALSE, EnemySendOut_053C
    DeleteMultiCellSprite 11

EnemySendOut_053C:
    IfPokemonExists 13, FALSE, EnemySendOut_0550
    DeleteMultiCellSprite 13

EnemySendOut_0550:
    WaitFrames 5
    IfPokemonExists 1, FALSE, EnemySendOut_0570
    SetBallSource 1
    ParticleDelete 48

EnemySendOut_0570:
    IfPokemonExists 3, FALSE, EnemySendOut_058A
    SetBallSource 3
    ParticleDelete 48

EnemySendOut_058A:
    IfPokemonExists 5, FALSE, EnemySendOut_05A4
    SetBallSource 5
    ParticleDelete 48

EnemySendOut_05A4:
    IfPokemonExists 7, FALSE, EnemySendOut_05BE
    SetBallSource 7
    ParticleDelete 48

EnemySendOut_05BE:
    SetYield FALSE
    PlaySE SEQ_SE_BOWA2, 5, EFFECT_VM_PAN_CENTER, 0, 0, 127, 0, 0, 0
    IfPokemonExists 1, FALSE, EnemySendOut_068A
    SetBallSource 1
    ParticleLoad 3
    EmitterAddAll 3, 1, 8, 0x4000, 0, FALSE, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpritePaletteFade 1, 16, 16, 0, 0x7fff
    MultiCellSpriteScale 1, 1, 0x1333, 0x1333, 32, 0, 0
    MultiCellSpriteSetMode 1, 4
    PlayCry 1, 0x80000000, 0, 0, 0, 0, 0

EnemySendOut_068A:
    IfPokemonExists 3, FALSE, EnemySendOut_072A
    SetBallSource 3
    ParticleLoad 3
    EmitterAddAll 3, 3, 8, 0x4000, 0, FALSE, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpritePaletteFade 3, 16, 16, 0, 0x7fff
    MultiCellSpriteScale 3, 1, 0x1333, 0x1333, 32, 0, 0
    MultiCellSpriteSetMode 3, 4
    PlayCry 3, 0x80000000, 0, 0, 0, 0, 0

EnemySendOut_072A:
    IfPokemonExists 5, FALSE, EnemySendOut_07CA
    SetBallSource 5
    ParticleLoad 3
    EmitterAddAll 3, 5, 8, 0x4000, 0, FALSE, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpritePaletteFade 5, 16, 16, 0, 0x7fff
    MultiCellSpriteScale 5, 1, 0x1333, 0x1333, 32, 0, 0
    MultiCellSpriteSetMode 5, 4
    PlayCry 5, 0x80000000, 0, 0, 0, 0, 0

EnemySendOut_07CA:
    IfPokemonExists 7, FALSE, EnemySendOut_086A
    SetBallSource 7
    ParticleLoad 3
    EmitterAddAll 3, 7, 8, 0x4000, 0, FALSE, 0x1000, 0x1000, 0x1000, 0x1000
    MultiCellSpritePaletteFade 7, 16, 16, 0, 0x7fff
    MultiCellSpriteScale 7, 1, 0x1333, 0x1333, 32, 0, 0
    MultiCellSpriteSetMode 7, 4
    PlayCry 7, 0x80000000, 0, 0, 0, 0, 0

EnemySendOut_086A:
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    SetYield FALSE
    IfPokemonExists 1, FALSE, EnemySendOut_08E8
    MultiCellSpritePaletteFade 1, 16, 0, 1, 0x7fff
    MultiCellSpriteScale 1, 1, 0x1000, 0x1000, 16, 0, 0
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 1, EFFECT_VM_CMP_EQ, TRUE, EnemySendOut_08E8
    MultiCellSpriteMoveXY 1, 1, 0, -0x1000, 16, 0, 0

EnemySendOut_08E8:
    IfPokemonExists 3, FALSE, EnemySendOut_095A
    MultiCellSpritePaletteFade 3, 16, 0, 1, 0x7fff
    MultiCellSpriteScale 3, 1, 0x1000, 0x1000, 16, 0, 0
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 3, EFFECT_VM_CMP_EQ, TRUE, EnemySendOut_095A
    MultiCellSpriteMoveXY 3, 1, 0, -0x1000, 16, 0, 0

EnemySendOut_095A:
    IfPokemonExists 5, FALSE, EnemySendOut_09CC
    MultiCellSpritePaletteFade 5, 16, 0, 1, 0x7fff
    MultiCellSpriteScale 5, 1, 0x1000, 0x1000, 16, 0, 0
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 5, EFFECT_VM_CMP_EQ, TRUE, EnemySendOut_09CC
    MultiCellSpriteMoveXY 5, 1, 0, -0x1000, 16, 0, 0

EnemySendOut_09CC:
    IfPokemonExists 7, FALSE, EnemySendOut_0A3E
    MultiCellSpritePaletteFade 7, 16, 0, 1, 0x7fff
    MultiCellSpriteScale 7, 1, 0x1000, 0x1000, 16, 0, 0
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 7, EFFECT_VM_CMP_EQ, TRUE, EnemySendOut_0A3E
    MultiCellSpriteMoveXY 7, 1, 0, -0x1000, 16, 0, 0

EnemySendOut_0A3E:
    Wait EFFECT_VM_WAIT_ALL
    SetYield TRUE
    ParticleLoad 325
    SetYield FALSE
    IfPokemonExists 1, FALSE, EnemySendOut_0B16
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 1, EFFECT_VM_CMP_EQ, TRUE, EnemySendOut_0B16
    MultiCellSpriteMoveXY 1, 1, 0, -0x3000, 10, 0, 0
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 1, EFFECT_VM_CMP_EQ, 1, EnemySendOut_0B16
    IfVarConst EFFECT_VM_VAR_WEIGHT + 1, EFFECT_VM_CMP_LT, 1500, EnemySendOut_0AEC
    EmitterAdd 325, 2, 1, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    SetValue 2

EnemySendOut_0AEC:
    IfVarConst EFFECT_VM_VAR_WEIGHT + 1, EFFECT_VM_CMP_LT, 500, EnemySendOut_0B16
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_EQ, 2, EnemySendOut_0B16
    SetValue 1

EnemySendOut_0B16:
    IfPokemonExists 3, FALSE, EnemySendOut_0BD6
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 3, EFFECT_VM_CMP_EQ, TRUE, EnemySendOut_0BD6
    MultiCellSpriteMoveXY 3, 1, 0, -0x3000, 10, 0, 0
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 3, EFFECT_VM_CMP_EQ, 1, EnemySendOut_0BD6
    IfVarConst EFFECT_VM_VAR_WEIGHT + 3, EFFECT_VM_CMP_LT, 1500, EnemySendOut_0BAC
    EmitterAdd 325, 2, 3, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    SetValue 2

EnemySendOut_0BAC:
    IfVarConst EFFECT_VM_VAR_WEIGHT + 3, EFFECT_VM_CMP_LT, 500, EnemySendOut_0BD6
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_EQ, 2, EnemySendOut_0BD6
    SetValue 1

EnemySendOut_0BD6:
    IfPokemonExists 5, FALSE, EnemySendOut_0C96
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 5, EFFECT_VM_CMP_EQ, TRUE, EnemySendOut_0C96
    MultiCellSpriteMoveXY 5, 1, 0, -0x3000, 10, 0, 0
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 5, EFFECT_VM_CMP_EQ, 1, EnemySendOut_0C96
    IfVarConst EFFECT_VM_VAR_WEIGHT + 5, EFFECT_VM_CMP_LT, 1500, EnemySendOut_0C6C
    EmitterAdd 325, 2, 5, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    SetValue 2

EnemySendOut_0C6C:
    IfVarConst EFFECT_VM_VAR_WEIGHT + 5, EFFECT_VM_CMP_LT, 500, EnemySendOut_0C96
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_EQ, 2, EnemySendOut_0C96
    SetValue 1

EnemySendOut_0C96:
    IfPokemonExists 7, FALSE, EnemySendOut_0D56
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 7, EFFECT_VM_CMP_EQ, TRUE, EnemySendOut_0D56
    MultiCellSpriteMoveXY 7, 1, 0, -0x3000, 10, 0, 0
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 7, EFFECT_VM_CMP_EQ, 1, EnemySendOut_0D56
    IfVarConst EFFECT_VM_VAR_WEIGHT + 7, EFFECT_VM_CMP_LT, 1500, EnemySendOut_0D2C
    EmitterAdd 325, 2, 7, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    SetValue 2

EnemySendOut_0D2C:
    IfVarConst EFFECT_VM_VAR_WEIGHT + 7, EFFECT_VM_CMP_LT, 500, EnemySendOut_0D56
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_EQ, 2, EnemySendOut_0D56
    SetValue 1

EnemySendOut_0D56:
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    SetYield FALSE
    IfPokemonExists 1, FALSE, EnemySendOut_0D9C
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 1, EFFECT_VM_CMP_NE, 1, EnemySendOut_0D9C
    MultiCellSpriteShake 1, 1, 0x7fff800, 0xffff000, 0x800, 24

EnemySendOut_0D9C:
    IfPokemonExists 3, FALSE, EnemySendOut_0DD6
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 3, EFFECT_VM_CMP_NE, 1, EnemySendOut_0DD6
    MultiCellSpriteShake 3, 1, 0x7fff800, 0xffff000, 0x800, 24

EnemySendOut_0DD6:
    IfPokemonExists 5, FALSE, EnemySendOut_0E10
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 5, EFFECT_VM_CMP_NE, 1, EnemySendOut_0E10
    MultiCellSpriteShake 5, 1, 0x7fff800, 0xffff000, 0x800, 24

EnemySendOut_0E10:
    IfPokemonExists 7, FALSE, EnemySendOut_0E4A
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 7, EFFECT_VM_CMP_NE, 1, EnemySendOut_0E4A
    MultiCellSpriteShake 7, 1, 0x7fff800, 0xffff000, 0x800, 32

EnemySendOut_0E4A:
    SetYield FALSE
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 2, EnemySendOut_0E88
    PlaySE SEQ_SE_TOUJOU_LARGE, 5, EFFECT_VM_PAN_CENTER, 0, 0, 127, 0, 0, 0

EnemySendOut_0E88:
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 1, EnemySendOut_0EC0
    PlaySE SEQ_SE_TOUJOU_MID, 5, EFFECT_VM_PAN_CENTER, 0, 0, 127, 0, 0, 0

EnemySendOut_0EC0:
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 0, EnemySendOut_0EF8
    PlaySE SEQ_SE_TOUJOU_SMALL, 5, EFFECT_VM_PAN_CENTER, 0, 0, 127, 0, 0, 0

EnemySendOut_0EF8:
    MultiCellSpriteCameraMode 0, 0
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 2, EnemySendOut_0FD4
    CameraMove 2, 0, 0x1000, 0, 0, 0x1000, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, -0x1000, 0, 0, -0x1000, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, 0x1000, 0, 0, 0x1000, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, -0x1000, 0, 0, -0x1000, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA

EnemySendOut_0FD4:
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 1, EnemySendOut_10A6
    CameraMove 2, 0, 0x800, 0, 0, 0x800, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, -0x800, 0, 0, -0x800, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, 0x800, 0, 0, 0x800, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, -0x800, 0, 0, -0x800, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA

EnemySendOut_10A6:
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 0, EnemySendOut_111E
    CameraMove 2, 0, 0x400, 0, 0, 0x400, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, -0x400, 0, 0, -0x400, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    Wait EFFECT_VM_WAIT_CRY

EnemySendOut_111E:
    SetYield FALSE
    IfPokemonExists 1, FALSE, EnemySendOut_1198
    IfVarConst EFFECT_VM_VAR_FAMOUS + 1, EFFECT_VM_CMP_EQ, FALSE, EnemySendOut_1158
    Call BATTLE_VIEW_EFFECT_POKESTAR_FAME_SPARKLE, 1, 1
    Jump EnemySendOut_1198

EnemySendOut_1158:
    IfVarConst EFFECT_VM_VAR_RARE + 1, EFFECT_VM_CMP_EQ, FALSE, EnemySendOut_1178
    Call BATTLE_VIEW_EFFECT_SHINY_SPARKLE, 1, 1

EnemySendOut_1178:
    IfVarConst EFFECT_VM_VAR_N_POKEMON + 1, EFFECT_VM_CMP_EQ, FALSE, EnemySendOut_1198
    Call BATTLE_VIEW_EFFECT_N_POKEMON_SPARKLE, 1, 1

EnemySendOut_1198:
    MultiCellSpriteSetVanish 1, FALSE
    MultiCellSpriteSetValue 1, 0
    IfPokemonExists 3, FALSE, EnemySendOut_1220
    IfVarConst EFFECT_VM_VAR_FAMOUS + 3, EFFECT_VM_CMP_EQ, FALSE, EnemySendOut_11E0
    Call BATTLE_VIEW_EFFECT_POKESTAR_FAME_SPARKLE, 3, 3
    Jump EnemySendOut_1220

EnemySendOut_11E0:
    IfVarConst EFFECT_VM_VAR_RARE + 3, EFFECT_VM_CMP_EQ, FALSE, EnemySendOut_1200
    Call BATTLE_VIEW_EFFECT_SHINY_SPARKLE, 3, 3

EnemySendOut_1200:
    IfVarConst EFFECT_VM_VAR_N_POKEMON + 3, EFFECT_VM_CMP_EQ, FALSE, EnemySendOut_1220
    Call BATTLE_VIEW_EFFECT_N_POKEMON_SPARKLE, 3, 3

EnemySendOut_1220:
    MultiCellSpriteSetVanish 3, FALSE
    MultiCellSpriteSetValue 3, 0
    IfPokemonExists 5, FALSE, EnemySendOut_12A8
    IfVarConst EFFECT_VM_VAR_FAMOUS + 5, EFFECT_VM_CMP_EQ, FALSE, EnemySendOut_1268
    Call BATTLE_VIEW_EFFECT_POKESTAR_FAME_SPARKLE, 5, 5
    Jump EnemySendOut_12A8

EnemySendOut_1268:
    IfVarConst EFFECT_VM_VAR_RARE + 5, EFFECT_VM_CMP_EQ, FALSE, EnemySendOut_1288
    Call BATTLE_VIEW_EFFECT_SHINY_SPARKLE, 5, 5

EnemySendOut_1288:
    IfVarConst EFFECT_VM_VAR_N_POKEMON + 5, EFFECT_VM_CMP_EQ, FALSE, EnemySendOut_12A8
    Call BATTLE_VIEW_EFFECT_N_POKEMON_SPARKLE, 5, 5

EnemySendOut_12A8:
    MultiCellSpriteSetVanish 5, FALSE
    MultiCellSpriteSetValue 5, 0
    IfPokemonExists 7, FALSE, EnemySendOut_1330
    IfVarConst EFFECT_VM_VAR_FAMOUS + 7, EFFECT_VM_CMP_EQ, FALSE, EnemySendOut_12F0
    Call BATTLE_VIEW_EFFECT_POKESTAR_FAME_SPARKLE, 7, 7
    Jump EnemySendOut_1330

EnemySendOut_12F0:
    IfVarConst EFFECT_VM_VAR_RARE + 7, EFFECT_VM_CMP_EQ, FALSE, EnemySendOut_1310
    Call BATTLE_VIEW_EFFECT_SHINY_SPARKLE, 7, 7

EnemySendOut_1310:
    IfVarConst EFFECT_VM_VAR_N_POKEMON + 7, EFFECT_VM_CMP_EQ, FALSE, EnemySendOut_1330
    Call BATTLE_VIEW_EFFECT_N_POKEMON_SPARKLE, 7, 7

EnemySendOut_1330:
    MultiCellSpriteSetVanish 7, FALSE
    MultiCellSpriteSetValue 7, 0
    Wait EFFECT_VM_WAIT_ALL
    IfPokemonExists 1, FALSE, EnemySendOut_1376
    MultiCellSpriteMoveXY 1, 5, 0, 0, 0, 0, 0

EnemySendOut_1376:
    IfPokemonExists 3, FALSE, EnemySendOut_13A2
    MultiCellSpriteMoveXY 3, 5, 0, 0, 0, 0, 0

EnemySendOut_13A2:
    IfPokemonExists 5, FALSE, EnemySendOut_13CE
    MultiCellSpriteMoveXY 5, 5, 0, 0, 0, 0, 0

EnemySendOut_13CE:
    IfPokemonExists 7, FALSE, EnemySendOut_13FA
    MultiCellSpriteMoveXY 7, 5, 0, 0, 0, 0, 0

EnemySendOut_13FA:
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
