#include "asm/field_script.inc"
#include "text/script/nimbasa_gate_gate.h"

    ScriptEntry NimbasaGateGate_Bg_ViewBoard
    ScriptEntry NimbasaGateGate_Npc_Receptionist
    ScriptEntry NimbasaGateGate_Npc_PokemonRangerM
    ScriptEntriesEnd

NimbasaGateGate_Bg_ViewBoard:
    ActorsPauseAll
    GimmickGateViewBoard 36
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaGateGate_Npc_Receptionist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "There are performers gathering on\nRoute 5!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaGateGate_Text_TherePerformersGatheringRoute, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaGateGate_Npc_PokemonRangerM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I wonder if the news on the bulletin\nboard is just someone's mutterings..."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaGateGate_Text_WonderIfNewsBulletin, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
