#include "asm/field_script.inc"
#include "text/script/driftveil_city_13.h"

    ScriptEntry DriftveilCity13_Npc_Clerk
    ScriptEntry DriftveilCity13_Npc_BattleGirl
    ScriptEntry DriftveilCity13_Npc_Artist
    ScriptEntriesEnd

DriftveilCity13_Npc_Clerk:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Getting to know someone\ncreates both joy and sorrow.[f000]븁\u0000\nPuns that were funny when you first met\nget old when you hear them all the time."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity13_Text_GettingKnowSomeoneCreates, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity13_Npc_BattleGirl:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "As the Gym Leader of Nimbasa City,\nElesa has a shockingly packed schedule.[f000]븁\u0000\nThat's what you'd expect\nfrom an electrifying model!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity13_Text_GymLeaderNimbasaCity, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity13_Npc_Artist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Three years ago, Team Plasma talked me\ninto letting my dear Pokémon go.[f000]븁\u0000\nEver since, I've been staying\nin hotels as I please.[f000]븁\u0000\n...To be honest, I feel lonely,\nbut it's a good thing not to have Pokémon[f000]븀\u0000\nwho'll be left behind and feel sad[f000]븀\u0000\nafter I pass away..."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity13_Text_ThreeYearsAgoTeam, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
