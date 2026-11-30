#include "asm/field_script.inc"
#include "text/script/pwt_2.h"

// Script plugin 6, from the zones that use this file

    ScriptEntry PWT2_Npc_AceTrainerMFamous
    ScriptEntry PWT2_Npc_BackpackerF
    ScriptEntry PWT2_Npc_RoughneckClay
    ScriptEntry PWT2_Npc_LassTwoYearsAgo
    ScriptEntry PWT2_Npc_PolicemanTournament
    ScriptEntry PWT2_Npc_PolicemanPopular
    ScriptEntry PWT2_Event_Everything
    ScriptEntry PWT2_Event_ClayCherenScene
    ScriptEntry PWT2_Init_AddActor
    ScriptEntry PWT2_Npc_ClayReady
    ScriptEntry PWT2_Npc_Colress
    ScriptEntry PWT2_Event_ClayRoxieScene
    ScriptEntry PWT2_Npc_Cheren
    ScriptEntry PWT2_Npc_CherenFriend
    ScriptEntry PWT2_Npc_AceTrainerF
    ScriptEntry PWT2_Npc_Model75A
    ScriptEntry PWT2_Npc_Model75B
    ScriptEntry PWT2_Npc_Scientist
    ScriptEntriesEnd

PWT2_Init_AddActor:
    VMStackPush EVENT_WORK_WORLD_TOURNAMENT_PREPARATION_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0091
    FlagReset EVENT_FLAG_PWT_2_HIDE_CHEREN
    FlagReset EVENT_FLAG_PWT_2_HIDE_CHEREN_FRIEND
    ActorAdd 14
    ActorAdd 5
    ActorSetGPosition 13, 15, 0, 11, 0
    ActorSetGPosition 14, 14, 0, 11, 0
    ActorSetGPosition 5, 14, 0, 9, 1

L_0091:
    VMHalt

PWT2_Event_ClayCherenScene:
    ActorsPauseAll
    ActorWalkRoute 255, 15, 25, 1, 8, 1
    VMSleep 8
    FlagReset EVENT_FLAG_PWT_2_HIDE_CHEREN_FRIEND
    SEPlay SEQ_SE_KAIDAN
    ActorAdd 5
    SEWait
    ActorCommandWait
    ActorCommandExec 255, PWT2_Movement_ClayCherenScene_Player
    ActorCommandExec 5, PWT2_Movement_ClayCherenScene_Npc5_1
    ActorCommandWait
    // "Clay: This time, I'm gonna have ya\nparticipate in the Driftveil Tournament.[f000]븁\u0000\nAnything goes in this here tournament![f000]븁\u0000\nEight people will be participatin', and if\nya win three times, yer the champion![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt2_Text_ClayTimeImGonna, 13, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 14, PWT2_Movement_ClayCherenScene_Npc14_1
    ActorCommandWait
    // "Cheren: Why did you call me, too?\nI'm busy looking into something![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt2_Text_CherenWhyDidCall, 14, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 13, PWT2_Movement_ClayCherenScene_Npc13_1
    ActorCommandWait
    // "Clay: Ya know somethin', Cheren.\nThe one who's gotta show everyone[f000]븀\u0000\nwhat Pokémon battlin' means--is you.[f000]븁\u0000\nAnd yer pal ain't here, either![f000]븁\u0000\nI'm countin' on the power of youth,\n'cause everyone likes[f000]븀\u0000\nup-and-comin' stars![f000]븁\u0000\nOK! Whenever yer ready,\nget on over to reception![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt2_Text_ClayYaKnowSomethin, 13, 0, 0
    MessageWindowCloseAll
    // "Cheren: Man oh man...\nYou never change, Clay.[f000]븁\u0000\nBut the tournament itself\ndoes look pretty fun![f000]븁\u0000\nOK!\nI'll go register![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt2_Text_CherenManOhMan, 14, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 14, PWT2_Movement_ClayCherenScene_Npc14_2
    VMSleep 8
    ActorCommandExec 13, PWT2_Movement_ClayCherenScene_Npc13_2
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Me, too![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt2_Text_Too, 5, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 5, PWT2_Movement_ClayCherenScene_Npc13_1
    VMSleep 3
    ActorCommandExec 255, PWT2_Movement_ClayCherenScene_Npc14_1
    ActorCommandWait
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000. C'mon! Let's have some fun.\nWe'll battle, plain and simple![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt2_Text_CmonLetsHaveSome, 5, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 5, PWT2_Movement_ClayCherenScene_Npc5_2
    VMSleep 8
    ActorCommandExec 255, PWT2_Movement_ClayCherenScene_Npc13_2
    ActorCommandWait
    VMSleep 30
    ActorCommandExec 0, PWT2_Movement_ClayCherenScene_Npc0
    VMSleep 16
    ActorCommandExec 14, PWT2_Movement_ClayCherenScene_Npc14_2
    ActorCommandExec 5, PWT2_Movement_ClayCherenScene_Npc5_3
    ActorCommandWait
    ActorDelete 14
    ActorDelete 5
    FlagSet EVENT_FLAG_PWT_2_HIDE_CHEREN
    FlagSet EVENT_FLAG_PWT_2_HIDE_CHEREN_FRIEND
    FlagSet EVENT_FLAG_0x0989
    HollowRivalSetValue 2, 1
    HollowRivalSetValue 1, 13
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT2_Event_ClayRoxieScene:
    ActorsPauseAll
    ActorWalkRoute 255, 15, 9, 1, 8, 0
    ActorCommandWait
    // "Clay: An outstandin' battle, runts![f000]븁\u0000\nNow everybody's gonna want to\njoin in on this here tournament[f000]븀\u0000\nan' show their stuff![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt2_Text_ClayOutstandinBattleRunts, 13, 0, 0
    MessageWindowCloseAll
    FlagReset EVENT_FLAG_PWT_2_HIDE_ROXIE_SCENE
    ActorAdd 16
    ActorCommandExec 16, PWT2_Movement_ClayRoxieScene_Npc16_1
    VMSleep 32
    ActorCommandExec 255, PWT2_Movement_ClayCherenScene_Npc14_1
    ActorCommandExec 13, PWT2_Movement_ClayCherenScene_Npc14_1
    VMSleep 3
    ActorCommandExec 5, PWT2_Movement_ClayCherenScene_Npc14_1
    ActorCommandExec 14, PWT2_Movement_ClayCherenScene_Npc14_1
    ActorCommandWait
    WordSetPlayerName 0
    // "Roxie: Hey! You two![f000]븁\u0000\nHaven't you got any wild and crazy\nPokémon battles to show me?![f000]븁\u0000\nGuess I'll have to enter the\ntournament myself and rock the[f000]븀\u0000\naudience right outta their seats![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt2_Text_RoxieHeyTwoHavent, 16, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 16, PWT2_Movement_ClayRoxieScene_Npc16_2
    VMSleep 24
    ActorCommandExec 13, PWT2_Movement_ClayCherenScene_Npc13_2
    VMSleep 3
    ActorCommandExec 255, PWT2_Movement_ClayRoxieScene_Player
    VMSleep 3
    ActorCommandExec 5, PWT2_Movement_ClayRoxieScene_Player
    ActorCommandExec 14, PWT2_Movement_ClayCherenScene_Npc13_2
    ActorCommandWait
    // "Clay: See what I mean?\nPeople are pourin' in already![f000]븁\u0000\nIf the strongest Trainers from\nall over join in, it'll raise up[f000]븀\u0000\neverybody's level of skill![f000]븁\u0000\nAn' then, li'l ol' Driftveil City\nwill grow even more and make[f000]븀\u0000\na heap of money![f000]븁\u0000\nSo keep on bustin' those battles\nand rilin' everybody up! See ya![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Pwt2_Text_ClaySeeWhatMean, 13, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 13, 15, 19, 1, 8, 1
    VMSleep 8
    ActorCommandExec 14, PWT2_Movement_ClayRoxieScene_Player
    ActorCommandWait
    ActorDelete 16
    ActorDelete 13
    MapReplaceSetEvent 4, 1, 1
    MapReplaceSetEvent 3, 0, 0
    FlagSet EVENT_FLAG_PWT_2_HIDE_ROXIE_SCENE
    FlagSet EVENT_FLAG_PWT_2_HIDE_CLAY_READY
    FlagSet EVENT_FLAG_PWT_2_HIDE_CHEREN
    FlagSet EVENT_FLAG_PWT_2_HIDE_CHEREN_FRIEND
    FlagReset EVENT_FLAG_PWT_2_HIDE_COLRESS
    WorkSetConst EVENT_WORK_PWT_CLAY_BUILDING_STATE, 2
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_LOCATION, 0
    FlagReset EVENT_FLAG_0x0989
    FlagReset EVENT_FLAG_DRIFTVEIL_CITY_GYM_HIDE_CLAY
    HollowRivalSetValue 1, 14
    HollowRivalSetValue 2, 2
    WorkSetConst EVENT_WORK_WORLD_TOURNAMENT_PREPARATION_STATE, 2
    ActorAdd 17
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT2_Npc_ClayReady:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Clay: Whenever yer ready,\nget on over to reception!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt2_Text_ClayWheneverYerReady, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT2_Npc_Colress:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Colress: By having battles with\nmany Trainers, I can bring out[f000]븀\u0000\nPokémon's abilities![f000]븁\u0000\nEventually, as I continue to battle,\nthe truth of my theory[f000]븀\u0000\nwill be evident to all!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt2_Text_ColressByHavingBattles, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT2_Npc_Cheren:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Cheren: The Unova Gym Leaders\nwill probably participate in order[f000]븀\u0000\nto improve their skills."
    ParentActorMessage MSGFILE_SCRIPT, Pwt2_Text_CherenUnovaGymLeaders, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT2_Npc_CherenFriend:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "[f000]Ā\u0001\u0001: Aww...[f000]븁\u0000\nI wanted to win the tournament\nthe first time I participated!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt2_Text_AwwWantedWinTournament, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT2_Npc_AceTrainerMFamous:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Someday, I'll be a famous guy![f000]븁\u0000\nBut for now, I'm just a spectator here."
    ParentActorMessage MSGFILE_SCRIPT, Pwt2_Text_SomedayIllFamousGuy, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT2_Npc_BackpackerF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Many Trainers from far away will come\nto participate!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt2_Text_ManyTrainersFromFar, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT2_Npc_RoughneckClay:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Clay is awesome![f000]븁\u0000\nI heard he started all this to encourage\nDriftveil City's development!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt2_Text_ClayAwesomeHeardHe, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT2_Npc_LassTwoYearsAgo:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Two years ago, this was\nthe Cold Storage area!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt2_Text_TwoYearsAgoCold, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT2_Npc_PolicemanTournament:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "That's the Pokémon World Tournament\nfor you! It's packed with spectators!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt2_Text_ThatsPokemonWorldTournament, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT2_Npc_PolicemanPopular:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "It's crazy popular! This is what\npacked to the rafters means!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt2_Text_ItsCrazyPopularWhat, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT2_Event_Everything:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "What can I do when\neverything's sold out?"
    ParentActorMessage MSGFILE_SCRIPT, Pwt2_Text_WhatCanWhenEverythings, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT2_Npc_AceTrainerF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "It's the Pokémon World Tournament!\nIt's all in the name![f000]븁\u0000\nTrainers have gathered\nfrom all over the world!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt2_Text_ItsPokemonWorldTournament, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT2_Npc_Scientist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hello there, Trainer.\nLet me fill you in about Battle Points.[f000]븁\u0000\nBattle Points, also known as BP, are\npoints you get for winning streaks in[f000]븀\u0000\neither Nimbasa City's Battle Subway[f000]븀\u0000\nor this tournament.[f000]븁\u0000\nWin a lot, save up lots of points, and\nyou can exchange them for useful items!"
    ParentActorMessage MSGFILE_SCRIPT, Pwt2_Text_HelloThereTrainerLet, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT2_Npc_Model75A:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 253
    WorkSet 0x8001, 2
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PWT2_Npc_Model75B:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 254
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PWT2_Movement_ClayCherenScene_Npc14_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PWT2_Movement_ClayCherenScene_Npc13_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PWT2_Movement_ClayCherenScene_Npc13_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PWT2_Movement_ClayRoxieScene_Player:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PWT2_Movement_ClayCherenScene_Player:
    Move MOVEMENT_WALK_UP_8F, 11
    MoveEnd

PWT2_Movement_ClayCherenScene_Npc14_2:
    Move MOVEMENT_WALK_UP_8F, 5
    MoveEnd

PWT2_Movement_ClayCherenScene_Npc0:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WAIT_16F, 6
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

PWT2_Movement_ClayCherenScene_Npc5_1:
    Move MOVEMENT_WALK_UP_8F, 11
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

PWT2_Movement_ClayCherenScene_Npc5_2:
    Move MOVEMENT_WALK_UP_8F, 6
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PWT2_Movement_ClayCherenScene_Npc5_3:
    Move MOVEMENT_WALK_UP_8F, 5
    MoveEnd

PWT2_Movement_ClayRoxieScene_Npc16_1:
    Move MOVEMENT_WALK_UP_8F, 5
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PWT2_Movement_ClayRoxieScene_Npc16_2:
    Move MOVEMENT_WALK_DOWN_8F, 6
    MoveEnd
