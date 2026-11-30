#include "asm/field_script.inc"
#include "text/script/floccesy_town_4.h"

    ScriptEntry FloccesyTown4_Npc_Pokemon
    ScriptEntry FloccesyTown4_Npc_Villager
    ScriptEntry FloccesyTown4_Npc_Wanderer
    ScriptEntriesEnd

FloccesyTown4_Npc_Wanderer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "As they wandered in search of Pokémon,\npeople began making homes in more places.[f000]븁\u0000\nThis ranch used to be a grassy meadow.[f000]븁\u0000\nIt's now become a place where people\nand Pokémon have homes together!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyTown4_Text_TheyWanderedSearchPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyTown4_Npc_Villager:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    PokemonPartyGetCount 0x8020, 1
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0065
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I don't really know much about\nPokémon types and stuff like that.[f000]븁\u0000\nI just focus on raising one Pokémon\nand charge ahead![f000]븁\u0000\nBut it's kinda the hard way to do things.[f000]븁\u0000\nWhen I run into a Pokémon that mine is\nnot good against, I can't win anymore!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyTown4_Text_DontReallyKnowMuch, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0079

L_0065:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh, you have so many Pokémon![f000]븁\u0000\nSeems to me that thinking about how\nto raise each one would be a lot of fun!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyTown4_Text_OhHaveManyPokemon, 0, 0
    LastKeyWait
    ActorMessageClose

L_0079:
    WorkSetConst 0x8020, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyTown4_Npc_Pokemon:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 506, 0
    // "Yip!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyTown4_Text_Yip, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
