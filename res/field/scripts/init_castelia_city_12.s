#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(CasteliaCity12_Init_Setup)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(CasteliaCity12_Init_PlaceActors)
    MapScriptConditions CasteliaCity12_MapScriptConditions
    MapScriptsEnd

CasteliaCity12_MapScriptConditions:
    MapScriptCondition EVENT_WORK_CASTELIA_CITY_12_IRIS_SEWERS_STATE, 1, SCRIPT_ID(CasteliaCity12_Init_IrisSewers)
    MapScriptConditionsEnd
