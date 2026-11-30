#include "asm/field_script.inc"
#include "text/script/mistralton_cave.h"

    ScriptEntry MistraltonCave_Init_Setup
    ScriptEntry MistraltonCave_Npc_VeteranM
    ScriptEntriesEnd

MistraltonCave_Init_Setup:
    FlagSet EVENT_FLAG_CLAY_TUNNEL_HIDE_WORKER_RIDE_TO_TUNNEL_3A
    FlagSet EVENT_FLAG_CLAY_TUNNEL_2_HIDE_WORKER_RIDE
    FlagSet EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_D
    FlagSet EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_F
    FlagSet EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_B
    FlagReset EVENT_FLAG_CLAY_TUNNEL_HIDE_WORKER_RIDE_TO_TUNNEL_2
    FlagReset EVENT_FLAG_CLAY_TUNNEL_HIDE_WORKER_RIDE_TO_TUNNEL_3B
    FlagReset EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_C
    FlagReset EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_E
    FlagReset EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_A
    VMHalt

MistraltonCave_Npc_VeteranM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I heard there was a legendary Pokémon\nin Mistralton Cave..."
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCave_Text_HeardThereLegendaryPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
