#include "asm/field_script.inc"
#include "text/script/route_4_11.h"

    ScriptEntry Route4_11_Npc_BlackBelt
    ScriptEntry Route4_11_Npc_FlyingFan
    ScriptEntry Route4_11_Npc_Scientist
    ScriptEntriesEnd

Route4_11_Npc_BlackBelt:
    ActorsPauseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    VMStackPush 0x8005
    VMStackPush 0x8006
    WorkSet 0x8000, 158
    WorkSet 0x8001, 3
    WorkSet 0x8002, 386
    WorkSet 0x8003, 0
    WorkSet 0x8004, 1
    WorkSet 0x8005, 1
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

Route4_11_Npc_FlyingFan:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Every Monday, Pokémon fly here\nfrom somewhere."
    ParentActorMessage MSGFILE_SCRIPT, Route411_Text_EveryMondayPokemonFly, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_11_Npc_Scientist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If Pokémon are released\nand demonstrate their true skills...[f000]븁\u0000\nWill we be used by Pokémon\nand battle for them someday...?"
    ParentActorMessage MSGFILE_SCRIPT, Route411_Text_IfPokemonReleasedDemonstrate, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
