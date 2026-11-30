#include "asm/field_script.inc"
#include "text/script/aspertia_city_7.h"

    ScriptEntry AspertiaCity7_Npc_AspertiaCityCorner
    ScriptEntry AspertiaCity7_Npc_LassBattleBadge
    ScriptEntry AspertiaCity7_Npc_PokemonCryYapYap
    ScriptEntriesEnd

AspertiaCity7_Npc_AspertiaCityCorner:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_0x0966
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_003D
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Aspertia City is in the corner of the\nUnova region, so this isn't exactly the[f000]븀\u0000\nbig leagues for Pokémon battling.[f000]븁\u0000\nIf you go to the center of Unova,\nthere are many Pokémon Trainers[f000]븀\u0000\nyou can battle."
    ParentActorMessage MSGFILE_SCRIPT, AspertiaCity7_Text_AspertiaCityCornerUnova, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0051

L_003D:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I wonder if everyone will change now\nthat we have a Pokémon Gym?[f000]븁\u0000\nI mean, if your friends get good at\nbattling, you'll want to get better[f000]븀\u0000\nalso, right?"
    ParentActorMessage MSGFILE_SCRIPT, AspertiaCity7_Text_WonderIfEveryoneWill, 0, 0
    LastKeyWait
    ActorMessageClose

L_0051:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AspertiaCity7_Npc_LassBattleBadge:
    ActorsPauseAll
    TrainerCardHasBadge 0x8010, 0
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_008C
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm going to try battling\nwith my Pokémon...[f000]븁\u0000\nIf I don't do anything because I'm afraid\nit will get hurt, it will never get strong."
    ParentActorMessage MSGFILE_SCRIPT, AspertiaCity7_Text_ImGoingTryBattling, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_00A0

L_008C:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I haven't battled with my Pokémon,\nso it's still weak..."
    ParentActorMessage MSGFILE_SCRIPT, AspertiaCity7_Text_HaventBattledPokemonIts, 0, 0
    LastKeyWait
    ActorMessageClose

L_00A0:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AspertiaCity7_Npc_PokemonCryYapYap:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 506, 0
    // "Yap! Yap yap!"
    ParentActorMessage MSGFILE_SCRIPT, AspertiaCity7_Text_YapYapYap, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
