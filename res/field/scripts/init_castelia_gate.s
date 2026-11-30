#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(CasteliaGate_Init_Setup)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(CasteliaGate_Init_Load)
    MapScriptConditions CasteliaGate_MapScriptConditions
    MapScript MAP_SCRIPT_ON_ZONE_NEW_LOAD, SCRIPT_ID(CasteliaGate_Init_Enter)
    MapScriptsEnd

CasteliaGate_MapScriptConditions:
    MapScriptConditionsEnd
