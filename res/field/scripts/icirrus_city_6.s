#include "asm/field_script.inc"
#include "text/script/icirrus_city_6.h"

    ScriptEntry IcirrusCity6_Npc_Chairman
    ScriptEntry IcirrusCity6_Npc_FanClub
    ScriptEntry IcirrusCity6_Npc_Pokemon1
    ScriptEntry IcirrusCity6_Npc_Pokemon2
    ScriptEntry IcirrusCity6_Npc_Pokemon3
    ScriptEntry IcirrusCity6_Npc_Pokemon4
    ScriptEntry IcirrusCity6_Npc_Pokemon5
    ScriptEntriesEnd

IcirrusCity6_Npc_Chairman:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_ICIRRUS_CITY_6_CHAIRMAN_STORY_1
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0049
    // "Ahem![f000]븁\u0000\nI am the chairman who loves Pokémon the\nmost among Pokéfans in the entire world![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_AhemAmChairmanWho, 2, 0, 0
    FlagSet EVENT_FLAG_ICIRRUS_CITY_6_CHAIRMAN_STORY_1

L_0049:
    // "If you are a Trainer, will you show me\nhow you are raising your Pokémon[f000]븀\u0000\nwith loving care?"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_IfTrainerWillShow, 2, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0315
    // "Oh!\nWhich Pokémon will you show me?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_OhWhichPokemonWill, 2, 0, 0
    ActorMessageClose
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    CallPokemonSelect 0, 0x8021, 0x8020, 0
    VMStackPush 0x8021
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02FF
    WorkSetConst 0x8022, 0
    PokemonPartyIsEgg 0x8022, 0x8020
    VMStackPush 0x8022
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00D8
    // "Well...it's a bit hard to tell how much\nthat Egg has grown."
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_WellItsBitHard, 2, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_02F9

L_00D8:
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    PokemonPartyGetParam 0x8023, 0x8020, 153
    PokemonPartyGetParam 0x8024, 0x8020, 158
    WordSetPartyPokemonSpecies 0, 0x8020
    WordSetNumber 1, 0x8023, 3
    WordSetNumber 2, 0x8024, 3
    WorkSub 0x8024, 0x8023
    // "Oh! This [f000]ā\u0001\u0000 was level [f000]Ȃ\u0001\u0001\nwhen you met, but now it's level [f000]Ȃ\u0001\u0002![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_OhLevelWhenMet, 2, 0, 0
    VMStackPush 0x8024
    VMStackPushConst 99
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_019B
    // "You've raised it very well.\nIt's received a lot of love from you.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_YouveRaisedVeryWell, 2, 0, 0
    VMStackPushFlag EVENT_FLAG_ICIRRUS_CITY_6_CHAIRMAN_STORY_4
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0189
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 221
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "That is a token of gratitude for showing\nme your great love for your Pokémon!"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_TokenGratitudeShowingGreat, 2, 0, 0
    FlagSet EVENT_FLAG_ICIRRUS_CITY_6_CHAIRMAN_STORY_4
    VMJump L_0195

L_0189:
    // "Well, you showed me good stuff![f000]븁\u0000\nPlease keep raising your Pokémon\nwith loving care!"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_WellShowedGoodStuff, 2, 0, 0

L_0195:
    VMJump L_02F5

L_019B:
    VMStackPush 0x8024
    VMStackPushConst 50
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0217
    // "You've raised it quite well.\nI feel your love for this Pokémon.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_YouveRaisedQuiteWell, 2, 0, 0
    VMStackPushFlag EVENT_FLAG_ICIRRUS_CITY_6_CHAIRMAN_STORY_3
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0205
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 224
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "That is a token of gratitude for showing\nme your great love for your Pokémon!"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_TokenGratitudeShowingGreat, 2, 0, 0
    FlagSet EVENT_FLAG_ICIRRUS_CITY_6_CHAIRMAN_STORY_3
    VMJump L_0211

L_0205:
    // "Well, you showed me good stuff![f000]븁\u0000\nPlease keep raising your Pokémon\nwith loving care!"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_WellShowedGoodStuff, 2, 0, 0

L_0211:
    VMJump L_02F5

L_0217:
    VMStackPush 0x8024
    VMStackPushConst 25
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0293
    // "You've raised it well.\nYou must be affectionate.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_YouveRaisedWellMust, 2, 0, 0
    VMStackPushFlag EVENT_FLAG_ICIRRUS_CITY_6_CHAIRMAN_STORY_2
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0281
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 216
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "That is a token of gratitude for showing\nme your great love for your Pokémon!"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_TokenGratitudeShowingGreat, 2, 0, 0
    FlagSet EVENT_FLAG_ICIRRUS_CITY_6_CHAIRMAN_STORY_2
    VMJump L_028D

L_0281:
    // "Well, you showed me good stuff![f000]븁\u0000\nPlease keep raising your Pokémon\nwith loving care!"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_WellShowedGoodStuff, 2, 0, 0

L_028D:
    VMJump L_02F5

L_0293:
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02B8
    // "What? It has not grown at all.[f000]븁\u0000\nStill, if you travel with your Pokémon\nfrom now on, I am sure it will grow!"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_WhatHasNotGrown, 2, 0, 0
    VMJump L_02F5

L_02B8:
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_02E9
    // "I see! Although it's just a smidgen,\nI can feel your love for your Pokémon.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_SeeAlthoughItsJust, 2, 0, 0
    // "Well, you showed me good stuff![f000]븁\u0000\nPlease keep raising your Pokémon\nwith loving care!"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_WellShowedGoodStuff, 2, 0, 0
    VMJump L_02F5

L_02E9:
    // "...Hmmm.\nIt's hard to tell..."
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_HmmmItsHardTell, 2, 0, 0

L_02F5:
    LastKeyWait
    ActorMessageClose

L_02F9:
    VMJump L_030F

L_02FF:
    // "You're a shy Trainer, aren't you?"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_YoureShyTrainerArent, 2, 0, 0
    LastKeyWait
    ActorMessageClose

L_030F:
    VMJump L_0325

L_0315:
    // "You're a shy Trainer, aren't you?"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_YoureShyTrainerArent, 2, 0, 0
    LastKeyWait
    ActorMessageClose

L_0325:
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8020, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity6_Npc_FanClub:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Welcome to the Pokémon Fan Club.[f000]븁\u0000\nShall I check how friendly your Pokémon\nis toward you?"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_WelcomePokemonFanClub, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0519
    ActorMessageClose
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    CallPokemonSelect 0, 0x8027, 0x8026, 0
    VMStackPush 0x8027
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0503
    WorkSetConst 0x8028, 0
    PokemonPartyIsEgg 0x8028, 0x8026
    VMStackPush 0x8028
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03DA
    // "I can't tell whether or not you and\nthe Egg are close friends."
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_CantTellWhetherNot, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_04FD

L_03DA:
    WordSetPartyPokemonSpecies 0, 0x8026
    // "Oh, my. Your [f000]ā\u0001\u0000...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_Oh, 0, 0, 0
    WorkSetConst 0x8029, 0
    PokemonPartyGetHappiness 0x8029, 0x8026
    VMStackPush 0x8029
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0420
    // "By any chance, you...[f000]븁\u0000\nAre you a very strict person?\nI feel that it really doesn't like you..."
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_ByAnyChanceVery, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_04FD

L_0420:
    VMStackPush 0x8029
    VMStackPushConst 255
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0449
    // "It is super friendly to you!\nI'm a bit jealous!"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_SuperFriendlyImBit, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_04FD

L_0449:
    VMStackPush 0x8029
    VMStackPushConst 200
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0472
    // "It is quite friendly to you!\nYou must be a kind person!"
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_QuiteFriendlyMustKind, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_04FD

L_0472:
    VMStackPush 0x8029
    VMStackPushConst 150
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_049B
    // "It is friendly to you.\nIt must be happy with you."
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_FriendlyMustHappy, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_04FD

L_049B:
    VMStackPush 0x8029
    VMStackPushConst 100
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_04C4
    // "It is a little friendly to you...\nThat's what I'm getting."
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_LittleFriendlyThatsWhat, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_04FD

L_04C4:
    VMStackPush 0x8029
    VMStackPushConst 50
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_04ED
    // "The relationship is neither good\nnor bad... It looks neutral."
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_RelationshipNeitherGoodNor, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_04FD

L_04ED:
    // "Hmmm...\nIt may not like you very much."
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_HmmmMayNotLike, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_04FD:
    VMJump L_0513

L_0503:
    // "Oh, you are so shy! Come on,\ndon't hide your Pokémon from me."
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_OhShyComeDont, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_0513:
    VMJump L_0529

L_0519:
    // "Oh, you are so shy! Come on,\ndon't hide your Pokémon from me."
    ActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_OhShyComeDont, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_0529:
    WorkSetConst 0x8029, 0
    WorkSetConst 0x8028, 0
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8026, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity6_Npc_Pokemon1:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 517, 0
    // "Muuun!"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_Muuun, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity6_Npc_Pokemon2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 552, 0
    // "Glibalugga!"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_Glibalugga, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity6_Npc_Pokemon3:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 531, 0
    // "Dii?"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_Dii, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity6_Npc_Pokemon4:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 580, 0
    // "Quaa!"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_Quaa, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity6_Npc_Pokemon5:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 524, 0
    // "Rola."
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity6_Text_Rola, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
