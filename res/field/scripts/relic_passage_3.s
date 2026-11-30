#include "asm/field_script.inc"
#include "text/script/relic_passage_3.h"

    ScriptEntry RelicPassage3_Npc_WorkerShards
    ScriptEntriesEnd

RelicPassage3_Npc_WorkerShards:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_RELIC_PASSAGE_3_RECEIVED_SHARDS
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0050
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm here collecting Shards so that\nI can have my Pokémon be taught moves.[f000]븁\u0000\nThey can be found in the dust clouds,\nbut rarely you'll find a Pokémon instead."
    ParentActorMessage MSGFILE_SCRIPT, RelicPassage3_Text_ImHereCollectingShards, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    WordSetFunfestMission 0, 15, 0
    SEPlay SEQ_SE_FLD_133
    // "The Funfest Mission\n“[f000]ŀ\u0001\u0000\"[f000]븀\u0000\nhas been added to the Entralink."
    SystemMessage RelicPassage3_Text_FunfestMissionHasBeen, 0
    SEWait
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_RELIC_PASSAGE_3_RECEIVED_SHARDS
    VMJump L_0064

L_0050:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm here collecting Shards so that\nI can have my Pokémon be taught moves.[f000]븁\u0000\nThey can be found in the dust clouds,\nbut rarely you'll find a Pokémon instead."
    ParentActorMessage MSGFILE_SCRIPT, RelicPassage3_Text_ImHereCollectingShards, 0, 0
    LastKeyWait
    ActorMessageClose

L_0064:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
