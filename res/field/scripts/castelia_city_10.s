#include "asm/field_script.inc"
#include "text/script/castelia_city_10.h"

    ScriptEntry CasteliaCity10_Npc_FerryAttendant
    ScriptEntry CasteliaCity10_Init_ArriveByShip
    ScriptEntry CasteliaCity10_Event_ShowPlaceName
    ScriptEntry CasteliaCity10_Npc_PersonCantStand
    ScriptEntry CasteliaCity10_Npc_GentlemanSailingShip
    ScriptEntry CasteliaCity10_Init_Load
    ScriptEntry CasteliaCity10_Init_Setup
    ScriptEntry CasteliaCity10_Init_Enter
    ScriptEntriesEnd

CasteliaCity10_Init_Setup:
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    RTCGetDate 0x8020, 0x8021
    WorkCmpConst 0x8021, 2
    VMJumpIf CMP_EQ, L_00C9
    WorkCmpConst 0x8021, 3
    VMJumpIf CMP_EQ, L_00C9
    WorkCmpConst 0x8021, 5
    VMJumpIf CMP_EQ, L_00C9
    WorkCmpConst 0x8021, 7
    VMJumpIf CMP_EQ, L_00C9
    WorkCmpConst 0x8021, 11
    VMJumpIf CMP_EQ, L_00C9
    WorkCmpConst 0x8021, 13
    VMJumpIf CMP_EQ, L_00C9
    WorkCmpConst 0x8021, 17
    VMJumpIf CMP_EQ, L_00C9
    WorkCmpConst 0x8021, 19
    VMJumpIf CMP_EQ, L_00C9
    WorkCmpConst 0x8021, 23
    VMJumpIf CMP_EQ, L_00C9
    WorkCmpConst 0x8021, 29
    VMJumpIf CMP_EQ, L_00C9
    WorkCmpConst 0x8021, 31
    VMJumpIf CMP_EQ, L_00C9
    VMJump L_00D5

L_00C9:
    WorkSetConst EVENT_WORK_LOCAL_01, 1
    VMJump L_00DB

L_00D5:
    WorkSetConst EVENT_WORK_LOCAL_01, 0

L_00DB:
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8020, 0
    VMHalt

CasteliaCity10_Init_Load:
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0106
    BMSetVisible 8, 0, 10, 0

L_0106:
    VMHalt

CasteliaCity10_Init_Enter:
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0125
    BMSetVisible 8, 0, 10, 0

L_0125:
    VMHalt

CasteliaCity10_Init_ArriveByShip:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    CallPlaceNameDisplay
    VMSleep 70
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    // "Everyone, we've arrived at\nCastelia City![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity10_Text_EveryoneWeveArrivedCastelia, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, CasteliaCity10_Movement_ArriveByShip_Npc1_1
    ActorCommandExec 255, CasteliaCity10_Movement_ArriveByShip_Npc1_1
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: So this is Castelia City...\nIt's much bigger than I'd heard![f000]븁\u0000\nBut, it doesn't matter![f000]븁\u0000\nI'm going to find Team Plasma\nno matter where they run![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity10_Text_CasteliaCityItsMuch, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, CasteliaCity10_Movement_ArriveByShip_Npc1_2
    ActorCommandWait
    // "Oh yeah. [f000]Ā\u0001\u0000![f000]븁\u0000\nHere, let's register each other's\nXtransceiver number.[f000]븁\u0000\nWe didn't even need to in Aspertia.\nWe could see each other anytime![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity10_Text_OhYeahHereLets, 1, 0, 0
    MessageWindowCloseAll
    SEPlay SEQ_SE_SW_LC_NO
    SEWait
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9467, 0, 0x17b000, 0x136000, 0, 0x98000, 56
    ActorWalkRoute 1, 16, 9, 1, 8, 0
    ActorCommandExec 255, CasteliaCity10_Movement_ArriveByShip_Player
    ActorCommandWait
    EvCameraWait
    // "That's a strange ship.\nA sailing ship in this day and age?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity10_Text_ThatsStrangeShipSailing, 1, 0, 0
    MessageWindowCloseAll
    EvCameraMoveToDefault 56
    ActorCommandExec 1, CasteliaCity10_Movement_ArriveByShip_Npc1_3
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 1
    SEWait
    HollowRivalSetFlag 1
    WorkSetConst EVENT_WORK_CASTELIA_CITY_10_ARRIVE_BY_SHIP_STATE, 2
    WorkSetConst EVENT_WORK_CASTELIA_CITY_WELCOME_STATE, 1
    FlagSet EVENT_FLAG_CASTELIA_CITY_10_HIDE_RIVAL_PASSERBY
    HollowRivalSetValue 1, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

CasteliaCity10_Movement_ArriveByShip_Npc1_3:
    Move MOVEMENT_WALK_UP_8F, 10
    MoveEnd

CasteliaCity10_Npc_FerryAttendant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "What can I do for you?\nWould you like to sail to Virbank City?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity10_Text_WhatCanWouldLike, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0263
    // "Of course!\nPlease, step this way![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity10_Text_CoursePleaseStepWay, 0, 0, 0
    MessageWindowCloseAll
    FadeOutBlackQ
    FadeWait
    RTReserveScript SCRIPT_ID(VirbankCity5_Event_FadeIn)
    MapChangeCore ZONE_VIRBANK_CITY_5, 6, 0, 5, 1
    VMJump L_0273

L_0263:
    // "OK then! Please come talk to me\nwhenever you'd like to board!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity10_Text_OkThenPleaseCome, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0273:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

CasteliaCity10_Movement_ArriveByShip_Npc1_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

CasteliaCity10_Movement_ArriveByShip_Npc1_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

CasteliaCity10_Movement_ArriveByShip_Player:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

CasteliaCity10_Event_ShowPlaceName:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    VMStackPush EVENT_WORK_CASTELIA_CITY_10_ARRIVE_BY_SHIP_STATE
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_030B
    CallPlaceNameDisplay
    DebugPrint 22

L_030B:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity10_Npc_PersonCantStand:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When you just can't stand it anymore,\nscream at the ocean!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity10_Text_WhenJustCantStand, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity10_Npc_GentlemanSailingShip:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_ARRIVED_DRIFTVEIL_CITY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_035C
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "That black sailing ship...\nWhat could it be?"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity10_Text_BlackSailingShipWhat, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0370

L_035C:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "That black sailing ship...\nWhat could it have been?"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity10_Text_BlackSailingShipWhat_2, 0, 0
    LastKeyWait
    ActorMessageClose

L_0370:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
