#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(GiantChasm6_Init_Version)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(GiantChasm6_Init_SetPosition)
    MapScriptConditions GiantChasm6_MapScriptConditions
    MapScriptsEnd

GiantChasm6_MapScriptConditions:
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
