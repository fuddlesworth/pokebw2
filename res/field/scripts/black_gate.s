#include "asm/field_script.inc"
#include "text/script/black_gate.h"

    ScriptEntry BlackGate_Bg_GateBoard
    ScriptEntry BlackGate_Npc_GateAttendant
    ScriptEntry BlackGate_Npc_CourseWhenCompare
    ScriptEntry BlackGate_Npc_BackersDancing
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0

BlackGate_Bg_GateBoard:
    ActorsPauseAll
    GimmickGateViewBoard 36
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackGate_Npc_GateAttendant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "A town is something\nthat keeps changing..."
    ParentActorMessage MSGFILE_SCRIPT, BlackGate_Text_TownSomethingKeepsChanging, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackGate_Npc_CourseWhenCompare:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Of course! When you compare\ndifferent things, it's natural to find[f000]븀\u0000\ngood points and bad points!"
    ParentActorMessage MSGFILE_SCRIPT, BlackGate_Text_CourseWhenCompareDifferent, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BlackGate_Npc_BackersDancing:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Today, we're dancing for no reason. ♪\nSomeday, we'll disappear for no reason."
    ParentActorMessage MSGFILE_SCRIPT, BlackGate_Text_TodayWereDancingNo_2, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
