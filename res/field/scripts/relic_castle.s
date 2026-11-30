#include "asm/field_script.inc"
#include "text/script/relic_castle.h"

    ScriptEntry RelicCastle_Trigger_QuicksandA
    ScriptEntry RelicCastle_Trigger_QuicksandB
    ScriptEntry RelicCastle_Npc_Scientist
    ScriptEntriesEnd

RelicCastle_Trigger_QuicksandA:
    ActorsPauseAll
    MapChangeQuicksand ZONE_RELIC_CASTLE_2, 15, 11
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RelicCastle_Trigger_QuicksandB:
    ActorsPauseAll
    MapChangeQuicksand ZONE_RELIC_CASTLE_2, 10, 10
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RelicCastle_Npc_Scientist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "There are two things I've learned\nabout quicksand![f000]븁\u0000\nIf you try to walk through the middle,\nyou'll fall.[f000]븁\u0000\nAnd if you try to run through it,\nyou'll fall."
    ParentActorMessage MSGFILE_SCRIPT, RelicCastle_Text_ThereTwoThingsIve, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
