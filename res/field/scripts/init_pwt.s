#include "asm/field_script.inc"

    MapScript 2, SCRIPT_ID(PWT_Init_SetNpcPosition)
    MapScript 4, SCRIPT_ID(PWT_Init_SetPosition)
    MapScriptConditions PWT_MapScriptConditions
    MapScript 3, SCRIPT_ID(PWT_Init_Empty)
    MapScriptsEnd

PWT_MapScriptConditions:
    MapScriptCondition EVENT_WORK_PWT_CLAY_BUILDING_STATE, 2, SCRIPT_ID(PWT_Init_CherenColressScene)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
