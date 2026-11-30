#include "asm/field_script.inc"
#include "text/script/driftveil_city_14.h"

    ScriptEntry DriftveilCity14_Npc_AceTrainerF
    ScriptEntry DriftveilCity14_Npc_PokemonPurrloin
    ScriptEntry DriftveilCity14_Npc_PokemonStunfisk
    ScriptEntry DriftveilCity14_Npc_Waiter
    ScriptEntriesEnd

DriftveilCity14_Npc_AceTrainerF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hey! Stunfisk! Panpour!\nMy dear precious Pokémon![f000]븀\u0000\nKick back and relax today!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity14_Text_HeyStunfiskPanpourDear, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity14_Npc_PokemonPurrloin:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 515, 0
    // "Papur-pur!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity14_Text_PapurPur, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity14_Npc_PokemonStunfisk:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 618, 0
    // "Stun!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity14_Text_Stun, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity14_Npc_Waiter:
    ActorsPauseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    VMStackPush 0x8005
    VMStackPush 0x8006
    WorkSet 0x8000, 229
    WorkSet 0x8001, 1
    WorkSet 0x8002, 322
    WorkSet 0x8003, 3
    WorkSet 0x8004, 4
    WorkSet 0x8005, 4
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
    .balign 4, 0
