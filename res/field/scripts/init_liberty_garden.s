#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(LibertyGarden_Init_VictiniCheck)
    MapScriptConditions LibertyGarden_MapScriptConditions
    MapScriptsEnd

LibertyGarden_MapScriptConditions:
    MapScriptCondition EVENT_WORK_LIBERTY_GARDEN_JUNIPER_VICTINI_STATE, 1, SCRIPT_ID(LibertyGarden_Init_JuniperVictiniPokedex)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
