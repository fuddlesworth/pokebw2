#include "asm/field_script.inc"

    MapScript 2, SCRIPT_ID(CasteliaCity10_Init_Setup)
    MapScript 4, SCRIPT_ID(CasteliaCity10_Init_Load)
    MapScript 3, SCRIPT_ID(CasteliaCity10_Init_Enter)
    MapScriptConditions CasteliaCity10_MapScriptConditions
    MapScriptsEnd

CasteliaCity10_MapScriptConditions:
    MapScriptCondition EVENT_WORK_CASTELIA_CITY_10_ARRIVE_BY_SHIP_STATE, 1, SCRIPT_ID(CasteliaCity10_Init_ArriveByShip)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
