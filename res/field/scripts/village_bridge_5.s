#include "asm/field_script.inc"
#include "text/script/village_bridge_5.h"

    ScriptEntry VillageBridge5_Npc_Breeder
    ScriptEntry VillageBridge5_Npc_Breeder_2
    ScriptEntry VillageBridge5_Npc_Twins
    ScriptEntry VillageBridge5_Npc_PokemonCry
    ScriptEntry VillageBridge5_Npc_DuckletCry
    ScriptEntriesEnd

VillageBridge5_Npc_Breeder:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I wonder if veteran Pokémon raise\nor train young Pokémon."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge5_Text_WonderIfVeteranPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge5_Npc_Breeder_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I wish somebody would raise me like this.\nWith three meals and a nap every day."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge5_Text_WishSomebodyWouldRaise, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge5_Npc_Twins:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Follow me, Ducklett!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge5_Text_FollowDucklett, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge5_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 552, 0
    // "Buuuurp!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge5_Text_Buuuurp, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge5_Npc_DuckletCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 580, 0
    // "Quak!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge5_Text_Quak, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
