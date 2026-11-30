#include "asm/field_script.inc"
#include "text/script/route_4_6.h"

    ScriptEntry Route4_6_Npc_Artist
    ScriptEntry Route4_6_Npc_PokemonCry
    ScriptEntriesEnd

Route4_6_Npc_Artist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Even when I feel sad, looking at my\nPokémon's cute, round eyes[f000]븀\u0000\nmakes my sad feeling melt away."
    ParentActorMessage MSGFILE_SCRIPT, Route46_Text_EvenWhenFeelSad, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_6_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 506, 0
    // "Yip! Yip!"
    ParentActorMessage MSGFILE_SCRIPT, Route46_Text_YipYip, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
