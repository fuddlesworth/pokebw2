#include "asm/field_script.inc"
#include "text/script/striaton_city_3.h"

    ScriptEntry StriatonCity3_Npc_Backer
    ScriptEntry StriatonCity3_Npc_DreamyardRumor
    ScriptEntry StriatonCity3_Npc_SchoolKid
    ScriptEntriesEnd

StriatonCity3_Npc_Backer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "It must have taken a lot of resolve\nfor Cilan, Chili, and Cress to[f000]븀\u0000\nresign as Gym Leaders and leave[f000]븀\u0000\nto go retrain themselves."
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity3_Text_MustHaveTakenLot, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StriatonCity3_Npc_DreamyardRumor:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_DREAMYARD_LATIOS_LATIAS_BATTLE_DONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0059
    // "I hear some people have felt\nthe presence of a mysterious Pokémon[f000]븀\u0000\nin the Dreamyard lately!"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity3_Text_HearSomePeopleHave, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_006B

L_0059:
    // "Latias?\nIt was in the Dreamyard?![f000]븁\u0000\nIt must have appeared there because\nit sensed the dreams lingering there."
    // "Latios?\nIt was in the Dreamyard?![f000]븁\u0000\nIt must have appeared there because\nit sensed the dreams lingering there."
    ActorMessageVersioned 1024, StriatonCity3_Text_LatiasDreamyardMustHave, StriatonCity3_Text_LatiosDreamyardMustHave, 2, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_006B:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

StriatonCity3_Npc_SchoolKid:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Fennel left for Castelia City.\nWhat's so great about the city, anyway?"
    ParentActorMessage MSGFILE_SCRIPT, StriatonCity3_Text_FennelLeftCasteliaCity, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
