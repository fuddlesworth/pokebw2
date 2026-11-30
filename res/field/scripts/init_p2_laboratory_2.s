#include "asm/field_script.inc"

    MapScriptConditions P2Laboratory2_MapScriptConditions
    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(P2Laboratory2_Init_ResetFlags)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(P2Laboratory2_Init_SetPosition)
    MapScriptsEnd

P2Laboratory2_MapScriptConditions:
    MapScriptCondition EVENT_WORK_P2_LABORATORY_BATTLE_SCIENTIST_STATE, 1, SCRIPT_ID(P2Laboratory2_Init_BattleScientist)
    MapScriptConditionsEnd
