#include "asm/field_script.inc"

    MapScript 4, SCRIPT_ID(BattleSubway_Init_Load)
    MapScriptConditions BattleSubway_MapScriptConditions
    MapScriptsEnd

BattleSubway_MapScriptConditions:
    MapScriptCondition EVENT_WORK_BATTLE_SUBWAY_CHALLENGE_STATE, 1, SCRIPT_ID(BattleSubway_Init_Challenge1)
    MapScriptCondition EVENT_WORK_BATTLE_SUBWAY_CHALLENGE_STATE, 2, SCRIPT_ID(BattleSubway_Init_Challenge2)
    MapScriptConditionsEnd
