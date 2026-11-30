#include "asm/field_script.inc"
#include "text/script/nimbasa_city.h"

    ScriptEntry NimbasaCity_Sign_Town
    ScriptEntry NimbasaCity_Sign_Stadium
    ScriptEntry NimbasaCity_Sign_Court
    ScriptEntry NimbasaCity_Sign_BattleSubway
    ScriptEntry NimbasaCity_Sign_MusicalTheater
    ScriptEntry NimbasaCity_Sign_TrainerTipsGames
    ScriptEntry NimbasaCity_Event_PlaceName
    ScriptEntry NimbasaCity_Init_Setup
    ScriptEntry NimbasaCity_Init_PlaceNpcs
    ScriptEntry NimbasaCity_Sign_TrainerTipsMusical
    ScriptEntry NimbasaCity_Sign_BattleInstitute
    ScriptEntry NimbasaCity_Trigger_PlasmaEncounter
    ScriptEntry NimbasaCity_Npc_RivalCover
    ScriptEntry NimbasaCity_Npc_PlasmaGruntM
    ScriptEntry NimbasaCity_Npc_PlasmaGruntMBattle
    ScriptEntry NimbasaCity_Npc_PlasmaGruntFBattle
    ScriptEntry NimbasaCity_Npc_SubwayBossChallenge
    ScriptEntry NimbasaCity_Npc_Ingo
    ScriptEntry NimbasaCity_Npc_Emmet
    ScriptEntry NimbasaCity_Npc_DepotAgent
    ScriptEntry NimbasaCity_Npc_PokemonCry
    ScriptEntry NimbasaCity_Npc_Linebacker
    ScriptEntry NimbasaCity_Npc_Harlequin
    ScriptEntry NimbasaCity_Npc_Roughneck
    ScriptEntry NimbasaCity_Npc_JoinAvenueTalk
    ScriptEntry NimbasaCity_Npc_BackpackerF
    ScriptEntry NimbasaCity_Npc_SchoolKidF
    ScriptEntry NimbasaCity_Npc_PokemonCry_2
    ScriptEntry NimbasaCity_Npc_Twins
    ScriptEntry NimbasaCity_Npc_PokefanF
    ScriptEntry NimbasaCity_Trigger_VsRecorder
    ScriptEntry NimbasaCity_Npc_VsRecorder
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

NimbasaCity_Init_Setup:
    WorkSetConst EVENT_WORK_GEAR_STATION_PLACE_NAME_STATE, 1
    WorkSetConst EVENT_WORK_NIMBASA_CITY_SETUP_STATE, 0
    FlagReset EVENT_FLAG_0x00dc
    FlagSet EVENT_FLAG_HIDE_MUSICAL_AUDIENCE_BACKERS_M
    FlagSet EVENT_FLAG_HIDE_MUSICAL_AUDIENCE_LASS
    FlagSet EVENT_FLAG_HIDE_MUSICAL_AUDIENCE_BAKER
    FlagSet EVENT_FLAG_HIDE_MUSICAL_AUDIENCE_BREEDER_F
    FlagSet EVENT_FLAG_HIDE_MUSICAL_AUDIENCE_HIKER
    FlagSet EVENT_FLAG_HIDE_MUSICAL_AUDIENCE_BATTLE_GIRL
    FlagSet EVENT_FLAG_HIDE_MUSICAL_AUDIENCE_CLERK_F
    FlagSet EVENT_FLAG_HIDE_MUSICAL_AUDIENCE_ROUGHNECK
    FlagSet EVENT_FLAG_HIDE_MUSICAL_AUDIENCE_PSYCHIC_F
    FlagSet EVENT_FLAG_HIDE_MUSICAL_AUDIENCE_ARTIST
    FlagSet EVENT_FLAG_0x00f2
    VMStackPushFlag EVENT_FLAG_NIMBASA_CITY_HIDE_SUBWAY_BOSSES_AND_WORKER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0112
    TrainerCardGetSex 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_010C
    WorkSetConst EVENT_WORK_0x4020, 240
    VMJump L_0112

L_010C:
    WorkSetConst EVENT_WORK_0x4020, 231

L_0112:
    VMStackPush EVENT_WORK_PINWHEEL_FOREST_2_GORM_CHEREN_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0141
    HollowRivalSetValue 2, 14
    VMJump L_016A

L_0141:
    VMStackPush EVENT_WORK_PINWHEEL_FOREST_2_GORM_CHEREN_STATE
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_016A
    HollowRivalSetValue 2, 0

L_016A:
    VMHalt

NimbasaCity_Init_PlaceNpcs:
    VMCall L_0174
    VMHalt

L_0174:
    VMStackPush EVENT_WORK_NIMBASA_CITY_PLASMA_ENCOUNTER_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01C3
    ActorSetGPosition 3, 407, 1, 438, 0
    ActorSetGPosition 1, 406, 1, 438, 3
    ActorSetGPosition 4, 407, 1, 437, 1
    ActorSetGPosition 0, 406, 1, 439, 3
    ActorSetGPosition 2, 407, 1, 440, 0

L_01C3:
    VMReturn

NimbasaCity_Event_PlaceName:
    ActorsPauseAll
    CallPlaceNameDisplay
    ActorCommandExec 255, NimbasaCity_Movement_PlaceName_Player
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

NimbasaCity_Movement_PlaceName_Player:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    WorkSetConst 0x8024, 0

NimbasaCity_Sign_Town:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Nimbasa City\nLit by the Flash of Lightning!"
    MessagePlaceSign NimbasaCity_Text_NimbasaCityLitBy, 1
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Sign_Stadium:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Big Stadium\nBaseball, Football, and Soccer"
    MessagePlaceSign NimbasaCity_Text_BigStadiumBaseballFootball, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Sign_Court:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Small Court\nTennis and Basketball"
    MessagePlaceSign NimbasaCity_Text_SmallCourtTennisBasketball, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Sign_BattleSubway:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Battle Subway\nBattle and Ride!"
    MessagePlaceSign NimbasaCity_Text_BattleSubwayBattleRide, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Sign_MusicalTheater:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Musical Theater\nProps, Music, Dance, Excitement!"
    MessagePlaceSign NimbasaCity_Text_MusicalTheaterPropsMusic, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Sign_TrainerTipsGames:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips![f000]븁\u0000\n\nGames occur at specific times in\nBig Stadium and Small Court![f000]븁\u0000\nYou might be able to have a Pokémon\nbattle with your favorite athlete!"
    MessagePlaceSign NimbasaCity_Text_TrainerTipsGamesOccur, 0
    MessagePlaceSignClose
    FlagSet EVENT_FLAG_READ_TRAINER_TIPS_NIMBASA_CITY_GAMES
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Sign_TrainerTipsMusical:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips![f000]븁\u0000\n\nThe Musical Theater is always\nlooking for participants![f000]븁\u0000\nYou might get more wonderful Props\nif you participate repeatedly!"
    MessagePlaceSign NimbasaCity_Text_TrainerTipsMusicalTheater, 0
    MessagePlaceSignClose
    FlagSet EVENT_FLAG_READ_TRAINER_TIPS_NIMBASA_CITY_MUSICAL
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Sign_BattleInstitute:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Battle Institute!\nTest your Trainer Skills!"
    MessagePlaceSign NimbasaCity_Text_BattleInstituteTestTrainer, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Npc_Linebacker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The combination of athletes and Pokémon\nis a super play for sure![f000]븁\u0000\nWhere can you see it?\nCheck out Big Stadium and Small Court!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_CombinationAthletesPokemonSuper, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Npc_Harlequin:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Nimbasa City is full of plaaaces ♪\nfor toughening uuuuup your Pokémon! ♪"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_NimbasaCityFullPlaaaces, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Npc_Roughneck:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I want to go to Anville Town.\nWhere is Gear Station?"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_WantGoAnvilleTown, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Npc_JoinAvenueTalk:
    ActorsPauseAll
    WordSetLoadJoinAvenueName 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When I pass by people, I eagerly\nawait the opening of a new store[f000]븀\u0000\nin [f000]Ĺ\u0001\u0000!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_WhenPassByPeople, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Npc_BackpackerF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You have to have three Pokémon for\nTriple Battles and Rotation Battles![f000]븁\u0000\nWhat should I do? I still only have\ntwo partners right now!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_HaveHaveThreePokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Npc_SchoolKidF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I was a good girl, so I got\nto go to the amusement park![f000]븀\u0000\nThis time Pansear came, too!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_GoodGirlGotGo, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Npc_PokemonCry_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 513, 0
    // "Raesnap!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_Raesnap, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Npc_Twins:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "And I rode the roller coaster,\nand it went like zoom, zoom![f000]븁\u0000\nAnd it was like a Pokémon move.\nLike Quick Attack!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_RodeRollerCoasterWent, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Npc_PokefanF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Nimbasa City's Gym Leader,\nElesa, is a fashion model![f000]븁\u0000\nI'd love to see her glide\nlightly down the catwalk!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_NimbasaCitysGymLeader, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Trigger_PlasmaEncounter:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_NIMBASA_CITY_PLASMA_ENCOUNTER_STATE, 2
    HollowRivalSetValue 1, 7
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x1978000, 0x1000f, 0x1b68000, 20
    EvCameraWait
    BGMPlay SEQ_BGM_E_PLASMA
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Hold it!\nWhat are you guys up to here anyway?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_HoldWhatGuysUp, 3, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_1
    VMSleep 6
    ActorCommandExec 1, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_2
    ActorCommandWait
    VMSleep 40
    ActorCommandExec 0, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_3
    ActorCommandExec 1, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_3
    ActorCommandWait
    // "Team Plasma: Nothing...\nWe're just standing here.[f000]븁\u0000\nSo what did we do to you that\nyou're bothering us with questions?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_TeamPlasmaNothingWere, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 3, NimbasaCity_Movement_PlasmaEncounter_Npc3_1
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: You didn't do anything.\nNot to me, at least...[f000]븁\u0000\nBut I can never forgive\nPokémon thieves like you![f000]븁\u0000\nJust to let you know...[f000]븁\u0000\nYou're about to feel my rage![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_DidntAnythingNotLeast, 3, 0, 0
    MessageWindowCloseAll
    // "Team Plasma: Yeesh...\nTrainers sure are unruly these days.[f000]븁\u0000\nIs that it? You're mistaking your\nPokémon's strength for your own?[f000]븁\u0000\nI couldn't care less about a runt like\nyou, but I don't like being messed with![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_TeamPlasmaYeeshTrainers, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 4, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_4
    VMSleep 3
    ActorCommandExec 2, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_4
    ActorCommandWait
    ActorCommandExec 4, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_2
    VMSleep 3
    ActorCommandExec 2, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_1
    ActorCommandWait
    ActorCommandExec 3, NimbasaCity_Movement_PlasmaEncounter_Npc3_2
    ActorCommandWait
    VMSleep 8
    ActorCommandExec 3, NimbasaCity_Movement_PlasmaEncounter_Npc3_3
    ActorCommandWait
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0001: [f000]Ā\u0001\u0000!\nCover me!"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_Cover, 3, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 3, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_1
    ActorCommandWait
    EvCameraReturn 20
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    BGMChangeMap
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Npc_RivalCover:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: [f000]Ā\u0001\u0000!\nCover me![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_Cover_2, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 3, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_1
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Npc_PlasmaGruntM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Team Plasma: M-me, losing in an instant?!\nWho IS this guy?"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_TeamPlasmaMLosing, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Npc_PlasmaGruntMBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0544
    PlayerSetSpecialSequence 1

L_0544:
    TrainerBGMPlayPush TRAINER_TEAM_PLASMA_GRUNT_4
    // "Team Plasma: Heh heh heh![f000]븁\u0000\nI stole this Pokémon two years ago,\nand I've been training it ever since![f000]븀\u0000\nIt's tough![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_TeamPlasmaHehHeh, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_TEAM_PLASMA_GRUNT_4, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0581
    WorkAdd EVENT_WORK_NIMBASA_CITY_PLASMA_ENCOUNTER_STATE, 1
    CallTrainerBattleEnd
    VMJump L_0589

L_0581:
    WorkSetConst EVENT_WORK_NIMBASA_CITY_PLASMA_ENCOUNTER_STATE, 2
    CallTrainerLose

L_0589:
    // "Team Plasma: You've got to be kidding![f000]븁\u0000\nAnd I bullied it so much over the last\ntwo years to toughen it up, too![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_TeamPlasmaYouveGot, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 0, 405, 439, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 0, NimbasaCity_Movement_PlasmaEncounter_Npc3_3
    ActorCommandWait
    ActorWalkRoute 4, 405, 437, 1, 8, 0
    VMSleep 3
    ActorCommandExec 3, NimbasaCity_Movement_PlasmaGruntMBattle_Npc3
    ActorCommandWait
    ActorCommandExec 4, NimbasaCity_Movement_PlasmaEncounter_Npc3_3
    ActorCommandWait
    TrainerBGMPlayPush TRAINER_TEAM_PLASMA_GRUNT_47
    ActorCommandExec 255, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_2
    ActorCommandExec 2, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_1
    ActorCommandWait
    // "Team Plasma: Looks like I'm up next!\nJust to warn you, I show no mercy![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_TeamPlasmaLooksLike, 2, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_TEAM_PLASMA_GRUNT_47, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0626
    WorkAdd EVENT_WORK_NIMBASA_CITY_PLASMA_ENCOUNTER_STATE, 1
    CallTrainerBattleEnd
    VMJump L_062E

L_0626:
    WorkSetConst EVENT_WORK_NIMBASA_CITY_PLASMA_ENCOUNTER_STATE, 2
    CallTrainerLose

L_062E:
    // "Team Plasma: If we keep going like this,\nit'll end up like it did two years ago![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_TeamPlasmaIfWe, 2, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 2, 405, 440, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 2, NimbasaCity_Movement_PlasmaEncounter_Npc3_3
    ActorCommandWait
    VMCall L_0828
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Npc_PlasmaGruntFBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0685
    PlayerSetSpecialSequence 1

L_0685:
    TrainerBGMPlayPush TRAINER_TEAM_PLASMA_GRUNT_47
    // "Team Plasma: You've got some nerve\nfor a little brat![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_TeamPlasmaYouveGot_2, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_TEAM_PLASMA_GRUNT_47, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06C2
    WorkAdd EVENT_WORK_NIMBASA_CITY_PLASMA_ENCOUNTER_STATE, 1
    CallTrainerBattleEnd
    VMJump L_06CA

L_06C2:
    WorkSetConst EVENT_WORK_NIMBASA_CITY_PLASMA_ENCOUNTER_STATE, 2
    CallTrainerLose

L_06CA:
    // "Team Plasma: If we keep going like this,\nit'll end up like it did two years ago![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_TeamPlasmaIfWe, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 2, 405, 440, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 2, NimbasaCity_Movement_PlasmaEncounter_Npc3_3
    ActorCommandWait
    ActorWalkRoute 4, 405, 437, 1, 8, 0
    VMSleep 3
    ActorCommandExec 3, NimbasaCity_Movement_PlasmaGruntMBattle_Npc3
    ActorCommandWait
    ActorCommandExec 4, NimbasaCity_Movement_PlasmaEncounter_Npc3_3
    ActorCommandWait
    TrainerBGMPlayPush TRAINER_TEAM_PLASMA_GRUNT_4
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 408
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 440
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0759
    WorkSub 0x8022, 1
    ActorWalkRoute 0, 0x8021, 0x8022, 1, 8, 0
    ActorCommandWait

L_0759:
    PlayerGetDirection 0x8020
    WorkCmpConst 0x8020, 2
    VMJumpIf CMP_EQ, L_0770
    VMJump L_0786

L_0770:
    ActorCommandExec 255, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_1
    ActorCommandExec 0, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_2
    VMJump L_07AF

L_0786:
    WorkCmpConst 0x8020, 1
    VMJumpIf CMP_EQ, L_0799
    VMJump L_07AF

L_0799:
    ActorCommandExec 255, NimbasaCity_Movement_PlasmaGruntMBattle_Npc3
    ActorCommandExec 0, NimbasaCity_Movement_PlasmaEncounter_Npc3_3
    VMJump L_07AF

L_07AF:
    ActorCommandWait
    // "Team Plasma: I'm next![f000]븁\u0000\nI stole this Pokémon two years ago,\nand I've been training it ever since![f000]븀\u0000\nIt's tough![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_TeamPlasmaImNext, 0, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_TEAM_PLASMA_GRUNT_4, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_07EC
    WorkAdd EVENT_WORK_NIMBASA_CITY_PLASMA_ENCOUNTER_STATE, 1
    CallTrainerBattleEnd
    VMJump L_07F4

L_07EC:
    WorkSetConst EVENT_WORK_NIMBASA_CITY_PLASMA_ENCOUNTER_STATE, 2
    CallTrainerLose

L_07F4:
    // "Team Plasma: You've got to be kidding![f000]븁\u0000\nAnd I bullied it so much over the last\ntwo years to toughen it up, too![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_TeamPlasmaYouveGot, 0, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 0, 405, 439, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 0, NimbasaCity_Movement_PlasmaEncounter_Npc3_3
    ActorCommandWait
    VMCall L_0828
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0828:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_NIMBASA_CITY_PLASMA_ENCOUNTER_STATE, 4
    ActorWalkRoute 1, 405, 438, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 1, NimbasaCity_Movement_PlasmaEncounter_Npc3_3
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 408
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 440
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0883
    ActorWalkRoute 255, 407, 439, 1, 8, 1
    ActorCommandWait

L_0883:
    PlayerGetDirection 0x8020
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_08A4
    ActorCommandExec 255, NimbasaCity_Movement_PlasmaGruntMBattle_Npc3
    ActorCommandWait

L_08A4:
    // "Team Plasma: We give up!\nI can't believe we lost to two kids![f000]븁\u0000\nJust because you're strong,\nI'll tell you this...[f000]븁\u0000\nWe, Team Plasma,\nare searching for something...[f000]븁\u0000\nWhen we find it, that's when our secret\nweapon will be able to use its true power![f000]븁\u0000\nFarewell![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_TeamPlasmaWeGive, 1, 0, 0
    MessageWindowCloseAll
    VMSleep 15
    FadeEx 3, 0, 16, 4
    FadeExWait
    ActorDelete 1
    ActorDelete 0
    ActorDelete 4
    ActorDelete 2
    BGMFadeOutAll 40
    VMSleep 45
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_PLASMA_GRUNTS
    FadeEx 3, 16, 0, 4
    FadeExWait
    VMSleep 45
    ActorCommandExec 3, NimbasaCity_Movement_PlasmaGruntFBattle_Npc3
    ActorCommandWait
    BGMPlay SEQ_BGM_E_EMOTION
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Five years ago...[f000]븁\u0000\nTeam Plasma stole\nmy little sister's Purrloin.[f000]븀\u0000\nIt had been given to her as a present.[f000]븁\u0000\nI was only a little kid...\nI couldn't do anything...[f000]븁\u0000\nSo... So that's why I have\nto get stronger![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_FiveYearsAgoTeam, 3, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 3, 406, 439, 0, 8, 1
    ActorCommandWait
    ActorCommandExec 3, NimbasaCity_Movement_PlasmaEncounter_Npc3_3
    ActorCommandWait
    // "Good work! I knew you\nhad good instincts![f000]븁\u0000\nWell then...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_GoodWorkKnewHad, 3, 0, 0
    MessageWindowCloseAll
    PokemonPartyRecoverAll
    SEPlay SEQ_SE_RECOVERY
    SEWait
    WordSetLoadRivalName 1
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0001 fully healed\n[f000]Ā\u0001\u0000's Pokémon!"
    SystemMessage NimbasaCity_Text_FullyHealedSPokemon, 0
    MessageWaitAdvance
    SystemMessageClose
    // "[f000]Ā\u0001\u0001: Listen up!\nYou fill up that Pokédex.[f000]븁\u0000\nKeep getting stronger and stronger,\nand back me up![f000]븁\u0000\nI'll be counting on you from\nhere on out, too![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_ListenUpFillUp, 3, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 3, 411, 440, 1, 8, 1
    VMSleep 20
    ActorCommandExec 255, NimbasaCity_Movement_PlasmaEncounter_Npc3_3
    ActorCommandWait
    ActorWalkRoute 3, 411, 447, 1, 8, 1
    ActorCommandWait
    ActorDelete 3
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_RIVAL_COVER
    HollowRivalSetValue 1, 8
    BGMChangeMap
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Npc_SubwayBossChallenge:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_NIMBASA_CITY_ACCEPTED_SUBWAY_BOSS_CHALLENGE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_09D0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I heard that in Gear Station\nyou can have Pokémon battles[f000]븀\u0000\nin the subway![f000]븁\u0000\nSo I came here to test my skills,\nand, what do you know...[f000]븀\u0000\nthe Subway Bosses were here![f000]븁\u0000\nIsn't that amazing? I mean, they're\nthe strongest Trainers in Gear Station![f000]븁\u0000\nAnd they said they'd battle\nif it's two on two![f000]븁\u0000\nThis is an a-MAZ-ing opportunity!\nWould you PLEASE battle with me?"
    // "I heard that in Gear Station\nyou can have Pokémon battles[f000]븀\u0000\nin the subway![f000]븁\u0000\nSo I came here to test my skills,\nand, what do you know...[f000]븀\u0000\nthe Subway Bosses were here![f000]븁\u0000\nIsn't that amazing? I mean, they're\nthe strongest Trainers in Gear Station![f000]븁\u0000\nAnd they said they'd battle\nif it's two on two![f000]븁\u0000\nThis is an awesome opportunity!\nWould you battle with me?"
    ActorMessageGendered 1024, NimbasaCity_Text_HeardGearStationCan, NimbasaCity_Text_HeardGearStationCan_2, 5, 2, 0
    FlagSet EVENT_FLAG_NIMBASA_CITY_ACCEPTED_SUBWAY_BOSS_CHALLENGE
    VMJump L_09E4

L_09D0:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You're prepared, right?\nWill you battle alongside me?"
    // "You're prepared, right?\nWill you battle alongside me?"
    ActorMessageGendered 1024, NimbasaCity_Text_YourePreparedRightWill, NimbasaCity_Text_YourePreparedRightWill_2, 5, 2, 0

L_09E4:
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0DC0
    // "Thanks![f000]븁\u0000\nOh! The name's Rosa![f000]븁\u0000\nLet's become the best partners ever\nand surpass the Subway Bosses![f000]븁\u0000"
    // "Thanks![f000]븁\u0000\nOh! The name's Nate![f000]븁\u0000\nPokémon-fan synergy can create a\ncombination that's better than perfect![f000]븁\u0000"
    ActorMessageGendered 1024, NimbasaCity_Text_ThanksOhNamesRosa, NimbasaCity_Text_ThanksOhNamesNate, 5, 2, 0
    MessageWindowCloseAll
    ActorCommandExec 5, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_1
    VMSleep 8
    ActorCommandExec 255, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_1
    ActorCommandWait
    // "So I'll have you challenge the\nSubway Bosses with me, then![f000]븁\u0000"
    // "So I'll have you help me battle\nthe Subway Bosses, then![f000]븁\u0000"
    ActorMessageGendered 1024, NimbasaCity_Text_IllHaveChallengeSubway, NimbasaCity_Text_IllHaveHelpBattle, 5, 2, 0
    MessageWindowCloseAll
    ActorCommandExec 6, NimbasaCity_Movement_PlasmaEncounter_Npc3_3
    ActorCommandExec 7, NimbasaCity_Movement_PlasmaGruntMBattle_Npc3
    ActorCommandWait
    VMSleep 30
    ActorCommandExec 6, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_2
    ActorCommandExec 7, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_2
    ActorCommandWait
    FadeEx 3, 0, 16, 2
    FadeExWait
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x1a68000, 0x1000f, 0x1ce8000, 1
    EvCameraWait
    ActorSetGPosition 255, 420, 1, 461, 3
    ActorSetGPosition 5, 420, 1, 463, 3
    ActorSetGPosition 6, 424, 1, 463, 2
    ActorSetGPosition 7, 424, 1, 461, 2
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0ACE
    PlayerSetSpecialSequence 1

L_0ACE:
    VMSleep 60
    FadeEx 3, 16, 0, 2
    FadeExWait
    // "Ingo: Having a battle in a place like this\nis a little irregular, but this must've[f000]븀\u0000\nhappened for a reason.[f000]븁\u0000\nBattling in a different place will let me\nsee different scenery, and I might learn[f000]븀\u0000\nsomething, too.[f000]븁\u0000\nNow, Emmet, if you have something\nto add, please![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_IngoHavingBattlePlace, 6, 2, 0
    MessageWindowCloseAll
    // "Emmet: Follow the rules and drive safely![f000]븁\u0000\nWe're headed for victory!\nAll aboard![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_EmmetFollowRulesDrive, 7, 1, 0
    MessageWindowCloseAll
    ActorCommandExec 255, NimbasaCity_Movement_SubwayBossChallenge_Player
    ActorCommandExec 5, NimbasaCity_Movement_SubwayBossChallenge_Player
    ActorCommandExec 6, NimbasaCity_Movement_PlasmaEncounter_Npc3_1
    ActorCommandExec 7, NimbasaCity_Movement_PlasmaEncounter_Npc3_1
    ActorCommandWait
    TrainerCardGetSex 0x8023
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0B53
    CallTrainerMultiBattle 363, 732, 733, 0
    VMJump L_0C29

L_0B53:
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0B86
    CallTrainerMultiBattle 360, 732, 733, 0
    VMJump L_0C29

L_0B86:
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0BB9
    CallTrainerMultiBattle 364, 732, 733, 0
    VMJump L_0C29

L_0BB9:
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0BEC
    CallTrainerMultiBattle 361, 732, 733, 0
    VMJump L_0C29

L_0BEC:
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0C1F
    CallTrainerMultiBattle 365, 732, 733, 0
    VMJump L_0C29

L_0C1F:
    CallTrainerMultiBattle 362, 732, 733, 0

L_0C29:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0C81
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x1a68000, 0x1000f, 0x1ce8000, 1
    EvCameraWait
    PokemonPartyGetCount 0x8008, 2
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0C79
    PokemonPartyRecoverAll

L_0C79:
    CallTrainerBattleEnd
    VMJump L_0C83

L_0C81:
    CallTrainerLose

L_0C83:
    VMSleep 30
    // "Ingo: Bravo![f000]븁\u0000\nThe combination of you and your\nPokémon is truly fantastic![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_IngoBravoCombinationPokemon, 6, 2, 0
    MessageWindowCloseAll
    ActorCommandExec 7, NimbasaCity_Movement_PlasmaGruntMBattle_Npc3
    ActorCommandWait
    // "Emmet: I'm Emmet.[f000]븁\u0000\nWhile I may have lost to you...[f000]븁\u0000\nI had a good time!\nLet's play again sometime![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_EmmetImEmmetWhile, 7, 1, 0
    MessageWindowCloseAll
    // "Ingo: Yes! Definitely! Next time,\nplease ride the subway[f000]븀\u0000\nand battle with us there![f000]븁\u0000\nWell then, we're off! All aboard![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_IngoYesDefinitelyNext, 6, 2, 0
    MessageWindowCloseAll
    ActorWalkRoute 7, 422, 459, 1, 8, 1
    VMSleep 2
    ActorWalkRoute 6, 422, 460, 1, 8, 1
    VMSleep 16
    ActorCommandExec 5, NimbasaCity_Movement_SubwayBossChallenge_Work00
    ActorCommandExec 255, NimbasaCity_Movement_SubwayBossChallenge_Work00
    ActorCommandWait
    ActorCommandExec 6, NimbasaCity_Movement_SubwayBossChallenge_Work00
    ActorCommandWait
    ActorDelete 7
    ActorWalkRoute 6, 422, 459, 1, 8, 1
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 6
    SEWait
    VMSleep 15
    ActorWalkRoute 5, 422, 461, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 5, NimbasaCity_Movement_PlasmaGruntMBattle_Npc3
    VMSleep 10
    ActorCommandExec 255, NimbasaCity_Movement_PlasmaEncounter_Npc3_3
    ActorCommandWait
    WordSetPlayerName 0
    // "They were so tough, even when they were\nholding back for us![f000]븀\u0000\nThat's the Subway Bosses for you![f000]븁\u0000\nI want to get even stronger and\nbattle the Subway Bosses when[f000]븀\u0000\nthey're giving it their all![f000]븁\u0000\nThanks, [f000]Ā\u0001\u0000!\nThis is a token of my appreciation![f000]븀\u0000\nPlease take it![f000]븁\u0000"
    // "They were really tough, even when they\nweren't going all out![f000]븀\u0000\nThat's the Subway Bosses for you![f000]븁\u0000\nI want to get even stronger and\nbattle the Subway Bosses when[f000]븀\u0000\nthey're giving it their all![f000]븁\u0000\nThanks, [f000]Ā\u0001\u0000!\nThis is a token of my appreciation![f000]븀\u0000\nHere![f000]븁\u0000"
    ActorMessageGendered 1024, NimbasaCity_Text_TheyWereToughEven, NimbasaCity_Text_TheyWereReallyTough, 5, 2, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 465
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "When you have the Vs. Recorder,\nyou can record your battles with[f000]븀\u0000\nyour friends or battles on the[f000]븀\u0000\nBattle Subway![f000]븁\u0000\n[f000]Ā\u0001\u0000![f000]븁\u0000\nI had a really great time\nbattling with you![f000]븁\u0000\nI hope we can battle together\nagain sometime! See you![f000]븁\u0000"
    // "When you have the Vs. Recorder,\nyou can record your battles with[f000]븀\u0000\nyour friends or battles on the[f000]븀\u0000\nBattle Subway![f000]븁\u0000\n[f000]Ā\u0001\u0000![f000]븁\u0000\nI had a really great time\nbattling with you![f000]븁\u0000\nI hope we can battle together\nagain sometime! See you![f000]븁\u0000"
    ActorMessageGendered 1024, NimbasaCity_Text_WhenHaveVsRecorder, NimbasaCity_Text_WhenHaveVsRecorder_2, 5, 2, 0
    MessageWindowCloseAll
    ActorWalkRoute 5, 422, 459, 1, 8, 1
    VMSleep 8
    ActorCommandExec 255, NimbasaCity_Movement_SubwayBossChallenge_Work00
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 5
    SEWait
    EvCameraReturn 16
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_SUBWAY_BOSSES_AND_WORKER
    VMJump L_0DDC

L_0DC0:
    // "Oh, I see!\nYou aren't prepared right now![f000]븁\u0000\nOK, I'll stop them for now, but\nlet's battle together sometime!"
    // "Oh, I see!\nYou aren't ready yet![f000]븁\u0000\nOK, I'll stop them for now, but\nlet's battle together sometime!"
    ActorMessageGendered 1024, NimbasaCity_Text_OhSeeArentPrepared, NimbasaCity_Text_OhSeeArentReady, 5, 2, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 5, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_1
    ActorCommandWait

L_0DDC:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Npc_Ingo:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm a Subway Boss.\nMy name is Ingo![f000]븁\u0000\nUsually, I'm having Pokémon\nbattles in the subway that[f000]븀\u0000\ndeparts from Gear Station."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_ImSubwayBossName, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Npc_Emmet:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm Emmet.[f000]븁\u0000\nI'm a Subway Boss.[f000]븁\u0000\nI love Double Battles![f000]븁\u0000\nAnd I love the combination\nof two Pokémon!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_ImEmmetImSubway, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Npc_DepotAgent:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "What? A Trainer in Anville Town\nis looking for a Pokémon?[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_WhatTrainerAnvilleTown, 0, 0
    MessageWindowCloseAll
    VMSleep 4
    ActorCommandExec 9, NimbasaCity_Movement_PlasmaEncounter_Npc3_3
    ActorCommandExec 8, NimbasaCity_Movement_PlasmaGruntMBattle_Npc3
    ActorCommandWait
    // "You sure have come a long way.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_SureHaveComeLong, 0, 0
    MessageWindowCloseAll
    PlayerGetDirection 0x8020
    WorkCmpConst 0x8020, 0
    VMJumpIf CMP_EQ, L_0E67
    VMJump L_0E75

L_0E67:
    ActorCommandExec 9, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_2
    VMJump L_0E96

L_0E75:
    WorkCmpConst 0x8020, 3
    VMJumpIf CMP_EQ, L_0E88
    VMJump L_0E96

L_0E88:
    ActorCommandExec 9, NimbasaCity_Movement_PlasmaGruntMBattle_Npc3
    VMJump L_0E96

L_0E96:
    ActorCommandWait
    // "Got it! I'll send this little\nfella to Anville Town![f000]븁\u0000\nI appreciate you telling me!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_GotIllSendLittle, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8022
    VMStackPushConst 438
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0EEF
    ActorWalkRoute 9, 417, 437, 1, 8, 0
    ActorWalkRoute 8, 418, 437, 1, 8, 0
    VMSleep 8
    ActorCommandExec 255, NimbasaCity_Movement_PlasmaGruntMBattle_Npc3
    ActorCommandWait
    VMJump L_0F19

L_0EEF:
    ActorWalkRoute 9, 417, 438, 1, 8, 1
    ActorWalkRoute 8, 418, 438, 1, 8, 1
    VMSleep 16
    ActorCommandExec 255, NimbasaCity_Movement_PlasmaGruntMBattle_Npc3
    ActorCommandWait

L_0F19:
    ActorDelete 9
    ActorDelete 8
    VMSleep 8
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_DEPOT_AGENT
    FlagSet EVENT_FLAG_NIMBASA_CITY_HIDE_POKEMON_CRY
    FlagReset EVENT_FLAG_ANVILLE_TOWN_HIDE_POKEMON_CRY
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 511, 0
    // "Ook!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_Ook, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

NimbasaCity_Movement_VsRecorder_Npc251_1:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

NimbasaCity_Movement_VsRecorder_Npc251_2:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

NimbasaCity_Movement_SubwayBossChallenge_Player:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

NimbasaCity_Movement_PlasmaEncounter_Npc3_1:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

NimbasaCity_Movement_SubwayBossChallenge_Work00:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0

NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_3:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_4:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    MoveEnd
    VMStackMul
    VMHalt
    .byte 0xfe
    .balign 4, 0

NimbasaCity_Movement_PlasmaGruntFBattle_Npc3:
    Move MOVEMENT_WALK_LEFT_16F, 1
    MoveEnd

NimbasaCity_Movement_PlasmaEncounter_Npc3_2:
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WAIT_8F, 1
    MoveEnd

NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

NimbasaCity_Movement_PlasmaGruntMBattle_Npc3:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

NimbasaCity_Movement_PlasmaEncounter_Npc3_3:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_16F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

NimbasaCity_Movement_VsRecorder_Player_2:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

NimbasaCity_Movement_VsRecorder_Player_1:
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

NimbasaCity_Npc_VsRecorder:
    ActorsPauseAll
    ItemCheckAmount ITEM_VS_RECORDER, 1, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_104B
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh my! You have a Vs. Recorder!\nIf you have a Vs. Recorder,[f000]븀\u0000\nyou can record battles with friends[f000]븀\u0000\nor on the Battle Subway![f000]븁\u0000\nBut only the strongest\ncan enter this Battle Institute![f000]븁\u0000\nSo, if you beat the Champion, come back!\nYou'll be invited to the Battle Institute!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_OhHaveVsRecorder_2, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_105F

L_104B:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "No matter which way I look at it,\nyou're a Trainer![f000]븁\u0000\nBut only the strongest\ncan enter this Battle Institute![f000]븁\u0000\nSo, if you beat the Champion, come back!\nYou'll be invited to the Battle Institute!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity_Text_NoMatterWhichWay_2, 0, 0
    LastKeyWait
    ActorMessageClose

L_105F:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity_Trigger_VsRecorder:
    ActorsPauseAll
    WorkSetConst 0x8025, 0
    BMCreateHandleByGPosition 0x8025, 1, 399, 467
    BMHndAudioVisualAnimPlay 0x8025, 0
    BMHndAnimWait 0x8025
    ActorNew 399, 467, 1, 251, 31, 0
    ActorCommandExec 255, NimbasaCity_Movement_VsRecorder_Player_1
    ActorCommandWait
    ActorCommandExec 251, NimbasaCity_Movement_VsRecorder_Npc251_1
    ActorCommandExec 255, NimbasaCity_Movement_VsRecorder_Player_2
    ActorCommandWait
    BMHndAudioVisualAnimPlay 0x8025, 1
    BMHndAnimWait 0x8025
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_10E6
    WorkSetConst 0x8026, 52
    WorkSetConst 0x8027, 53
    VMJump L_10F2

L_10E6:
    WorkSetConst 0x8026, 54
    WorkSetConst 0x8027, 55

L_10F2:
    ItemCheckAmount ITEM_VS_RECORDER, 1, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_111F
    ActorMessage MSGFILE_SCRIPT, 0x8026, 251, 0, 0
    VMJump L_112B

L_111F:
    ActorMessage MSGFILE_SCRIPT, 0x8027, 251, 0, 0

L_112B:
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1172
    MessageWindowCloseAll
    ActorCommandExec 251, NimbasaCity_Movement_PlasmaEncounter_TeamPlasmaGruntM_1
    ActorCommandWait
    BMHndAudioVisualAnimPlay 0x8025, 0
    BMHndAnimWait 0x8025
    ActorCommandExec 251, NimbasaCity_Movement_VsRecorder_Npc251_2
    ActorCommandWait
    ActorDelete 251
    BMHndAudioVisualAnimPlay 0x8025, 1
    BMHndAnimWait 0x8025
    VMJump L_1182

L_1172:
    LastKeyWait
    MessageWindowCloseAll
    FlagReset EVENT_FLAG_NIMBASA_CITY_HIDE_VS_RECORDER_ATTENDANT
    ActorAdd 19
    ActorDelete 251

L_1182:
    BMReleaseHandle 0x8025
    WorkSetConst EVENT_WORK_NIMBASA_CITY_VS_RECORDER_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
