#include "asm/field_script.inc"

// Script plugin 9, from the zones that use this file

    ScriptEntry WhiteTreehollow3_Event_AreaValue
    ScriptEntriesEnd

WhiteTreehollow3_Event_AreaValue:
    GetAreaValue EVENT_WORK_0x4020
    VMHalt
