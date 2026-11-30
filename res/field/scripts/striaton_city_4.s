#include "asm/field_script.inc"
#include "text/script/striaton_city_4.h"

    ScriptEntry StriatonCity4_Npc_Backer
    ScriptEntry StriatonCity4_Npc_Aide
    ScriptEntry StriatonCity4_Npc_PokemonCry
    ScriptEntriesEnd

StriatonCity4_Npc_Backer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Bill, Lanette, Bebe, and Amanita.[f000]븁\u0000\nThey're all admins of the\nPokémon Storage System."
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity4_Text_BillLanetteBebeAmanita, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StriatonCity4_Npc_Aide:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I don't really know what it means,\nbut the current C-Gear is version 3.0."
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity4_Text_DontReallyKnowWhat, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StriatonCity4_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 507, 0
    // "Gwoorf!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity4_Text_Gwoorf, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
