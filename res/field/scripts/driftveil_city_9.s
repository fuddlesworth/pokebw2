#include "asm/field_script.inc"
#include "text/script/driftveil_city_9.h"

    ScriptEntry DriftveilCity9_Npc_Lecturer
    ScriptEntry DriftveilCity9_Npc_Evolution
    ScriptEntry DriftveilCity9_Npc_PokemonQueak
    ScriptEntry DriftveilCity9_Npc_PsychicF
    ScriptEntriesEnd

DriftveilCity9_Npc_Lecturer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Sometimes you can learn about\nPokémon moves and items[f000]븀\u0000\non TV programs."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity9_Text_SometimesCanLearnAbout, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity9_Npc_Evolution:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Some Pokémon evolve by trade![f000]븁\u0000\nCool, right?\nWhy do they evolve?!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity9_Text_SomePokemonEvolveBy, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity9_Npc_PokemonQueak:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 504, 0
    // "Queak, queak!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity9_Text_QueakQueak, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity9_Npc_PsychicF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You might be able to learn something\nif you check out battles between people[f000]븀\u0000\nwho are stronger than you."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity9_Text_MightAbleLearnSomething, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
