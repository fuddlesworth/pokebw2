#include "asm/field_script.inc"
#include "text/script/unity_tower.h"

    ScriptEntry UnityTower_Event_FadeIn
    ScriptEntry UnityTower_Npc_ShipAttendant
    ScriptEntriesEnd

UnityTower_Event_FadeIn:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    CallPlaceNameDisplay
    ActorCommandExec 255, UnityTower_Movement_FadeIn_Player
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

UnityTower_Movement_FadeIn_Player:
    Move MOVEMENT_WALK_LEFT_8F, 3
    MoveEnd

UnityTower_Npc_ShipAttendant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Return to Castelia City?"
    ParentActorMessage MSGFILE_SCRIPT, UnityTower_Text_ReturnCasteliaCity, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0100
    // "Well then, please board the ship![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, UnityTower_Text_WellThenPleaseBoard, 0, 0
    MessageWindowCloseAll
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_007C
    PlayerSetSpecialSequence 1

L_007C:
    PlayerGetDirection 0x8008
    WorkCmpConst 0x8008, 0
    VMJumpIf CMP_EQ, L_0093
    VMJump L_00A9

L_0093:
    ActorCommandExec 255, UnityTower_Movement_ShipAttendant_Player_1
    ActorCommandExec 0, UnityTower_Movement_ShipAttendant_Npc0
    VMJump L_00DE

L_00A9:
    WorkCmpConst 0x8008, 2
    VMJumpIf CMP_EQ, L_00BC
    VMJump L_00CA

L_00BC:
    ActorCommandExec 255, UnityTower_Movement_ShipAttendant_Player_2
    VMJump L_00DE

L_00CA:
    ActorCommandExec 255, UnityTower_Movement_ShipAttendant_Player_3
    VMSleep 16
    ActorCommandExec 0, UnityTower_Movement_ShipAttendant_Npc0

L_00DE:
    ActorCommandWait
    RTReserveScript SCRIPT_ID(CasteliaCity9_Event_ShowPlaceName)
    FadeOutBlackQ
    FadeWait
    SEPlay SEQ_SE_VDEMO_02
    MapChangeCore ZONE_CASTELIA_CITY_9, 12, 0, 11, 3
    SEWait
    VMJump L_010E

L_0100:
    // "Please board the ship\nat your convenience."
    ParentActorMessage MSGFILE_SCRIPT, UnityTower_Text_PleaseBoardShipConvenience, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_010E:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UnityTower_Movement_ShipAttendant_Player_1:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    MoveEnd

UnityTower_Movement_ShipAttendant_Player_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

UnityTower_Movement_ShipAttendant_Player_3:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 3
    MoveEnd

UnityTower_Movement_ShipAttendant_Npc0:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
