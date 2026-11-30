#include "asm/field_script.inc"
#include "text/script/mistralton_city_2.h"

    ScriptEntry MistraltonCity2_Npc_Lass
    ScriptEntry MistraltonCity2_Npc_YoungsterAerialAce
    ScriptEntry MistraltonCity2_Npc_PokemonCry
    ScriptEntry MistraltonCity2_Npc_Farmer
    ScriptEntriesEnd

MistraltonCity2_Npc_Lass:
    ActorsPauseAll
    TrainerCardHasBadge 0x8008, 5
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0047
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Woooosh! Whooosh![f000]븁\u0000\nThe wind blows really hard\nin Skyla's Gym!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity2_Text_WooooshWhoooshWindBlows, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0088

L_0047:
    VMStackPushFlag EVENT_FLAG_MISTRALTON_CITY_RECEIVED_DUCKLET_TREASURE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0074
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Ruuunwaaaay! Ruuunwaaaay!\nA Technical Machine on the ruuuunwaaaay!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity2_Text_RuuunwaaaayRuuunwaaaayTechnicalMachine, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0088

L_0074:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Ruuunwaaaay! Ruuunwaaaay!\nRacing there is so much fun![f000]븁\u0000\nHey, hey, which Pokémon\nflies the fastest?"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity2_Text_RuuunwaaaayRuuunwaaaayRacingThere, 0, 0
    LastKeyWait
    ActorMessageClose

L_0088:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity2_Npc_YoungsterAerialAce:
    ActorsPauseAll
    TrainerCardHasBadge 0x8008, 5
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C3
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If you have a Gym Badge from Mistralton,\nI'll tell you something cool!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity2_Text_IfHaveGymBadge, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0108

L_00C3:
    VMStackPushFlag EVENT_FLAG_MISTRALTON_CITY_RECEIVED_DUCKLET_TREASURE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00F4
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Wow! A Jet Badge! You won against Skyla!\nOK, I'll tell you something cool![f000]븁\u0000\nWe left our treasure at the edge of\nthe runway!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity2_Text_WowJetBadgeWon, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagReset EVENT_FLAG_MISTRALTON_CITY_HIDE_DUCKLET_TREASURE_NPC
    VMJump L_0108

L_00F4:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "It's TM40, Aerial Ace![f000]븁\u0000\nWe'll be happy if we gave you\nthe key to victory!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity2_Text_ItsTm40AerialAce, 0, 0
    LastKeyWait
    ActorMessageClose

L_0108:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity2_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 580, 0
    // "Kwa!"
    ParentActorMessage MSGFILE_SCRIPT, MistraltonCity2_Text_Kwa, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MistraltonCity2_Npc_Farmer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Why do we make vegetable gardens\naround the runway, you ask?[f000]븁\u0000\nThat's so we can send freshly picked\nvegetables as fast as possible!"
    // "Why did we put greenhouses\naround the runway, you ask?[f000]븁\u0000\nThat's so we can send freshly picked\nvegetables as fast as possible!"
    ActorMessageVersioned 1024, MistraltonCity2_Text_WhyWeMakeVegetable, MistraltonCity2_Text_WhyDidWePut, 2, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
