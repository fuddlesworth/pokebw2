#include "asm/field_script.inc"
#include "text/script/global_world_tournament_match.h"

// Script plugin 7, from the only plugin whose commands it decodes with

    ScriptEntry WorldTournamentMatch_Global_WarpOut
    ScriptEntry WorldTournamentMatch_Global_CameraIntro
    ScriptEntry WorldTournamentMatch_Global_Announcer
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8028, 0
    WorkSetConst 0x8029, 0
    WorkSetConst 0x802a, 0
    WorkSetConst 0x802b, 0
    WorkSetConst 0x802c, 0

WorldTournamentMatch_Global_WarpOut:
    ActorsPauseAll
    VMCall L_0256
    VMStackPush 0x8027
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_008F
    GetTournament 0x8010
    BroadcastGameBeacon 11, 0x8010, 0
    VMCall L_0139
    VMJump L_0131

L_008F:
    GetTournament 0x8010
    BroadcastGameBeacon 10, 0x8010, 1
    VMCall L_053D
    VMStackPush 0x8027
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_00CC
    GetTournament 0x8010
    BroadcastGameBeacon 11, 0x8010, 1
    VMCall L_0139
    VMJump L_0131

L_00CC:
    GetTournament 0x8010
    BroadcastGameBeacon 10, 0x8010, 2
    VMCall L_07E0
    VMStackPush 0x8027
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_010F
    WorkSetConst 0x8027, 0
    VMCall L_0B14
    GetTournament 0x8010
    BroadcastGameBeacon 11, 0x8010, 2
    VMJump L_012B

L_010F:
    WorkSetConst 0x8027, 1
    VMCall L_0B14
    SetRound 5
    GetTournament 0x8010
    BroadcastGameBeacon 10, 0x8010, 3

L_012B:
    VMCall L_0139

L_0131:
    EvCameraEnd
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0139:
    BGMChangeMap
    SEStop
    RTReserveScript SCRIPT_ID(WorldTournament_Global_TournamentResult)
    GetCategory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0168
    MapChangeWarp ZONE_PWT_2, 14, 0, 1
    VMJump L_0185

L_0168:
    VMStackPush 0x8010
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0185
    MapChangeWarp ZONE_PWT_2, 16, 0, 1

L_0185:
    VMReturn

WorldTournamentMatch_Global_CameraIntro:
    ActorsPauseAll
    WorldTournament_Create
    SetTournament 4
    SetStyle 0
    SetRound 2
    MakeMatch
    GetOpponentObjCode EVENT_WORK_0x4020
    ActorNew 21, 15, 3, 251, 162, 0
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 2008, 0, 0xfd000, 0x172000, 0x2001f, 0xe7000, 1
    EvCameraWait
    VMCall L_053D
    MapChangeWarp ZONE_PWT_2, 15, 0, 1
    EvCameraEnd
    RTReserveScript SCRIPT_ID(WorldTournament_Global_TournamentResult)
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

WorldTournamentMatch_Global_Announcer:
    ActorsPauseAll
    WorldTournament_Create
    SetTournament 4
    SetStyle 0
    SetRound 3
    MakeMatch
    GetOpponentObjCode EVENT_WORK_0x4020
    ActorNew 21, 15, 3, 251, 162, 0
    VMCall L_07E0
    VMStackPush 0x8027
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0234
    WorkSetConst 0x8027, 0
    VMCall L_0B14
    VMJump L_0240

L_0234:
    WorkSetConst 0x8027, 1
    VMCall L_0B14

L_0240:
    MapChangeWarp ZONE_PWT_2, 15, 0, 1
    EvCameraEnd
    RTReserveScript SCRIPT_ID(WorldTournament_Global_TournamentResult)
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0256:
    SEPlay SEQ_SE_SW_WBT_07
    ShowTrainerList 0
    SetRound 2
    GetTournament 0x8029
    VMStackPush 0x8029
    VMStackPushConst 11
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0315
    GetOpponentObjCode EVENT_WORK_0x4020
    ActorNew 3, 15, 3, 251, 162, 0
    ActorSetGPosition 255, 42, 0, 15, 2
    ActorCommandExec 251, WorldTournamentMatch_Movement_Announcer_Npc251_1
    ActorCommandExec 255, WorldTournamentMatch_Movement_Announcer_Npc251_1
    ActorCommandWait
    ShowPortraits 3
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 3544, 0, 0xed000, 0x2ac000, 0x2001f, 0x108000, 1
    EvCameraWait
    SEPlay SEQ_SE_SW_WBT_07
    FadeInBlackQ
    FadeWait
    WordSetPlayerName 1
    // "The Driftveil Tournament\nstarts now![f000]븁\u0000\nFirst-timer [f000]Ā\u0001\u0001 enters![f000]븁\u0000"
    InfoMessage GlobalWorldTournamentMatch_Text_DriftveilTournamentStartsNow, 1
    InfoMessageClose
    ActorCommandExec 255, WorldTournamentMatch_Movement_Announcer_Player_1
    ActorCommandWait
    ActorCommandExec 255, WorldTournamentMatch_Movement_Announcer_Player_2
    EvCameraMoveTo 2008, 0, 0xfd000, 0x172000, 0x2001f, 0xe7000, 146
    ActorCommandWait
    EvCameraWait
    VMSleep 30
    VMJump L_037F

L_0315:
    GetOpponentObjCode EVENT_WORK_0x4020
    ActorNew 3, 15, 3, 251, 162, 0
    ActorCommandExec 251, WorldTournamentMatch_Movement_Announcer_Npc251_1
    ActorCommandWait
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 2008, 0, 0xfd000, 0x172000, 0x4a5bf, 0xe7000, 1
    EvCameraWait
    ShowPortraits 3
    FadeInBlack
    EvCameraMoveTo 2008, 0, 0xfd000, 0x172000, 0x2001f, 0xe7000, 48
    ActorCommandExec 255, WorldTournamentMatch_Movement_Announcer_Player_3
    EvCameraWait
    FadeWait
    ActorCommandWait
    VMSleep 30

L_037F:
    EvCameraMoveTo 3544, 0, 0xed000, 0x33000, 0x2001f, 0x108000, 60
    FadeEx 3, 0, 16, 2
    FadeExWait
    VMSleep 60
    FadeEx 3, 16, 0, 2
    FadeExWait
    ShowOpponentLine7 1
    MessageWindowCloseAll
    ActorCommandExec 251, WorldTournamentMatch_Movement_Announcer_Player_1
    ActorCommandWait
    ActorCommandExec 251, WorldTournamentMatch_Movement_Announcer_Npc251_2
    EvCameraMoveTo 2008, 0, 0xfd000, 0x172000, 0x2001f, 0xe7000, 78
    VMSleep 20
    FadeEx 3, 0, 16, 2
    FadeExWait
    SetNamePlates 0
    VMSleep 50
    FadeEx 3, 16, 0, 2
    FadeExWait
    ActorCommandWait
    EvCameraWait
    MakeOpponentParty
    VMStackPush 0x8029
    VMStackPushConst 14
    VMStackCmp CMP_EQ
    VMStackPush 0x8029
    VMStackPushConst 15
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_0436
    VMCall L_0BDD

L_0436:
    WordSetOpponentName 0
    WordSetPlayerName 1
    // "The first round!\n[f000]Ā\u0001\u0000 vs. [f000]Ā\u0001\u0001.[f000]븁\u0000"
    InfoMessage GlobalWorldTournamentMatch_Text_FirstRoundVs, 1
    InfoMessageClose
    SEPlay SEQ_SE_SW_WBT_16
    ShowPortraits 0
    VMSleep 29
    SEPlay SEQ_SE_SW_WBT_21
    VMSleep 31
    SEPlay SEQ_SE_SW_WBT_22
    VMSleep 30
    ShowOpponentLine 0, 251
    ActorMessageClose
    SEStop
    ActorCommandExec 255, WorldTournamentMatch_Movement_Announcer_Player_4
    ActorCommandExec 251, WorldTournamentMatch_Movement_Announcer_Npc251_3
    ActorCommandWait
    CallBattle 0x8027
    SEPlay SEQ_SE_SW_WBT_07
    ShowPortraits 3
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 2008, 0, 0xfd000, 0x172000, 0x2001f, 0xe7000, 1
    EvCameraWait
    FadeInBlackQ_01A8
    FadeWait
    VMStackPush 0x8027
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0519
    WordSetPlayerName 0
    SEPlay SEQ_SE_SW_WBT_02
    // "The winner of the first round is...\n[f000]Ā\u0001\u0000![f000]븁\u0000"
    ScreamMessage GlobalWorldTournamentMatch_Text_WinnerFirstRound, 1
    VMStackPush 0x8029
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8029
    VMStackPushConst 10
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_04F1
    VMCall L_0DA8

L_04F1:
    InfoMessageClose
    ShowOpponentLine 5, 251
    ActorMessageClose
    ActorCommandExec 251, WorldTournamentMatch_Movement_Announcer_Npc251_4
    ActorCommandWait
    ActorCommandExec 255, WorldTournamentMatch_Movement_Announcer_Player_5
    ActorCommandWait
    ActorDelete 251
    VMJump L_0539

L_0519:
    WordSetOpponentName 0
    SEPlay SEQ_SE_SW_WBT_02
    // "The winner of the first round is...\n[f000]Ā\u0001\u0000![f000]븁\u0000"
    ScreamMessage GlobalWorldTournamentMatch_Text_WinnerFirstRound, 1
    InfoMessageClose
    ShowOpponentLine 6, 251
    ActorMessageClose
    ActorCommandExec 255, WorldTournamentMatch_Movement_Announcer_Player_6
    ActorCommandWait

L_0539:
    EvCameraEnd
    VMReturn

L_053D:
    // "Let's check out\nthe other matches![f000]븁\u0000\nTurn your attention to\nthe giant screen![f000]븁\u0000"
    InfoMessage GlobalWorldTournamentMatch_Text_LetsCheckOutOther, 1
    InfoMessageClose
    FadeOutBlack
    SEPlay SEQ_SE_SW_WBT_20
    EvCameraMoveTo 3554, 0, 0xecf4c, 0x170000, 0x2a01f, 0x56000, 18
    FadeWait
    EvCameraWait
    ShowTrainerList 1
    SetRound 3
    GetOpponentObjCode EVENT_WORK_0x4020
    ActorNew 3, 15, 3, 251, 162, 0
    ActorSetGPosition 255, 31, 0, 15, 2
    ActorCommandExec 251, WorldTournamentMatch_Movement_Announcer_Npc251_1
    ActorCommandWait
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 2008, 0, 0xfd000, 0x172000, 0x4a5bf, 0xe7000, 1
    EvCameraWait
    ShowPortraits 3
    FadeInBlack
    SEPlay SEQ_SE_SW_WBT_02
    EvCameraMoveTo 2008, 0, 0xfd000, 0x172000, 0x2001f, 0xe7000, 30
    ActorCommandExec 255, WorldTournamentMatch_Movement_Announcer_Player_7
    EvCameraWait
    FadeWait
    WorkSetConst 0x802c, 0
    VMCall L_0E8B
    ActorCommandWait
    VMSleep 30
    EvCameraMoveTo 3544, 0, 0xed000, 0x33000, 0x2001f, 0x108000, 60
    FadeEx 3, 0, 16, 2
    FadeExWait
    VMSleep 60
    FadeEx 3, 16, 0, 2
    FadeExWait
    ShowOpponentLine7 1
    MessageWindowCloseAll
    ActorCommandExec 251, WorldTournamentMatch_Movement_Announcer_Player_1
    ActorCommandWait
    SEPlay SEQ_SE_SW_WBT_07
    ActorCommandExec 251, WorldTournamentMatch_Movement_Announcer_Npc251_5
    EvCameraMoveTo 2008, 0, 0xfd000, 0x172000, 0x2001f, 0xe7000, 78
    VMSleep 20
    FadeEx 3, 0, 16, 2
    FadeExWait
    SetNamePlates 0
    VMSleep 50
    FadeEx 3, 16, 0, 2
    FadeExWait
    WorkSetConst 0x802c, 1
    VMCall L_0E8B
    ActorCommandWait
    EvCameraWait
    MakeOpponentParty
    VMStackPush 0x8029
    VMStackPushConst 14
    VMStackCmp CMP_EQ
    VMStackPush 0x8029
    VMStackPushConst 15
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_06BB
    VMCall L_0BDD

L_06BB:
    WordSetOpponentName 0
    WordSetPlayerName 1
    VMSleep 30
    // "The second round!\n[f000]Ā\u0001\u0000 vs. [f000]Ā\u0001\u0001.[f000]븁\u0000"
    InfoMessage GlobalWorldTournamentMatch_Text_SecondRoundVs, 1
    InfoMessageClose
    SEPlay SEQ_SE_SW_WBT_16
    ShowPortraits 0
    VMSleep 29
    SEPlay SEQ_SE_SW_WBT_21
    VMSleep 31
    SEPlay SEQ_SE_SW_WBT_22
    VMSleep 30
    ShowOpponentLine 1, 251
    ActorMessageClose
    SEStop
    ActorCommandExec 255, WorldTournamentMatch_Movement_Announcer_Player_4
    ActorCommandExec 251, WorldTournamentMatch_Movement_Announcer_Npc251_3
    ActorCommandWait
    CallBattle 0x8027
    SEPlay SEQ_SE_SW_WBT_07
    ShowPortraits 3
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 2008, 0, 0xfd000, 0x172000, 0x2001f, 0xe7000, 1
    EvCameraWait
    FadeInBlackQ_01A8
    FadeWait
    SEPlay SEQ_SE_SW_WBT_02
    VMStackPush 0x8027
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_07B2
    WordSetPlayerName 0
    SEPlay SEQ_SE_SW_WBT_02
    // "The winner of the second round is...\n[f000]Ā\u0001\u0000![f000]븁\u0000"
    ScreamMessage GlobalWorldTournamentMatch_Text_WinnerSecondRound, 1
    VMStackPush 0x8029
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8029
    VMStackPushConst 10
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_077E
    VMCall L_0DA8

L_077E:
    InfoMessageClose
    SEPlay SEQ_SE_SW_WBT_17
    PlayCrowd 2
    VMSleep 60
    ShowOpponentLine 5, 251
    ActorMessageClose
    ActorCommandExec 251, WorldTournamentMatch_Movement_Announcer_Npc251_6
    ActorCommandWait
    ActorCommandExec 255, WorldTournamentMatch_Movement_Announcer_Player_8
    ActorCommandWait
    ActorDelete 251
    VMJump L_07DE

L_07B2:
    WordSetOpponentName 0
    SEPlay SEQ_SE_SW_WBT_02
    // "The winner of the second round is...\n[f000]Ā\u0001\u0000![f000]븁\u0000"
    ScreamMessage GlobalWorldTournamentMatch_Text_WinnerSecondRound, 1
    InfoMessageClose
    SEPlay SEQ_SE_SW_WBT_17
    PlayCrowd 2
    VMSleep 60
    ShowOpponentLine 6, 251
    ActorMessageClose
    ActorCommandExec 255, WorldTournamentMatch_Movement_Announcer_Player_6
    ActorCommandWait

L_07DE:
    VMReturn

L_07E0:
    // "Let's check out the other match\non the giant screen![f000]븁\u0000"
    InfoMessage GlobalWorldTournamentMatch_Text_LetsCheckOutOther_2, 1
    InfoMessageClose
    FadeOutBlack
    SEPlay SEQ_SE_SW_WBT_20
    EvCameraMoveTo 3554, 0, 0xecf4c, 0x170000, 0x2a01f, 0x56000, 18
    FadeWait
    EvCameraWait
    ShowTrainerList 2
    SetRound 4
    GetOpponentObjCode EVENT_WORK_0x4020
    ActorNew 3, 15, 3, 251, 162, 0
    ActorSetGPosition 255, 42, 0, 15, 2
    ActorCommandExec 251, WorldTournamentMatch_Movement_Announcer_Npc251_1
    ActorCommandExec 255, WorldTournamentMatch_Movement_Announcer_Npc251_1
    ActorCommandWait
    ShowPortraits 3
    SwitchLights 0, 1
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 3544, 0, 0xed000, 0x2ac000, 0x2001f, 0x108000, 1
    EvCameraWait
    SEStop
    BGMFadeOutAll 30
    FadeInBlackQ
    FadeWait
    VMSleep 30
    VMCall L_16D1
    SEPlay SEQ_SE_SW_WBT_07
    ActorCommandExec 255, WorldTournamentMatch_Movement_Announcer_Player_1
    ActorCommandWait
    SwitchLights 1, 1
    BGMChangeMap
    VMCall L_17EE
    LoadPortraitScene 0x802a, 1
    VMStackPush 0x8029
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_08B6
    VMSleep 40

L_08B6:
    SEPlay SEQ_SE_SW_WBT_01
    ActorCommandExec 255, WorldTournamentMatch_Movement_Announcer_Player_2
    EvCameraMoveTo 2008, 0, 0xfd000, 0x172000, 0x2001f, 0xe7000, 146
    VMCall L_0FEF
    ActorCommandWait
    EvCameraWait
    SEPlay SEQ_SE_SW_WBT_18
    PlayCrowd 1
    VMSleep 60
    GetTournament 0x8010
    SetTournamentNameWord 0, 0x8010
    // "[f000]Ļ\u0001\u0000!\nThe final round![f000]븀\u0000\nThe opponent is entering the arena![f000]븁\u0000"
    InfoMessage GlobalWorldTournamentMatch_Text_FinalRoundOpponentEntering, 1
    InfoMessageClose
    EvCameraMoveTo 3544, 0, 0xed000, 0x33000, 0x2001f, 0x108000, 60
    FadeEx 3, 0, 16, 2
    FadeExWait
    SetNamePlates 0
    VMSleep 60
    SwitchLights 0, 0
    SEStop
    FadeEx 3, 16, 0, 2
    FadeExWait
    ShowOpponentLine7 1
    MessageWindowCloseAll
    ActorCommandExec 251, WorldTournamentMatch_Movement_Announcer_Player_1
    ActorCommandWait
    SwitchLights 1, 0
    VMCall L_17EE
    LoadPortraitScene 0x802a, 0
    VMStackPush 0x8029
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0979
    VMSleep 40

L_0979:
    SEPlay SEQ_SE_SW_WBT_01
    ActorCommandExec 251, WorldTournamentMatch_Movement_Announcer_Npc251_7
    EvCameraMoveTo 2008, 0, 0xfd000, 0x172000, 0x2001f, 0xe7000, 146
    VMCall L_11FA
    ActorCommandWait
    EvCameraWait
    SEPlay SEQ_SE_SW_WBT_18
    PlayCrowd 0
    VMSleep 60
    MakeOpponentParty
    VMStackPush 0x8029
    VMStackPushConst 14
    VMStackCmp CMP_EQ
    VMStackPush 0x8029
    VMStackPushConst 15
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_09DE
    VMCall L_0BDD

L_09DE:
    WordSetOpponentName 0
    WordSetPlayerName 1
    // "The final round!\n[f000]Ā\u0001\u0000 vs. [f000]Ā\u0001\u0001.[f000]븁\u0000"
    InfoMessage GlobalWorldTournamentMatch_Text_FinalRoundVs, 1
    InfoMessageClose
    SEPlay SEQ_SE_SW_WBT_16
    ShowPortraits 0
    VMSleep 29
    SEPlay SEQ_SE_SW_WBT_21
    VMSleep 31
    SEPlay SEQ_SE_SW_WBT_22
    VMSleep 30
    ShowOpponentLine 2, 251
    ActorMessageClose
    SEStop
    ActorCommandExec 255, WorldTournamentMatch_Movement_Announcer_Player_4
    ActorCommandExec 251, WorldTournamentMatch_Movement_Announcer_Npc251_3
    ActorCommandWait
    SEPlay SEQ_SE_SW_WBT_19
    PlayCrowd 3
    VMSleep 30
    SEWait
    CallBattle 0x8027
    BGMFadeOutAll 1
    ShowPortraits 3
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 2008, 0, 0xfd000, 0x172000, 0x2001f, 0xe7000, 1
    EvCameraWait
    VMStackPush 0x8027
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0A78
    SetNamePlates 1
    VMJump L_0A7C

L_0A78:
    SetNamePlates 2

L_0A7C:
    FadeInBlackQ_01A8
    FadeWait
    VMReturn
    .balign 4, 0

WorldTournamentMatch_Movement_Announcer_Player_3:
    Move MOVEMENT_WALK_LEFT_8F, 6
    MoveEnd

WorldTournamentMatch_Movement_Announcer_Npc251_2:
    Move MOVEMENT_WALK_RIGHT_8F, 6
    Move MOVEMENT_WALK_RIGHT_2F, 4
    Move MOVEMENT_WALK_RIGHT_8F, 7
    MoveEnd

WorldTournamentMatch_Movement_Announcer_Npc251_4:
    Move MOVEMENT_WALK_LEFT_8F, 7
    MoveEnd

WorldTournamentMatch_Movement_Announcer_Player_5:
    Move MOVEMENT_WALK_RIGHT_8F, 7
    MoveEnd

WorldTournamentMatch_Movement_Announcer_Player_7:
    Move MOVEMENT_WALK_LEFT_8F, 6
    MoveEnd

WorldTournamentMatch_Movement_Announcer_Npc251_5:
    Move MOVEMENT_WALK_RIGHT_8F, 6
    Move MOVEMENT_WALK_RIGHT_2F, 4
    Move MOVEMENT_WALK_RIGHT_8F, 7
    MoveEnd

WorldTournamentMatch_Movement_Announcer_Npc251_6:
    Move MOVEMENT_WALK_LEFT_8F, 7
    MoveEnd

WorldTournamentMatch_Movement_Announcer_Player_8:
    Move MOVEMENT_WALK_RIGHT_8F, 7
    MoveEnd

WorldTournamentMatch_Movement_Announcer_Npc251_1:
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

WorldTournamentMatch_Movement_Announcer_Player_1:
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

WorldTournamentMatch_Movement_Announcer_Player_2:
    Move MOVEMENT_WALK_LEFT_8F, 17
    MoveEnd

WorldTournamentMatch_Movement_Announcer_Npc251_7:
    Move MOVEMENT_WALK_RIGHT_8F, 17
    MoveEnd

WorldTournamentMatch_Movement_Announcer_Player_6:
    Move MOVEMENT_WALK_RIGHT_8F, 7
    MoveEnd

WorldTournamentMatch_Movement_Announcer_Npc251_3:
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_SET_ANIM10, 1
    MoveEnd

WorldTournamentMatch_Movement_Announcer_Player_4:
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_22F_INIT, 1
    MoveEnd

L_0B14:
    // "The winner is...[f000]븁\u0000"
    InfoMessage GlobalWorldTournamentMatch_Text_Winner, 1
    InfoMessageClose
    VMSleep 30
    VMStackPush 0x8027
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0B3B
    WordSetPlayerName 0
    VMJump L_0B3E

L_0B3B:
    WordSetOpponentName 0

L_0B3E:
    SEPlay SEQ_SE_SW_WBT_15
    VMStackPush 0x8027
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0B5F
    ShowPortraits 1
    VMJump L_0B63

L_0B5F:
    ShowPortraits 2

L_0B63:
    PlayStadiumIntro
    VMSleep 80
    SEPlay SEQ_SE_SW_WBT_07
    SEPlay SEQ_SE_SW_WBT_03
    // "[f000]Ā\u0001\u0000!"
    ScreamMessage GlobalWorldTournamentMatch_Text_Empty, 1
    BGMPlay SEQ_BGM_WBT_FANFARE
    VMSleep 120
    MessageWaitAdvance
    InfoMessageClose
    VMStackPush 0x8027
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0BA1
    ShowOpponentLine 5, 251
    VMJump L_0BA7

L_0BA1:
    ShowOpponentLine 6, 251

L_0BA7:
    ActorMessageClose
    GetTournament 0x8010
    SetTournamentNameWord 0, 0x8010
    // "This concludes the\n[f000]Ļ\u0001\u0000![f000]븀\u0000\nSee you in the next tournament![f000]븁\u0000"
    InfoMessage GlobalWorldTournamentMatch_Text_ConcludesSeeNextTournament, 1
    InfoMessageClose
    VMSleep 60
    VMReturn
    WorkSetConst 0x802d, 0
    WorkSetConst 0x802e, 0
    WorkSetConst 0x802f, 0
    WorkSetConst 0x8030, 0
    WorkSetConst 0x8031, 0

L_0BDD:
    ResetPicks_1031
    // "How strong are your Pokémon\nwhen they face your own party?[f000]븁\u0000\nLet's mix them![f000]븁\u0000"
    ScreamMessage GlobalWorldTournamentMatch_Text_HowStrongPokemonWhen, 1
    SEPlay SEQ_SE_SW_WBT_01
    VMSleep 30
    MessageWindowCloseAll
    WorkSetConst 0x8030, 0
    WorkSetConst 0x8031, 2
    VMCall L_0C3C
    GetStyle 0x8010
    VMStackPush 0x8010
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0C38
    // "Let's swap another Pokémon![f000]븁\u0000"
    ScreamMessage GlobalWorldTournamentMatch_Text_LetsSwapAnotherPokemon, 1
    SEPlay SEQ_SE_SW_WBT_01
    VMSleep 30
    MessageWindowCloseAll
    WorkSetConst 0x8030, 1
    WorkSetConst 0x8031, 3
    VMCall L_0C3C

L_0C38:
    SwapPickedPokemon
    VMReturn

L_0C3C:
    RandomPick 0x8030
    WordSetOpponentName 0
    WordSetPickSpecies 1, 0x8030
    // "[f000]Ā\u0001\u0000 chose\n[f000]ā\u0001\u0001.[f000]븁\u0000"
    SystemMessage GlobalWorldTournamentMatch_Text_Chose, 1
    WorkSetConst 0x802d, 1

L_0C54:
    VMStackPush 0x802d
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0CE9
    ShowPartyList
    // "Select one Pokémon\nfrom the opponent's party."
    SystemMessage GlobalWorldTournamentMatch_Text_SelectOnePokemonFrom, 1
    ListMenuAnchorTopRight 31, 7, 0, 0, 32815
    ListPartyPokemon
    ListMenuShow
    ClosePartyList
    GetEntryCount 0x802e
    DebugPrint 0x802f
    DebugPrint 0x802e
    VMStackPush 0x802f
    VMStackPush 0x802e
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0CDD
    SetPick 0x8031, 0x802f
    WordSetPickSpecies 0, 0x8031
    // "Are you OK with [f000]ā\u0001\u0000?"
    SystemMessage GlobalWorldTournamentMatch_Text_Ok, 1
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0CD1
    WorkSetConst 0x802d, 0
    VMJump L_0CD7

L_0CD1:
    SetPick 0x8031, 0x802e

L_0CD7:
    VMJump L_0CE3

L_0CDD:
    // "You've selected\nthat Pokémon already.[f000]븁\u0000"
    SystemMessage GlobalWorldTournamentMatch_Text_YouveSelectedPokemonAlready, 1

L_0CE3:
    VMJump L_0C54

L_0CE9:
    SystemMessageClose
    // "Let's mix them![f000]븁\u0000"
    ScreamMessage GlobalWorldTournamentMatch_Text_LetsMixThem, 1
    MessageWindowCloseAll
    ActorCommandExec 251, WorldTournamentMatch_Movement_Announcer_Npc251_8
    ActorCommandExec 255, WorldTournamentMatch_Movement_Announcer_Player_9
    ActorCommandWait
    WordSetPickSpecies 0, 0x8030
    MultiMessage 56, 3, 3, 1
    WordSetPickSpecies 0, 0x8031
    MultiMessage 56, 19, 16, 2
    VMSleep 60
    MessageWindowCloseNumber 1
    MessageWindowCloseNumber 2
    ActorCommandExec 251, WorldTournamentMatch_Movement_Announcer_Npc251_9
    ActorCommandExec 255, WorldTournamentMatch_Movement_Announcer_Player_10
    ActorCommandWait
    WordSetPlayerName 0
    WordSetPickSpecies 1, 0x8030
    WordSetOpponentName 2
    WordSetPickSpecies 3, 0x8031
    // "[f000]ā\u0001\u0001 from [f000]Ā\u0001\u0000's party\nand [f000]ā\u0001\u0003 from [f000]Ā\u0001\u0002's party[f000]븀\u0000\nhave been swapped.[f000]븁\u0000"
    SystemMessage GlobalWorldTournamentMatch_Text_FromSPartyFrom, 1
    SystemMessageClose
    VMReturn
    .byte 0x28
    .byte 0x00
    .byte 0x31
    .byte 0x80
    .byte 0x00
    .byte 0x00
    .byte 0x28
    .byte 0x00
    .byte 0x30
    .byte 0x80
    .byte 0x00
    .byte 0x00
    .byte 0x28
    .byte 0x00
    .byte 0x2f
    .byte 0x80
    .byte 0x00
    .byte 0x00
    .byte 0x28
    .byte 0x00
    .byte 0x2e
    .byte 0x80
    .byte 0x00
    .byte 0x00
    .byte 0x28
    .byte 0x00
    .byte 0x2d
    .byte 0x80
    .balign 4, 0

WorldTournamentMatch_Movement_Announcer_Player_9:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

WorldTournamentMatch_Movement_Announcer_Npc251_8:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

WorldTournamentMatch_Movement_Announcer_Player_10:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

WorldTournamentMatch_Movement_Announcer_Npc251_9:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

L_0DA8:
    GetRoundRemaining 0x8010
    VMStackPush 0x8010
    VMStackPushConst 255
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0DCA
    // "In this tough tournament, where\neverybody is expected to face a[f000]븀\u0000\ntough road, we just witnessed a[f000]븀\u0000\ntotal victory! Great![f000]븁\u0000"
    ScreamMessage GlobalWorldTournamentMatch_Text_ToughTournamentWhereEverybody, 1
    VMJump L_0DFB

L_0DCA:
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0DEF
    WordSetNumber 0, 0x8010, 1
    // "[f000]Ȁ\u0001\u0000 Pokémon left![f000]븁\u0000\nCan we still call this raw power?[f000]븁\u0000"
    ScreamMessage GlobalWorldTournamentMatch_Text_PokemonLeftCanWe, 1
    VMJump L_0DFB

L_0DEF:
    WordSetNumber 0, 0x8010, 1
    // "Is this what they call raw power?\nA great victory with [f000]Ȁ\u0001\u0000 Pokémon left![f000]븁\u0000"
    ScreamMessage GlobalWorldTournamentMatch_Text_WhatTheyCallRaw, 1

L_0DFB:
    VMReturn

L_0DFD:
    GetWinCount 0, 17, 0x8020
    DebugPrint 0x8020
    VMStackPush 0x8020
    VMStackPushConst 30
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0E28
    WorkSetConst 0x8023, 99
    VMJump L_0E85

L_0E28:
    VMStackPush 0x8020
    VMStackPushConst 10
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0E47
    WorkSetConst 0x8023, 79
    VMJump L_0E85

L_0E47:
    VMStackPush 0x8020
    VMStackPushConst 5
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0E66
    WorkSetConst 0x8023, 59
    VMJump L_0E85

L_0E66:
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0E85
    WorkSetConst 0x8023, 39
    VMJump L_0E85

L_0E85:
    DebugPrint 0x8023
    VMReturn

L_0E8B:
    WorkCmpConst 0x802c, 0
    VMJumpIf CMP_EQ, L_0E9E
    VMJump L_0EAA

L_0E9E:
    VMCall L_0DFD
    VMJump L_0EC9

L_0EAA:
    WorkCmpConst 0x802c, 1
    VMJumpIf CMP_EQ, L_0EBD
    VMJump L_0EC9

L_0EBD:
    WorkSetConst 0x8023, 99
    VMJump L_0EC9

L_0EC9:
    Random 0x8021, 100
    DebugPrint 0x8021
    WorkSetConst EVENT_WORK_LOCAL_0E, 0
    WorkSetConst EVENT_WORK_LOCAL_0F, 0
    VMStackPush 0x8023
    VMStackPush 0x8021
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0F48
    WorkSetConst 0x8024, 3
    WorkSetConst 0x8025, 3
    WorkSetConst 0x8026, 1
    WorkCmpConst 0x802c, 0
    VMJumpIf CMP_EQ, L_0F17
    VMJump L_0F20

L_0F17:
    WordSetPlayerName 0
    VMJump L_0F3C

L_0F20:
    WorkCmpConst 0x802c, 1
    VMJumpIf CMP_EQ, L_0F33
    VMJump L_0F3C

L_0F33:
    WordSetOpponentName 0
    VMJump L_0F3C

L_0F3C:
    VMCall L_1405
    WorkSetConst EVENT_WORK_LOCAL_0E, 1

L_0F48:
    Random 0x8021, 100
    DebugPrint 0x8021
    VMStackPush 0x8023
    VMStackPush 0x8021
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0FBB
    WorkSetConst 0x8024, 19
    WorkSetConst 0x8025, 16
    WorkSetConst 0x8026, 2
    WorkCmpConst 0x802c, 0
    VMJumpIf CMP_EQ, L_0F8A
    VMJump L_0F93

L_0F8A:
    WordSetPlayerName 0
    VMJump L_0FAF

L_0F93:
    WorkCmpConst 0x802c, 1
    VMJumpIf CMP_EQ, L_0FA6
    VMJump L_0FAF

L_0FA6:
    WordSetOpponentName 0
    VMJump L_0FAF

L_0FAF:
    VMCall L_1405
    WorkSetConst EVENT_WORK_LOCAL_0F, 1

L_0FBB:
    VMSleep 60
    VMStackPush EVENT_WORK_LOCAL_0E
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0FD6
    MessageWindowCloseNumber 1

L_0FD6:
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0FED
    MessageWindowCloseNumber 2

L_0FED:
    VMReturn

L_0FEF:
    VMCall L_0DFD
    WordSetPlayerName 0
    Random 0x8021, 100
    VMStackPush 0x8023
    VMStackPush 0x8021
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_102F
    WorkSetConst 0x8024, 1
    WorkSetConst 0x8025, 1
    WorkSetConst 0x8026, 1
    VMCall L_156B
    WorkSetConst EVENT_WORK_LOCAL_01, 1

L_102F:
    VMSleep 20
    Random 0x8021, 100
    DebugPrint 0x8021
    VMStackPush 0x8023
    VMStackPush 0x8021
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_106E
    WorkSetConst 0x8024, 18
    WorkSetConst 0x8025, 16
    WorkSetConst 0x8026, 2
    VMCall L_156B
    WorkSetConst EVENT_WORK_LOCAL_02, 1

L_106E:
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1085
    MessageWindowCloseNumber 1

L_1085:
    VMSleep 20
    Random 0x8021, 100
    DebugPrint 0x8021
    VMStackPush 0x8023
    VMStackPush 0x8021
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_10C4
    WorkSetConst 0x8024, 1
    WorkSetConst 0x8025, 18
    WorkSetConst 0x8026, 3
    VMCall L_156B
    WorkSetConst EVENT_WORK_LOCAL_03, 1

L_10C4:
    VMStackPush EVENT_WORK_LOCAL_02
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_10DB
    MessageWindowCloseNumber 2

L_10DB:
    VMSleep 20
    Random 0x8021, 100
    DebugPrint 0x8021
    VMStackPush 0x8023
    VMStackPush 0x8021
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_111A
    WorkSetConst 0x8024, 18
    WorkSetConst 0x8025, 1
    WorkSetConst 0x8026, 4
    VMCall L_156B
    WorkSetConst EVENT_WORK_LOCAL_04, 1

L_111A:
    VMStackPush EVENT_WORK_LOCAL_03
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1131
    MessageWindowCloseNumber 3

L_1131:
    VMSleep 20
    Random 0x8021, 100
    DebugPrint 0x8021
    VMStackPush 0x8023
    VMStackPush 0x8021
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_1170
    WorkSetConst 0x8024, 1
    WorkSetConst 0x8025, 18
    WorkSetConst 0x8026, 5
    VMCall L_156B
    WorkSetConst EVENT_WORK_LOCAL_05, 1

L_1170:
    VMStackPush EVENT_WORK_LOCAL_04
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1187
    MessageWindowCloseNumber 4

L_1187:
    VMSleep 20
    Random 0x8021, 100
    DebugPrint 0x8021
    VMStackPush 0x8023
    VMStackPush 0x8021
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_11C6
    WorkSetConst 0x8024, 19
    WorkSetConst 0x8025, 1
    WorkSetConst 0x8026, 6
    VMCall L_156B
    WorkSetConst EVENT_WORK_LOCAL_06, 1

L_11C6:
    VMStackPush EVENT_WORK_LOCAL_05
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_11DD
    MessageWindowCloseNumber 5

L_11DD:
    VMSleep 20
    VMStackPush EVENT_WORK_LOCAL_06
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_11F8
    MessageWindowCloseNumber 6

L_11F8:
    VMReturn

L_11FA:
    WorkSetConst 0x8023, 99
    WordSetOpponentName 0
    Random 0x8021, 100
    VMStackPush 0x8023
    VMStackPush 0x8021
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_123E
    WorkSetConst 0x8024, 1
    WorkSetConst 0x8025, 1
    WorkSetConst 0x8026, 1
    VMCall L_156B
    VMSleep 20
    WorkSetConst EVENT_WORK_LOCAL_07, 1

L_123E:
    Random 0x8021, 100
    DebugPrint 0x8021
    VMStackPush 0x8023
    VMStackPush 0x8021
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_1279
    WorkSetConst 0x8024, 18
    WorkSetConst 0x8025, 18
    WorkSetConst 0x8026, 2
    VMCall L_156B
    WorkSetConst EVENT_WORK_LOCAL_08, 1

L_1279:
    VMStackPush EVENT_WORK_LOCAL_07
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1290
    MessageWindowCloseNumber 1

L_1290:
    VMSleep 20
    Random 0x8021, 100
    DebugPrint 0x8021
    VMStackPush 0x8023
    VMStackPush 0x8021
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_12CF
    WorkSetConst 0x8024, 18
    WorkSetConst 0x8025, 1
    WorkSetConst 0x8026, 3
    VMCall L_156B
    WorkSetConst EVENT_WORK_LOCAL_09, 1

L_12CF:
    VMStackPush EVENT_WORK_LOCAL_08
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_12E6
    MessageWindowCloseNumber 2

L_12E6:
    VMSleep 20
    Random 0x8021, 100
    DebugPrint 0x8021
    VMStackPush 0x8023
    VMStackPush 0x8021
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_1325
    WorkSetConst 0x8024, 1
    WorkSetConst 0x8025, 18
    WorkSetConst 0x8026, 4
    VMCall L_156B
    WorkSetConst EVENT_WORK_LOCAL_0A, 1

L_1325:
    VMStackPush EVENT_WORK_LOCAL_09
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_133C
    MessageWindowCloseNumber 3

L_133C:
    VMSleep 20
    Random 0x8021, 100
    DebugPrint 0x8021
    VMStackPush 0x8023
    VMStackPush 0x8021
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_137B
    WorkSetConst 0x8024, 19
    WorkSetConst 0x8025, 5
    WorkSetConst 0x8026, 5
    VMCall L_156B
    WorkSetConst EVENT_WORK_LOCAL_0B, 1

L_137B:
    VMStackPush EVENT_WORK_LOCAL_0A
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1392
    MessageWindowCloseNumber 4

L_1392:
    VMSleep 20
    Random 0x8021, 100
    DebugPrint 0x8021
    VMStackPush 0x8023
    VMStackPush 0x8021
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_13D1
    WorkSetConst 0x8024, 1
    WorkSetConst 0x8025, 19
    WorkSetConst 0x8026, 6
    VMCall L_156B
    WorkSetConst EVENT_WORK_LOCAL_0C, 1

L_13D1:
    VMStackPush EVENT_WORK_LOCAL_0B
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_13E8
    MessageWindowCloseNumber 5

L_13E8:
    VMSleep 20
    VMStackPush EVENT_WORK_LOCAL_0C
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1403
    MessageWindowCloseNumber 6

L_1403:
    VMReturn

L_1405:
    Random 0x8022, 10
    WorkCmpConst 0x8022, 0
    VMJumpIf CMP_EQ, L_141E
    VMJump L_142E

L_141E:
    MultiMessage 11, 0x8024, 0x8025, 0x8026
    VMJump L_1569

L_142E:
    WorkCmpConst 0x8022, 1
    VMJumpIf CMP_EQ, L_1441
    VMJump L_1451

L_1441:
    MultiMessage 12, 0x8024, 0x8025, 0x8026
    VMJump L_1569

L_1451:
    WorkCmpConst 0x8022, 2
    VMJumpIf CMP_EQ, L_1464
    VMJump L_1474

L_1464:
    MultiMessage 13, 0x8024, 0x8025, 0x8026
    VMJump L_1569

L_1474:
    WorkCmpConst 0x8022, 3
    VMJumpIf CMP_EQ, L_1487
    VMJump L_1497

L_1487:
    MultiMessage 14, 0x8024, 0x8025, 0x8026
    VMJump L_1569

L_1497:
    WorkCmpConst 0x8022, 4
    VMJumpIf CMP_EQ, L_14AA
    VMJump L_14BA

L_14AA:
    MultiMessage 15, 0x8024, 0x8025, 0x8026
    VMJump L_1569

L_14BA:
    WorkCmpConst 0x8022, 5
    VMJumpIf CMP_EQ, L_14CD
    VMJump L_14DD

L_14CD:
    MultiMessage 16, 0x8024, 0x8025, 0x8026
    VMJump L_1569

L_14DD:
    WorkCmpConst 0x8022, 6
    VMJumpIf CMP_EQ, L_14F0
    VMJump L_1500

L_14F0:
    MultiMessage 17, 0x8024, 0x8025, 0x8026
    VMJump L_1569

L_1500:
    WorkCmpConst 0x8022, 7
    VMJumpIf CMP_EQ, L_1513
    VMJump L_1523

L_1513:
    MultiMessage 18, 0x8024, 0x8025, 0x8026
    VMJump L_1569

L_1523:
    WorkCmpConst 0x8022, 8
    VMJumpIf CMP_EQ, L_1536
    VMJump L_1546

L_1536:
    MultiMessage 19, 0x8024, 0x8025, 0x8026
    VMJump L_1569

L_1546:
    WorkCmpConst 0x8022, 9
    VMJumpIf CMP_EQ, L_1559
    VMJump L_1569

L_1559:
    MultiMessage 20, 0x8024, 0x8025, 0x8026
    VMJump L_1569

L_1569:
    VMReturn

L_156B:
    Random 0x8022, 10
    WorkCmpConst 0x8022, 0
    VMJumpIf CMP_EQ, L_1584
    VMJump L_1594

L_1584:
    MultiMessage 21, 0x8024, 0x8025, 0x8026
    VMJump L_16CF

L_1594:
    WorkCmpConst 0x8022, 1
    VMJumpIf CMP_EQ, L_15A7
    VMJump L_15B7

L_15A7:
    MultiMessage 22, 0x8024, 0x8025, 0x8026
    VMJump L_16CF

L_15B7:
    WorkCmpConst 0x8022, 2
    VMJumpIf CMP_EQ, L_15CA
    VMJump L_15DA

L_15CA:
    MultiMessage 23, 0x8024, 0x8025, 0x8026
    VMJump L_16CF

L_15DA:
    WorkCmpConst 0x8022, 3
    VMJumpIf CMP_EQ, L_15ED
    VMJump L_15FD

L_15ED:
    MultiMessage 24, 0x8024, 0x8025, 0x8026
    VMJump L_16CF

L_15FD:
    WorkCmpConst 0x8022, 4
    VMJumpIf CMP_EQ, L_1610
    VMJump L_1620

L_1610:
    MultiMessage 25, 0x8024, 0x8025, 0x8026
    VMJump L_16CF

L_1620:
    WorkCmpConst 0x8022, 5
    VMJumpIf CMP_EQ, L_1633
    VMJump L_1643

L_1633:
    MultiMessage 26, 0x8024, 0x8025, 0x8026
    VMJump L_16CF

L_1643:
    WorkCmpConst 0x8022, 6
    VMJumpIf CMP_EQ, L_1656
    VMJump L_1666

L_1656:
    MultiMessage 27, 0x8024, 0x8025, 0x8026
    VMJump L_16CF

L_1666:
    WorkCmpConst 0x8022, 7
    VMJumpIf CMP_EQ, L_1679
    VMJump L_1689

L_1679:
    MultiMessage 28, 0x8024, 0x8025, 0x8026
    VMJump L_16CF

L_1689:
    WorkCmpConst 0x8022, 8
    VMJumpIf CMP_EQ, L_169C
    VMJump L_16AC

L_169C:
    MultiMessage 29, 0x8024, 0x8025, 0x8026
    VMJump L_16CF

L_16AC:
    WorkCmpConst 0x8022, 9
    VMJumpIf CMP_EQ, L_16BF
    VMJump L_16CF

L_16BF:
    MultiMessage 30, 0x8024, 0x8025, 0x8026
    VMJump L_16CF

L_16CF:
    VMReturn

L_16D1:
    WordSetPlayerName 0
    GetWinCount 0, 17, 0x8020
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_16FA
    // "It comes down to this match!\n[f000]Ā\u0001\u0000 enters![f000]븀\u0000\nThis would be the first title win![f000]븁\u0000"
    InfoMessage GlobalWorldTournamentMatch_Text_ComesDownMatchEnters, 1
    VMJump L_17EA

L_16FA:
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1718
    // "There are two groups who participate\nin this tournament...[f000]븀\u0000\nThe ones who've won and those[f000]븀\u0000\nwho haven't.[f000]븁\u0000\nHere comes someone who has!\n[f000]Ā\u0001\u0000 enters![f000]븁\u0000"
    InfoMessage GlobalWorldTournamentMatch_Text_ThereTwoGroupsWho, 1
    VMJump L_17EA

L_1718:
    VMStackPush 0x8020
    VMStackPushConst 100
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_1736
    // "This Trainer has achieved over\n100 victories![f000]븁\u0000\nBut the pursuit for true strength\nbeyond mere numbers continues![f000]븁\u0000\nI present you [f000]Ā\u0001\u0000![f000]븁\u0000"
    InfoMessage GlobalWorldTournamentMatch_Text_TrainerHasAchievedOver, 1
    VMJump L_17EA

L_1736:
    VMStackPush 0x8020
    VMStackPushConst 50
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_1754
    // "The one who tasted many victories\nand witnessed many lose their battles.[f000]븁\u0000\nWhat is going through the mind of\nthis amazing Trainer?[f000]븀\u0000\n[f000]Ā\u0001\u0000 enters![f000]븁\u0000"
    InfoMessage GlobalWorldTournamentMatch_Text_OneWhoTastedMany, 1
    VMJump L_17EA

L_1754:
    VMStackPush 0x8020
    VMStackPushConst 30
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_1772
    // "Call down a storm!\nGenerate a cyclone![f000]븁\u0000\nHere comes the highflyer of\nthis tournament![f000]븀\u0000\n[f000]Ā\u0001\u0000![f000]븀\u0000\nYou are the eye of the typhoon![f000]븁\u0000"
    InfoMessage GlobalWorldTournamentMatch_Text_CallDownStormGenerate, 1
    VMJump L_17EA

L_1772:
    VMStackPush 0x8020
    VMStackPushConst 20
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_1790
    // "This Trainer makes the crowds go\nmad with excitement simply by[f000]븀\u0000\nparticipating in a tournament![f000]븁\u0000\n[f000]Ā\u0001\u0000 makes\na dramatic appearance![f000]븁\u0000"
    InfoMessage GlobalWorldTournamentMatch_Text_TrainerMakesCrowdsGo, 1
    VMJump L_17EA

L_1790:
    VMStackPush 0x8020
    VMStackPushConst 10
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_17AE
    // "We need both hands to count\nhow many times this Trainer has won[f000]븀\u0000\nthe tournament![f000]븁\u0000\nStarting to have the presence of\na winner, I should say![f000]븀\u0000\nCome on down! [f000]Ā\u0001\u0000![f000]븁\u0000"
    InfoMessage GlobalWorldTournamentMatch_Text_WeNeedBothHands, 1
    VMJump L_17EA

L_17AE:
    VMStackPush 0x8020
    VMStackPushConst 5
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_17CC
    // "Recently winning a few times,\nthis Trainer is becoming popular[f000]븀\u0000\naround Driftveil City![f000]븀\u0000\nHere comes our [f000]Ā\u0001\u0000![f000]븁\u0000"
    InfoMessage GlobalWorldTournamentMatch_Text_RecentlyWinningFewTimes, 1
    VMJump L_17EA

L_17CC:
    VMStackPush 0x8020
    VMStackPushConst 2
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_17EA
    // "Go all out![f000]븁\u0000\nGet another win,\n[f000]Ā\u0001\u0000![f000]븁\u0000"
    InfoMessage GlobalWorldTournamentMatch_Text_GoAllOutGet, 1
    VMJump L_17EA

L_17EA:
    InfoMessageClose
    VMReturn

L_17EE:
    GetTournament 0x8029
    WorkCmpConst 0x8029, 1
    VMJumpIf CMP_EQ, L_1805
    VMJump L_1815

L_1805:
    SEPlay SEQ_SE_SW_WBT_13
    WorkSetConst 0x802a, 20
    VMJump L_1C0C

L_1815:
    WorkCmpConst 0x8029, 2
    VMJumpIf CMP_EQ, L_1828
    VMJump L_1A45

L_1828:
    GetType 0x802b
    SEPlay SEQ_SE_SW_WBT_04
    WorkCmpConst 0x802b, 0
    VMJumpIf CMP_EQ, L_1843
    VMJump L_184F

L_1843:
    WorkSetConst 0x802a, 0
    VMJump L_1A3F

L_184F:
    WorkCmpConst 0x802b, 9
    VMJumpIf CMP_EQ, L_1862
    VMJump L_186E

L_1862:
    WorkSetConst 0x802a, 1
    VMJump L_1A3F

L_186E:
    WorkCmpConst 0x802b, 10
    VMJumpIf CMP_EQ, L_1881
    VMJump L_188D

L_1881:
    WorkSetConst 0x802a, 2
    VMJump L_1A3F

L_188D:
    WorkCmpConst 0x802b, 11
    VMJumpIf CMP_EQ, L_18A0
    VMJump L_18AC

L_18A0:
    WorkSetConst 0x802a, 4
    VMJump L_1A3F

L_18AC:
    WorkCmpConst 0x802b, 12
    VMJumpIf CMP_EQ, L_18BF
    VMJump L_18CB

L_18BF:
    WorkSetConst 0x802a, 3
    VMJump L_1A3F

L_18CB:
    WorkCmpConst 0x802b, 14
    VMJumpIf CMP_EQ, L_18DE
    VMJump L_18EA

L_18DE:
    WorkSetConst 0x802a, 14
    VMJump L_1A3F

L_18EA:
    WorkCmpConst 0x802b, 1
    VMJumpIf CMP_EQ, L_18FD
    VMJump L_1909

L_18FD:
    WorkSetConst 0x802a, 6
    VMJump L_1A3F

L_1909:
    WorkCmpConst 0x802b, 3
    VMJumpIf CMP_EQ, L_191C
    VMJump L_1928

L_191C:
    WorkSetConst 0x802a, 7
    VMJump L_1A3F

L_1928:
    WorkCmpConst 0x802b, 4
    VMJumpIf CMP_EQ, L_193B
    VMJump L_1947

L_193B:
    WorkSetConst 0x802a, 8
    VMJump L_1A3F

L_1947:
    WorkCmpConst 0x802b, 2
    VMJumpIf CMP_EQ, L_195A
    VMJump L_1966

L_195A:
    WorkSetConst 0x802a, 9
    VMJump L_1A3F

L_1966:
    WorkCmpConst 0x802b, 13
    VMJumpIf CMP_EQ, L_1979
    VMJump L_1985

L_1979:
    WorkSetConst 0x802a, 5
    VMJump L_1A3F

L_1985:
    WorkCmpConst 0x802b, 6
    VMJumpIf CMP_EQ, L_1998
    VMJump L_19A4

L_1998:
    WorkSetConst 0x802a, 11
    VMJump L_1A3F

L_19A4:
    WorkCmpConst 0x802b, 5
    VMJumpIf CMP_EQ, L_19B7
    VMJump L_19C3

L_19B7:
    WorkSetConst 0x802a, 12
    VMJump L_1A3F

L_19C3:
    WorkCmpConst 0x802b, 7
    VMJumpIf CMP_EQ, L_19D6
    VMJump L_19E2

L_19D6:
    WorkSetConst 0x802a, 13
    VMJump L_1A3F

L_19E2:
    WorkCmpConst 0x802b, 15
    VMJumpIf CMP_EQ, L_19F5
    VMJump L_1A01

L_19F5:
    WorkSetConst 0x802a, 10
    VMJump L_1A3F

L_1A01:
    WorkCmpConst 0x802b, 16
    VMJumpIf CMP_EQ, L_1A14
    VMJump L_1A20

L_1A14:
    WorkSetConst 0x802a, 16
    VMJump L_1A3F

L_1A20:
    WorkCmpConst 0x802b, 8
    VMJumpIf CMP_EQ, L_1A33
    VMJump L_1A3F

L_1A33:
    WorkSetConst 0x802a, 15
    VMJump L_1A3F

L_1A3F:
    VMJump L_1C0C

L_1A45:
    WorkCmpConst 0x8029, 3
    VMJumpIf CMP_EQ, L_1A58
    VMJump L_1A68

L_1A58:
    SEPlay SEQ_SE_SW_WBT_11
    WorkSetConst 0x802a, 18
    VMJump L_1C0C

L_1A68:
    WorkCmpConst 0x8029, 4
    VMJumpIf CMP_EQ, L_1A7B
    VMJump L_1A8B

L_1A7B:
    SEPlay SEQ_SE_SW_WBT_10
    WorkSetConst 0x802a, 17
    VMJump L_1C0C

L_1A8B:
    WorkCmpConst 0x8029, 11
    VMJumpIf CMP_EQ, L_1A9E
    VMJump L_1AAE

L_1A9E:
    SEPlay SEQ_SE_SW_WBT_10
    WorkSetConst 0x802a, 17
    VMJump L_1C0C

L_1AAE:
    WorkCmpConst 0x8029, 12
    VMJumpIf CMP_EQ, L_1AC1
    VMJump L_1AD1

L_1AC1:
    SEPlay SEQ_SE_SW_WBT_10
    WorkSetConst 0x802a, 17
    VMJump L_1C0C

L_1AD1:
    WorkCmpConst 0x8029, 14
    VMJumpIf CMP_EQ, L_1AE4
    VMJump L_1AF4

L_1AE4:
    SEPlay SEQ_SE_SW_WBT_10
    WorkSetConst 0x802a, 17
    VMJump L_1C0C

L_1AF4:
    WorkCmpConst 0x8029, 5
    VMJumpIf CMP_EQ, L_1B07
    VMJump L_1B17

L_1B07:
    SEPlay SEQ_SE_SW_WBT_11
    WorkSetConst 0x802a, 18
    VMJump L_1C0C

L_1B17:
    WorkCmpConst 0x8029, 6
    VMJumpIf CMP_EQ, L_1B2A
    VMJump L_1B3A

L_1B2A:
    SEPlay SEQ_SE_SW_WBT_11
    WorkSetConst 0x802a, 18
    VMJump L_1C0C

L_1B3A:
    WorkCmpConst 0x8029, 7
    VMJumpIf CMP_EQ, L_1B4D
    VMJump L_1B5D

L_1B4D:
    SEPlay SEQ_SE_SW_WBT_11
    WorkSetConst 0x802a, 18
    VMJump L_1C0C

L_1B5D:
    WorkCmpConst 0x8029, 8
    VMJumpIf CMP_EQ, L_1B70
    VMJump L_1B80

L_1B70:
    SEPlay SEQ_SE_SW_WBT_11
    WorkSetConst 0x802a, 18
    VMJump L_1C0C

L_1B80:
    WorkCmpConst 0x8029, 9
    VMJumpIf CMP_EQ, L_1B93
    VMJump L_1BA3

L_1B93:
    SEPlay SEQ_SE_SW_WBT_11
    WorkSetConst 0x802a, 18
    VMJump L_1C0C

L_1BA3:
    WorkCmpConst 0x8029, 10
    VMJumpIf CMP_EQ, L_1BB6
    VMJump L_1BC6

L_1BB6:
    SEPlay SEQ_SE_SW_WBT_12
    WorkSetConst 0x802a, 19
    VMJump L_1C0C

L_1BC6:
    WorkCmpConst 0x8029, 13
    VMJumpIf CMP_EQ, L_1BD9
    VMJump L_1BE9

L_1BD9:
    SEPlay SEQ_SE_SW_WBT_12
    WorkSetConst 0x802a, 19
    VMJump L_1C0C

L_1BE9:
    WorkCmpConst 0x8029, 15
    VMJumpIf CMP_EQ, L_1BFC
    VMJump L_1C0C

L_1BFC:
    SEPlay SEQ_SE_SW_WBT_12
    WorkSetConst 0x802a, 19
    VMJump L_1C0C

L_1C0C:
    VMReturn
    .balign 4, 0
