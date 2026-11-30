#include "asm/field_script.inc"
#include "text/script/abyssal_ruins_8.h"

    ScriptEntry AbyssalRuins8_Event_FadeInPlaceSign
    ScriptEntry AbyssalRuins8_Trigger_Step2
    ScriptEntry AbyssalRuins8_Trigger_ClimbToAbyssalRuins7
    ScriptEntry AbyssalRuins8_Trigger_Step4
    ScriptEntry AbyssalRuins8_Trigger_Step5
    ScriptEntry AbyssalRuins8_Trigger_Step6
    ScriptEntry AbyssalRuins8_Trigger_Step7
    ScriptEntry AbyssalRuins8_Init_Setup
    ScriptEntry AbyssalRuins8_Npc_ItemBall
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0

AbyssalRuins8_Init_Setup:
    VMStackPush EVENT_WORK_ABYSSAL_RUINS_PROGRESS_STATE
    VMStackPushConst 5
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_004B
    WorkSetConst EVENT_WORK_ABYSSAL_RUINS_PROGRESS_STATE, 6

L_004B:
    VMHalt

AbyssalRuins8_Event_FadeInPlaceSign:
    ActorsPauseAll
    SEPlay SEQ_SE_KAIDAN
    SEWait
    ActorCommandExec 255, AbyssalRuins8_Movement_FadeInPlaceSign_Player
    FadeInBlack
    FadeWait
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

AbyssalRuins8_Movement_FadeInPlaceSign_Player:
    Move MOVEMENT_WALK_UP_16F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

L_0078:
    SEPlay SEQ_SE_MESSAGE
    MessagePlaceSignFont4 0x8020, 0
    VMStackPush EVENT_WORK_ABYSSAL_RUINS_PROGRESS_STATE
    VMStackPushConst 2
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_009D
    MessagePlaceSignClose
    MessagePlaceSign 0x8021, 0

L_009D:
    MessagePlaceSignClose
    VMReturn

AbyssalRuins8_Trigger_Step2:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 6
    VMCall L_0078
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins8_Trigger_Step4:
    ActorsPauseAll
    WorkSetConst 0x8020, 1
    WorkSetConst 0x8021, 7
    VMCall L_0078
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins8_Trigger_Step5:
    ActorsPauseAll
    WorkSetConst 0x8020, 2
    WorkSetConst 0x8021, 8
    VMCall L_0078
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins8_Trigger_Step6:
    ActorsPauseAll
    WorkSetConst 0x8020, 3
    WorkSetConst 0x8021, 9
    VMCall L_0078
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins8_Trigger_Step7:
    ActorsPauseAll
    WorkSetConst 0x8020, 4
    WorkSetConst 0x8021, 10
    VMCall L_0078
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins8_Trigger_ClimbToAbyssalRuins7:
    ActorsPauseAll
    // "It looks like you can climb down here![f000]븁\u0000\nWill you return to the lower floor?"
    SystemMessage AbyssalRuins8_Text_LooksLikeCanClimb, 2
    YesNoWindow 0x8010
    SystemMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01E3
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    PlayerGetGPosition 0x8022, 0x8023
    WorkCmpConst 0x8022, 12
    VMJumpIf CMP_EQ, L_0169
    VMJump L_0177

L_0169:
    ActorCommandExec 255, AbyssalRuins8_Movement_ClimbToAbyssalRuins7_Player_1
    VMJump L_01B9

L_0177:
    WorkCmpConst 0x8022, 13
    VMJumpIf CMP_EQ, L_018A
    VMJump L_0198

L_018A:
    ActorCommandExec 255, AbyssalRuins8_Movement_ClimbToAbyssalRuins7_Player_2
    VMJump L_01B9

L_0198:
    WorkCmpConst 0x8022, 14
    VMJumpIf CMP_EQ, L_01AB
    VMJump L_01B9

L_01AB:
    ActorCommandExec 255, AbyssalRuins8_Movement_ClimbToAbyssalRuins7_Player_3
    VMJump L_01B9

L_01B9:
    ActorCommandWait
    PlayerMoveToYAsync 0, 60, 64, 0
    VMSleep 40
    FadeOutBlack
    FadeWait
    RTReserveScript SCRIPT_ID(AbyssalRuins7_Event_FadeInAfterClimbDown)
    MapChangeCore ZONE_ABYSSAL_RUINS_7, 42, 3, 24, 1
    VMJump L_0279

L_01E3:
    WorkSetConst 0x8024, 0
    PlayerGetDirection 0x8024
    WorkCmpConst 0x8024, 0
    VMJumpIf CMP_EQ, L_0200
    VMJump L_0210

L_0200:
    ActorCommandExec 255, AbyssalRuins8_Movement_ClimbToAbyssalRuins7_Player_4
    ActorCommandWait
    VMJump L_0279

L_0210:
    WorkCmpConst 0x8024, 1
    VMJumpIf CMP_EQ, L_0223
    VMJump L_0233

L_0223:
    ActorCommandExec 255, AbyssalRuins8_Movement_ClimbToAbyssalRuins7_Player_5
    ActorCommandWait
    VMJump L_0279

L_0233:
    WorkCmpConst 0x8024, 2
    VMJumpIf CMP_EQ, L_0246
    VMJump L_0256

L_0246:
    ActorCommandExec 255, AbyssalRuins8_Movement_ClimbToAbyssalRuins7_Player_6
    ActorCommandWait
    VMJump L_0279

L_0256:
    WorkCmpConst 0x8024, 3
    VMJumpIf CMP_EQ, L_0269
    VMJump L_0279

L_0269:
    ActorCommandExec 255, AbyssalRuins8_Movement_ClimbToAbyssalRuins7_Player_7
    ActorCommandWait
    VMJump L_0279

L_0279:
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8022, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

AbyssalRuins8_Movement_ClimbToAbyssalRuins7_Player_4:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

AbyssalRuins8_Movement_ClimbToAbyssalRuins7_Player_5:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

AbyssalRuins8_Movement_ClimbToAbyssalRuins7_Player_6:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

AbyssalRuins8_Movement_ClimbToAbyssalRuins7_Player_7:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

AbyssalRuins8_Movement_ClimbToAbyssalRuins7_Player_1:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

AbyssalRuins8_Movement_ClimbToAbyssalRuins7_Player_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

AbyssalRuins8_Movement_ClimbToAbyssalRuins7_Player_3:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

AbyssalRuins8_Npc_ItemBall:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorDelete 0
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 590
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End_4)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_ABYSSAL_RUINS_8_HIDE_ITEM_BALL
    WorkSetConst EVENT_WORK_ABYSSAL_RUINS_PROGRESS_STATE, 8
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
