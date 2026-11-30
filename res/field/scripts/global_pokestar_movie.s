#include "asm/field_script.inc"
#include "text/script/global_pokestar_movie.h"

// Script plugin 10, from the zones that start its scripts

    ScriptEntry PokestarMovie_Global_Receptionist
    ScriptEntry PokestarMovie_Global_Monitor
    ScriptEntry PokestarMovie_Global_ReceptionTour
    ScriptEntry PokestarMovie_Global_InitPosition
    ScriptEntry PokestarMovie_Global_MovieResult
    ScriptEntriesEnd

PokestarMovie_Global_InitPosition:
    VMStackPush EVENT_WORK_POKESTAR_STUDIOS_WELCOME_STATE
    VMStackPushConst 3
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0041
    ActorSetGPosition 25, 15, 0, 29, 1
    ActorSetGPosition 26, 12, 0, 23, 3

L_0041:
    VMHalt
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8028, 0

PokestarMovie_Global_ReceptionTour:
    ActorsPauseAll
    // "Here we are!\nThis is the reception area.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_HereWeReceptionArea, 25, 2, 0
    MessageWindowCloseAll
    ActorWalkRoute 255, 15, 24, 1, 8, 1
    VMSleep 4
    ActorWalkRoute 25, 15, 23, 0, 8, 1
    ActorCommandWait
    ActorCommandExec 26, PokestarMovie_Movement_ReceptionTour_Npc26_1
    ActorCommandWait
    ActorCommandExec 26, PokestarMovie_Movement_ReceptionTour_Npc26_2
    VMSleep 8
    ActorCommandExec 255, PokestarMovie_Movement_ReceptionTour_Player_1
    ActorCommandExec 25, PokestarMovie_Movement_ReceptionTour_Player_1
    ActorCommandWait
    // "Oh, if it isn't the scout himself!\nThanks to you, I've made my movie debut![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_OhIfIsntScout, 26, 2, 0
    MessageWindowCloseAll
    // "Wow!\nI'm glad to hear that![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_WowImGladHear, 25, 1, 0
    MessageWindowCloseAll
    ActorCommandExec 26, PokestarMovie_Movement_ReceptionTour_Npc26_3
    ActorCommandWait
    ActorCommandExec 26, PokestarMovie_Movement_ReceptionTour_Npc26_4
    ActorCommandWait
    // "And who would that be?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_WhoWould, 26, 2, 0
    MessageWindowCloseAll
    WordSetPlayerName 0
    // "This is [f000]Ā\u0001\u0000![f000]븁\u0000\nI witnessed this Trainer challenging your\ndaughter. It struck me--here's someone[f000]븀\u0000\nwith real potential![f000]븁\u0000\nA fresh discovery for Pokéstar Studios![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_WitnessedTrainerChallengingDaughter, 25, 1, 0
    MessageWindowCloseAll
    // "You beat Roxie, I see.\nYou must be a pretty good Trainer.[f000]븁\u0000\nOh, you know what?\nThey're releasing my movie now![f000]븁\u0000\nAre you thinking about making a\nPokéstar Studios debut, too?[f000]븁\u0000\nThen, I do insist you watch my movie\nin order to gain acting tips from a[f000]븀\u0000\nprofessional such as myself.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_BeatRoxieSeeMust, 26, 2, 0
    MessageWindowCloseAll
    ActorCommandExec 25, PokestarMovie_Movement_ReceptionTour_Npc26_1
    ActorCommandWait
    // "That's a good idea![f000]븁\u0000\n[f000]Ā\u0001\u0000, it should be a good\nintroduction to filmmaking for you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_ThatsGoodIdeaShould, 25, 1, 0
    MessageWindowCloseAll
    // "Awesome! Let's go![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_AwesomeLetsGo, 26, 2, 0
    MessageWindowCloseAll
    VMCall L_02CC
    // "...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_Empty, 26, 1, 0
    MessageWindowCloseAll
    ActorSetGPosition 25, 15, 0, 17, 0
    ActorWalkRoute 25, 15, 13, 0, 8, 1
    ActorCommandWait
    ActorCommandExec 255, PokestarMovie_Movement_ReceptionTour_Player_2
    ActorCommandWait
    // "I hope you had a good time!\nHow did you enjoy the movie?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_HopeHadGoodTime, 25, 2, 0
    MessageWindowCloseAll
    // "...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_Empty_2, 26, 1, 0
    MessageWindowCloseAll
    // "What's the matter?"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_WhatsMatter, 25, 2, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 26, PokestarMovie_Movement_ReceptionTour_Npc26_5
    VMSleep 16
    ActorCommandExec 25, PokestarMovie_Movement_ReceptionTour_Player_1
    ActorCommandExec 255, PokestarMovie_Movement_ReceptionTour_Player_1
    ActorCommandWait
    // "Ha ha ha. I've always dreamed of making\nmy debut on the silver screen...[f000]븁\u0000\nNow I've fulfilled that dream...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_HaHaHaIve, 26, 1, 0
    MessageWindowCloseAll
    // "What are you saying?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_WhatSaying, 25, 2, 0
    MessageWindowCloseAll
    ActorCommandExec 26, PokestarMovie_Movement_ReceptionTour_Npc26_6
    ActorCommandWait
    // "Different people have different talents.\nI knew it all along.[f000]븁\u0000\nBut I see my daughter striving to\nbalance the responsibility of being a[f000]븀\u0000\nGym Leader while pursuing her own[f000]븀\u0000\ndream of being in a band.[f000]븁\u0000\nAlthough I'm a father, I really wanted\nto pursue my own long-held dream...[f000]븁\u0000\nIf you stop pursuing your dreams,\nyour life might as well be over, right?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_DifferentPeopleHaveDifferent, 26, 1, 0
    MessageWindowCloseAll
    // "...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_Empty_3, 25, 2, 0
    MessageWindowCloseAll
    ActorCommandExec 26, PokestarMovie_Movement_ReceptionTour_Npc26_4
    ActorCommandWait
    WordSetPlayerName 0
    // "I'm going back to my duties as a ship\ncaptain for now.[f000]븁\u0000\nSomeday, I'll return to the screen![f000]븁\u0000\nUntil that day comes, I'll leave\nall the starring roles to you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_ImGoingBackDuties, 26, 1, 0
    MessageWindowCloseAll
    ActorCommandExec 26, PokestarMovie_Movement_ReceptionTour_Npc26_7
    VMSleep 10
    ActorCommandExec 25, PokestarMovie_Movement_ReceptionTour_Player_2
    ActorCommandExec 255, PokestarMovie_Movement_ReceptionTour_Player_2
    ActorCommandWait
    VMSleep 20
    ActorCommandExec 25, PokestarMovie_Movement_ReceptionTour_Npc25
    ActorCommandWait
    // "We had better get going.\nMr. Deeoh should be ready by now.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_WeHadBetterGet, 25, 2, 0
    MessageWindowCloseAll
    FadeOutBlack
    ActorWalkRoute 25, 15, 18, 1, 8, 1
    ActorWalkRoute 255, 15, 17, 1, 8, 1
    FadeWait
    ActorCommandWait
    MapChangeCore ZONE_POKESTAR_STUDIOS, 45, 3, 18, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_UP_8F, 6
    MoveEnd

PokestarMovie_Movement_ReceptionTour_Npc26_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 3
    MoveEnd

PokestarMovie_Movement_ReceptionTour_Npc26_7:
    Move MOVEMENT_WALK_DOWN_8F, 7
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

L_02CC:
    ActorCommandExec 26, PokestarMovie_Movement_ReceptionTour_Npc26_8
    ActorCommandWait
    ActorCommandExec 26, PokestarMovie_Movement_ReceptionTour_Npc26_9
    VMSleep 4
    ActorCommandExec 255, PokestarMovie_Movement_ReceptionTour_Player_3
    ActorCommandExec 25, PokestarMovie_Movement_ReceptionTour_Npc25
    ActorCommandWait
    // "Welcome to the Pokéstar Studios theater.\nThis is the reception counter.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_WelcomePokestarStudiosTheater, 0, 1, 0
    MessageWindowCloseAll
    ActorCommandExec 26, PokestarMovie_Movement_ReceptionTour_Player_1
    VMSleep 8
    ActorCommandExec 255, PokestarMovie_Movement_ReceptionTour_Npc26_4
    ActorCommandWait
    // "This is where you choose\nthe movie you want to watch.[f000]븁\u0000\nThere are eight screens in the theater\nhere in Pokéstar Studios![f000]븀\u0000\nPretty impressive, huh?[f000]븁\u0000\nNow...\nHuh?[f000]븁\u0000\nIt seems my movie will be\nshown on a special screen.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_WhereChooseMovieWant, 26, 1, 0
    MessageWindowCloseAll
    ActorCommandExec 26, PokestarMovie_Movement_ReceptionTour_Npc26_10
    VMSleep 8
    ActorCommandExec 255, PokestarMovie_Movement_ReceptionTour_Player_4
    ActorCommandWait
    PlayerGetGPosition 0x8027, 0x8028
    WorkSub 0x8028, 1
    BMCreateHandleByGPosition 0x8025, 1, 15, 8
    BMHndAudioVisualAnimPlay 0x8025, 0
    BMHndAnimWait 0x8025
    ActorCommandExec 26, PokestarMovie_Movement_ReceptionTour_Npc26_11
    VMSleep 4
    ActorCommandExec 255, PokestarMovie_Movement_ReceptionTour_Npc26_11
    ActorCommandWait
    FadeOutBlackQ
    FadeWait
    BMReleaseHandle 0x8025
    Pokestar_Create
    WatchBlock
    Pokestar_Free
    PlayerGetGPosition 0x8027, 0x8028
    BMCreateHandleByGPosition 0x8025, 1, 0x8027, 0x8028
    BMHndAudioVisualAnimPlay 0x8025, 1
    BMHndAnimPause 0x8025
    FadeInBlackQ
    FadeWait
    ActorCommandExec 255, PokestarMovie_Movement_ReceptionTour_Player_5
    ActorCommandExec 26, PokestarMovie_Movement_ReceptionTour_Npc26_12
    ActorCommandWait
    BMHndAudioVisualAnimPlay 0x8025, 1
    BMHndAnimWait 0x8025
    VMReturn

PokestarMovie_Movement_ReceptionTour_Player_4:
    Move MOVEMENT_WALK_RIGHT_8F, 7
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

PokestarMovie_Movement_ReceptionTour_Npc26_8:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PokestarMovie_Movement_ReceptionTour_Npc26_9:
    Move MOVEMENT_WALK_UP_8F, 11
    Move MOVEMENT_WALK_LEFT_8F, 5
    Move MOVEMENT_WALK_UP_8F, 2
    MoveEnd

PokestarMovie_Movement_ReceptionTour_Player_3:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 11
    Move MOVEMENT_WALK_LEFT_8F, 6
    Move MOVEMENT_WALK_UP_8F, 2
    MoveEnd

PokestarMovie_Movement_ReceptionTour_Npc26_10:
    Move MOVEMENT_WALK_RIGHT_8F, 6
    Move MOVEMENT_WALK_UP_8F, 2
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 3
    MoveEnd

PokestarMovie_Movement_ReceptionTour_Npc26_12:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

PokestarMovie_Movement_ReceptionTour_Player_5:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WAIT_16F, 2
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PokestarMovie_Global_Receptionist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    Pokestar_Create
    WorkSetConst 0x8020, 2

L_043C:
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0510
    WorkCmpConst 0x8020, 1
    VMJumpIf CMP_EQ, L_0462
    VMJump L_047E

L_0462:
    // "Please come again!"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_PleaseComeAgain, 0x8011, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst 0x8020, 0
    VMJump L_050A

L_047E:
    WorkCmpConst 0x8020, 2
    VMJumpIf CMP_EQ, L_0491
    VMJump L_049D

L_0491:
    VMCall L_0518
    VMJump L_050A

L_049D:
    WorkCmpConst 0x8020, 3
    VMJumpIf CMP_EQ, L_04B0
    VMJump L_04BC

L_04B0:
    VMCall L_05F3
    VMJump L_050A

L_04BC:
    WorkCmpConst 0x8020, 4
    VMJumpIf CMP_EQ, L_04CF
    VMJump L_04DF

L_04CF:
    FlagReset EVENT_FLAG_0x09f3
    VMCall L_0632
    VMJump L_050A

L_04DF:
    WorkCmpConst 0x8020, 5
    VMJumpIf CMP_EQ, L_04F2
    VMJump L_0504

L_04F2:
    VMCall L_08D1
    WorkSetConst 0x8020, 0
    VMJump L_050A

L_0504:
    WorkSetConst 0x8020, 0

L_050A:
    VMJump L_043C

L_0510:
    Pokestar_Free
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0518:
    WorkSetConst 0x8022, 1

L_051E:
    VMStackPush 0x8022
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05F1
    // "Welcome to Pokéstar Studios.\nHow may I help you?"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_WelcomePokestarStudiosHow, 0x8011, 2, 0
    ListMenuAnchorTopRight 31, 1, 0, 1, 32801
    ListMenuAdd 0, 65535, 0
    ListMenuAdd 1, 65535, 1
    ListMenuAdd 2, 65535, 2
    ListMenuShow
    WorkCmpConst 0x8021, 0
    VMJumpIf CMP_EQ, L_0573
    VMJump L_05BA

L_0573:
    CountDownloadedMovies 0x8024
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05A8
    // "I apologize.\nWe have no movies available to show.[f000]븁\u0000\nI wonder if anyone would be interested\nin helping to create new movies, hmm...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_ApologizeWeHaveNo, 0x8011, 2, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8020, 1
    VMJump L_05B4

L_05A8:
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8020, 3

L_05B4:
    VMJump L_05EB

L_05BA:
    WorkCmpConst 0x8021, 1
    VMJumpIf CMP_EQ, L_05CD
    VMJump L_05DF

L_05CD:
    // "This is where the movies developed\nat the film studio are released.[f000]븁\u0000\nYou'll find a monitor in the movie theater\nto check the records of these movies.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_WhereMoviesDevelopedFilm, 0x8011, 2, 0
    VMJump L_05EB

L_05DF:
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8020, 1

L_05EB:
    VMJump L_051E

L_05F1:
    VMReturn

L_05F3:
    // "Please select the movie\nyou'd like to watch.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_PleaseSelectMovieYoud, 0x8011, 2, 0
    MessageWindowCloseAll
    OpenMenu 0, 0x8023
    DebugPrint 0x8023
    VMStackPush 0x8023
    VMStackPushConst 8
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_062A
    WorkSetConst 0x8020, 1
    VMJump L_0630

L_062A:
    WorkSetConst 0x8020, 4

L_0630:
    VMReturn

L_0632:
    FunfestBGMReturn
    // "The movie is about to begin.\nPlease enjoy.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_MovieAboutBeginPlease, 0x8011, 2, 0
    MessageWindowCloseAll
    ActorCommandExec 255, PokestarMovie_Movement_Receptionist_Player_1
    ActorCommandWait
    PlayerGetGPosition 0x8027, 0x8028
    WorkSub 0x8028, 1
    BMCreateHandleByGPosition 0x8025, 1, 0x8027, 0x8028
    BMHndAudioVisualAnimPlay 0x8025, 0
    BMHndAnimWait 0x8025
    ActorCommandExec 255, PokestarMovie_Movement_Receptionist_Player_2
    ActorCommandWait
    FadeOutBlackQ
    FadeWait
    BMReleaseHandle 0x8025
    WatchSlot 0x8023, 0x8026
    GetSlotFlag 0x8023, 0x8010
    VMStackPush 0x8026
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_06B3
    VMCall L_0764

L_06B3:
    VMStackPush EVENT_WORK_POKESTAR_STUDIOS_SPECIAL_DAY_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06E3
    HasAllHitEndings 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06E3
    WorkSetConst EVENT_WORK_POKESTAR_STUDIOS_SPECIAL_DAY_STATE, 1

L_06E3:
    PlayerGetGPosition 0x8027, 0x8028
    BMCreateHandleByGPosition 0x8025, 1, 0x8027, 0x8028
    BMHndAudioVisualAnimPlay 0x8025, 1
    BMHndAnimPause 0x8025
    ActorCommandExec 255, PokestarMovie_Movement_Receptionist_Player_3
    ActorCommandWait
    FadeInBlackQ
    FadeWait
    ActorCommandExec 255, PokestarMovie_Movement_Receptionist_Player_4
    ActorCommandWait
    BMHndAudioVisualAnimPlay 0x8025, 1
    BMHndAnimWait 0x8025
    VMStackPush 0x8026
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_073E
    WorkSetConst 0x8020, 5
    VMJump L_0744

L_073E:
    WorkSetConst 0x8020, 0

L_0744:
    VMReturn
    .balign 4, 0

PokestarMovie_Movement_Receptionist_Player_1:
    Move MOVEMENT_WALK_RIGHT_8F, 6
    Move MOVEMENT_WALK_UP_8F, 2
    MoveEnd

PokestarMovie_Movement_Receptionist_Player_2:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

PokestarMovie_Movement_Receptionist_Player_4:
    Move MOVEMENT_WALK_DOWN_8F, 3
    MoveEnd

L_0764:
    PokestarGetLevel 0x8010
    DebugPrint 0x8010
    VMStackPush 0x8010
    VMStackPush 0
    VMStackCmp CMP_GE
    VMStackPushFlag EVENT_FLAG_POKESTAR_STUDIOS_4_HIDE_AUDIENCE_GROUP_1
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0797
    FlagReset EVENT_FLAG_POKESTAR_STUDIOS_4_HIDE_AUDIENCE_GROUP_1
    ActorAdd 1

L_0797:
    VMStackPush 0x8010
    VMStackPush 1
    VMStackCmp CMP_GE
    VMStackPushFlag EVENT_FLAG_POKESTAR_STUDIOS_4_HIDE_AUDIENCE_GROUP_2
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_07CA
    FlagReset EVENT_FLAG_POKESTAR_STUDIOS_4_HIDE_AUDIENCE_GROUP_2
    ActorAdd 2
    ActorAdd 3
    ActorAdd 4

L_07CA:
    VMStackPush 0x8010
    VMStackPush 2
    VMStackCmp CMP_GE
    VMStackPushFlag EVENT_FLAG_POKESTAR_STUDIOS_4_HIDE_AUDIENCE_GROUP_3
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0801
    FlagReset EVENT_FLAG_POKESTAR_STUDIOS_4_HIDE_AUDIENCE_GROUP_3
    ActorAdd 5
    ActorAdd 10
    ActorAdd 7
    ActorAdd 8

L_0801:
    VMStackPush 0x8010
    VMStackPush 3
    VMStackCmp CMP_GE
    VMStackPushFlag EVENT_FLAG_POKESTAR_STUDIOS_4_HIDE_AUDIENCE_GROUP_4
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0840
    FlagReset EVENT_FLAG_POKESTAR_STUDIOS_4_HIDE_AUDIENCE_GROUP_4
    ActorAdd 9
    ActorAdd 6
    ActorAdd 11
    ActorAdd 12
    ActorAdd 13
    ActorAdd 14

L_0840:
    VMStackPush 0x8010
    VMStackPush 4
    VMStackCmp CMP_GE
    VMStackPushFlag EVENT_FLAG_POKESTAR_STUDIOS_4_HIDE_AUDIENCE_GROUP_5
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0887
    FlagReset EVENT_FLAG_POKESTAR_STUDIOS_4_HIDE_AUDIENCE_GROUP_5
    ActorAdd 15
    ActorAdd 16
    ActorAdd 17
    ActorAdd 18
    ActorAdd 19
    ActorAdd 20
    ActorAdd 21
    ActorAdd 22

L_0887:
    WorkGet EVENT_WORK_LOCAL_02, 0x8023
    WorkSetConst EVENT_WORK_LOCAL_05, 0
    WorkSetConst EVENT_WORK_LOCAL_06, 0
    WorkSetConst EVENT_WORK_LOCAL_07, 0
    WorkSetConst EVENT_WORK_LOCAL_08, 0
    WorkSetConst EVENT_WORK_LOCAL_09, 0
    WorkSetConst EVENT_WORK_LOCAL_0A, 0
    WorkSetConst EVENT_WORK_LOCAL_0B, 0
    WorkSetConst EVENT_WORK_LOCAL_0C, 0
    WorkSetConst EVENT_WORK_LOCAL_0D, 0
    WorkSetConst EVENT_WORK_LOCAL_0E, 0
    WorkSetConst EVENT_WORK_LOCAL_0F, 0
    VMReturn

L_08D1:
    GetSlotFlag 0x8023, 0x8010
    SetSlotFlag 0x8023
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0906
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    WorkGet EVENT_WORK_LOCAL_01, 0x8023
    WorkSetConst EVENT_WORK_LOCAL_03, 1
    VMJump L_090C

L_0906:
    WorkSetConst EVENT_WORK_LOCAL_00, 0

L_090C:
    VMReturn

PokestarMovie_Global_MovieResult:
    ActorsPauseAll
    VMCall L_0922
    WorkSetConst EVENT_WORK_LOCAL_00, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0922:
    ActorNew 15, 31, 0, 251, 345, 0
    SEPlay SEQ_SE_KAIDAN
    SEWait
    ActorCommandExec 251, PokestarMovie_Movement_MovieResult_Npc251_1
    ActorCommandWait
    WordSetPlayerName 0
    // "Well, well!\nIf it isn't [f000]Ā\u0001\u0000, dahling![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_WellWellIfIsnt, 251, 1, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8027, 0x8028
    WorkCmpConst 0x8027, 14
    VMJumpIf CMP_EQ, L_096A
    VMJump L_0984

L_096A:
    ActorCommandExec 251, PokestarMovie_Movement_MovieResult_Npc251_2
    ActorCommandWait
    ActorCommandExec 255, PokestarMovie_Movement_MovieResult_Player_1
    ActorCommandWait
    VMJump L_09D4

L_0984:
    WorkCmpConst 0x8027, 15
    VMJumpIf CMP_EQ, L_0997
    VMJump L_09A7

L_0997:
    ActorCommandExec 251, PokestarMovie_Movement_MovieResult_Npc251_3
    ActorCommandWait
    VMJump L_09D4

L_09A7:
    WorkCmpConst 0x8027, 16
    VMJumpIf CMP_EQ, L_09BA
    VMJump L_09D4

L_09BA:
    ActorCommandExec 251, PokestarMovie_Movement_MovieResult_Npc251_4
    ActorCommandWait
    ActorCommandExec 255, PokestarMovie_Movement_MovieResult_Player_2
    ActorCommandWait
    VMJump L_09D4

L_09D4:
    WordSetPlayerName 0
    GetDownloadedMovieResult EVENT_WORK_LOCAL_01, 0x8010
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_09F0
    VMJump L_0A02

L_09F0:
    // "[f000]Ā\u0001\u0000--this particular effort\nturned out to be...[f000]븁\u0000\n...a spec-tac-ulah hit, dahling![f000]븁\u0000\nKeep it up, and you'll be loved by\nmovie buffs everywhere--and our staff.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_ParticularEffortTurnedOut_2, 251, 2, 0
    VMJump L_0A4C

L_0A02:
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_0A15
    VMJump L_0A27

L_0A15:
    // "[f000]Ā\u0001\u0000--this particular effort\nturned out to be...[f000]븁\u0000\n...a complete flop, dahling.\nBut I thought it was quite a unique[f000]븀\u0000\nlittle film in its own way. I liked it![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_ParticularEffortTurnedOut, 251, 2, 0
    VMJump L_0A4C

L_0A27:
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0A3A
    VMJump L_0A4C

L_0A3A:
    // "[f000]Ā\u0001\u0000, this time your movie\nturned out to...[f000]븁\u0000\n...exceed everyone's expectations!\nEverybody's talking about it, dahling.[f000]븁\u0000\nWith an amazing film like this, movie\nbuffs--and our staff--will definitely[f000]븀\u0000\nnotice you, [f000]Ā\u0001\u0000![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_TimeMovieTurnedOut, 251, 2, 0
    VMJump L_0A4C

L_0A4C:
    GetDownloadedMovieStudioCast EVENT_WORK_LOCAL_01, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0A71
    // "Dahling, [f000]Ā\u0001\u0000, I must tell you...\nYour Pokémon that performed[f000]븀\u0000\nin this movie may be showing more[f000]븀\u0000\nacting chops than before.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_DahlingMustTellPokemon, 251, 2, 0

L_0A71:
    // "Bye for now, [f000]Ā\u0001\u0000! I'm so looking\nforward to your next picture, dahling![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, GlobalPokestarMovie_Text_ByeNowImLooking, 251, 2, 0
    MessageWindowCloseAll
    WorkCmpConst 0x8027, 14
    VMJumpIf CMP_EQ, L_0A9F
    WorkCmpConst 0x8027, 16
    VMJumpIf CMP_EQ, L_0A9F
    VMJump L_0AAD

L_0A9F:
    ActorCommandExec 251, PokestarMovie_Movement_MovieResult_Npc251_5
    VMJump L_0ACE

L_0AAD:
    WorkCmpConst 0x8027, 15
    VMJumpIf CMP_EQ, L_0AC0
    VMJump L_0ACE

L_0AC0:
    ActorCommandExec 251, PokestarMovie_Movement_MovieResult_Npc251_6
    VMJump L_0ACE

L_0ACE:
    ActorCommandWait
    ActorDelete 251
    VMReturn
    .balign 4, 0

PokestarMovie_Movement_MovieResult_Npc251_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

PokestarMovie_Movement_MovieResult_Npc251_2:
    Move MOVEMENT_WALK_UP_8F, 5
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PokestarMovie_Movement_MovieResult_Npc251_3:
    Move MOVEMENT_WALK_UP_8F, 4
    MoveEnd

PokestarMovie_Movement_MovieResult_Npc251_4:
    Move MOVEMENT_WALK_UP_8F, 5
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PokestarMovie_Movement_MovieResult_Player_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PokestarMovie_Movement_MovieResult_Player_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PokestarMovie_Movement_MovieResult_Npc251_5:
    Move MOVEMENT_WALK_UP_8F, 9
    MoveEnd

PokestarMovie_Movement_MovieResult_Npc251_6:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 10
    MoveEnd

PokestarMovie_Global_Monitor:
    ActorsPauseAll
    WorkSetConst 0x8029, 0
    CountMovieFlags 5, 0x8029
    VMStackPush 0x8029
    VMStackPushConst 0
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_0B53
    SEPlay SEQ_SE_MESSAGE
    OpenRecordMonitor 0x8010
    VMJump L_0B5D

L_0B53:
    // "This monitor is currently being tested."
    SystemMessage GlobalPokestarMovie_Text_MonitorCurrentlyBeingTested, 2
    LastKeyWait
    SystemMessageClose

L_0B5D:
    WorkSetConst 0x8029, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PokestarMovie_Movement_ReceptionTour_Npc26_3:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

PokestarMovie_Movement_ReceptionTour_Npc26_11:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

PokestarMovie_Movement_ReceptionTour_Npc26_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

PokestarMovie_Movement_ReceptionTour_Npc26_5:
    Move MOVEMENT_WALK_LEFT_16F, 1
    MoveEnd

PokestarMovie_Movement_ReceptionTour_Npc26_6:
    Move MOVEMENT_WALK_DOWN_16F, 1
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

PokestarMovie_Movement_Receptionist_Player_3:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

PokestarMovie_Movement_ReceptionTour_Npc25:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PokestarMovie_Movement_ReceptionTour_Player_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PokestarMovie_Movement_ReceptionTour_Player_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PokestarMovie_Movement_ReceptionTour_Npc26_4:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_2F, 4
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
