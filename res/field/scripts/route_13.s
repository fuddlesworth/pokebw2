#include "asm/field_script.inc"
#include "text/script/route_13.h"

    ScriptEntry Route13_Sign_Route13
    ScriptEntry Route13_Sign_Route13Second
    ScriptEntry Route13_Sign_TrainerTips
    ScriptEntry Route13_Trigger_CobalionCry
    ScriptEntry Route13_Npc_CobalionBattle
    ScriptEntry Route13_Npc_AceTrainerTreasure
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

Route13_Sign_Route13:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 13"
    MessagePlaceSign Route13_Text_Route13, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route13_Sign_Route13Second:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 13"
    MessagePlaceSign Route13_Text_Route13_2, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route13_Sign_TrainerTips:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips!\n[f000]븁\u0000\nChange your type on the Trainer Card\nto change how other players see you.[f000]븁\u0000\nYou'll look different to others in the\nUnion Room and the Tag Log![f000]븁\u0000\nMatch it with your introduction or\ncharacter to show your individuality!"
    MessagePlaceSign Route13_Text_TrainerTipsChangeType, 0
    MessagePlaceSignClose
    FlagSet EVENT_FLAG_READ_TRAINER_TIPS_ROUTE_13
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route13_Trigger_CobalionCry:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    ActorCommandExec 255, Route13_Movement_CobalionCry_Player
    ActorCommandWait
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x2ac8000, 0, 0xbe8000, 32
    EvCameraWait
    VMStackPush 0x8022
    VMStackPushConst 187
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00CB
    ActorCommandExec 21, Route13_Movement_CobalionCry_Npc21
    ActorCommandWait

L_00CB:
    PVPlay 638, 0
    // "Kawbraa!"
    ScreamMessage Route13_Text_Kawbraa, 1
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    EvCameraMoveToDefault 32
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    WorkSetConst EVENT_WORK_ROUTE_13_COBALION_CRY_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route13_Npc_CobalionBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 638, 0
    // "Kawbraa!"
    ScreamMessage Route13_Text_Kawbraa, 1
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    VMStackPushFlag EVENT_FLAG_ROUTE_13_COBALION_ENCOUNTERED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_013E
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8023, 1
    CallWildBattle 638, 45, 0x8023
    WorkSetConst 0x8023, 0
    VMJump L_0158

L_013E:
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8024, 1
    CallWildBattle 638, 65, 0x8024
    WorkSetConst 0x8024, 0

L_0158:
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0183
    FlagSet EVENT_FLAG_ROUTE_13_HIDE_COBALION
    FlagSet EVENT_FLAG_ROUTE_13_COBALION_ENCOUNTERED
    ActorDelete 21
    CallWildBattleEnd
    VMJump L_0185

L_0183:
    CallWildLose

L_0185:
    WildBattleGetResult 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_019C
    VMJump L_01A6

L_019C:
    FlagSet EVENT_FLAG_ROUTE_13_COBALION_BATTLE_DONE
    VMJump L_01CC

L_01A6:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_01C6
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_01C6
    VMJump L_01CC

L_01C6:
    VMJump L_01CC

L_01CC:
    VMStackPushFlag EVENT_FLAG_ROUTE_13_COBALION_BATTLE_DONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01E9
    // "Cobalion ran away\nbeyond the road..."
    SystemMessage Route13_Text_CobalionRanAwayBeyond, 2
    LastKeyWait
    SystemMessageClose

L_01E9:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route13_Npc_AceTrainerTreasure:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_ROUTE_13_RECEIVED_ACE_TRAINER_TREASURE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0238
    // "What am I doing?\nI'm hunting for TREASURE![f000]븁\u0000\nTreasure hunting is fun. Sometimes things\nare buried in the sand dunes.[f000]븁\u0000\nActually, I just found something![f000]븁\u0000\nBut it's the same one as I found before,\nso I will give this to you.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route13_Text_WhatAmDoingIm, 0, 0
    MessageWindowCloseAll
    VMCall L_0289
    // "I'll be hunting for treasure here\ntomorrow, too.[f000]븁\u0000\nI may find something, so if you have\ntime, stop by.[f000]븁\u0000\nI don't find as many things\nas I used to, though..."
    ParentActorMessage MSGFILE_SCRIPT, Route13_Text_IllHuntingTreasureHere, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_DAILY_ROUTE_13_ACE_TRAINER_TREASURE
    FlagSet EVENT_FLAG_ROUTE_13_RECEIVED_ACE_TRAINER_TREASURE
    VMJump L_0283

L_0238:
    VMStackPushFlag EVENT_FLAG_DAILY_ROUTE_13_ACE_TRAINER_TREASURE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0275
    // "I just found a treasure.[f000]븁\u0000\nBut it's the same one as I found before,\nso I'll give you this one.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route13_Text_JustFoundTreasureBut, 0, 0
    MessageWindowCloseAll
    VMCall L_0289
    // "I'll be hunting for treasure here\ntomorrow, too.[f000]븁\u0000\nI may find something, so if you have\ntime, stop by.[f000]븁\u0000\nI don't find as many things\nas I used to, though..."
    ParentActorMessage MSGFILE_SCRIPT, Route13_Text_IllHuntingTreasureHere, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_DAILY_ROUTE_13_ACE_TRAINER_TREASURE
    VMJump L_0283

L_0275:
    // "I'll be hunting for treasure here\ntomorrow, too.[f000]븁\u0000\nI may find something, so if you have\ntime, stop by.[f000]븁\u0000\nI don't find as many things\nas I used to, though..."
    ParentActorMessage MSGFILE_SCRIPT, Route13_Text_IllHuntingTreasureHere, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0283:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0289:
    WorkSetConst 0x8025, 0
    Random 0x8025, 5
    WorkCmpConst 0x8025, 0
    VMJumpIf CMP_EQ, L_02A8
    VMJump L_02CE

L_02A8:
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 65
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_03B2

L_02CE:
    WorkCmpConst 0x8025, 1
    VMJumpIf CMP_EQ, L_02E1
    VMJump L_0307

L_02E1:
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 66
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_03B2

L_0307:
    WorkCmpConst 0x8025, 2
    VMJumpIf CMP_EQ, L_031A
    VMJump L_0340

L_031A:
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 67
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_03B2

L_0340:
    WorkCmpConst 0x8025, 3
    VMJumpIf CMP_EQ, L_0353
    VMJump L_0379

L_0353:
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 68
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_03B2

L_0379:
    WorkCmpConst 0x8025, 4
    VMJumpIf CMP_EQ, L_038C
    VMJump L_03B2

L_038C:
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 69
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_03B2

L_03B2:
    VMReturn

Route13_Movement_CobalionCry_Player:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Route13_Movement_CobalionCry_Npc21:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
