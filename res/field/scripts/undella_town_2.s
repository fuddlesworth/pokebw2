#include "asm/field_script.inc"
#include "text/script/undella_town_2.h"

    ScriptEntry UndellaTown2_Npc_Backer
    ScriptEntry UndellaTown2_Npc_RichBoy
    ScriptEntriesEnd

UndellaTown2_Npc_Backer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I wonder why only the father\nfrom The Riches stayed here..."
    ParentActorMessage MSGFILE_SCRIPT, UndellaTown2_Text_WonderWhyOnlyFather, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UndellaTown2_Npc_RichBoy:
    ActorsPauseAll
    WordSetLoadJoinAvenueName 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I hear that the shops in\n[f000]Ĺ\u0001\u0000 are run by amazing[f000]븀\u0000\nPokémon Trainers.[f000]븁\u0000\nOK! I can't lose to them!\nI'm getting excited about this!"
    ParentActorMessage MSGFILE_SCRIPT, UndellaTown2_Text_HearShopsRunBy, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
