#include "asm/field_script.inc"
#include "text/script/castelia_city.h"

    ScriptEntry CasteliaCity_Sign_CasteliaCityCentral
    ScriptEntry CasteliaCity_Event_SignCasteliaCity
    ScriptEntry CasteliaCity_Sign_StreetOcean
    ScriptEntry CasteliaCity_Sign_ModeStreetOcean
    ScriptEntry CasteliaCity_Sign_NarrowStreetOcean
    ScriptEntry CasteliaCity_Sign_PokemonGym
    ScriptEntry CasteliaCity_Sign_AnalyticsHq
    ScriptEntry CasteliaCity_Sign_BattleCompany
    ScriptEntry CasteliaCity_Trigger_IrisHurry
    ScriptEntry CasteliaCity_Npc_ClerkFLiveAmongPeople
    ScriptEntry CasteliaCity_Npc_ClerkFWonderAboutCastelia
    ScriptEntry CasteliaCity_Npc_ClerkFWonderful
    ScriptEntry CasteliaCity_Npc_ClerkFBattleCompany
    ScriptEntry CasteliaCity_Npc_ClerkFSeasonTrends
    ScriptEntry CasteliaCity_Npc_ClerkMSleep
    ScriptEntry CasteliaCity_Npc_ClerkMBattling
    ScriptEntry CasteliaCity_Npc_ClerkMFaces
    ScriptEntry CasteliaCity_Npc_ClerkMRest
    ScriptEntry CasteliaCity_Npc_ClerkMChangeMoves
    ScriptEntry CasteliaCity_Init_WelcomeToCastelia
    ScriptEntry CasteliaCity_Npc_HarlequinHunt
    ScriptEntry CasteliaCity_Trigger_IrisCall
    ScriptEntry CasteliaCity_Init_Load
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0

CasteliaCity_Init_Load:
    VMHalt

CasteliaCity_Trigger_IrisCall:
    ActorsPauseAll
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    ActorGetRailPosition 255, 0x8021, 0x8022, 0x8023
    VMStackPush 0x8023
    VMStackPushConst 11
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_00A1
    ActorCommandExec 0, CasteliaCity_Movement_IrisCall_Npc0_1
    ActorCommandWait

L_00A1:
    // "Iris: Hey, c'mon![f000]븁\u0000\nThumb Pier is past here![f000]븁\u0000\nIf you mention a suspicious\nplace in Castelia City, the[f000]븀\u0000\nonly places that come to mind[f000]븀\u0000\nare Narrow Street and here![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_IrisHeyCmonThumb, 0, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8023
    VMStackPushConst 11
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_00D4
    DebugPrint 300
    ActorCommandExec 0, CasteliaCity_Movement_IrisCall_Npc0_2
    VMJump L_00DC

L_00D4:
    ActorCommandExec 0, CasteliaCity_Movement_IrisCall_Npc0_3

L_00DC:
    ActorCommandWait
    WorkSetConst EVENT_WORK_CASTELIA_CITY_IRIS_HURRY_STATE, 2
    FlagSet EVENT_FLAG_CASTELIA_CITY_HIDE_IRIS_PASSERBY
    FlagReset EVENT_FLAG_CASTELIA_CITY_HIDE_IRIS_CALL_ACTOR
    ActorAdd 12
    ActorDelete 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8021, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Movement_IrisCall_Npc0_2:
    Move MOVEMENT_WALK_RIGHT_8F, 12
    MoveEnd

CasteliaCity_Movement_IrisCall_Npc0_3:
    Move MOVEMENT_WALK_RIGHT_8F, 8
    MoveEnd

CasteliaCity_Trigger_IrisHurry:
    ActorsPauseAll
    // "Iris: This way! This way!\nC'mon! Have a look![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_IrisWayWayCmon, 12, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 12, CasteliaCity_Movement_IrisHurry_Npc12
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 12
    SEWait
    WorkSetConst EVENT_WORK_CASTELIA_CITY_IRIS_HURRY_STATE, 3
    FlagSet EVENT_FLAG_CASTELIA_CITY_HIDE_IRIS_CALL_ACTOR
    FlagReset EVENT_FLAG_CASTELIA_CITY_12_HIDE_IRIS_SEWERS
    WorkSetConst EVENT_WORK_CASTELIA_CITY_12_IRIS_SEWERS_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

CasteliaCity_Movement_IrisHurry_Npc12:
    Move MOVEMENT_WALK_DOWN_8F, 8
    MoveEnd

CasteliaCity_Init_WelcomeToCastelia:
    ActorsPauseAll
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_1
    ActorCommandWait
    PlayerGetRailPosition 0x8024, 0x8025, 0x8026
    VMStackPush 0x8024
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_01CB
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_2
    VMJump L_03CD

L_01CB:
    VMStackPush 0x8024
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_020C
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_3
    VMJump L_03CD

L_020C:
    VMStackPush 0x8024
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_024D
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_4
    VMJump L_03CD

L_024D:
    VMStackPush 0x8024
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_028E
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_5
    VMJump L_03CD

L_028E:
    VMStackPush 0x8024
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_02CF
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_6
    VMJump L_03CD

L_02CF:
    VMStackPush 0x8024
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 28
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0310
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_7
    VMJump L_03CD

L_0310:
    VMStackPush 0x8024
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 27
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0351
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_8
    VMJump L_03CD

L_0351:
    VMStackPush 0x8024
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 26
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0392
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_9
    VMJump L_03CD

L_0392:
    VMStackPush 0x8024
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 25
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_03CD
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_10

L_03CD:
    ActorCommandWait
    // "Welcome to Castelia City!!\nIt's the Castelia Harlequin Hunt![f000]븁\u0000\nI bet this is your first visit to\nCastelia City.[f000]븁\u0000\nThat's great!\nHere, have this Bicycle![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_WelcomeCasteliaCityIts, 11, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 450
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "The Castelia Harlequin Hunt's\nrules are simple![f000]븁\u0000\nAll you have to do is visit specific\nplaces and talk to the Harlequin there![f000]븀\u0000\nWhether you participate is up to you![f000]븀\u0000\nThe places to look are...[f000]븁\u0000\nThe Medal Office![f000]븁\u0000\nPasserby Analytics HQ![f000]븁\u0000\nAnd the Battle Company![f000]븁\u0000\nRide the Bicycle I gave\nyou, and go, go, go!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_CasteliaHarlequinHuntsRules, 11, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    VMStackPush 0x8024
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_044E
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_11
    VMJump L_0650

L_044E:
    VMStackPush 0x8024
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_048F
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_12
    VMJump L_0650

L_048F:
    VMStackPush 0x8024
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_04D0
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_13
    VMJump L_0650

L_04D0:
    VMStackPush 0x8024
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0511
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_14
    VMJump L_0650

L_0511:
    VMStackPush 0x8024
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0552
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_15
    VMJump L_0650

L_0552:
    VMStackPush 0x8024
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 28
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0593
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_16
    VMJump L_0650

L_0593:
    VMStackPush 0x8024
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 27
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_05D4
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_17
    VMJump L_0650

L_05D4:
    VMStackPush 0x8024
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 26
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0615
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_18
    VMJump L_0650

L_0615:
    VMStackPush 0x8024
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 25
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0650
    ActorCommandExec 11, CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_19

L_0650:
    ActorCommandWait
    WorkSetConst EVENT_WORK_CASTELIA_CITY_WELCOME_STATE, 2
    MedalDiscover 19
    FlagSet EVENT_FLAG_ARRIVED_CASTELIA_CITY
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8024, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Npc_HarlequinHunt:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_CASTELIA_CITY_WELCOME_STATE
    VMStackPushConst 6
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_07E7
    // "Free-for-all! It's the Castelia\nHarlequin Hunt! You haven't visited...[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_FreeAllItsCastelia, 0, 0
    VMStackPush EVENT_WORK_CASTELIA_CITY_WELCOME_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06F6
    // "You still need to visit\nthis many places: Wow! Zero![f000]븁\u0000\nThat means you've completed\nthe Castelia Harlequin Hunt![f000]븁\u0000\nCongratulations!\nThis is a small commemorative gift![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_StillNeedVisitMany_2, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 50
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "The Castelia Harlequin Hunt is a way\nto make more people love Castelia City![f000]븁\u0000\nThat's why we generously gave you a\nBicycle at the beginning. It's the best[f000]븀\u0000\nway to get around Castelia City![f000]븁\u0000\nKeep loving Castelia City![f000]븁\u0000\nCastelia City, Castelia City,\nCastelia City! ♪ Here we go! ♪"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_CasteliaHarlequinHuntWay, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_CASTELIA_CITY_WELCOME_STATE, 6
    VMJump L_07E1

L_06F6:
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8028, 0

L_0702:
    VMStackPush 0x8028
    VMStackPushConst 3
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_07CC
    VMStackPush 0x8028
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_FOUND_HARLEQUIN_MEDAL_OFFICE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0750
    // "The Medal Office![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_MedalOffice, 11, 0, 0
    WorkAdd 0x8027, 1
    VMJump L_07C0

L_0750:
    VMStackPush 0x8028
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_FOUND_HARLEQUIN_CASTELIA_CITY_13_STATISTICS
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_078B
    // "Passerby Analytics HQ![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_PasserbyAnalyticsHq, 11, 0, 0
    WorkAdd 0x8027, 1
    VMJump L_07C0

L_078B:
    VMStackPush 0x8028
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_FOUND_HARLEQUIN_CASTELIA_CITY_15_COMPANY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_07C0
    // "The Battle Company![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_BattleCompany, 11, 0, 0
    WorkAdd 0x8027, 1

L_07C0:
    WorkAdd 0x8028, 1
    VMJump L_0702

L_07CC:
    WordSetNumber 0, 0x8027, 1
    // "You still need to visit\nthis many places: [f000]Ȁ\u0001\u0000![f000]븁\u0000\nSo explore Castelia City, and enjoy\nthe Castelia Harlequin Hunt!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_StillNeedVisitMany, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_07E1:
    VMJump L_07F5

L_07E7:
    // "The Castelia Harlequin Hunt is a way\nto make more people love Castelia City![f000]븁\u0000\nThat's why we generously gave you a\nBicycle at the beginning. It's the best[f000]븀\u0000\nway to get around Castelia City![f000]븁\u0000\nKeep loving Castelia City![f000]븁\u0000\nCastelia City, Castelia City,\nCastelia City! ♪ Here we go! ♪"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_CasteliaHarlequinHuntWay, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_07F5:
    WorkSetConst 0x8028, 0
    WorkSetConst 0x8027, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Sign_CasteliaCityCentral:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Castelia City\nA City of Grandeur"
    MessagePlaceSign CasteliaCity_Text_CasteliaCityCityGrandeur, 1
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Event_SignCasteliaCity:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Castelia City\nA City of Grandeur"
    MessagePlaceSign CasteliaCity_Text_CasteliaCityCityGrandeur, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Sign_StreetOcean:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Ahead: Castelia Street\nOcean Side: Cruise Dock"
    MessagePlaceSign CasteliaCity_Text_AheadCasteliaStreetOcean, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Sign_ModeStreetOcean:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Ahead: Mode Street\nOcean Side: Prime Pier"
    MessagePlaceSign CasteliaCity_Text_AheadModeStreetOcean, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Sign_NarrowStreetOcean:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Ahead: Narrow Street\nOcean Side: Unity Pier"
    MessagePlaceSign CasteliaCity_Text_AheadNarrowStreetOcean, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Sign_PokemonGym:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Ahead: Pokémon Gym\nOcean Side: Liberty Pier"
    MessagePlaceSign CasteliaCity_Text_AheadPokemonGymOcean, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Sign_AnalyticsHq:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Passerby Analytics HQ\n...People pass by as they walk along."
    MessagePlaceSign CasteliaCity_Text_PasserbyAnalyticsHqPeople, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Sign_BattleCompany:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Battle Company\nTalented Trainers Welcome!"
    MessagePlaceSign CasteliaCity_Text_BattleCompanyTalentedTrainers, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_2:
    Move MOVEMENT_WALK_LEFT_8F, 5
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_3:
    Move MOVEMENT_WALK_LEFT_8F, 4
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_4:
    Move MOVEMENT_WALK_LEFT_8F, 3
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_5:
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_6:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_7:
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_8:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_9:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_10:
    Move MOVEMENT_WALK_RIGHT_8F, 3
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_11:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 5
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_12:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 4
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_13:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 3
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_14:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_15:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_16:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_17:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_18:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_19:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 3
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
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

CasteliaCity_Movement_IrisCall_Npc0_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity_Movement_WelcomeToCastelia_Harlequin233_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

CasteliaCity_Npc_ClerkFLiveAmongPeople:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "To live surrounded by people,\ndo you have to grow to like everyone,[f000]븀\u0000\nor do you only have to like yourself?"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_LiveSurroundedByPeople, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Npc_ClerkFWonderAboutCastelia:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I wonder what Castelia\nwas like before it got this big."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_WonderWhatCasteliaLike, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Npc_ClerkFWonderful:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "It's wonderful how the Pokémon\nand women here are so full of life!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_ItsWonderfulHowPokemon, 6, 1, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Npc_ClerkFBattleCompany:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Battle Company needs\npeople for focus testing.[f000]븁\u0000\nTrainers who are confident in\ntheir abilities should come try it!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_BattleCompanyNeedsPeople, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Npc_ClerkFSeasonTrends:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Seasons and trends always pass..."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_SeasonsTrendsAlwaysPass, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Npc_ClerkMSleep:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "...When I fall asleep in my bed.[f000]븁\u0000\n...When my Pokémon's attack\nhits critically![f000]븁\u0000\nMy life is full of things\nthat bring me joy!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_WhenFallAsleepBed, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Npc_ClerkMBattling:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm a battling Clerk ⑭!\nIf I don't give up, I'll win someday!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_ImBattlingClerkIf, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Npc_ClerkMFaces:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Everyone's faces blend together!\nIs that because I'm tired?"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_EveryonesFacesBlendTogether, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Npc_ClerkMRest:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When you're tired, rest!\nDon't force yourself to be energetic!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_WhenYoureTiredRest, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity_Npc_ClerkMChangeMoves:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Should I change my Pokémon's moves\nor its held items?"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity_Text_ShouldChangePokemonsMoves, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
