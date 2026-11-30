#include "asm/field_script.inc"
#include "text/script/liberty_garden.h"

    ScriptEntry LibertyGarden_Npc_PilotReturnToCastelia
    ScriptEntry LibertyGarden_Npc_BackpackerM
    ScriptEntry LibertyGarden_Npc_RichHistory
    ScriptEntry LibertyGarden_Npc_Villager
    ScriptEntry LibertyGarden_Npc_VictoryPokemon
    ScriptEntry LibertyGarden_Npc_BackersF
    ScriptEntry LibertyGarden_Npc_Policeman
    ScriptEntry LibertyGarden_Sign_History
    ScriptEntry LibertyGarden_Sign_DockTour
    ScriptEntry LibertyGarden_Sign_Lighthouse
    ScriptEntry LibertyGarden_Event_FadeIn
    ScriptEntry LibertyGarden_Init_VictiniCheck
    ScriptEntry LibertyGarden_Init_JuniperVictiniPokedex
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

LibertyGarden_Init_VictiniCheck:
    VMStackPush EVENT_WORK_LIBERTY_GARDEN_JUNIPER_VICTINI_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_012F
    VMStackPush EVENT_WORK_MISTRALTON_CITY_JUNIPER_SKYLA_POKEDEX_STATE
    VMStackPushConst 1
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_012F
    PokemonPartyGetCount 0x8020, 0

L_007A:
    VMStackPush 0x8020
    VMStackPush 0x8022
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_00BC
    PokemonPartyGetSpecies 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 494
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00AC
    WorkSetConst EVENT_WORK_LOCAL_0A, 1

L_00AC:
    DebugPrint 0x8021
    WorkAdd 0x8022, 1
    VMJump L_007A

L_00BC:
    VMStackPush EVENT_WORK_LOCAL_0A
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00DB
    WorkSetConst EVENT_WORK_LIBERTY_GARDEN_JUNIPER_VICTINI_STATE, 1
    VMJump L_012F

L_00DB:
    PokemonDexIsRegist 1, SPECIES_VICTINI, 0x8023
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0108
    WorkSetConst EVENT_WORK_LIBERTY_GARDEN_JUNIPER_VICTINI_STATE, 1
    WorkSetConst EVENT_WORK_LOCAL_0A, 2
    VMJump L_012F

L_0108:
    PokemonDexIsRegist 0, SPECIES_VICTINI, 0x8023
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_012F
    WorkSetConst EVENT_WORK_LIBERTY_GARDEN_JUNIPER_VICTINI_STATE, 1
    WorkSetConst EVENT_WORK_LOCAL_0A, 3

L_012F:
    VMHalt

LibertyGarden_Init_JuniperVictiniPokedex:
    ActorsPauseAll
    CallPlaceNameDisplay
    VMSleep 70
    ActorNew 308, 747, 2, 251, 105, 0
    ActorWalkRoute 251, 299, 747, 0, 8, 0
    ActorCommandWait
    ActorCommandExec 251, LibertyGarden_Movement_JuniperVictiniPokedex_Npc251_1
    ActorCommandWait
    BGMPlay SEQ_BGM_E_DOCTOR
    ActorCommandExec 251, LibertyGarden_Movement_JuniperVictiniPokedex_Npc251_2
    ActorCommandWait
    WorkCmpConst EVENT_WORK_LOCAL_0A, 1
    VMJumpIf CMP_EQ, L_0182
    VMJump L_0194

L_0182:
    // "Professor Juniper: Oh?\nVictini![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LibertyGarden_Text_ProfessorJuniperOhVictini, 251, 0, 0
    VMJump L_01DE

L_0194:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 2
    VMJumpIf CMP_EQ, L_01A7
    VMJump L_01B9

L_01A7:
    // "Professor Juniper: Oh?\nYour Pokédex...[f000]븁\u0000\nYou've caught Victini![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LibertyGarden_Text_ProfessorJuniperOhPokedex, 251, 0, 0
    VMJump L_01DE

L_01B9:
    WorkCmpConst EVENT_WORK_LOCAL_0A, 3
    VMJumpIf CMP_EQ, L_01CC
    VMJump L_01DE

L_01CC:
    // "Professor Juniper: Oh?\nYour Pokédex...[f000]븁\u0000\nYou've seen Victini![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LibertyGarden_Text_ProfessorJuniperOhPokedex_2, 251, 0, 0
    VMJump L_01DE

L_01DE:
    MessageWindowCloseAll
    ActorCommandExec 251, LibertyGarden_Movement_JuniperVictiniPokedex_Npc251_3
    ActorCommandWait
    VMSleep 30
    // "In the Unova Pokédex, Victini was\nassigned a special number: zero.[f000]븁\u0000\nI've heard the special number was\nassigned in the hope that Victini's power[f000]븀\u0000\nto bring victory would be shared with the[f000]븀\u0000\nTrainer who travels with this Pokédex...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LibertyGarden_Text_UnovaPokedexVictiniAssigned, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 251, LibertyGarden_Movement_JuniperVictiniPokedex_Npc251_4
    ActorCommandWait
    // "How do you relate to Pokémon?[f000]븁\u0000\nAs you fill your Pokédex,\nyou'll find your own answer.[f000]븁\u0000\nThat's what I'm hoping for.\nSee you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LibertyGarden_Text_HowRelatePokemonFill, 251, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 251, 298, 762, 0, 8, 1
    VMSleep 20
    ActorCommandExec 255, LibertyGarden_Movement_JuniperVictiniPokedex_Player
    ActorCommandWait
    BGMChangeMap
    ActorDelete 251
    WorkSetConst EVENT_WORK_LIBERTY_GARDEN_JUNIPER_VICTINI_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

LibertyGarden_Movement_JuniperVictiniPokedex_Npc251_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 2
    MoveEnd

LibertyGarden_Event_FadeIn:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    VMStackPush EVENT_WORK_LIBERTY_GARDEN_JUNIPER_VICTINI_STATE
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_026B
    CallPlaceNameDisplay

L_026B:
    ActorCommandExec 255, LibertyGarden_Movement_FadeIn_Player
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LibertyGarden_Npc_PilotReturnToCastelia:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Do you want to go back to Castelia City?"
    ParentActorMessage MSGFILE_SCRIPT, LibertyGarden_Text_WantGoBackCastelia, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02E6
    // "We are just about to leave, so please\nget on board and wait a moment.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, LibertyGarden_Text_WeJustAboutLeave, 0, 0
    ActorMessageClose
    ActorCommandExec 0, LibertyGarden_Movement_JuniperVictiniPokedex_Npc251_4
    VMSleep 8
    ActorCommandExec 255, LibertyGarden_Movement_JuniperVictiniPokedex_Npc251_4
    ActorCommandWait
    RTReserveScript SCRIPT_ID(CasteliaCity8_Event_ShowPlaceName)
    FadeOutBlackQ
    FadeWait
    SEPlay SEQ_SE_VDEMO_02
    MapChangeRail ZONE_CASTELIA_CITY_8, 0, 2, 11, 3
    SEWait
    VMJump L_02F4

L_02E6:
    // "Just come talk to me when you want\nto return to Castelia City!"
    ParentActorMessage MSGFILE_SCRIPT, LibertyGarden_Text_JustComeTalkWhen, 0, 0
    LastKeyWait
    ActorMessageClose

L_02F4:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LibertyGarden_Npc_BackpackerM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Somehow, coming here gives me power!"
    ParentActorMessage MSGFILE_SCRIPT, LibertyGarden_Text_SomehowComingHereGives, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LibertyGarden_Npc_RichHistory:
    ActorsPauseAll
    WorkSetConst 0x8024, 0
    TrainerCardGetSex 0x8024
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_034F
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Have you heard about this?[f000]븁\u0000\nA rich person was protecting\na Pokémon from bad people here!"
    ParentActorMessage MSGFILE_SCRIPT, LibertyGarden_Text_HaveHeardAboutRich, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0363

L_034F:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Have you heard about this?[f000]븁\u0000\nA rich person was protecting\na Pokémon from bad people here!"
    ParentActorMessage MSGFILE_SCRIPT, LibertyGarden_Text_HaveHeardAboutRich_2, 0, 0
    LastKeyWait
    ActorMessageClose

L_0363:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LibertyGarden_Npc_Villager:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I wonder how the Pokémon felt\nwhile it was in that room...[f000]븀\u0000\nIt must have been lonely for a long time."
    ParentActorMessage MSGFILE_SCRIPT, LibertyGarden_Text_WonderHowPokemonFelt, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LibertyGarden_Npc_VictoryPokemon:
    ActorsPauseAll
    PokemonPartyGetCount 0x8020, 0

L_038D:
    VMStackPush 0x8020
    VMStackPush 0x8022
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_03CF
    PokemonPartyGetSpecies 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 494
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03BF
    WorkSetConst EVENT_WORK_LOCAL_0F, 1

L_03BF:
    DebugPrint 0x8021
    WorkAdd 0x8022, 1
    VMJump L_038D

L_03CF:
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03FC
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Th...that... Your Pokémon...\nIs that the Victory Pokémon, Victini?![f000]븁\u0000\nIs it true?\nHave you just kept winning and winning[f000]븀\u0000\nwith Victini's help?[f000]븁\u0000\nI wish I had your luck..."
    ParentActorMessage MSGFILE_SCRIPT, LibertyGarden_Text_ThPokemonVictoryPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0410

L_03FC:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Victory Pokémon, Victini...[f000]븁\u0000\nThey say it can give its Trainer\nincredible power.[f000]븁\u0000\nI wonder who has access\nto that power now..."
    ParentActorMessage MSGFILE_SCRIPT, LibertyGarden_Text_VictoryPokemonVictiniThey, 0, 0
    LastKeyWait
    ActorMessageClose

L_0410:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LibertyGarden_Npc_BackersF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Pokémon follow their Trainers'\norders without question.[f000]븁\u0000\nAnd yet, some people try\nto make Pokémon do bad things!"
    ParentActorMessage MSGFILE_SCRIPT, LibertyGarden_Text_PokemonFollowTheirTrainers, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LibertyGarden_Npc_Policeman:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Nowadays, there aren't as many tourists\nvisiting here. It's boring...[f000]븁\u0000\nBut if the alternative is guys like\nTeam Plasma, I'm OK with being bored!"
    ParentActorMessage MSGFILE_SCRIPT, LibertyGarden_Text_NowadaysThereArentMany, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LibertyGarden_Sign_History:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Two hundred years ago, an ultra-rich\nfamily bought this island.\nThey named it Liberty Garden.\n\nIt's a place where people and Pokémon\ncan live freely."
    MessagePlaceSign LibertyGarden_Text_TwoHundredYearsAgo, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LibertyGarden_Sign_DockTour:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Dock 2\nTo board the tour boat, go to Dock 1."
    MessagePlaceSign LibertyGarden_Text_Dock2BoardTour, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LibertyGarden_Sign_Lighthouse:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "This lighthouse shines with the light\nof freedom.[f000]븁\u0000\nOnly authorized personnel may enter."
    MessagePlaceSign LibertyGarden_Text_LighthouseShinesLightFreedom, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

LibertyGarden_Movement_FadeIn_Player:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

LibertyGarden_Movement_JuniperVictiniPokedex_Npc251_3:
    Move MOVEMENT_WALK_RIGHT_16F, 1
    MoveEnd

LibertyGarden_Movement_JuniperVictiniPokedex_Npc251_4:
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
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

LibertyGarden_Movement_JuniperVictiniPokedex_Player:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    FieldGetContinueFlag 1
    PokemonPartyGetSpecies 0, 35
    VMNop2
    PokemonPartyGetSpecies 0, 48
    VMNop2
    PokemonPartyGetSpecies 0, 49
    VMNop2
    PokemonPartyGetSpecies 0, 50
    VMNop2
    PokemonPartyGetSpecies 0, 51
    VMNop2
    PokemonPartyGetSpecies 0, 49
    VMHalt
    .byte 0xfe
    .balign 4, 0

LibertyGarden_Movement_JuniperVictiniPokedex_Npc251_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_SET_ANIM10, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd
