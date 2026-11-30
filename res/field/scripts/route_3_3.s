#include "asm/field_script.inc"
#include "text/script/route_3_3.h"

    ScriptEntry Route3_3_Npc_DaycareVisitor
    ScriptEntry Route3_3_Npc_EvolutionAdvice
    ScriptEntriesEnd

Route3_3_Npc_DaycareVisitor:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Pokémon left in the Day Care\nlearn moves as they grow![f000]븁\u0000\nSo if you just leave them there,\nthey might forget an important move, yo!"
    ParentActorMessage MSGFILE_SCRIPT, Route33_Text_PokemonLeftDayCare, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route3_3_Npc_EvolutionAdvice:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Pokémon don't evolve while\nthey're being kept at the Day Care!"
    ParentActorMessage MSGFILE_SCRIPT, Route33_Text_PokemonDontEvolveWhile, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
