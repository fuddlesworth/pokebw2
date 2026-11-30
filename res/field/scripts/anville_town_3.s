#include "asm/field_script.inc"
#include "text/script/anville_town_3.h"

    ScriptEntry AnvilleTown3_Npc_AnvilleTownPacked
    ScriptEntry AnvilleTown3_Npc_WeekendManyCollectors
    ScriptEntry AnvilleTown3_Npc_OneDayIm
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0

AnvilleTown3_Npc_AnvilleTownPacked:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Anville Town is packed on the weekends.\nEveryone sure loves trains!"
    ParentActorMessage MSGFILE_SCRIPT, AnvilleTown3_Text_AnvilleTownPackedWeekends, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AnvilleTown3_Npc_WeekendManyCollectors:
    ActorsPauseAll
    WorkSetConst 0x8020, 91
    WordSetItemName 0, 0x8020
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "On the weekend, many [f000]ĉ\u0001\u0000\ncollectors gather here.[f000]븁\u0000\nThey'll trade them for different items."
    ParentActorMessage MSGFILE_SCRIPT, AnvilleTown3_Text_WeekendManyCollectorsGather, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AnvilleTown3_Npc_OneDayIm:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "One day, I'm going to take the\nSubway Bosses Ingo and Emmet down!"
    ParentActorMessage MSGFILE_SCRIPT, AnvilleTown3_Text_OneDayImGoing, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
