#include "asm/field_script.inc"
#include "text/script/castelia_city_19.h"

    ScriptEntry CasteliaCity19_Npc_ScientistDirector
    ScriptEntry CasteliaCity19_Npc_PersonGame
    ScriptEntry CasteliaCity19_Npc_PersonDesigner
    ScriptEntry CasteliaCity19_Npc_DeveloperMorimoto
    ScriptEntry CasteliaCity19_Npc_DeveloperNishino
    ScriptEntry CasteliaCity19_Npc_PersonSoundDesigner
    ScriptEntry CasteliaCity19_Npc_BackersGreeting
    ScriptEntry CasteliaCity19_Npc_PersonNowEr
    ScriptEntry CasteliaCity19_Npc_ScientistCold
    ScriptEntriesEnd

CasteliaCity19_Npc_ScientistDirector:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    PokemonDexIsComplete 0x8020, 3
    PokemonDexIsComplete 0x8021, 1
    DebugPrint 0x8020
    DebugPrint 0x8021
    VMStackPush EVENT_WORK_LOCAL_0A
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0075
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Pokédex.\nHow did you obtain so many Pokémon?[f000]븁\u0000\nObviously, you caught some by yourself,\nbut you can't complete the Pokédex[f000]븀\u0000\nby just catching them, right?[f000]븁\u0000\nYou probably traded Pokémon\nwith your friends and people[f000]븀\u0000\nall over the world to complete it...[f000]븁\u0000\nIf that's the case, the Pokédex is\nnot only a wealth of Pokémon information[f000]븀\u0000\nbut also a compilation of[f000]븀\u0000\nyour communication with others."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_PokedexHowDidObtain, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_019D

L_0075:
    VMStackPushFlag EVENT_FLAG_CASTELIA_CITY_19_TALKED_TO_DIRECTOR_A
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00FF
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00E5
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hello!\nI am the Game Director.[f000]븁\u0000\nOh! You've caught every kind of\nPokémon in Unova![f000]븁\u0000\nIt's truly amazing!\nNow, we'll give you an award!![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_HelloAmGameDirector_2, 0, 0
    MessageWindowCloseAll
    FadeOutBlackQ
    FadeWait
    FieldClose
    CallPokedexDiploma 0, 0
    FieldOpen
    FadeInBlackQ
    FadeWait
    // "I will send this award certificate\nto your house!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_WillSendAwardCertificate, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    MedalGive 44
    FlagReset EVENT_FLAG_ASPERTIA_CITY_2_HIDE_UNOVA_DEX_AWARD_PASSERBY
    FlagSet EVENT_FLAG_CASTELIA_CITY_19_TALKED_TO_DIRECTOR_A
    WorkSetConst EVENT_WORK_LOCAL_0A, 1
    VMJump L_00F9

L_00E5:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hello!\nI am the Game Director.[f000]븁\u0000\nAh! You are working on your Pokédex!\nIf you fill it up a lot, please let me see!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_HelloAmGameDirector, 0, 0
    LastKeyWait
    ActorMessageClose

L_00F9:
    VMJump L_019D

L_00FF:
    VMStackPushFlag EVENT_FLAG_CASTELIA_CITY_19_TALKED_TO_DIRECTOR_B
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0189
    VMStackPush 0x8021
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_016F
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hello!\nI am the Game Director.[f000]븁\u0000\nOh?[f000]븁\u0000\nBy any chance, did you...\nobtain all the Pokémon and[f000]븀\u0000\ncomplete your Pokédex?[f000]븁\u0000\nGreat.[f000]븁\u0000\nI am very happy\nthat you made great efforts[f000]븀\u0000\nto obtain so many Pokémon.[f000]븁\u0000\nPlease, please, please\nallow me to present you with this award![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_HelloAmGameDirector_3, 0, 0
    MessageWindowCloseAll
    FadeOutBlackQ
    FadeWait
    FieldClose
    CallPokedexDiploma 1, 0
    FieldOpen
    FadeInBlackQ
    FadeWait
    // "I will send this award certificate\nto your house, too!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_WillSendAwardCertificate_2, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    MedalGive 45
    FlagReset EVENT_FLAG_ASPERTIA_CITY_2_HIDE_NATIONAL_DEX_AWARD_PASSERBY
    FlagSet EVENT_FLAG_CASTELIA_CITY_19_TALKED_TO_DIRECTOR_B
    WorkSetConst EVENT_WORK_LOCAL_0A, 1
    VMJump L_0183

L_016F:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hello!\nI am the Game Director.[f000]븁\u0000\nAh! You are working on your Pokédex!\nIf you fill it up a lot, please let me see!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_HelloAmGameDirector, 0, 0
    LastKeyWait
    ActorMessageClose

L_0183:
    VMJump L_019D

L_0189:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Pokédex.\nHow did you obtain so many Pokémon?[f000]븁\u0000\nObviously, you caught some by yourself,\nbut you can't complete the Pokédex[f000]븀\u0000\nby just catching them, right?[f000]븁\u0000\nYou probably traded Pokémon\nwith your friends and people[f000]븀\u0000\nall over the world to complete it...[f000]븁\u0000\nIf that's the case, the Pokédex is\nnot only a wealth of Pokémon information[f000]븀\u0000\nbut also a compilation of[f000]븀\u0000\nyour communication with others."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_PokedexHowDidObtain, 0, 0
    LastKeyWait
    ActorMessageClose

L_019D:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity19_Npc_PersonGame:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "A game is something\nto think about, program,[f000]븀\u0000\nand, at the end, hope for![f000]븁\u0000\nWork! Work!\nWork! Please work!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_GameSomethingThinkAbout, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity19_Npc_PersonDesigner:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I am the Graphic Designer.[f000]븁\u0000\nTo draw something I've never seen,\nI need to observe a lot of objects.[f000]븁\u0000\nNot only do I have to look at them,\nbut also I need to analyze them[f000]븀\u0000\nand truly absorb them."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_AmGraphicDesignerDraw, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity19_Npc_DeveloperMorimoto:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_028A
    VMStackPushFlag EVENT_FLAG_DAILY_CASTELIA_CITY_19_DEVELOPER_MORIMOTO
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_021D
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You think about battles very thoroughly.[f000]븁\u0000\nI lost, but I learned a lot from you.\nBesides, it was fun![f000]븁\u0000\nCome back again tomorrow."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_ThinkAboutBattlesVery, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0284

L_021D:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "A tip for getting strong\nin Pokémon battles...[f000]븁\u0000\nLet me see.\nI guess the most important thing is...[f000]븀\u0000\nhaving a lot of battles![f000]븁\u0000\nDo you want to battle?"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_TipGettingStrongPokemon, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0276
    // "Well, let's begin![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_WellLetsBegin, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_GAME_FREAK_MORIMOTO_2, 0, 0
    VMCall L_046D
    // "You think about battles very thoroughly.[f000]븁\u0000\nI lost, but I learned a lot from you.\nBesides, it was fun![f000]븁\u0000\nCome back again tomorrow."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_ThinkAboutBattlesVery, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_DAILY_CASTELIA_CITY_19_DEVELOPER_MORIMOTO
    VMJump L_0284

L_0276:
    // "OK. I hope we can battle next time."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_OkHopeWeCan, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0284:
    VMJump L_031E

L_028A:
    VMStackPushFlag EVENT_FLAG_DAILY_CASTELIA_CITY_19_DEVELOPER_MORIMOTO
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02B7
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You think about battles very thoroughly.[f000]븁\u0000\nI lost, but I learned a lot from you.\nBesides, it was fun![f000]븁\u0000\nCome back again tomorrow."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_ThinkAboutBattlesVery, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_031E

L_02B7:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh! You've become strong! I can tell.\nDo you want to have a battle with me?"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_OhYouveBecomeStrong, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0310
    // "Well, let's begin![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_WellLetsBegin_2, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_GAME_FREAK_MORIMOTO, 0, 0
    VMCall L_046D
    // "You think about battles very thoroughly.[f000]븁\u0000\nI lost, but I learned a lot from you.\nBesides, it was fun![f000]븁\u0000\nCome back again tomorrow."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_ThinkAboutBattlesVery, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_DAILY_CASTELIA_CITY_19_DEVELOPER_MORIMOTO
    VMJump L_031E

L_0310:
    // "No?[f000]븁\u0000\nI've been raising Pokémon, thinking about\ntheir Abilities and just the right[f000]븀\u0000\ncombination of held items.[f000]븁\u0000\nWhat a pity..."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_NoIveBeenRaising, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_031E:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity19_Npc_DeveloperNishino:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03D3
    VMStackPushFlag EVENT_FLAG_DAILY_CASTELIA_CITY_19_DEVELOPER_NISHINO
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0366
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Awww! What great Pokémon![f000]븁\u0000\nThe great number of steps seems to have\nincreased their trust in you...[f000]븁\u0000\nI hope we can battle again tomorrow."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_AwwwWhatGreatPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_03CD

L_0366:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm Snorlax.[f000]븁\u0000\nNo, no. I'm the Planner![f000]븁\u0000\nI don't mean to butt in, but the\nitem Leftovers is important, isn't it?[f000]븁\u0000\nIt's pretty useful in battle.\nDo you want to battle and test it?"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_ImSnorlaxNoNo, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03BF
    // "I like to win using my favorite Pokémon![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_LikeWinUsingFavorite, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_GAME_FREAK_NISHINO, 0, 0
    VMCall L_046D
    // "Awww! What great Pokémon![f000]븁\u0000\nThe great number of steps seems to have\nincreased their trust in you...[f000]븁\u0000\nI hope we can battle again tomorrow."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_AwwwWhatGreatPokemon, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_DAILY_CASTELIA_CITY_19_DEVELOPER_NISHINO
    VMJump L_03CD

L_03BF:
    // "No?! Really?\nMy Pokémon are pretty, though..."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_NoReallyPokemonPretty, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_03CD:
    VMJump L_0467

L_03D3:
    VMStackPushFlag EVENT_FLAG_DAILY_CASTELIA_CITY_19_DEVELOPER_NISHINO
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0400
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Awww! What great Pokémon![f000]븁\u0000\nThe great number of steps seems to have\nincreased their trust in you...[f000]븁\u0000\nI hope we can battle again tomorrow."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_AwwwWhatGreatPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0467

L_0400:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm Snorlax.[f000]븁\u0000\nNo, no. I'm the Planner![f000]븁\u0000\nI don't mean to butt in, but the\nitem Leftovers is important, isn't it?[f000]븁\u0000\nIt's pretty useful in battle.\nDo you want to battle and test it?"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_ImSnorlaxNoNo, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0459
    // "I like to win using my favorite Pokémon![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_LikeWinUsingFavorite, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_GAME_FREAK_NISHINO_2, 0, 0
    VMCall L_046D
    // "Awww! What great Pokémon![f000]븁\u0000\nThe great number of steps seems to have\nincreased their trust in you...[f000]븁\u0000\nI hope we can battle again tomorrow."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_AwwwWhatGreatPokemon, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_DAILY_CASTELIA_CITY_19_DEVELOPER_NISHINO
    VMJump L_0467

L_0459:
    // "No?! Really?\nMy Pokémon are pretty, though..."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_NoReallyPokemonPretty, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0467:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_046D:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_048C
    CallTrainerBattleEnd
    VMJump L_048E

L_048C:
    CallTrainerLose

L_048E:
    VMReturn

CasteliaCity19_Npc_PersonSoundDesigner:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm the Sound Designer. I just woke up.\nI wonder what kind of music people like."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_ImSoundDesignerJust, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity19_Npc_BackersGreeting:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hello!\nThis is GAME FREAK."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_HelloGameFreak, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity19_Npc_PersonNowEr:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Now, er, I'm, er...[f000]븁\u0000\nI'm thinking, er, a new plan of, er...[f000]븁\u0000\n...Of a game."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_NowErImEr, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity19_Npc_ScientistCold:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "This place is cold because we have to\nkeep the server cool."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity19_Text_PlaceColdBecauseWe, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
