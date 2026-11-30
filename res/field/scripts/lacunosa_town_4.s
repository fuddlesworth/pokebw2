#include "asm/field_script.inc"
#include "text/script/lacunosa_town_4.h"

    ScriptEntry LacunosaTown4_Init_DayPart
    ScriptEntry LacunosaTown4_Npc_BackersF
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0

LacunosaTown4_Init_DayPart:
    RTCGetDayPart 0x8020
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8020
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_0041
    FlagReset EVENT_FLAG_LACUNOSA_TOWN_2_HIDE_TOWNSPEOPLE
    VMJump L_0045

L_0041:
    FlagSet EVENT_FLAG_LACUNOSA_TOWN_2_HIDE_TOWNSPEOPLE

L_0045:
    VMHalt

LacunosaTown4_Npc_BackersF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Of course it's dangerous\nto go out at night.[f000]븁\u0000\nMaybe you should stay inside\nduring the afternoon, too.[f000]븀\u0000\nThen there's no danger at all!"
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown4_Text_CourseItsDangerousGo, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
