#include "asm/field_script.inc"
#include "text/script/nuvema_town.h"

    ScriptEntry NuvemaTown_Sign_Town
    ScriptEntry NuvemaTown_Sign_PlayerHouse
    ScriptEntry NuvemaTown_Sign_CherenHouse
    ScriptEntry NuvemaTown_Sign_BiancaHouse
    ScriptEntry NuvemaTown_Sign_JuniperLab
    ScriptEntry NuvemaTown_Npc_BackersM
    ScriptEntry NuvemaTown_Npc_BackersF
    ScriptEntry NuvemaTown_Npc_Twins
    ScriptEntry NuvemaTown_Init_Setup
    ScriptEntriesEnd

NuvemaTown_Init_Setup:
    VMStackPush EVENT_WORK_CAVE_OF_BEING_LAKE_TRIO_STATE
    VMStackPushConst 4
    VMStackCmp CMP_NE
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_004F
    HollowRivalSetValue 0, 10

L_004F:
    VMHalt

NuvemaTown_Sign_Town:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Nuvema Town\nThe Start of Something Big!"
    MessagePlaceSign NuvemaTown_Text_NuvemaTownStartSomething, 1
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTown_Sign_PlayerHouse:
    ActorsPauseAll
    MemoryLinkIsPlayerLinked 2, EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_00A4
    WordSetMemoryLinkPlayerName 2, 0
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "[f000]Ā\u0001\u0000's House"
    MessagePlaceSign NuvemaTown_Text_SHouse, 2
    MessagePlaceSignClose
    VMJump L_00B6

L_00A4:
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "...'s House"
    MessagePlaceSign NuvemaTown_Text_SHouse_2, 2
    MessagePlaceSignClose

L_00B6:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTown_Sign_CherenHouse:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Cheren's House"
    MessagePlaceSign NuvemaTown_Text_CherensHouse, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTown_Sign_BiancaHouse:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Bianca's House"
    MessagePlaceSign NuvemaTown_Text_BiancasHouse, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTown_Sign_JuniperLab:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Juniper Pokémon Lab"
    MessagePlaceSign NuvemaTown_Text_JuniperPokemonLab, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTown_Npc_BackersM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The power of science is amazing![f000]븁\u0000\nNow you can use infrared to trade\nPokémon and have battles--[f000]븀\u0000\nall in the blink of an eye!"
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTown_Text_PowerScienceAmazingNow, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTown_Npc_BackersF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Do you think traveling with Pokémon\nchanges people?"
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTown_Text_ThinkTravelingPokemonChanges, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0163
    // "Me too! Traveling and thinking about many\nthings can definitely make a difference!"
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTown_Text_TooTravelingThinkingAbout, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0171

L_0163:
    // "You're right! It's fine to just enjoy the\njourney without overthinking it!"
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTown_Text_YoureRightItsFine, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0171:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTown_Npc_Twins:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Know what? On my next birthday,\nProfessor Juniper is going to[f000]븀\u0000\ngive me a Pokémon as a present![f000]븁\u0000\nI'll get a Pokédex, too, of course![f000]븁\u0000\nMaybe I'll grow up to be a Pokémon\nprofessor, or a Champion![f000]븁\u0000\nI haven't decided yet, but\nI'll pick my own dream to pursue!"
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTown_Text_KnowWhatNextBirthday, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
