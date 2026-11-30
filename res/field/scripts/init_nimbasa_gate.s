#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(NimbasaGate_Init_Setup)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(NimbasaGate_Init_PlaceNpcs)
    MapScriptConditions NimbasaGate_MapScriptConditions
    MapScriptsEnd

NimbasaGate_MapScriptConditions:
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
