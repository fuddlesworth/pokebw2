#include "asm/field_script.inc"
#include "text/script/route_2.h"

    ScriptEntry Route2_Init_Empty
    ScriptEntry Route2_Sign_Route2
    ScriptEntry Route2_Sign_Graffiti
    ScriptEntry Route2_Sign_TrainerTips
    ScriptEntry Route2_Npc_DawnStoneMusician
    ScriptEntry Route2_Npc_YoungsterGuy
    ScriptEntry Route2_Npc_YoungsterUnwell
    ScriptEntry Route2_Npc_LassBattles
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0

Route2_Init_Empty:
    VMStackPush EVENT_WORK_ROUTE_2_DAWN_STONE_MUSICIAN_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_004D
    WorkSetConst EVENT_WORK_0x4020, 17
    VMJump L_0053

L_004D:
    WorkSetConst EVENT_WORK_0x4020, 297

L_0053:
    VMHalt

Route2_Sign_Route2:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 2"
    MessagePlaceSign Route2_Text_Route2, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route2_Sign_Graffiti:
    ActorsPauseAll
    PlayerGetDirection 0x8020
    MedalIsObtained 0x8021, 18
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00B5
    SEPlay SEQ_SE_MESSAGE
    // "There's some graffiti\non the other side of the signboard...[f000]븁\u0000\nNothing ventured, nothing gained.\nMedals await the adventurous!"
    InfoMessage Route2_Text_TheresSomeGraffitiOther, 2
    LastKeyWait
    InfoMessageClose
    MedalGive 18
    VMJump L_00C7

L_00B5:
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 2"
    MessagePlaceSign Route2_Text_Route2_2, 3
    MessagePlaceSignClose

L_00C7:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route2_Sign_TrainerTips:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips![f000]븁\u0000\n\nPokémon that participate in battle\nreceive Exp. Points.[f000]븁\u0000\nHave your Pokémon battle often,\nand make them stronger and stronger!"
    MessagePlaceSign Route2_Text_TrainerTipsPokemonParticipate, 0
    MessagePlaceSignClose
    FlagSet EVENT_FLAG_READ_TRAINER_TIPS_ROUTE_2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route2_Npc_DawnStoneMusician:
    ActorsPauseAll
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    VMStackPush EVENT_WORK_ROUTE_2_DAWN_STONE_MUSICIAN_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0245
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PokemonPartyGetCount 0x8022, 0

L_0130:
    VMStackPush 0x8022
    VMStackPush 0x8023
    VMStackCmp CMP_GT
    VMJumpIf CMP_STACK, L_01A1
    PokemonPartyGetParam 0x8024, 0x8023, 10
    PokemonPartyIsEgg 0x8026, 0x8023
    VMStackPush 0x8024
    VMStackPushConst 116
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0195
    PokemonPartyGetSpecies EVENT_WORK_ROUTE_2_DAWN_STONE_MUSICIAN_STATE, 0x8023
    WordSetPokemonSpecies 0, EVENT_WORK_ROUTE_2_DAWN_STONE_MUSICIAN_STATE
    WorkSetConst 0x8025, 1

L_0195:
    WorkAdd 0x8023, 1
    VMJump L_0130

L_01A1:
    // "What could be the perfect\ninstrument for me?[f000]븁\u0000\nFor example...[f000]븁\u0000\nI want a strong impact--\nan impact as strong as a Pokémon[f000]븀\u0000\nwith a tough Ability like Solid Rock[f000]븀\u0000\nthat reduces the power[f000]븀\u0000\nof supereffective moves![f000]븁\u0000\nIf you have a Pokémon like that,\nplease show it to me!"
    ParentActorMessage MSGFILE_SCRIPT, Route2_Text_WhatCouldPerfectInstrument, 0, 0
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_023B
    MessageWaitAdvance
    // "Th-that [f000]ā\u0001\u0000...\nThat Ability is Solid Rock![f000]븁\u0000\n[f000]ā\u0001\u0000\nis as hard as a rock![f000]븁\u0000\nAnd has a rocking heart![f000]븁\u0000\nIn other words, it has an impact\nthat rocks those who see it![f000]븁\u0000\nSolid Rock... Like a hard rock...\nHard rock?![f000]븀\u0000\nCould that be the sound[f000]븀\u0000\nI've been looking for?[f000]븁\u0000\nAt any rate, thanks!\nTake this, OK?[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route2_Text_ThAbilitySolidRock, 0, 0
    ItemCheckSpace ITEM_DAWN_STONE, 1, 0x8027
    VMStackPush 0x8027
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01FF
    // "Oh, you can't fit any\nmore in your Bag."
    ParentActorMessage MSGFILE_SCRIPT, Route2_Text_OhCantFitAny, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_ROUTE_2_DAWN_STONE_MUSICIAN_STATE, 0
    VMJump L_0235

L_01FF:
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 109
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "What is this feeling\ncoursing through my veins?"
    ParentActorMessage MSGFILE_SCRIPT, Route2_Text_WhatFeelingCoursingThrough, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 1

L_0235:
    VMJump L_023F

L_023B:
    LastKeyWait
    MessageWindowCloseAll

L_023F:
    VMJump L_0289

L_0245:
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0272
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "What is this feeling\ncoursing through my veins?"
    ParentActorMessage MSGFILE_SCRIPT, Route2_Text_WhatFeelingCoursingThrough, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0289

L_0272:
    SEPlay SEQ_SE_MESSAGE
    WordSetPokemonSpecies 0, EVENT_WORK_ROUTE_2_DAWN_STONE_MUSICIAN_STATE
    // "Jugga jya jaaaan![f000]븁\u0000\nDeedley deeedly deeedly deeedly,\nmeedley meedley meedley meedley,[f000]븀\u0000\nMEEEEEEE![f000]븁\u0000\nYeeeeah! Your [f000]ā\u0001\u0000's\nhard-rockin' Ability opened my eyes![f000]븁\u0000\nJuggah juggah jah!\nDuddah daaaaaah, bwan![f000]븁\u0000\nThat's it! I should join Roxie's band!\nI could rock out with her! Dual guitars![f000]븀\u0000\nAwesome!"
    ParentActorMessage MSGFILE_SCRIPT, Route2_Text_JuggaJyaJaaaanDeedley, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0289:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route2_Npc_YoungsterGuy:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Know what?[f000]븁\u0000\nYou know the guy at the ledge\non Route 19? He's my rival!"
    ParentActorMessage MSGFILE_SCRIPT, Route2_Text_KnowWhatKnowGuy, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route2_Npc_YoungsterUnwell:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My Pokémon aren't feeling well,\nso I'm not walking in the tall grass.[f000]븁\u0000\nOh, wait... You have eight Badges!\nEep! I'm so embarrassed![f000]븁\u0000\nYou already know this stuff!\nI shouldn't try to show off!"
    ParentActorMessage MSGFILE_SCRIPT, Route2_Text_PokemonArentFeelingWell, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route2_Npc_LassBattles:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Battles between Pokémon Trainers\nare serious affairs you can't run from![f000]븁\u0000\nI mean, more than anything, you can't\nrun away from other Trainers[f000]븀\u0000\nin front of your beloved Pokémon!"
    ParentActorMessage MSGFILE_SCRIPT, Route2_Text_BattlesBetweenPokemonTrainers, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
