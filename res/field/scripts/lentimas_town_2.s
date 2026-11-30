#include "asm/field_script.inc"
#include "text/script/lentimas_town_2.h"

    ScriptEntry LentimasTown2_Npc_PokefanM
    ScriptEntry LentimasTown2_Npc_BackersF
    ScriptEntriesEnd

LentimasTown2_Npc_PokefanM:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    Random EVENT_WORK_LOCAL_0B, 5
    WorkSetConst 0x8020, 1
    WorkAdd 0x8020, EVENT_WORK_LOCAL_0B
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ParentActorMessage MSGFILE_SCRIPT, 0x8020, 0, 0
    LastKeyWait
    ActorMessageClose
    WorkSetConst 0x8020, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LentimasTown2_Npc_BackersF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "This quiz is difficult.[f000]븁\u0000\n“What will happen when you press SELECT\nwhile you are checking the Town Map?\"[f000]븁\u0000\nI don't know, because I don't have one!"
    ParentActorMessage MSGFILE_SCRIPT, LentimasTown2_Text_QuizDifficultWhatWill, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
