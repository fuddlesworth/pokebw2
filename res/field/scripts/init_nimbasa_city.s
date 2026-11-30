#include "asm/field_script.inc"

    MapScript 2, SCRIPT_ID(NimbasaCity_Init_Setup)
    MapScript 4, SCRIPT_ID(NimbasaCity_Init_PlaceNpcs)
    MapScriptConditions NimbasaCity_MapScriptConditions
    MapScriptsEnd

NimbasaCity_MapScriptConditions:
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
