#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(ReversalMountain_Init_SetRivalValue)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(ReversalMountain_Init_Empty)
    MapScriptConditions ReversalMountain_MapScriptConditions
    MapScript MAP_SCRIPT_ON_ZONE_NEW_LOAD, SCRIPT_ID(ReversalMountain_Init_EmptySecond)
    MapScriptsEnd

ReversalMountain_MapScriptConditions:
    MapScriptConditionsEnd
