#include "asm/field_script.inc"
#include "text/script/underground_ruins.h"

// Script plugin 16, from the zones that use this file

    ScriptEntry UndergroundRuins_Init_Setup
    ScriptEntry UndergroundRuins_Init_Position
    ScriptEntry UndergroundRuins_Init_Ruins
    ScriptEntry UndergroundRuins_Trigger_ChamberCutscene
    ScriptEntry UndergroundRuins_Event_ChamberCutscene
    ScriptEntry UndergroundRuins_Bg_Switch
    ScriptEntry UndergroundRuins_Npc_Psychic
    ScriptEntriesEnd

UndergroundRuins_Init_Setup:
    VMHalt

UndergroundRuins_Init_Position:
    VMCall L_0030
    VMHalt

UndergroundRuins_Init_Ruins:
    VMCall L_0030
    VMHalt

L_0030:
    VMCall L_02C8
    WorkCmpConst EVENT_WORK_LOCAL_00, 0
    VMJumpIf CMP_EQ, L_0049
    VMJump L_004F

L_0049:
    VMJump L_00C7

L_004F:
    WorkCmpConst EVENT_WORK_LOCAL_00, 1
    VMJumpIf CMP_EQ, L_0062
    VMJump L_006C

L_0062:
    ShowRuinsModel 3
    VMJump L_00C7

L_006C:
    WorkCmpConst EVENT_WORK_LOCAL_00, 2
    VMJumpIf CMP_EQ, L_007F
    VMJump L_0089

L_007F:
    ShowRuinsModel 0
    VMJump L_00C7

L_0089:
    WorkCmpConst EVENT_WORK_LOCAL_00, 3
    VMJumpIf CMP_EQ, L_009C
    VMJump L_00A6

L_009C:
    ShowRuinsModel 1
    VMJump L_00C7

L_00A6:
    WorkCmpConst EVENT_WORK_LOCAL_00, 4
    VMJumpIf CMP_EQ, L_00B9
    VMJump L_00C3

L_00B9:
    ShowRuinsModel 2
    VMJump L_00C7

L_00C3:
    ShowRuinsModel 3

L_00C7:
    VMReturn

UndergroundRuins_Trigger_ChamberCutscene:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    PlayerGetGPosition 0x8020, 0x8021
    WorkCmpConst 0x8020, 13
    VMJumpIf CMP_EQ, L_00F0
    VMJump L_00FE

L_00F0:
    ActorCommandExec 255, UndergroundRuins_Movement_ChamberCutscene_Player_1
    VMJump L_0161

L_00FE:
    WorkCmpConst 0x8020, 14
    VMJumpIf CMP_EQ, L_0111
    VMJump L_011F

L_0111:
    ActorCommandExec 255, UndergroundRuins_Movement_ChamberCutscene_Player_2
    VMJump L_0161

L_011F:
    WorkCmpConst 0x8020, 16
    VMJumpIf CMP_EQ, L_0132
    VMJump L_0140

L_0132:
    ActorCommandExec 255, UndergroundRuins_Movement_ChamberCutscene_Player_3
    VMJump L_0161

L_0140:
    WorkCmpConst 0x8020, 17
    VMJumpIf CMP_EQ, L_0153
    VMJump L_0161

L_0153:
    ActorCommandExec 255, UndergroundRuins_Movement_ChamberCutscene_Player_4
    VMJump L_0161

L_0161:
    ActorCommandWait
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 5720, 0, 0xed000, 0xf8000, 0, 0x15000, 40
    EvCameraWait
    SetRuinsAnimFrame 0
    PlayRuinsAnim 1
    SEPlay SEQ_SE_SW_RELIC_02
    VMSleep 30
    ActorCommandExec 255, UndergroundRuins_Movement_ChamberCutscene_Player_5
    VMSleep 10
    FadeOutBlack
    ActorCommandWait
    FadeWait
    EvCameraRebind
    EvCameraEnd
    VMCall L_02C8
    WorkCmpConst EVENT_WORK_LOCAL_00, 0
    VMJumpIf CMP_EQ, L_01C0
    VMJump L_01D6

L_01C0:
    RTReserveScript SCRIPT_ID(UndergroundRuins2_Event_FadeIn)
    MapChangeCore ZONE_UNDERGROUND_RUINS_2, 15, 0, 61, 0
    VMJump L_028A

L_01D6:
    WorkCmpConst EVENT_WORK_LOCAL_00, 1
    VMJumpIf CMP_EQ, L_01E9
    VMJump L_01FF

L_01E9:
    RTReserveScript SCRIPT_ID(UndergroundRuins3_Event_FadeIn)
    MapChangeCore ZONE_UNDERGROUND_RUINS_3, 15, 0, 61, 0
    VMJump L_028A

L_01FF:
    WorkCmpConst EVENT_WORK_LOCAL_00, 2
    VMJumpIf CMP_EQ, L_0212
    VMJump L_0228

L_0212:
    RTReserveScript SCRIPT_ID(RockPeakChamber_Event_FadeIn)
    MapChangeCore ZONE_ROCK_PEAK_CHAMBER, 15, 0, 61, 0
    VMJump L_028A

L_0228:
    WorkCmpConst EVENT_WORK_LOCAL_00, 3
    VMJumpIf CMP_EQ, L_023B
    VMJump L_0251

L_023B:
    RTReserveScript SCRIPT_ID(IcebergChamber_Event_FadeIn)
    MapChangeCore ZONE_ICEBERG_CHAMBER, 15, 0, 61, 0
    VMJump L_028A

L_0251:
    WorkCmpConst EVENT_WORK_LOCAL_00, 4
    VMJumpIf CMP_EQ, L_0264
    VMJump L_027A

L_0264:
    RTReserveScript SCRIPT_ID(IronChamber_Event_FadeIn)
    MapChangeCore ZONE_IRON_CHAMBER, 15, 0, 61, 0
    VMJump L_028A

L_027A:
    RTReserveScript SCRIPT_ID(UndergroundRuins2_Event_FadeIn)
    MapChangeCore ZONE_UNDERGROUND_RUINS_2, 15, 0, 61, 0

L_028A:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UndergroundRuins_Movement_ChamberCutscene_Player_5:
    Move MOVEMENT_WALK_UP_16F, 2
    MoveEnd

UndergroundRuins_Movement_ChamberCutscene_Player_1:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

UndergroundRuins_Movement_ChamberCutscene_Player_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

UndergroundRuins_Movement_ChamberCutscene_Player_3:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

UndergroundRuins_Movement_ChamberCutscene_Player_4:
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

L_02C8:
    WorkSetConst 0x8022, 0
    KeyInfoGetChamberKey 0x8022
    RTCGetTime 0x8008, 0x8009
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02F7
    WorkSetConst EVENT_WORK_LOCAL_00, 2
    VMJump L_036A

L_02F7:
    VMStackPush 0x8022
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0316
    WorkSetConst EVENT_WORK_LOCAL_00, 4
    VMJump L_036A

L_0316:
    VMStackPush 0x8022
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0335
    WorkSetConst EVENT_WORK_LOCAL_00, 3
    VMJump L_036A

L_0335:
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_GE
    VMStackPush 0x8008
    VMStackPushConst 12
    VMStackCmp CMP_LT
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0364
    WorkSetConst EVENT_WORK_LOCAL_00, 0
    VMJump L_036A

L_0364:
    WorkSetConst EVENT_WORK_LOCAL_00, 1

L_036A:
    DebugPrint EVENT_WORK_LOCAL_00
    WorkSetConst 0x8022, 0
    VMReturn

UndergroundRuins_Event_ChamberCutscene:
    ActorsPauseAll
    SetRuinsAnimFrame 1
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 5720, 0, 0xed000, 0xf8000, 0, 0x15000, 1
    EvCameraWait
    FadeInBlack
    ActorCommandExec 255, UndergroundRuins_Movement_ChamberCutscene_Player_6
    VMSleep 20
    PlayRuinsAnim 0
    SEPlay SEQ_SE_SW_RELIC_03
    ActorCommandWait
    FadeWait
    VMSleep 15
    SEStop
    EvCameraMoveToDefault 10
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

UndergroundRuins_Movement_ChamberCutscene_Player_6:
    Move MOVEMENT_WALK_DOWN_16F, 3
    MoveEnd

UndergroundRuins_Bg_Switch:
    ActorsPauseAll
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_047E
    SEPlay SEQ_SE_MESSAGE
    // "An old switch is at your feet!\nStep on it?"
    InfoMessage UndergroundRuins_Text_OldSwitchFeetStep, 2
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_047C
    WorkSetConst 0x8023, 0
    KeyInfoGetChamberKey 0x8023
    SEPlay SEQ_SE_FLD_44
    SEWait
    VMStackPush 0x8023
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0475
    InfoMessageClose
    SEPlay SEQ_SE_SW_RELIC_01
    EvCameraShake 6, 0, 3, 10, 1, 0, 1, 3
    FadeEx 3, 0, 16, 4
    FadeExWait
    ShowRuinsModel 0
    VMSleep 60
    FadeEx 3, 16, 0, 4
    FadeExWait
    // "A loud, heavy sound echoed\non the other side of the door..."
    InfoMessage UndergroundRuins_Text_LoudHeavySoundEchoed, 2
    WorkSetConst EVENT_WORK_LOCAL_01, 1
    VMJump L_047A

L_0475:
    // "Nothing seems to happen..."
    InfoMessage UndergroundRuins_Text_NothingSeemsHappen, 2

L_047A:
    LastKeyWait

L_047C:
    InfoMessageClose

L_047E:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UndergroundRuins_Npc_Psychic:
    ActorsPauseAll
    RTCGetTime 0x8008, 0x8009
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_GE
    VMStackPush 0x8008
    VMStackPushConst 12
    VMStackCmp CMP_LT
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_04C9
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "What is going on\nwith this door?[f000]븁\u0000\nIt leads to a different place\ndepending on whether the[f000]븀\u0000\nsun is up or not!"
    ParentActorMessage MSGFILE_SCRIPT, UndergroundRuins_Text_WhatGoingDoorLeads, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_04DD

L_04C9:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "What is going on\nwith this door?[f000]븁\u0000\nIt leads to a different place\ndepending on whether the[f000]븀\u0000\nmoon is out or not!"
    ParentActorMessage MSGFILE_SCRIPT, UndergroundRuins_Text_WhatGoingDoorLeads_2, 0, 0
    LastKeyWait
    ActorMessageClose

L_04DD:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
