#include "asm/field_script.inc"

    MapScript 2, SCRIPT_ID(NimbasaGate_Init_Setup)
    MapScript 4, SCRIPT_ID(NimbasaGate_Init_PlaceNpcs)
    MapScriptConditions NimbasaGate_MapScriptConditions
    MapScriptsEnd

NimbasaGate_MapScriptConditions:
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
