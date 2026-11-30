#include "asm/field_script.inc"
#include "text/script/route_4_7.h"

    ScriptEntry Route4_7_Npc_Gentleman
    ScriptEntry Route4_7_Npc_ThursdayFan
    ScriptEntry Route4_7_Npc_Backer
    ScriptEntriesEnd

Route4_7_Npc_Gentleman:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hi!\nWelcome![f000]븁\u0000\nWell...\nThere is nothing here."
    ParentActorMessage MSGFILE_SCRIPT, Route47_Text_HiWelcomeWellThere, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_7_Npc_ThursdayFan:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You know, on Thursdays,\nsome Pokémon fly here."
    ParentActorMessage MSGFILE_SCRIPT, Route47_Text_KnowThursdaysSomePokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_7_Npc_Backer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If I'm with a big Pokémon,\neven I look slim!"
    ParentActorMessage MSGFILE_SCRIPT, Route47_Text_IfImBigPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
