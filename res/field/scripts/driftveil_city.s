#include "asm/field_script.inc"
#include "text/script/driftveil_city.h"

    ScriptEntry DriftveilCity_Sign_Welcome
    ScriptEntry DriftveilCity_Sign_Drawbridge
    ScriptEntry DriftveilCity_Sign_Billowing
    ScriptEntry DriftveilCity_Sign_Market
    ScriptEntry DriftveilCity_Sign_Gym
    ScriptEntry DriftveilCity_Npc_BikerCharles
    ScriptEntry DriftveilCity_Npc_WorkerGymClay
    ScriptEntry DriftveilCity_Npc_RoodBattle
    ScriptEntry DriftveilCity_Npc_ExTeamPlasma
    ScriptEntry DriftveilCity_Npc_Rival
    ScriptEntry DriftveilCity_Trigger_TeamPlasmaArrival
    ScriptEntry DriftveilCity_Init_SetFlags
    ScriptEntry DriftveilCity_Init_SetPosition
    ScriptEntry DriftveilCity_Init_ClayScene
    ScriptEntry DriftveilCity_Npc_BackersFCityPride
    ScriptEntry DriftveilCity_Npc_TwinsPokemonLeague
    ScriptEntry DriftveilCity_Npc_BackersFItemBag
    ScriptEntry DriftveilCity_Npc_AceTrainerMTeam
    ScriptEntry DriftveilCity_Npc_AceTrainerMLevelUp
    ScriptEntry DriftveilCity_Npc_RoughneckA
    ScriptEntry DriftveilCity_Npc_WorkerLook
    ScriptEntry DriftveilCity_Npc_YoungsterThunder
    ScriptEntry DriftveilCity_Npc_BackersFOcean
    ScriptEntry DriftveilCity_Npc_RoughneckFormerMember
    ScriptEntry DriftveilCity_Npc_BridgeTalker
    ScriptEntry DriftveilCity_Sign_ClayTunnel
    ScriptEntry DriftveilCity_Npc_Pokemon
    ScriptEntry DriftveilCity_Npc_WorkerConstruction
    ScriptEntry DriftveilCity_Trigger_RoodInvite
    ScriptEntry DriftveilCity_Trigger_ConstructionBlock
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

DriftveilCity_Init_SetFlags:
    FlagSet EVENT_FLAG_CLAY_TUNNEL_HIDE_WORKER_RIDE_TO_TUNNEL_3A
    FlagSet EVENT_FLAG_CLAY_TUNNEL_2_HIDE_WORKER_RIDE
    FlagSet EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_D
    FlagSet EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_F
    FlagSet EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_B
    FlagReset EVENT_FLAG_CLAY_TUNNEL_HIDE_WORKER_RIDE_TO_TUNNEL_2
    FlagReset EVENT_FLAG_CLAY_TUNNEL_HIDE_WORKER_RIDE_TO_TUNNEL_3B
    FlagReset EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_C
    FlagReset EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_E
    FlagReset EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_A
    VMStackPush EVENT_WORK_DRIFTVEIL_CITY_TEAM_PLASMA_ARRIVAL_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00E5
    ObjInitNPCGPosition 2, 2, 198, 2, 396
    ObjInitNPCGPosition 4, 3, 197, 2, 396
    VMJump L_015A

L_00E5:
    VMStackPush EVENT_WORK_DRIFTVEIL_CITY_TEAM_PLASMA_ARRIVAL_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0116
    ObjInitNPCGPosition 2, 1, 198, 2, 396
    ObjInitNPCGPosition 4, 1, 197, 2, 396
    VMJump L_015A

L_0116:
    VMStackPush EVENT_WORK_DRIFTVEIL_CITY_TEAM_PLASMA_ARRIVAL_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_013B
    ObjInitNPCGPosition 5, 1, 211, 0, 403
    VMJump L_015A

L_013B:
    VMStackPush EVENT_WORK_DRIFTVEIL_CITY_TEAM_PLASMA_ARRIVAL_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_015A
    ObjInitNPCGPosition 5, 2, 213, 0, 405

L_015A:
    VMHalt

DriftveilCity_Init_SetPosition:
    VMHalt

DriftveilCity_Init_ClayScene:
    ActorsPauseAll
    ActorCommandExec 5, DriftveilCity_Movement_ClayScene_Npc5_1
    VMSleep 16
    ActorWalkRoute 255, 213, 403, 1, 8, 0
    ActorCommandExec 6, DriftveilCity_Movement_ClayScene_Npc6_1
    ActorCommandWait
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: You got a Gym Badge, too!\nI knew you could do it![f000]븁\u0000\nYou know... My partners are the reason\nI was able to get that Badge.[f000]븁\u0000\nBut I'm sure there's more connecting\nus to each other than Poké Balls![f000]븁\u0000\nIf that's all there is, the stolen\nPurrloin's feelings will never be[f000]븀\u0000\nwhat they were![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_GotGymBadgeToo, 5, 5, 0
    MessageWindowCloseAll
    ActorCommandExec 6, DriftveilCity_Movement_ClayScene_Npc6_2
    VMSleep 16
    ActorCommandExec 5, DriftveilCity_Movement_ClayScene_Npc5_2
    ActorCommandExec 255, DriftveilCity_Movement_ClayScene_Npc5_2
    ActorCommandWait
    // "Clay: Oh, so you two squirts\nknow each other, huh?[f000]븁\u0000\nYa both ain't bad, so\nI wanna show ya somethin'.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ClayOhTwoSquirts, 6, 3, 0
    MessageWindowCloseAll
    // "[f000]Ā\u0001\u0001: Wait!\nI just remembered. Clay...[f000]븁\u0000\nWhy? What's the reason?\nWhy have you forgiven Team Plasma?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_WaitJustRememberedClay, 5, 6, 0
    MessageWindowCloseAll
    // "Clay: There's always room for folks\nto grow and change, ain't there?[f000]븁\u0000\nAnd, if ya only go after what ya think is\nright, ya might end up rejectin' all[f000]븀\u0000\nthoughts and opinions other than[f000]븀\u0000\nyer own. That's mighty dangerous.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ClayTheresAlwaysRoom, 6, 3, 0
    MessageWindowCloseAll
    // "[f000]Ā\u0001\u0001: Hmph...\nIs that one of those compromises[f000]븀\u0000\nadults are supposed to make?[f000]븁\u0000\nWhatever!\nI'm gonna fight Team Plasma![f000]븁\u0000\nOh yeah, what were you wanting\nto show us?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_HmphOneThoseCompromises, 5, 6, 0
    MessageWindowCloseAll
    // "Clay: Ya ever heard of the\nPokémon World Tournament?[f000]븁\u0000\nTrainers from all over the world\ngather on up to see who's toughest![f000]븁\u0000\nWell then, I'll be waitin' for you at the\nsouth end of town![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ClayYaEverHeard, 6, 3, 0
    MessageWindowCloseAll
    ActorCommandExec 6, DriftveilCity_Movement_ClayScene_Npc6_3
    ActorCommandWait
    ActorCommandExec 255, DriftveilCity_Movement_ClayScene_Player
    ActorCommandExec 5, DriftveilCity_Movement_ClayScene_Npc6_1
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: A tournament\nto decide who's strongest, huh?[f000]븁\u0000\nRight on!\nIt's time for some special training![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_TournamentDecideWhosStrongest, 5, 6, 0
    MessageWindowCloseAll
    ActorWalkRoute 5, 202, 405, 1, 4, 1
    VMSleep 8
    ActorCommandExec 255, DriftveilCity_Movement_ClayScene_Npc5_2
    ActorCommandWait
    ActorDelete 6
    ActorDelete 5
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_TEAM_PLASMA_ARRIVAL_STATE, 5
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_HIDE_RIVAL
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_HIDE_CLAY_PASSERBY
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_HIDE_CLAY_PASSERBY
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_8_HIDE_SORRY_NPC
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_GYM_HIDE_CLAY
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_8_SORRY_STATE, 1
    HollowRivalSetValue 1, 12
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

DriftveilCity_Movement_ClayScene_Npc5_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

DriftveilCity_Movement_ClayScene_Npc6_2:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

DriftveilCity_Movement_ClayScene_Npc6_3:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 6
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

DriftveilCity_Trigger_TeamPlasmaArrival:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    ActorWalkRoute 255, 220, 432, 1, 8, 0
    ActorCommandWait
    VMStackPush 0x8022
    VMStackPushConst 432
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_02E9
    ActorCommandExec 255, DriftveilCity_Movement_ClayScene_Npc5_2
    ActorCommandWait

L_02E9:
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0304
    PlayerSetSpecialSequence 1

L_0304:
    // "Team Plasma: C'mon![f000]븁\u0000\nLet's have fun stealing Pokémon\ntogether, like we did before![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_TeamPlasmaCmonLets, 3, 3, 0
    MessageWindowCloseAll
    // "???: I can't.[f000]븁\u0000\nI've learned the hard way\nthat stealing from others is wrong![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_CantIveLearnedHard, 2, 4, 0
    MessageWindowCloseAll
    // "Team Plasma: Oh, come on! It's too late\nto start acting all goody-two-shoes now![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_TeamPlasmaOhCome, 3, 3, 0
    MessageWindowCloseAll
    ActorWalkRoute 3, 218, 432, 1, 4, 1
    VMSleep 7
    SEPlay SEQ_SE_FLD_04
    ActorCommandExec 2, DriftveilCity_Movement_TeamPlasmaArrival_Npc2
    ActorCommandWait
    SEWait
    // "Team Plasma: People don't understand\nour just cause![f000]븁\u0000\nDon't they call you a villain\nwho was plotting world domination?[f000]븁\u0000\nEven though you quit Team Plasma, people\nare still really cold to you, right?[f000]븁\u0000\nSo, you might as well just come\nsteal Pokémon with us and[f000]븀\u0000\ntake over the world![f000]븁\u0000\nThe people who are mean to you now\nwill be groveling at your feet[f000]븀\u0000\nand saying how great you are![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_TeamPlasmaPeopleDont, 3, 3, 0
    MessageWindowCloseAll
    // "Ex-Team Plasma: I can't...[f000]븁\u0000\nMy lord N will be sad...\nI can't do that to him...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ExTeamPlasmaCant, 2, 4, 0
    MessageWindowCloseAll
    // "Team Plasma: N![f000]븁\u0000\nTeam Plasma's king... What a joke!\nHe's nothing more than a traitor![f000]븁\u0000\nHe disappeared somewhere and abandoned\nus when we needed him![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_TeamPlasmaNTeam, 3, 3, 0
    MessageWindowCloseAll
    FlagReset EVENT_FLAG_DRIFTVEIL_CITY_HIDE_RIVAL
    ActorAdd 5
    // "Hey![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_Hey, 5, 6, 1
    MessageWindowCloseAll
    ActorCommandExec 255, DriftveilCity_Movement_TeamPlasmaArrival_Player_1
    ActorCommandExec 3, DriftveilCity_Movement_TeamPlasmaArrival_Player_1
    ActorCommandExec 2, DriftveilCity_Movement_TeamPlasmaArrival_Player_1
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    ActorWalkRoute 5, 219, 432, 1, 4, 0
    VMSleep 28
    ActorCommandExec 255, DriftveilCity_Movement_TeamPlasmaArrival_Player_2
    VMSleep 20
    SEPlay SEQ_SE_W001_01
    ActorCommandExec 3, DriftveilCity_Movement_TeamPlasmaArrival_TeamPlasmaGruntM
    ActorCommandExec 2, DriftveilCity_Movement_ClayScene_Npc6_1
    ActorCommandWait
    SEWait
    ActorCommandExec 255, DriftveilCity_Movement_ClayScene_Npc5_2
    ActorCommandWait
    WordSetLoadRivalName 1
    // "Start talking, you Team Plasma trash![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_StartTalkingTeamPlasma, 5, 5, 0
    MessageWindowCloseAll
    // "Team Plasma: Oww...[f000]븁\u0000\nYou're gonna pay for that![f000]븁\u0000\nOh, yeah. Almost forgot...\nI'm not supposed to cause any trouble.[f000]븁\u0000\nI'll get you next time![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_TeamPlasmaOwwYoure, 3, 3, 0
    MessageWindowCloseAll
    ActorWalkRoute 3, 212, 432, 1, 4, 1
    ActorCommandWait
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: You're not getting away![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_YoureNotGettingAway, 5, 5, 0
    ActorCommandWait
    MessageWindowCloseAll
    ActorWalkRoute 5, 212, 432, 1, 4, 0
    ActorCommandWait
    ActorDelete 5
    ActorDelete 3
    ActorWalkRoute 2, 219, 433, 1, 8, 1
    ActorCommandWait
    // "Ex-Team Plasma: I'm OK![f000]븁\u0000\nWe were friends when we\nwere both in Team Plasma...[f000]븁\u0000\nBut two years ago, Team Plasma\nsplit into a group that follows Lord N,[f000]븀\u0000\nwho just wants to save Pokémon,[f000]븀\u0000\nand a group that follows Ghetsis,[f000]븀\u0000\nwho plans to take over the world.[f000]븁\u0000\nYou can hear the rest\nof the story in our home.[f000]븁\u0000\nIt's on that little hill next\nto the Pokémon Gym.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ExTeamPlasmaIm, 2, 4, 0
    MessageWindowCloseAll
    ActorWalkRoute 2, 212, 433, 1, 8, 1
    ActorCommandWait
    ActorSetGPosition 2, 198, 2, 396, 2
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_HIDE_RIVAL
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_HIDE_TEAM_PLASMA_GRUNT_PASSERBY
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_TEAM_PLASMA_ARRIVAL_STATE, 1
    FlagSet EVENT_FLAG_ARRIVED_DRIFTVEIL_CITY
    HollowRivalSetValue 1, 9
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

DriftveilCity_Movement_TeamPlasmaArrival_Player_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

DriftveilCity_Movement_TeamPlasmaArrival_Npc2:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

DriftveilCity_Movement_TeamPlasmaArrival_TeamPlasmaGruntM:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_LEFT_4F, 2
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

DriftveilCity_Movement_TeamPlasmaArrival_Player_2:
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd
    VMStackAdd
    VMReturn
    Move MOVEMENT_WALK_RIGHT_8F, 4
    Move MOVEMENT_WALK_UP_8F, 3
    Move MOVEMENT_WALK_RIGHT_8F, 12
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 6
    Move MOVEMENT_WALK_RIGHT_8F, 4
    Move MOVEMENT_WALK_UP_8F, 3
    Move MOVEMENT_WALK_RIGHT_8F, 11
    MoveEnd

DriftveilCity_Trigger_RoodInvite:
    ActorsPauseAll
    ActorCommandExec 2, DriftveilCity_Movement_RoodInvite_Npc2
    ActorCommandWait
    // "Ex-Team Plasma: Sir, that's the person\nI was talking about![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ExTeamPlasmaSir, 2, 5, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    WorkAdd 0x8021, 1
    ActorWalkRoute 2, 0x8021, 0x8022, 1, 8, 1
    VMSleep 16
    ActorCommandExec 4, DriftveilCity_Movement_ClayScene_Player
    ActorCommandWait
    // "Over here! This way![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_OverHereWay, 2, 5, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    WorkCmpConst 0x8022, 397
    VMJumpIf CMP_EQ, L_0579
    VMJump L_0587

L_0579:
    ActorCommandExec 255, DriftveilCity_Movement_RoodInvite_Player_1
    VMJump L_05C9

L_0587:
    WorkCmpConst 0x8022, 398
    VMJumpIf CMP_EQ, L_059A
    VMJump L_05A8

L_059A:
    ActorCommandExec 255, DriftveilCity_Movement_RoodInvite_Player_2
    VMJump L_05C9

L_05A8:
    WorkCmpConst 0x8022, 399
    VMJumpIf CMP_EQ, L_05BB
    VMJump L_05C9

L_05BB:
    ActorCommandExec 255, DriftveilCity_Movement_RoodInvite_Player_3
    VMJump L_05C9

L_05C9:
    ActorWalkRoute 2, 198, 396, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 2, DriftveilCity_Movement_ClayScene_Player
    ActorCommandWait
    // "Rood: Oh! So you're interested\nin Team Plasma, are you?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_RoodOhYoureInterested, 4, 3, 0
    MessageWindowCloseAll
    // "Ex-Team Plasma: If you hear what\nwe have to say, you might be able[f000]븀\u0000\nto understand us.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ExTeamPlasmaIf, 2, 5, 0
    MessageWindowCloseAll
    // "Rood: My guest.[f000]븁\u0000\nIf you're going to come inside,\nI would like to see what kind[f000]븀\u0000\nof person you are, Trainer.[f000]븁\u0000\nThat's right. In a Pokémon battle.\nDo you find this acceptable?"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_RoodGuestIfYoure, 4, 3, 0
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_TEAM_PLASMA_ARRIVAL_STATE, 2
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_063E
    // "Rood: Then, I'm afraid I must\nask you to leave."
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_RoodThenImAfraid, 4, 3, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0644

L_063E:
    VMCall L_06E0

L_0644:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

DriftveilCity_Movement_RoodInvite_Player_1:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 3
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

DriftveilCity_Movement_RoodInvite_Player_2:
    Move MOVEMENT_WALK_RIGHT_8F, 3
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

DriftveilCity_Movement_RoodInvite_Player_3:
    Move MOVEMENT_WALK_RIGHT_8F, 3
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

DriftveilCity_Npc_Rival:
    ActorsPauseAll
    WordSetLoadRivalName 1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "[f000]Ā\u0001\u0001: Challenging the Gym, huh?\nNice! Keep getting stronger![f000]븁\u0000\nLet me tell you, though,\nClay's tough![f000]븁\u0000\nEven if all you have to use against\nGround types is Water-type Pokémon,[f000]븀\u0000\nyou might still be in for a rough fight!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ChallengingGymHuhNice, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Npc_RoodBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Rood: If you're going to come inside,\nI would like to see what kind[f000]븀\u0000\nof person you are, Trainer.[f000]븁\u0000\nThat's right. In a Pokémon battle.\nDo you find this acceptable?"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_RoodIfYoureGoing, 4, 3, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06D4
    // "Rood: Then, I'm afraid I must\nask you to leave."
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_RoodThenImAfraid, 4, 3, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_06DA

L_06D4:
    VMCall L_06E0

L_06DA:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_06E0:
    // "Rood: Let us begin![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_RoodLetUsBegin, 4, 3, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_ROOD, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_072D
    ActorSetGPosition 4, 197, 2, 396, 1
    ActorSetGPosition 255, 197, 2, 397, 0
    CallTrainerBattleEnd
    VMJump L_072F

L_072D:
    CallTrainerLose

L_072F:
    // "Rood: I apologize for testing you.[f000]븁\u0000\nBeing former members of Team Plasma,\nwe must deal with a lot...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_RoodApologizeTestingBeing, 4, 3, 0
    MessageWindowCloseAll
    FlagReset EVENT_FLAG_DRIFTVEIL_CITY_HIDE_RIVAL
    ActorAdd 5
    ActorSetGPosition 5, 185, 2, 398, 3
    ActorCommandExec 5, DriftveilCity_Movement_RoodBattle_Npc5_1
    VMSleep 16
    ActorCommandExec 255, DriftveilCity_Movement_ClayScene_Npc5_2
    ActorCommandExec 2, DriftveilCity_Movement_ClayScene_Npc5_2
    ActorCommandExec 4, DriftveilCity_Movement_ClayScene_Npc5_2
    ActorCommandWait
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: He got away![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_HeGotAway, 5, 4, 0
    MessageWindowCloseAll
    // "Rood: And that is?[f000]븁\u0000\n...[f000]븁\u0000\nYour friend?\nHe may join us.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_RoodFriendHeMay, 4, 3, 0
    MessageWindowCloseAll
    ActorCommandExec 4, DriftveilCity_Movement_RoodBattle_Npc4
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 4
    SEWait
    ActorCommandExec 255, DriftveilCity_Movement_RoodBattle_Player
    ActorCommandExec 5, DriftveilCity_Movement_RoodBattle_Npc5_2
    ActorCommandWait
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_TEAM_PLASMA_ARRIVAL_STATE, 3
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_HIDE_ROOD
    FlagSet EVENT_FLAG_DRIFTVEIL_CITY_HIDE_EX_TEAM_PLASMA
    RTReserveScript SCRIPT_ID(DriftveilCity6_Event_RoodApology)
    MapChangeWarp ZONE_DRIFTVEIL_CITY_6, 7, 25, 0
    VMReturn
    .balign 4, 0

DriftveilCity_Movement_RoodBattle_Npc5_1:
    Move MOVEMENT_WALK_RIGHT_4F, 10
    MoveEnd

DriftveilCity_Movement_RoodBattle_Player:
    Move MOVEMENT_WALK_UP_8F, 2
    MoveEnd

DriftveilCity_Movement_RoodBattle_Npc5_2:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

DriftveilCity_Npc_ExTeamPlasma:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Ex-Team Plasma: I'm sorry...[f000]븁\u0000\nSage Rood is only saying\nthat in order to protect us."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ExTeamPlasmaIm_2, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Npc_WorkerGymClay:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Gym Leader, Clay, is currently\nin the middle of something.[f000]븀\u0000\nPlease come back again later."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_GymLeaderClayCurrently, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Sign_Welcome:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Welcome to Driftveil City!"
    MessagePlaceSign DriftveilCity_Text_WelcomeDriftveilCity, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Sign_Drawbridge:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Driftveil Drawbridge"
    MessagePlaceSign DriftveilCity_Text_DriftveilDrawbridge, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Sign_Billowing:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Driftveil City\nA City of Billowing Sails"
    MessagePlaceSign DriftveilCity_Text_DriftveilCityCityBillowing, 1
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Sign_Market:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Driftveil Market"
    MessagePlaceSign DriftveilCity_Text_DriftveilMarket, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Sign_Gym:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Driftveil City Pokémon Gym\nLeader: Clay[f000]븀\u0000\nThe Underground Boss"
    MessagePlaceSign DriftveilCity_Text_DriftveilCityPokemonGym, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Sign_ClayTunnel:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Clay Tunnel Ahead"
    MessagePlaceSign DriftveilCity_Text_ClayTunnelAhead, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Npc_BikerCharles:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkSetConst 0x8023, 0
    GameGetVersion 0x8023
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0990
    VMStackPush EVENT_WORK_DRIFTVEIL_CITY_BIKER_CHARLES_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_095B
    // "I'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nI wanted to get the attention of a girl\nI like, so I learned a new style of[f000]븀\u0000\nPokémon battling.[f000]븁\u0000\nIts name... Triple Battle!\nWant to learn about it?"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ImHeartbreakerNameCharles_5, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0945
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_BIKER_CHARLES_STATE, 1
    // "In Triple Battles, you send out three\nPokémon at a time and battle![f000]븁\u0000\nThe rules are simple: just make all of\nyour opponent's Pokémon faint.[f000]븁\u0000\nAnd that's a rough explanation\nof Triple Battles.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_TripleBattlesSendOut, 0, 0, 0
    VMCall L_0AF2
    VMJump L_0955

L_0945:
    // "Oh, man! Getting someone's attention is\nreally hard."
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_OhManGettingSomeones_2, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_0955:
    VMJump L_098A

L_095B:
    VMStackPush EVENT_WORK_DRIFTVEIL_CITY_BIKER_CHARLES_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_097A
    VMCall L_0AF2
    VMJump L_098A

L_097A:
    // "I'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nRiding a bike and becoming the wind fits a\nbad boy like me."
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ImHeartbreakerNameCharles_8, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_098A:
    VMJump L_0A29

L_0990:
    VMStackPush EVENT_WORK_DRIFTVEIL_CITY_BIKER_CHARLES_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_09FA
    // "I'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nI wanted to get the attention of a girl\nI like, so I learned a new style of[f000]븀\u0000\nPokémon battling.[f000]븁\u0000\nIts name... Rotation Battle!\nWant to learn about it?"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ImHeartbreakerNameCharles, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_09E4
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_BIKER_CHARLES_STATE, 1
    // "In Rotation Battles, you send out three\nPokémon at a time and battle![f000]븁\u0000\nOne Pokémon takes the lead position,\nand the other two stand on each side.[f000]븁\u0000\nThe trick is, each turn you can change\ntheir positions...[f000]븁\u0000\nAnd that's a rough explanation\nof Rotation Battles.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_RotationBattlesSendOut, 0, 0, 0
    VMCall L_0A2F
    VMJump L_09F4

L_09E4:
    // "Oh, man! Getting someone's attention is\nreally hard."
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_OhManGettingSomeones, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_09F4:
    VMJump L_0A29

L_09FA:
    VMStackPush EVENT_WORK_DRIFTVEIL_CITY_BIKER_CHARLES_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0A19
    VMCall L_0A2F
    VMJump L_0A29

L_0A19:
    // "I'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nRiding a bike and becoming the wind fits\na bad boy like me."
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ImHeartbreakerNameCharles_4, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_0A29:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0A2F:
    // "I'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nHey! If you're a Trainer, how about a\nRotation Battle?"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ImHeartbreakerNameCharles_2, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0ADA
    WorkSetConst 0x8024, 0
    PokemonPartyGetCount 0x8024, 2
    VMStackPush 0x8024
    VMStackPushConst 3
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0A87
    // "I hate to burst your bubble when you're\nall fired up, but...[f000]븁\u0000\nIn Rotation Battles, you need three or\nmore Pokémon to battle."
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_HateBurstBubbleWhen, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0AD4

L_0A87:
    // "You've got a good attitude, don't you![f000]븁\u0000\nI'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nI'm always at full throttle.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_YouveGotGoodAttitude, 0, 0, 0
    ActorMessageClose
    CallTrainerBattle TRAINER_MOTORCYCLIST_CHARLES_4, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0ABC
    CallTrainerBattleEnd
    VMJump L_0ABE

L_0ABC:
    CallTrainerLose

L_0ABE:
    // "Sheesh. That's embarrassing. Getting\nschooled when I was planning to teach.[f000]븁\u0000\nStill, you have potential![f000]븁\u0000\nYou have to understand your Pokémon\nto win in a Rotation Battle.[f000]븁\u0000\nIf you want more Rotation Battles,\ngo to the Pokémon World Tournament!"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_SheeshThatsEmbarrassingGetting, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_BIKER_CHARLES_STATE, 2

L_0AD4:
    VMJump L_0AEA

L_0ADA:
    // "I'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nI have some advice for you.\nChallenge is the essence of life!"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ImHeartbreakerNameCharles_3, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_0AEA:
    WorkSetConst 0x8024, 0
    VMReturn

L_0AF2:
    // "I'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nHey! If you're a Trainer, how about a\nTriple Battle?"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ImHeartbreakerNameCharles_6, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0B9D
    WorkSetConst 0x8025, 0
    PokemonPartyGetCount 0x8025, 2
    VMStackPush 0x8025
    VMStackPushConst 3
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0B4A
    // "I hate to burst your bubble when you're\nall fired up, but...[f000]븁\u0000\nIn Triple Battles, you need three or\nmore Pokémon to battle."
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_HateBurstBubbleWhen_2, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0B97

L_0B4A:
    // "You've got a good attitude, don't you![f000]븁\u0000\nI'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nI'm always at full throttle.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_YouveGotGoodAttitude_2, 0, 0, 0
    ActorMessageClose
    CallTrainerBattle TRAINER_MOTORCYCLIST_CHARLES_3, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0B7F
    CallTrainerBattleEnd
    VMJump L_0B81

L_0B7F:
    CallTrainerLose

L_0B81:
    // "Sheesh. That's embarrassing. Getting\nschooled when I was planning to teach.[f000]븁\u0000\nStill, you have potential![f000]븁\u0000\nYou have to understand your Pokémon\nto win in a Triple Battle.[f000]븁\u0000\nIf you want more Triple Battles,\ngo to the Pokémon World Tournament."
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_SheeshThatsEmbarrassingGetting_2, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_BIKER_CHARLES_STATE, 2

L_0B97:
    VMJump L_0BAD

L_0B9D:
    // "I'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nI have some advice for you.[f000]븁\u0000\nChallenge is the essence of life!"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ImHeartbreakerNameCharles_7, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_0BAD:
    WorkSetConst 0x8025, 0
    VMReturn

DriftveilCity_Npc_BackersFCityPride:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "So how about this city's pride and joy,\nthe drawbridge?[f000]븁\u0000\nWe also call it the Charizard Bridge\ndue to its elegant form!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_HowAboutCitysPride, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Npc_TwinsPokemonLeague:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Elite Four of the Pokémon League\nare extremely tough![f000]븁\u0000\nI hear you can't battle them unless\nyou have eight Gym Badges!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_EliteFourPokemonLeague, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Npc_BackersFItemBag:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When there's an item in your Bag\nyou want to switch,[f000]븀\u0000\njust press SELECT[f000]븀\u0000\nand give it a new niche! ♪[f000]븁\u0000\nDoesn't that jingle take you back?"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_WhenTheresItemBag, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Npc_AceTrainerMTeam:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "A long time ago, Team Plasma\nstole my Pokémon...[f000]븁\u0000\nWell, they did give it back later!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_LongTimeAgoTeam, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Npc_AceTrainerMLevelUp:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I want to level up my dear Pokémon\nso they never have to feel[f000]븀\u0000\nthe sting of defeat!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_WantLevelUpDear, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Npc_Pokemon:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 552, 0
    // "Rokorroook!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_Rokorroook, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Npc_RoughneckA:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Whoooa, dude! If a Pokémon uses the move\nSurf, it can catch a wave!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_WhoooaDudeIfPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Npc_WorkerLook:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Even though I used to look\nat the Cold Storage every day...[f000]븁\u0000\nI've already forgotten\nwhat it looked like..."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_EvenThoughUsedLook, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Npc_YoungsterThunder:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "A Pokémon of thunder and\na Pokémon of wind were roaming[f000]븀\u0000\neverywhere and causing trouble![f000]븁\u0000\nThen they were punished\nby a Pokémon of the soil.[f000]븁\u0000\nI like that story!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_PokemonThunderPokemonWind, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Npc_BackersFOcean:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "On the other side of the ocean...\nAnd all over the world, there sure[f000]븀\u0000\nare a lot of different Pokémon!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_OtherSideOceanAll, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Npc_RoughneckFormerMember:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "There are former members of\nTeam Plasma in there...[f000]븁\u0000\nI'm worried that they might\nbe up to no good again..."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ThereFormerMembersTeam, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Npc_BridgeTalker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Bridges connect different lands.[f000]븁\u0000\nTrading and battling with Pokémon\ncan connect different people.[f000]븁\u0000\nI guess that means Pokémon\nare a kind of bridge as well!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_BridgesConnectDifferentLands, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Npc_WorkerConstruction:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Construction on a shortcut\nto Twist Mountain has started.[f000]븁\u0000\nBut it's going to take a while\n'cause digging's difficult."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ConstructionShortcutTwistMountain, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity_Trigger_ConstructionBlock:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    PlayerGetDirection 0x8020
    VMStackPush 0x8022
    VMStackPushConst 397
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0D77
    ActorCommandExec 20, DriftveilCity_Movement_ConstructionBlock_Worker44_1
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0D6F
    VMSleep 16
    ActorCommandExec 255, DriftveilCity_Movement_ClayScene_Player

L_0D6F:
    ActorCommandWait
    VMJump L_0DA0

L_0D77:
    ActorCommandExec 20, DriftveilCity_Movement_ConstructionBlock_Worker44_2
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0D9E
    VMSleep 16
    ActorCommandExec 255, DriftveilCity_Movement_ClayScene_Npc6_1

L_0D9E:
    ActorCommandWait

L_0DA0:
    // "Construction on a shortcut\nto Twist Mountain has started.[f000]븁\u0000\nBut it's going to take a while\n'cause digging's difficult.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCity_Text_ConstructionShortcutTwistMountain_2, 20, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 255, DriftveilCity_Movement_ConstructionBlock_Player
    VMSleep 8
    ActorCommandExec 20, DriftveilCity_Movement_ConstructionBlock_Worker44_3
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

DriftveilCity_Movement_ConstructionBlock_Worker44_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

DriftveilCity_Movement_ConstructionBlock_Worker44_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

DriftveilCity_Movement_RoodBattle_Npc4:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

DriftveilCity_Movement_ConstructionBlock_Player:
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

DriftveilCity_Movement_ClayScene_Npc6_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

DriftveilCity_Movement_ClayScene_Player:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

DriftveilCity_Movement_ClayScene_Npc5_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

DriftveilCity_Movement_ConstructionBlock_Worker44_3:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

DriftveilCity_Movement_RoodInvite_Npc2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
