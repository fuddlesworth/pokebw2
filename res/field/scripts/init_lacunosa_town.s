#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(LacunosaTown_Init_DayPart)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(LacunosaTown_Init_PlaceNpcs)
    MapScriptConditions LacunosaTown_MapScriptConditions
    MapScriptsEnd

LacunosaTown_MapScriptConditions:
    MapScriptCondition EVENT_WORK_LACUNOSA_TOWN_JUNIPER_BIANCA_STATE, 2, SCRIPT_ID(LacunosaTown_Init_JuniperBiancaTalk)
    MapScriptConditionsEnd
