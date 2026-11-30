#include "asm/field_script.inc"
#include "text/script/lentimas_town.h"

    ScriptEntry LentimasTown_Init_JuniperBiancaTalk
    ScriptEntry LentimasTown_Npc_DraydenFan
    ScriptEntry LentimasTown_Npc_Worker
    ScriptEntry LentimasTown_Npc_BackpackerM
    ScriptEntry LentimasTown_Npc_Villager
    ScriptEntry LentimasTown_Npc_PokemonCry
    ScriptEntry LentimasTown_Sign_Town
    ScriptEntry LentimasTown_Npc_CargoPilot
    ScriptEntry LentimasTown_Event_FadeInFromPlane
    ScriptEntriesEnd

LentimasTown_Event_FadeInFromPlane:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    VMStackPush EVENT_WORK_LENTIMAS_TOWN_JUNIPER_BIANCA_TALK_STATE
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0045
    CallPlaceNameDisplay
    DebugPrint 22

L_0045:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LentimasTown_Init_JuniperBiancaTalk:
    ActorsPauseAll
    CallPlaceNameDisplay
    VMSleep 70
    // "Professor Juniper: Well, I suppose\nI should tell you why[f000]븀\u0000\nI brought you out here.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LentimasTown_Text_ProfessorJuniperWellSuppose, 2, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 2, LentimasTown_Movement_JuniperBiancaTalk_Npc2_1
    ActorCommandWait
    // "Cheren told me that a group of people\ncalling themselves Team Plasma[f000]븀\u0000\nare planning to use legendary Pokémon[f000]븀\u0000\nto take over the Unova region.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LentimasTown_Text_CherenToldGroupPeople, 2, 0, 0
    // "As you may know, in the Unova region,\nthere are two legendary[f000]븀\u0000\nDragon-type Pokémon:[f000]븀\u0000\nReshiram and Zekrom...[f000]븁\u0000"
    // "As you may know, in the Unova region,\nthere are two legendary[f000]븀\u0000\nDragon-type Pokémon:[f000]븀\u0000\nZekrom and Reshiram...[f000]븁\u0000"
    ActorMessageVersioned 1024, LentimasTown_Text_MayKnowUnovaRegion_2, LentimasTown_Text_MayKnowUnovaRegion, 2, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 2, LentimasTown_Movement_JuniperBiancaTalk_Npc2_2
    ActorCommandWait
    // "But two years ago, Reshiram and Zekrom\neach recognized a Trainer as a hero.[f000]븀\u0000\nThey are following those Trainers.[f000]븁\u0000\nSo Team Plasma shouldn't be able\nto use the Dragon-type Pokémon...[f000]븁\u0000"
    // "But two years ago, Zekrom and Reshiram\neach recognized a Trainer as a hero.[f000]븀\u0000\nThey are following those Trainers.[f000]븁\u0000\nSo Team Plasma shouldn't be able\nto use the Dragon-type Pokémon...[f000]븁\u0000"
    ActorMessageVersioned 1024, LentimasTown_Text_ButTwoYearsAgo_2, LentimasTown_Text_ButTwoYearsAgo, 2, 0, 0
    MessageWindowCloseAll
    // "Bianca: That's true...\nWhat could they be planning?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LentimasTown_Text_BiancaThatsTrueWhat, 5, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 2, LentimasTown_Movement_JuniperBiancaTalk_Npc2_1
    ActorCommandWait
    // "Professor Juniper: There is much we\ndon't know about Reshiram and Zekrom...[f000]븁\u0000\nThat's why I want to hear what\nOpelucid City's Gym Leader, Drayden,[f000]븀\u0000\nhas to say about this.[f000]븁\u0000\nHe's a Dragon-type Gym Leader,\nso he might know something.[f000]븁\u0000\nSo, we're finally to the reason\nwhy I brought you here.[f000]븁\u0000\nI want you to go to Opelucid City\nand hear what Drayden has to say.[f000]븁\u0000\nAnd, I would also like you\nto help me if something happens!"
    // "Professor Juniper: There is much we\ndon't know about Zekrom and Reshiram...[f000]븁\u0000\nThat's why I want to hear what\nOpelucid City's Gym Leader, Drayden,[f000]븀\u0000\nhas to say about this.[f000]븁\u0000\nHe's a Dragon-type Gym Leader,\nso he might know something.[f000]븁\u0000\nSo, we're finally to the reason\nwhy I brought you here.[f000]븁\u0000\nI want you to go to Opelucid City\nand hear what Drayden has to say.[f000]븁\u0000\nAnd, I would also like you\nto help me if something happens!"
    ActorMessageVersioned 1024, LentimasTown_Text_ProfessorJuniperThereMuch_2, LentimasTown_Text_ProfessorJuniperThereMuch, 2, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00F0
    // "Thank you![f000]븁\u0000\nIt's really best not to get\ninvolved with Team Plasma[f000]븀\u0000\nto start with.[f000]븁\u0000\nBut still...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LentimasTown_Text_ThankItsReallyBest, 2, 0, 0
    VMJump L_00FC

L_00F0:
    // "Yes.\nThat is the more reasonable response.[f000]븁\u0000\nIt's best not to get involved\nwith Team Plasma.[f000]븁\u0000\nBut...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LentimasTown_Text_YesMoreReasonableResponse, 2, 0, 0

L_00FC:
    // "Hearing what Drayden has to say\nabout the Dragon-type Pokémon[f000]븀\u0000\nwill be really interesting.[f000]븁\u0000\nAnd more importantly, it will help\nfill up the pages of your Pokédex![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LentimasTown_Text_HearingWhatDraydenHas, 2, 0, 0
    MessageWindowCloseAll
    // "Bianca: I'll be in the volcano\njust beyond here...[f000]븁\u0000\nI'm going to investigate the rumors\nI've been hearing about a rare[f000]븀\u0000\nFire-type Pokémon in Reversal Mountain.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, LentimasTown_Text_BiancaIllVolcanoJust, 5, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 5, 626, 306, 1, 8, 1
    VMSleep 8
    ActorCommandExec 255, LentimasTown_Movement_JuniperBiancaTalk_Npc2_1
    ActorCommandWait
    ActorDelete 5
    FlagSet EVENT_FLAG_LENTIMAS_TOWN_HIDE_BIANCA_PASSERBY
    WorkSetConst EVENT_WORK_LENTIMAS_TOWN_JUNIPER_BIANCA_TALK_STATE, 2
    WorkSetConst EVENT_WORK_REVERSAL_MOUNTAIN_BIANCA_LEAVE_STATE, 1
    HollowRivalSetValue 3, 4
    HollowRivalSetValue 0, 4
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LentimasTown_Npc_CargoPilot:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Deliver a lot of cargo quickly!\nThis is Lentimas Cargo Service.[f000]븁\u0000\nWould you like to board the plane\nand fly back to Mistralton City?"
    ParentActorMessage MSGFILE_SCRIPT, LentimasTown_Text_DeliverLotCargoQuickly, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01B3
    // "OK! Please board the plane and wait![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, LentimasTown_Text_OkPleaseBoardPlane, 0, 0
    MessageWindowCloseAll
    FadeOutBlackQ
    FadeWait
    FieldClose
    Call3DDemo 25, 0
    FieldOpen
    RTReserveScript SCRIPT_ID(MistraltonCity3_Event_FadeIn)
    MapChangeCore ZONE_MISTRALTON_CITY_3, 14, 0, 19, 1
    VMJump L_01C1

L_01B3:
    // "OK!\nFeel free to ride anytime!"
    ParentActorMessage MSGFILE_SCRIPT, LentimasTown_Text_OkFeelFreeRide, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_01C1:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LentimasTown_Npc_DraydenFan:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Drayden is a Gym Leader,\nso unless you defeat him in a Pokémon[f000]븀\u0000\nbattle, he probably won't talk to you."
    ParentActorMessage MSGFILE_SCRIPT, LentimasTown_Text_DraydenGymLeaderUnless, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LentimasTown_Npc_Worker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If the season changes,\nthe scenery from the plane changes.[f000]븁\u0000\nIf the climate changes,\nthe local architecture changes!"
    ParentActorMessage MSGFILE_SCRIPT, LentimasTown_Text_IfSeasonChangesScenery, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LentimasTown_Npc_BackpackerM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Why am I on a journey?[f000]븁\u0000\nDo you remember exactly\nwhy you're traveling?"
    ParentActorMessage MSGFILE_SCRIPT, LentimasTown_Text_WhyAmJourneyRemember, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LentimasTown_Npc_Villager:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm fine even right by a volcano\nthanks to my li'l Krokorok![f000]븀\u0000\nIt really rocks!"
    ParentActorMessage MSGFILE_SCRIPT, LentimasTown_Text_ImFineEvenRight, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LentimasTown_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 552, 0
    // "Rah feh feh!"
    ParentActorMessage MSGFILE_SCRIPT, LentimasTown_Text_RahFehFeh, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

LentimasTown_Sign_Town:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Lentimas Town\nWhere Rough Mountain Trails Lead"
    MessagePlaceSign LentimasTown_Text_LentimasTownWhereRough, 1
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

LentimasTown_Movement_JuniperBiancaTalk_Npc2_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

LentimasTown_Movement_JuniperBiancaTalk_Npc2_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
