#include "asm/field_script.inc"
#include "text/script/floccesy_town.h"

    ScriptEntry FloccesyTown_Init_SetNpcPosition
    ScriptEntry FloccesyTown_Init_SetPosition
    ScriptEntry FloccesyTown_Trigger_AlderIntro
    ScriptEntry FloccesyTown_Trigger_AlderTalk
    ScriptEntry FloccesyTown_Trigger_AlderLeave
    ScriptEntry FloccesyTown_Trigger_MovePlayerA
    ScriptEntry FloccesyTown_Trigger_MovePlayerB
    ScriptEntry FloccesyTown_Npc_Alder
    ScriptEntry FloccesyTown_Npc_Villager
    ScriptEntry FloccesyTown_Npc_SaveAdvice
    ScriptEntry FloccesyTown_Npc_Artist
    ScriptEntry FloccesyTown_Npc_Pokefan
    ScriptEntry FloccesyTown_Sign_Prophecy
    ScriptEntry FloccesyTown_Npc_BackersF
    ScriptEntry FloccesyTown_Sign_ClockTower
    ScriptEntry FloccesyTown_Npc_ShyGirl
    ScriptEntry FloccesyTown_Trigger_BiancaPokedex
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

FloccesyTown_Init_SetNpcPosition:
    VMStackPush EVENT_WORK_FLOCCESY_TOWN_ALDER_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0083
    ObjInitNPCGPosition 0, 1, 113, 2, 669
    VMJump L_00B2

L_0083:
    VMStackPush EVENT_WORK_FLOCCESY_TOWN_ALDER_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_FLOCCESY_TOWN_ALDER_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_00B2
    ObjInitNPCGPosition 0, 3, 111, 2, 669

L_00B2:
    VMHalt

FloccesyTown_Init_SetPosition:
    VMHalt

FloccesyTown_Trigger_AlderIntro:
    ActorsPauseAll
    ActorCommandExec 0, FloccesyTown_Movement_AlderIntro_Npc0_1
    ActorCommandWait
    PlayerGetGPosition 0x8022, 0x8023
    VMStackPush 0x8023
    VMStackPushConst 695
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_00F5
    ActorWalkRoute 0, 110, 0x8023, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 0, FloccesyTown_Movement_AlderIntro_Npc0_2
    ActorCommandWait

L_00F5:
    WordSetPlayerName 0
    // "Alder: Oh, that's right! [f000]Ā\u0001\u0000,\nare your Pokémon well?[f000]븁\u0000\nYour Pokémon are always doing\ntheir best for you, the Trainer,[f000]븀\u0000\nso you must always be kind to them![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_AlderOhThatsRight, 0, 0, 0
    // "My house is just a little farther![f000]븁\u0000\nStop by the Pokémon Center\nfirst if you'd like![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_HouseJustLittleFarther, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, FloccesyTown_Movement_AlderIntro_Npc0_3
    ActorCommandWait
    ActorSetGPosition 0, 113, 2, 669, 1
    WorkSetConst EVENT_WORK_FLOCCESY_TOWN_ALDER_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyTown_Movement_AlderIntro_Npc0_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

FloccesyTown_Movement_AlderIntro_Npc0_3:
    Move MOVEMENT_WALK_RIGHT_8F, 3
    Move MOVEMENT_WALK_UP_8F, 11
    MoveEnd

FloccesyTown_Trigger_AlderTalk:
    ActorsPauseAll
    PlayerGetGPosition 0x8022, 0x8023
    VMStackPush 0x8022
    VMStackPushConst 113
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0187
    WorkSub 0x8023, 1
    ActorWalkRoute 0, 0x8022, 0x8023, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 0, FloccesyTown_Movement_AlderTalk_Npc0_1
    ActorCommandWait

L_0187:
    // "Alder: Hey, this way!\nShall we start training?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_AlderHeyWayShall, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, FloccesyTown_Movement_AlderTalk_Npc0_2
    ActorCommandWait
    // "By the way...why are you\nholding two Town Maps?[f000]븁\u0000\n...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_ByWayWhyHolding, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, FloccesyTown_Movement_AlderTalk_Npc0_3
    ActorCommandWait
    // "Oh ho!\nIt's your friend's Town Map, is it?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_OhHoItsFriends, 0, 0, 0
    MessageWindowCloseAll
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01E3
    WordSetPokemonSpecies 0, 501
    VMJump L_0206

L_01E3:
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0201
    WordSetPokemonSpecies 0, 498
    VMJump L_0206

L_0201:
    WordSetPokemonSpecies 0, 495

L_0206:
    // "Your friend is the one with\nthe [f000]ā\u0001\u0000, isn't he?[f000]븁\u0000\nIt just so happens, he was training\nhis Pokémon on Route 20...[f000]븁\u0000\nWell, if that's the case, you should\ngo give him the Town Map first![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_FriendOneIsntHe, 0, 0, 0
    MessageWindowCloseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x718000, 0x2001f, 0x29a5000, 40
    ActorCommandExec 0, FloccesyTown_Movement_AlderTalk_Npc0_4
    ActorCommandWait
    EvCameraWait
    // "Just follow this road.\nIt goes to Route 20![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_JustFollowRoadGoes, 0, 0, 0
    MessageWindowCloseAll
    EvCameraMoveToDefault 40
    ActorWalkRoute 0, 111, 669, 1, 8, 0
    ActorCommandWait
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    ActorCommandExec 0, FloccesyTown_Movement_AlderTalk_Npc0_5
    ActorCommandWait
    WorkSetConst EVENT_WORK_FLOCCESY_TOWN_ALDER_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

FloccesyTown_Movement_AlderTalk_Npc0_4:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

FloccesyTown_Trigger_AlderLeave:
    ActorsPauseAll
    ActorCommandExec 0, FloccesyTown_Movement_AlderTalk_Npc0_3
    ActorCommandWait
    PlayerGetGPosition 0x8022, 0x8023
    VMStackPush 0x8023
    VMStackPushConst 668
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02C3
    ActorCommandExec 255, FloccesyTown_Movement_AlderTalk_Npc0_1
    ActorCommandExec 0, FloccesyTown_Movement_AlderLeave_Npc0_1
    VMJump L_02E6

L_02C3:
    VMStackPush 0x8023
    VMStackPushConst 670
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02E6
    ActorCommandExec 255, FloccesyTown_Movement_AlderLeave_Npc0_1
    ActorCommandExec 0, FloccesyTown_Movement_AlderTalk_Npc0_1

L_02E6:
    ActorCommandWait
    // "Just follow this road.\nIt goes to Route 20![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_JustFollowRoadGoes, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 255, FloccesyTown_Movement_AlderLeave_Player
    VMSleep 8
    ActorCommandExec 0, FloccesyTown_Movement_AlderTalk_Npc0_5
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0312:
    // "Alder: Oh! It looks like you've\ndelivered the Town Map to your friend![f000]븁\u0000\nHrm...[f000]븁\u0000\nYou were only gone a moment,\nbut you and your Pokémon have grown.[f000]븁\u0000\nWhy, I could almost mistake you\nfor someone else![f000]븁\u0000\nWell then. Instead of training you,\nI would like you and your Pokémon[f000]븀\u0000\nto give me a hand![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_AlderOhLooksLike, 0, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 0, 107, 662, 1, 8, 0
    VMSleep 16
    ActorCommandExec 255, FloccesyTown_Movement_AlderIntro_Npc0_2
    ActorCommandWait
    BMCreateHandleByGPosition 0x8020, 1, 107, 661
    BMHndAudioVisualAnimPlay 0x8020, 0
    BMHndAnimWait 0x8020
    ActorCommandExec 0, FloccesyTown_Movement_AlderLeave_Npc0_2
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 0
    SEWait
    BMHndAudioVisualAnimPlay 0x8020, 1
    BMHndAnimWait 0x8020
    BMReleaseHandle 0x8020
    WorkSetConst EVENT_WORK_FLOCCESY_TOWN_ALDER_STATE, 4
    FlagSet EVENT_FLAG_FLOCCESY_TOWN_HIDE_ALDER
    VMReturn

FloccesyTown_Trigger_MovePlayerA:
    ActorsPauseAll
    PlayerGetGPosition 0x8022, 0x8023
    ActorWalkRoute 0, 0x8022, 669, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 0, FloccesyTown_Movement_AlderLeave_Npc0_1
    ActorCommandWait
    VMCall L_0312
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyTown_Trigger_MovePlayerB:
    ActorsPauseAll
    PlayerGetGPosition 0x8022, 0x8023
    ActorWalkRoute 0, 0x8022, 668, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 0, FloccesyTown_Movement_AlderTalk_Npc0_1
    ActorCommandWait
    VMCall L_0312
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    VMNop
    VMStackMul
    DebugPrint 12
    DebugStack 254
    VMNop

FloccesyTown_Trigger_BiancaPokedex:
    ActorsPauseAll
    WordSetPlayerName 0
    ActorNew 113, 662, 0, 251, 249, 0
    WorkSetConst 0x8024, 0
    TrainerCardGetSex 0x8024
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0423
    // "Bianca: Heeey![f000]븁\u0000"
    InfoMessage FloccesyTown_Text_BiancaHeeey, 2
    VMJump L_0428

L_0423:
    // "Bianca: Hey there![f000]븁\u0000"
    InfoMessage FloccesyTown_Text_BiancaHeyThere, 2

L_0428:
    MessageWindowCloseAll
    WorkSetConst 0x8024, 0
    BGMPlay SEQ_BGM_E_BERU
    ActorCommandExec 255, FloccesyTown_Movement_AlderIntro_Npc0_2
    ActorCommandWait
    PlayerGetGPosition 0x8022, 0x8023
    WorkSub 0x8022, 2
    ActorWalkRoute 251, 0x8022, 0x8023, 1, 8, 1
    ActorCommandWait
    // "I'm sorry![f000]븁\u0000\nI forgot to upgrade the Pokédex\nthat I gave you![f000]븁\u0000\nI'm going to add the Habitat List!\nIt's an amazing feature![f000]븁\u0000\nI'm just going to borrow your\nPokédex for a second![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_ImSorryForgotUpgrade, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 251, FloccesyTown_Movement_AlderLeave_Player
    ActorCommandWait
    SEPlay SEQ_SE_SW_ZKN_KAIHOU
    // "[f000]Ā\u0001\u0000's Pokédex\nwas upgraded!"
    SystemMessage FloccesyTown_Text_SPokedexUpgraded, 0
    SEWait
    MessageWaitAdvance
    SystemMessageClose
    PokemonDexEnableHabitatList
    // "With the Habitat List, you can check\nwhich Pokémon are in the area![f000]븁\u0000\nIt's a mode in the Pokédex![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_HabitatListCanCheck, 251, 0, 0
    // "To use it, open up the Pokédex\nand tap the Habitat List button[f000]븀\u0000\non the lower left of the Touch Screen![f000]븁\u0000\nNext, pick the area you want to see![f000]븁\u0000\nYou can see all the Pokémon that live in\nthat area. It even tells you which ones[f000]븀\u0000\nyou've already caught![f000]븁\u0000\nWould you like to hear\nmy explanation again?"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_UseOpenUpPokedex, 251, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04EE
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8025, 0

L_04BF:
    VMStackPush 0x8025
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04E8
    // "To use it, open up the Pokédex\nand tap the Habitat List button[f000]븀\u0000\non the lower left of the Touch Screen![f000]븁\u0000\nNext, pick the area you want to see![f000]븁\u0000\nYou can see all the Pokémon that live in\nthat area. It even tells you which ones[f000]븀\u0000\nyou've already caught![f000]븁\u0000\nWould you like to hear\nmy explanation again?"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_UseOpenUpPokedex, 251, 0, 0
    YesNoWindow 0x8025
    VMJump L_04BF

L_04E8:
    WorkSetConst 0x8025, 0

L_04EE:
    MessageWindowCloseAll
    ActorCommandExec 251, FloccesyTown_Movement_AlderTalk_Npc0_3
    ActorCommandWait
    // "I have a tip for you![f000]븁\u0000\nWhen you're walking down\na path, you'll sometimes see[f000]븀\u0000\nrustling grass![f000]븀\u0000\nIf you go to that spot...[f000]븁\u0000\nWell, I'll let the rest\nbe a surprise![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_HaveTipWhenYoure, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 251, FloccesyTown_Movement_AlderLeave_Npc0_1
    ActorCommandWait
    VMSleep 16
    ActorCommandExec 251, FloccesyTown_Movement_AlderTalk_Npc0_5
    ActorCommandWait
    // "Filling up the Pokédex will\nmake your world bigger![f000]븁\u0000\nSo go to many different places\nand meet many different Pokémon, OK?[f000]븁\u0000\nSee you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_FillingUpPokedexWill, 251, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 251, 113, 662, 1, 8, 0
    VMSleep 16
    BGMChangeMap
    ActorCommandWait
    ActorDelete 251
    WorkSetConst EVENT_WORK_FLOCCESY_TOWN_BIANCA_POKEDEX_STATE, 2
    HollowRivalSetValue 3, 0
    FlagSet EVENT_FLAG_ASPERTIA_CITY_HIDE_BIANCA_CGEAR
    FlagSet EVENT_FLAG_ASPERTIA_CITY_HIDE_CHEREN_AND_BIANCA
    WorkSetConst EVENT_WORK_ASPERTIA_CITY_BIANCA_CHEREN_REUNION_STATE, 4
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyTown_Npc_Alder:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Just follow this road.\nIt goes right to Route 20![f000]븁\u0000\nI'll be waiting here until you\ndeliver the Town Map!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_JustFollowRoadGoes_2, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyTown_Npc_Villager:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "People always think the past\nor the future would be so wonderful.[f000]븁\u0000\nBut the great time we're\nspending with Pokémon[f000]븀\u0000\nis right now!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_PeopleAlwaysThinkPast, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyTown_Npc_SaveAdvice:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I always save a record of my adventure,\nso I don't forget what I've done so far![f000]븀\u0000\nIt's a good idea for any Trainer!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_AlwaysSaveRecordAdventure, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyTown_Npc_Artist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You see, in Floccesy Ranch,\nwild Pokémon might surprise you![f000]븁\u0000\nAt times like that, only your\nown Pokémon can help you out!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_SeeFloccesyRanchWild, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyTown_Npc_Pokefan:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "In the morning, my Pokémon come\nto wake me up when they're hungry.[f000]븁\u0000\nAt night, my Pokémon get tired\nfrom playing and take up the whole bed![f000]븁\u0000\nOh! It fills me with so much joy!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_MorningPokemonComeWake, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyTown_Sign_Prophecy:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Floccesy Town\nProphecy Flocks Here"
    MessagePlaceSign FloccesyTown_Text_FloccesyTownProphecyFlocks, 1
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyTown_Sign_ClockTower:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "It's an old clock tower..."
    MessagePlaceSign FloccesyTown_Text_ItsOldClockTower, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyTown_Npc_BackersF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Are you happy you're\nable to train Pokémon?"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_HappyYoureAbleTrain, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0665
    // "Right?!\nMe too!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_RightToo, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0673

L_0665:
    // "Huh? But you're traveling\nwith Pokémon!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_HuhButYoureTraveling, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0673:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FloccesyTown_Npc_ShyGirl:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Want to know what Alder taught me?"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_WantKnowWhatAlder, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06B6
    // "He said the Pokémon you throw out at\nthe start of battle is the one[f000]븀\u0000\nin the upper-left slot in your party![f000]븁\u0000\nThat's why I put a Pokémon I want\nto make stronger or a Pokémon that's[f000]븀\u0000\nalready tough in that spot!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_HeSaidPokemonThrow, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_06C4

L_06B6:
    // "You're being too bashful!\nIt's a good opportunity! Ask away!"
    ParentActorMessage MSGFILE_SCRIPT, FloccesyTown_Text_YoureBeingTooBashful, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_06C4:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

FloccesyTown_Movement_AlderLeave_Npc0_2:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

FloccesyTown_Movement_AlderLeave_Player:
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

FloccesyTown_Movement_AlderLeave_Npc0_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

FloccesyTown_Movement_AlderTalk_Npc0_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

FloccesyTown_Movement_AlderIntro_Npc0_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

FloccesyTown_Movement_AlderTalk_Npc0_5:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

FloccesyTown_Movement_AlderTalk_Npc0_3:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

FloccesyTown_Movement_AlderTalk_Npc0_2:
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
