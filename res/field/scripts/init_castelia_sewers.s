#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(CasteliaSewers_Init_Setup)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(CasteliaSewers_Init_Load)
    MapScriptConditions CasteliaSewers_MapScriptConditions
    MapScriptsEnd

CasteliaSewers_MapScriptConditions:
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
