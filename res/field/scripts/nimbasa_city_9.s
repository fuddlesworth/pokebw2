#include "asm/field_script.inc"
#include "text/script/nimbasa_city_9.h"

    ScriptEntry NimbasaCity9_Npc_Roughneck
    ScriptEntry NimbasaCity9_Npc_BackersF
    ScriptEntry NimbasaCity9_Npc_Gentleman
    ScriptEntry NimbasaCity9_Npc_Poet
    ScriptEntry NimbasaCity9_Npc_BattleGirl
    ScriptEntry NimbasaCity9_Npc_PokefanM
    ScriptEntry NimbasaCity9_Npc_Youngster
    ScriptEntry NimbasaCity9_Npc_Lass
    ScriptEntriesEnd

NimbasaCity9_Npc_Roughneck:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "We love sports.\nWatching games is great, but we enjoy[f000]븀\u0000\nwatching practices, too!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity9_Text_WeLoveSportsWatching, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity9_Npc_BackersF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "New styles of basketball and tennis\ncreated by people and Pokémon...[f000]븀\u0000\nThese may be advanced forms of sports."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity9_Text_NewStylesBasketballTennis, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity9_Npc_Gentleman:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_0x00dc
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0085
    // "Hey! Now! There!\nAh! No! No, no![f000]븁\u0000\nYes! Yes, yes!\nThat's right! Ha![f000]븁\u0000\nWhy don't you do it like I said?!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity9_Text_HeyNowThereAh, 0, 0
    VMJump L_008F

L_0085:
    // "I watch them practice quietly.\nBecause I trust the athletes!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity9_Text_WatchThemPracticeQuietly, 0, 0

L_008F:
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity9_Npc_Poet:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hm-hum! I can copy that play in my\nnext game."
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity9_Text_HmHumCanCopy, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity9_Npc_BattleGirl:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Did you see it?\nThat's a great muscle move![f000]븁\u0000\nGood muscle! Good hustle!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity9_Text_DidSeeThatsGreat, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity9_Npc_PokefanM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh! This could be a once-in-a-lifetime\ngame! I might witness history!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity9_Text_OhCouldOnceLifetime, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity9_Npc_Youngster:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Woooow! Coooool!\nSomeday I want to be on that court!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity9_Text_WoooowCooooolSomedayWant, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NimbasaCity9_Npc_Lass:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "I believe in big money!\n...No, I mean I will gain glory!"
    ParentActorMessage MSGFILE_SCRIPT, NimbasaCity9_Text_BelieveBigMoneyNo, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
