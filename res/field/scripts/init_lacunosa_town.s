#include "asm/field_script.inc"

    MapScript 2, SCRIPT_ID(LacunosaTown_Init_DayPart)
    MapScript 4, SCRIPT_ID(LacunosaTown_Init_PlaceNpcs)
    MapScriptConditions LacunosaTown_MapScriptConditions
    MapScriptsEnd

LacunosaTown_MapScriptConditions:
    MapScriptCondition EVENT_WORK_LACUNOSA_TOWN_JUNIPER_BIANCA_STATE, 2, SCRIPT_ID(LacunosaTown_Init_JuniperBiancaTalk)
    MapScriptConditionsEnd
