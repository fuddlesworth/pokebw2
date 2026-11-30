#include "asm/field_script.inc"

    MapScriptConditions CasteliaCity_MapScriptConditions
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(CasteliaCity_Init_Load)
    MapScriptsEnd

CasteliaCity_MapScriptConditions:
    MapScriptCondition EVENT_WORK_CASTELIA_CITY_WELCOME_STATE, 1, SCRIPT_ID(CasteliaCity_Init_WelcomeToCastelia)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
