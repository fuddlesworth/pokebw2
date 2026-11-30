#include "asm/field_script.inc"
#include "text/script/accumula_town_3.h"

    ScriptEntry AccumulaTown3_Npc_WhenJustCant
    ScriptEntry AccumulaTown3_Npc_LookCarefullyYoull
    ScriptEntry AccumulaTown3_Npc_Twins
    ScriptEntriesEnd

AccumulaTown3_Npc_WhenJustCant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When you just can't find common ground,\nit's time for a Pokémon battle![f000]븁\u0000\nBut I think my husband might be\ntaking it easy on me..."
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTown3_Text_WhenJustCantFind, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AccumulaTown3_Npc_LookCarefullyYoull:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Look carefully and you'll see that\neven if it's the same kind of Pokémon,[f000]븀\u0000\neach individual has its own[f000]븀\u0000\nNature and strengths."
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTown3_Text_LookCarefullyYoullSee, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AccumulaTown3_Npc_Twins:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Sometimes you fight with others\nbecause they're different from you.[f000]븁\u0000\nBut sometimes you like them\nbecause they're different![f000]븁\u0000\nSometimes...I don't get it!"
    ParentActorMessage MSGFILE_SCRIPT, AccumulaTown3_Text_SometimesFightOthersBecause, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
