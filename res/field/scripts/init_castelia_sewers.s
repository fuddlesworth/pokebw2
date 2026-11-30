#include "asm/field_script.inc"

    MapScript 2, SCRIPT_ID(CasteliaSewers_Init_Setup)
    MapScript 4, SCRIPT_ID(CasteliaSewers_Init_Load)
    MapScriptConditions CasteliaSewers_MapScriptConditions
    MapScriptsEnd

CasteliaSewers_MapScriptConditions:
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
