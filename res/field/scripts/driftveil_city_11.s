#include "asm/field_script.inc"
#include "text/script/driftveil_city_11.h"

    ScriptEntry DriftveilCity11_Npc_SchoolKidM
    ScriptEntry DriftveilCity11_Npc_SchoolKidF
    ScriptEntry DriftveilCity11_Npc_Socialite
    ScriptEntriesEnd

DriftveilCity11_Npc_SchoolKidM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "I gave the Pokémon a nickname!\nI also let it hold an item![f000]븀\u0000\nSo, please take good care of it!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity11_Text_GavePokemonNicknameAlso, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity11_Npc_SchoolKidF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Great! We can trade Pokémon using\nwireless communications[f000]븀\u0000\neven when we're apart!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity11_Text_GreatWeCanTrade, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity11_Npc_Socialite:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "He's trading Pokémon right after\nhe came to a foreign place...[f000]븁\u0000\nChildren have the gift to make friends."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity11_Text_HesTradingPokemonRight, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
