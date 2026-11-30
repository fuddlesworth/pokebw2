#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(PlasmaFrigate_Init_SetPosition)
    MapScript MAP_SCRIPT_ON_ZONE_NEW_LOAD, SCRIPT_ID(PlasmaFrigate_Init_WarpPosition)
    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(PlasmaFrigate_Init_ResetFlags)
    MapScriptConditions PlasmaFrigate_MapScriptConditions
    MapScriptsEnd

PlasmaFrigate_MapScriptConditions:
    MapScriptCondition EVENT_WORK_PLASMA_FRIGATE_CHEREN_DISGUISE_STATE, 1, SCRIPT_ID(PlasmaFrigate_Init_CherenDisguise)
    MapScriptCondition EVENT_WORK_PLASMA_FRIGATE_EXIT_TO_FRIGATE_12_STATE, 1, SCRIPT_ID(PlasmaFrigate_Init_GruntBattle)
    MapScriptCondition EVENT_WORK_PLASMA_FRIGATE_EXIT_TO_FRIGATE_2_STATE, 1, SCRIPT_ID(PlasmaFrigate_Init_GruntBattle)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
