#include "asm/field_script.inc"
#include "text/script/global_city_chatter.h"

    ScriptEntry CityChatter_Global_EverybodyGoes
    ScriptEntry CityChatter_Global_PeopleFromAllOver
    ScriptEntry CityChatter_Global_EnjoyWork
    ScriptEntry CityChatter_Global_BusinessCard
    ScriptEntry CityChatter_Global_BattlesSisters
    ScriptEntry CityChatter_Global_PokemonEggs
    ScriptEntry CityChatter_Global_WantSeeSoon
    ScriptEntry CityChatter_Global_AlwaysWalkHere
    ScriptEntry CityChatter_Global_TimeMoney
    ScriptEntry CityChatter_Global_WishShoes
    ScriptEntry CityChatter_Global_HadBattle
    ScriptEntry CityChatter_Global_GoHoenn
    ScriptEntry CityChatter_Global_WorkFrantically
    ScriptEntry CityChatter_Global_Baseball
    ScriptEntry CityChatter_Global_WorkAllOut
    ScriptEntry CityChatter_Global_Greetings
    ScriptEntry CityChatter_Global_HeyKid
    ScriptEntry CityChatter_Global_MotorbikeRider
    ScriptEntry CityChatter_Global_NightWind
    ScriptEntry CityChatter_Global_Zowieee
    ScriptEntry CityChatter_Global_FirstTime
    ScriptEntry CityChatter_Global_EveryDayCity
    ScriptEntry CityChatter_Global_OldSubway
    ScriptEntry CityChatter_Global_SleeplessCity
    ScriptEntry CityChatter_Global_BriskWalking
    ScriptEntry CityChatter_Global_PokestarStudios
    ScriptEntry CityChatter_Global_CasteliaNimbasa
    ScriptEntry CityChatter_Global_Crowd
    ScriptEntriesEnd

CityChatter_Global_EverybodyGoes:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Every day, everybody goes their own way."
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_EveryDayEverybodyGoes, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_PeopleFromAllOver:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "People from all over the world\ngather here in Castelia City.[f000]븁\u0000\nThis city is like a little world map!"
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_PeopleFromAllOver, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_EnjoyWork:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You need to enjoy your work.\nOtherwise life is boring![f000]븁\u0000\nBecause we spend most of the day\nat work."
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_NeedEnjoyWorkOtherwise, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_BusinessCard:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My business card has a picture of\nthe Pokémon I like best."
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_BusinessCardHasPicture, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_FirstTime:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I traveled with my Pokémon\nfor the first time in a long time.[f000]븁\u0000\nIt was fun!"
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_TraveledPokemonFirstTime, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_EveryDayCity:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Every day, the city has more people..."
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_EveryDayCityHas, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_BattlesSisters:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Pokémon battles with my sisters!\nThe more we battle,[f000]븀\u0000\nthe more we care about each other!"
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_PokemonBattlesSistersMore, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_PokemonEggs:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Pokémon Eggs!\nPokémon Eggs!"
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_PokemonEggsPokemonEggs, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_WantSeeSoon:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I want to see you soon..."
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_WantSeeSoon, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_AlwaysWalkHere:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I always walk here, so I can walk\neven with my eyes closed!"
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_AlwaysWalkHereCan, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_OldSubway:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'll turn an old subway train into\na habitat for fish Pokémon!"
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_IllTurnOldSubway, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_SleeplessCity:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "This city is a sleepless city...\nBut I need to sleep to dream..."
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_CitySleeplessCityBut, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_TimeMoney:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "They say time is money. But when you\nspend time, you can't get it back.[f000]븀\u0000\nI don't want to regret that."
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_TheySayTimeMoney, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_WishShoes:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I wish there were shoes\nthat recharge energy by walking!"
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_WishThereWereShoes, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_HadBattle:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Have you had a Pokémon battle\nwith the Gym Leader, Burgh?[f000]븁\u0000\nHe's a strange one, but he likes Pokémon\nvery much."
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_HaveHadPokemonBattle, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_GoHoenn:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I will go to the Hoenn region\nfor business."
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_WillGoHoennRegion, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_BriskWalking:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Brisk walking is a part of\nNinja training."
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_BriskWalkingPartNinja, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_PokestarStudios:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I want to go to Pokéstar Studios."
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_WantGoPokestarStudios, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_WorkFrantically:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "It's your choice to work frantically.\nIt's also your choice to slack off."
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_ItsChoiceWorkFrantically, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_Baseball:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Which should I watch, baseball\nor basketball?"
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_WhichShouldWatchBaseball, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_WorkAllOut:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When I work, I do it all out!\nWhen I loaf, I do it all out, too!"
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_WhenWorkAllOut, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_Greetings:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hello! Hello!\nGreetings are important, aren't they?"
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_HelloHelloGreetingsImportant, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_CasteliaNimbasa:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Castelia, Nimbasa,\nNimbasa, Castelia..."
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_CasteliaNimbasaNimbasaCastelia, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_Crowd:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Even in the crowd of people,\ndon't lose sight of yourself!"
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_EvenCrowdPeopleDont, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_HeyKid:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hey, hey, kid!\nIt's dangerous!"
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_HeyHeyKidIts, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_MotorbikeRider:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Will you become a motorbike rider\nwhen you grow up?"
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_WillBecomeMotorbikeRider, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_NightWind:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The night wind is piercing right through\nme... My motorbike is freezing, too..."
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_NightWindPiercingRight, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt

CityChatter_Global_Zowieee:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Zowieee!"
    ParentActorMessage MSGFILE_SCRIPT, GlobalCityChatter_Text_Zowieee, 0, 0
    LastKeyWait
    ActorMessageClose
    VMHalt
    .balign 4, 0
