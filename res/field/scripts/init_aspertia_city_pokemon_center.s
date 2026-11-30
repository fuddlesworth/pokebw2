#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(MedalBox_Global_InitCenterA)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(MysteryGift_Global_InitSetPosition)
    MapScript MAP_SCRIPT_ON_ZONE_NEW_LOAD, SCRIPT_ID(MedalBox_Global_InitCenterB)
    MapScript MAP_SCRIPT_ON_ZONE_NEW_LOAD, SCRIPT_ID(MysteryGift_Global_InitSetup)
    MapScriptConditions AspertiaCityPokemonCenter_MapScriptConditions
    MapScript MAP_SCRIPT_ON_ZONE_INIT, SCRIPT_ID(PokemonCenter_Global_InitMemoryLink)
    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(AspertiaCityPokemonCenter_Init_PlaceActors)
    MapScript MAP_SCRIPT_ON_ZONE_NEW_LOAD, SCRIPT_ID(PokemonCenter_Global_InitMemoryLinkActor)
    MapScriptsEnd

AspertiaCityPokemonCenter_MapScriptConditions:
    MapScriptConditionsEnd
