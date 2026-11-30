#include "asm/field_script.inc"
#include "text/script/pokestar_studios_5.h"

    ScriptEntry PokestarStudios5_Init_SetPosition
    ScriptEntry PokestarStudios5_Event_FirstClassDressingRoom
    ScriptEntry PokestarStudios5_Npc_TopStarA
    ScriptEntry PokestarStudios5_Npc_TopStarB
    ScriptEntry PokestarStudios5_Npc_OwnPokemon
    ScriptEntry PokestarStudios5_Npc_GuardRoom
    ScriptEntry PokestarStudios5_Bg_FanLetters
    ScriptEntry PokestarStudios5_Bg_WornOutBag
    ScriptEntry PokestarStudios5_Bg_Mirror
    ScriptEntry PokestarStudios5_Bg_Bottles
    ScriptEntry PokestarStudios5_Bg_Costumes
    ScriptEntry PokestarStudios5_Bg_GoldCostume
    ScriptEntriesEnd

PokestarStudios5_Init_SetPosition:
    VMStackPush EVENT_WORK_POKESTAR_STUDIOS_SPECIAL_DAY_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0051
    ActorSetGPosition 0, 12, 0, 16, 2

L_0051:
    VMHalt

PokestarStudios5_Event_FirstClassDressingRoom:
    ActorsPauseAll
    WordSetPlayerName 0
    // "This is a first-class, ultra-deluxe\ndressing room that only stars recognized[f000]븀\u0000\nby Mr. Deeoh can use![f000]븁\u0000\nFrom now on, only you have\npermission to use this room freely![f000]븁\u0000\nSee you, [f000]Ā\u0001\u0000!\nI'm looking forward to[f000]븀\u0000\nseeing your next movie!"
    ActorMessage MSGFILE_SCRIPT, PokestarStudios5_Text_FirstClassUltraDeluxe, 0, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    ActorCommandExec 0, PokestarStudios5_Movement_FirstClassDressingRoom_Npc0
    ActorCommandWait
    ActorSetGPosition 0, 12, 0, 30, 2
    WorkSetConst EVENT_WORK_POKESTAR_STUDIOS_SPECIAL_DAY_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PokestarStudios5_Movement_FirstClassDressingRoom_Npc0:
    Move MOVEMENT_WALK_RIGHT_8F, 7
    MoveEnd

PokestarStudios5_Npc_TopStarA:
    ActorsPauseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Top stars always have such\ngreat faces...[f000]븁\u0000\n[f000]Ā\u0001\u0000, your eyelids\nshine brighter than any eye shadow![f000]븁\u0000\nJust like the boss when he\nwas younger..."
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios5_Text_TopStarsAlwaysHave, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios5_Npc_TopStarB:
    ActorsPauseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Top stars always have such\ngreat faces...[f000]븁\u0000\n[f000]Ā\u0001\u0000, your lips\nare glossier than any lipstick![f000]븁\u0000\nJust like the boss when he\nwas younger..."
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios5_Text_TopStarsAlwaysHave_2, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios5_Npc_OwnPokemon:
    ActorsPauseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hey, [f000]Ā\u0001\u0000,\nare you using your own Pokémon[f000]븀\u0000\nwhen you shoot movies?[f000]븁\u0000\nPokémon are actors, too![f000]븁\u0000\nIf they act well in movies, they'll\nalso become like shining stars!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios5_Text_HeyUsingOwnPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios5_Npc_GuardRoom:
    ActorsPauseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm the guard for this room.\nI've been waiting for your arrival.[f000]븁\u0000\nWhen I was young, my boss was...[f000]븁\u0000\nMr. Brycen...[f000]븁\u0000\nYou're the third star\nto use this dressing room."
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios5_Text_ImGuardRoomIve, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios5_Bg_FanLetters:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a lot of fan letters!"
    InfoMessage PokestarStudios5_Text_ItsLotFanLetters, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios5_Bg_WornOutBag:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's packed with worn-\nout, old movie scripts...[f000]븁\u0000\n“Shuckle-Berry Finneon\"[f000]븁\u0000\n“The Kricketune of Castelia Square\"[f000]븁\u0000\n“The Black Clamperl\"[f000]븁\u0000\n“Saint Geodude and the Dragonite\"[f000]븁\u0000\n“Make Way for Ducklett\"[f000]븁\u0000\n“The Boxcar Cinccino\"[f000]븁\u0000\n“The Trumpet of the Swanna\"[f000]븁\u0000\n“The Legend of Sleepy Drowzee\"[f000]븁\u0000\n“Little Wurmple\"[f000]븁\u0000\n“A Tale of Two Skitty\"[f000]븁\u0000\n“The Safari Zone Book\"[f000]븁\u0000\n“The Tale of Betty Buneary\"[f000]븁\u0000\n“One Basculin, Two Basculin,\nRed-Striped Basculin,[f000]븀\u0000\nBlue-Striped Basculin\"[f000]븁\u0000\n“The Empoleon's New Clothes\"[f000]븁\u0000\n“The Cobalion and the Sandshrew\"[f000]븁\u0000\n“The House at Foongus Corner\"[f000]븁\u0000\n“The Reluctant Dragonite\"[f000]븁\u0000\n“Three Little Tepig\"[f000]븁\u0000\n“Rip Van Dwebble\"[f000]븁\u0000\n“Galvantula's Travels\"[f000]븁\u0000\n“Galvantula's Travels 2:\nEelektrik Boogaloo\"[f000]븁\u0000\n“The Golett\"[f000]븁\u0000\n“The Pokey Little Lillipup\"[f000]븁\u0000\n“Enspoinklopedia Brown\"[f000]븁\u0000\n“Snivy in Ivyland\""
    InfoMessage PokestarStudios5_Text_ItsPackedWornOut, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios5_Bg_Mirror:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a huge mirror that looks\nlike it will reach the ceiling!"
    InfoMessage PokestarStudios5_Text_ItsHugeMirrorLooks, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios5_Bg_Bottles:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "These vividly colored bottles\nare for makeup..."
    InfoMessage PokestarStudios5_Text_TheseVividlyColoredBottles, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios5_Bg_Costumes:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "There are costumes with lamé fabric!\nThe gold gleams in the light!"
    InfoMessage PokestarStudios5_Text_ThereCostumesLameFabric, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios5_Bg_GoldCostume:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a costume made of gold lamé!\nIt gleams in the light![f000]븁\u0000\nThere's also a dress with a Swanna\nDoll that wraps around the waist!"
    InfoMessage PokestarStudios5_Text_ItsCostumeMadeGold, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
