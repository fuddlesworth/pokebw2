// Effect BATTLE_VIEW_EFFECT_PLAYER_SEND_OUT (0x234): member 3 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant PlayerSendOut

PlayerSendOut:
    MultiCellSpriteReset TRUE
    SetValue 3
    SetYield FALSE
    IfPokemonExists 0, FALSE, PlayerSendOut_00E0
    MultiCellSpriteScale 0, 0, 0, 0, 0, 0, 0
    MultiCellSpriteSetMode 0, 3
    MultiCellSpriteSetVanish 0, TRUE
    MultiCellSpriteSetValue 0, 1
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE, EFFECT_VM_CMP_EQ, TRUE, PlayerSendOut_00E0
    MultiCellSpriteMoveXY 0, 1, 0, 0x4000, 1, 0, 0
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS, EFFECT_VM_CMP_EQ, 1, PlayerSendOut_00E0
    SetValue 0

PlayerSendOut_00E0:
    IfPokemonExists 2, FALSE, PlayerSendOut_0172
    MultiCellSpriteScale 2, 0, 0, 0, 0, 0, 0
    MultiCellSpriteSetMode 2, 3
    MultiCellSpriteSetVanish 2, TRUE
    MultiCellSpriteSetValue 2, 1
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 2, EFFECT_VM_CMP_EQ, TRUE, PlayerSendOut_0172
    MultiCellSpriteMoveXY 2, 1, 0, 0x4000, 1, 0, 0
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 2, EFFECT_VM_CMP_EQ, 1, PlayerSendOut_0172
    SetValue 0

PlayerSendOut_0172:
    IfPokemonExists 4, FALSE, PlayerSendOut_0204
    MultiCellSpriteScale 4, 0, 0, 0, 0, 0, 0
    MultiCellSpriteSetMode 4, 3
    MultiCellSpriteSetVanish 4, TRUE
    MultiCellSpriteSetValue 4, 1
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 4, EFFECT_VM_CMP_EQ, TRUE, PlayerSendOut_0204
    MultiCellSpriteMoveXY 4, 1, 0, 0x4000, 1, 0, 0
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 4, EFFECT_VM_CMP_EQ, 1, PlayerSendOut_0204
    SetValue 0

PlayerSendOut_0204:
    IfPokemonExists 6, FALSE, PlayerSendOut_0296
    MultiCellSpriteScale 6, 0, 0, 0, 0, 0, 0
    MultiCellSpriteSetMode 6, 3
    MultiCellSpriteSetVanish 6, TRUE
    MultiCellSpriteSetValue 6, 1
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 6, EFFECT_VM_CMP_EQ, TRUE, PlayerSendOut_0296
    MultiCellSpriteMoveXY 6, 1, 0, 0x4000, 1, 0, 0
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 6, EFFECT_VM_CMP_EQ, 1, PlayerSendOut_0296
    SetValue 0

PlayerSendOut_0296:
    IfPokemonExists 8, FALSE, PlayerSendOut_02AE
    MultiCellSpritePlayAnim 8, 1

PlayerSendOut_02AE:
    IfPokemonExists 10, FALSE, PlayerSendOut_02C6
    MultiCellSpritePlayAnim 10, 1

PlayerSendOut_02C6:
    IfPokemonExists 12, FALSE, PlayerSendOut_02DE
    MultiCellSpritePlayAnim 12, 1

PlayerSendOut_02DE:
    WaitFrames 34
    PlaySE SEQ_SE_NAGERU, 5, EFFECT_VM_PAN_CENTER, 0, 0, 127, 0, 0, 0
    SetYield FALSE
    IfPokemonExists 0, FALSE, PlayerSendOut_0360
    SetBallSource 0
    ParticleLoad 48
    EmitterMoveFromOrtho 48, 0, 3, -0x2800, 0x1e66, 0xc000, 0, 0x2000, 0x1e000, 0x3000, 0x1000, 0x1000, 0x800

PlayerSendOut_0360:
    IfPokemonExists 2, FALSE, PlayerSendOut_03B0
    SetBallSource 2
    ParticleLoad 48
    EmitterMoveFromOrtho 48, 0, 3, -0x2800, 0x1e66, 0xc000, 2, 0x2000, 0x1e000, 0x3000, 0x1000, 0x1000, 0x800

PlayerSendOut_03B0:
    IfPokemonExists 4, FALSE, PlayerSendOut_044A
    SetBallSource 4
    ParticleLoad 48
    IfPokemonExists 12, TRUE, PlayerSendOut_0414
    EmitterMoveFromOrtho 48, 0, 3, -0x2800, 0x1e66, 0xc000, 4, 0x2000, 0x1e000, 0x3000, 0x1000, 0x1000, 0x800
    Jump PlayerSendOut_044A

PlayerSendOut_0414:
    EmitterMoveFromOrtho 48, 0, 3, 0x1000, 0x1ccd, 0xc000, 4, 0x2000, 0x1e000, 0x3000, 0x1000, 0x1000, 0x800

PlayerSendOut_044A:
    IfPokemonExists 6, FALSE, PlayerSendOut_049A
    SetBallSource 6
    ParticleLoad 48
    EmitterMoveFromOrtho 48, 0, 3, -0x2800, 0x1e66, 0xc000, 6, 0x2000, 0x1e000, 0x3000, 0x1000, 0x1000, 0x800

PlayerSendOut_049A:
    WaitFrames 30
    SetYield FALSE
    IfPokemonExists 8, FALSE, PlayerSendOut_04E4
    MultiCellSpritePaletteFade 8, 0, 16, 0, 0
    MultiCellSpriteAlpha 8, 1, 1, 16, 0, 0

PlayerSendOut_04E4:
    IfPokemonExists 10, FALSE, PlayerSendOut_0522
    MultiCellSpritePaletteFade 10, 0, 16, 0, 0
    MultiCellSpriteAlpha 10, 1, 1, 16, 0, 0

PlayerSendOut_0522:
    IfPokemonExists 12, FALSE, PlayerSendOut_0560
    MultiCellSpritePaletteFade 12, 0, 16, 0, 0
    MultiCellSpriteAlpha 12, 1, 1, 16, 0, 0

PlayerSendOut_0560:
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    IfPokemonExists 8, FALSE, PlayerSendOut_057A
    DeleteMultiCellSprite 8

PlayerSendOut_057A:
    IfPokemonExists 10, FALSE, PlayerSendOut_058E
    DeleteMultiCellSprite 10

PlayerSendOut_058E:
    IfPokemonExists 12, FALSE, PlayerSendOut_05A2
    DeleteMultiCellSprite 12

PlayerSendOut_05A2:
    IfPokemonExists 0, FALSE, PlayerSendOut_05BC
    SetBallSource 0
    ParticleDelete 48

PlayerSendOut_05BC:
    IfPokemonExists 2, FALSE, PlayerSendOut_05D6
    SetBallSource 2
    ParticleDelete 48

PlayerSendOut_05D6:
    IfPokemonExists 4, FALSE, PlayerSendOut_05F0
    SetBallSource 4
    ParticleDelete 48

PlayerSendOut_05F0:
    IfPokemonExists 6, FALSE, PlayerSendOut_060A
    SetBallSource 6
    ParticleDelete 48

PlayerSendOut_060A:
    SetYield FALSE
    PlaySE SEQ_SE_BOWA2, 5, EFFECT_VM_PAN_CENTER, 0, 0, 127, 0, 0, 0
    IfPokemonExists 0, FALSE, PlayerSendOut_06D6
    SetBallSource 0
    ParticleLoad 3
    EmitterAddAll 3, 0, 8, 0x4000, 0, 4096, 0x800, 0x1000, 0x800, 0x800
    MultiCellSpritePaletteFade 0, 16, 16, 0, 0x7fff
    MultiCellSpriteScale 0, 1, 0xb33, 0xb33, 32, 0, 0
    MultiCellSpriteSetMode 0, 4
    PlayCry 0, 0x80000000, 0, 0, 0, 0, 0

PlayerSendOut_06D6:
    IfPokemonExists 2, FALSE, PlayerSendOut_0776
    SetBallSource 2
    ParticleLoad 3
    EmitterAddAll 3, 2, 8, 0x4000, 0, 4096, 0x800, 0x1000, 0x800, 0x800
    MultiCellSpritePaletteFade 2, 16, 16, 0, 0x7fff
    MultiCellSpriteScale 2, 1, 0xb33, 0xb33, 32, 0, 0
    MultiCellSpriteSetMode 2, 4
    PlayCry 2, 0x80000000, 0, 0, 0, 0, 0

PlayerSendOut_0776:
    IfPokemonExists 4, FALSE, PlayerSendOut_0816
    SetBallSource 4
    ParticleLoad 3
    EmitterAddAll 3, 4, 8, 0x4000, 0, 4096, 0x800, 0x1000, 0x800, 0x800
    MultiCellSpritePaletteFade 4, 16, 16, 0, 0x7fff
    MultiCellSpriteScale 4, 1, 0xb33, 0xb33, 32, 0, 0
    MultiCellSpriteSetMode 4, 4
    PlayCry 4, 0x80000000, 0, 0, 0, 0, 0

PlayerSendOut_0816:
    IfPokemonExists 6, FALSE, PlayerSendOut_08B6
    SetBallSource 6
    ParticleLoad 3
    EmitterAddAll 3, 6, 8, 0x4000, 0, 4096, 0x800, 0x1000, 0x800, 0x800
    MultiCellSpritePaletteFade 6, 16, 16, 0, 0x7fff
    MultiCellSpriteScale 6, 1, 0xb33, 0xb33, 32, 0, 0
    MultiCellSpriteSetMode 6, 4
    PlayCry 6, 0x80000000, 0, 0, 0, 0, 0

PlayerSendOut_08B6:
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    SetYield FALSE
    IfPokemonExists 0, FALSE, PlayerSendOut_0934
    MultiCellSpritePaletteFade 0, 16, 0, 1, 0x7fff
    MultiCellSpriteScale 0, 1, 0x800, 0x800, 16, 0, 0
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE, EFFECT_VM_CMP_EQ, TRUE, PlayerSendOut_0934
    MultiCellSpriteMoveXY 0, 1, 0, -0x1000, 16, 0, 0

PlayerSendOut_0934:
    IfPokemonExists 2, FALSE, PlayerSendOut_09A6
    MultiCellSpritePaletteFade 2, 16, 0, 1, 0x7fff
    MultiCellSpriteScale 2, 1, 0x800, 0x800, 16, 0, 0
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 2, EFFECT_VM_CMP_EQ, TRUE, PlayerSendOut_09A6
    MultiCellSpriteMoveXY 2, 1, 0, -0x1000, 16, 0, 0

PlayerSendOut_09A6:
    IfPokemonExists 4, FALSE, PlayerSendOut_0A18
    MultiCellSpritePaletteFade 4, 16, 0, 1, 0x7fff
    MultiCellSpriteScale 4, 1, 0x800, 0x800, 16, 0, 0
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 4, EFFECT_VM_CMP_EQ, TRUE, PlayerSendOut_0A18
    MultiCellSpriteMoveXY 4, 1, 0, -0x1000, 16, 0, 0

PlayerSendOut_0A18:
    IfPokemonExists 6, FALSE, PlayerSendOut_0A8A
    MultiCellSpritePaletteFade 6, 16, 0, 1, 0x7fff
    MultiCellSpriteScale 6, 1, 0x800, 0x800, 16, 0, 0
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 6, EFFECT_VM_CMP_EQ, TRUE, PlayerSendOut_0A8A
    MultiCellSpriteMoveXY 6, 1, 0, -0x1000, 16, 0, 0

PlayerSendOut_0A8A:
    Wait EFFECT_VM_WAIT_ALL
    SetYield TRUE
    ParticleLoad 325
    SetYield FALSE
    IfPokemonExists 0, FALSE, PlayerSendOut_0B62
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE, EFFECT_VM_CMP_EQ, TRUE, PlayerSendOut_0B62
    MultiCellSpriteMoveXY 0, 1, 0, -0x3000, 10, 0, 0
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS, EFFECT_VM_CMP_EQ, 1, PlayerSendOut_0B62
    IfVarConst EFFECT_VM_VAR_WEIGHT, EFFECT_VM_CMP_LT, 1500, PlayerSendOut_0B38
    EmitterAdd 325, 2, 0, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    SetValue 2

PlayerSendOut_0B38:
    IfVarConst EFFECT_VM_VAR_WEIGHT, EFFECT_VM_CMP_LT, 500, PlayerSendOut_0B62
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_EQ, 2, PlayerSendOut_0B62
    SetValue 1

PlayerSendOut_0B62:
    IfPokemonExists 2, FALSE, PlayerSendOut_0C22
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 2, EFFECT_VM_CMP_EQ, TRUE, PlayerSendOut_0C22
    MultiCellSpriteMoveXY 2, 1, 0, -0x3000, 10, 0, 0
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 2, EFFECT_VM_CMP_EQ, 1, PlayerSendOut_0C22
    IfVarConst EFFECT_VM_VAR_WEIGHT + 2, EFFECT_VM_CMP_LT, 1500, PlayerSendOut_0BF8
    EmitterAdd 325, 2, 2, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    SetValue 2

PlayerSendOut_0BF8:
    IfVarConst EFFECT_VM_VAR_WEIGHT + 2, EFFECT_VM_CMP_LT, 500, PlayerSendOut_0C22
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_EQ, 2, PlayerSendOut_0C22
    SetValue 1

PlayerSendOut_0C22:
    IfPokemonExists 4, FALSE, PlayerSendOut_0CE2
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 4, EFFECT_VM_CMP_EQ, TRUE, PlayerSendOut_0CE2
    MultiCellSpriteMoveXY 4, 1, 0, -0x3000, 10, 0, 0
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 4, EFFECT_VM_CMP_EQ, 1, PlayerSendOut_0CE2
    IfVarConst EFFECT_VM_VAR_WEIGHT + 4, EFFECT_VM_CMP_LT, 1500, PlayerSendOut_0CB8
    EmitterAdd 325, 2, 4, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    SetValue 2

PlayerSendOut_0CB8:
    IfVarConst EFFECT_VM_VAR_WEIGHT + 4, EFFECT_VM_CMP_LT, 500, PlayerSendOut_0CE2
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_EQ, 2, PlayerSendOut_0CE2
    SetValue 1

PlayerSendOut_0CE2:
    IfPokemonExists 6, FALSE, PlayerSendOut_0DA2
    IfVarConst EFFECT_VM_VAR_NO_BOUNCE + 6, EFFECT_VM_CMP_EQ, TRUE, PlayerSendOut_0DA2
    MultiCellSpriteMoveXY 6, 1, 0, -0x3000, 10, 0, 0
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 6, EFFECT_VM_CMP_EQ, 1, PlayerSendOut_0DA2
    IfVarConst EFFECT_VM_VAR_WEIGHT + 6, EFFECT_VM_CMP_LT, 1500, PlayerSendOut_0D78
    EmitterAdd 325, 2, 6, 8, 0x1000, 0, 0, 0x1000, 0x1000, 0x1000, 0x1000
    SetValue 2

PlayerSendOut_0D78:
    IfVarConst EFFECT_VM_VAR_WEIGHT + 6, EFFECT_VM_CMP_LT, 500, PlayerSendOut_0DA2
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_EQ, 2, PlayerSendOut_0DA2
    SetValue 1

PlayerSendOut_0DA2:
    WaitFrames 10
    SetYield FALSE
    IfPokemonExists 0, FALSE, PlayerSendOut_0DE8
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS, EFFECT_VM_CMP_NE, 1, PlayerSendOut_0DE8
    MultiCellSpriteShake 0, 1, 0x7fff800, 0xffff000, 0x800, 24

PlayerSendOut_0DE8:
    IfPokemonExists 2, FALSE, PlayerSendOut_0E22
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 2, EFFECT_VM_CMP_NE, 1, PlayerSendOut_0E22
    MultiCellSpriteShake 2, 1, 0x7fff800, 0xffff000, 0x800, 24

PlayerSendOut_0E22:
    IfPokemonExists 4, FALSE, PlayerSendOut_0E5C
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 4, EFFECT_VM_CMP_NE, 1, PlayerSendOut_0E5C
    MultiCellSpriteShake 4, 1, 0x7fff800, 0xffff000, 0x800, 24

PlayerSendOut_0E5C:
    IfPokemonExists 6, FALSE, PlayerSendOut_0E96
    IfVarConst EFFECT_VM_VAR_STOP_CELL_FLAGS + 6, EFFECT_VM_CMP_NE, 1, PlayerSendOut_0E96
    MultiCellSpriteShake 6, 1, 0x7fff800, 0xffff000, 0x800, 24

PlayerSendOut_0E96:
    SetYield FALSE
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 2, PlayerSendOut_0ED4
    PlaySE SEQ_SE_TOUJOU_LARGE, 5, EFFECT_VM_PAN_CENTER, 0, 0, 127, 0, 0, 0

PlayerSendOut_0ED4:
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 1, PlayerSendOut_0F0C
    PlaySE SEQ_SE_TOUJOU_MID, 5, EFFECT_VM_PAN_CENTER, 0, 0, 127, 0, 0, 0

PlayerSendOut_0F0C:
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 0, PlayerSendOut_0F44
    PlaySE SEQ_SE_TOUJOU_SMALL, 5, EFFECT_VM_PAN_CENTER, 0, 0, 127, 0, 0, 0

PlayerSendOut_0F44:
    MultiCellSpriteCameraMode 0, 0
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 2, PlayerSendOut_1020
    CameraMove 2, 0, 0x1000, 0, 0, 0x1000, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, -0x1000, 0, 0, -0x1000, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, 0x1000, 0, 0, 0x1000, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, -0x1000, 0, 0, -0x1000, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA

PlayerSendOut_1020:
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 1, PlayerSendOut_10F2
    CameraMove 2, 0, 0x800, 0, 0, 0x800, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, -0x800, 0, 0, -0x800, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, 0x800, 0, 0, 0x800, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, -0x800, 0, 0, -0x800, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA

PlayerSendOut_10F2:
    IfVarConst EFFECT_VM_VAR_VALUE, EFFECT_VM_CMP_NE, 0, PlayerSendOut_116A
    CameraMove 2, 0, 0x400, 0, 0, 0x400, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    CameraMove 2, 0, -0x400, 0, 0, -0x400, 0, 2, 0, 0
    Wait EFFECT_VM_WAIT_CAMERA
    Wait EFFECT_VM_WAIT_CRY

PlayerSendOut_116A:
    SetYield FALSE
    IfPokemonExists 0, FALSE, PlayerSendOut_11E4
    IfVarConst EFFECT_VM_VAR_FAMOUS, EFFECT_VM_CMP_EQ, FALSE, PlayerSendOut_11A4
    Call BATTLE_VIEW_EFFECT_POKESTAR_FAME_SPARKLE, 0, 0
    Jump PlayerSendOut_11E4

PlayerSendOut_11A4:
    IfVarConst EFFECT_VM_VAR_RARE, EFFECT_VM_CMP_EQ, FALSE, PlayerSendOut_11C4
    Call BATTLE_VIEW_EFFECT_SHINY_SPARKLE, 0, 0

PlayerSendOut_11C4:
    IfVarConst EFFECT_VM_VAR_N_POKEMON, EFFECT_VM_CMP_EQ, FALSE, PlayerSendOut_11E4
    Call BATTLE_VIEW_EFFECT_N_POKEMON_SPARKLE, 0, 0

PlayerSendOut_11E4:
    MultiCellSpriteSetVanish 0, FALSE
    MultiCellSpriteSetValue 0, 0
    IfPokemonExists 2, FALSE, PlayerSendOut_126C
    IfVarConst EFFECT_VM_VAR_FAMOUS + 2, EFFECT_VM_CMP_EQ, FALSE, PlayerSendOut_122C
    Call BATTLE_VIEW_EFFECT_POKESTAR_FAME_SPARKLE, 2, 2
    Jump PlayerSendOut_126C

PlayerSendOut_122C:
    IfVarConst EFFECT_VM_VAR_RARE + 2, EFFECT_VM_CMP_EQ, FALSE, PlayerSendOut_124C
    Call BATTLE_VIEW_EFFECT_SHINY_SPARKLE, 2, 2

PlayerSendOut_124C:
    IfVarConst EFFECT_VM_VAR_N_POKEMON + 2, EFFECT_VM_CMP_EQ, FALSE, PlayerSendOut_126C
    Call BATTLE_VIEW_EFFECT_N_POKEMON_SPARKLE, 2, 2

PlayerSendOut_126C:
    MultiCellSpriteSetVanish 2, FALSE
    MultiCellSpriteSetValue 2, 0
    IfPokemonExists 4, FALSE, PlayerSendOut_12F4
    IfVarConst EFFECT_VM_VAR_FAMOUS + 4, EFFECT_VM_CMP_EQ, FALSE, PlayerSendOut_12B4
    Call BATTLE_VIEW_EFFECT_POKESTAR_FAME_SPARKLE, 4, 4
    Jump PlayerSendOut_12F4

PlayerSendOut_12B4:
    IfVarConst EFFECT_VM_VAR_RARE + 4, EFFECT_VM_CMP_EQ, FALSE, PlayerSendOut_12D4
    Call BATTLE_VIEW_EFFECT_SHINY_SPARKLE, 4, 4

PlayerSendOut_12D4:
    IfVarConst EFFECT_VM_VAR_N_POKEMON + 4, EFFECT_VM_CMP_EQ, FALSE, PlayerSendOut_12F4
    Call BATTLE_VIEW_EFFECT_N_POKEMON_SPARKLE, 4, 4

PlayerSendOut_12F4:
    MultiCellSpriteSetVanish 4, FALSE
    MultiCellSpriteSetValue 4, 0
    IfPokemonExists 6, FALSE, PlayerSendOut_137C
    IfVarConst EFFECT_VM_VAR_FAMOUS + 6, EFFECT_VM_CMP_EQ, FALSE, PlayerSendOut_133C
    Call BATTLE_VIEW_EFFECT_POKESTAR_FAME_SPARKLE, 6, 6
    Jump PlayerSendOut_137C

PlayerSendOut_133C:
    IfVarConst EFFECT_VM_VAR_RARE + 6, EFFECT_VM_CMP_EQ, FALSE, PlayerSendOut_135C
    Call BATTLE_VIEW_EFFECT_SHINY_SPARKLE, 6, 6

PlayerSendOut_135C:
    IfVarConst EFFECT_VM_VAR_N_POKEMON + 6, EFFECT_VM_CMP_EQ, FALSE, PlayerSendOut_137C
    Call BATTLE_VIEW_EFFECT_N_POKEMON_SPARKLE, 6, 6

PlayerSendOut_137C:
    MultiCellSpriteSetVanish 6, FALSE
    MultiCellSpriteSetValue 6, 0
    Wait EFFECT_VM_WAIT_PARTICLES
    Wait EFFECT_VM_WAIT_MULTI_CELL_SPRITE
    WaitFrames 5
    SetYield FALSE
    CameraMovePreset 1, 8, 10, 0, 8
    IfPokemonExists 0, FALSE, PlayerSendOut_1408
    MultiCellSpriteScale 0, 1, 0x1000, 0x1000, 10, 0, 0
    MultiCellSpriteMoveXY 0, 5, 0, 0, 0, 0, 0

PlayerSendOut_1408:
    IfPokemonExists 1, FALSE, PlayerSendOut_1452
    MultiCellSpriteScale 1, 1, 0x1000, 0x1000, 10, 0, 0
    MultiCellSpriteMoveXY 1, 5, 0, 0, 0, 0, 0

PlayerSendOut_1452:
    IfPokemonExists 2, FALSE, PlayerSendOut_149C
    MultiCellSpriteScale 2, 1, 0x1000, 0x1000, 10, 0, 0
    MultiCellSpriteMoveXY 2, 5, 0, 0, 0, 0, 0

PlayerSendOut_149C:
    IfPokemonExists 3, FALSE, PlayerSendOut_14E6
    MultiCellSpriteScale 3, 1, 0x1000, 0x1000, 10, 0, 0
    MultiCellSpriteMoveXY 3, 5, 0, 0, 0, 0, 0

PlayerSendOut_14E6:
    IfPokemonExists 4, FALSE, PlayerSendOut_1530
    MultiCellSpriteScale 4, 1, 0x1000, 0x1000, 10, 0, 0
    MultiCellSpriteMoveXY 4, 5, 0, 0, 0, 0, 0

PlayerSendOut_1530:
    IfPokemonExists 5, FALSE, PlayerSendOut_157A
    MultiCellSpriteScale 5, 1, 0x1000, 0x1000, 10, 0, 0
    MultiCellSpriteMoveXY 5, 5, 0, 0, 0, 0, 0

PlayerSendOut_157A:
    IfPokemonExists 6, FALSE, PlayerSendOut_15C4
    MultiCellSpriteScale 6, 1, 0x1000, 0x1000, 10, 0, 0
    MultiCellSpriteMoveXY 6, 5, 0, 0, 0, 0, 0

PlayerSendOut_15C4:
    IfPokemonExists 7, FALSE, PlayerSendOut_160E
    MultiCellSpriteScale 7, 1, 0x1000, 0x1000, 10, 0, 0
    MultiCellSpriteMoveXY 7, 5, 0, 0, 0, 0, 0

PlayerSendOut_160E:
    IfPokemonExists 9, FALSE, PlayerSendOut_1658
    MultiCellSpriteScale 9, 1, 0x1000, 0x1000, 10, 0, 0
    MultiCellSpriteMoveXY 9, 5, 0, 0, 0, 0, 0

PlayerSendOut_1658:
    IfPokemonExists 11, FALSE, PlayerSendOut_16A2
    MultiCellSpriteScale 11, 1, 0x1000, 0x1000, 10, 0, 0
    MultiCellSpriteMoveXY 11, 5, 0, 0, 0, 0, 0

PlayerSendOut_16A2:
    IfPokemonExists 13, FALSE, PlayerSendOut_16EC
    MultiCellSpriteScale 13, 1, 0x1000, 0x1000, 10, 0, 0
    MultiCellSpriteMoveXY 13, 5, 0, 0, 0, 0, 0

PlayerSendOut_16EC:
    Wait EFFECT_VM_WAIT_ALL
    End
