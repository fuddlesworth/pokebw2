#include "asm/field_script.inc"
#include "text/script/nacrene_city_8.h"

    ScriptEntry NacreneCity8_Npc_PokefanM
    ScriptEntry NacreneCity8_Npc_Youngster
    ScriptEntry NacreneCity8_Npc_Nurse
    ScriptEntriesEnd

NacreneCity8_Npc_PokefanM:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    Random EVENT_WORK_LOCAL_0B, 5
    WorkSetConst 0x8020, 1
    WorkAdd 0x8020, EVENT_WORK_LOCAL_0B
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ParentActorMessage MSGFILE_SCRIPT, 0x8020, 0, 0
    LastKeyWait
    ActorMessageClose
    WorkSetConst 0x8020, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity8_Npc_Youngster:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Dire Hit? In Unova, it's called Dire Hit.\nHuh? No difference?"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity8_Text_DireHitUnovaIts, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity8_Npc_Nurse:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "It's been two years since I opened for\nbusiness, and thanks to everyone,[f000]븀\u0000\nI'm doing great![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity8_Text_ItsBeenTwoYears, 0x8011, 2, 0
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 14
    WorkSet 0x8001, 0
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
