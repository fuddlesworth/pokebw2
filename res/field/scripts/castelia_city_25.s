#include "asm/field_script.inc"
#include "text/script/castelia_city_25.h"

    ScriptEntry CasteliaCity25_Npc_AttendantFeelings
    ScriptEntry CasteliaCity25_Npc_PersonFeelingReader
    ScriptEntry CasteliaCity25_Npc_NurseryAideMassage
    ScriptEntry CasteliaCity25_Npc_HikerNickname
    ScriptEntry CasteliaCity25_Npc_PokemonCryFaafoon
    ScriptEntriesEnd

CasteliaCity25_Npc_AttendantFeelings:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "By taking a Feeling Check, you can get\na Sweet Heart. That's a good item, right?"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity25_Text_ByTakingFeelingCheck, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity25_Npc_PersonFeelingReader:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkSetConst 0x8020, 0
    ElevatorGetMysteryEntryCount 0x8020
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_006B
    // "I am the Feeling Reader.[f000]븁\u0000\nI've heard a lot of people take\nFeeling Checks using the C-Gear."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity25_Text_AmFeelingReaderIve, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_00D9

L_006B:
    // "I am the Feeling Reader.[f000]븁\u0000\nFrom the results of your Feeling Checks,\nI'll tell you your lucky person[f000]븀\u0000\nfor today![f000]븁\u0000\nAre you interested?\nDo you want to know your lucky person?"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity25_Text_AmFeelingReaderFrom, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00CB
    ElevatorRegisterBirthdayEntry 0
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00B7
    // "The person who can make your day\nexceptionally happy is...[f000]븁\u0000\nOh dear. You've taken a Feeling Check\nonly with [f000]Ā\u0001\u0000.[f000]븁\u0000\nI suggest that you take Feeling Checks\nwith a lot of people!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity25_Text_PersonWhoCanMake_2, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_00C5

L_00B7:
    // "The person who can make your day\nexceptionally happy...[f000]븁\u0000\nIt's [f000]Ā\u0001\u0000!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity25_Text_PersonWhoCanMake, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_00C5:
    VMJump L_00D9

L_00CB:
    // "Oh, you don't have to hesitate.\nI will read it for free!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity25_Text_OhDontHaveHesitate, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_00D9:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity25_Npc_NurseryAideMassage:
    ActorsPauseAll
    WorkSetConst 0x8021, 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_DAILY_CASTELIA_CITY_25_NURSERY_AIDE_MASSAGE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_025F
    // "Hello![f000]븁\u0000\nIf you'd like, I will massage\nyour Pokémon."
    ActorMessage MSGFILE_SCRIPT, CasteliaCity25_Text_HelloIfYoudLike, 5, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0249
    MessageWindowCloseAll
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    CallPokemonSelect 0, 0x8023, 0x8022, 0
    PokemonPartyIsEgg 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0233
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_021D
    // "All right! Let me get started.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity25_Text_AllRightLetGet, 5, 0, 0
    ActorMessageClose
    FadeEx 3, 0, 16, 2
    FadeExWait
    MEPlay SEQ_SE_FLD_145
    MEWait
    FadeEx 3, 16, 0, 2
    FadeExWait
    Random EVENT_WORK_LOCAL_0A, 100
    VMStackPush EVENT_WORK_LOCAL_0A
    VMStackPushConst 5
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_01CA
    PokemonPartyAdjustHappiness 0x8022, 30, 1
    // "There. All done![f000]븁\u0000\nThe massage has made your Pokémon\nmuch more friendly to you!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity25_Text_ThereAllDoneMassage, 5, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0213

L_01CA:
    VMStackPush EVENT_WORK_LOCAL_0A
    VMStackPushConst 25
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_01FB
    PokemonPartyAdjustHappiness 0x8022, 10, 1
    // "There. All done![f000]븁\u0000\nThe massage has made your Pokémon\nmore friendly to you!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity25_Text_ThereAllDoneMassage_2, 5, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0213

L_01FB:
    PokemonPartyAdjustHappiness 0x8022, 5, 1
    // "There. All done![f000]븁\u0000\nThe massage has made your Pokémon\na little bit more friendly to you!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity25_Text_ThereAllDoneMassage_3, 5, 0, 0
    LastKeyWait
    ActorMessageClose

L_0213:
    FlagSet EVENT_FLAG_DAILY_CASTELIA_CITY_25_NURSERY_AIDE_MASSAGE
    VMJump L_022D

L_021D:
    // "Oh, I see.\nPlease see me if you change your mind."
    ActorMessage MSGFILE_SCRIPT, CasteliaCity25_Text_OhSeePleaseSee, 5, 0, 0
    LastKeyWait
    ActorMessageClose

L_022D:
    VMJump L_0243

L_0233:
    // "Massage the Egg?\nIt may be a bit too early for that."
    ActorMessage MSGFILE_SCRIPT, CasteliaCity25_Text_MassageEggMayBit, 5, 0, 0
    LastKeyWait
    ActorMessageClose

L_0243:
    VMJump L_0259

L_0249:
    // "Oh, I see.\nPlease see me if you change your mind."
    ActorMessage MSGFILE_SCRIPT, CasteliaCity25_Text_OhSeePleaseSee, 5, 0, 0
    LastKeyWait
    ActorMessageClose

L_0259:
    VMJump L_026F

L_025F:
    // "Sorry!\nI am exhausted from the massage earlier.[f000]븁\u0000\nPlease come back again tomorrow!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity25_Text_SorryAmExhaustedFrom, 5, 0, 0
    LastKeyWait
    ActorMessageClose

L_026F:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity25_Npc_HikerNickname:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You can't change the name of a Pokémon\nyou got from someone.[f000]븁\u0000\nBecause the name contains wishes\nof the person who named it!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity25_Text_CantChangeNamePokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity25_Npc_PokemonCryFaafoon:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 505, 0
    // "Detect: Faafoon!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity25_Text_DetectFaafoon, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
