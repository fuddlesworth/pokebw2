#include "asm/field_script.inc"
#include "text/script/reversal_mountain_13.h"

    ScriptEntry ReversalMountain13_Trigger_BiancaUndella
    ScriptEntry ReversalMountain13_Npc_Model249
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

ReversalMountain13_Trigger_BiancaUndella:
    ActorsPauseAll
    WordSetPlayerName 0
    VMCall L_0138
    // "Oh! Undella Town is right through here![f000]븁\u0000\nI want to keep looking around\na little bit.[f000]븁\u0000\nWhat do you want to do?\nShould we say bye for now?"
    ActorMessage MSGFILE_SCRIPT, ReversalMountain13_Text_OhUndellaTownRight, 254, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00F8
    VMStackPush EVENT_WORK_REVERSAL_MOUNTAIN_BIANCA_HEATRAN_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_006F
    // "OK, then![f000]븁\u0000\nI want to do a little more\nresearch about Heatran anyway![f000]븁\u0000\nThank you for coming with me!\nBe careful on the rest of your journey![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ReversalMountain13_Text_OkThenWantLittle, 254, 0, 0
    VMJump L_007B

L_006F:
    // "OK, then![f000]븁\u0000\nI want to do a little more research\nabout where Heatran might be![f000]븁\u0000\nThank you for coming with me!\nBe careful on the rest of your journey![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ReversalMountain13_Text_OkThenWantLittle_2, 254, 0, 0

L_007B:
    MessageWindowCloseAll
    ActorWalkRoute 254, 25, 15, 1, 8, 0
    PlayerGetDirection 0x8020
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_00AE
    VMSleep 16
    ActorCommandExec 255, ReversalMountain13_Movement_BiancaUndella_Player_1

L_00AE:
    ActorCommandWait
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 2
    WorkSet 0x8001, 0
    RTCallGlobal SCRIPT_ID(ActorPair_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    WorkSetConst EVENT_WORK_REVERSAL_MOUNTAIN_BIANCA_LEAVE_STATE, 3
    WorkSetConst EVENT_WORK_REVERSAL_MOUNTAIN_BIANCA_HEATRAN_STATE, 3
    FlagSet EVENT_FLAG_REVERSAL_MOUNTAIN_HIDE_BIANCA_MEETING
    FlagReset EVENT_FLAG_REVERSAL_MOUNTAIN_HIDE_BIANCA_UNDELLA
    HollowRivalSetValue 3, 0
    ActorAdd 0
    ActorDelete 254
    VMJump L_0116

L_00F8:
    // "OK! Well, then.\nLet's go look around a little more![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ReversalMountain13_Text_OkWellThenLets, 254, 0, 0
    MessageWindowCloseAll
    ActorPairSetMoveEnable 1
    ActorCommandExec 255, ReversalMountain13_Movement_BiancaUndella_Player_2
    ActorCommandWait
    ActorPairSetMoveEnable 0

L_0116:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ReversalMountain13_Npc_Model249:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Reversal Mountain... I wonder...\nCould a Magma Stone be in there?[f000]븁\u0000\nHave you heard of it?\nThey say a Magma Stone was found[f000]븀\u0000\nin a volcano in the distant Sinnoh region.[f000]븁\u0000\nApparently, it had something to do\nwith Heatran!"
    ParentActorMessage MSGFILE_SCRIPT, ReversalMountain13_Text_ReversalMountainWonderCould, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0138:
    PlayerGetDirection 0x8020
    WorkCmpConst 0x8020, 2
    VMJumpIf CMP_EQ, L_014F
    VMJump L_0165

L_014F:
    ActorCommandExec 255, ReversalMountain13_Movement_Model249_Player_1
    ActorCommandExec 254, ReversalMountain13_Movement_Model249_Npc254_1
    VMJump L_01E0

L_0165:
    WorkCmpConst 0x8020, 3
    VMJumpIf CMP_EQ, L_0178
    VMJump L_018E

L_0178:
    ActorCommandExec 255, ReversalMountain13_Movement_Model249_Player_2
    ActorCommandExec 254, ReversalMountain13_Movement_Model249_Npc254_2
    VMJump L_01E0

L_018E:
    WorkCmpConst 0x8020, 0
    VMJumpIf CMP_EQ, L_01A1
    VMJump L_01B7

L_01A1:
    ActorCommandExec 255, ReversalMountain13_Movement_Model249_Player_3
    ActorCommandExec 254, ReversalMountain13_Movement_Model249_Npc254_3
    VMJump L_01E0

L_01B7:
    WorkCmpConst 0x8020, 1
    VMJumpIf CMP_EQ, L_01CA
    VMJump L_01E0

L_01CA:
    ActorCommandExec 255, ReversalMountain13_Movement_BiancaUndella_Player_1
    ActorCommandExec 254, ReversalMountain13_Movement_Model249_Npc254_4
    VMJump L_01E0

L_01E0:
    ActorCommandWait
    VMReturn
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

ReversalMountain13_Movement_BiancaUndella_Player_2:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

ReversalMountain13_Movement_Model249_Npc254_3:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

ReversalMountain13_Movement_Model249_Npc254_4:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

ReversalMountain13_Movement_Model249_Npc254_1:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

ReversalMountain13_Movement_Model249_Npc254_2:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

ReversalMountain13_Movement_BiancaUndella_Player_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

ReversalMountain13_Movement_Model249_Player_3:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

ReversalMountain13_Movement_Model249_Player_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

ReversalMountain13_Movement_Model249_Player_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
