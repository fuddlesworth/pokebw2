#include "asm/field_script.inc"
#include "text/script/castelia_sewers_4.h"

    ScriptEntry CasteliaSewers4_Npc_ScientistExperiment
    ScriptEntriesEnd

CasteliaSewers4_Npc_ScientistExperiment:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_DAILY_CASTELIA_SEWERS_4_SCIENTIST_EXPERIMENT
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0035
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Tomorrow is another day!\nI run my experiments every day.[f000]븁\u0000\nYou're welcome to stop by again\nand see the result!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaSewers4_Text_TomorrowAnotherDayRun, 0, 0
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
    // "I'm working on experiments to create\nmedicines from the toxins found in[f000]븀\u0000\nthe sewer system.[f000]븁\u0000\nIf I truly succeed in these experiments,\nI can create a lot of medicines from[f000]븀\u0000\nthe venom of Poison-type Pokémon.[f000]븁\u0000\nWell...\nToday's experiment was...[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaSewers4_Text_ImWorkingExperimentsCreate, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, CasteliaSewers4_Movement_ScientistExperiment_ScientistM52_1
    ActorCommandWait
    VMSleep 30
    Random 0x8010, 100
    DebugPrint 0x8010
    VMStackPush 0x8010
    VMStackPushConst 89
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_00C8
    ActorCommandExec 0, CasteliaSewers4_Movement_ScientistExperiment_ScientistM52_2
    ActorCommandWait
    VMSleep 15
    ActorCommandExec 0, CasteliaSewers4_Movement_ScientistExperiment_ScientistM52_3
    ActorCommandWait
    // "This experiment was\nvery successful![f000]븁\u0000\nI created a Full Restore. Here, take it![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaSewers4_Text_ExperimentVerySuccessfulCreated, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 23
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
    ActorCommandExec 0, CasteliaSewers4_Movement_ScientistExperiment_ScientistM52_3
    ActorCommandWait
    // "This experiment was successful![f000]븁\u0000\nI created a Full Heal. Here, take it![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaSewers4_Text_ExperimentSuccessfulCreatedFull, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 27
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_0143

L_0117:
    // "This experiment was OK.[f000]븁\u0000\nI created an Antidote. Here, take it![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaSewers4_Text_ExperimentOkCreatedAntidote, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 18
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000

L_0143:
    // "Tomorrow is another day!\nI run my experiments every day.[f000]븁\u0000\nYou're welcome to stop by again\nand see the result!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaSewers4_Text_TomorrowAnotherDayRun, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_DAILY_CASTELIA_SEWERS_4_SCIENTIST_EXPERIMENT
    VMReturn
    .balign 4, 0

CasteliaSewers4_Movement_ScientistExperiment_ScientistM52_3:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

CasteliaSewers4_Movement_ScientistExperiment_ScientistM52_2:
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

CasteliaSewers4_Movement_ScientistExperiment_ScientistM52_1:
    Move MOVEMENT_DASH_UP_6F, 1
    MoveEnd
    Move MOVEMENT_STAY_IDLE_8F, 1
    MoveEnd
