#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(BattleSubway2_Init_PlaceActors)
    MapScript MAP_SCRIPT_ON_ZONE_NEW_LOAD, SCRIPT_ID(BattleSubway2_Init_Enter)
    MapScriptConditions BattleSubway2_MapScriptConditions
    MapScriptsEnd

BattleSubway2_MapScriptConditions:
    MapScriptCondition EVENT_WORK_BATTLE_SUBWAY_2_CHALLENGE_REWARD_STATE, 1, SCRIPT_ID(BattleSubway2_Init_ChallengeReward)
    MapScriptConditionsEnd
