#include "asm/field_script.inc"
#include "text/script/route_11.h"

    ScriptEntry Route11_Sign_Route11
    ScriptEntry Route11_Sign_VillageBridge
    ScriptEntry Route11_Trigger_VirizionAppears
    ScriptEntry Route11_Npc_VirizionBattle
    ScriptEntry Route11_Init_Empty
    ScriptEntry Route11_Init_SetPosition
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

Route11_Init_Empty:
    VMHalt

Route11_Init_SetPosition:
    VMStackPush EVENT_WORK_ROUTE_11_VIRIZION_APPEAR_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_ROUTE_11_HIDE_VIRIZION
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_005D
    ActorSetGPosition 0, 468, 0, 175, 3

L_005D:
    VMHalt

Route11_Sign_Route11:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 11"
    MessagePlaceSign Route11_Text_Route11, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route11_Sign_VillageBridge:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Village Bridge Ahead"
    MessagePlaceSign Route11_Text_VillageBridgeAhead, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route11_Trigger_VirizionAppears:
    ActorsPauseAll
    ActorCommandExec 255, Route11_Movement_VirizionAppears_Player_1
    ActorCommandWait
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x1d53000, 0, 0xa99000, 32
    ActorCommandExec 255, Route11_Movement_VirizionAppears_Player_2
    ActorCommandWait
    EvCameraWait
    VMSleep 32
    ActorJumpToGPosition 0, 468, 0, 173
    EvCameraMoveToDefault 52
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8022
    VMStackPushConst 173
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0102
    ActorCommandExec 255, Route11_Movement_VirizionAppears_Player_3
    ActorCommandWait
    VMJump L_0124

L_0102:
    WorkSub 0x8021, 2
    ActorWalkRoute 0, 0x8021, 0x8022, 1, 8, 1
    VMSleep 8
    ActorCommandExec 255, Route11_Movement_VirizionAppears_Player_3
    ActorCommandWait

L_0124:
    ActorCommandExec 0, Route11_Movement_VirizionAppears_Npc0
    ActorCommandWait
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    VMSleep 8
    PVPlay 640, 0
    // "Kikwaaaa!"
    ScreamMessage Route11_Text_Kikwaaaa, 1
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    WorkSetConst EVENT_WORK_ROUTE_11_VIRIZION_APPEAR_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route11_Npc_VirizionBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 640, 0
    // "Kikwaaaa!"
    ScreamMessage Route11_Text_Kikwaaaa, 1
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    VMCall L_017A
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_017A:
    VMStackPushFlag EVENT_FLAG_ROUTE_11_VIRIZION_ENCOUNTERED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01AD
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8023, 1
    CallWildBattle 640, 45, 0x8023
    WorkSetConst 0x8023, 0
    VMJump L_01C7

L_01AD:
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8024, 1
    CallWildBattle 640, 65, 0x8024
    WorkSetConst 0x8024, 0

L_01C7:
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01F8
    FlagSet EVENT_FLAG_ROUTE_11_HIDE_VIRIZION
    FlagSet EVENT_FLAG_ROUTE_11_VIRIZION_ENCOUNTERED
    WorkSetConst EVENT_WORK_ROUTE_11_VIRIZION_APPEAR_STATE, 1
    ActorDelete 0
    CallWildBattleEnd
    VMJump L_01FA

L_01F8:
    CallWildLose

L_01FA:
    WildBattleGetResult 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_0211
    VMJump L_021B

L_0211:
    FlagSet EVENT_FLAG_ROUTE_11_VIRIZION_BATTLE_DONE
    VMJump L_0241

L_021B:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_023B
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_023B
    VMJump L_0241

L_023B:
    VMJump L_0241

L_0241:
    VMStackPushFlag EVENT_FLAG_ROUTE_11_VIRIZION_BATTLE_DONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_025E
    // "Virizion ran off\ndown the road and vanished..."
    SystemMessage Route11_Text_VirizionRanOffDown, 0
    LastKeyWait
    SystemMessageClose

L_025E:
    VMReturn
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

Route11_Movement_VirizionAppears_Npc0:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

Route11_Movement_VirizionAppears_Player_3:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Route11_Movement_VirizionAppears_Player_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Route11_Movement_VirizionAppears_Player_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
