#include "asm/field_script.inc"

    MapScriptConditions JoinAvenue2_MapScriptConditions
    MapScript 4, SCRIPT_ID(JoinAvenue2_Init_PlaceShops)
    MapScriptsEnd

JoinAvenue2_MapScriptConditions:
    MapScriptCondition EVENT_WORK_JOIN_AVENUE_2_SHOP_OWNER_THANKS_STATE, 1, SCRIPT_ID(JoinAvenue2_Init_ShopOwnerThanks)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
