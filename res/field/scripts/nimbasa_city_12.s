#include "asm/field_script.inc"
#include "text/script/nimbasa_city_12.h"

    ScriptEntry NimbasaCity12_Npc_AceTrainerM
    ScriptEntry NimbasaCity12_Npc_AceTrainerF
    ScriptEntry NimbasaCity12_Npc_Socialite
    ScriptEntry NimbasaCity12_Npc_PokefanF
    ScriptEntry NimbasaCity12_Npc_PokemonCry
    ScriptEntriesEnd

NimbasaCity12_Npc_AceTrainerM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When you battle with a friend via\nwireless communications, you can[f000]븀\u0000\nuse the Wonder Launcher rule[f000]븀\u0000\nto use items in battle!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity12_Text_WhenBattleFriendVia, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity12_Npc_AceTrainerF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "As the Wonder Launcher's energy\ncharges up, you get more points.[f000]븁\u0000\nYou can spend those points\nto use various battle items."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity12_Text_WonderLaunchersEnergyCharges, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity12_Npc_Socialite:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "A few years ago, Nimbasa's\nglitz and glamor was pleasant,[f000]븀\u0000\nbut recently it's too much for me...[f000]븁\u0000\nMaybe I should go relax in the country.\nMy Pokémon might find that[f000]븀\u0000\nmore comfortable as well."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity12_Text_FewYearsAgoNimbasas, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity12_Npc_PokefanF:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0099
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "So about those people whose Pokémon\nwere stolen...[f000]븁\u0000\nI hear former Team Plasma members\ncame around and returned the Pokémon[f000]븀\u0000\nthey took from a guy.[f000]븁\u0000\nBut is that enough?\nI'm not satisfied by that!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity12_Text_AboutThosePeopleWhose, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_00AD

L_0099:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I hear that some people's Pokémon\nwere stolen by Team Plasma,[f000]븀\u0000\nand they still haven't been reunited."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity12_Text_HearSomePeoplesPokemon, 0, 0
    LastKeyWait
    ActorMessageClose

L_00AD:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity12_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 535, 0
    // "Tyyyym!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity12_Text_Tyyyym, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
