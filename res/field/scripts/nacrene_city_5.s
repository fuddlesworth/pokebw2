#include "asm/field_script.inc"
#include "text/script/nacrene_city_5.h"

    ScriptEntry NacreneCity5_Npc_Lass
    ScriptEntry NacreneCity5_Npc_RichBoy
    ScriptEntry NacreneCity5_Npc_AceTrainerF
    ScriptEntry NacreneCity5_Npc_Gentleman
    ScriptEntry NacreneCity5_Init_Setup
    ScriptEntriesEnd

NacreneCity5_Init_Setup:
    WorkSetConst 0x8020, 0
    MemoryLinkGetVar 2, 0x8020
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0039
    FlagReset EVENT_FLAG_NACRENE_CITY_5_HIDE_VISITORS

L_0039:
    VMHalt

NacreneCity5_Npc_Lass:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm thinking about becoming\nLoblolly's apprentice!"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity5_Text_ImThinkingAboutBecoming, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity5_Npc_RichBoy:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Loblolly's furniture is the finest around!\nIt's like furniture out of a dream."
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity5_Text_LoblollysFurnitureFinestAround, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity5_Npc_AceTrainerF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "She said, even if I'm clumsy,\nif I keep at it, I can make furniture!"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity5_Text_SheSaidEvenIf, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity5_Npc_Gentleman:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm surrounded by furniture I admire!\nNow THIS is a dream world!"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity5_Text_ImSurroundedByFurniture, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
