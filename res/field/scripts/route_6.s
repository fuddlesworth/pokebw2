#include "asm/field_script.inc"
#include "text/script/route_6.h"

    ScriptEntry Route6_Sign_Route6
    ScriptEntry Route6_Sign_TrainerTips
    ScriptEntry Route6_Sign_ResearchLab
    ScriptEntry Route6_Trigger_CherenIntro
    ScriptEntry Route6_Trigger_CobalionAppear
    ScriptEntry Route6_Npc_Artist
    ScriptEntry Route6_Npc_CobalionWitness
    ScriptEntry Route6_Npc_Backer
    ScriptEntry Route6_Npc_Hiker
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

Route6_Trigger_CherenIntro:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    BGMPlay SEQ_BGM_E_CHEREN
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    WorkCmpConst 0x8022, 371
    VMJumpIf CMP_EQ, L_005D
    VMJump L_006B

L_005D:
    ActorCommandExec 8, Route6_Movement_CherenIntro_Npc8_1
    VMJump L_00F7

L_006B:
    WorkCmpConst 0x8022, 372
    VMJumpIf CMP_EQ, L_007E
    VMJump L_008C

L_007E:
    ActorCommandExec 8, Route6_Movement_CherenIntro_Npc8_2
    VMJump L_00F7

L_008C:
    WorkCmpConst 0x8022, 373
    VMJumpIf CMP_EQ, L_009F
    VMJump L_00AD

L_009F:
    ActorCommandExec 8, Route6_Movement_CherenIntro_Npc8_3
    VMJump L_00F7

L_00AD:
    WorkCmpConst 0x8022, 374
    VMJumpIf CMP_EQ, L_00C0
    VMJump L_00CE

L_00C0:
    ActorCommandExec 8, Route6_Movement_CherenIntro_Npc8_4
    VMJump L_00F7

L_00CE:
    WorkCmpConst 0x8022, 375
    VMJumpIf CMP_EQ, L_00E1
    VMJump L_00F7

L_00E1:
    ActorCommandExec 8, Route6_Movement_CherenIntro_Npc8_5
    ActorCommandExec 255, Route6_Movement_CherenIntro_Player_1
    VMJump L_00F7

L_00F7:
    ActorCommandWait
    // "Cheren: Oh, [f000]Ā\u0001\u0000.\nCan you come with me for a moment?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route6_Text_CherenOhCanCome, 8, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 8, 135, 370, 1, 8, 0
    ActorWalkRoute 255, 135, 371, 1, 8, 0
    ActorCommandWait
    WorkSetConst 0x8023, 0
    BMCreateHandleByGPosition 0x8023, 1, 135, 369
    BMHndAudioVisualAnimPlay 0x8023, 0
    BMHndAnimWait 0x8023
    WorkSetConst 0x8023, 0
    ActorCommandExec 8, Route6_Movement_CherenIntro_Npc8_6
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 8
    SEWait
    ActorCommandExec 255, Route6_Movement_CherenIntro_Player_2
    ActorCommandWait
    BGMChangeMap
    WorkSetConst EVENT_WORK_ROUTE_6_CHEREN_INTRO_STATE, 2
    FlagSet EVENT_FLAG_ROUTE_6_HIDE_CHEREN_PASSERBY
    RTReserveScript SCRIPT_ID(Route6_2_Event_CherenTalk)
    MapChangeWarp ZONE_ROUTE_6_2, 6, 9, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

Route6_Movement_CherenIntro_Npc8_1:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 2
    MoveEnd

Route6_Movement_CherenIntro_Npc8_2:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    MoveEnd

Route6_Movement_CherenIntro_Npc8_3:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    MoveEnd

Route6_Movement_CherenIntro_Npc8_4:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    MoveEnd

Route6_Movement_CherenIntro_Npc8_5:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 2
    MoveEnd

Route6_Movement_CherenIntro_Player_2:
    Move MOVEMENT_WALK_UP_8F, 2
    MoveEnd

Route6_Trigger_CobalionAppear:
    ActorsPauseAll
    FlagReset EVENT_FLAG_ROUTE_6_HIDE_COBALION_WITNESS
    FlagReset EVENT_FLAG_ROUTE_6_HIDE_ARTIST
    ActorNew 110, 353, 1, 251, 369, 0
    PVPlay 638, 0
    // "Kawbraa!"
    ScreamMessage Route6_Text_Kawbraa, 1
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    PlayerGetDirection 0x8020
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_020E
    ActorCommandExec 255, Route6_Movement_CobalionAppear_Player_1
    ActorCommandWait

L_020E:
    ActorCommandExec 255, Route6_Movement_CobalionAppear_Player_2
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    ActorAnimationInit 251
    ActorAnimationPlay 0
    SEPlay SEQ_SE_SW_KOBALON_01
    ActorAnimationWait
    SEWait
    VMSleep 30
    // "Kawbraa!"
    ActorMessage MSGFILE_SCRIPT, Route6_Text_Kawbraa, 251, 0, 0
    PVPlay 638, 0
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    VMSleep 12
    ActorAnimationPlay 1
    SEPlay SEQ_SE_SW_KOBALON_02
    ActorAnimationWait
    SEWait
    ActorAnimationFree
    ActorDelete 251
    ActorAdd 10
    ActorAdd 9
    PlayerGetGPosition 0x8021, 0x8022
    ActorSetGPosition 9, 102, 0, 372, 0
    VMSleep 30
    WorkAdd 0x8022, 2
    ActorWalkRoute 10, 103, 367, 1, 16, 1
    VMSleep 8
    ActorWalkRoute 9, 102, 367, 1, 16, 1
    VMSleep 30
    VMStackPush 0x8021
    VMStackPushConst 102
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02C9
    ActorCommandExec 255, Route6_Movement_CobalionAppear_Player_3
    VMJump L_02F2

L_02C9:
    VMStackPush 0x8021
    VMStackPushConst 104
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02EA
    ActorCommandExec 255, Route6_Movement_CobalionAppear_Player_4
    VMJump L_02F2

L_02EA:
    ActorCommandExec 255, Route6_Movement_CobalionAppear_Player_5

L_02F2:
    ActorCommandWait
    // "Rood: That Pokémon...?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route6_Text_RoodPokemon, 10, 6, 0
    MessageWindowCloseAll
    // "Elderly Man: It's the legendary Pokémon\ncalled Cobalion![f000]븁\u0000\nI told you the story the other\nday, right?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route6_Text_ElderlyManItsLegendary, 9, 4, 0
    MessageWindowCloseAll
    // "Rood: Oh, Cobalion!\nWhat a noble presence![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route6_Text_RoodOhCobalionWhat, 10, 6, 0
    MessageWindowCloseAll
    // "Elderly Man: They say the three Pokémon\nCobalion, Virizion, and Terrakion[f000]븀\u0000\nfought against people to protect[f000]븀\u0000\nPokémon from the war those[f000]븀\u0000\npeople started...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route6_Text_ElderlyManTheySay, 9, 4, 0
    // "When people fight, there's no peace for\nPokémon, either.[f000]븁\u0000\nThe three legends learned that\nthe deeds of humans could lead[f000]븀\u0000\nto dire consequences for their world.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route6_Text_WhenPeopleFightTheres, 9, 4, 0
    MessageWindowCloseAll
    ActorCommandExec 9, Route6_Movement_CobalionAppear_Artist
    ActorCommandWait
    // "But... Why did it show up\nin front of people?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route6_Text_ButWhyDidShow, 9, 4, 0
    // "Is it patrolling the Unova region\nto protect Pokémon because it fears for[f000]븀\u0000\ntheir safety after the commotion caused[f000]븀\u0000\nby Team Plasma two years ago?[f000]븁\u0000\nOr does it sense a new problem...?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route6_Text_PatrollingUnovaRegionProtect, 9, 4, 0
    MessageWindowCloseAll
    // "Rood: Unforgivable...[f000]븁\u0000\nSo the reach of Ghetsis's ambition\nand malice is growing ever wider and[f000]븀\u0000\nwarping the lives of all it touches...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route6_Text_RoodUnforgivableReachGhetsiss, 10, 6, 0
    MessageWindowCloseAll
    ActorCommandExec 10, Route6_Movement_CherenIntro_Npc8_6
    ActorCommandWait
    // "Did Cobalion appear in front of you\nmerely by accident?[f000]븁\u0000\nOr to plead with you to solve a problem?[f000]븁\u0000\nUnlike Lord N, I don't have the ability\nto understand the minds of Pokémon.[f000]븁\u0000\nTherefore, I don't know\nwhat that Pokémon is thinking.[f000]븁\u0000\nBut if you can befriend Cobalion,\nit will be a great asset to you[f000]븀\u0000\non your journey."
    ActorMessage MSGFILE_SCRIPT, Route6_Text_DidCobalionAppearFront, 10, 6, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_ROUTE_6_HIDE_COBALION_WITNESS
    FlagSet EVENT_FLAG_ROUTE_6_HIDE_ARTIST
    WorkSetConst EVENT_WORK_ROUTE_6_COBALION_APPEAR_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route6_Movement_CobalionAppear_Player_3:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Route6_Movement_CobalionAppear_Player_4:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Route6_Npc_Artist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Not just people and Pokémon...[f000]븁\u0000\nIt's best for all creatures to accept\nand trust one another..."
    ParentActorMessage MSGFILE_SCRIPT, Route6_Text_NotJustPeoplePokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route6_Npc_CobalionWitness:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Did Cobalion appear in front of you\nmerely by accident?[f000]븁\u0000\nOr to plead with you to solve a problem?[f000]븁\u0000\nUnlike Lord N, I don't have the ability\nto understand the minds of Pokémon.[f000]븁\u0000\nTherefore, I don't know\nwhat that Pokémon is thinking.[f000]븁\u0000\nBut if you can befriend Cobalion,\nit will be a great asset to you[f000]븀\u0000\non your journey."
    ParentActorMessage MSGFILE_SCRIPT, Route6_Text_DidCobalionAppearFront, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route6_Npc_Backer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Water Absorb and Dry Skin.[f000]븁\u0000\nPokémon with those Abilities love\nWater-type moves and rainy weather. ♪[f000]븁\u0000\nThe Gym Leader in Aspertia City\nis very familiar with Pokémon Abilities,[f000]븀\u0000\nisn't he?[f000]븁\u0000\nOh, do you know him? Then you can ask him\nabout Abilities through the Xtransceiver!"
    ParentActorMessage MSGFILE_SCRIPT, Route6_Text_WaterAbsorbDrySkin, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route6_Npc_Hiker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Chargestone Cave is great![f000]븁\u0000\nThe Ferroseed I met here\nwere absolutely adorable!"
    ParentActorMessage MSGFILE_SCRIPT, Route6_Text_ChargestoneCaveGreatFerroseed, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route6_Sign_Route6:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 6"
    MessagePlaceSign Route6_Text_Route6, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route6_Sign_TrainerTips:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips![f000]븁\u0000\n\nYou can register certain items with\nthe Y Button to use them easily![f000]븁\u0000\nLook for a square check box beside\nthe name of a Key Item."
    MessagePlaceSign Route6_Text_TrainerTipsCanRegister, 0
    MessagePlaceSignClose
    FlagSet EVENT_FLAG_READ_TRAINER_TIPS_ROUTE_6
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route6_Sign_ResearchLab:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Researching the Year's Seasons:\nThe Season Research Lab"
    MessagePlaceSign Route6_Text_ResearchingYearsSeasonsSeason, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

Route6_Movement_CherenIntro_Npc8_6:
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

Route6_Movement_CherenIntro_Player_1:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

Route6_Movement_CobalionAppear_Player_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route6_Movement_CobalionAppear_Player_5:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

Route6_Movement_CobalionAppear_Player_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

Route6_Movement_CobalionAppear_Artist:
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
