#include "asm/field_script.inc"

    MapScript 4, SCRIPT_ID(PlasmaFrigate4_Init_SetPosition)
    MapScript 3, SCRIPT_ID(PlasmaFrigate4_Init_EmptySecond)
    MapScript 2, SCRIPT_ID(PlasmaFrigate4_Init_Empty)
    MapScriptConditions PlasmaFrigate4_MapScriptConditions
    MapScriptsEnd

PlasmaFrigate4_MapScriptConditions:
    MapScriptCondition EVENT_WORK_PLASMA_FRIGATE_4_COLRESS_BATTLE_STATE, 1, SCRIPT_ID(PlasmaFrigate4_Init_ColressBattle)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
