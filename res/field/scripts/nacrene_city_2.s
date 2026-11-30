#include "asm/field_script.inc"
#include "text/script/nacrene_city_2.h"

    ScriptEntry NacreneCity2_Init_PlaceNpcs
    ScriptEntry NacreneCity2_Init_Setup
    ScriptEntry NacreneCity2_Trigger_FossilChoice
    ScriptEntry NacreneCity2_Npc_Receptionist
    ScriptEntry NacreneCity2_Npc_Guide
    ScriptEntry NacreneCity2_Npc_ScientistM
    ScriptEntry NacreneCity2_Npc_Visitor
    ScriptEntry NacreneCity2_Npc_SchoolKidF
    ScriptEntry NacreneCity2_Npc_Artist
    ScriptEntry NacreneCity2_Npc_PokemonRangerF
    ScriptEntry NacreneCity2_Bg_SkeletalSpecimen
    ScriptEntry NacreneCity2_Bg_FossilPokemon
    ScriptEntry NacreneCity2_Bg_Meteor
    ScriptEntry NacreneCity2_Bg_ReplicaExhibit
    ScriptEntry NacreneCity2_Bg_UnknownScriptPlate
    ScriptEntry NacreneCity2_Bg_AncientMask
    ScriptEntry NacreneCity2_Bg_CarriedBones
    ScriptEntry NacreneCity2_Trigger_LenoraBurghCutscene
    ScriptEntry NacreneCity2_Event_AfterCutscene
    ScriptEntry NacreneCity2_Init_LenoraBurghCutscene
    ScriptEntry NacreneCity2_Init_NewLoad
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

NacreneCity2_Init_NewLoad:
    VMCall L_0213
    VMHalt

NacreneCity2_Init_PlaceNpcs:
    VMStackPush EVENT_WORK_NACRENE_CITY_FOSSIL_CHOICE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_NACRENE_CITY_4_RECEIVED_FOSSIL
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00A5
    ActorSetGPosition 2, 13, 0, 11, 0

L_00A5:
    VMStackPushFlag EVENT_FLAG_NACRENE_CITY_2_HIDE_PASSERBY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C4
    ActorSetGPosition 9, 12, 3, 4, 1

L_00C4:
    GameGetVersion 0x8010
    DebugPrint 0x8010
    WorkCmpConst 0x8010, 23
    VMJumpIf CMP_EQ, L_00DF
    VMJump L_00EB

L_00DF:
    WorkSetConst EVENT_WORK_0x4020, 143
    VMJump L_010A

L_00EB:
    WorkCmpConst 0x8010, 22
    VMJumpIf CMP_EQ, L_00FE
    VMJump L_010A

L_00FE:
    WorkSetConst EVENT_WORK_0x4020, 144
    VMJump L_010A

L_010A:
    VMHalt

NacreneCity2_Init_Setup:
    MemoryLinkCheckFlag 12, EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_NACRENE_CITY_AFTER_CUTSCENE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_0x01ef
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_014F
    FlagReset EVENT_FLAG_NACRENE_CITY_2_HIDE_PASSERBY
    WorkSetConst EVENT_WORK_NACRENE_CITY_LENORA_BURGH_CUTSCENE_STATE, 1

L_014F:
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_NACRENE_CITY_AFTER_CUTSCENE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_0x01ef
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_018C
    FlagSet EVENT_FLAG_NACRENE_CITY_2_HIDE_PASSERBY
    WorkSetConst EVENT_WORK_NACRENE_CITY_LENORA_BURGH_CUTSCENE_STATE, 2

L_018C:
    VMCall L_01DE
    FlagReset EVENT_FLAG_0x01ef
    GameGetVersion 0x8010
    DebugPrint 0x8010
    WorkCmpConst 0x8010, 23
    VMJumpIf CMP_EQ, L_01B1
    VMJump L_01BD

L_01B1:
    WorkSetConst EVENT_WORK_0x4020, 143
    VMJump L_01DC

L_01BD:
    WorkCmpConst 0x8010, 22
    VMJumpIf CMP_EQ, L_01D0
    VMJump L_01DC

L_01D0:
    WorkSetConst EVENT_WORK_0x4020, 144
    VMJump L_01DC

L_01DC:
    VMHalt

L_01DE:
    MemoryLinkCheckFlag 12, EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_NACRENE_CITY_AFTER_CUTSCENE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0211
    FlagSet EVENT_FLAG_NACRENE_CITY_2_HIDE_PASSERBY
    WorkSetConst EVENT_WORK_NACRENE_CITY_LENORA_BURGH_CUTSCENE_STATE, 0

L_0211:
    VMReturn

L_0213:
    MemoryLinkCheckFlag 12, EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_NACRENE_CITY_AFTER_CUTSCENE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_025D
    VMStackPushFlag EVENT_FLAG_NACRENE_CITY_2_HIDE_PASSERBY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0253
    ActorDelete 9

L_0253:
    FlagSet EVENT_FLAG_NACRENE_CITY_2_HIDE_PASSERBY
    WorkSetConst EVENT_WORK_NACRENE_CITY_LENORA_BURGH_CUTSCENE_STATE, 0

L_025D:
    VMReturn

NacreneCity2_Trigger_LenoraBurghCutscene:
    ActorsPauseAll
    ActorCommandExec 9, NacreneCity2_Movement_LenoraBurghCutscene_Npc9_1
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8022
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0294
    ActorCommandExec 9, NacreneCity2_Movement_LenoraBurghCutscene_Npc9_2
    ActorCommandWait
    VMJump L_02C7

L_0294:
    WorkSub 0x8022, 2
    VMStackPush 0x8021
    VMStackPushConst 12
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_02C7
    ActorWalkRoute 9, 0x8021, 0x8022, 0, 8, 0
    ActorCommandWait
    ActorCommandExec 9, NacreneCity2_Movement_LenoraBurghCutscene_Npc9_3
    ActorCommandWait

L_02C7:
    // "You!\nBones can talk![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_BonesCanTalk, 9, 0, 0
    MessageWindowCloseAll
    FadeOutBlack
    RTReserveScript SCRIPT_ID(NacreneCity11_Event_LenoraBurghCutscene)
    FadeWait
    MapChangeCore ZONE_NACRENE_CITY_11, 5, 1, 4, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity2_Init_LenoraBurghCutscene:
    ActorsPauseAll
    FlagReset EVENT_FLAG_NACRENE_CITY_2_HIDE_PASSERBY
    ActorWalkRoute 255, 12, 6, 0, 8, 1
    ActorCommandWait
    ActorAdd 9
    SEPlay SEQ_SE_KAIDAN
    ActorSetGPosition 9, 12, 0, 2, 1
    SEWait
    ActorCommandExec 255, NacreneCity2_Movement_LenoraBurghCutscene_Npc9_2
    ActorCommandWait
    ActorWalkRoute 9, 12, 4, 4, 8, 1
    ActorCommandWait
    // "You!\nBones can talk![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_BonesCanTalk, 9, 0, 0
    MessageWindowCloseAll
    FadeOutBlack
    RTReserveScript SCRIPT_ID(NacreneCity11_Event_LenoraBurghCutscene)
    FadeWait
    MapChangeCore ZONE_NACRENE_CITY_11, 5, 1, 4, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity2_Event_AfterCutscene:
    ActorsPauseAll
    FadeInBlack
    FadeWait
    // "You seem all right,\nbut it's natural for people[f000]븀\u0000\nto have different opinions.[f000]븁\u0000\nDon't fight over it--enjoy it.\nConsider why they might think like that!"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_SeemAllRightBut, 9, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorWalkRoute 9, 12, 2, 1, 8, 1
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    VMSleep 8
    ActorDelete 9
    SEWait
    WorkSetConst EVENT_WORK_NACRENE_CITY_LENORA_BURGH_CUTSCENE_STATE, 3
    WorkSetConst EVENT_WORK_NACRENE_CITY_AFTER_CUTSCENE, 1
    FlagSet EVENT_FLAG_NACRENE_CITY_2_HIDE_PASSERBY
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity2_Trigger_FossilChoice:
    ActorsPauseAll
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    // "Wow! Whenever I look at this skeleton,\nI'm...fascinated.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_WowWheneverLookSkeleton, 2, 0, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 12
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_03F2
    WorkSub 0x8022, 1
    ActorWalkRoute 2, 0x8021, 0x8022, 1, 8, 0
    ActorCommandWait

L_03F2:
    ActorCommandExec 2, NacreneCity2_Movement_FossilChoice_ScientistM52
    ActorCommandWait
    // "Welcome! I'm Hawes, the\nassistant director.[f000]븁\u0000\nSince you were kind enough to visit,\nI'll give you a tour of the museum.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_WelcomeImHawesAssistant, 2, 0, 0
    MessageWindowCloseAll
    ActorNew 8, 11, 1, 251, 86, 0
    PlayerGetGPosition 0x8021, 0x8022
    WorkSub 0x8021, 1
    ActorWalkRoute 251, 0x8021, 0x8022, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 255, NacreneCity2_Movement_FossilChoice_Player_1
    ActorCommandWait
    WordSetPlayerName 0
    // "???: Why, you're [f000]Ā\u0001\u0000, right?\nYou came all the way out here![f000]븁\u0000\nWell now, which do you like better--\nthe Cover Fossil or the Plume Fossil?"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_WhyYoureRightCame, 251, 2, 0

L_044D:
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_05D6
    ListMenuAnchorTopRight 31, 1, 0, 1, 32804
    ListMenuAdd 6, 65535, 0
    ListMenuAdd 7, 65535, 1
    ListMenuAdd 8, 65535, 2
    ListMenuShow
    WorkCmpConst 0x8024, 0
    VMJumpIf CMP_EQ, L_0496
    VMJump L_0509

L_0496:
    // "Do you really want to choose\nthe Cover Fossil?"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_ReallyWantChooseCover, 251, 2, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04F7
    // "The Cover Fossil!\nNow, that's a nice choice![f000]븁\u0000\nIf you want to restore it,\ngo to our reception counter![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_CoverFossilNowThats, 251, 2, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 572
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_NACRENE_CITY_FOSSIL_CHOICE_MADE
    WorkSetConst 0x8025, 1
    VMJump L_0503

L_04F7:
    // "Which do you like better,\nthe Cover Fossil or the Plume Fossil?"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_WhichLikeBetterCover, 251, 2, 0

L_0503:
    VMJump L_05D0

L_0509:
    WorkCmpConst 0x8024, 1
    VMJumpIf CMP_EQ, L_051C
    VMJump L_058F

L_051C:
    // "Do you really want to choose\nthe Plume Fossil?"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_ReallyWantChoosePlume, 251, 2, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_057D
    // "The Plume Fossil!\nNow, that's a nice choice![f000]븁\u0000\nIf you want to restore it,\ngo to our reception counter![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_PlumeFossilNowThats, 251, 2, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 573
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_NACRENE_CITY_FOSSIL_CHOICE_MADE
    WorkSetConst 0x8025, 1
    VMJump L_0589

L_057D:
    // "Which do you like better,\nthe Cover Fossil or the Plume Fossil?"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_WhichLikeBetterCover, 251, 2, 0

L_0589:
    VMJump L_05D0

L_058F:
    WorkCmpConst 0x8024, 2
    VMJumpIf CMP_EQ, L_05A2
    VMJump L_05BC

L_05A2:
    // "Oh, come now![f000]븁\u0000\nDon't be shy!\nYou're too young to be bashful![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_OhComeNowDont, 251, 2, 0
    MessageWindowCloseAll
    WorkSetConst 0x8025, 1
    VMJump L_05D0

L_05BC:
    // "Oh, come now![f000]븁\u0000\nDon't be shy!\nYou're too young to be bashful![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_OhComeNowDont, 251, 2, 0
    MessageWindowCloseAll
    WorkSetConst 0x8025, 1

L_05D0:
    VMJump L_044D

L_05D6:
    ActorCommandExec 2, NacreneCity2_Movement_FossilChoice_Player_1
    ActorCommandWait
    // "Hawes: Dear![f000]븁\u0000\nSuddenly interrupting my tours\nwill surprise the patrons.[f000]븁\u0000\nOh, and you haven't even\nintroduced yourself yet, have you?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_HawesDearSuddenlyInterrupting, 2, 0, 0
    MessageWindowCloseAll
    VMStackPushFlag EVENT_FLAG_NACRENE_CITY_FOSSIL_CHOICE_MADE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0613
    // "Oh, that's right.[f000]븁\u0000\nI'm Lenora, the director of\nthis museum![f000]븁\u0000\nI'm always in my study,\nso come visit if you have time![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_OhThatsRightIm, 251, 0, 0
    VMJump L_061F

L_0613:
    // "Oh, that's right.[f000]븁\u0000\nI'm Lenora, the director of\nthis museum![f000]븁\u0000\nI'm always in my study,\nso if you want a Fossil,[f000]븀\u0000\ndrop by and say hello![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_OhThatsRightIm_2, 251, 0, 0

L_061F:
    MessageWindowCloseAll
    ActorWalkRoute 251, 8, 11, 1, 8, 0
    ActorCommandWait
    ActorDelete 251
    ActorCommandExec 2, NacreneCity2_Movement_FossilChoice_ScientistM52
    ActorCommandExec 255, NacreneCity2_Movement_FossilChoice_Player_2
    ActorCommandWait
    // "Hawes: Oh, dear...\nWell, let's continue our tour.[f000]븁\u0000\nThis skeleton is of a\nDragon-type Pokémon.[f000]븁\u0000\nThere's a theory that it had an accident\nwhile it was flying around the world, and[f000]븀\u0000\nso it became a Fossil.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_HawesOhDearWell, 2, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 2, 6, 13, 1, 8, 0
    ActorWalkRoute 255, 6, 14, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 2, NacreneCity2_Movement_FossilChoice_Player_1
    ActorCommandExec 255, NacreneCity2_Movement_FossilChoice_Player_1
    ActorCommandWait
    // "We learned that Deoxys changes\nits Forme by coming into contact[f000]븀\u0000\nwith the power of meteors.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_WeLearnedDeoxysChanges, 2, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 2, 7, 11, 1, 8, 1
    ActorWalkRoute 255, 6, 11, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 2, NacreneCity2_Movement_FossilChoice_Player_2
    ActorCommandWait
    // "Oh!\nNow, this is a truly interesting artifact![f000]븁\u0000\nThis is a replica of that Light Stone![f000]븁\u0000\nHave you heard of the\nLight Stone?[f000]븁\u0000\nThis is the form of the legendary\nPokémon Reshiram while it rests...[f000]븁\u0000\nWhat? You've seen Reshiram?\nThat's amazing![f000]븁\u0000\nIn that case, my explanation\nis superfluous, isn't it?[f000]븁\u0000"
    // "Oh!\nNow, this is a truly interesting artifact![f000]븁\u0000\nThis is a replica of that Dark Stone![f000]븁\u0000\nHave you heard of the\nDark Stone?[f000]븁\u0000\nThis is the form of the legendary\nPokémon Zekrom while it rests...[f000]븁\u0000\nWhat? You've seen Zekrom?\nThat's amazing![f000]븁\u0000\nIn that case, my explanation\nis superfluous, isn't it?[f000]븁\u0000"
    ActorMessageVersioned 1024, NacreneCity2_Text_OhNowTrulyInteresting_2, NacreneCity2_Text_OhNowTrulyInteresting, 2, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 2, 13, 11, 1, 8, 0
    ActorWalkRoute 255, 12, 11, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 2, NacreneCity2_Movement_FossilChoice_Player_2
    ActorCommandExec 255, NacreneCity2_Movement_FossilChoice_Player_2
    ActorCommandWait
    // "The library is in the next room.\nBeyond that is the director's room.[f000]븁\u0000\nBy the way, Lenora is a former\nGym Leader!"
    ActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_LibraryNextRoomBeyond, 2, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_NACRENE_CITY_FOSSIL_CHOICE_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity2_Npc_Receptionist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Welcome to the Nacrene Museum!"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_WelcomeNacreneMuseum, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity2_Npc_Guide:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Currently, we're exhibiting a replica\nof the Light Stone, which was[f000]븀\u0000\na legendary Pokémon's dormant form."
    // "Currently, we're exhibiting a replica\nof the Dark Stone, which was[f000]븀\u0000\na legendary Pokémon's dormant form."
    ActorMessageVersioned 1024, NacreneCity2_Text_CurrentlyWereExhibitingReplica_2, NacreneCity2_Text_CurrentlyWereExhibitingReplica, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity2_Npc_ScientistM:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_NACRENE_CITY_4_RECEIVED_FOSSIL
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0782
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The library is in the next room.\nBeyond that is the director's room.[f000]븁\u0000\nBy the way, Lenora is a former\nGym Leader!"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_LibraryNextRoomBeyond, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0796

L_0782:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Skeletal specimens are so mysterious...[f000]븁\u0000\nFrom the outside, you can't see their\nfunctional, efficient design.[f000]븁\u0000\nIt's almost as if it is an embodiment of\ntheir former essence... So fascinating!"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_SkeletalSpecimensMysteriousFrom, 0, 0
    LastKeyWait
    ActorMessageClose

L_0796:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity2_Npc_Visitor:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Rarities from around the world...\nMuseums are packed with adventure!"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_RaritiesFromAroundWorld, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity2_Npc_SchoolKidF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I heard that the director, Lenora,\nis too busy with her research[f000]븀\u0000\non Fossils and Pokémon bones, so she[f000]븀\u0000\ntook a break from being a Gym Leader."
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_HeardDirectorLenoraToo, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity2_Npc_Artist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Perhaps there is a Pokémon that came\nfrom space along with this meteorite."
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_PerhapsTherePokemonCame, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity2_Npc_PokemonRangerF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Thick Club held by Marowak...[f000]븁\u0000\nJust like how Cubone wears\nits mother's skull,[f000]븀\u0000\nMarowak could also battle with[f000]븀\u0000\nthe bone of someone dear to it..."
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity2_Text_ThickClubHeldBy, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity2_Bg_SkeletalSpecimen:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "This is a skeletal specimen from a\nPokémon that flew around the world."
    InfoMessage NacreneCity2_Text_SkeletalSpecimenFromPokemon, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity2_Bg_FossilPokemon:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a Fossil of a Pokémon that was\nprotected by a very hard shell."
    InfoMessage NacreneCity2_Text_ItsFossilPokemonProtected, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity2_Bg_Meteor:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "A meteor that has a space virus\nattached to it."
    InfoMessage NacreneCity2_Text_MeteorHasSpaceVirus, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity2_Bg_ReplicaExhibit:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    GameGetVersion 0x8023
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0873
    // "Special Exhibition![f000]븁\u0000\nThis is a replica of the Dark Stone--\nthe legendary Pokémon Zekrom's[f000]븀\u0000\ndormant state."
    InfoMessage NacreneCity2_Text_SpecialExhibitionReplicaDark, 2
    VMJump L_0878

L_0873:
    // "Special Exhibition![f000]븁\u0000\nThis is a replica of the Light Stone--\nthe legendary Pokémon Reshiram's[f000]븀\u0000\ndormant state."
    InfoMessage NacreneCity2_Text_SpecialExhibitionReplicaLight, 2

L_0878:
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity2_Bg_UnknownScriptPlate:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "A plate with an unknown script carved\ninto it."
    InfoMessage NacreneCity2_Text_PlateUnknownScriptCarved, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity2_Bg_AncientMask:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "A mask that ancient people used to wear\nat festivals."
    InfoMessage NacreneCity2_Text_MaskAncientPeopleUsed, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity2_Bg_CarriedBones:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Bones that were once carried as weapons\nby a certain kind of Pokémon."
    InfoMessage NacreneCity2_Text_BonesWereOnceCarried, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

NacreneCity2_Movement_LenoraBurghCutscene_Npc9_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

NacreneCity2_Movement_FossilChoice_Player_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

NacreneCity2_Movement_FossilChoice_ScientistM52:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

NacreneCity2_Movement_FossilChoice_Player_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

NacreneCity2_Movement_LenoraBurghCutscene_Npc9_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

NacreneCity2_Movement_LenoraBurghCutscene_Npc9_3:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
