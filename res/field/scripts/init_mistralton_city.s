#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(MistraltonCity_Init_Setup)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(MistraltonCity_Init_PlaceNpcs)
    MapScriptConditions MistraltonCity_MapScriptConditions
    MapScript MAP_SCRIPT_ON_ZONE_NEW_LOAD, SCRIPT_ID(MistraltonCity_Init_Type3)
    MapScriptsEnd

MistraltonCity_MapScriptConditions:
    MapScriptCondition EVENT_WORK_MISTRALTON_CITY_SKYLA_JUNIPER_MEETING_STATE, 1, SCRIPT_ID(MistraltonCity_Init_SkylaJuniperMeeting)
    MapScriptCondition EVENT_WORK_MISTRALTON_CITY_GO_TO_UNDELLA_STATE, 1, SCRIPT_ID(MistraltonCity_Init_GoToUndella)
    MapScriptConditionsEnd
