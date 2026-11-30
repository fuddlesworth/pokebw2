#include "asm/field_script.inc"
#include "text/script/mistralton_city.h"

    ScriptEntry MistraltonCity_Sign_Town
    ScriptEntry MistraltonCity_Sign_CargoService
    ScriptEntry MistraltonCity_Sign_Gym
    ScriptEntry MistraltonCity_Npc_DuckletTreasure
    ScriptEntry MistraltonCity_Trigger_JuniperSkylaPokedex
    ScriptEntry MistraltonCity_Init_SkylaJuniperMeeting
    ScriptEntry MistraltonCity_Init_Setup
    ScriptEntry MistraltonCity_Init_PlaceNpcs
    ScriptEntry MistraltonCity_Npc_GoToUndella
    ScriptEntry MistraltonCity_Event_ArriveFromUndella
    ScriptEntry MistraltonCity_Npc_SchoolKidM
    ScriptEntry MistraltonCity_Npc_Lass
    ScriptEntry MistraltonCity_Npc_Pilot
    ScriptEntry MistraltonCity_Npc_PokemonRanger
    ScriptEntry MistraltonCity_Npc_Worker
    ScriptEntry MistraltonCity_Npc_PlasmaWitness
    ScriptEntry MistraltonCity_Npc_GreenhouseWorker
    ScriptEntry MistraltonCity_Npc_FunfestMission
    ScriptEntry MistraltonCity_Npc_JoinAvenueTalk
    ScriptEntry MistraltonCity_Init_GoToUndella
    ScriptEntry MistraltonCity_Init_Type3
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

MistraltonCity_Init_Type3:
    VMCall L_0167
    VMHalt

MistraltonCity_Init_Setup:
    MemoryLinkCheckFlag 13, EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_MISTRALTON_CITY_ARRIVED_FROM_UNDELLA
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LENTIMAS_TOWN_JUNIPER_BIANCA_TALK_STATE
    VMStackPushConst 1
    VMStackCmp CMP_GE
    VMStackPushFlag EVENT_FLAG_0x01f0
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00C9
    FlagReset EVENT_FLAG_MISTRALTON_CITY_HIDE_SKYLA_GO_TO_UNDELLA
    ObjInitNPCGPosition 3, 1, 78, 0, 269

L_00C9:
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_MISTRALTON_CITY_ARRIVED_FROM_UNDELLA
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LENTIMAS_TOWN_JUNIPER_BIANCA_TALK_STATE
    VMStackPushConst 1
    VMStackCmp CMP_GE
    VMStackPushFlag EVENT_FLAG_0x01f0
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0116
    WorkSetConst EVENT_WORK_MISTRALTON_CITY_GO_TO_UNDELLA_STATE, 1
    FlagSet EVENT_FLAG_MISTRALTON_CITY_HIDE_SKYLA_GO_TO_UNDELLA

L_0116:
    VMCall L_0122
    FlagReset EVENT_FLAG_0x01f0
    VMHalt

L_0122:
    MemoryLinkCheckFlag 13, EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_MISTRALTON_CITY_ARRIVED_FROM_UNDELLA
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LENTIMAS_TOWN_JUNIPER_BIANCA_TALK_STATE
    VMStackPushConst 1
    VMStackCmp CMP_GE
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0165
    WorkSetConst EVENT_WORK_MISTRALTON_CITY_GO_TO_UNDELLA_STATE, 0
    FlagSet EVENT_FLAG_MISTRALTON_CITY_HIDE_SKYLA_GO_TO_UNDELLA

L_0165:
    VMReturn

L_0167:
    MemoryLinkCheckFlag 13, EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_MISTRALTON_CITY_ARRIVED_FROM_UNDELLA
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LENTIMAS_TOWN_JUNIPER_BIANCA_TALK_STATE
    VMStackPushConst 1
    VMStackCmp CMP_GE
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_01C1
    VMStackPushFlag EVENT_FLAG_MISTRALTON_CITY_HIDE_SKYLA_GO_TO_UNDELLA
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01B7
    ActorDelete 3

L_01B7:
    WorkSetConst EVENT_WORK_MISTRALTON_CITY_GO_TO_UNDELLA_STATE, 0
    FlagSet EVENT_FLAG_MISTRALTON_CITY_HIDE_SKYLA_GO_TO_UNDELLA

L_01C1:
    VMReturn

MistraltonCity_Init_PlaceNpcs:
    VMHalt

MistraltonCity_Sign_Town:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Mistralton City\nStrewn with Windblown Leaves"
    MessagePlaceSign MistraltonCity_Text_MistraltonCityStrewnWindblown, 1
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity_Sign_CargoService:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Mistralton Cargo Service\nOur slogan is “Quick and Safe!\""
    MessagePlaceSign MistraltonCity_Text_MistraltonCargoServiceOur, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity_Sign_Gym:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Mistralton City Pokémon Gym\nLeader: Skyla[f000]븀\u0000\nThe Highflying Girl"
    MessagePlaceSign MistraltonCity_Text_MistraltonCityPokemonGym, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity_Npc_DuckletTreasure:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    FlagReset EVENT_FLAG_MISTRALTON_CITY_HIDE_PASSERBYS
    ActorAdd 1
    ActorAdd 2
    ActorAdd 8
    ActorDelete 0
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 367
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_AddItemBroadcast)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_MISTRALTON_CITY_HIDE_DUCKLET_TREASURE_NPC
    FlagSet EVENT_FLAG_MISTRALTON_CITY_RECEIVED_DUCKLET_TREASURE
    // "Oh! You found our treasure![f000]븁\u0000"
    ScreamMessage MistraltonCity_Text_OhFoundOurTreasure, 1
    MessageWindowCloseAll
    ActorCommandExec 255, MistraltonCity_Movement_DuckletTreasure_Player_1
    ActorCommandWait
    ActorCommandExec 255, MistraltonCity_Movement_DuckletTreasure_Player_2
    ActorCommandExec 1, MistraltonCity_Movement_DuckletTreasure_Youngster_1
    ActorCommandExec 2, MistraltonCity_Movement_DuckletTreasure_Lass_1
    ActorCommandExec 8, MistraltonCity_Movement_DuckletTreasure_Npc8_1
    ActorCommandWait
    // "Found it![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_Found, 2, 6, 0
    MessageWindowCloseAll
    VMSleep 32
    // "Just kidding![f000]븁\u0000\nOur Ducklett already knows Aerial Ace.\nSo we'll give you this TM![f000]븁\u0000"
    // "Just kidding![f000]븁\u0000\nOur Ducklett already knows Aerial Ace.\nSo we'll give you this TM![f000]븁\u0000"
    ActorMessageGendered 1024, MistraltonCity_Text_JustKiddingOurDucklett, MistraltonCity_Text_JustKiddingOurDucklett_2, 1, 1, 0
    MessageWindowCloseAll
    // "Aerial Ace always hits its target!\nI hope it comes in handy![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_AerialAceAlwaysHits, 2, 6, 0
    MessageWindowCloseAll
    PVPlay 580, 0
    // "Kwa!"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_Kwa, 8, 1, 0
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    VMSleep 8
    // "See you! Bye-bye![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_SeeByeBye, 1, 5, 0
    MessageWindowCloseAll
    ActorCommandExec 1, MistraltonCity_Movement_DuckletTreasure_Youngster_2
    ActorCommandExec 2, MistraltonCity_Movement_DuckletTreasure_Lass_2
    ActorCommandExec 8, MistraltonCity_Movement_DuckletTreasure_Npc8_2
    ActorCommandWait
    ActorDelete 1
    ActorDelete 2
    ActorDelete 8
    FlagSet EVENT_FLAG_MISTRALTON_CITY_HIDE_PASSERBYS
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity_Trigger_JuniperSkylaPokedex:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_MISTRALTON_CITY_JUNIPER_SKYLA_POKEDEX_STATE, 1
    PlayerGetGPosition 0x8021, 0x8022
    ActorWalkRoute 4, 0x8021, 297, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 4, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_1
    ActorCommandWait
    BGMPlay SEQ_BGM_E_DOCTOR
    PlayerGetGPosition 0x8021, 0x8022
    WorkSub 0x8022, 1
    ActorWalkRoute 4, 0x8021, 0x8022, 1, 8, 0
    ActorCommandWait
    WordSetPlayerName 0
    // "Hi there, [f000]Ā\u0001\u0000![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_HiThere, 4, 0, 0
    // "It's nice to finally be able\nto talk to you in person![f000]븁\u0000\nI'm Professor Juniper![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_ItsNiceFinallyAble, 4, 0, 0
    // "You accepted the Pokédex and\ncame all the way out here with[f000]븀\u0000\nyour partners...[f000]븁\u0000\nHere, I'll evaluate your progress\nfor you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_AcceptedPokedexCameAll, 4, 0, 0
    WordSetPlayerName 0
    WorkSetConst 0x8023, 0
    PokemonDexGetCount 0, 0x8023
    WordSetNumber 1, 0x8023, 3
    // "So, [f000]Ā\u0001\u0000, you've seen\n[f000]Ȃ\u0001\u0001 Pokémon up to this point![f000]븁\u0000\nI see! Thank you!\nThis is a token of my gratitude.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_YouveSeenPokemonUp, 4, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 1
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "Juniper: This Master Ball is the most\npowerful kind of Poké Ball.[f000]븁\u0000\nIt can catch any Pokémon without fail.[f000]븁\u0000\nJourneys are about meeting Pokémon.\nDon't let a chance get away![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_JuniperMasterBallMost, 4, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 4, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_2
    ActorCommandWait
    // "Still, I'm amazed how much Pokémon\ndistribution changes in two years.[f000]븁\u0000\nThat means my research will never end.\nStill, you could say that's what[f000]븀\u0000\nmakes it fun...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_StillImAmazedHow, 4, 0, 0
    MessageWindowCloseAll
    VMSleep 30
    // "???: Professor Juniperrrrr![f000]븁\u0000"
    InfoMessage MistraltonCity_Text_ProfessorJuniperrrrr, 1
    MessageWindowCloseAll
    ActorCommandExec 255, MistraltonCity_Movement_JuniperSkylaPokedex_Player
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 100
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 301
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0471
    ActorWalkRoute 3, 101, 300, 1, 8, 0
    VMSleep 80
    ActorCommandExec 4, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_3
    ActorCommandExec 255, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_3
    ActorCommandWait
    ActorCommandExec 3, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_2
    VMSleep 8
    ActorCommandExec 4, MistraltonCity_Movement_DuckletTreasure_Player_2
    ActorCommandExec 255, MistraltonCity_Movement_DuckletTreasure_Player_2
    ActorCommandWait
    VMJump L_04BF

L_0471:
    WorkSub 0x8022, 1
    WorkSub 0x8021, 1
    ActorWalkRoute 3, 0x8021, 0x8022, 1, 8, 0
    VMSleep 80
    ActorCommandExec 4, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_3
    ActorCommandExec 255, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_3
    ActorCommandWait
    ActorCommandExec 3, MistraltonCity_Movement_DuckletTreasure_Player_2
    VMSleep 8
    ActorCommandExec 4, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_2
    ActorCommandExec 255, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_2
    ActorCommandWait

L_04BF:
    // "Professor Juniper: Why, if it isn't Skyla![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_ProfessorJuniperWhyIf, 4, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 4, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_4
    VMSleep 8
    ActorCommandExec 255, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_3
    ActorCommandWait
    // "This is Skyla.\nShe's Mistralton City's Gym Leader.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_SkylaShesMistraltonCitys, 4, 0, 0
    MessageWindowCloseAll
    // "Skyla: Why are you surprised, Professor?[f000]븁\u0000\nYou did ask for a lift in my plane to\ncross Twist Mountain, since you can't[f000]븀\u0000\nreach Opelucid City by foot.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_SkylaWhySurprisedProfessor, 3, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8021
    VMStackPushConst 100
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 301
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_053C
    ActorCommandExec 4, MistraltonCity_Movement_DuckletTreasure_Player_2
    VMSleep 8
    ActorCommandExec 255, MistraltonCity_Movement_DuckletTreasure_Player_2
    VMJump L_0550

L_053C:
    ActorCommandExec 4, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_2
    VMSleep 8
    ActorCommandExec 255, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_2

L_0550:
    ActorCommandWait
    WordSetPlayerName 0
    // "Professor Juniper: Aha ha! You're right.\nBut I have a quick favor to ask first.[f000]븁\u0000\nI want a look at Celestial Tower.\nDo you mind waiting till I'm through?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_ProfessorJuniperAhaHa, 4, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 4, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_4
    VMSleep 8
    ActorCommandExec 255, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_3
    ActorCommandWait
    // "See you, [f000]Ā\u0001\u0000![f000]븁\u0000\nBe sure to always get along\nwith all kinds of Pokémon![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_SeeSureAlwaysGet, 4, 0, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    ActorWalkRoute 4, 109, 297, 1, 8, 1
    VMSleep 16
    ActorCommandExec 3, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_3
    ActorCommandWait
    ActorDelete 4
    BGMChangeMap
    // "Skyla: Honestly! I can't tell if she's\njust laid back or if she's not paying[f000]븀\u0000\nattention to anything outside her head.[f000]븁\u0000\nThe apple sure doesn't\nfall far from the tree.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_SkylaHonestlyCantTell, 3, 0, 0
    MessageWindowCloseAll
    VMSleep 15
    PlayerGetGPosition 0x8021, 0x8022
    WorkSub 0x8022, 1
    ActorWalkRoute 3, 0x8021, 0x8022, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 3, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_4
    ActorCommandWait
    // "What's next?\nAre you coming to my Gym to challenge me?[f000]븁\u0000\nOr are you going to follow the professor\nto Celestial Tower and do some training?[f000]븁\u0000\nAs long as I get to battle with a strong\nTrainer, I'm fine either way![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_WhatsNextComingGym, 3, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 3, 90, 297, 1, 8, 1
    ActorCommandWait
    ActorDelete 3
    FlagSet EVENT_FLAG_MISTRALTON_CITY_HIDE_SKYLA_GO_TO_UNDELLA
    FlagSet EVENT_FLAG_MISTRALTON_CITY_HIDE_JUNIPER_PASSERBY
    HollowRivalSetValue 0, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity_Init_SkylaJuniperMeeting:
    ActorsPauseAll
    ActorWalkRoute 255, 78, 271, 1, 8, 1
    ActorCommandWait
    FlagReset EVENT_FLAG_MISTRALTON_CITY_HIDE_SKYLA_GO_TO_UNDELLA
    FlagReset EVENT_FLAG_MISTRALTON_CITY_HIDE_JUNIPER_PASSERBY
    ActorAdd 3
    ActorAdd 4
    SEPlay SEQ_SE_KAIDAN
    ActorSetGPosition 3, 78, 0, 268, 1
    SEWait
    ActorSetGPosition 4, 84, 0, 279, 0
    VMSleep 15
    ActorWalkRoute 3, 78, 270, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 255, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_3
    ActorCommandWait
    // "Skyla: Time for a quick hop in my plane![f000]븁\u0000\nHey, where did Professor Juniper get to?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_SkylaTimeQuickHop, 3, 0, 0
    MessageWindowCloseAll
    VMStackPush EVENT_WORK_MISTRALTON_CITY_JUNIPER_SKYLA_POKEDEX_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_071F
    ActorCommandExec 4, MistraltonCity_Movement_SkylaJuniperMeeting_Npc4_1
    ActorCommandWait
    ActorCommandExec 3, MistraltonCity_Movement_DuckletTreasure_Player_2
    ActorCommandExec 255, MistraltonCity_Movement_DuckletTreasure_Player_2
    ActorCommandWait
    WordSetPlayerName 0
    // "Professor Juniper: Hi there![f000]븁\u0000\nI hope we can get some good\nresearch done on the other side[f000]븀\u0000\nof the mountain as well.[f000]븁\u0000\nThat's right! I want you to\ntake this flight, too![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_ProfessorJuniperHiThere, 4, 0, 0
    // "There's someone I want you to\nmeet in Opelucid City,[f000]븀\u0000\nbut we can't get through[f000]븀\u0000\nTwist Mountain right now.[f000]븁\u0000\nWe'll just make a quick flight\nover to Lentimas Town![f000]븁\u0000\nI'll be waiting for you in\nMistralton Cargo Service![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_TheresSomeoneWantMeet, 4, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 4, MistraltonCity_Movement_SkylaJuniperMeeting_Npc4_2
    ActorCommandWait
    // "Skyla: Hey! Professor! Wait up![f000]븁\u0000\nHonestly... She just does\neverything at her own pace![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_SkylaHeyProfessorWait, 3, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 3, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_4
    ActorCommandExec 255, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_3
    ActorCommandWait
    // "OK! You come, too![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_OkComeToo, 3, 0, 0
    MessageWindowCloseAll
    FlagReset EVENT_FLAG_MISTRALTON_CITY_3_HIDE_SKYLA
    FlagReset EVENT_FLAG_MISTRALTON_CITY_3_HIDE_JUNIPER
    FlagSet EVENT_FLAG_CELESTIAL_TOWER_2_HIDE_JUNIPER
    VMJump L_0731

L_071F:
    // "I wonder if she's still doing research\nin Celestial Tower?[f000]븁\u0000\nMmm... Could I ask you\nto go get the professor?[f000]븁\u0000\nI've got to finish flight preparations\nat Mistralton Cargo Service![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_WonderIfShesStill, 3, 0, 0
    MessageWindowCloseAll
    FlagReset EVENT_FLAG_MISTRALTON_CITY_3_HIDE_SKYLA

L_0731:
    ActorCommandExec 3, MistraltonCity_Movement_SkylaJuniperMeeting_Npc3
    VMSleep 16
    ActorCommandExec 255, MistraltonCity_Movement_DuckletTreasure_Player_2
    ActorCommandWait
    ActorDelete 3
    ActorDelete 4
    FlagSet EVENT_FLAG_MISTRALTON_CITY_HIDE_SKYLA_GO_TO_UNDELLA
    FlagSet EVENT_FLAG_MISTRALTON_CITY_HIDE_JUNIPER_PASSERBY
    FlagSet EVENT_FLAG_MISTRALTON_CITY_GYM_HIDE_SKYLA
    WorkSetConst EVENT_WORK_MISTRALTON_CITY_SKYLA_JUNIPER_MEETING_STATE, 2
    WorkAdd EVENT_WORK_MISTRALTON_CITY_JUNIPER_SKYLA_POKEDEX_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity_Npc_GoToUndella:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hey, what's up?[f000]븁\u0000\nI know! Since you're here,\nI'll tell you a little secret![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_HeyWhatsUpKnow, 0, 0
    MessageWindowCloseAll
    FadeOutBlack
    RTReserveScript SCRIPT_ID(UndellaTown5_Event_ElesaSkylaScene)
    FadeWait
    MapChangeCore ZONE_UNDELLA_TOWN_5, 6, 0, 5, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity_Init_GoToUndella:
    ActorsPauseAll
    FlagReset EVENT_FLAG_MISTRALTON_CITY_HIDE_SKYLA_GO_TO_UNDELLA
    ActorWalkRoute 255, 78, 271, 0, 8, 1
    ActorCommandWait
    ActorAdd 3
    SEPlay SEQ_SE_KAIDAN
    ActorSetGPosition 3, 78, 0, 268, 1
    SEWait
    ActorCommandExec 255, MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_3
    ActorCommandWait
    ActorWalkRoute 3, 78, 269, 4, 8, 1
    ActorCommandWait
    // "Hey, what's up?[f000]븁\u0000\nI know! Since you're here,\nI'll tell you a little secret![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_HeyWhatsUpKnow, 3, 0, 0
    MessageWindowCloseAll
    FadeOutBlack
    RTReserveScript SCRIPT_ID(UndellaTown5_Event_ElesaSkylaScene)
    FadeWait
    MapChangeCore ZONE_UNDELLA_TOWN_5, 6, 0, 5, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity_Event_ArriveFromUndella:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    // "Please keep this a secret from Elesa, OK?"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_PleaseKeepSecretFrom, 3, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 3, MistraltonCity_Movement_ArriveFromUndella_Npc3
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 3
    SEWait
    WorkSetConst EVENT_WORK_MISTRALTON_CITY_ARRIVED_FROM_UNDELLA, 1
    WorkSetConst EVENT_WORK_MISTRALTON_CITY_GO_TO_UNDELLA_STATE, 2
    FlagSet EVENT_FLAG_MISTRALTON_CITY_HIDE_SKYLA_GO_TO_UNDELLA
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity_Npc_SchoolKidM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "We've arranged it so Mistralton's planes\nare now available for passenger service.[f000]븁\u0000\nIt's not like everyone's Pokémon\ncan use Fly!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_WeveArrangedMistraltonsPlanes, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity_Npc_Pilot:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Fly is an amazing move![f000]븁\u0000\nEven a teeny-weeny Pokémon\ncan carry a person easily!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_FlyAmazingMoveEven, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity_Npc_Lass:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "That Skyla...\nShe's even surpassed her grandpa,[f000]븀\u0000\nwho was a legendary pilot!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_SkylaShesEvenSurpassed, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity_Npc_PokemonRanger:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Mistralton City used to be a\ndesolate patch of land...[f000]븁\u0000\nThis place was built through the\ncooperation of people and Pokémon."
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_MistraltonCityUsedDesolate, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity_Npc_Worker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Planes need a runway to fly,\nbut Pokémon don't need a thing![f000]븁\u0000\nBut planes can carry a lot more\ncargo than Pokémon can."
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_PlanesNeedRunwayFly, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity_Npc_PlasmaWitness:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma went after certain\nPokémon, like Purrloin![f000]븁\u0000\nMany people had their Pokémon stolen.\nThat's just unforgivable!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_TeamPlasmaWentAfter, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity_Npc_GreenhouseWorker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If you want to eat delicious vegetables,\nthe ones grown in the wild are the best.[f000]븁\u0000\nSometimes they are eaten by Pokémon...\nAh, I mean we can give them to Pokémon."
    // "Vegetables grown efficiently\nin a greenhouse are the best.[f000]븁\u0000\nTheir nutrients all go into forming\na very delicious vegetable!"
    ActorMessageVersioned 1024, MistraltonCity_Text_IfWantEatDelicious, MistraltonCity_Text_VegetablesGrownEfficientlyGreenhouse, 15, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

MistraltonCity_Movement_ArriveFromUndella_Npc3:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

MistraltonCity_Movement_JuniperSkylaPokedex_Player:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

MistraltonCity_Movement_SkylaJuniperMeeting_Npc4_1:
    Move MOVEMENT_WALK_UP_8F, 9
    Move MOVEMENT_WALK_LEFT_8F, 4
    MoveEnd

MistraltonCity_Movement_SkylaJuniperMeeting_Npc4_2:
    Move MOVEMENT_WALK_RIGHT_8F, 4
    Move MOVEMENT_WALK_DOWN_8F, 9
    MoveEnd

MistraltonCity_Movement_SkylaJuniperMeeting_Npc3:
    Move MOVEMENT_WALK_RIGHT_8F, 5
    Move MOVEMENT_WALK_DOWN_8F, 8
    MoveEnd

MistraltonCity_Movement_DuckletTreasure_Youngster_1:
    Move MOVEMENT_WALK_LEFT_4F, 7
    MoveEnd

MistraltonCity_Movement_DuckletTreasure_Lass_1:
    Move MOVEMENT_WALK_LEFT_8F, 7
    MoveEnd

MistraltonCity_Movement_DuckletTreasure_Npc8_1:
    Move MOVEMENT_WALK_LEFT_8F, 7
    MoveEnd

MistraltonCity_Movement_DuckletTreasure_Youngster_2:
    Move MOVEMENT_WALK_RIGHT_8F, 7
    MoveEnd

MistraltonCity_Movement_DuckletTreasure_Lass_2:
    Move MOVEMENT_WALK_RIGHT_8F, 7
    MoveEnd

MistraltonCity_Movement_DuckletTreasure_Npc8_2:
    Move MOVEMENT_WALK_DOWN_3F, 7
    MoveEnd

MistraltonCity_Movement_DuckletTreasure_Player_2:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_STAY_WALK_LEFT_16F, 1
    MoveEnd

MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_3:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

MistraltonCity_Movement_JuniperSkylaPokedex_Npc4_4:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

MistraltonCity_Movement_DuckletTreasure_Player_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

MistraltonCity_Npc_FunfestMission:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_FUNFEST_MISSION_MISTRALTON_CITY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0A36
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Know what?\nMy Pokémon loves Berries![f000]븁\u0000\nThat's why I'm wandering all over,\nlooking for Berries![f000]븁\u0000\nI dream about a wonderful city somewhere\nthat is overflowing with Berries...[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_KnowWhatPokemonLoves, 0, 0
    MessageWindowCloseAll
    WordSetFunfestMission 0, 20, 0
    SEPlay SEQ_SE_FLD_133
    // "The Funfest Mission\n“[f000]ŀ\u0001\u0000\"[f000]븀\u0000\nhas been added to the Entralink."
    SystemMessage MistraltonCity_Text_FunfestMissionHasBeen, 0
    SEWait
    MessageWaitAdvance
    MessageWindowCloseAll
    // "My Pokémon's favorite\nBerry is the Leppa Berry![f000]븁\u0000\nIt restores PP!\nIsn't it a useful Berry?"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_PokemonsFavoriteBerryLeppa, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_FUNFEST_MISSION_MISTRALTON_CITY
    VMJump L_0A4A

L_0A36:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My Pokémon's favorite\nBerry is the Leppa Berry![f000]븁\u0000\nIt restores PP!\nIsn't it a useful Berry?"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_PokemonsFavoriteBerryLeppa, 0, 0
    LastKeyWait
    ActorMessageClose

L_0A4A:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity_Npc_JoinAvenueTalk:
    ActorsPauseAll
    WordSetLoadJoinAvenueName 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Do you know the big street\ncalled [f000]Ĺ\u0001\u0000?[f000]븁\u0000\nThere are a lot of unique shops there!\nIt's so cool!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity_Text_KnowBigStreetCalled, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
