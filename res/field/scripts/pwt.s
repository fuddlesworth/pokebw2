#include "asm/field_script.inc"
#include "text/script/pwt.h"

    ScriptEntry PWT_Trigger_ClayBuilding
    ScriptEntry PWT_Init_CherenColressScene
    ScriptEntry PWT_Event_ShadowTriadChase
    ScriptEntry PWT_Npc_Colress
    ScriptEntry PWT_Init_SetNpcPosition
    ScriptEntry PWT_Init_SetPosition
    ScriptEntry PWT_Npc_Worker
    ScriptEntry PWT_Npc_BackersFPledge
    ScriptEntry PWT_Npc_Model29Husband
    ScriptEntry PWT_Npc_Roughneck
    ScriptEntry PWT_Npc_VeteranFrontier
    ScriptEntry PWT_Npc_BattleGirl
    ScriptEntry PWT_Npc_Smasher
    ScriptEntry PWT_Npc_HiddenPowerGuide
    ScriptEntry PWT_Npc_BackpackerF
    ScriptEntry PWT_Npc_WorkerCave
    ScriptEntry PWT_Init_Empty
    ScriptEntry PWT_Sign_Tournament
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

L_005C:
    VMStackPush EVENT_WORK_PWT_CLAY_BUILDING_STATE
    VMStackPushConst 2
    VMStackCmp CMP_LT
    VMStackPush EVENT_WORK_PWT_CLAY_BUILDING_STATE
    VMStackPushConst 3
    VMStackCmp CMP_GT
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_0089
    ObjInitWarpGPosition 3, 202, 0, 492

L_0089:
    VMReturn

PWT_Init_SetNpcPosition:
    VMCall L_005C
    VMStackPush EVENT_WORK_PWT_CLAY_BUILDING_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00B0
    ObjInitNPCGPosition 9, 1, 197, 0, 468

L_00B0:
    VMHalt

PWT_Init_Empty:
    VMCall L_005C
    VMHalt

PWT_Init_SetPosition:
    VMStackPush EVENT_WORK_PWT_CLAY_BUILDING_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00DF
    ActorSetGPosition 6, 196, 0, 468, 0
    VMJump L_010A

L_00DF:
    VMStackPush EVENT_WORK_PWT_CLAY_BUILDING_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_010A
    ActorSetGPosition 6, 196, 65535, 490, 3
    ActorSetGPosition 8, 198, 65535, 490, 2

L_010A:
    VMHalt

PWT_Trigger_ClayBuilding:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8022
    VMStackPushConst 466
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0137
    ActorCommandExec 255, PWT_Movement_ClayBuilding_Player_1
    ActorCommandWait
    VMJump L_018D

L_0137:
    VMStackPush 0x8022
    VMStackPushConst 467
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_015A
    ActorCommandExec 255, PWT_Movement_ClayBuilding_Player_2
    ActorCommandWait
    VMJump L_018D

L_015A:
    VMStackPush 0x8022
    VMStackPushConst 468
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_017D
    ActorCommandExec 255, PWT_Movement_ClayBuilding_Player_3
    ActorCommandWait
    VMJump L_018D

L_017D:
    ActorWalkRoute 255, 197, 469, 0, 8, 0
    ActorCommandWait

L_018D:
    ActorCommandExec 6, PWT_Movement_ClayBuilding_Npc6_1
    ActorCommandExec 7, PWT_Movement_ClayBuilding_Npc6_1
    VMStackPush 0x8022
    VMStackPushConst 469
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_01B8
    ActorCommandExec 255, PWT_Movement_ClayBuilding_Player_4

L_01B8:
    ActorCommandWait
    // "Clay: Here we are![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt_Text_ClayHereWe, 7, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 6, PWT_Movement_ClayBuilding_Player_4
    ActorCommandExec 7, PWT_Movement_ClayBuilding_Player_4
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 8024, 0, 0xed000, 0xc58000, 0, 0x1ce3000, 40
    EvCameraWait
    ActorCommandWait
    // "Whaddya think?\nGreat buildin', huh?[f000]븁\u0000\nHere's where the Pokémon World\nTournament takes place![f000]븀\u0000\nAin't she purty?[f000]븁\u0000\nFollow me, tads![f000]븁\u0000"
    InfoMessage Pwt_Text_WhaddyaThinkGreatBuildin, 2
    InfoMessageClose
    EvCameraMoveToDefault 40
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    ActorCommandExec 7, PWT_Movement_ClayBuilding_Npc7
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 7
    SEWait
    ActorCommandExec 255, PWT_Movement_ClayBuilding_Player_5
    VMSleep 12
    ActorCommandExec 6, PWT_Movement_ClayBuilding_Npc6_2
    ActorCommandWait
    WorkSetConst EVENT_WORK_PWT_CLAY_BUILDING_STATE, 1
    FlagSet EVENT_FLAG_PWT_HIDE_RIVAL_PASSERBY
    FlagSet EVENT_FLAG_PWT_HIDE_CLAY_PASSERBY
    FlagSet EVENT_FLAG_ASPERTIA_CITY_GYM_HIDE_CHEREN
    RTReserveScript SCRIPT_ID(PWT2_Event_ClayCherenScene)
    MapChangeWarp ZONE_PWT_2, 15, 26, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PWT_Movement_ClayBuilding_Player_1:
    Move MOVEMENT_WALK_DOWN_8F, 3
    Move MOVEMENT_WALK_RIGHT_8F, 6
    MoveEnd

PWT_Movement_ClayBuilding_Player_2:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 6
    MoveEnd

PWT_Movement_ClayBuilding_Player_3:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 6
    MoveEnd

PWT_Movement_ClayBuilding_Npc7:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 3
    MoveEnd

PWT_Movement_ClayBuilding_Player_5:
    Move MOVEMENT_WALK_UP_8F, 4
    MoveEnd

PWT_Movement_ClayBuilding_Npc6_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 2
    MoveEnd

PWT_Init_CherenColressScene:
    ActorsPauseAll
    FlagReset EVENT_FLAG_PWT_HIDE_RIVAL_PASSERBY
    FlagReset EVENT_FLAG_PWT_HIDE_CHEREN_PASSERBY
    FlagReset EVENT_FLAG_PWT_HIDE_COLRESS
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0xc58000, 0, 0x1d48000, 10
    ActorCommandExec 255, PWT_Movement_CherenColressScene_Player
    VMSleep 12
    SEPlay SEQ_SE_KAIDAN
    ActorAdd 6
    SEWait
    ActorCommandExec 6, PWT_Movement_CherenColressScene_Npc6_1
    VMSleep 12
    ActorAdd 8
    ActorCommandExec 8, PWT_Movement_CherenColressScene_Npc8_1
    EvCameraWait
    ActorCommandWait
    WordSetPlayerName 0
    // "Cheren: I barely recognized\nyou and [f000]Ā\u0001\u0000.[f000]븁\u0000\nYou two are way different from when\nwe battled in Aspertia City![f000]븁\u0000\nTraveling with Pokémon makes\neveryone grow so much...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt_Text_CherenBarelyRecognizedTwo, 8, 0, 0
    ActorNew 186, 470, 2, 251, 293, 0
    ActorCommandExec 251, PWT_Movement_CherenColressScene_Npc251
    VMSleep 48
    ActorCommandExec 6, PWT_Movement_CherenColressScene_Npc6_2
    ActorCommandWait
    MessageWindowCloseAll
    ActorCommandExec 255, PWT_Movement_ClayBuilding_Npc6_1
    ActorCommandExec 8, PWT_Movement_ClayBuilding_Npc6_1
    ActorCommandWait
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: What was that just now?![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt_Text_WhatJustNow, 6, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 8, PWT_Movement_CherenColressScene_Npc8_2
    ActorCommandExec 255, PWT_Movement_ClayBuilding_Player_4
    ActorCommandWait
    // "I'm going after him!\n[f000]Ā\u0001\u0000, come with me![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt_Text_ImGoingAfterHim, 6, 0, 0
    MessageWindowCloseAll
    // "Stop.[f000]븁\u0000"
    InfoMessage Pwt_Text_Stop, 1
    MessageWindowCloseAll
    SEPlay SEQ_SE_KAIDAN
    ActorAdd 9
    SEWait
    BGMPlay SEQ_BGM_E_ACHROMA
    ActorCommandExec 9, PWT_Movement_CherenColressScene_Npc9_1
    VMSleep 8
    ActorCommandExec 6, PWT_Movement_ClayBuilding_Player_4
    ActorCommandExec 8, PWT_Movement_ClayBuilding_Player_4
    ActorCommandWait
    // "Colress: There's no reason\nfor you to stick your necks into[f000]븀\u0000\nsomething so dangerous![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt_Text_ColressTheresNoReason, 9, 0, 0
    MessageWindowCloseAll
    // "[f000]Ā\u0001\u0001: The Pokémon I'm looking\nfor--my little sister's Purrloin--it[f000]븀\u0000\nmight be with them![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt_Text_PokemonImLookingLittle, 6, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 6, 196, 480, 1, 4, 1
    VMSleep 12
    ActorCommandExec 8, PWT_Movement_ClayBuilding_Npc6_1
    ActorCommandExec 255, PWT_Movement_ClayBuilding_Npc6_1
    ActorCommandWait
    ActorCommandExec 255, PWT_Movement_ClayBuilding_Player_4
    ActorCommandWait
    // "Cheren: I'm going, too![f000]븁\u0000\nI've got his back![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt_Text_CherenImGoingToo, 8, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 8, 196, 480, 1, 8, 1
    VMSleep 24
    ActorCommandExec 255, PWT_Movement_ClayBuilding_Npc6_1
    ActorCommandWait
    ActorCommandExec 9, PWT_Movement_CherenColressScene_Npc9_2
    VMSleep 8
    ActorCommandExec 255, PWT_Movement_ClayBuilding_Player_4
    ActorCommandWait
    // "Colress: I don't understand.\nThat's not courage, it's recklessness![f000]븁\u0000\nDoes he think anything is possible simply\nbecause he has Pokémon with him?[f000]븁\u0000\nNo, no...\nThat's not possible.[f000]븁\u0000\nAll Trainers and Pokémon are bound\nto one another by Poké Balls...[f000]븁\u0000\nThen maybe it is this bond that will allow\nTrainers to overcome the impossible if[f000]븀\u0000\nthey trust their partner Pokémon.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt_Text_ColressDontUnderstandThats, 9, 0, 0
    MessageWindowCloseAll
    EvCameraMoveToDefault 10
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    BGMChangeMap
    ActorDelete 6
    ActorDelete 8
    ActorDelete 251
    WorkSetConst EVENT_WORK_PWT_CLAY_BUILDING_STATE, 3
    FlagSet EVENT_FLAG_PWT_HIDE_RIVAL_PASSERBY
    FlagSet EVENT_FLAG_PWT_HIDE_CHEREN_PASSERBY
    FlagSet EVENT_FLAG_PWT_2_HIDE_COLRESS
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_HIDE_CHEREN_MULTI_BATTLE
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_HIDE_CORRIDOR_GRUNTS
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_HIDE_ZINZOLIN_CHEREN
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_CHEREN_DISGUISE_STATE, 1
    HollowRivalSetValue 1, 15
    HollowRivalSetValue 2, 3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PWT_Movement_CherenColressScene_Player:
    Move MOVEMENT_WALK_DOWN_8F, 4
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PWT_Movement_CherenColressScene_Npc6_1:
    Move MOVEMENT_WALK_DOWN_8F, 3
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PWT_Movement_CherenColressScene_Npc8_1:
    Move MOVEMENT_WALK_DOWN_8F, 3
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PWT_Movement_CherenColressScene_Npc251:
    Move MOVEMENT_WALK_RIGHT_4F, 10
    Move MOVEMENT_WALK_DOWN_4F, 10
    MoveEnd

PWT_Movement_CherenColressScene_Npc6_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

PWT_Movement_CherenColressScene_Npc9_1:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PWT_Movement_CherenColressScene_Npc9_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

PWT_Event_ShadowTriadChase:
    ActorsPauseAll
    ActorCommandExec 6, PWT_Movement_ShadowTriadChase_Npc6
    ActorCommandWait
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: The Shadow Triad?\nWhat's their deal, anyway![f000]븁\u0000\nAAAAH!\nTeam Plasma! Where did you vanish to![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt_Text_ShadowTriadWhatsTheir, 6, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 6, 196, 476, 1, 4, 1
    ActorCommandWait
    ActorDelete 6
    ActorCommandExec 8, PWT_Movement_ShadowTriadChase_Npc8_1
    ActorCommandWait
    // "Cheren: The Shadow Triad...[f000]븁\u0000\nWith their superhuman powers, they\ncan immobilize people and then disappear![f000]븁\u0000\nBut I'm more concerned with what\nZinzolin said...[f000]븁\u0000\n“Once again, we will use the\nlegendary Dragon-type Pokémon[f000]븀\u0000\nand we will rule the Unova region!\"[f000]븀\u0000\nWhat could that mean?[f000]븁\u0000\nThe legendary Dragon-type Pokémon\nReshiram and Zekrom[f000]븀\u0000\naren't in Unova anymore...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt_Text_CherenShadowTriadTheir, 8, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 8, PWT_Movement_ShadowTriadChase_Npc8_2
    ActorCommandWait
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000.[f000]븁\u0000\nThere's something I want to look into,\nso I'm going to head to Route 6![f000]븁\u0000\nBe careful out there![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt_Text_TheresSomethingWantLook, 8, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 8, 197, 476, 1, 8, 1
    ActorCommandWait
    ActorDelete 8
    WorkSetConst EVENT_WORK_PWT_CLAY_BUILDING_STATE, 5
    FlagSet EVENT_FLAG_PWT_HIDE_RIVAL_PASSERBY
    FlagSet EVENT_FLAG_PWT_HIDE_CHEREN_PASSERBY
    FlagReset EVENT_FLAG_ROUTE_6_HIDE_CHEREN_PASSERBY
    FlagReset EVENT_FLAG_ROUTE_6_2_HIDE_CHEREN
    WorkSetConst EVENT_WORK_WORLD_TOURNAMENT_PREPARATION_STATE, 3
    WorkSetConst EVENT_WORK_ROUTE_6_CHEREN_INTRO_STATE, 1
    WorkSetConst EVENT_WORK_ROUTE_6_COBALION_APPEAR_STATE, 1
    FlagSet EVENT_FLAG_CHARGESTONE_CAVE_2_HIDE_WORKER
    HollowRivalSetValue 2, 5
    HollowRivalSetValue 1, 17
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PWT_Movement_ShadowTriadChase_Npc6:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PWT_Movement_ShadowTriadChase_Npc8_2:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PWT_Npc_Colress:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Colress: Trust...\nIt's too much of an unknown factor.[f000]븁\u0000\nBut if believing in your Pokémon\ngives you the courage to stand up[f000]븀\u0000\nto Team Plasma...[f000]븁\u0000\nAnd the courage to help your friends...[f000]븁\u0000\nThen follow them south to the dock!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt_Text_ColressTrustItsToo, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT_Npc_Worker:
    ActorsPauseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    VMStackPush 0x8005
    VMStackPush 0x8006
    WorkSet 0x8000, 540
    WorkSet 0x8001, 1
    WorkSet 0x8002, 448
    WorkSet 0x8003, 14
    WorkSet 0x8004, 15
    WorkSet 0x8005, 15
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

PWT_Npc_BackersFPledge:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Water Pledge,\nFire Pledge,[f000]븀\u0000\nand Grass Pledge.[f000]븁\u0000\nWhen combinations of these\nthree moves are used in battle,[f000]븀\u0000\nspecial things happen!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt_Text_WaterPledgeFirePledge, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT_Npc_Model29Husband:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My husband can teach some Pokémon the\nultimate moves! I'll tell you their names.[f000]븁\u0000\nThe blazing Fire-type Pokémon:\nCharizard, Typhlosion, Blaziken,[f000]븀\u0000\nInfernape, and Emboar![f000]븁\u0000\nThe restless Water-type Pokémon:\nBlastoise, Feraligatr, Swampert,[f000]븀\u0000\nEmpoleon, and Samurott![f000]븁\u0000\nThe quiet Grass-type Pokémon:\nVenusaur, Meganium, Sceptile,[f000]븀\u0000\nTorterra, and Serperior!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt_Text_HusbandCanTeachSome, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT_Npc_Roughneck:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "What kind of Trainers will come?\nWhat kind of battle will it be?"
    ParentActorMessage MSGFILE_SCRIPT, Pwt_Text_WhatKindTrainersWill, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT_Npc_VeteranFrontier:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When battling in front of people,\nit's well known that you should stand[f000]븀\u0000\nyour ground and not dance around.[f000]븁\u0000\nBut I can't resist moves that groove,\nlike Petal Dance, Quiver Dance,[f000]븀\u0000\nFiery Dance, and Dragon Dance.[f000]븁\u0000\nAnd on rare occasions, even Lunar Dance!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt_Text_WhenBattlingFrontPeople, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT_Npc_BattleGirl:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The crowd will go wild for my Pokémon!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt_Text_CrowdWillGoWild, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT_Npc_Smasher:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Isn't it wonderful how people\nchallenging themselves helps[f000]븀\u0000\nbring the world together!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt_Text_IsntWonderfulHowPeople, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT_Npc_BackpackerF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "A ship's only really a ship when\nit's crossing an ocean.[f000]븀\u0000\nDocked ships sure look lonely."
    ParentActorMessage MSGFILE_SCRIPT, Pwt_Text_ShipsOnlyReallyShip, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT_Npc_WorkerCave:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "That cave down there\nis the Relic Passage![f000]븁\u0000\nIt was recently discovered,\nbut amazingly, it's...[f000]븁\u0000\nWait? Where was it\nconnected to again?"
    ParentActorMessage MSGFILE_SCRIPT, Pwt_Text_CaveDownThereRelic, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT_Sign_Tournament:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "The Pokémon World Tournament\naka the PWT[f000]븀\u0000\nCall it what you like!"
    MessagePlaceSign Pwt_Text_PokemonWorldTournamentAka, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT_Npc_HiddenPowerGuide:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_PWT_TALKED_TO_HIDDEN_POWER_GUIDE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0779
    // "When a Pokémon learns the move\nHidden Power, somehow I can tell[f000]븀\u0000\nwhat type that move will be![f000]븁\u0000\nShould I tell you what type of\nHidden Power your Pokémon will learn?"
    ParentActorMessage MSGFILE_SCRIPT, Pwt_Text_WhenPokemonLearnsMove, 0, 0
    FlagSet EVENT_FLAG_PWT_TALKED_TO_HIDDEN_POWER_GUIDE
    VMJump L_0783

L_0779:
    // "Now that I'm aware of my hidden power,\nI can tell you what type of Hidden Power[f000]븀\u0000\nyour Pokémon will learn![f000]븀\u0000\nDo you want to know?"
    ParentActorMessage MSGFILE_SCRIPT, Pwt_Text_NowImAwareHidden, 0, 0

L_0783:
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_07AA
    // "If you want to know, ask me, and I'll\nactivate my hidden power for you!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt_Text_IfWantKnowAsk, 0, 0
    VMJump L_07B2

L_07AA:
    ActorMessageClose
    VMCall L_07BC

L_07B2:
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_07BC:
    WorkSetConst 0x8023, 0
    CallPokemonSelect 0, 0x8010, 0x8023, 0
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_07EB
    // "If you want to know, ask me, and I'll\nactivate my hidden power for you!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt_Text_IfWantKnowAsk, 0, 0
    VMReturn

L_07EB:
    PokemonPartyIsEgg 0x8010, 0x8023
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0810
    // "It's not possible for an Egg to use\nHidden Power!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt_Text_ItsNotPossibleEgg, 0, 0
    VMReturn

L_0810:
    PokemonPartyGetHiddenPowerType 0x8010, 0x8023
    VMStackPush 0x8010
    VMStackPushConst 17
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0835
    // "I'm sorry, but this Pokémon can't learn\nto use Hidden Power."
    ParentActorMessage MSGFILE_SCRIPT, Pwt_Text_ImSorryButPokemon, 0, 0
    VMReturn

L_0835:
    WordSetPokemonTypeName 0, 0x8010
    DebugPrint 0x8010
    PokemonPartyHasMove 0x8010, 237, 0x8023
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0869
    // "The type of this Pokémon's\nHidden Power is [f000]ă\u0001\u0000!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt_Text_TypePokemonsHiddenPower, 0, 0
    VMJump L_0873

L_0869:
    // "If this Pokémon were to learn\nHidden Power, the move's type[f000]븀\u0000\nwould be [f000]ă\u0001\u0000!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt_Text_IfPokemonWereLearn, 0, 0

L_0873:
    VMReturn
    .byte 0x28
    .byte 0x00
    .byte 0x23
    Move MOVEMENT_DASH_STEP_DOWN_FACE_UP_4F, 0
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

PWT_Movement_ClayBuilding_Player_4:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PWT_Movement_ClayBuilding_Npc6_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PWT_Movement_CherenColressScene_Npc8_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PWT_Movement_ShadowTriadChase_Npc8_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
