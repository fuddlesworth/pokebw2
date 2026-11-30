#include "asm/field_script.inc"
#include "text/script/global_egg_hatch.h"

    ScriptEntry EggHatch_Global_Hatch
    ScriptEntriesEnd

EggHatch_Global_Hatch:
    WorkSetConst 0x8020, 0
    // "Oh?[f000]븁\u0000"
    SystemMessage GlobalEggHatch_Text_Oh, 2
    SystemMessageClose
    CallEggHatch 0x8020
    RecordAdd 9, 1
    JoinAvenueRecordActivity 8
    WorkSetConst 0x8020, 0
    VMHalt
    .balign 4, 0
