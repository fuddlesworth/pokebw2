#include "asm/field_script.inc"
#include "text/script/icirrus_city_5.h"

    ScriptEntry IcirrusCity5_Npc_Roughneck
    ScriptEntry IcirrusCity5_Npc_Ranger
    ScriptEntry IcirrusCity5_Npc_AceTrainerMusic
    ScriptEntriesEnd

IcirrusCity5_Npc_Roughneck:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "We were going to make more land,\nbut we realized it would cause[f000]븀\u0000\nproblems for Pokémon living in the sea...[f000]븁\u0000\nOh! Don't tell my girlfriend!"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity5_Text_WeWereGoingMake, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity5_Npc_Ranger:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "We tried to expand the ocean,\nbut then there would be fewer[f000]븀\u0000\nPokémon that live on land.[f000]븁\u0000\nThat might make the Pokémon in\nthe ocean sad...[f000]븁\u0000\nOh! This is a secret\nfrom my darling boyfriend!"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity5_Text_WeTriedExpandOcean, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcirrusCity5_Npc_AceTrainerMusic:
    ActorsPauseAll
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00BA
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I might not look it,\nbut I'm the sound designer![f000]븁\u0000\nI want folks to hear my wonderful music,\nso I'm travelin' all over these parts.[f000]븁\u0000\nHow about givin' my\nfavorite music a listen?[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity5_Text_MightNotLookBut, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00A6
    // "Well, shucks!\nHave a good listen, then!"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity5_Text_WellShucksHaveGood, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    BGMPlay SEQ_BGM_R_F
    FlagSet EVENT_FLAG_0x09ff
    BGMAmbienceResume
    VMJump L_00B4

L_00A6:
    // "Oh now, don't be like that!\nListen as much as you want!"
    ParentActorMessage MSGFILE_SCRIPT, IcirrusCity5_Text_OhNowDontLike, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_00B4:
    VMJump L_00C8

L_00BA:
    SEPlay SEQ_SE_MESSAGE
    // "He's lost in the music..."
    SystemMessage IcirrusCity5_Text_HesLostMusic, 2
    LastKeyWait
    SystemMessageClose

L_00C8:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
