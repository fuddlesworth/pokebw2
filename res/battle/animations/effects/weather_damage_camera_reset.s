// Effect BATTLE_VIEW_EFFECT_WEATHER_DAMAGE_CAMERA_RESET (0x255): member 36 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant WeatherDamageCameraReset

WeatherDamageCameraReset:
    SetYield FALSE
    CameraMovePreset 1, 17, 24, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
