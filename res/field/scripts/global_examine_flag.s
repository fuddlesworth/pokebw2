#include "asm/field_script.inc"
#include "text/script/global_examine_flag.h"

    ScriptEntry ExamineFlag_Global_FloccesyRanch
    ScriptEntry ExamineFlag_Global_Route5
    ScriptEntry ExamineFlag_Global_LostlornForest
    ScriptEntry ExamineFlag_Global_Route6A
    ScriptEntry ExamineFlag_Global_Route6B
    ScriptEntry ExamineFlag_Global_Route7
    ScriptEntry ExamineFlag_Global_Route13A
    ScriptEntry ExamineFlag_Global_Route13B
    ScriptEntry ExamineFlag_Global_Route9
    ScriptEntry ExamineFlag_Global_GiantChasm
    ScriptEntry ExamineFlag_Global_Route22
    ScriptEntry ExamineFlag_Global_Route23
    ScriptEntry ExamineFlag_Global_AbundantShrineA
    ScriptEntry ExamineFlag_Global_AbundantShrineB
    ScriptEntry ExamineFlag_Global_PinwheelForest2
    ScriptEntry ExamineFlag_Global_PinwheelForest
    ScriptEntry ExamineFlag_Global_Route3A
    ScriptEntry ExamineFlag_Global_Route3B
    ScriptEntry ExamineFlag_Global_Route2
    ScriptEntry ExamineFlag_Global_Route18
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0

L_0058:
    SEPlay SEQ_SE_MESSAGE
    // "Look!\nYou've found a narrow path![f000]븁\u0000\nWill you follow it?"
    SystemMessage GlobalExamineFlag_Text_LookYouveFoundNarrow, 2
    YesNoWindow 0x8010
    SystemMessageClose
    SEWait
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0089
    JoinAvenueRecordActivity 27
    SEPlay SEQ_SE_KAIDAN
    HiddenHollowCallWarpIn 0x8020

L_0089:
    VMReturn

ExamineFlag_Global_FloccesyRanch:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_FLOCCESY_RANCH
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_Route5:
    ActorsPauseAll
    WorkSetConst 0x8020, 1
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_ROUTE_5
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_LostlornForest:
    ActorsPauseAll
    WorkSetConst 0x8020, 2
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_LOSTLORN_FOREST
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_Route6A:
    ActorsPauseAll
    WorkSetConst 0x8020, 3
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_ROUTE_6_A
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_Route6B:
    ActorsPauseAll
    WorkSetConst 0x8020, 4
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_ROUTE_6_B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_Route7:
    ActorsPauseAll
    WorkSetConst 0x8020, 5
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_ROUTE_7
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_Route13A:
    ActorsPauseAll
    WorkSetConst 0x8020, 6
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_ROUTE_13_A
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_Route13B:
    ActorsPauseAll
    WorkSetConst 0x8020, 7
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_ROUTE_13_B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_Route9:
    ActorsPauseAll
    WorkSetConst 0x8020, 8
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_ROUTE_9
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_GiantChasm:
    ActorsPauseAll
    WorkSetConst 0x8020, 9
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_GIANT_CHASM
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_Route22:
    ActorsPauseAll
    WorkSetConst 0x8020, 10
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_ROUTE_22
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_Route23:
    ActorsPauseAll
    WorkSetConst 0x8020, 11
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_ROUTE_23
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_AbundantShrineA:
    ActorsPauseAll
    WorkSetConst 0x8020, 12
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_ABUNDANT_SHRINE_A
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_AbundantShrineB:
    ActorsPauseAll
    WorkSetConst 0x8020, 13
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_ABUNDANT_SHRINE_B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_PinwheelForest2:
    ActorsPauseAll
    WorkSetConst 0x8020, 14
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_PINWHEEL_FOREST_2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_PinwheelForest:
    ActorsPauseAll
    WorkSetConst 0x8020, 15
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_PINWHEEL_FOREST
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_Route3A:
    ActorsPauseAll
    WorkSetConst 0x8020, 16
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_ROUTE_3_A
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_Route3B:
    ActorsPauseAll
    WorkSetConst 0x8020, 17
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_ROUTE_3_B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_Route2:
    ActorsPauseAll
    WorkSetConst 0x8020, 18
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_ROUTE_2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ExamineFlag_Global_Route18:
    ActorsPauseAll
    WorkSetConst 0x8020, 19
    VMCall L_0058
    FlagSet EVENT_FLAG_EXAMINED_ROUTE_18
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
