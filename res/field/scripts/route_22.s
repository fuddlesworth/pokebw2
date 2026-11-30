#include "asm/field_script.inc"
#include "text/script/route_22.h"

// Script plugin 15, from the zones that use this file

    ScriptEntry Route22_Trigger_ColressTerrakion
    ScriptEntry Route22_Npc_TerrakionBattle
    ScriptEntry Route22_Sign_Route22
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

Route22_Trigger_ColressTerrakion:
    ActorsPauseAll
    // "The one radiating such a\ntremendous presence before you[f000]븀\u0000\nis none other than Terrakion![f000]븁\u0000"
    InfoMessage Route22_Text_OneRadiatingSuchTremendous, 1
    InfoMessageClose
    ActorCommandExec 255, Route22_Movement_ColressTerrakion_Player_1
    ActorCommandWait
    PlayerGetDirection 0x8020
    WorkCmpConst 0x8020, 2
    VMJumpIf CMP_EQ, L_004A
    VMJump L_0058

L_004A:
    ActorCommandExec 255, Route22_Movement_ColressTerrakion_Player_2
    VMJump L_0079

L_0058:
    WorkCmpConst 0x8020, 0
    VMJumpIf CMP_EQ, L_006B
    VMJump L_0079

L_006B:
    ActorCommandExec 255, Route22_Movement_ColressTerrakion_Player_3
    VMJump L_0079

L_0079:
    ActorCommandWait
    FlagReset EVENT_FLAG_ROUTE_22_HIDE_COLRESS_TERRAKION_SCENE
    ActorAdd 7
    PlayerGetGPosition 0x8021, 0x8022
    BGMPlay SEQ_BGM_E_ACHROMA
    WorkCmpConst 0x8020, 2
    VMJumpIf CMP_EQ, L_00A0
    VMJump L_00B2

L_00A0:
    WorkAdd 0x8021, 2
    WorkSetConst 0x8022, 138
    VMJump L_00DD

L_00B2:
    WorkCmpConst 0x8020, 0
    VMJumpIf CMP_EQ, L_00C5
    VMJump L_00DD

L_00C5:
    ActorSetGPosition 7, 723, 0, 146, 0
    WorkAdd 0x8022, 2
    VMJump L_00DD

L_00DD:
    ActorWalkRoute 7, 0x8021, 0x8022, 1, 8, 1
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    WorkCmpConst 0x8020, 2
    VMJumpIf CMP_EQ, L_0106
    VMJump L_0139

L_0106:
    VMStackPush 0x8022
    VMStackPushConst 138
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0133
    ActorWalkRoute 7, 729, 0x8022, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 7, Route22_Movement_ColressTerrakion_Npc7_1
    ActorCommandWait

L_0133:
    VMJump L_016F

L_0139:
    WorkCmpConst 0x8020, 0
    VMJumpIf CMP_EQ, L_014C
    VMJump L_016F

L_014C:
    VMStackPush 0x8021
    VMStackPushConst 724
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0169
    ActorCommandExec 7, Route22_Movement_ColressTerrakion_Npc7_2
    ActorCommandWait

L_0169:
    VMJump L_016F

L_016F:
    // "Colress: It's been a long time.[f000]븁\u0000\nTerrakion is one of the three Pokémon\nwho protected Pokémon from[f000]븀\u0000\nthe flames of a human conflict![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route22_Text_ColressItsBeenLong, 7, 0, 0
    MessageWindowCloseAll
    WorkCmpConst 0x8021, 727
    VMJumpIf CMP_EQ, L_0190
    VMJump L_019E

L_0190:
    ActorCommandExec 7, Route22_Movement_ColressTerrakion_Player_3
    VMJump L_01CC

L_019E:
    WorkCmpConst 0x8021, 723
    VMJumpIf CMP_EQ, L_01BE
    WorkCmpConst 0x8021, 724
    VMJumpIf CMP_EQ, L_01BE
    VMJump L_01CC

L_01BE:
    ActorCommandExec 7, Route22_Movement_ColressTerrakion_Player_2
    VMJump L_01CC

L_01CC:
    ActorCommandWait
    // "It seems likely that Terrakion has\npicked up the scent of danger that[f000]븀\u0000\nemanates from Team Plasma.[f000]븁\u0000\nIt's probably seeking a Pokémon\nTrainer who has the strength[f000]븀\u0000\nto stand up to them.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route22_Text_SeemsLikelyTerrakionHas, 7, 0, 0
    MessageWindowCloseAll
    WorkCmpConst 0x8021, 727
    VMJumpIf CMP_EQ, L_01EF
    VMJump L_01FD

L_01EF:
    ActorCommandExec 7, Route22_Movement_ColressTerrakion_Npc7_1
    VMJump L_022B

L_01FD:
    WorkCmpConst 0x8021, 723
    VMJumpIf CMP_EQ, L_021D
    WorkCmpConst 0x8021, 724
    VMJumpIf CMP_EQ, L_021D
    VMJump L_022B

L_021D:
    ActorCommandExec 7, Route22_Movement_ColressTerrakion_Npc7_2
    VMJump L_022B

L_022B:
    ActorCommandWait
    // "It's very interesting indeed that\nTerrakion appeared before you![f000]븁\u0000\nThat aside, do you plan\nto confront Team Plasma?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route22_Text_ItsVeryInterestingIndeed, 7, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0264
    // "I see. If that's the case,\nyou must have the power to protect[f000]븀\u0000\nyour own Pokémon![f000]븁\u0000\nBeing protected by Pokémon\nalone doesn't make you a Trainer![f000]븁\u0000\nIt's because Trainers are strong,\nbecause they care about their Pokémon,[f000]븀\u0000\nthat these Pokémon can also be strong![f000]븁\u0000\nHere!\nThis is from me![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route22_Text_SeeIfThatsCase, 7, 0, 0
    MessageWindowCloseAll
    VMJump L_0272

L_0264:
    // "I see!\nThat works as well.[f000]븁\u0000\nYou and your Pokémon\ncan proceed down your own path![f000]븁\u0000\nWhat you should do is care\nabout your Pokémon to bring out[f000]븀\u0000\ntheir power to its fullest potential![f000]븁\u0000\nHere!\nThis is from me![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route22_Text_SeeWorksWellPokemon, 7, 0, 0
    MessageWindowCloseAll

L_0272:
    WorkCmpConst 0x8021, 727
    VMJumpIf CMP_EQ, L_0285
    VMJump L_0293

L_0285:
    ActorCommandExec 7, Route22_Movement_ColressTerrakion_Npc7_3
    VMJump L_02C1

L_0293:
    WorkCmpConst 0x8021, 723
    VMJumpIf CMP_EQ, L_02B3
    WorkCmpConst 0x8021, 724
    VMJumpIf CMP_EQ, L_02B3
    VMJump L_02C1

L_02B3:
    ActorCommandExec 7, Route22_Movement_ColressTerrakion_Npc7_4
    VMJump L_02C1

L_02C1:
    ActorCommandWait
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 635
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "This is a prototype of my device\nthat energizes Pokémon![f000]븁\u0000\nIt doesn't work on battling Pokémon,\nbut you may find it useful for something![f000]븁\u0000\nWell then, I wish you and your Pokémon\na safe journey![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route22_Text_PrototypeDeviceEnergizesPokemon, 7, 0, 0
    MessageWindowCloseAll
    EvCameraInit
    EvCameraUnbind
    WorkCmpConst 0x8021, 727
    VMJumpIf CMP_EQ, L_0308
    VMJump L_033E

L_0308:
    EvCameraMoveTo 9688, 0, 0xed000, 0x2db8000, 0xfffefff1, 0x8a8000, 40
    ActorWalkRoute 7, 730, 138, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 7, Route22_Movement_ColressTerrakion_Npc7_5
    VMJump L_0394

L_033E:
    WorkCmpConst 0x8021, 723
    VMJumpIf CMP_EQ, L_035E
    WorkCmpConst 0x8021, 724
    VMJumpIf CMP_EQ, L_035E
    VMJump L_0394

L_035E:
    EvCameraMoveTo 9688, 0, 0xed000, 0x2d48000, 0, 0x918000, 40
    ActorWalkRoute 7, 724, 144, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 7, Route22_Movement_ColressTerrakion_Npc7_6
    VMJump L_0394

L_0394:
    ActorCommandWait
    EvCameraWait
    // "Now that I think about it![f000]븁\u0000\nIn the Seaside Cave on Route 21,\nI saw something that reminded[f000]븀\u0000\nme of when we met on Route 4.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route22_Text_NowThinkAboutSeaside, 7, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 7, Route22_Movement_ColressTerrakion_Npc7_7
    ActorCommandWait
    EvCameraReturn 30
    WorkCmpConst 0x8021, 727
    VMJumpIf CMP_EQ, L_03C7
    VMJump L_03DB

L_03C7:
    ActorWalkRoute 7, 737, 138, 1, 8, 0
    VMJump L_040F

L_03DB:
    WorkCmpConst 0x8021, 723
    VMJumpIf CMP_EQ, L_03FB
    WorkCmpConst 0x8021, 724
    VMJumpIf CMP_EQ, L_03FB
    VMJump L_040F

L_03FB:
    ActorWalkRoute 7, 724, 150, 1, 8, 1
    VMJump L_040F

L_040F:
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    ActorCommandWait
    ActorDelete 7
    BGMChangeMap
    MapReplaceSetEvent 5, 1, 1
    MapReplaceSetEvent 6, 0, 0
    FlagSet EVENT_FLAG_ROUTE_22_HIDE_COLRESS_TERRAKION_SCENE
    FlagSet EVENT_FLAG_ROUTE_22_SEEN_COLRESS_AND_TERRAKION
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_LOCATION, 1
    WorkSetConst EVENT_WORK_ROUTE_21_GANGPLANK_STATE, 1
    WorkSetConst EVENT_WORK_ROUTE_22_COLRESS_TERRAKION_STATE, 2
    HollowRivalSetValue 1, 29
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route22_Npc_TerrakionBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 639, 0
    // "Gurooooohhh!"
    ScreamMessage Route22_Text_Gurooooohhh, 1
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    VMStackPushFlag EVENT_FLAG_ROUTE_22_TERRAKION_ENCOUNTERED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_049F
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8023, 1
    CallWildBattle 639, 45, 0x8023
    WorkSetConst 0x8023, 0
    VMJump L_04B9

L_049F:
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8024, 1
    CallWildBattle 639, 65, 0x8024
    WorkSetConst 0x8024, 0

L_04B9:
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04E0
    FlagSet EVENT_FLAG_ROUTE_22_HIDE_TERRAKION
    ActorDelete 6
    CallWildBattleEnd
    VMJump L_04E2

L_04E0:
    CallWildLose

L_04E2:
    WildBattleGetResult 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_04F9
    VMJump L_0503

L_04F9:
    FlagSet EVENT_FLAG_ROUTE_22_TERRAKION_BATTLE_DONE
    VMJump L_0529

L_0503:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_0523
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0523
    VMJump L_0529

L_0523:
    VMJump L_0529

L_0529:
    VMStackPushFlag EVENT_FLAG_ROUTE_22_TERRAKION_BATTLE_DONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0546
    // "Terrakion ran away past\nthe end of the route..."
    SystemMessage Route22_Text_TerrakionRanAwayPast, 2
    MessageWaitAdvance
    SystemMessageClose

L_0546:
    FlagSet EVENT_FLAG_ROUTE_22_TERRAKION_ENCOUNTERED
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route22_Movement_ColressTerrakion_Player_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

Route22_Movement_ColressTerrakion_Player_2:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

Route22_Movement_ColressTerrakion_Npc7_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Route22_Movement_ColressTerrakion_Npc7_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route22_Movement_ColressTerrakion_Player_3:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

Route22_Movement_ColressTerrakion_Npc7_4:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

Route22_Movement_ColressTerrakion_Npc7_3:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

Route22_Movement_ColressTerrakion_Npc7_6:
    Move MOVEMENT_WALK_DOWN_16F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_16F, 1
    MoveEnd

Route22_Movement_ColressTerrakion_Npc7_5:
    Move MOVEMENT_WALK_RIGHT_16F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_16F, 1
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

Route22_Movement_ColressTerrakion_Npc7_7:
    Move MOVEMENT_STAY_WALK_32F_40F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 3
    Move MOVEMENT_WALK_DOWN_16F, 1
    MoveEnd

Route22_Sign_Route22:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 22"
    MessagePlaceSign Route22_Text_Route22, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
