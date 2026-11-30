#include "asm/field_script.inc"
#include "text/script/driftveil_city_3.h"

    ScriptEntry DriftveilCity3_Npc_Receptionist
    ScriptEntry DriftveilCity3_Npc_ArtistPokedexShellBell
    ScriptEntry DriftveilCity3_Npc_ScientistF
    ScriptEntry DriftveilCity3_Npc_Breeder
    ScriptEntriesEnd

DriftveilCity3_Npc_Receptionist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Welcome to the Grand Hotel Driftveil.\nI'm sorry but we're completely full.[f000]븁\u0000\nBut please feel free to relax."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity3_Text_WelcomeGrandHotelDriftveil, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity3_Npc_ScientistF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Did you know this?\nIt's from an article in Pokémon Pal.[f000]븁\u0000\n“Press the L Button while selecting\na move during battle to display[f000]븀\u0000\ndetailed information about that move!\""
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity3_Text_DidKnowItsFrom, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity3_Npc_Breeder:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Battling Pokémon stronger\nthan you gives you more Exp. Points!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity3_Text_BattlingPokemonStrongerThan, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity3_Npc_ArtistPokedexShellBell:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    PokemonDexGetCount 0, 0x8020
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8020
    VMStackPushConst 70
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_00FE
    VMStackPushFlag EVENT_FLAG_DRIFTVEIL_CITY_3_RECEIVED_SHELL_BELL
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00E8
    // "Ha hoo!\nYou have a Pokédex.[f000]븁\u0000\nHow many Pokémon have you found?[f000]븁\u0000\nHoo ha! You've found 70 or more!\nNow we're talking! This is for you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity3_Text_HaHooHavePokedex, 0, 0, 0
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 253
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "A Pokémon holding a Shell Bell recovers\nits HP a little bit if it inflicts damage[f000]븀\u0000\nduring a battle.[f000]븁\u0000\nBut what's more important is this. Have\nyou shown the Pokédex to a professor?"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity3_Text_PokemonHoldingShellBell, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_3_RECEIVED_SHELL_BELL
    VMJump L_00F8

L_00E8:
    // "A Pokémon holding a Shell Bell recovers\nits HP a little bit if it inflicts damage[f000]븀\u0000\nduring a battle.[f000]븁\u0000\nBut what's more important is this. Have\nyou shown the Pokédex to a professor?"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity3_Text_PokemonHoldingShellBell, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_00F8:
    VMJump L_010E

L_00FE:
    // "Hoo ha!\nYou have a Pokédex.[f000]븁\u0000\nHow many Pokémon have you found?[f000]븁\u0000\nIf you find 70 or more, I'll give you\nsomething sure to delight!"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity3_Text_HooHaHavePokedex, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_010E:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
