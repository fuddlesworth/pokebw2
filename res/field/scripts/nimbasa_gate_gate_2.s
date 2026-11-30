#include "asm/field_script.inc"
#include "text/script/nimbasa_gate_gate_2.h"

    ScriptEntry NimbasaGateGate2_Bg_ViewBoard
    ScriptEntry NimbasaGateGate2_Npc_Infielder
    ScriptEntry NimbasaGateGate2_Npc_AceTrainerF
    ScriptEntry NimbasaGateGate2_Npc_Receptionist
    ScriptEntriesEnd

NimbasaGateGate2_Bg_ViewBoard:
    ActorsPauseAll
    GimmickGateViewBoard 36
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaGateGate2_Npc_Infielder:
    ActorsPauseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    VMStackPush 0x8005
    VMStackPush 0x8006
    WorkSet 0x8000, 215
    WorkSet 0x8001, 1
    WorkSet 0x8002, 263
    WorkSet 0x8003, 2
    WorkSet 0x8004, 3
    WorkSet 0x8005, 3
    RTGetTextFile 0x8006
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpaceFlag)
    VMStackPop 0x8006
    VMStackPop 0x8005
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaGateGate2_Npc_AceTrainerF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Two years ago, a Pokémon\ncalled Zoroark was hiding it's lair[f000]븀\u0000\nin the Lostlorn Forest on Route 16."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaGateGate2_Text_TwoYearsAgoPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaGateGate2_Npc_Receptionist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "This way leads to Route 16\nand Marvelous Bridge!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaGateGate2_Text_WayLeadsRoute16, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
