// Effect BATTLE_VIEW_EFFECT_WEATHER_DAMAGE (0x290): member 95 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant WeatherDamage

WeatherDamage:
    CameraMovePreset 1, 14, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    PlaySE SEQ_SE_KOUKA_M, 5, EFFECT_VM_ATTACKER, 0, 0, 127, 0, 0, 0
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 3
    WaitFrames 3
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 4
    WaitFrames 3
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 3
    WaitFrames 3
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 4
    WaitFrames 3
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 3
    WaitFrames 3
    MultiCellSpriteSetMode EFFECT_VM_ATTACKER, 4
    End
    .balign 4
