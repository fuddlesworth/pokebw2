#include "asm/field_script.inc"
#include "text/script/driftveil_city_5.h"

    ScriptEntry DriftveilCity5_Npc_Receptionist
    ScriptEntry DriftveilCity5_Npc_Waiter
    ScriptEntry DriftveilCity5_Npc_Gentleman
    ScriptEntry DriftveilCity5_Npc_Worker
    ScriptEntry DriftveilCity5_Npc_PokefanF
    ScriptEntriesEnd

DriftveilCity5_Npc_Receptionist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Welcome to the\nDriftveil Continental Hotel![f000]븁\u0000\nThere are no open rooms,\nbut feel free to relax in the lobby."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity5_Text_WelcomeDriftveilContinentalHotel, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity5_Npc_Waiter:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My guilty pleasure is the newest films\nfrom Pokéstar Studios."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity5_Text_GuiltyPleasureNewestFilms, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity5_Npc_Gentleman:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Driftveil's gone and changed so much,\nI thought I'd been hornswoggled!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity5_Text_DriftveilsGoneChangedMuch, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity5_Npc_Worker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm going to watch... ♪\nThe Pokémon World Tournament! ♪[f000]븁\u0000\nHuh? The Pokémon World Tournament\nis in the southernmost part of town."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity5_Text_ImGoingWatchPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity5_Npc_PokefanF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "A terrific Trainer!\nLet me share a training tip with you.[f000]븁\u0000\nDuring a battle with a Trainer, even if\nyour Pokémon's items are taken away,[f000]븀\u0000\ndon't worry.[f000]븁\u0000\nThey will be returned to you safely\nafter the battle.[f000]븁\u0000\n...But disposable items seem\nto disappear."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity5_Text_TerrificTrainerLetShare, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
