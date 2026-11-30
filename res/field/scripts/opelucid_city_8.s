#include "asm/field_script.inc"
#include "text/script/opelucid_city_8.h"

    ScriptEntry OpelucidCity8_Npc_AceTrainerM
    ScriptEntry OpelucidCity8_Npc_AceTrainerF
    ScriptEntriesEnd

OpelucidCity8_Npc_AceTrainerM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I was able to get to know\nher through trading Pokémon![f000]븁\u0000\nOur battle styles, tastes,\nand ways of thinking are different,[f000]븀\u0000\nbut it's more interesting that way!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity8_Text_AbleGetKnowHer, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity8_Npc_AceTrainerF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "There are some Pokémon that evolve by\ntrading parts of their bodies![f000]븁\u0000\nWe might evolve by exchanging\nour thoughts and opinions!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity8_Text_ThereSomePokemonEvolve, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
