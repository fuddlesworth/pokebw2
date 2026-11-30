#include "asm/field_script.inc"
#include "text/script/ns_castle_2.h"

    ScriptEntry NsCastle2_Trigger_NIntroduction
    ScriptEntry NsCastle2_Trigger_NothingMore
    ScriptEntry NsCastle2_Init_FollowN
    ScriptEntry NsCastle2_Init_Setup
    ScriptEntry NsCastle2_Init_PlaceNpcs
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0

NsCastle2_Init_Setup:
    VMHalt

NsCastle2_Init_PlaceNpcs:
    VMStackPush EVENT_WORK_NS_CASTLE_FOLLOW_N_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0055
    ActorSetGPosition 0, 9, 0, 9, 3

L_0055:
    VMHalt

NsCastle2_Trigger_NIntroduction:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_0x0966
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0078
    VMCall L_021F
    VMJump L_007E

L_0078:
    VMCall L_0084

L_007E:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0084:
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    PlayerGetGPosition 0x8021, 0x8022
    ActorGetGPosition 0, 0x8023, 0x8024
    WorkAdd 0x8021, 2
    VMStackPush 0x8022
    VMStackPush 0x8024
    VMStackCmp CMP_NE
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_00D1
    ActorWalkRoute 0, 0x8021, 0x8022, 0, 16, 0
    ActorCommandWait

L_00D1:
    VMStackPush 0x8022
    VMStackPush 0x8024
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_00EE
    ActorCommandExec 0, NsCastle2_Movement_NIntroduction_Npc0_1
    ActorCommandWait

L_00EE:
    // "N: [f000]븉\u0001\u0001You came...[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NsCastle2_Text_NCame, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, NsCastle2_Movement_NIntroduction_Npc0_2
    ActorCommandWait
    // "[f000]븉\u0001\u0001This...[f000]븁\u0000\nThis is Team Plasma's castle.[f000]븁\u0000\nThe ruins of Ghetsis's dreams...[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NsCastle2_Text_TeamPlasmasCastleRuins, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, NsCastle2_Movement_NIntroduction_Npc0_1
    ActorCommandWait
    // "[f000]븉\u0001\u0001The deepest chamber of this castle...[f000]븁\u0000\nIt's a place that holds a special\nmeaning to me...[f000]븀\u0000\nI have to face you there![f000]븁\u0000\nFollow me![f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NsCastle2_Text_DeepestChamberCastleIts, 0, 0, 0
    // "[f000]븉\u0001\u0001Actually...[f000]븁\u0000\nRather than just leading you there,\nI'd prefer to follow. That way, I can[f000]븀\u0000\nsee which path you choose and observe[f000]븀\u0000\nwhat catches your interest.[f000]븁\u0000\nSo, I ask this of you![f000]븁\u0000\nTake me to the deepest chamber\nof this castle![f000]븉\u0001\u0000"
    ActorMessage MSGFILE_SCRIPT, NsCastle2_Text_ActuallyRatherThanJust, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01FF
    // "[f000]븉\u0001\u0001You lead and I'll follow![f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NsCastle2_Text_LeadIllFollow, 0, 0, 0
    MessageWindowCloseAll
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0176
    PlayerSetSpecialSequence 1

L_0176:
    ActorCommandExec 255, NsCastle2_Movement_NIntroduction_Player_1
    ActorCommandWait
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    WorkSet 0x8000, 0
    WorkSet 0x8001, 1
    WorkSet 0x8002, 1
    WorkSet 0x8003, 0
    WorkSet 0x8004, 10537
    RTCallGlobal SCRIPT_ID(ActorPair_Global_Start)
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    WorkSetConst EVENT_WORK_LOCAL_0F, 0
    WorkSetConst EVENT_WORK_NS_CASTLE_4_ENTER_CASTLE_STATE, 1
    WorkSetConst EVENT_WORK_NS_CASTLE_5_N_DRAGON_SCENE_STATE, 1
    FlagSet EVENT_FLAG_NS_CASTLE_2_HIDE_N_INTRODUCTION
    VMStackPushFlag EVENT_FLAG_NS_CASTLE_SEEN_N_STORY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01F9
    WorkSetConst EVENT_WORK_NS_CASTLE_FOLLOW_N_STATE, 1

L_01F9:
    VMJump L_021D

L_01FF:
    // "[f000]븉\u0001\u0001Fine...\nI'll be waiting here for you, then.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NsCastle2_Text_FineIllWaitingHere, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 255, NsCastle2_Movement_NIntroduction_Player_2
    ActorCommandWait
    WorkSetConst EVENT_WORK_LOCAL_0F, 1

L_021D:
    VMReturn

L_021F:
    WordSetPlayerName 0
    PlayerGetDirection 0x8020
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_024F
    ActorCommandExec 255, NsCastle2_Movement_NIntroduction_Player_3
    ActorCommandExec 254, NsCastle2_Movement_NIntroduction_Npc254_1
    VMJump L_02B1

L_024F:
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0278
    ActorCommandExec 255, NsCastle2_Movement_NIntroduction_Npc0_1
    ActorCommandExec 254, NsCastle2_Movement_NIntroduction_Npc254_2
    VMJump L_02B1

L_0278:
    VMStackPush 0x8020
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02A1
    ActorCommandExec 255, NsCastle2_Movement_NIntroduction_Npc0_2
    ActorCommandExec 254, NsCastle2_Movement_NIntroduction_Npc254_3
    VMJump L_02B1

L_02A1:
    ActorCommandExec 255, NsCastle2_Movement_NIntroduction_Player_4
    ActorCommandExec 254, NsCastle2_Movement_NIntroduction_Npc254_4

L_02B1:
    ActorCommandWait
    // "[f000]븉\u0001\u0001What?[f000]븁\u0000\nYou're leaving at a time like this?[f000]븁\u0000\nMy formula didn't account\nfor this variable...[f000]븉\u0001\u0000"
    ActorMessage MSGFILE_SCRIPT, NsCastle2_Text_WhatYoureLeavingTime, 254, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_033E
    // "[f000]븉\u0001\u0001Fine...\nI'll be waiting here for you, then.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NsCastle2_Text_FineIllWaitingHere, 254, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 10537
    WorkSet 0x8001, 0
    RTCallGlobal SCRIPT_ID(ActorPair_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    ActorWalkRoute 254, 12, 14, 0, 8, 0
    ActorCommandWait
    ActorCommandExec 254, NsCastle2_Movement_NIntroduction_Npc0_1
    ActorCommandExec 255, NsCastle2_Movement_NIntroduction_Player_2
    ActorCommandWait
    FlagReset EVENT_FLAG_NS_CASTLE_2_HIDE_N_INTRODUCTION
    ActorAdd 0
    ActorDelete 254
    WorkSetConst EVENT_WORK_NS_CASTLE_5_N_DRAGON_SCENE_STATE, 0
    VMJump L_035C

L_033E:
    // "[f000]븉\u0001\u0001Fine...\nThen take me to the deepest chamber.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NsCastle2_Text_FineThenTakeDeepest, 254, 0, 0
    MessageWindowCloseAll
    ActorPairSetMoveEnable 1
    ActorCommandExec 255, NsCastle2_Movement_NIntroduction_Player_1
    ActorCommandWait
    ActorPairSetMoveEnable 0

L_035C:
    VMReturn

NsCastle2_Trigger_NothingMore:
    ActorsPauseAll
    PlayerGetDirection 0x8020
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_038D
    ActorCommandExec 255, NsCastle2_Movement_NIntroduction_Player_3
    ActorCommandExec 254, NsCastle2_Movement_NIntroduction_Npc254_1
    VMJump L_03EF

L_038D:
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03B6
    ActorCommandExec 255, NsCastle2_Movement_NIntroduction_Npc0_1
    ActorCommandExec 254, NsCastle2_Movement_NIntroduction_Npc254_2
    VMJump L_03EF

L_03B6:
    VMStackPush 0x8020
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03DF
    ActorCommandExec 255, NsCastle2_Movement_NIntroduction_Npc0_2
    ActorCommandExec 254, NsCastle2_Movement_NIntroduction_Npc254_3
    VMJump L_03EF

L_03DF:
    ActorCommandExec 255, NsCastle2_Movement_NIntroduction_Player_4
    ActorCommandExec 254, NsCastle2_Movement_NIntroduction_Npc254_4

L_03EF:
    ActorCommandWait
    // "[f000]븉\u0001\u0001There's nothing more of interest there.\nLet's keep moving.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NsCastle2_Text_TheresNothingMoreInterest, 254, 0, 0
    MessageWindowCloseAll
    ActorPairSetMoveEnable 1
    ActorCommandExec 255, NsCastle2_Movement_NothingMore_Player
    ActorCommandWait
    ActorPairSetMoveEnable 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NsCastle2_Init_FollowN:
    ActorsPauseAll
    ActorCommandExec 255, NsCastle2_Movement_NIntroduction_Npc0_1
    ActorCommandWait
    // "[f000]븉\u0001\u0001You lead and I'll follow![f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NsCastle2_Text_LeadIllFollow, 0, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    WorkSet 0x8000, 0
    WorkSet 0x8001, 1
    WorkSet 0x8002, 1
    WorkSet 0x8003, 0
    WorkSet 0x8004, 10537
    RTCallGlobal SCRIPT_ID(ActorPair_Global_Start)
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    ActorPairSetMoveEnable 1
    ActorCommandExec 255, NsCastle2_Movement_NothingMore_Player
    ActorCommandWait
    ActorPairSetMoveEnable 0
    WorkSetConst EVENT_WORK_NS_CASTLE_FOLLOW_N_STATE, 3
    FlagSet EVENT_FLAG_NS_CASTLE_2_HIDE_N_INTRODUCTION
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

NsCastle2_Movement_NothingMore_Player:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

NsCastle2_Movement_NIntroduction_Player_1:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

NsCastle2_Movement_NIntroduction_Player_2:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

NsCastle2_Movement_NIntroduction_Npc254_4:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

NsCastle2_Movement_NIntroduction_Npc254_1:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

NsCastle2_Movement_NIntroduction_Npc254_3:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

NsCastle2_Movement_NIntroduction_Npc254_2:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

NsCastle2_Movement_NIntroduction_Player_3:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

NsCastle2_Movement_NIntroduction_Player_4:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

NsCastle2_Movement_NIntroduction_Npc0_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

NsCastle2_Movement_NIntroduction_Npc0_2:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
