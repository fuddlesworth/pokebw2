#include "asm/field_script.inc"
#include "text/script/castelia_city_31.h"

    ScriptEntry CasteliaCity31_Npc_VeteranM
    ScriptEntriesEnd

CasteliaCity31_Npc_VeteranM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Apparently, this is where\nit all began for Castelia City."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity31_Text_ApparentlyWhereAllBegan, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
