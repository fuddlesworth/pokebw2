#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(DriftveilCity_Init_SetFlags)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(DriftveilCity_Init_SetPosition)
    MapScriptConditions DriftveilCity_MapScriptConditions
    MapScriptsEnd

DriftveilCity_MapScriptConditions:
    MapScriptCondition EVENT_WORK_DRIFTVEIL_CITY_TEAM_PLASMA_ARRIVAL_STATE, 4, SCRIPT_ID(DriftveilCity_Init_ClayScene)
    MapScriptConditionsEnd
