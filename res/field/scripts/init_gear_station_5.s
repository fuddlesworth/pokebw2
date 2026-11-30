#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(GearStationAgent_Global_InitSetPosition)
    MapScript MAP_SCRIPT_ON_ZONE_NEW_LOAD, SCRIPT_ID(GearStationAgent_Global_InitSetup)
    MapScriptConditions GearStation5_MapScriptConditions
    MapScriptsEnd

GearStation5_MapScriptConditions:
    MapScriptCondition EVENT_WORK_GEAR_STATION_2_TRAIN_STATE, 1, SCRIPT_ID(GearStation5_Init_TrainState1)
    MapScriptCondition EVENT_WORK_GEAR_STATION_2_TRAIN_STATE, 2, SCRIPT_ID(GearStation5_Init_TrainState2)
    MapScriptCondition EVENT_WORK_GEAR_STATION_2_TRAIN_STATE, 3, SCRIPT_ID(GearStation5_Init_TrainState3)
    MapScriptCondition EVENT_WORK_GEAR_STATION_2_TRAIN_STATE, 4, SCRIPT_ID(GearStation5_Init_TrainState4)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
