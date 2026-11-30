#include "asm/field_script.inc"
#include "text/script/victory_road.h"

// Script plugin 11, from the zones that use this file

    ScriptEntry VictoryRoad_Init_BadgeCheck
    ScriptEntry VictoryRoad_Trigger_BasicBadge
    ScriptEntry VictoryRoad_Trigger_ToxicBadge
    ScriptEntry VictoryRoad_Trigger_InsectBadge
    ScriptEntry VictoryRoad_Trigger_BoltBadge
    ScriptEntry VictoryRoad_Trigger_QuakeBadge
    ScriptEntry VictoryRoad_Trigger_JetBadge
    ScriptEntry VictoryRoad_Trigger_LegendBadge
    ScriptEntry VictoryRoad_Trigger_WaveBadge
    ScriptEntry VictoryRoad_Trigger_Arrival
    ScriptEntry VictoryRoad_Trigger_NEncounter
    ScriptEntry VictoryRoad_Sign_BadgeCheck
    ScriptEntry VictoryRoad_Sign_PokemonLeague
    ScriptEntry VictoryRoad_Init_Load
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

L_004C:
    WorkSetConst 0x8023, 0
    GameGetVersion 0x8023
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0079
    ObjInitWarpGPosition 1, 65288, 80, 248
    VMJump L_0083

L_0079:
    ObjInitWarpGPosition 0, 65288, 80, 248

L_0083:
    WorkSetConst 0x8023, 0
    VMReturn

VictoryRoad_Init_BadgeCheck:
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8025, 1
    TrainerCardHasBadge 0x8024, 0
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_VICTORY_ROAD_BASIC_BADGE_CHECK_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00CC
    WorkSetConst EVENT_WORK_VICTORY_ROAD_BASIC_BADGE_CHECK_STATE, 1

L_00CC:
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00E5
    WorkSetConst 0x8025, 0

L_00E5:
    TrainerCardHasBadge 0x8024, 1
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_VICTORY_ROAD_TOXIC_BADGE_CHECK_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0114
    WorkSetConst EVENT_WORK_VICTORY_ROAD_TOXIC_BADGE_CHECK_STATE, 1

L_0114:
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_012D
    WorkSetConst 0x8025, 0

L_012D:
    TrainerCardHasBadge 0x8024, 2
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_VICTORY_ROAD_INSECT_BADGE_CHECK_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_015C
    WorkSetConst EVENT_WORK_VICTORY_ROAD_INSECT_BADGE_CHECK_STATE, 1

L_015C:
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0175
    WorkSetConst 0x8025, 0

L_0175:
    TrainerCardHasBadge 0x8024, 3
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_VICTORY_ROAD_BOLT_BADGE_CHECK_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_01A4
    WorkSetConst EVENT_WORK_VICTORY_ROAD_BOLT_BADGE_CHECK_STATE, 1

L_01A4:
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01BD
    WorkSetConst 0x8025, 0

L_01BD:
    TrainerCardHasBadge 0x8024, 4
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_VICTORY_ROAD_QUAKE_BADGE_CHECK_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_01EC
    WorkSetConst EVENT_WORK_VICTORY_ROAD_QUAKE_BADGE_CHECK_STATE, 1

L_01EC:
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0205
    WorkSetConst 0x8025, 0

L_0205:
    TrainerCardHasBadge 0x8024, 5
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_VICTORY_ROAD_JET_BADGE_CHECK_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0234
    WorkSetConst EVENT_WORK_VICTORY_ROAD_JET_BADGE_CHECK_STATE, 1

L_0234:
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_024D
    WorkSetConst 0x8025, 0

L_024D:
    TrainerCardHasBadge 0x8024, 6
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_VICTORY_ROAD_LEGEND_BADGE_CHECK_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_027C
    WorkSetConst EVENT_WORK_VICTORY_ROAD_LEGEND_BADGE_CHECK_STATE, 1

L_027C:
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0295
    WorkSetConst 0x8025, 0

L_0295:
    TrainerCardHasBadge 0x8024, 7
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_VICTORY_ROAD_WAVE_BADGE_CHECK_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_02C4
    WorkSetConst EVENT_WORK_VICTORY_ROAD_WAVE_BADGE_CHECK_STATE, 1

L_02C4:
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02DD
    WorkSetConst 0x8025, 0

L_02DD:
    VMStackPush EVENT_WORK_VICTORY_ROAD_ARRIVAL_BADGE_CHECK_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02F6
    WorkSetConst EVENT_WORK_VICTORY_ROAD_ARRIVAL_BADGE_CHECK_STATE, 1

L_02F6:
    WorkGet EVENT_WORK_LOCAL_00, 0x8025
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8024, 0
    VMCall L_004C
    VMHalt

VictoryRoad_Init_Load:
    VMCall L_004C
    VMHalt

VictoryRoad_Trigger_BasicBadge:
    ActorsPauseAll
    PlayCheck 0
    // "Basic Badge confirmed!"
    SystemMessage VictoryRoad_Text_BasicBadgeConfirmed, 2
    LastKeyWait
    SystemMessageClose
    WorkSetConst EVENT_WORK_VICTORY_ROAD_BASIC_BADGE_CHECK_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VictoryRoad_Trigger_ToxicBadge:
    ActorsPauseAll
    PlayCheck 1
    // "Toxic Badge confirmed!"
    SystemMessage VictoryRoad_Text_ToxicBadgeConfirmed, 2
    LastKeyWait
    SystemMessageClose
    WorkSetConst EVENT_WORK_VICTORY_ROAD_TOXIC_BADGE_CHECK_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VictoryRoad_Trigger_InsectBadge:
    ActorsPauseAll
    PlayCheck 2
    // "Insect Badge confirmed!"
    SystemMessage VictoryRoad_Text_InsectBadgeConfirmed, 2
    LastKeyWait
    SystemMessageClose
    WorkSetConst EVENT_WORK_VICTORY_ROAD_INSECT_BADGE_CHECK_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VictoryRoad_Trigger_BoltBadge:
    ActorsPauseAll
    PlayCheck 3
    // "Bolt Badge confirmed!"
    SystemMessage VictoryRoad_Text_BoltBadgeConfirmed, 2
    LastKeyWait
    SystemMessageClose
    WorkSetConst EVENT_WORK_VICTORY_ROAD_BOLT_BADGE_CHECK_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VictoryRoad_Trigger_QuakeBadge:
    ActorsPauseAll
    PlayCheck 4
    // "Quake Badge confirmed!"
    SystemMessage VictoryRoad_Text_QuakeBadgeConfirmed, 2
    LastKeyWait
    SystemMessageClose
    WorkSetConst EVENT_WORK_VICTORY_ROAD_QUAKE_BADGE_CHECK_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VictoryRoad_Trigger_JetBadge:
    ActorsPauseAll
    PlayCheck 5
    // "Jet Badge confirmed!"
    SystemMessage VictoryRoad_Text_JetBadgeConfirmed, 2
    LastKeyWait
    SystemMessageClose
    WorkSetConst EVENT_WORK_VICTORY_ROAD_JET_BADGE_CHECK_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VictoryRoad_Trigger_LegendBadge:
    ActorsPauseAll
    PlayCheck 6
    // "Legend Badge confirmed!"
    SystemMessage VictoryRoad_Text_LegendBadgeConfirmed, 2
    LastKeyWait
    SystemMessageClose
    WorkSetConst EVENT_WORK_VICTORY_ROAD_LEGEND_BADGE_CHECK_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VictoryRoad_Trigger_WaveBadge:
    ActorsPauseAll
    PlayCheck 7
    // "Wave Badge confirmed!"
    SystemMessage VictoryRoad_Text_WaveBadgeConfirmed, 2
    LastKeyWait
    SystemMessageClose
    WorkSetConst EVENT_WORK_VICTORY_ROAD_WAVE_BADGE_CHECK_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VictoryRoad_Trigger_Arrival:
    ActorsPauseAll
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_047C
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    ActorGetGPosition 255, 0x8026, 0x8027
    VMStackPush 0x8026
    VMStackPushConst 31
    VMStackCmp CMP_NE
    VMStackPush 0x8027
    VMStackPushConst 44
    VMStackCmp CMP_NE
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_045E
    ActorWalkRoute 255, 31, 44, 0, 8, 0
    ActorCommandWait
    ActorCommandExec 255, VictoryRoad_Movement_Arrival_Player_1
    ActorCommandWait

L_045E:
    VMCall L_0498
    PlayLastGate
    VMCall L_049E
    WorkSetConst EVENT_WORK_VICTORY_ROAD_ARRIVAL_BADGE_CHECK_STATE, 2
    FlagSet EVENT_FLAG_ARRIVED_VICTORY_ROAD
    VMJump L_0486

L_047C:
    ActorCommandExec 255, VictoryRoad_Movement_Arrival_Player_2
    ActorCommandWait

L_0486:
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8026, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0498:
    EvCameraInit
    EvCameraUnbind
    VMReturn

L_049E:
    EvCameraWait
    EvCameraMoveToDefault 30
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    VMReturn

VictoryRoad_Trigger_NEncounter:
    ActorsPauseAll
    ActorCommandExec 255, VictoryRoad_Movement_NEncounter_Player
    ActorCommandWait
    ActorWalkRoute 255, 80, 50, 1, 8, 0
    ActorCommandWait
    VMSleep 16
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x508000, 0x5004f, 0x308000, 30
    ActorWalkRoute 0, 80, 47, 1, 14, 1
    ActorCommandWait
    EvCameraWait
    // "N: [f000]븉\u0001\u0001You came...[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VictoryRoad_Text_NCame, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, VictoryRoad_Movement_NEncounter_Npc0_1
    ActorCommandWait
    // "[f000]븉\u0001\u0001The Pokémon League is\njust past Victory Road.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VictoryRoad_Text_PokemonLeagueJustPast, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, VictoryRoad_Movement_NEncounter_Npc0_2
    ActorCommandWait
    // "[f000]븉\u0001\u0001Pokémon battles do nothing\nmore than hurt Pokémon...[f000]븁\u0000\nThat's how I understood it,\nand that's why I hated battles.[f000]븁\u0000\nBut it's not that simple.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VictoryRoad_Text_PokemonBattlesNothingMore, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, VictoryRoad_Movement_NEncounter_Npc0_3
    ActorCommandWait
    ActorCommandExec 0, VictoryRoad_Movement_NEncounter_Npc0_4
    ActorCommandWait
    // "[f000]븉\u0001\u0001Pokémon battles decide\nwinners and losers, it's true.[f000]븁\u0000\nYet they do so much more.[f000]븁\u0000\nYour Pokémon! You!\nYour opponents! And their Pokémon![f000]븁\u0000\nEveryone can see what wonderful\nthings the others have to contribute![f000]븁\u0000\nThat's right! Accepting different ideas--\ndifferent beings--changes the world[f000]븀\u0000\nlike a chemical reaction![f000]븁\u0000\nPokémon battles are like a catalyst:\na small component that leads to[f000]븀\u0000\nbig changes![f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VictoryRoad_Text_PokemonBattlesDecideWinners, 0, 0, 0
    // "[f000]븉\u0001\u0001My friend Reshiram taught me that...[f000]븁\u0000\nAnd it's the formula I've\nderived from traveling the world.[f000]븁\u0000\nI want you to think for\nyourself about what it means.[f000]븉\u0001\u0000[f000]븁\u0000"
    // "[f000]븉\u0001\u0001My friend Zekrom taught me that...[f000]븁\u0000\nAnd it's the formula I've derived\nfrom traveling the world.[f000]븁\u0000\nI want you to think for\nyourself about what it means.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessageVersioned 1024, VictoryRoad_Text_FriendReshiramTaughtIts, VictoryRoad_Text_FriendZekromTaughtIts, 0, 0, 0
    VMCall L_05F8
    // "[f000]븉\u0001\u0001Here!\nTake this with you![f000]븁\u0000\nThe new Victory Road has areas that\nare only accessible with Waterfall.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VictoryRoad_Text_HereTakeNewVictory, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, VictoryRoad_Movement_NEncounter_Npc0_4
    ActorCommandWait
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 424
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "[f000]븉\u0001\u0001Yes!\nIf it's your Pokémon and you...[f000]븁\u0000\nYou will get past the Pokémon League\nand recognize your own truth![f000]븁\u0000\nThat's what I see in store for you![f000]븁\u0000"
    // "[f000]븉\u0001\u0001Yes!\nIf it's your Pokémon and you...[f000]븁\u0000\nYou will get past the Pokémon League\nand recognize your own ideals![f000]븁\u0000\nThat's what I see in store for you![f000]븁\u0000"
    ActorMessageVersioned 1024, VictoryRoad_Text_YesIfItsPokemon_2, VictoryRoad_Text_YesIfItsPokemon, 0, 0, 0
    MessageWindowCloseAll
    EvCameraMoveToDefault 30
    ActorWalkRoute 0, 81, 56, 1, 8, 0
    VMSleep 16
    ActorCommandExec 255, VictoryRoad_Movement_NEncounter_Npc0_2
    ActorCommandWait
    ActorDelete 0
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    FlagSet EVENT_FLAG_VICTORY_ROAD_HIDE_N_ENCOUNTER_ACTOR
    WorkSetConst EVENT_WORK_VICTORY_ROAD_N_ENCOUNTER_STATE, 1
    HollowRivalSetValue 1, 37
    FlagSet EVENT_FLAG_GIANT_CHASM_6_HIDE_RIVAL
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_05F8:
    WorkSetConst 0x8028, 0
    WorkSetConst 0x8029, 0
    WorkSetConst 0x802a, 0
    WorkSetConst 0x802b, 0
    WorkSetConst 0x802c, 0
    PokemonPartyGetCount 0x8028, 0

L_061C:
    VMStackPush 0x8028
    VMStackPush 0x8029
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_0667
    PokemonPartyGetParam 0x802b, 0x8029, 178
    VMStackPush 0x802b
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_065B
    PokemonPartyGetSpecies 0x802a, 0x8029
    WordSetPokemonSpecies 0, 0x802a
    WorkSetConst 0x802c, 1

L_065B:
    WorkAdd 0x8029, 1
    VMJump L_061C

L_0667:
    VMStackPush 0x802c
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0694
    MessageWindowCloseAll
    ActorCommandExec 0, VictoryRoad_Movement_NEncounter_Npc0_5
    ActorCommandWait
    // "[f000]븉\u0001\u0001What's this?\nWhy, you're the...[f000]븁\u0000\nYou're the [f000]ā\u0001\u0000 that helped me\nthat time, aren't you?[f000]븀\u0000\nHey, thanks![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VictoryRoad_Text_WhatsWhyYoureYoure, 0, 0, 0
    MessageWindowCloseAll

L_0694:
    VMReturn
    .balign 4, 0

VictoryRoad_Movement_NEncounter_Npc0_5:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

VictoryRoad_Movement_Arrival_Player_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

VictoryRoad_Movement_Arrival_Player_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

VictoryRoad_Movement_NEncounter_Npc0_3:
    Move MOVEMENT_ANIM_WAIT_END_INIT10_SE, 1
    MoveEnd

VictoryRoad_Movement_NEncounter_Player:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

VictoryRoad_Movement_NEncounter_Npc0_4:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

VictoryRoad_Movement_NEncounter_Npc0_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

VictoryRoad_Movement_NEncounter_Npc0_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

VictoryRoad_Sign_BadgeCheck:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Badge Check Gate Ahead"
    MessagePlaceSign VictoryRoad_Text_BadgeCheckGateAhead, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VictoryRoad_Sign_PokemonLeague:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "The Pokémon League\nis through this tunnel!"
    MessagePlaceSign VictoryRoad_Text_PokemonLeagueThroughTunnel, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
