#include "asm/field_script.inc"
#include "text/script/pokestar_studios.h"

// Script plugin 10, from the zones that use this file

    ScriptEntry PokestarStudios_Init_ResetFlag
    ScriptEntry PokestarStudios_Init_SetPosition
    ScriptEntry PokestarStudios_Init_WelcomeScene
    ScriptEntry PokestarStudios_Init_SpecialDayScene
    ScriptEntry PokestarStudios_Npc_ArtistWhy
    ScriptEntry PokestarStudios_Npc_ArtistMovie
    ScriptEntry PokestarStudios_Npc_PokemonCry
    ScriptEntry PokestarStudios_Npc_AssistantDirector
    ScriptEntry PokestarStudios_Npc_MovieProps
    ScriptEntry PokestarStudios_Npc_PokefanMDirector
    ScriptEntry PokestarStudios_Npc_PokefanMPosters
    ScriptEntry PokestarStudios_Npc_ActorA
    ScriptEntry PokestarStudios_Npc_ActorRehearsing
    ScriptEntry PokestarStudios_Npc_ActorDressingRoom
    ScriptEntry PokestarStudios_Npc_Couple
    ScriptEntry PokestarStudios_Npc_Harlequin
    ScriptEntry PokestarStudios_Npc_Dreamer
    ScriptEntry PokestarStudios_Npc_Biker
    ScriptEntry PokestarStudios_Npc_TwinsA
    ScriptEntry PokestarStudios_Npc_TwinsB
    ScriptEntry PokestarStudios_Npc_PokefanF
    ScriptEntry PokestarStudios_Npc_PokefanMSpecial
    ScriptEntry PokestarStudios_Npc_Model358
    ScriptEntry PokestarStudios_Npc_GuardCaptain
    ScriptEntry PokestarStudios_Npc_NurseryAide
    ScriptEntry PokestarStudios_Npc_ActorItalian
    ScriptEntry PokestarStudios_Npc_PreschoolerSpanish
    ScriptEntry PokestarStudios_Npc_Manager
    ScriptEntry PokestarStudios_Npc_ActorGerman
    ScriptEntry PokestarStudios_Npc_FanGirl
    ScriptEntry PokestarStudios_Npc_ManagerAsk
    ScriptEntry PokestarStudios_Npc_AceTrainerMSpanish
    ScriptEntry PokestarStudios_Init_FilmingStudio
    ScriptEntry PokestarStudios_Bg_SoundStage
    ScriptEntry PokestarStudios_Bg_FakeBuilding
    ScriptEntry PokestarStudios_Bg_MovieProps
    ScriptEntry PokestarStudios_Bg_RoyalUnovaModel
    ScriptEntry PokestarStudios_Bg_MovieSet
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

PokestarStudios_Init_ResetFlag:
    VMStackPush EVENT_WORK_POKESTAR_STUDIOS_SPECIAL_DAY_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C7
    FlagReset EVENT_FLAG_POKESTAR_STUDIOS_HIDE_SPECIAL_DAY_VISITORS
    FlagReset EVENT_FLAG_POKESTAR_STUDIOS_HIDE_BRONZE_STATUE

L_00C7:
    PokestarGetLevel EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00E8
    FlagReset EVENT_FLAG_POKESTAR_STUDIOS_HIDE_GUARD_CAPTAIN_NURSERY_AIDE_ACTOR
    VMJump L_0151

L_00E8:
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0109
    FlagReset EVENT_FLAG_POKESTAR_STUDIOS_HIDE_GUARD_CAPTAIN_NURSERY_AIDE_ACTOR
    FlagReset EVENT_FLAG_POKESTAR_STUDIOS_HIDE_PRESCHOOLER_MANAGER_ACTOR
    VMJump L_0151

L_0109:
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_012E
    FlagReset EVENT_FLAG_POKESTAR_STUDIOS_HIDE_GUARD_CAPTAIN_NURSERY_AIDE_ACTOR
    FlagReset EVENT_FLAG_POKESTAR_STUDIOS_HIDE_PRESCHOOLER_MANAGER_ACTOR
    FlagReset EVENT_FLAG_POKESTAR_STUDIOS_HIDE_FAN_GIRL
    VMJump L_0151

L_012E:
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0151
    FlagReset EVENT_FLAG_POKESTAR_STUDIOS_HIDE_GUARD_CAPTAIN_NURSERY_AIDE_ACTOR
    FlagReset EVENT_FLAG_POKESTAR_STUDIOS_HIDE_PRESCHOOLER_MANAGER_ACTOR
    FlagReset EVENT_FLAG_POKESTAR_STUDIOS_HIDE_FAN_GIRL
    FlagReset EVENT_FLAG_POKESTAR_STUDIOS_HIDE_MANAGER_ASK_AND_ACE_TRAINER

L_0151:
    VMHalt

PokestarStudios_Init_SetPosition:
    VMStackPush EVENT_WORK_POKESTAR_STUDIOS_WELCOME_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0184
    ActorSetGPosition 0, 32, 0, 56, 2
    ActorSetGPosition 26, 30, 0, 56, 3
    VMJump L_01A3

L_0184:
    VMStackPush EVENT_WORK_POKESTAR_STUDIOS_WELCOME_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01A3
    ActorSetGPosition 0, 45, 0, 19, 1

L_01A3:
    VMStackPush EVENT_WORK_POKESTAR_STUDIOS_SPECIAL_DAY_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0200
    ActorSetGPosition 0, 45, 2, 21, 0
    ActorSetGPosition 26, 31, 2, 9, 0
    ActorDelete 17
    VMStackPushFlag EVENT_FLAG_POKESTAR_STUDIOS_HIDE_FAN_GIRL
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01E9
    ActorDelete 35

L_01E9:
    VMStackPushFlag EVENT_FLAG_POKESTAR_STUDIOS_HIDE_MANAGER_ASK_AND_ACE_TRAINER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0200
    ActorDelete 36

L_0200:
    VMHalt

PokestarStudios_Init_WelcomeScene:
    ActorsPauseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x1f8000, 0, 0x398000, 30
    EvCameraWait
    // "Hm... I see...\nThat kid sounds promising...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_HmSeeKidSounds, 26, 0, 0
    MessageWindowCloseAll
    // "Indeed... And that kid should\nbe here any moment![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_IndeedKidShouldHere, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, PokestarStudios_Movement_WelcomeScene_Npc0_1
    ActorCommandWait
    ActorCommandExec 0, PokestarStudios_Movement_WelcomeScene_Npc0_2
    ActorCommandWait
    // "Oh!\nAnd look who should appear![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_OhLookWhoShould, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 26, PokestarStudios_Movement_WelcomeScene_Npc0_1
    ActorWalkRoute 255, 31, 58, 1, 8, 0
    ActorCommandWait
    WordSetPlayerName 0
    // "Welcome...to Pokéstar Studios![f000]븁\u0000\nHey, [f000]Ā\u0001\u0000!\nWe've been waiting for you![f000]븁\u0000\nThis is our boss,\nMr. Stu Deeoh![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_WelcomePokestarStudiosHey, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, PokestarStudios_Movement_WelcomeScene_Npc0_3
    ActorCommandWait
    ActorCommandExec 26, PokestarStudios_Movement_WelcomeScene_Npc26_1
    ActorCommandWait
    ActorCommandExec 26, PokestarStudios_Movement_WelcomeScene_Npc0_1
    ActorCommandWait
    // "Bonsoir! Hello!\nI'm Stu Deeoh! Charmed, I'm sure![f000]븁\u0000\nSo you must be [f000]Ā\u0001\u0000.\nWe were just talking about you![f000]븁\u0000\nI'd like to explain Pokéstar Studios,\nbut I need a little time to prepare![f000]븁\u0000\nI'm so sorry, dahling,\ncould you wait an eensy moment?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_BonsoirHelloImStu, 26, 3, 0
    MessageWindowCloseAll
    ActorCommandExec 0, PokestarStudios_Movement_WelcomeScene_Npc0_4
    ActorCommandWait
    // "In the meantime, I'll show you around\nPokéstar Studios![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_MeantimeIllShowAround, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 26, PokestarStudios_Movement_WelcomeScene_Npc26_2
    VMSleep 8
    ActorCommandExec 0, PokestarStudios_Movement_WelcomeScene_Npc0_5
    ActorCommandWait
    // "Oh, that would be maaarvelous![f000]븁\u0000\nMovies! They're amazing![f000]븁\u0000\nPokéstar Studios inspires and\nmoves people all over the world![f000]븀\u0000\nYou can make sure [f000]Ā\u0001\u0000[f000]븀\u0000\nexperiences its many charms![f000]븁\u0000\nWell then, I absolutely must\nbe off and start my preparations![f000]븀\u0000\nI'll see you in a minute!"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_OhWouldMaaarvelousMovies, 26, 3, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorWalkRoute 26, 31, 45, 0, 4, 1
    VMSleep 12
    ActorCommandExec 0, PokestarStudios_Movement_WelcomeScene_Npc0_6
    ActorCommandWait
    ActorDelete 26
    ActorCommandExec 0, PokestarStudios_Movement_WelcomeScene_Npc0_7
    ActorCommandWait
    ActorCommandExec 0, PokestarStudios_Movement_WelcomeScene_Npc0_1
    ActorCommandWait
    // "That's my boss for you!\nWhat graceful footwork![f000]븁\u0000\nWell then, [f000]Ā\u0001\u0000,\ncome with me![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_ThatsBossWhatGraceful, 0, 0, 0
    MessageWindowCloseAll
    EvCameraMoveToDefault 15
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    ActorCommandExec 0, PokestarStudios_Movement_WelcomeScene_Npc0_4
    ActorCommandWait
    ActorCommandExec 0, PokestarStudios_Movement_WelcomeScene_Npc0_1
    ActorCommandWait
    ActorWalkRoute 0, 31, 32, 0, 8, 0
    VMSleep 4
    ActorWalkRoute 255, 31, 33, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 0, PokestarStudios_Movement_WelcomeScene_Npc0_1
    ActorCommandWait
    // "First, let me tell you briefly\nwhat Pokéstar Studios is all about![f000]븁\u0000\nPokéstar Studios was built for making\nfilms--it's a movie metropolis![f000]븁\u0000\nMany films are made and released\nright here![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_FirstLetTellBriefly, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, PokestarStudios_Movement_WelcomeScene_Npc0_8
    VMSleep 4
    ActorCommandExec 255, PokestarStudios_Movement_WelcomeScene_Player_1
    ActorCommandWait
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 5848, 0, 0xed000, 0x2d8000, 0x3b01f, 0x138000, 40
    EvCameraWait
    // "This is the theater![f000]븁\u0000\nOf course, this is where\nthe films are shown.[f000]븀\u0000\nMovie fans from all over[f000]븀\u0000\nalso gather here![f000]븁\u0000\nHow about we have a look inside?[f000]븁\u0000"
    InfoMessage PokestarStudios_Text_TheaterCourseWhereFilms, 2
    InfoMessageClose
    EvCameraMoveToDefault 40
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    ActorWalkRoute 0, 45, 20, 0, 8, 1
    ActorCommandWait
    ActorCommandExec 0, PokestarStudios_Movement_WelcomeScene_Npc0_1
    ActorCommandWait
    ActorCommandExec 0, PokestarStudios_Movement_WelcomeScene_Npc0_9
    VMSleep 4
    ActorCommandExec 255, PokestarStudios_Movement_WelcomeScene_Player_2
    ActorCommandWait
    WorkSetConst EVENT_WORK_POKESTAR_STUDIOS_WELCOME_STATE, 2
    MapChangeWarp ZONE_POKESTAR_STUDIOS_4, 15, 31, 0
    RTReserveScript SCRIPT_ID(PokestarMovie_Global_ReceptionTour)
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Init_FilmingStudio:
    ActorsPauseAll
    FadeInBlack
    ActorCommandExec 0, PokestarStudios_Movement_FilmingStudio_Npc0_1
    VMSleep 4
    ActorCommandExec 255, PokestarStudios_Movement_FilmingStudio_Player_1
    FadeWait
    ActorCommandWait
    ActorCommandExec 0, PokestarStudios_Movement_FilmingStudio_Npc0_2
    VMSleep 8
    ActorCommandExec 255, PokestarStudios_Movement_FilmingStudio_Player_2
    ActorCommandWait
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 5592, 0, 0x105000, 0x148000, 0x3000f, 0x118000, 40
    EvCameraWait
    // "This is the filming studio![f000]븁\u0000\nThis is where Pokéstar Studios\nmovies are born![f000]븁\u0000\nWell now, come inside!\nMr. Deeoh should be waiting![f000]븁\u0000"
    InfoMessage PokestarStudios_Text_FilmingStudioWherePokestar, 2
    InfoMessageClose
    EvCameraMoveToDefault 40
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    ActorCommandExec 0, PokestarStudios_Movement_FilmingStudio_Npc0_3
    ActorCommandWait
    ActorCommandExec 0, PokestarStudios_Movement_FilmingStudio_Npc0_4
    VMSleep 4
    ActorCommandExec 255, PokestarStudios_Movement_FilmingStudio_Player_3
    ActorCommandWait
    FlagSet EVENT_FLAG_0x0988
    RTReserveScript SCRIPT_ID(PokestarStudios_Global_BrycenArrives)
    MapChangeWarp ZONE_POKESTAR_STUDIOS_3, 14, 21, 0
    WorkSetConst EVENT_WORK_POKESTAR_STUDIOS_WELCOME_STATE, 3
    WorkSetConst EVENT_WORK_VIRBANK_CITY_STORY_STATE, 4
    FlagReset EVENT_FLAG_VIRBANK_CITY_HIDE_ROXIE_HELP_SCENE_NPCS
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 18
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 18
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 18
    MoveEnd

PokestarStudios_Movement_WelcomeScene_Player_1:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 4
    Move MOVEMENT_WALK_UP_8F, 5
    Move MOVEMENT_WALK_RIGHT_8F, 10
    Move MOVEMENT_WALK_UP_8F, 6
    MoveEnd

PokestarStudios_Movement_WelcomeScene_Player_2:
    Move MOVEMENT_WALK_UP_8F, 3
    MoveEnd

PokestarStudios_Movement_WelcomeScene_Npc0_8:
    Move MOVEMENT_WALK_RIGHT_8F, 4
    Move MOVEMENT_WALK_UP_8F, 5
    Move MOVEMENT_WALK_RIGHT_8F, 10
    Move MOVEMENT_WALK_UP_8F, 6
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PokestarStudios_Movement_WelcomeScene_Npc0_9:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

PokestarStudios_Movement_FilmingStudio_Player_1:
    Move MOVEMENT_WALK_DOWN_8F, 9
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PokestarStudios_Movement_FilmingStudio_Player_2:
    Move MOVEMENT_WALK_LEFT_8F, 10
    Move MOVEMENT_WALK_UP_8F, 3
    Move MOVEMENT_WALK_LEFT_8F, 15
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PokestarStudios_Movement_WelcomeScene_Npc0_3:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

PokestarStudios_Movement_FilmingStudio_Npc0_1:
    Move MOVEMENT_WALK_DOWN_8F, 8
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PokestarStudios_Movement_FilmingStudio_Npc0_2:
    Move MOVEMENT_WALK_LEFT_8F, 9
    Move MOVEMENT_WALK_UP_8F, 3
    Move MOVEMENT_WALK_LEFT_8F, 16
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PokestarStudios_Movement_FilmingStudio_Player_3:
    Move MOVEMENT_WALK_UP_8F, 3
    MoveEnd

PokestarStudios_Movement_FilmingStudio_Npc0_3:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PokestarStudios_Movement_FilmingStudio_Npc0_4:
    Move MOVEMENT_WALK_UP_8F, 3
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PokestarStudios_Init_SpecialDayScene:
    ActorsPauseAll
    ActorCommandExec 0, PokestarStudios_Movement_WelcomeScene_Npc0_2
    ActorCommandWait
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    PlayerGetGPosition 0x8023, 0x8024
    WorkAdd 0x8024, 1
    ActorWalkRoute 0, 0x8023, 0x8024, 0, 8, 0
    ActorCommandWait
    WordSetPlayerName 0
    // "Hey! [f000]Ā\u0001\u0000!\nToday, Pokéstar Studios is having[f000]븀\u0000\na special ceremony![f000]븁\u0000\nMr. Stu Deeoh is waiting!\nCome with me, won't you?!"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_HeyTodayPokestarStudios, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorWalkRoute 0, 43, 27, 4, 8, 1
    VMSleep 4
    ActorWalkRoute 255, 44, 27, 4, 8, 1
    ActorCommandWait
    ActorCommandExec 255, PokestarStudios_Movement_WelcomeScene_Npc0_1
    ActorCommandExec 0, PokestarStudios_Movement_WelcomeScene_Npc0_1
    ActorCommandExec 20, PokestarStudios_Movement_SpecialDayScene_Npc20
    ActorCommandWait
    // "[f000]Ā\u0001\u0000, congratulations![f000]븁\u0000\nToday is a special day for you\nand for Pokéstar Studios![f000]븁\u0000\nI treasure the time I've\nspent acting with you!"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_CongratulationsTodaySpecialDay, 20, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, PokestarStudios_Movement_SpecialDayScene_Npc0_1
    VMSleep 4
    ActorCommandExec 255, PokestarStudios_Movement_SpecialDayScene_Npc0_1
    VMSleep 8
    ActorCommandExec 20, PokestarStudios_Movement_WelcomeScene_Npc0_5
    ActorCommandWait
    ActorCommandExec 21, PokestarStudios_Movement_SpecialDayScene_Npc20
    ActorCommandWait
    // "Hey, [f000]Ā\u0001\u0000![f000]븁\u0000\nI'm honored to have\nbeen in a movie with you![f000]븁\u0000\nMe? You don't remember me?[f000]븁\u0000\nYou can't be serious!\nI was the UFO!"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_HeyImHonoredHave, 21, 2, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, PokestarStudios_Movement_SpecialDayScene_Npc0_2
    VMSleep 4
    ActorCommandExec 255, PokestarStudios_Movement_SpecialDayScene_Npc0_2
    VMSleep 8
    ActorCommandExec 21, PokestarStudios_Movement_WelcomeScene_Npc0_5
    ActorCommandWait
    ActorCommandExec 25, PokestarStudios_Movement_SpecialDayScene_BackpackerM_1
    ActorCommandWait
    ActorCommandExec 25, PokestarStudios_Movement_SpecialDayScene_BackpackerM_2
    ActorCommandWait
    // "If it isn't [f000]Ā\u0001\u0000!\nYou're too much! I'm so moved![f000]븀\u0000\nCongratulations and everything![f000]븁\u0000\nI-I'm so glad I was your\nfan, [f000]Ā\u0001\u0000!"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_IfIsntYoureToo, 25, 2, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, PokestarStudios_Movement_SpecialDayScene_Npc0_3
    VMSleep 2
    ActorCommandExec 255, PokestarStudios_Movement_SpecialDayScene_Player
    ActorCommandWait
    // "Acting with you...[f000]븁\u0000\nIt was pretty fun and a\ngood experience.[f000]븁\u0000\nComing clear out here\nwas worth it."
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_ActingPrettyFunGood, 24, 2, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, PokestarStudios_Movement_SpecialDayScene_Npc0_4
    VMSleep 2
    ActorCommandExec 255, PokestarStudios_Movement_SpecialDayScene_Npc0_4
    ActorCommandWait
    // "I'm proud that I was\nable to make movies with you![f000]븁\u0000\nCongratulations, [f000]Ā\u0001\u0000!"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_ImProudAbleMake, 23, 2, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, PokestarStudios_Movement_SpecialDayScene_Npc0_5
    VMSleep 2
    ActorCommandExec 255, PokestarStudios_Movement_SpecialDayScene_Npc0_5
    ActorCommandWait
    ActorCommandExec 22, PokestarStudios_Movement_WelcomeScene_Npc0_7
    ActorCommandWait
    // "How great, [f000]Ā\u0001\u0000![f000]븁\u0000\nNow listen!\nI was the director of your debut![f000]븁\u0000\nSo I'm almost like your parent!\nDon't forget to be grateful!"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_HowGreatNowListen, 22, 2, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, PokestarStudios_Movement_SpecialDayScene_Npc0_6
    VMSleep 4
    ActorCommandExec 255, PokestarStudios_Movement_SpecialDayScene_Npc0_6
    VMSleep 4
    ActorCommandExec 22, PokestarStudios_Movement_SpecialDayScene_Gentleman
    ActorCommandWait
    // "Hey, boss!\nWe're here!"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_HeyBossWereHere, 0, 2, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, PokestarStudios_Movement_SpecialDayScene_Npc0_7
    VMSleep 8
    ActorCommandExec 255, PokestarStudios_Movement_SpecialDayScene_BackpackerM_1
    ActorCommandWait
    VMSleep 30
    ActorCommandExec 27, PokestarStudios_Movement_WelcomeScene_Npc0_1
    VMSleep 15
    ActorCommandExec 26, PokestarStudios_Movement_WelcomeScene_Npc0_1
    ActorCommandWait
    // "Hm...[f000]븁\u0000\n[f000]Ā\u0001\u0000,\ntoday's a day to be remembered.[f000]븁\u0000\nWhen I built this place,\nI made a wish and a promise.[f000]븁\u0000\nFor the day Pokéstar Studios\nwould grow until it was a temple[f000]븀\u0000\nof entertainment that would[f000]븀\u0000\namaze the whole world...[f000]븁\u0000\nAnd for the day that Pokéstar Studios\ncreated a new star worthy of it...[f000]븁\u0000\nI wouldn't build anything\non this platform.[f000]븁\u0000\nBut look...[f000]븁\u0000\nThere's a bronze statue here now.\nIn other words, my wish has come true,[f000]븀\u0000\nand I fulfilled my promise.[f000]븁\u0000\nThat's right, [f000]Ā\u0001\u0000...\nIt's all thanks to you!"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_HmTodaysDayRemembered, 26, 2, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    // "Your acting excites the staff\nand the other actors...[f000]븁\u0000\nYour acting charms audiences...[f000]븁\u0000\nYou're amazing...[f000]븁\u0000\nBetter said...[f000]븁\u0000\nYou're the best..."
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_ActingExcitesStaffOther, 27, 2, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 26, PokestarStudios_Movement_WelcomeScene_Npc0_4
    ActorCommandWait
    // "[f000]Ā\u0001\u0000![f000]븁\u0000\nYou are the true star\nof Pokéstar Studios![f000]븁\u0000\nYou're the shooting star across\nthe night sky that is the silver screen!"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_TrueStarPokestarStudios, 26, 2, 0
    MEPlay SEQ_ME_POKEWOOD
    MEWait
    MessageWaitAdvance
    // "So that's why we got this\nsmall gift for you."
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_ThatsWhyWeGot, 26, 2, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, PokestarStudios_Movement_WelcomeScene_Npc26_1
    VMSleep 8
    ActorCommandExec 255, PokestarStudios_Movement_WelcomeScene_Npc0_5
    ActorCommandWait
    // "Yessir, boss![f000]븁\u0000\nOK! [f000]Ā\u0001\u0000!\nCome this way!"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_YessirBossOkCome, 0, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    RTReserveScript SCRIPT_ID(PokestarStudios5_Event_FirstClassDressingRoom)
    MapChangeWarp ZONE_POKESTAR_STUDIOS_5, 11, 16, 3
    FlagSet EVENT_FLAG_POKESTAR_STUDIOS_SEEN_SPECIAL_DAY_SCENE
    FlagSet EVENT_FLAG_POKESTAR_STUDIOS_HIDE_SPECIAL_DAY_VISITORS
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 6
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 7
    MoveEnd

PokestarStudios_Movement_SpecialDayScene_Npc0_1:
    Move MOVEMENT_WALK_LEFT_8F, 4
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

PokestarStudios_Movement_SpecialDayScene_Npc0_2:
    Move MOVEMENT_WALK_LEFT_8F, 4
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

PokestarStudios_Movement_SpecialDayScene_Npc0_3:
    Move MOVEMENT_WALK_UP_8F, 3
    Move MOVEMENT_WALK_LEFT_8F, 4
    Move MOVEMENT_WALK_UP_8F, 5
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

PokestarStudios_Movement_SpecialDayScene_Player:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 3
    Move MOVEMENT_WALK_LEFT_8F, 4
    Move MOVEMENT_WALK_UP_8F, 4
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

PokestarStudios_Movement_SpecialDayScene_Npc0_4:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

PokestarStudios_Movement_SpecialDayScene_Npc0_5:
    Move MOVEMENT_WALK_UP_8F, 3
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

PokestarStudios_Movement_SpecialDayScene_Gentleman:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PokestarStudios_Movement_SpecialDayScene_Npc0_6:
    Move MOVEMENT_WALK_UP_8F, 2
    MoveEnd

PokestarStudios_Movement_SpecialDayScene_Npc0_7:
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PokestarStudios_Npc_ArtistWhy:
    ActorsPauseAll
    WordSetPlayerName 0
    PokestarGetLevel EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 3
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0954
    WorkSetConst 0x8025, 0
    Random 0x8025, 4
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8026, 12
    WorkAdd 0x8026, 0x8025
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ParentActorMessage MSGFILE_SCRIPT, 0x8026, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0968

L_0954:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Why, if it isn't [f000]Ā\u0001\u0000!\nI thought you were my AD![f000]븁\u0000\nA star as big as you\ncan be in one of my films![f000]븁\u0000\nWould you replace that Lillipup\nand play the Pokémon's part?"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_WhyIfIsntThought, 0, 0
    LastKeyWait
    ActorMessageClose

L_0968:
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8025, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_ArtistMovie:
    ActorsPauseAll
    WordSetPlayerName 0
    PokestarGetLevel EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 3
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_09AE
    SEPlay SEQ_SE_MESSAGE
    // "Well now...[f000]븁\u0000\nI'd like to see a love story\njust like ours!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_WellNowIdLike, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_09C0

L_09AE:
    SEPlay SEQ_SE_MESSAGE
    // "Hm... What movie to see...[f000]븁\u0000\n[f000]Ā\u0001\u0000 is the one who\nalways acts really well, right?"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_HmWhatMovieSee, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_09C0:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 506, 0
    // "Bwoo! Bowoof!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_BwooBowoof, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_AssistantDirector:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm a rookie assistant director.[f000]븁\u0000\nI love movies, but\nI'm not good at making them yet.[f000]븁\u0000\nThe director is really strict,\nand he's always getting mad at me.[f000]븁\u0000\nBut...[f000]븁\u0000\nWorking for him is teaching me a lot."
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_ImRookieAssistantDirector, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_MovieProps:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Special sets and movie props\nare stored inside![f000]븁\u0000\nBefore VFX became so advanced,\nwe actually had to make a lot of things!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_SpecialSetsMovieProps, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_PokefanMDirector:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Man... That director's\ngoing off again...[f000]븁\u0000\nHis films may be pretty good,\nbut there's a fine line between[f000]븀\u0000\ngenius and insanity..."
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_ManDirectorsGoingOff, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_PokefanMPosters:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Just looking at the posters is exciting!\nWhich movie should I watch today?"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_JustLookingPostersExciting, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_ActorA:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You're a Pokéstar Studios\nactor as well, right?[f000]븁\u0000\nA single line from an actor\ncan change an entire film![f000]븁\u0000\nMovie shoots are full of\npossibilities at Pokéstar Studios!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_YourePokestarStudiosActor, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_ActorRehearsing:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm rehearsing right now.[f000]븁\u0000\nIn order to make a good film,\ndoing a lot of work before the shoot[f000]븀\u0000\nis really important!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_ImRehearsingRightNow, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_ActorDressingRoom:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "There's a dressing room\ninside this trailer.[f000]븁\u0000\nInside they're doing costume fitting,\nmakeup, and script checks![f000]븁\u0000\nI just finished changing!\nI'm going to give it my best today, too!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_TheresDressingRoomInside, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_Couple:
    ActorsPauseAll
    WordSetPlayerName 0
    PokestarGetLevel EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 3
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0AE2
    SEPlay SEQ_SE_MESSAGE
    // "Hey, darling!\nWhat are we going to watch today?"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_HeyDarlingWhatWe, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0AF4

L_0AE2:
    SEPlay SEQ_SE_MESSAGE
    // "C'mon, darling!\nLet's watch one of [f000]Ā\u0001\u0000's[f000]븀\u0000\nmovies today!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_CmonDarlingLetsWatch, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0AF4:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_Harlequin:
    ActorsPauseAll
    WordSetPlayerName 0
    PokestarGetLevel EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 2
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0B30
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hello there! How about a portrait of one\nof Pokéstar Studios' famous stars?[f000]븁\u0000\nRight now...[f000]븁\u0000\nBrycen's is a hot ticket\nwith women and kids.[f000]븁\u0000\nSabrina's is extremely popular with guys![f000]븁\u0000\nHuh? I'm afraid we don't carry one\nof [f000]Ā\u0001\u0000."
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_HelloThereHowAbout, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0B71

L_0B30:
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 4
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0B5D
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Good day! How about a portrait of one of\nPokéstar Studios' famous stars?[f000]븁\u0000\nRight now...[f000]븁\u0000\nBrycen's is very popular with\nwomen and kids.[f000]븁\u0000\nSabrina's is extremely popular with guys![f000]븁\u0000\nHuh? We've started stocking portraits\nof [f000]Ā\u0001\u0000 recently, but the sales[f000]븀\u0000\nare nothing to write home about."
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_GoodDayHowAbout, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0B71

L_0B5D:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hello there! How about a portrait of one\nof Pokéstar Studios' famous stars?[f000]븁\u0000\nRight now, the most popular is...[f000]븁\u0000\n[f000]Ā\u0001\u0000. There's no doubt about it!\nHey, has anyone ever mentioned[f000]븀\u0000\nyou look kinda like [f000]Ā\u0001\u0000?[f000]븁\u0000\nI'm really jealous!\nI wish I resembled a star like that."
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_HelloThereHowAbout_2, 0, 0
    LastKeyWait
    ActorMessageClose

L_0B71:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_Dreamer:
    ActorsPauseAll
    WordSetPlayerName 0
    PokestarGetLevel EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 3
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0BAD
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Someday, I'm going to be in pictures,\nbecome a famous actor,[f000]븀\u0000\nand buy a mansion![f000]븁\u0000\nA really big mansion! A huge one!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_SomedayImGoingPictures, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0BC1

L_0BAD:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh! It's the star who was in the movie\nI just watched--[f000]Ā\u0001\u0000![f000]븁\u0000\n[f000]Ā\u0001\u0000, you're a star,\nso you're living in a mansion, right?[f000]븀\u0000\nA really big one? A huge one?"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_OhItsStarWho, 0, 0
    LastKeyWait
    ActorMessageClose

L_0BC1:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_Biker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I hear Pokéstar Studios\nmakes horror films as well.[f000]븁\u0000\nMan, who even watches kids'\nstuff like that anyway?!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_HearPokestarStudiosMakes, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_TwinsA:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hey, I know him![f000]븁\u0000\nHe was the guy yelling “Mama!\"\nduring the movie with ghosts!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_HeyKnowHimHe, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_TwinsB:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When I look at this from here,\nI feel like I've become a monster![f000]븁\u0000\nRoar![f000]븁\u0000\nHa ha ha..."
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_WhenLookFromHere, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_PokefanF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Brilliant actors come to Pokéstar Studios\nfrom all over the world to make movies![f000]븁\u0000\nThat's why the titles of movies are\nin so many different languages!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_BrilliantActorsComePokestar, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_PokefanMSpecial:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Not just anybody can take part\nin filming at Pokéstar Studios.[f000]븁\u0000\nOnly Trainers approved by the owner\ncan participate."
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_NotJustAnybodyCan, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_Model358:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorCommandExec 18, PokestarStudios_Movement_Model358_Npc18
    ActorCommandWait
    // "Good grief...\nI've been waiting for three hours...[f000]븁\u0000\nHow long does it take\nto put on makeup anyway?"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_GoodGriefIveBeen, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_GuardCaptain:
    ActorsPauseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The captain of the illustrious guard\nprotecting the star Sabrina is me![f000]븁\u0000\nI rushed here when I heard she had\nmade a shocking debut as an actress.[f000]븁\u0000\nBut recently, I've been interested\nin a star named [f000]Ā\u0001\u0000!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_CaptainIllustriousGuardProtecting, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_NurseryAide:
    ActorsPauseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Recently, films starring\n[f000]Ā\u0001\u0000 are getting a lot of buzz.[f000]븁\u0000\n...Wait? [f000]Ā\u0001\u0000?\nI wish I had something for you to sign!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_RecentlyFilmsStarringGetting, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_ActorItalian:
    ActorsPauseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Ciao! Come va?\nAre you used to Pokéstar Studios yet?[f000]븁\u0000\nThe staff here is very international!\nIt's very exciting, isn't it?[f000]븁\u0000\nSee you during a shoot someday!\nBuona giornata!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_CiaoComeVaUsed, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_PreschoolerSpanish:
    ActorsPauseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "¡Todos me consideran\nuna niña prodigio de la actuación! ¡Por no[f000]븀\u0000\nhablar de que soy una auténtica estrella![f000]븁\u0000\n¡Mi popularidad y mi destreza como actriz\nestán a años luz de ti, principiante!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_TodosConsideranUnaNi, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_Manager:
    ActorsPauseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Excuse me, I'm her manager.[f000]븁\u0000\nWhat she just said is,[f000]븁\u0000\n“People know me as a\nbrilliant child actress![f000]븀\u0000\nNot to mention I’m a top star![f000]븀\u0000\nMy popularity and acting skills[f000]븀\u0000\nare way beyond yours, rookie!\""
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_ExcuseImHerManager, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_ActorGerman:
    ActorsPauseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Guten Tag![f000]븁\u0000\nSince you've come to Pokéstar Studios,\nwe suit actors have been busy.[f000]븁\u0000\nBis bald!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_GutenTagSinceYouve, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_FanGirl:
    ActorsPauseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hey! It's [f000]Ā\u0001\u0000!\nC'mon, give me an autograph!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_HeyItsCmonGive, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_ManagerAsk:
    ActorsPauseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Why, [f000]Ā\u0001\u0000...[f000]븁\u0000\nLet me ask you dis... When will you do me\nda honor of being in one of my films?"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_WhyLetAskDis, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Npc_AceTrainerMSpanish:
    ActorsPauseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "¡Hola! ¿Qué tal?\nYou've become so famous![f000]븁\u0000\nEven me, the top star in my country,\ncan't compete with you in Unova!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios_Text_HolaQueTalYouve, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Bg_SoundStage:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Pokéstar Studios Sound Stage\nNo public access!"
    InfoMessage PokestarStudios_Text_PokestarStudiosSoundStage, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Bg_FakeBuilding:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "This fake building is so\ndetailed it looks real."
    InfoMessage PokestarStudios_Text_FakeBuildingDetailedLooks, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Bg_MovieProps:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's filled with movie props\nfor shooting films."
    InfoMessage PokestarStudios_Text_ItsFilledMovieProps, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Bg_RoyalUnovaModel:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "This detailed model of the Royal Unova\nis a set for a movie."
    InfoMessage PokestarStudios_Text_DetailedModelRoyalUnova, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios_Bg_MovieSet:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a set for a movie.[f000]븁\u0000\nIt's a model of the Skyarrow Bridge\ndone to 1/144 scale."
    InfoMessage PokestarStudios_Text_ItsSetMovieIts, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PokestarStudios_Movement_WelcomeScene_Npc0_4:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

PokestarStudios_Movement_SpecialDayScene_BackpackerM_1:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

PokestarStudios_Movement_WelcomeScene_Npc26_1:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

PokestarStudios_Movement_WelcomeScene_Npc0_7:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_16F, 1
    MoveEnd

PokestarStudios_Movement_SpecialDayScene_Npc20:
    Move MOVEMENT_WALK_UP_16F, 1
    MoveEnd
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

PokestarStudios_Movement_WelcomeScene_Npc0_6:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PokestarStudios_Movement_WelcomeScene_Npc0_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PokestarStudios_Movement_WelcomeScene_Npc0_5:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PokestarStudios_Movement_WelcomeScene_Npc26_2:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PokestarStudios_Movement_Model358_Npc18:
    Move MOVEMENT_STAY_WALK_UP_4F, 4
    MoveEnd

PokestarStudios_Movement_SpecialDayScene_BackpackerM_2:
    Move MOVEMENT_STAY_JUMP_LEFT_8F, 2
    MoveEnd

PokestarStudios_Movement_WelcomeScene_Npc0_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
