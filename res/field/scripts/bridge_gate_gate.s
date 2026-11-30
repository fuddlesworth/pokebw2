#include "asm/field_script.inc"
#include "text/script/bridge_gate_gate.h"

    ScriptEntry BridgeGateGate_Bg_GateBoard
    ScriptEntry BridgeGateGate_Npc_GateAttendant
    ScriptEntry BridgeGateGate_Npc_BackersF
    ScriptEntry BridgeGateGate_Npc_Worker
    ScriptEntry BridgeGateGate_Trigger_BridgeBlocked
    ScriptEntry BridgeGateGate_Npc_ClerkChat
    ScriptEntry BridgeGateGate_Npc_HarlequinHunt
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

BridgeGateGate_Bg_GateBoard:
    ActorsPauseAll
    GimmickGateViewBoard 36
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate_Npc_GateAttendant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hello! If you cross the Skyarrow Bridge\nfrom this side, you will reach[f000]븀\u0000\nPinwheel Forest and Nacrene City."
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate_Text_HelloIfCrossSkyarrow, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate_Npc_BackersF:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0087
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I walked so far! My legs are sore!\n...Um, you don't have to look."
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate_Text_WalkedFarLegsSore, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_009B

L_0087:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Skyarrow Bridge has\nbeen around for a long time."
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate_Text_SkyarrowBridgeHasBeen, 0, 0
    LastKeyWait
    ActorMessageClose

L_009B:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate_Npc_Worker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "We're inspecting the Skyarrow Bridge\nto make sure it's strong enough.[f000]븁\u0000\nThis is the first inspection in a few\nyears, so it may take a while.[f000]븀\u0000\nPlease wait. Thank you."
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate_Text_WereInspectingSkyarrowBridge, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate_Trigger_BridgeBlocked:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    ActorCommandExec 1, BridgeGateGate_Movement_BridgeBlocked_Worker44_1
    ActorCommandWait
    VMStackPush 0x8021
    VMStackPushConst 8
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00FE
    ActorCommandExec 1, BridgeGateGate_Movement_BridgeBlocked_Worker44_2
    VMSleep 8
    ActorCommandExec 255, BridgeGateGate_Movement_BridgeBlocked_Player_1
    ActorCommandWait
    VMJump L_0127

L_00FE:
    VMStackPush 0x8021
    VMStackPushConst 10
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0127
    ActorCommandExec 1, BridgeGateGate_Movement_BridgeBlocked_Player_1
    VMSleep 8
    ActorCommandExec 255, BridgeGateGate_Movement_BridgeBlocked_Worker44_2
    ActorCommandWait

L_0127:
    // "Please wait to cross.[f000]븁\u0000\nWe're inspecting the Skyarrow Bridge\nto make sure it's strong enough.[f000]븁\u0000\nThis is the first inspection in a few\nyears, so it may take a while.[f000]븀\u0000\nThank you for your patience.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, BridgeGateGate_Text_PleaseWaitCrossWere, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 255, BridgeGateGate_Movement_BridgeBlocked_Player_2
    VMSleep 8
    ActorCommandExec 1, BridgeGateGate_Movement_BridgeBlocked_Worker44_3
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate_Npc_ClerkChat:
    ActorsPauseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    VMStackPush 0x8005
    VMStackPush 0x8006
    WorkSet 0x8000, 217
    WorkSet 0x8001, 1
    WorkSet 0x8002, 442
    WorkSet 0x8003, 5
    WorkSet 0x8004, 6
    WorkSet 0x8005, 6
    RTGetTextFile 0x8006
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpaceFlag)
    VMStackPop 0x8006
    VMStackPop 0x8005
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate_Npc_HarlequinHunt:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_CASTELIA_CITY_WELCOME_STATE
    VMStackPushConst 6
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_032C
    // "Free-for-all! It's the Castelia\nHarlequin Hunt! You haven't visited...[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate_Text_FreeAllItsCastelia, 0, 0
    VMStackPush EVENT_WORK_CASTELIA_CITY_WELCOME_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_023B
    // "You still need to visit\nthis many places: Wow! Zero![f000]븁\u0000\nThat means you've completed\nthe Castelia Harlequin Hunt![f000]븁\u0000\nCongratulations!\nThis is a small commemorative gift![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate_Text_StillNeedVisitMany_2, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 50
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "The Castelia Harlequin Hunt is a way\nto make more people love Castelia City![f000]븁\u0000\nThat's why we generously gave you a\nBicycle at the beginning. It's the best[f000]븀\u0000\nway to get around Castelia City![f000]븁\u0000\nKeep loving Castelia City![f000]븁\u0000\nCastelia City, Castelia City,\nCastelia City! ♪ Here we go! ♪"
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate_Text_CasteliaHarlequinHuntWay, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_CASTELIA_CITY_WELCOME_STATE, 6
    VMJump L_0326

L_023B:
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0

L_0247:
    VMStackPush 0x8024
    VMStackPushConst 3
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0311
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_FOUND_HARLEQUIN_MEDAL_OFFICE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0295
    // "The Medal Office![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, BridgeGateGate_Text_MedalOffice, 4, 0, 0
    WorkAdd 0x8023, 1
    VMJump L_0305

L_0295:
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_FOUND_HARLEQUIN_CASTELIA_CITY_13_STATISTICS
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_02D0
    // "Passerby Analytics HQ![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, BridgeGateGate_Text_PasserbyAnalyticsHq, 4, 0, 0
    WorkAdd 0x8023, 1
    VMJump L_0305

L_02D0:
    VMStackPush 0x8024
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_FOUND_HARLEQUIN_CASTELIA_CITY_15_COMPANY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0305
    // "The Battle Company![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, BridgeGateGate_Text_BattleCompany, 4, 0, 0
    WorkAdd 0x8023, 1

L_0305:
    WorkAdd 0x8024, 1
    VMJump L_0247

L_0311:
    WordSetNumber 0, 0x8023, 1
    // "You still need to visit\nthis many places: [f000]Ȁ\u0001\u0000![f000]븁\u0000\nSo explore Castelia City, and enjoy\nthe Castelia Harlequin Hunt!"
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate_Text_StillNeedVisitMany, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0326:
    VMJump L_033A

L_032C:
    // "The Castelia Harlequin Hunt is a way\nto make more people love Castelia City![f000]븁\u0000\nThat's why we generously gave you a\nBicycle at the beginning. It's the best[f000]븀\u0000\nway to get around Castelia City![f000]븁\u0000\nKeep loving Castelia City![f000]븁\u0000\nCastelia City, Castelia City,\nCastelia City! ♪ Here we go! ♪"
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate_Text_CasteliaHarlequinHuntWay, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_033A:
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate_Movement_BridgeBlocked_Player_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

BridgeGateGate_Movement_BridgeBlocked_Worker44_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

BridgeGateGate_Movement_BridgeBlocked_Worker44_3:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

BridgeGateGate_Movement_BridgeBlocked_Player_2:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

BridgeGateGate_Movement_BridgeBlocked_Worker44_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
