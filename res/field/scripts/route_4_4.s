#include "asm/field_script.inc"
#include "text/script/route_4_4.h"

    ScriptEntry Route4_4_Npc_Resident
    ScriptEntry Route4_4_Npc_ConstructionTalk
    ScriptEntry Route4_4_Npc_SchoolKid
    ScriptEntriesEnd

Route4_4_Npc_Resident:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "We moved here because I heard\nthis place would be developed more..."
    ParentActorMessage MSGFILE_SCRIPT, Route44_Text_WeMovedHereBecause, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_4_Npc_ConstructionTalk:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Since construction won't be finished,\nguys like them hang around!"
    ParentActorMessage MSGFILE_SCRIPT, Route44_Text_SinceConstructionWontFinished, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_4_Npc_SchoolKid:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I love this place![f000]븁\u0000\nIt's very convenient, because it's\nclose to both Castelia and Nimbasa!"
    ParentActorMessage MSGFILE_SCRIPT, Route44_Text_LovePlaceItsVery, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
