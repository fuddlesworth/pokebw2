#include "asm/field_script.inc"
#include "text/script/mistralton_city_3.h"

    ScriptEntry MistraltonCity3_Npc_WaitressSweetHeart
    ScriptEntry MistraltonCity3_Npc_VeteranF
    ScriptEntry MistraltonCity3_Npc_SkylaPlaneDeparture
    ScriptEntry MistraltonCity3_Npc_Juniper
    ScriptEntry MistraltonCity3_Npc_AcePilot
    ScriptEntry MistraltonCity3_Npc_CargoService
    ScriptEntry MistraltonCity3_Npc_WorkerFly
    ScriptEntry MistraltonCity3_Npc_WorkerPlanes
    ScriptEntry MistraltonCity3_Npc_PokemonCry
    ScriptEntry MistraltonCity3_Npc_WorkerFlyingType
    ScriptEntry MistraltonCity3_Event_FadeIn
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8028, 0

MistraltonCity3_Event_FadeIn:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    CallPlaceNameDisplay
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity3_Npc_WaitressSweetHeart:
    ActorsPauseAll
    WorkSetConst 0x8029, 0
    WorkSetConst 0x802a, 0
    WorkSetConst 0x802b, 0
    WorkSetConst 0x802c, 0
    WorkSetConst 0x802d, 0
    WorkSetConst 0x802e, 0
    RTCGetDate 0x802a, 0x8029
    ItemGetCount ITEM_SWEET_HEART, 0x802b
    ItemCheckSpace ITEM_HEART_SCALE, 1, 0x802c
    WordSetItemName 0, 93
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Sweets, lovely Sweet Hearts! ♪\nCheck feelings between two people.[f000]븁\u0000\nIf you are a great match, you can\nget sweet on Sweet Hearts! ♪[f000]븀\u0000\nMeltingly sweet Sweet Hearts! ♪[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_SweetsLovelySweetHearts, 1, 0, 0
    VMStackPush 0x802a
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPush 0x802a
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_0111
    VMStackPush 0x8029
    VMStackPushConst 14
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0105
    WorkSetConst 0x802e, 5
    VMJump L_010B

L_0105:
    WorkSetConst 0x802e, 10

L_010B:
    VMJump L_0117

L_0111:
    WorkSetConst 0x802e, 10

L_0117:
    DebugPrint 0x802e
    DebugPrint 0x802b
    VMStackPush 0x802b
    VMStackPush 0x802e
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_01B0
    VMStackPush 0x802a
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPush 0x802a
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_0198
    VMStackPush 0x8029
    VMStackPushConst 14
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0180
    // "I'm in a special mood today![f000]븁\u0000\nWould you trade me five Sweet Hearts\nfor a Heart Scale?"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_ImSpecialMoodToday, 1, 0, 0
    VMCall L_0266
    VMJump L_0192

L_0180:
    // "Oh, uh, you?\nYou have Sweet Hearts![f000]븁\u0000\nWill you trade 10 Sweet Hearts\nfor my Heart Scale?"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_OhUhHaveSweet, 1, 0, 0
    VMCall L_01C6

L_0192:
    VMJump L_01AA

L_0198:
    // "Oh, uh, you?\nYou have Sweet Hearts![f000]븁\u0000\nWill you trade 10 Sweet Hearts\nfor my Heart Scale?"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_OhUhHaveSweet, 1, 0, 0
    VMCall L_01C6

L_01AA:
    VMJump L_01C0

L_01B0:
    // "If you bring a lot of Sweet Hearts,\nI will trade you for something happy!"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_IfBringLotSweet, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_01C0:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_01C6:
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0254
    VMStackPush 0x802c
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0206
    // "Oh... What a pity.\nWhat a great pity![f000]븁\u0000\nYou must have a lot of\nHeart Scales already."
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_OhWhatPityWhat, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_024E

L_0206:
    ActorCommandExec 1, MistraltonCity3_Movement_WaitressSweetHeart_Waitress
    ActorCommandWait
    // "Yaaaay!\nI have a lot of your heart![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_YaaaayHaveLotHeart, 1, 0, 0
    MessageWindowCloseAll
    // "Gave the Sweet Hearts and received\na Heart Scale in return.[f000]븁\u0000"
    SystemMessage MistraltonCity3_Text_GaveSweetHeartsReceived, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 93
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End_2)
    VMStackPop 0x8001
    VMStackPop 0x8000
    ItemSub ITEM_SWEET_HEART, 10, 0x802d

L_024E:
    VMJump L_0264

L_0254:
    // "OK...\nAww...that's too bad."
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_OkAwwThatsToo, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0264:
    VMReturn

L_0266:
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02F4
    VMStackPush 0x802c
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02A6
    // "Oh... What a pity.\nWhat a great pity![f000]븁\u0000\nYou must have a lot of\nHeart Scales already."
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_OhWhatPityWhat, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_02EE

L_02A6:
    ActorCommandExec 1, MistraltonCity3_Movement_WaitressSweetHeart_Waitress
    ActorCommandWait
    // "Yaaaay!\nI have a lot of your heart![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_YaaaayHaveLotHeart, 1, 0, 0
    MessageWindowCloseAll
    // "Gave the Sweet Hearts and received\na Heart Scale in return.[f000]븁\u0000"
    SystemMessage MistraltonCity3_Text_GaveSweetHeartsReceived, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 93
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End_2)
    VMStackPop 0x8001
    VMStackPop 0x8000
    ItemSub ITEM_SWEET_HEART, 5, 0x802d

L_02EE:
    VMJump L_0304

L_02F4:
    // "OK...\nAww...that's too bad."
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_OkAwwThatsToo, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0304:
    VMReturn

MistraltonCity3_Npc_VeteranF:
    ActorsPauseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    VMStackPush 0x8005
    VMStackPush 0x8006
    WorkSet 0x8000, 244
    WorkSet 0x8001, 1
    WorkSet 0x8002, 121
    WorkSet 0x8003, 32
    WorkSet 0x8004, 33
    WorkSet 0x8005, 33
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

MistraltonCity3_Npc_SkylaPlaneDeparture:
    ActorsPauseAll
    TrainerCardHasBadge 0x8008, 5
    VMStackPush EVENT_WORK_MISTRALTON_CITY_JUNIPER_SKYLA_POKEDEX_STATE
    VMStackPushConst 3
    VMStackCmp CMP_LE
    VMStackPush 0x8008
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_03B9
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Professor Juniper is researching\nPokémon at Celestial Tower,[f000]븀\u0000\nwhich is at the end of Route 7.[f000]븁\u0000\nPay attention to the signs\nso you don't get lost on the way."
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_ProfessorJuniperResearchingPokemon, 4, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0524

L_03B9:
    VMStackPush EVENT_WORK_MISTRALTON_CITY_JUNIPER_SKYLA_POKEDEX_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0524
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_MISTRALTON_CITY_3_SKYLA_PLANE_DEPARTED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03FB
    // "Looks like the Professor's reached a\nstopping point in her investigation.[f000]븁\u0000\nReady to hop aboard my plane?"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_LooksLikeProfessorsReached, 4, 0, 0
    FlagSet EVENT_FLAG_MISTRALTON_CITY_3_SKYLA_PLANE_DEPARTED
    VMJump L_0407

L_03FB:
    // "Are you ready to get aboard the plane?\nThe sky is calling!"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_ReadyGetAboardPlane, 4, 0, 0

L_0407:
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0514
    // "Hee-hee!\nReady for takeoff!"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_HeeHeeReadyTakeoff, 4, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 2, MistraltonCity3_Movement_SkylaPlaneDeparture_Npc2
    ActorCommandWait
    // "OK, Skyla, we're ready.\nPlease take us to Lentimas Town![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_OkSkylaWereReady, 2, 0, 0
    MessageWindowCloseAll
    FlagReset EVENT_FLAG_MISTRALTON_CITY_3_HIDE_BIANCA_PASSERBY
    SEPlay SEQ_SE_KAIDAN
    ActorAdd 3
    SEWait
    ActorWalkRoute 3, 18, 21, 1, 4, 1
    ActorCommandWait
    ActorCommandExec 3, MistraltonCity3_Movement_SkylaPlaneDeparture_Npc3
    PlayerGetDirection 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_0483
    VMJump L_0491

L_0483:
    ActorCommandExec 255, MistraltonCity3_Movement_SkylaPlaneDeparture_Player
    VMJump L_04BA

L_0491:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_04A4
    VMJump L_04BA

L_04A4:
    ActorCommandExec 255, MistraltonCity3_Movement_SkylaPlaneDeparture_Player
    ActorCommandExec 4, MistraltonCity3_Movement_SkylaPlaneDeparture_Player
    VMJump L_04BA

L_04BA:
    ActorCommandExec 2, MistraltonCity3_Movement_SkylaPlaneDeparture_Player
    ActorCommandWait
    // "Bianca: Waaaaaaaaaaait![f000]븁\u0000\nYou guys! Wait, wait, wait, wait!\nHff...pff...I want to fly, too![f000]븁\u0000\nI want to do some research\nin Reversal Mountain...hff...pff...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_BiancaWaaaaaaaaaaaitGuysWait, 3, 0, 0
    MessageWindowCloseAll
    // "Professor Juniper: Bianca, you're here?[f000]븁\u0000\nYou're starting to show the dedication\nof a serious researcher these days![f000]븁\u0000\nOK, everyone, off we go to Lentimas Town![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_ProfessorJuniperBiancaYoure, 2, 1, 0
    MessageWindowCloseAll
    // "Skyla: Hee-hee!\nLooks like everyone's here![f000]븁\u0000\nFinally, it's time to fly\nthe Unova skies![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_SkylaHeeHeeLooks, 4, 1, 0
    MessageWindowCloseAll
    VMCall L_07D6
    FlagSet EVENT_FLAG_MISTRALTON_CITY_3_HIDE_SKYLA
    FlagSet EVENT_FLAG_MISTRALTON_CITY_3_HIDE_JUNIPER
    FlagSet EVENT_FLAG_MISTRALTON_CITY_3_HIDE_BIANCA_PASSERBY
    FlagSet EVENT_FLAG_CHARGESTONE_CAVE_3_HIDE_BIANCA
    FlagReset EVENT_FLAG_MISTRALTON_CITY_GYM_HIDE_SKYLA
    WorkSetConst EVENT_WORK_LENTIMAS_TOWN_JUNIPER_BIANCA_TALK_STATE, 1
    VMJump L_0524

L_0514:
    // "Roger!\nCome talk to me when you're ready."
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_RogerComeTalkWhen, 4, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0524:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity3_Npc_Juniper:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Professor Juniper: Hi there!\nLooks like I kept you waiting! Sorry...[f000]븁\u0000\nShall we give Skyla her chance to\nshow us her piloting skills?"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_ProfessorJuniperHiThere, 2, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity3_Npc_AcePilot:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkSetConst 0x802f, 0
    MedalIsObtained 0x802f, 57
    VMStackPush 0x802f
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05AE
    VMStackPushFlag EVENT_FLAG_MISTRALTON_CITY_3_TALKED_TO_ACE_PILOT_A
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_059A
    // "Hrmph! You there!\nDo you have the Ace Pilot Medal?[f000]븁\u0000\nWe Pilots figure that's the coolest\nMedal of them all, so I thought a[f000]븀\u0000\ncool customer like you might have it!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_HrmphThereHaveAce, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_MISTRALTON_CITY_3_TALKED_TO_ACE_PILOT_A
    VMJump L_05A8

L_059A:
    // "If you get the Ace Pilot Medal,\nplease come show it to me!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_IfGetAcePilot, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_05A8:
    VMJump L_05FA

L_05AE:
    VMStackPush 0x802f
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05FA
    VMStackPushFlag EVENT_FLAG_MISTRALTON_CITY_3_TALKED_TO_ACE_PILOT_B
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05EC
    // "Ooh! Is that it? Shiny![f000]븁\u0000\nTh-the Ace Pilot Medal...[f000]븁\u0000\nBrimming with adventure,\nshimmering like the sky--[f000]븀\u0000\nthe Ace Pilot Medal![f000]븁\u0000\nSo cool.\nThank you for letting me see it!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_OohShinyThAce, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_MISTRALTON_CITY_3_TALKED_TO_ACE_PILOT_B
    VMJump L_05FA

L_05EC:
    // "“Ace Pilot\"...\nThere's a splendid sound to that.[f000]븁\u0000\nHere's to you and your Pokémon\nfor flying freely through the skies![f000]븁\u0000\nFor my part, I'll keep working on\nmy skills as an airplane pilot!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_AcePilotTheresSplendid, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_05FA:
    WorkSetConst 0x802f, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity3_Npc_CargoService:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_LENTIMAS_TOWN_JUNIPER_BIANCA_TALK_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0637
    // "Hello!\nThis is Mistralton Cargo Service.[f000]븁\u0000\n“Deliver a lot of cargo quickly!\"[f000]븁\u0000\nWe can also carry passengers now,\nbut that's up to the Gym Leader."
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_HelloMistraltonCargoService, 6, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_07D0

L_0637:
    ItemCheckAmount ITEM_PERMIT, 1, 0x8020
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06A5
    // "Hello!\nThis is Mistralton Cargo Service.[f000]븁\u0000\n“Deliver a lot of cargo quickly!\"\nWould you like to board the flight[f000]븀\u0000\nto Lentimas Town?"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_HelloMistraltonCargoService_2, 6, 2, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_068F
    // "OK. We will contact Skyla,\nso please board the plane and wait.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_OkWeWillContact, 6, 2, 0
    MessageWindowCloseAll
    VMCall L_07F6
    VMJump L_069F

L_068F:
    // "OK!\nFeel free to fly with us anytime!"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_OkFeelFreeFly, 6, 2, 0
    LastKeyWait
    MessageWindowCloseAll

L_069F:
    VMJump L_07D0

L_06A5:
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_MISTRALTON_CITY_3_USED_CARGO_SERVICE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0737
    // "This is Mistralton Cargo Service.\n“Deliver a lot of cargo quickly!\"[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_MistraltonCargoServiceDeliver, 6, 2, 0
    MessageWindowCloseAll
    ActorCommandExec 6, MistraltonCity3_Movement_CargoService_Npc6
    ActorCommandWait
    // "Oh!\nThat's a Permit![f000]븁\u0000\nThat lets you enter the\nNature Preserve, which is far,[f000]븀\u0000\nfar away from the Unova region![f000]븁\u0000\nWould you like to go to the\nNature Preserve, then?"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_OhThatsPermitLets, 6, 2, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0721
    FlagSet EVENT_FLAG_MISTRALTON_CITY_3_USED_CARGO_SERVICE
    // "OK. We will contact Skyla,\nso please board the plane and wait.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_OkWeWillContact, 6, 2, 0
    MessageWindowCloseAll
    VMCall L_0816
    VMJump L_0731

L_0721:
    // "OK!\nFeel free to fly with us anytime!"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_OkFeelFreeFly, 6, 2, 0
    LastKeyWait
    MessageWindowCloseAll

L_0731:
    VMJump L_07D0

L_0737:
    // "“Deliver a lot of cargo quickly!\"\nThis is Mistralton Cargo Service.[f000]븁\u0000\nWhere would you like to fly?"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_DeliverLotCargoQuickly, 6, 2, 0
    ListMenuAnchorTopRight 31, 5, 0, 1, 32801
    ListMenuAdd 17, 65535, 0
    ListMenuAdd 18, 65535, 1
    ListMenuAdd 19, 65535, 2
    ListMenuShow
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0793
    // "OK. We will contact Skyla,\nso please board the plane and wait.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_OkWeWillContact, 6, 2, 0
    MessageWindowCloseAll
    VMCall L_07F6
    VMJump L_07D0

L_0793:
    VMStackPush 0x8021
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_07C0
    // "OK. We will contact Skyla,\nso please board the plane and wait.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_OkWeWillContact, 6, 2, 0
    MessageWindowCloseAll
    VMCall L_0816
    VMJump L_07D0

L_07C0:
    // "OK!\nFeel free to fly with us anytime!"
    ActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_OkFeelFreeFly, 6, 2, 0
    LastKeyWait
    MessageWindowCloseAll

L_07D0:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_07D6:
    FadeOutBlackQ
    FadeWait
    FieldClose
    Call3DDemo 24, 0
    FieldOpen
    RTReserveScript SCRIPT_ID(LentimasTown_Event_FadeInFromPlane)
    MapChangeCore ZONE_LENTIMAS_TOWN, 617, 65531, 305, 2
    VMReturn

L_07F6:
    FadeOutBlackQ
    FadeWait
    FieldClose
    Call3DDemo 24, 0
    FieldOpen
    RTReserveScript SCRIPT_ID(LentimasTown_Event_FadeInFromPlane)
    MapChangeCore ZONE_LENTIMAS_TOWN, 616, 65531, 305, 1
    VMReturn

L_0816:
    FadeOutBlackQ
    FadeWait
    FieldClose
    Call3DDemo 24, 0
    FieldOpen
    RTReserveScript SCRIPT_ID(NaturePreserve_Event_FadeIn)
    MapChangeCore ZONE_NATURE_PRESERVE, 21, 0, 31, 0
    VMReturn
    .balign 4, 0
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

MistraltonCity3_Movement_SkylaPlaneDeparture_Npc2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

MistraltonCity3_Movement_SkylaPlaneDeparture_Npc3:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

MistraltonCity3_Movement_SkylaPlaneDeparture_Player:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

MistraltonCity3_Movement_CargoService_Npc6:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

MistraltonCity3_Movement_WaitressSweetHeart_Waitress:
    Move MOVEMENT_STAY_IDLE_8F, 1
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

MistraltonCity3_Npc_WorkerFly:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When you use the move Fly,\nyou can return to a Pokémon Center[f000]븀\u0000\nyou've already visited."
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_WhenUseMoveFly, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity3_Npc_WorkerPlanes:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If you don't know a lot about the\nstructure of planes, how can you[f000]븀\u0000\nmaintain them?[f000]븁\u0000\nPokémon battling is the same.[f000]븁\u0000\nThe more you know about Pokémon,\nthe more you can win!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_IfDontKnowLot, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity3_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 572, 0
    // "Chulululuwa!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_Chulululuwa, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity3_Npc_WorkerFlyingType:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_MISTRALTON_CITY_3_TALKED_TO_FLYING_TYPE_WORKER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_09A2
    // "Hey!\nDo you have any Flying- or[f000]븀\u0000\nPsychic-type Pokémon with you?[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_HeyHaveAnyFlying, 0, 0
    VMCall L_09BC
    VMStackPush 0x8027
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_098E
    // "Oh!\n[f000]ā\u0001\u0000 is with you![f000]븁\u0000\nWould you help me get some luggage\nthat's too high for me to reach?[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_OhWouldHelpGet, 0, 0
    MessageWindowCloseAll
    FadeEx 3, 0, 16, 4
    FadeExWait
    VMSleep 45
    FadeEx 3, 16, 0, 4
    FadeExWait
    // "Here's a little something to\nthank you for helping me![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_HeresLittleSomethingThank, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 6
    WorkSet 0x8001, 5
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "Having Pokémon with you\ncan be a big help sometimes, eh?"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_HavingPokemonCanBig, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_MISTRALTON_CITY_3_TALKED_TO_FLYING_TYPE_WORKER
    VMJump L_099C

L_098E:
    // "That's too bad.[f000]븁\u0000\nI need a Flying- or Psychic-type\nPokémon to help me out."
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_ThatsTooBadNeed, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_099C:
    VMJump L_09B6

L_09A2:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Having Pokémon with you\ncan be a big help sometimes, eh?"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity3_Text_HavingPokemonCanBig, 0, 0
    LastKeyWait
    ActorMessageClose

L_09B6:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_09BC:
    WorkSetConst 0x8023, 0
    PokemonPartyGetCount 0x8022, 0

L_09C8:
    VMStackPush 0x8022
    VMStackPush 0x8023
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_0A5C
    PokemonPartyGetTypes 0x8024, 0x8025, 0x8023
    PokemonPartyIsEgg 0x8028, 0x8023
    VMStackPush 0x8024
    VMStackPushConst 13
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 13
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMStackCmp CMP_OR
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_0A50
    VMStackPush 0x8028
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0A50
    PokemonPartyGetSpecies 0x8026, 0x8023
    WordSetPokemonSpecies 0, 0x8026
    WorkSetConst 0x8027, 1

L_0A50:
    WorkAdd 0x8023, 1
    VMJump L_09C8

L_0A5C:
    VMReturn
    .balign 4, 0
