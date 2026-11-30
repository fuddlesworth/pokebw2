#include "asm/field_script.inc"
#include "text/script/castelia_city_pokemon_center.h"

// Script plugin 13, from the zones that use this file

    ScriptEntry CasteliaCityPokemonCenter_Npc_NurseCounterRight
    ScriptEntry CasteliaCityPokemonCenter_Npc_NurseCounterLeft
    ScriptEntry CasteliaCityPokemonCenter_Npc_PersonFavoritePokemon
    ScriptEntry CasteliaCityPokemonCenter_Npc_SmasherGeonet
    ScriptEntry CasteliaCityPokemonCenter_Init_PlaceActors
    ScriptEntry CasteliaCityPokemonCenter_Npc_ClerkFennel
    ScriptEntry CasteliaCityPokemonCenter_Npc_PokemonCryAuDiNo
    ScriptEntriesEnd

CasteliaCityPokemonCenter_Init_PlaceActors:
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    PlayerGetGPosition 0x8020, 0x8021
    VMStackPushFlag EVENT_FLAG_CASTELIA_CITY_POKEMON_CENTER_TALKED_TO_SMASHER_GEONET
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_007E
    VMStackPush 0x8020
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMStackPush 0x8021
    VMStackPushConst 12
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_006C
    VMJump L_007E

L_006C:
    ActorSetGPosition 8, 7, 0, 12, 0
    WorkSetConst EVENT_WORK_LOCAL_01, 1

L_007E:
    RTCallGlobal SCRIPT_ID(MysteryGift_Global_InitSetPosition)
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8020, 0
    VMHalt

CasteliaCityPokemonCenter_Npc_SmasherGeonet:
    ActorsPauseAll
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    PlayerGetDirection 0x8022
    UnityTowerGetVisitorCountry 0x8023
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_CASTELIA_CITY_POKEMON_CENTER_TALKED_TO_SMASHER_GEONET
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0130
    // "Wanna recover Pokémon?\nOh, soooooorry![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCityPokemonCenter_Text_WannaRecoverPokemonOh, 0, 0
    MessageWindowCloseAll
    WorkCmpConst 0x8022, 0
    VMJumpIf CMP_EQ, L_00FB
    WorkCmpConst 0x8022, 3
    VMJumpIf CMP_EQ, L_00FB
    VMJump L_0109

L_00FB:
    ActorCommandExec 8, CasteliaCityPokemonCenter_Movement_SmasherGeonet_Smasher_1
    VMJump L_012A

L_0109:
    WorkCmpConst 0x8022, 2
    VMJumpIf CMP_EQ, L_011C
    VMJump L_012A

L_011C:
    ActorCommandExec 8, CasteliaCityPokemonCenter_Movement_SmasherGeonet_Smasher_2
    VMJump L_012A

L_012A:
    VMSleep 8
    ActorCommandWait

L_0130:
    // "Do you know Geonet?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCityPokemonCenter_Text_KnowGeonet, 8, 2, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0179
    // "You! You, using Geonet!\nI'll tell you something good[f000]븀\u0000\nbecause you're great.[f000]븁\u0000\nWith the latest technology, we can trade\nPokémon with people far away![f000]븁\u0000\n...I know it sounds crazy,\nbut give it a try. You'll be surprised!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCityPokemonCenter_Text_UsingGeonetIllTell, 8, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_01CC

L_0179:
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_01B2
    // "Oh! You know Geonet!\nGreat, great![f000]븁\u0000\nThis is even greater, lemme tell ya![f000]븁\u0000\nIf you try Geonet, you can register\nthe place where you live!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCityPokemonCenter_Text_OhKnowGeonetGreat, 8, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_01CC

L_01B2:
    ActorCommandExec 8, CasteliaCityPokemonCenter_Movement_SmasherGeonet_Smasher_3
    ActorCommandWait
    // "You see the globe on the second floor\nof this Pokémon Center?[f000]븁\u0000\nThat is Geonet.[f000]븁\u0000\nIf you check on Geonet, you can register\nthe place where you live!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCityPokemonCenter_Text_SeeGlobeSecondFloor, 8, 2, 0
    LastKeyWait
    MessageWindowCloseAll

L_01CC:
    FlagSet EVENT_FLAG_CASTELIA_CITY_POKEMON_CENTER_TALKED_TO_SMASHER_GEONET
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

CasteliaCityPokemonCenter_Movement_SmasherGeonet_Smasher_1:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    MoveEnd

CasteliaCityPokemonCenter_Movement_SmasherGeonet_Smasher_2:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    MoveEnd

CasteliaCityPokemonCenter_Movement_SmasherGeonet_Smasher_3:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

CasteliaCityPokemonCenter_Npc_NurseCounterRight:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 255
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCityPokemonCenter_Npc_NurseCounterLeft:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 3
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0

CasteliaCityPokemonCenter_Npc_PersonFavoritePokemon:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PokemonPartyGetCount 0x8024, 4
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_02C3
    VMCall L_02CF
    VMJump L_02C9

L_02C3:
    VMCall L_02DF

L_02C9:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_02CF:
    // "I want to know\neveryone's favorite kind of Pokémon!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCityPokemonCenter_Text_WantKnowEveryonesFavorite, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMReturn

L_02DF:
    PokemonPartyIsEgg 0x8025, 0
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0308
    // "Your favorite is that Egg, isn't it?"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCityPokemonCenter_Text_FavoriteEggIsnt, 0, 0
    VMJump L_0317

L_0308:
    WordSetPartyPokemonSpecies 0, 0
    // "Your favorite is [f000]ā\u0001\u0000, isn't it?"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCityPokemonCenter_Text_FavoriteIsnt, 0, 0

L_0317:
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0342
    TrainerCardSetFavePokemon 0
    // "Yes, I was right! I thought so!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCityPokemonCenter_Text_YesRightThought, 0, 0
    VMJump L_0374

L_0342:
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0365
    // "...Oh? Your favorite really is that Egg,\nisn't it?"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCityPokemonCenter_Text_OhFavoriteReallyEgg, 0, 0
    VMJump L_0374

L_0365:
    WordSetPartyPokemonSpecies 0, 0
    // "What? Your favorite isn't [f000]ā\u0001\u0000?!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCityPokemonCenter_Text_WhatFavoriteIsnt, 0, 0

L_0374:
    LastKeyWait
    MessageWindowCloseAll
    VMReturn

CasteliaCityPokemonCenter_Npc_ClerkFennel:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Fennel has moved to Castelia City![f000]븁\u0000\nFennel is a professor who is\nresearching about Pokémon Trainers!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCityPokemonCenter_Text_FennelHasMovedCastelia, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCityPokemonCenter_Npc_PokemonCryAuDiNo:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 531, 0
    // "Au-di-no?"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCityPokemonCenter_Text_AuDiNo, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
