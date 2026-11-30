#include "asm/field_script.inc"
#include "text/script/undella_town_pokemon_center.h"

// Script plugin 13, from the zones that use this file

    ScriptEntry UndellaTownPokemonCenter_Npc_Nurse
    ScriptEntry UndellaTownPokemonCenter_Npc_Nurse_2
    ScriptEntry UndellaTownPokemonCenter_Npc_VillaPokefan
    ScriptEntry UndellaTownPokemonCenter_Npc_Lady
    ScriptEntry UndellaTownPokemonCenter_Npc_PokeBallShopper
    ScriptEntry UndellaTownPokemonCenter_Npc_FunfestMan
    ScriptEntriesEnd

UndellaTownPokemonCenter_Npc_VillaPokefan:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_UNDELLA_TOWN_POKEMON_CENTER_TALKED_TO_VILLA_POKEFAN
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00AE
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkSetConst 0x8020, 0
    TrainerCardGetSex 0x8020
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0066
    // "Hello, boy![f000]븁\u0000\nDo you have a villa in Undella?\nYou are rich![f000]븁\u0000\nAs a token of our new acquaintance,\nplease accept this![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, UndellaTownPokemonCenter_Text_HelloBoyHaveVilla, 8, 0, 0
    ActorMessageClose
    VMJump L_0074

L_0066:
    // "Hello, girl![f000]븁\u0000\nDo you have a villa in Undella?\nYou are rich![f000]븁\u0000\nAs a token of our new acquaintance,\nplease accept this![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, UndellaTownPokemonCenter_Text_HelloGirlHaveVilla, 8, 0, 0
    ActorMessageClose

L_0074:
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 537
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "Isn't the Prism Scale beautiful?\nIt may be good to let a Pokémon hold it."
    ActorMessage MSGFILE_SCRIPT, UndellaTownPokemonCenter_Text_IsntPrismScaleBeautiful, 8, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_UNDELLA_TOWN_POKEMON_CENTER_TALKED_TO_VILLA_POKEFAN
    VMJump L_00C2

L_00AE:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Isn't the Prism Scale beautiful?\nIt may be good to let a Pokémon hold it."
    ParentActorMessage MSGFILE_SCRIPT, UndellaTownPokemonCenter_Text_IsntPrismScaleBeautiful, 0, 0
    LastKeyWait
    ActorMessageClose

L_00C2:
    WorkSetConst 0x8020, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UndellaTownPokemonCenter_Npc_Lady:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Undella Bay's Abyssal Ruins\nhave messages carved into the walls..."
    ParentActorMessage MSGFILE_SCRIPT, UndellaTownPokemonCenter_Text_UndellaBaysAbyssalRuins, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UndellaTownPokemonCenter_Npc_PokeBallShopper:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I can buy the Poké Balls sold here,\nbecause somewhere, somebody[f000]븀\u0000\nis making them.[f000]븁\u0000\nThank you, person I don't know,\nmaking Poké Balls somewhere!"
    ParentActorMessage MSGFILE_SCRIPT, UndellaTownPokemonCenter_Text_CanBuyPokeBalls, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UndellaTownPokemonCenter_Npc_Nurse:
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

UndellaTownPokemonCenter_Npc_Nurse_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 12
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(Shop_Global_ClerkMenu)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

UndellaTownPokemonCenter_Npc_FunfestMan:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_FUNFEST_MISSION_MAN_UNDELLA_TOWN
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01E9
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Heh heh... Hey, you.\nIf someone offered you[f000]븀\u0000\na plain old Sitrus Berry for $1,000,[f000]븀\u0000\nwould you buy it?"
    ParentActorMessage MSGFILE_SCRIPT, UndellaTownPokemonCenter_Text_HehHehHeyIf, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01AE
    // "Heh heh...\nYou're all right.[f000]븁\u0000\nWell, whatever. If that's a price\nyou feel you agree with, then great![f000]븁\u0000\nThat's what shopping's all about, right?[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, UndellaTownPokemonCenter_Text_HehHehYoureAll, 0, 0
    VMJump L_01B8

L_01AE:
    // "Heh heh...\nFigured as much.[f000]븁\u0000\nWell, either way is fine. If you don't\nagree with the price, don't buy it...[f000]븁\u0000\nThat's what shopping's all about, right?[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, UndellaTownPokemonCenter_Text_HehHehFiguredMuch, 0, 0

L_01B8:
    MessageWindowCloseAll
    WordSetFunfestMission 0, 24, 0
    SEPlay SEQ_SE_FLD_133
    // "The Funfest Mission\n“[f000]ŀ\u0001\u0000\"[f000]븀\u0000\nhas been added to the Entralink."
    SystemMessage UndellaTownPokemonCenter_Text_FunfestMissionHasBeen, 0
    SEWait
    MessageWaitAdvance
    MessageWindowCloseAll
    // "Heh heh...[f000]븁\u0000\nWhat's important is\nwhether you agree or not!"
    ParentActorMessage MSGFILE_SCRIPT, UndellaTownPokemonCenter_Text_HehHehWhatsImportant, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_FUNFEST_MISSION_MAN_UNDELLA_TOWN
    VMJump L_01FD

L_01E9:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Heh heh...[f000]븁\u0000\nWhat's important is\nwhether you agree or not!"
    ParentActorMessage MSGFILE_SCRIPT, UndellaTownPokemonCenter_Text_HehHehWhatsImportant, 0, 0
    LastKeyWait
    ActorMessageClose

L_01FD:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
