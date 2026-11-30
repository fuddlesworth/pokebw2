#include "asm/field_script.inc"
#include "text/script/lacunosa_town_5.h"

    ScriptEntry LacunosaTown5_Init_DayPart
    ScriptEntry LacunosaTown5_Npc_ParasolLady
    ScriptEntry LacunosaTown5_Npc_Clerk
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0

LacunosaTown5_Init_DayPart:
    RTCGetDayPart 0x8020
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8020
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_0045
    FlagReset EVENT_FLAG_LACUNOSA_TOWN_2_HIDE_TOWNSPEOPLE
    VMJump L_0049

L_0045:
    FlagSet EVENT_FLAG_LACUNOSA_TOWN_2_HIDE_TOWNSPEOPLE

L_0049:
    VMHalt

LacunosaTown5_Npc_ParasolLady:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "There are a lot of people in the world,\nand there are just as many different[f000]븀\u0000\ncharacteristics and ideas.[f000]븁\u0000\nI think I'd be really happy if I could\nmeet a lot of people and see the[f000]븀\u0000\ndifferences for myself!"
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown5_Text_ThereLotPeopleWorld, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LacunosaTown5_Npc_Clerk:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_DAILY_LACUNOSA_TOWN_5_CLERK
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0142
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My work always keeps me very busy, so\nI'm thrilled if I can go home at night.[f000]븁\u0000\nI'm sorry to leave my wife lonely, but\nthat's the life of a powerful executive.[f000]븁\u0000\nOh, this is a souvenir from a business\ntrip. She does not seem to need it,[f000]븀\u0000\nso I will give it to you.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown5_Text_WorkAlwaysKeepsVery, 2, 0, 0
    ActorMessageClose
    Random EVENT_WORK_LOCAL_0F, 3
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00CF
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 151
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_0128

L_00CF:
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0108
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 165
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_0128

L_0108:
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 154
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000

L_0128:
    // "Tomorrow it's work as always![f000]븁\u0000\nI'm a super businessman, aren't I?"
    ActorMessage MSGFILE_SCRIPT, LacunosaTown5_Text_TomorrowItsWorkAlways, 2, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_DAILY_LACUNOSA_TOWN_5_CLERK
    VMJump L_0156

L_0142:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Tomorrow it's work as always![f000]븁\u0000\nI'm a super businessman, aren't I?"
    ParentActorMessage MSGFILE_SCRIPT, LacunosaTown5_Text_TomorrowItsWorkAlways, 0, 0
    LastKeyWait
    ActorMessageClose

L_0156:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
