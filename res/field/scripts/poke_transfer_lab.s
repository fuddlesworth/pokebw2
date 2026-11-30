#include "asm/field_script.inc"

// Script plugin 4, from the zones that use this file

    ScriptEntry PokeTransferLab_Event_Unused
    ScriptEntry PokeTransferLab_Init_SetPosition
    ScriptEntry PokeTransferLab_Init_CallGlobal
    ScriptEntriesEnd

PokeTransferLab_Init_SetPosition:
    FlagGet EVENT_FLAG_POKE_TRANSFER_LAB_SEEN_INTRODUCTION, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_003F
    ActorSetGPosition 0, 10, 6, 4, 0
    ActorSetGPosition 1, 10, 0, 20, 1

L_003F:
    VMHalt

PokeTransferLab_Init_CallGlobal:
    ActorsPauseAll
    RTCallGlobal SCRIPT_ID(PokeTransferLab_Global_EndHelper)
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokeTransferLab_Event_Unused:
    VMHalt
    .balign 4, 0
