#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(PWT_Init_SetNpcPosition)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(PWT_Init_SetPosition)
    MapScriptConditions PWT_MapScriptConditions
    MapScript MAP_SCRIPT_ON_ZONE_NEW_LOAD, SCRIPT_ID(PWT_Init_Empty)
    MapScriptsEnd

PWT_MapScriptConditions:
    MapScriptCondition EVENT_WORK_PWT_CLAY_BUILDING_STATE, 2, SCRIPT_ID(PWT_Init_CherenColressScene)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
