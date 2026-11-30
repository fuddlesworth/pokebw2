#include "asm/field_script.inc"

    MapScriptConditions GearStation_MapScriptConditions
    MapScriptsEnd

GearStation_MapScriptConditions:
    MapScriptCondition EVENT_WORK_GEAR_STATION_PLACE_NAME_STATE, 1, SCRIPT_ID(GearStation_Init_PlaceName)
    MapScriptConditionsEnd
