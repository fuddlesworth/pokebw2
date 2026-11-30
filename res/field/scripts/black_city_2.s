#include "asm/field_script.inc"
#include "text/script/black_city_2.h"

    ScriptEntry BlackCity2_Npc_ListenUpTheres
    ScriptEntry BlackCity2_Npc_HowSeriousWilling
    ScriptEntriesEnd

BlackCity2_Npc_ListenUpTheres:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Listen up!\nThere's nothing wrong with making money![f000]븁\u0000\nBut there are wrong ways to do it...\nYou have to make money the good way!"
    ParentActorMessage MSGFILE_SCRIPT, BlackCity2_Text_ListenUpTheresNothing, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackCity2_Npc_HowSeriousWilling:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "How serious are you willing to get\nin order to get what you want?"
    ParentActorMessage MSGFILE_SCRIPT, BlackCity2_Text_HowSeriousWillingGet, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
