// Effect BATTLE_VIEW_EFFECT_IDLE_INTERRUPT (0x252): member 33 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant IdleInterrupt

IdleInterrupt:
    SetYield FALSE
    CameraMovePreset 1, 13, 16, 0, 0
    MultiCellSpriteScale EFFECT_VM_ALL, 1, 0x1000, 0x1000, 16, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    Gauge 1, 2
    End
