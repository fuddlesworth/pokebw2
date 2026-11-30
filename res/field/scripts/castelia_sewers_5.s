#include "asm/field_script.inc"
#include "text/script/castelia_sewers_5.h"

    ScriptEntry CasteliaSewers5_Npc_ScientistExperiment
    ScriptEntriesEnd

CasteliaSewers5_Npc_ScientistExperiment:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_DAILY_CASTELIA_SEWERS_5_SCIENTIST_EXPERIMENT
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0035
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'll keep experimenting every day!\nIt's important to keep trying.[f000]븀\u0000\nCome back and see how it's going!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaSewers5_Text_IllKeepExperimentingEvery, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_003B

L_0035:
    VMCall L_0041

L_003B:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0041:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Lots of toxins build up in the sewer\nsystem. I think I can use them to make[f000]븀\u0000\nmedicines. So I'm running an experiment![f000]븁\u0000\nIf this works, I might be able to use the\nvenom of Poison-type Pokémon to make[f000]븀\u0000\ndifferent medicines. How exciting![f000]븁\u0000\nWell, well...\nThe result of today's experiment was...[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaSewers5_Text_LotsToxinsBuildUp, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, CasteliaSewers5_Movement_ScientistExperiment_ScientistF46_1
    ActorCommandWait
    VMSleep 30
    Random 0x8010, 100
    DebugPrint 0x8010
    VMStackPush 0x8010
    VMStackPushConst 89
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_00C8
    ActorCommandExec 0, CasteliaSewers5_Movement_ScientistExperiment_ScientistF46_2
    ActorCommandWait
    VMSleep 15
    ActorCommandExec 0, CasteliaSewers5_Movement_ScientistExperiment_ScientistF46_3
    ActorCommandWait
    // "Wow! Today's experiment\nwas super successful![f000]븁\u0000\nHere! Please accept\nthe Revive I made![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaSewers5_Text_WowTodaysExperimentSuper, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 28
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_0143

L_00C8:
    VMStackPush 0x8010
    VMStackPushConst 59
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0117
    ActorCommandExec 0, CasteliaSewers5_Movement_ScientistExperiment_ScientistF46_2
    ActorCommandWait
    // "Today's experiment was a success![f000]븁\u0000\nHere! Please accept the\nSuper Potion I made.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaSewers5_Text_TodaysExperimentSuccessHere, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 26
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_0143

L_0117:
    // "Well, today's experiment could have\ngone better.[f000]븁\u0000\nBut I did manage to make a Potion.\nHere, you can have it![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaSewers5_Text_WellTodaysExperimentCould, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 17
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000

L_0143:
    // "I'll keep experimenting every day!\nIt's important to keep trying.[f000]븀\u0000\nCome back and see how it's going!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaSewers5_Text_IllKeepExperimentingEvery, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_DAILY_CASTELIA_SEWERS_5_SCIENTIST_EXPERIMENT
    VMReturn
    .balign 4, 0

CasteliaSewers5_Movement_ScientistExperiment_ScientistF46_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

CasteliaSewers5_Movement_ScientistExperiment_ScientistF46_1:
    Move MOVEMENT_DASH_UP_6F, 1
    MoveEnd

CasteliaSewers5_Movement_ScientistExperiment_ScientistF46_3:
    Move MOVEMENT_STAY_IDLE_8F, 1
    MoveEnd
