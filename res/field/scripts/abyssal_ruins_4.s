#include "asm/field_script.inc"

// Script plugin 5, from the zones that use this file

    ScriptEntry AbyssalRuins4_Init_UnderwaterTownMap
    ScriptEntry AbyssalRuins4_Init_UnderwaterEffect
    ScriptEntry AbyssalRuins4_Trigger_Dive
    ScriptEntriesEnd

AbyssalRuins4_Init_UnderwaterTownMap:
    StartUnderwaterEffect
    VMStackPushFlag EVENT_FLAG_TOWN_MAP_ABYSSAL_RUINS
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0027
    FlagSet EVENT_FLAG_TOWN_MAP_ABYSSAL_RUINS

L_0027:
    VMHalt

AbyssalRuins4_Init_UnderwaterEffect:
    StartUnderwaterEffect
    VMHalt

AbyssalRuins4_Trigger_Dive:
    ActorsPauseAll
    ActorCommandExec 255, AbyssalRuins4_Movement_Dive_Player
    ActorCommandWait
    FieldSetNextZone 240, 1, 801, 5, 308
    CallDiving 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

AbyssalRuins4_Movement_Dive_Player:
    Move MOVEMENT_WALK_DOWN_8F, 4
    MoveEnd
