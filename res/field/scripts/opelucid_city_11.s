#include "asm/field_script.inc"
#include "text/script/opelucid_city_11.h"

    ScriptEntry OpelucidCity11_Npc_EliteFourWonder
    ScriptEntry OpelucidCity11_Npc_VeteranNeedBadges
    ScriptEntry OpelucidCity11_Npc_PokemonCry
    ScriptEntriesEnd

OpelucidCity11_Npc_EliteFourWonder:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I wonder if the Elite Four in the\nPokémon League like Pokémon more[f000]븀\u0000\nthan anyone else.[f000]븁\u0000\nIf you don't like Pokémon,\nyou'll never get good at battling, right?"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity11_Text_WonderIfEliteFour, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity11_Npc_VeteranNeedBadges:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You need to have eight Gym Badges\nto take on the pinnacle of Pokémon,[f000]븀\u0000\nthe Pokémon League!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity11_Text_NeedHaveEightGym, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity11_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 552, 0
    // "Raaah!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity11_Text_Raaah, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
