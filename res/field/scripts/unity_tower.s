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
    ActorCommandExec 255, Movement_0024
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

Movement_0024:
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
    ActorCommandExec 255, Movement_0114
    ActorCommandExec 0, Movement_0134
    VMJump L_00DE

L_00A9:
    WorkCmpConst 0x8008, 2
    VMJumpIf CMP_EQ, L_00BC
    VMJump L_00CA

L_00BC:
    ActorCommandExec 255, Movement_011C
    VMJump L_00DE

L_00CA:
    ActorCommandExec 255, Movement_0128
    VMSleep 16
    ActorCommandExec 0, Movement_0134

L_00DE:
    ActorCommandWait
    RTReserveScript 3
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

Movement_0114:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    MoveEnd

Movement_011C:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

Movement_0128:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 3
    MoveEnd

Movement_0134:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
