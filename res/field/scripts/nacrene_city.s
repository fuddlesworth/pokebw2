#include "asm/field_script.inc"
#include "text/script/nacrene_city.h"

    ScriptEntry NacreneCity_Init_Setup
    ScriptEntry NacreneCity_Sign_PearlPlace
    ScriptEntry NacreneCity_Sign_CafeWarehouse
    ScriptEntry NacreneCity_Sign_Museum
    ScriptEntry NacreneCity_Trigger_UxieAppears
    ScriptEntry NacreneCity_Npc_UxieBattle
    ScriptEntry NacreneCity_Npc_BackersF
    ScriptEntry NacreneCity_Npc_Villager
    ScriptEntry NacreneCity_Npc_Man
    ScriptEntry NacreneCity_Npc_BackpackerF
    ScriptEntry NacreneCity_Npc_Accordion
    ScriptEntry NacreneCity_Npc_SchoolKidF
    ScriptEntry NacreneCity_Npc_SchoolKidF_2
    ScriptEntry NacreneCity_Bg_MuseumSchedule
    ScriptEntry NacreneCity_Bg_SpecialExhibit
    ScriptEntry NacreneCity_Npc_CafeTalker
    ScriptEntry NacreneCity_Npc_Dancer
    ScriptEntry NacreneCity_Npc_ClerkF
    ScriptEntry NacreneCity_Npc_Artist
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

NacreneCity_Init_Setup:
    VMStackPushFlag EVENT_FLAG_NACRENE_CITY_HIDE_UXIE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_NACRENE_CITY_UXIE_APPEARS_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_008D
    FlagSet EVENT_FLAG_NACRENE_CITY_HIDE_UXIE
    WorkSetConst EVENT_WORK_NACRENE_CITY_UXIE_APPEARS_STATE, 1

L_008D:
    VMHalt

NacreneCity_Sign_PearlPlace:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Nacrene City\nA Pearl of a Place"
    MessagePlaceSign NacreneCity_Text_NacreneCityPearlPlace, 1
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity_Sign_CafeWarehouse:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Café Warehouse[f000]븁\u0000\n\nTry our delicious specials\non Wednesdays and Saturdays!"
    MessagePlaceSign NacreneCity_Text_CafeWarehouseTryOur, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity_Sign_Museum:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Nacrene Museum"
    MessagePlaceSign NacreneCity_Text_NacreneMuseum, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity_Npc_BackersF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "These old textile storehouses\nare being reused as studios.[f000]븁\u0000\nHow innovative![f000]븁\u0000\nNew ideas create new values, don't they!"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity_Text_TheseOldTextileStorehouses, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity_Npc_Villager:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hey, Trainer! Step inside for a moment!"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity_Text_HeyTrainerStepInside, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity_Npc_Man:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You see, I believed it would become\npopular because it was a storehouse!"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity_Text_SeeBelievedWouldBecome, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity_Npc_BackpackerF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The rail line was abandoned, and\nthe storehouses went unused...[f000]븁\u0000\nThen young people with artistic\naspirations started renting them[f000]븀\u0000\ncheaply as art studios.[f000]븁\u0000\nIf people hadn't been so creative,\nPokémon might be living here now."
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity_Text_RailLineAbandonedStorehouses, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity_Npc_Accordion:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My accordion's heavy!\nIt weighs over 20 pounds."
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity_Text_AccordionsHeavyWeighsOver, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity_Npc_SchoolKidF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "What do you call a storehouse\nyou can't find? A where-house!"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity_Text_WhatCallStorehouseCant, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity_Npc_SchoolKidF_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "How many houses could a warehouse\nwear if a warehouse could wear houses?"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity_Text_HowManyHousesCould, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity_Npc_Dancer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Walking on abandoned railroad tracks...\nEveryone does it sometimes, right?"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity_Text_WalkingAbandonedRailroadTracks, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity_Npc_ClerkF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I was just collecting the Pokémon\nI like, and before I knew it, I had six!"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity_Text_JustCollectingPokemonLike, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity_Npc_Artist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The one trying to draw\nSmeargle's move Sketch is me!"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity_Text_OneTryingDrawSmeargles, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity_Trigger_UxieAppears:
    ActorsPauseAll
    // "A mysterious presence can be felt here!\nCheck the surrounding area?"
    SystemMessage NacreneCity_Text_MysteriousPresenceCanFelt, 2
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_029E
    MessageWindowCloseAll
    FlagReset EVENT_FLAG_NACRENE_CITY_HIDE_UXIE
    WorkSetConst EVENT_WORK_NACRENE_CITY_UXIE_APPEARS_STATE, 2
    PlayerGetDirection 0x8020
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0241
    ActorCommandExec 255, NacreneCity_Movement_UxieAppears_Player
    ActorCommandWait

L_0241:
    VMSleep 30
    PVPlay 480, 0
    // "Kyouuuun!"
    InfoMessage NacreneCity_Text_Kyouuuun, 1
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    PlayerGetGPosition 0x8021, 0x8022
    ActorAdd 0
    ActorSetGPosition 0, 633, 2, 580, 3
    WorkSub 0x8022, 2
    ActorMoveLinear 0, 0x8021, 0, 0x8022, 48
    ActorSetGPosition 0, 0x8021, 0, 0x8022, 2
    ActorCommandExec 0, NacreneCity_Movement_UxieAppears_PokemonUxie
    ActorCommandWait
    VMSleep 16
    VMJump L_02A0

L_029E:
    MessageWindowCloseAll

L_02A0:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity_Npc_UxieBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 480, 0
    // "Kyouuuun!"
    ScreamMessage NacreneCity_Text_Kyouuuun, 2
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    CallWildBattle 480, 65, 1
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02F4
    FlagSet EVENT_FLAG_NACRENE_CITY_HIDE_UXIE
    WorkSetConst EVENT_WORK_NACRENE_CITY_UXIE_APPEARS_STATE, 3
    ActorDelete 0
    CallWildBattleEnd
    VMJump L_02F6

L_02F4:
    CallWildLose

L_02F6:
    WildBattleGetResult 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_030D
    VMJump L_0317

L_030D:
    FlagSet EVENT_FLAG_NACRENE_CITY_UXIE_ENCOUNTERED
    VMJump L_0347

L_0317:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_0337
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0337
    VMJump L_0347

L_0337:
    // "Uxie went flying off somewhere..."
    SystemMessage NacreneCity_Text_UxieWentFlyingOff, 2
    LastKeyWait
    SystemMessageClose
    VMJump L_0347

L_0347:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

NacreneCity_Movement_UxieAppears_Player:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

NacreneCity_Movement_UxieAppears_PokemonUxie:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

NacreneCity_Bg_MuseumSchedule:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Nacrene Museum\nExhibit Schedule"
    InfoMessage NacreneCity_Text_NacreneMuseumExhibitSchedule, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity_Bg_SpecialExhibit:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Special Exhibit\nThat Pokémon's dormant form!"
    InfoMessage NacreneCity_Text_SpecialExhibitPokemonsDormant, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NacreneCity_Npc_CafeTalker:
    ActorsPauseAll
    WordSetLoadJoinAvenueName 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I heard there's a café in [f000]Ĺ\u0001\u0000\nwhere Pokémon can eat![f000]븁\u0000\nMaybe I should go try it and see how it\ncompares to Café Warehouse!"
    ParentActorMessage MSGFILE_SCRIPT, NacreneCity_Text_HeardTheresCafeWhere, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
