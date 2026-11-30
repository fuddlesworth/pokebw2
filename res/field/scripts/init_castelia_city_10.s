#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(CasteliaCity10_Init_Setup)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(CasteliaCity10_Init_Load)
    MapScript MAP_SCRIPT_ON_ZONE_NEW_LOAD, SCRIPT_ID(CasteliaCity10_Init_Enter)
    MapScriptConditions CasteliaCity10_MapScriptConditions
    MapScriptsEnd

CasteliaCity10_MapScriptConditions:
    MapScriptCondition EVENT_WORK_CASTELIA_CITY_10_ARRIVE_BY_SHIP_STATE, 1, SCRIPT_ID(CasteliaCity10_Init_ArriveByShip)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
