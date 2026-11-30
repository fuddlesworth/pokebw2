// Effect BATTLE_VIEW_EFFECT_BAG_ITEM_USE_OFF_FIELD (0x292): member 97 of a/0/6/6

#include "asm/btlv_effvm.inc"

    ScriptHeader 1
    ScriptVariant BagItemUseOffField

BagItemUseOffField:
    PlaySE SEQ_SE_RECOVERY, 5, EFFECT_VM_PAN_CENTER, 0, 0, 127, 0, 0, 0
    Wait EFFECT_VM_WAIT_SE
    End
    .balign 4
