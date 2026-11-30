#include "asm/field_script.inc"

    ScriptEntry HumilauCity2_Npc_Pokefan
    ScriptEntriesEnd

HumilauCity2_Npc_Pokefan:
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
