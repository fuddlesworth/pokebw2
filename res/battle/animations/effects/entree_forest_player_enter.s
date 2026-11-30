// Effect BATTLE_VIEW_EFFECT_ENTREE_FOREST_PLAYER_ENTER (0x23e): member 13 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant EntreeForestPlayerEnter

EntreeForestPlayerEnter:
    MultiCellSpriteCameraMode 0, 0
    SetYield FALSE
    LoadVar EFFECT_VM_VAR_TRAINER_TYPE
    SetTrainer -1, 8, 0xfffc0000, 0xe8000, 0
    TrainerMove 8, 1, 0x68000, -0x50000, 0, 32, 0, 0
    Wait EFFECT_VM_WAIT_ALL
    End
    .balign 4
