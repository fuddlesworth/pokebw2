#include "asm/field_script.inc"
#include "text/script/skyarrow_bridge.h"

    ScriptEntry SkyarrowBridge_Npc_FreshWaterSeller
    ScriptEntry SkyarrowBridge_Npc_Lass
    ScriptEntry SkyarrowBridge_Npc_AceTrainer
    ScriptEntry SkyarrowBridge_Npc_Backpacker
    ScriptEntry SkyarrowBridge_Npc_ThirstyRunner
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

SkyarrowBridge_Npc_FreshWaterSeller:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hello. Excuse me.[f000]븁\u0000\nI'm terribly sorry to ask, but\nwill you buy a bottle of Fresh Water[f000]븀\u0000\nfor $300?"
    ActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_HelloExcuseImTerribly, 0, 2, 0
    MoneyWindowDisplay 31, 1
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0065
    VMCall L_0179
    VMJump L_0173

L_0065:
    MoneyWindowClose
    // "Yes, I know.\nI know![f000]븁\u0000\n$300 a bottle is expensive![f000]븁\u0000\nBut, if I don't sell this,\nI'll be in trouble...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_YesKnowKnow300, 0, 2, 0
    Random EVENT_WORK_LOCAL_00, 5
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_009E
    // "My wife wants to buy a Bag\nfrom a really expensive brand...[f000]븁\u0000\nIf I don't buy it for her,\nour relationship might go sour...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_WifeWantsBuyBag, 0, 2, 0
    VMJump L_012C

L_009E:
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C3
    // "I have a daughter who's a Trainer.[f000]븁\u0000\nIt's natural for a father to want to buy\na lot of things like new Ultra Balls and[f000]븀\u0000\nHyper Potions for his daughter...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_HaveDaughterWhosTrainer, 0, 2, 0
    VMJump L_012C

L_00C3:
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00E8
    // "My son and his wife send me money,\nbut they can't send very much...[f000]븁\u0000\nI know I shouldn't rely on them,\nbut there is a lot going on.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_SonHisWifeSend, 0, 2, 0
    VMJump L_012C

L_00E8:
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_010D
    // "I want to buy some toys\nfor my adorable grandchildren.[f000]븁\u0000\nTheir tastes are quite expensive.\nBut I want to see their happy faces...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_WantBuySomeToys, 0, 2, 0
    VMJump L_012C

L_010D:
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_012C
    // "I don't really have\nany special reasons...[f000]븁\u0000\nBut the full-course meal I ate\nyesterday was incredibly expensive![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_DontReallyHaveAny, 0, 2, 0

L_012C:
    // "So, to help this old man...[f000]븁\u0000\nPlease buy my Fresh Water\nfor $300. Please."
    ActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_HelpOldManPlease, 0, 2, 0
    MoneyWindowDisplay 31, 1
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0161
    VMCall L_0179
    VMJump L_0173

L_0161:
    MoneyWindowClose
    // "Sigh...[f000]븁\u0000\nWell, since you're stubborn,\nI'll stop asking.[f000]븁\u0000\nBut when you change your mind,\nplease come back anytime.[f000]븁\u0000\nI'll be selling Fresh Water\nfor $300 right here!"
    ActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_SighWellSinceYoure, 0, 2, 0
    LastKeyWait
    MessageWindowCloseAll

L_0173:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0179:
    ItemCheckSpace ITEM_FRESH_WATER, 1, 0x8022
    MoneyCheck 0x8021, 300
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01B2
    MoneyWindowClose
    // "Y-you... $300...\nYou don't have it?![f000]븁\u0000\nI didn't say anything! Don't worry.\nYou don't have to buy Fresh Water."
    ActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_Y300DontHave, 0, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_021B

L_01B2:
    VMStackPush 0x8022
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01DD
    MoneyWindowClose
    // "You... You can't carry any more\nFresh Water![f000]븁\u0000\nWow! You're a Fresh Water maniac!\nPlease buy it from me[f000]븀\u0000\nnext time you need some!"
    ActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_CantCarryAnyMore, 0, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_021B

L_01DD:
    SEPlay SEQ_SE_SYS_22
    MoneySub 300
    MoneyWindowUpdate
    SEWait
    // "Thank you very much![f000]븁\u0000\nBuying Fresh Water for $300,\nwhich is more expensive than usual...[f000]븀\u0000\nWhat a generous person you are![f000]븁\u0000\nI'll never forget your kindness\nfor the rest of my life!"
    ActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_ThankVeryMuchBuying, 0, 2, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    MoneyWindowClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 30
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End_2)
    VMStackPop 0x8001
    VMStackPop 0x8000

L_021B:
    VMReturn

SkyarrowBridge_Npc_Lass:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The curve here is like...errrrk...\nand then when you pass the curve,[f000]븀\u0000\nwhoooosh, zoooom![f000]븁\u0000\n...Do you understand the dialect\nof Goldenrod City?"
    ParentActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_CurveHereLikeErrrrk, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

SkyarrowBridge_Npc_AceTrainer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hmm! That man![f000]븁\u0000\nHe's standing right in the middle of\nthe Skyarrow Bridge... I think."
    ParentActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_HmmManHesStanding, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

SkyarrowBridge_Npc_Backpacker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Good-bye, Castelia City...\nGood-bye, old me..."
    ParentActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_GoodByeCasteliaCity, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

SkyarrowBridge_Npc_ThirstyRunner:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_THIRSTY_NPC_FRESH_WATER_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_036F
    // "[f000]븉\u0001\u0002Oh... Oh...\nSo...thirsty...[f000]븁\u0000\nG-g-give me...\nFresh Water...?[f000]븉\u0001\u0000"
    ParentActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_OhOhThirstyG, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_035B
    ItemSub ITEM_FRESH_WATER, 1, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0347
    MessageWindowCloseAll
    SEPlay SEQ_SE_ARDEMO_01
    SEWait
    // "Refreshed!![f000]븁\u0000\nI'm 100% rehydrated!\nI feel better now! Thank you![f000]븁\u0000\nI'll dash to the next bridge!"
    ParentActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_RefreshedIm100Rehydrated, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    PlayerGetRailPosition 0x8023, 0x8024, 0x8025
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0319
    ActorCommandExec 4, SkyarrowBridge_Movement_ThirstyRunner_BackersM_1
    VMJump L_0321

L_0319:
    ActorCommandExec 4, SkyarrowBridge_Movement_ThirstyRunner_BackersM_2

L_0321:
    VMSleep 20
    ActorCommandExec 255, SkyarrowBridge_Movement_ThirstyRunner_Player
    ActorCommandWait
    ActorDelete 4
    WorkSetConst EVENT_WORK_THIRSTY_NPC_FRESH_WATER_STATE, 1
    FlagSet EVENT_FLAG_SKYARROW_BRIDGE_HIDE_THIRSTY_RUNNER
    FlagReset EVENT_FLAG_DRIFTVEIL_DRAWBRIDGE_HIDE_THIRSTY_RUNNER
    VMJump L_0355

L_0347:
    // "[f000]븉\u0001\u0002But... You don't have Fresh Water...\nI appreciate the thought, though...[f000]븉\u0001\u0000"
    ParentActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_ButDontHaveFresh, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0355:
    VMJump L_0369

L_035B:
    // "[f000]븉\u0001\u0002Thank...[f000]븁\u0000\nWhat?\nOh...[f000]븁\u0000\nWithout Fresh Water...\nI can't run on bridges anymore.[f000]븉\u0001\u0000"
    ParentActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_ThankWhatOhWithout, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0369:
    VMJump L_0431

L_036F:
    VMStackPush EVENT_WORK_THIRSTY_NPC_FRESH_WATER_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0396
    // "Refreshed!![f000]븁\u0000\nI'm 100% rehydrated!\nI feel better now! Thank you![f000]븁\u0000\nI'll dash to the next bridge!"
    ParentActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_RefreshedIm100Rehydrated, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0431

L_0396:
    VMStackPush EVENT_WORK_THIRSTY_NPC_FRESH_WATER_STATE
    VMStackPushConst 6
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0410
    // "Yay! I ran on all the bridges\nin the Unova region![f000]븁\u0000\nIt's all thanks to you!\nPlease! Accept these![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_YayRanAllBridges, 0, 0
    ItemCheckSpace ITEM_MOOMOO_MILK, 12, 0x8022
    VMStackPush 0x8022
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03FC
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 33
    WorkSet 0x8001, 12
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    WorkSetConst EVENT_WORK_THIRSTY_NPC_FRESH_WATER_STATE, 7
    VMJump L_040A

L_03FC:
    // "Oh... Your Bag is full."
    ParentActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_OhBagFull, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_040A:
    VMJump L_0431

L_0410:
    VMStackPush EVENT_WORK_THIRSTY_NPC_FRESH_WATER_STATE
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0431
    // "The bridge I like best for running\nis the Tubeline Bridge.[f000]븁\u0000\nI get to race the trains!\nThat gives me power!"
    ParentActorMessage MSGFILE_SCRIPT, SkyarrowBridge_Text_BridgeLikeBestRunning, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0431:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

SkyarrowBridge_Movement_ThirstyRunner_BackersM_1:
    Move MOVEMENT_STAY_WALK_LEFT_4F, 4
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_WALK_UP_4F, 8
    Move MOVEMENT_WALK_UP_2F, 8
    MoveEnd

SkyarrowBridge_Movement_ThirstyRunner_BackersM_2:
    Move MOVEMENT_STAY_WALK_UP_4F, 4
    Move MOVEMENT_WALK_UP_4F, 8
    Move MOVEMENT_WALK_UP_2F, 8
    MoveEnd

SkyarrowBridge_Movement_ThirstyRunner_Player:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
