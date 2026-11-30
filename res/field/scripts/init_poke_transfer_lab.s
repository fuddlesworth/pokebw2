#include "asm/field_script.inc"

    MapScript MAP_SCRIPT_ON_ZONE_RELOAD, SCRIPT_ID(PokeTransferLab_Init_SetPosition)
    MapScriptConditions PokeTransferLab_MapScriptConditions
    MapScriptsEnd

PokeTransferLab_MapScriptConditions:
    MapScriptCondition EVENT_WORK_POKE_TRANSFER_LAB_CALL_STATE, 1, SCRIPT_ID(PokeTransferLab_Init_CallGlobal)
    MapScriptConditionsEnd
    .byte 0x00
    .byte 0x00
