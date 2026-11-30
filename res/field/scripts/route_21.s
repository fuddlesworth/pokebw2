#include "asm/field_script.inc"
#include "text/script/route_21.h"

// Script plugin 15, from the zones that use this file

    ScriptEntry Route21_Init_Empty
    ScriptEntry Route21_Init_SetPosition
    ScriptEntry Route21_Init_EmptySecond
    ScriptEntry Route21_Trigger_Gangplank
    ScriptEntry Route21_Event_KyuremChasm
    ScriptEntry Route21_Npc_Cheren
    ScriptEntry Route21_Event_MarlonScene
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

L_0036:
    VMStackPush EVENT_WORK_ROUTE_21_GANGPLANK_STATE
    VMStackPushConst 3
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0053
    ObjInitWarpGPosition 2, 787, 65533, 247

L_0053:
    VMReturn

Route21_Init_Empty:
    VMCall L_0036
    VMHalt

Route21_Init_SetPosition:
    VMStackPush EVENT_WORK_ROUTE_21_GANGPLANK_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0082
    ActorSetGPosition 9, 797, 65531, 242, 3
    VMJump L_00E6

L_0082:
    VMStackPush EVENT_WORK_ROUTE_21_GANGPLANK_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_ROUTE_21_HIDE_RIVAL_SCENE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00B7
    ActorSetGPosition 9, 798, 65531, 241, 3
    VMJump L_00E6

L_00B7:
    VMStackPush EVENT_WORK_ROUTE_21_GANGPLANK_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_ROUTE_21_HIDE_CHEREN
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00E6
    ActorSetGPosition 11, 796, 65531, 242, 3

L_00E6:
    VMHalt

Route21_Init_EmptySecond:
    VMCall L_0036
    VMHalt

Route21_Trigger_Gangplank:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    FlagReset EVENT_FLAG_ROUTE_21_HIDE_RIVAL_SCENE
    FlagReset EVENT_FLAG_ROUTE_21_HIDE_MARLON_SCENE
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x3219000, 0xfffaffb1, 0xf02000, 48
    EvCameraWait
    VMSleep 80
    EvCameraMoveToDefault 48
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    SEPlay SEQ_SE_KAIDAN
    ActorAdd 9
    SEWait
    ActorCommandExec 9, Route21_Movement_Gangplank_Npc9_1
    ActorCommandWait
    PlayerGetGPosition 0x8022, 0x8023
    WorkSub 0x8022, 1
    ActorWalkRoute 9, 0x8022, 0x8023, 1, 8, 1
    VMSleep 16
    ActorCommandExec 255, Route21_Movement_Gangplank_Player_1
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: You found them!\nI knew you could do it![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route21_Text_FoundThemKnewCould, 9, 0, 0
    MessageWindowCloseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x3204000, 0xfffaffb1, 0xf28000, 26
    PlayerGetGPosition 0x8022, 0x8023
    VMStackPush 0x8023
    VMStackPushConst 239
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01C5
    ActorCommandExec 9, Route21_Movement_Gangplank_Npc9_2
    VMSleep 20
    ActorCommandExec 255, Route21_Movement_Gangplank_Player_2
    VMJump L_0242

L_01C5:
    VMStackPush 0x8023
    VMStackPushConst 240
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01F2
    ActorCommandExec 9, Route21_Movement_Gangplank_Npc9_3
    VMSleep 20
    ActorCommandExec 255, Route21_Movement_Gangplank_Player_3
    VMJump L_0242

L_01F2:
    VMStackPush 0x8023
    VMStackPushConst 241
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_021F
    ActorCommandExec 9, Route21_Movement_Gangplank_Npc9_4
    VMSleep 20
    ActorCommandExec 255, Route21_Movement_Gangplank_Player_4
    VMJump L_0242

L_021F:
    VMStackPush 0x8023
    VMStackPushConst 242
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0242
    ActorCommandExec 9, Route21_Movement_Gangplank_Npc9_5
    ActorCommandExec 255, Route21_Movement_Gangplank_Player_5

L_0242:
    ActorCommandWait
    EvCameraWait
    // "But...\nHow do we get in?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route21_Text_ButHowWeGet, 9, 0, 0
    MessageWindowCloseAll
    // "???: Hold up![f000]븁\u0000"
    InfoMessage Route21_Text_HoldUp, 2
    MessageWindowCloseAll
    CallFieldFadeOut 1, 1
    SEPlay SEQ_SE_SW_RENBU_02
    // "A heavy gangplank fell\nwith a solid thud...[f000]븁\u0000"
    InfoMessage Route21_Text_HeavyGangplankFellSolid, 2
    MessageWindowCloseAll
    SEWait
    EvCameraMoveToDefault 1
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    MapReplaceSetEvent 5, 0, 0
    MapReplaceSetEvent 6, 1, 1
    WorkSetConst EVENT_WORK_ROUTE_21_GANGPLANK_STATE, 2
    RTReserveScript SCRIPT_ID(Route21_Event_MarlonScene)
    MapChangeCore ZONE_ROUTE_21, 797, 65531, 241, 3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route21_Movement_Gangplank_Player_2:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

Route21_Movement_Gangplank_Player_3:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

Route21_Movement_Gangplank_Player_4:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

Route21_Movement_Gangplank_Player_5:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

Route21_Movement_Gangplank_Npc9_2:
    Move MOVEMENT_WALK_DOWN_8F, 3
    Move MOVEMENT_WALK_RIGHT_8F, 2
    MoveEnd

Route21_Movement_Gangplank_Npc9_3:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 2
    MoveEnd

Route21_Movement_Gangplank_Npc9_4:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    MoveEnd

Route21_Movement_Gangplank_Npc9_5:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    MoveEnd

Route21_Event_MarlonScene:
    ActorsPauseAll
    CallFieldFadeIn 1, 1
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    ActorCommandExec 10, Route21_Movement_MarlonScene_Npc10_1
    ActorCommandWait
    // "Marlon: Eh, this should do it![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route21_Text_MarlonEhShould, 10, 0, 0
    MessageWindowCloseAll
    // "[f000]Ā\u0001\u0001: I thought you weren't\ngoing to fight Team Plasma?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route21_Text_ThoughtWerentGoingFight, 9, 0, 0
    MessageWindowCloseAll
    // "Marlon: Hey, friends!\nTeam Plasma's not botherin' me.[f000]븁\u0000\nThey could be up to no good\nfor reals, and...[f000]븁\u0000\nIt's not my style to go around\ndecidin' Team Plasma's bad[f000]븀\u0000\nwithout thinkin' 'bout it[f000]븀\u0000\njust 'cause everyone says so![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route21_Text_MarlonHeyFriendsTeam, 10, 0, 0
    // "But, eh, you're havin' trouble,\nso I've got to help out![f000]븀\u0000\nThat's what I want to do![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route21_Text_ButEhYoureHavin, 10, 0, 0
    MessageWindowCloseAll
    // "[f000]Ā\u0001\u0001: Thanks...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route21_Text_Thanks, 9, 0, 0
    MessageWindowCloseAll
    // "Marlon: Listen, 'K.\nBelieve in somethin'![f000]븁\u0000\nSearchin' for stolen\nPokémon is fine![f000]븁\u0000\nKeepin' Unova from bein'\niced over's fine too![f000]븁\u0000\nIt's all good.\nBut think 'bout why you're doin' that.[f000]븁\u0000\nThe strength of your beliefs is what\ngives you and your Pokémon power![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route21_Text_MarlonListenKBelieve, 10, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 10, Route21_Movement_MarlonScene_Npc10_2
    ActorCommandWait
    // "I made some noise,\nso some people came out![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route21_Text_MadeSomeNoiseSome, 10, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 10, Route21_Movement_Gangplank_Player_1
    ActorCommandWait
    // "Hey, be careful, 'K![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route21_Text_HeyCarefulK, 10, 0, 0
    MessageWindowCloseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x3198000, 0xfffaffb1, 0xf18000, 40
    ActorCommandExec 10, Route21_Movement_MarlonScene_Npc10_3
    VMSleep 32
    ActorCommandExec 255, Route21_Movement_Gangplank_Player_1
    ActorCommandExec 9, Route21_Movement_Gangplank_Player_1
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 10
    SEWait
    EvCameraWait
    // "[f000]Ā\u0001\u0001: What was that?!\nThe guy sure doesn't follow through![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route21_Text_WhatGuySureDoesnt, 9, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 9, Route21_Movement_MarlonScene_Npc9_1
    ActorCommandExec 255, Route21_Movement_MarlonScene_Player
    ActorCommandWait
    // "Well, I guess he was being\nkind in his own way...[f000]븁\u0000\nAll right, I'm going in![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route21_Text_WellGuessHeBeing, 9, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 9, Route21_Movement_MarlonScene_Npc9_2
    VMSleep 4
    ActorCommandExec 255, Route21_Movement_MarlonScene_Npc10_2
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 9
    ActorCommandWait
    SEWait
    EvCameraMoveToDefault 40
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    ObjInitWarpGPosition 2, 800, 65531, 241
    WorkSetConst EVENT_WORK_ROUTE_21_GANGPLANK_STATE, 3
    FlagSet EVENT_FLAG_ROUTE_21_HIDE_RIVAL_SCENE
    FlagSet EVENT_FLAG_ROUTE_21_HIDE_MARLON_SCENE
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_HIDE_CHEREN_MULTI_BATTLE
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_HIDE_ALERT_GRUNTS
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_HIDE_CORRIDOR_GRUNTS
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_HIDE_ZINZOLIN_CHEREN
    FlagReset EVENT_FLAG_HUMILAU_CITY_GYM_HIDE_MARLON
    HollowRivalSetValue 1, 30
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_049D
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_EXIT_TO_FRIGATE_12_STATE, 0
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_EXIT_TO_FRIGATE_2_STATE, 1
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_13_GRUNT_SPYING_STATE, 1
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_10_GRUNT_SPYING_STATE, 1
    VMJump L_04B5

L_049D:
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_EXIT_TO_FRIGATE_12_STATE, 1
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_EXIT_TO_FRIGATE_2_STATE, 0
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_13_GRUNT_SPYING_STATE, 1
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_10_GRUNT_SPYING_STATE, 1

L_04B5:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

Route21_Movement_MarlonScene_Npc10_1:
    Move MOVEMENT_WALK_LEFT_8F, 3
    MoveEnd

Route21_Movement_MarlonScene_Npc10_3:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 6
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 2
    MoveEnd

Route21_Movement_MarlonScene_Npc9_2:
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_WALK_UP_4F, 1
    Move MOVEMENT_WALK_RIGHT_4F, 3
    MoveEnd

Route21_Event_KyuremChasm:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    FlagReset EVENT_FLAG_ROUTE_21_HIDE_CHEREN
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Team Plasma![f000]븁\u0000\nNo matter where you fly,\nI won't let you get away![f000]븁\u0000\nBut, what's over there anyway?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route21_Text_TeamPlasmaNoMatter, 9, 0, 0
    MessageWindowCloseAll
    SEPlay SEQ_SE_KAIDAN
    ActorAdd 11
    ActorCommandWait
    SEWait
    ActorWalkRoute 11, 796, 242, 1, 8, 1
    VMSleep 8
    ActorCommandExec 9, Route21_Movement_Gangplank_Player_1
    ActorCommandExec 255, Route21_Movement_Gangplank_Player_1
    ActorCommandWait
    // "Cheren: Sorry I'm late...[f000]븁\u0000\nI suspect that they're flying\ntoward the Giant Chasm.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route21_Text_CherenSorryImLate, 11, 0, 0
    MessageWindowCloseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: The Giant Chasm!\nThat's deep in Route 22, right?[f000]븁\u0000\nOK, I'm going!\n[f000]Ā\u0001\u0000! You come too![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route21_Text_GiantChasmThatsDeep, 9, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 9, Route21_Movement_MarlonScene_Player
    ActorCommandExec 255, Route21_Movement_MarlonScene_Npc9_1
    ActorCommandWait
    // "That Pokémon...[f000]븁\u0000\nKyurem, was it?[f000]븁\u0000\nIts cry sounded\nlonely somehow.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route21_Text_PokemonKyuremItsCry, 9, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 9, Route21_Movement_KyuremChasm_Npc9
    VMSleep 8
    ActorCommandExec 11, Route21_Movement_Gangplank_Player_1
    ActorCommandExec 255, Route21_Movement_Gangplank_Player_1
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 9
    SEWait
    ActorCommandExec 11, Route21_Movement_MarlonScene_Npc10_2
    ActorCommandWait
    // "Cheren: Kyurem![f000]븁\u0000\nTeam Plasma is using Kyurem's\npower for evil?![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route21_Text_CherenKyuremTeamPlasma, 11, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 11, Route21_Movement_KyuremChasm_Npc11
    ActorCommandWait
    // "Then how should we stop\nTeam Plasma?[f000]븁\u0000\nIf Kyurem is, like Drayden said,\na legendary Dragon-type Pokémon,[f000]븀\u0000\nthe only ones who could stand up[f000]븀\u0000\nto it are Reshiram or Zekrom![f000]븁\u0000\nBut...\nNeither of them is here right now...[f000]븁\u0000\nWhere are the ones the legendary\nPokémon recognized as heroes, anyway?[f000]븀\u0000\nI guess I just have to find one of them!"
    // "Then how should we stop\nTeam Plasma?[f000]븁\u0000\nIf Kyurem is, like Drayden said,\na legendary Dragon-type Pokémon,[f000]븀\u0000\nthe only ones who could stand up[f000]븀\u0000\nto it are Zekrom or Reshiram![f000]븁\u0000\nBut...\nNeither of them is here right now...[f000]븁\u0000\nWhere are the ones the legendary\nPokémon recognized as heroes, anyway?[f000]븀\u0000\nI guess I just have to find one of them!"
    ActorMessageVersioned 1024, Route21_Text_ThenHowShouldWe, Route21_Text_ThenHowShouldWe_2, 11, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_ROUTE_21_GANGPLANK_STATE, 5
    WorkSetConst EVENT_WORK_GIANT_CHASM_EX_PLASMA_SCENE_STATE, 1
    FlagSet EVENT_FLAG_ROUTE_21_HIDE_RIVAL_SCENE
    FlagSet EVENT_FLAG_0x016c
    HollowRivalSetValue 2, 9
    HollowRivalSetValue 1, 32
    HollowRivalSetValue 3, 7
    HollowRivalSetValue 0, 6
    HollowRivalSetValue 4, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route21_Movement_KyuremChasm_Npc11:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_DASH_UP_6F, 1
    Move MOVEMENT_ANIM_WAIT_END_INIT11_ANIM_WAIT_END, 1
    Move MOVEMENT_FALL_INIT, 2
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

Route21_Movement_KyuremChasm_Npc9:
    Move MOVEMENT_WALK_LEFT_4F, 7
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

Route21_Npc_Cheren:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Cheren: Yeah...[f000]븁\u0000\nYou can get to the Giant Chasm\nfrom Route 22."
    ParentActorMessage MSGFILE_SCRIPT, Route21_Text_CherenYeahCanGet, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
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

Route21_Movement_MarlonScene_Npc9_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route21_Movement_MarlonScene_Player:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Route21_Movement_Gangplank_Player_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Route21_Movement_MarlonScene_Npc10_2:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

Route21_Movement_Gangplank_Npc9_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
