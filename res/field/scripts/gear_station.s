#include "asm/field_script.inc"
#include "text/script/gear_station.h"

// Script plugin 1, from the zones that use this file

    ScriptEntry GearStation_Npc_DepotAgentA
    ScriptEntry GearStation_Npc_DepotAgentB
    ScriptEntry GearStation_Npc_BlackBelt
    ScriptEntry GearStation_Trigger_WarpToNimbasa
    ScriptEntry GearStation_Init_PlaceName
    ScriptEntry GearStation_Npc_TrendPhrase
    ScriptEntry GearStation_Bg_UnderConstruction
    ScriptEntry GearStation_Sign_PlatformSingle
    ScriptEntry GearStation_Sign_PlatformDouble
    ScriptEntry GearStation_Sign_PlatformMulti
    ScriptEntry GearStation_Sign_PlatformWiFi
    ScriptEntry GearStation_Sign_PlatformSuperSingle
    ScriptEntry GearStation_Sign_PlatformSuperDouble
    ScriptEntry GearStation_Sign_PlatformSuperMulti
    ScriptEntry GearStation_Sign_PlatformAnvilleTown
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0

GearStation_Init_PlaceName:
    ActorsPauseAll
    CallPlaceNameDisplay
    ActorCommandExec 255, GearStation_Movement_PlaceName_Player
    ActorCommandWait
    PlayerSetRailPosition 2, 0, 1
    WorkSetConst EVENT_WORK_GEAR_STATION_PLACE_NAME_STATE, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation_Movement_PlaceName_Player:
    Move MOVEMENT_WALK_LEFT_8F, 10
    MoveEnd

GearStation_Trigger_WarpToNimbasa:
    ActorsPauseAll
    PlayerSetRailPosition 6, 0, 0
    ActorCommandExec 255, GearStation_Movement_WarpToNimbasa_Player
    ActorCommandWait
    RTReserveScript SCRIPT_ID(NimbasaCity_Event_PlaceName)
    LensFlareRequest
    MapChangeWarp ZONE_NIMBASA_CITY, 422, 459, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

GearStation_Movement_WarpToNimbasa_Player:
    Move MOVEMENT_WALK_RIGHT_8F, 8
    MoveEnd

GearStation_Npc_DepotAgentA:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You can take the Battle Subway from\nGear Station!"
    ParentActorMessage MSGFILE_SCRIPT, GearStation_Text_CanTakeBattleSubway, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation_Npc_DepotAgentB:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Battle Subway is the subway\nwhere Trainers see who's strongest!"
    ParentActorMessage MSGFILE_SCRIPT, GearStation_Text_BattleSubwaySubwayWhere, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation_Npc_BlackBelt:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_010B
    // "The Battle Subway has seven lines\nin total![f000]븁\u0000\nIf you can ride a train with “Super\" in\nits name, then you're quite the Trainer!"
    ParentActorMessage MSGFILE_SCRIPT, GearStation_Text_BattleSubwayHasSeven_2, 0, 0
    VMJump L_0115

L_010B:
    // "The Battle Subway has seven lines\nin total![f000]븁\u0000\nBut I heard that the only lines you can\ntake at the beginning are the Single,[f000]븀\u0000\nDouble, or Multi Trains!"
    ParentActorMessage MSGFILE_SCRIPT, GearStation_Text_BattleSubwayHasSeven, 0, 0

L_0115:
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation_Npc_TrendPhrase:
    ActorsPauseAll
    WorkSetConst 0x8022, 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMCall L_01A6
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0152
    WorkSetConst 0x8022, 10
    VMJump L_0190

L_0152:
    DebugPrint 0x8020
    DebugPrint 0x8020
    VMStackPush 0x8020
    VMStackPushConst 65535
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0179
    WorkSetConst 0x8022, 12
    VMJump L_0188

L_0179:
    WordSetTrendName 0, 0x8020
    WorkSetConst 0x8022, 9
    DebugPrint 0x8020

L_0188:
    DebugPrint 0x8010
    DebugPrint 0x8022

L_0190:
    ActorMessage MSGFILE_SCRIPT, 0x8022, 0x8011, 4, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_01A6:
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    // "Hi, hi![f000]븁\u0000\nPlease tell me how you introduce yourself\nbefore a battle and how you feel when[f000]븀\u0000\nyou win or lose."
    ActorMessage MSGFILE_SCRIPT, GearStation_Text_HiHiPleaseTell, 0x8011, 4, 0

L_01C4:
    VMStackPush 0x8023
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0372
    ListMenuAnchorTopRight 31, 1, 0, 1, 32804
    ListMenuAdd 13, 65535, 1
    ListMenuAdd 14, 65535, 2
    ListMenuAdd 15, 65535, 3
    ListMenuAdd 16, 65535, 4
    ListMenuAdd 17, 65535, 0
    ListMenuShow
    VMStackPush 0x8024
    VMStackPushConst 65534
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0360
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_034E
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    WorkCmpConst 0x8024, 1
    VMJumpIf CMP_EQ, L_024F
    VMJump L_0261

L_024F:
    WorkSetConst 0x8026, 5
    WorkSetConst 0x8025, 0
    VMJump L_02D0

L_0261:
    WorkCmpConst 0x8024, 2
    VMJumpIf CMP_EQ, L_0274
    VMJump L_0286

L_0274:
    WorkSetConst 0x8026, 7
    WorkSetConst 0x8025, 1
    VMJump L_02D0

L_0286:
    WorkCmpConst 0x8024, 3
    VMJumpIf CMP_EQ, L_0299
    VMJump L_02AB

L_0299:
    WorkSetConst 0x8026, 6
    WorkSetConst 0x8025, 2
    VMJump L_02D0

L_02AB:
    WorkCmpConst 0x8024, 4
    VMJumpIf CMP_EQ, L_02BE
    VMJump L_02D0

L_02BE:
    WorkSetConst 0x8026, 8
    WorkSetConst 0x8025, 3
    VMJump L_02D0

L_02D0:
    ActorMessage MSGFILE_SCRIPT, 0x8026, 0x8011, 4, 0
    ActorMessageClose
    FadeOutBlackQ
    FadeWait
    FieldClose
    CallPhraseSelect 0x8025, 0x8020, 0x8021, 0x8010
    FieldOpen
    FadeInBlackQ
    FadeWait
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_033C
    // "Thanks! Will you tell me your other\nfeelings, too?"
    ActorMessage MSGFILE_SCRIPT, GearStation_Text_ThanksWillTellOther, 0x8011, 4, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0336
    WorkSetConst 0x8010, 1
    WorkSetConst 0x8023, 1

L_0336:
    VMJump L_0348

L_033C:
    WorkSetConst 0x8010, 0
    WorkSetConst 0x8023, 1

L_0348:
    VMJump L_035A

L_034E:
    WorkSetConst 0x8010, 0
    WorkSetConst 0x8023, 1

L_035A:
    VMJump L_036C

L_0360:
    WorkSetConst 0x8010, 0
    WorkSetConst 0x8023, 1

L_036C:
    VMJump L_01C4

L_0372:
    VMReturn

GearStation_Bg_UnderConstruction:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    Tool 43, 0, 0, 32784
    DebugPrint 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03AB
    // "Under Construction"
    SystemMessage GearStation_Text_UnderConstruction, 2
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_03B5

L_03AB:
    Tool 111, 0, 0, 32784

L_03B5:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation_Sign_PlatformSingle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Platform for Single Trains"
    SystemMessage GearStation_Text_PlatformSingleTrains, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation_Sign_PlatformDouble:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Platform for Double Trains"
    SystemMessage GearStation_Text_PlatformDoubleTrains, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation_Sign_PlatformMulti:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Platform for Multi Trains"
    SystemMessage GearStation_Text_PlatformMultiTrains, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation_Sign_PlatformWiFi:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Platform for Wi-Fi Trains"
    SystemMessage GearStation_Text_PlatformWiFiTrains, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation_Sign_PlatformSuperSingle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Platform for Super Single Trains"
    SystemMessage GearStation_Text_PlatformSuperSingleTrains, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation_Sign_PlatformSuperDouble:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Platform for Super Double Trains"
    SystemMessage GearStation_Text_PlatformSuperDoubleTrains, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation_Sign_PlatformSuperMulti:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Platform for Super Multi Trains"
    SystemMessage GearStation_Text_PlatformSuperMultiTrains, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

GearStation_Sign_PlatformAnvilleTown:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Platform for Trains to Anville Town"
    SystemMessage GearStation_Text_PlatformTrainsAnvilleTown, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
