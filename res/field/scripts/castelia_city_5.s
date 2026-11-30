#include "asm/field_script.inc"
#include "text/script/castelia_city_5.h"

    ScriptEntry CasteliaCity5_Sign_StudioCastelia
    ScriptEntry CasteliaCity5_Sign_Casteliacone
    ScriptEntry CasteliaCity5_Npc_WaitressCasteliacone
    ScriptEntry CasteliaCity5_Event_ShopSells
    ScriptEntry CasteliaCity5_Npc_PokefanMTrain
    ScriptEntry CasteliaCity5_Npc_ClerkF
    ScriptEntry CasteliaCity5_Npc_AceTrainerF
    ScriptEntry CasteliaCity5_Npc_Hiker
    ScriptEntry CasteliaCity5_Npc_ClerkLine
    ScriptEntry CasteliaCity5_Init_Setup
    ScriptEntry CasteliaCity5_Trigger_ClerkLine
    ScriptEntry CasteliaCity5_Event_BuyCasteliacone
    ScriptEntry CasteliaCity5_Init_RushLoad
    ScriptEntry CasteliaCity5_Init_RushEnter
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0

CasteliaCity5_Init_Setup:
    VMStackPushFlag EVENT_FLAG_0x0125
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00AA
    FlagReset EVENT_FLAG_CASTELIA_CITY_5_HIDE_TRAIN_NPCS
    VMStackPushFlag EVENT_FLAG_DAILY_CASTELIA_CITY_5_CASTELIACONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00AA
    WorkSetConst EVENT_WORK_CASTELIA_CITY_5_CLERK_LINE_STATE, 1

L_00AA:
    VMHalt

CasteliaCity5_Init_RushLoad:
    CasteliaRushInit
    VMHalt

CasteliaCity5_Init_RushEnter:
    CasteliaRushInit
    VMHalt

CasteliaCity5_Sign_StudioCastelia:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Studio Castelia"
    MessagePlaceSign CasteliaCity5_Text_StudioCastelia, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity5_Sign_Casteliacone:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Castelia's Famous Casteliacone"
    MessagePlaceSign CasteliaCity5_Text_CasteliasFamousCasteliacone, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity5_Npc_WaitressCasteliacone:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_DAILY_CASTELIA_CITY_5_CASTELIACONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_034C
    VMStackPushFlag EVENT_FLAG_0x0125
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0161
    VMStackPushFlag EVENT_FLAG_CASTELIA_CITY_5_BOUGHT_CASTELIACONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_014F
    // "Wah ha ha ha![f000]븁\u0000\nThere's a rumor the new Champion\nloves our Casteliacones.[f000]븁\u0000\nAnd suddenly an avalanche of customers\nare screaming for our ice cream![f000]븁\u0000\nI'm screaming for joy! Eeeek!\nIt's the super-popular Casteliacone![f000]븀\u0000\nHow many do you want?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_WahHaHaHa, 0, 0, 0
    FlagSet EVENT_FLAG_CASTELIA_CITY_5_BOUGHT_CASTELIACONE
    VMJump L_015B

L_014F:
    // "The Champion loves them, too!\nA Casteliacone is a perfect[f000]븀\u0000\nsouvenir of Castelia City![f000]븁\u0000\nIt's $100.\nWould you like to buy one?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_ChampionLovesThemToo, 0, 0, 0

L_015B:
    VMJump L_0196

L_0161:
    VMStackPushFlag EVENT_FLAG_CASTELIA_CITY_5_TALKED_TO_WAITRESS_CASTELIACONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_018A
    // "Castelia City's Casteliacone\nis the perfect souvenir![f000]븁\u0000\nA while ago, our store\nwas really popular.[f000]븁\u0000\nRecently, however, we don't\nget as many customers as we used to.[f000]븁\u0000\nBut, whining won't accomplish anything.\nI just have to work hard to sell them![f000]븁\u0000\nWell then, how about a Casteliacone?[f000]븁\u0000\nIt's $100.\nWould you like to buy one?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_CasteliaCitysCasteliaconePerfect, 0, 0, 0
    FlagSet EVENT_FLAG_CASTELIA_CITY_5_TALKED_TO_WAITRESS_CASTELIACONE
    VMJump L_0196

L_018A:
    // "A Casteliacone is a perfect\nsouvenir of Castelia City![f000]븁\u0000\nIt's $100.\nWould you like to buy one?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_CasteliaconePerfectSouvenirCastelia, 0, 0, 0

L_0196:
    MoneyWindowDisplay 31, 1
    ListMenuAnchorTopRight 31, 5, 0, 1, 32804
    ListMenuAdd 10, 65535, 0
    ListMenuAdd 11, 65535, 1
    ListMenuAdd 12, 65535, 2
    ListMenuShow
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01E4
    WorkSetConst 0x8023, 1
    WorkSetConst 0x8025, 100
    VMJump L_0209

L_01E4:
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0209
    WorkSetConst 0x8023, 12
    WorkSetConst 0x8025, 1200
    VMJump L_0209

L_0209:
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_02FB
    ItemCheckSpace ITEM_CASTELIACONE, 0x8023, 0x8027
    MoneyCheck 0x8026, 0x8025
    VMStackPush 0x8026
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0263
    MoneyWindowClose
    // "Thank you very much![f000]븁\u0000\n...Huh? Oh, dear!\nIt looks like you don't have enough[f000]븀\u0000\nmoney. Please come again sometime.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_ThankVeryMuchHuh, 0, 2, 0
    MessageWindowCloseAll
    VMJump L_02F5

L_0263:
    VMStackPush 0x8027
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_028C
    MoneyWindowClose
    // "Thank you very much![f000]븁\u0000\n...Huh? Oh, dear!\nIt looks like your Bag is full.[f000]븁\u0000\nPlease come again sometime.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_ThankVeryMuchHuh_2, 0, 2, 0
    MessageWindowCloseAll
    VMJump L_02F5

L_028C:
    SEPlay SEQ_SE_SYS_22
    MoneySub 0x8025
    MoneyWindowUpdate
    SEWait
    RecordAdd 21, 1
    RecordAdd 22, 0x8025
    // "Thank you for your business!\nPlease come again![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_ThankBusinessPleaseCome, 0, 2, 0
    MessageWindowCloseAll
    MoneyWindowClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 591
    WorkSet 0x8001, 0x8023
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_DAILY_CASTELIA_CITY_5_CASTELIACONE
    VMStackPushFlag EVENT_FLAG_0x0125
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02F5
    FlagSet EVENT_FLAG_0x0125
    VMCall CasteliaCity5_Event_ShopSells

L_02F5:
    VMJump L_0346

L_02FB:
    MoneyWindowClose
    VMStackPushFlag EVENT_FLAG_0x0125
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0336
    // "Even though you waited in line...\nWell, please come again, OK?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_EvenThoughWaitedLine, 0, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0346

L_0336:
    // "Even though you came to the store...\nWell, please come again, OK?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_EvenThoughCameStore, 0, 2, 0
    LastKeyWait
    MessageWindowCloseAll

L_0346:
    VMJump L_035C

L_034C:
    // "You bought the last of\nour supply for today...[f000]븁\u0000\nPlease come again, OK?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_BoughtLastOurSupply, 0, 2, 0
    LastKeyWait
    MessageWindowCloseAll

L_035C:
    VMStackPush EVENT_WORK_CASTELIA_CITY_5_CLERK_LINE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03CC
    ActorCommandExec 255, CasteliaCity5_Movement_WaitressCasteliacone_Player
    ActorCommandWait
    ActorCommandExec 2, CasteliaCity5_Movement_WaitressCasteliacone_PokefanM
    ActorCommandExec 3, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 4, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 5, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    VMSleep 4
    ActorCommandExec 6, CasteliaCity5_Movement_WaitressCasteliacone_ClerkM67
    ActorCommandWait
    VMStackPushFlag EVENT_FLAG_DAILY_CASTELIA_CITY_5_CASTELIACONE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03C6
    WorkSetConst EVENT_WORK_CASTELIA_CITY_5_CLERK_LINE_STATE, 0
    VMJump L_03CC

L_03C6:
    WorkSetConst EVENT_WORK_CASTELIA_CITY_5_CLERK_LINE_STATE, 1

L_03CC:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity5_Event_ShopSells:
    FlagReset EVENT_FLAG_CASTELIA_CITY_5_HIDE_CLERK_PASSERBY
    ActorAdd 1
    ActorWalkRoute 1, 14, 35, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 1, CasteliaCity5_Movement_ShopSells_ClerkM67
    ActorCommandWait
    ActorCommandExec 255, CasteliaCity5_Movement_ShopSells_Player
    ActorCommandWait
    // "Hmm? There's a shop that sells\nice cream here? Is it good?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_HmmTheresShopSells, 1, 2, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorWalkRoute 1, 14, 18, 1, 8, 1
    ActorCommandWait
    ActorDelete 1
    FlagSet EVENT_FLAG_CASTELIA_CITY_5_HIDE_CLERK_PASSERBY
    VMReturn

CasteliaCity5_Npc_PokefanMTrain:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I rode the train and came clear\nfrom Anville Town to get one!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_RodeTrainCameClear, 2, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 2, CasteliaCity5_Movement_PokefanMTrain_PokefanM
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity5_Npc_ClerkF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Boy oh boy! If the Champion\nbuys them, too, these have to be cool!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_BoyOhBoyIf, 3, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 3, CasteliaCity5_Movement_ClerkF_ClerkF
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity5_Npc_AceTrainerF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I can't wait to eat one!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_CantWaitEatOne, 4, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 4, CasteliaCity5_Movement_ClerkF_ClerkF
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity5_Npc_Hiker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My daughter asked me to get\nthem for her, but look at this line!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_DaughterAskedGetThem, 5, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 5, CasteliaCity5_Movement_ClerkF_ClerkF
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity5_Npc_ClerkLine:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_DAILY_CASTELIA_CITY_5_CASTELIACONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06F1
    // "Huh? Oh, here you can buy the dessert\nthat everyone in Castelia City[f000]븀\u0000\nis talking about![f000]븁\u0000\nAre you going to get in line?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_HuhOhHereCan, 6, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06DD
    WorkSetConst EVENT_WORK_CASTELIA_CITY_5_CLERK_LINE_STATE, 2
    // "The line gets reeeally long!\nBut, it's worth lining up![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_LineGetsReeeallyLong, 6, 0, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 12
    VMStackCmp CMP_NE
    VMStackPush 0x8022
    VMStackPushConst 40
    VMStackCmp CMP_NE
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_055D
    ActorWalkRoute 255, 12, 40, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 255, CasteliaCity5_Movement_ClerkF_ClerkF
    ActorCommandWait

L_055D:
    ActorCommandExec 6, CasteliaCity5_Movement_ClerkF_ClerkF
    ActorCommandWait
    ActorCommandExec 2, CasteliaCity5_Movement_ClerkLine_PokefanM
    VMSleep 16
    ActorCommandExec 3, CasteliaCity5_Movement_WaitressCasteliacone_PokefanM
    ActorCommandExec 4, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 5, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 6, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 255, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandWait
    ActorSetGPosition 2, 12, 0, 47, 0
    VMSleep 8
    ActorCommandExec 3, CasteliaCity5_Movement_ClerkLine_PokefanM
    VMSleep 16
    ActorCommandExec 4, CasteliaCity5_Movement_WaitressCasteliacone_PokefanM
    ActorCommandExec 5, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 6, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 255, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    VMSleep 4
    ActorCommandExec 2, CasteliaCity5_Movement_WaitressCasteliacone_ClerkM67
    ActorCommandWait
    ActorSetGPosition 3, 12, 0, 47, 0
    VMSleep 8
    ActorCommandExec 4, CasteliaCity5_Movement_ClerkLine_PokefanM
    VMSleep 16
    ActorCommandExec 5, CasteliaCity5_Movement_WaitressCasteliacone_PokefanM
    ActorCommandExec 6, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 255, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 2, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    VMSleep 4
    ActorCommandExec 3, CasteliaCity5_Movement_WaitressCasteliacone_ClerkM67
    ActorCommandWait
    ActorSetGPosition 4, 12, 0, 47, 0
    VMSleep 8
    ActorCommandExec 5, CasteliaCity5_Movement_ClerkLine_PokefanM
    VMSleep 16
    ActorCommandExec 6, CasteliaCity5_Movement_WaitressCasteliacone_PokefanM
    ActorCommandExec 255, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 2, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 3, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    VMSleep 4
    ActorCommandExec 4, CasteliaCity5_Movement_WaitressCasteliacone_ClerkM67
    ActorCommandWait
    ActorSetGPosition 5, 12, 0, 47, 0
    VMSleep 8
    ActorCommandExec 6, CasteliaCity5_Movement_ClerkLine_PokefanM
    VMSleep 16
    ActorCommandExec 255, CasteliaCity5_Movement_WaitressCasteliacone_PokefanM
    ActorCommandExec 2, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 3, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 4, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    VMSleep 4
    ActorCommandExec 5, CasteliaCity5_Movement_WaitressCasteliacone_ClerkM67
    ActorCommandWait
    ActorSetGPosition 6, 12, 0, 47, 0
    VMCall CasteliaCity5_Npc_WaitressCasteliacone
    VMJump L_06EB

L_06DD:
    // "Yeah...\nThis line is way too long.[f000]븁\u0000\nBut, just between you and me,\nI hear the Champion loves them, too![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_YeahLineWayToo, 6, 0, 0
    MessageWindowCloseAll

L_06EB:
    VMJump L_06FF

L_06F1:
    // "Huh? Oh, here you can buy the dessert\nthat everyone in Castelia City[f000]븀\u0000\nis talking about![f000]븁\u0000\nBut it looks like I got the last one.\nThey're sold out for today![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_HuhOhHereCan_2, 6, 0, 0
    MessageWindowCloseAll

L_06FF:
    ActorCommandExec 6, CasteliaCity5_Movement_ClerkF_ClerkF
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity5_Trigger_ClerkLine:
    ActorsPauseAll
    ActorCommandExec 6, CasteliaCity5_Movement_ClerkLine_ClerkM67
    VMSleep 3
    ActorCommandExec 255, CasteliaCity5_Movement_ClerkF_ClerkF
    ActorCommandWait
    VMStackPushFlag EVENT_FLAG_DAILY_CASTELIA_CITY_5_CASTELIACONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0905
    // "Huh? Oh, here you can buy the dessert\nthat everyone in Castelia City[f000]븀\u0000\nis talking about![f000]븁\u0000\nAre you going to get in line?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_HuhOhHereCan, 6, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_08F1
    WorkSetConst EVENT_WORK_CASTELIA_CITY_5_CLERK_LINE_STATE, 2
    // "The line gets reeeally long!\nBut, it's worth lining up![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_LineGetsReeeallyLong, 6, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 6, CasteliaCity5_Movement_ClerkF_ClerkF
    ActorCommandWait
    ActorCommandExec 2, CasteliaCity5_Movement_ClerkLine_PokefanM
    VMSleep 16
    ActorCommandExec 3, CasteliaCity5_Movement_WaitressCasteliacone_PokefanM
    ActorCommandExec 4, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 5, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 6, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 255, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandWait
    ActorSetGPosition 2, 12, 0, 47, 0
    VMSleep 8
    ActorCommandExec 3, CasteliaCity5_Movement_ClerkLine_PokefanM
    VMSleep 16
    ActorCommandExec 4, CasteliaCity5_Movement_WaitressCasteliacone_PokefanM
    ActorCommandExec 5, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 6, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 255, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    VMSleep 4
    ActorCommandExec 2, CasteliaCity5_Movement_WaitressCasteliacone_ClerkM67
    ActorCommandWait
    ActorSetGPosition 3, 12, 0, 47, 0
    VMSleep 8
    ActorCommandExec 4, CasteliaCity5_Movement_ClerkLine_PokefanM
    VMSleep 16
    ActorCommandExec 5, CasteliaCity5_Movement_WaitressCasteliacone_PokefanM
    ActorCommandExec 6, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 255, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 2, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    VMSleep 4
    ActorCommandExec 3, CasteliaCity5_Movement_WaitressCasteliacone_ClerkM67
    ActorCommandWait
    ActorSetGPosition 4, 12, 0, 47, 0
    VMSleep 8
    ActorCommandExec 5, CasteliaCity5_Movement_ClerkLine_PokefanM
    VMSleep 16
    ActorCommandExec 6, CasteliaCity5_Movement_WaitressCasteliacone_PokefanM
    ActorCommandExec 255, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 2, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 3, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    VMSleep 4
    ActorCommandExec 4, CasteliaCity5_Movement_WaitressCasteliacone_ClerkM67
    ActorCommandWait
    ActorSetGPosition 5, 12, 0, 47, 0
    VMSleep 8
    ActorCommandExec 6, CasteliaCity5_Movement_ClerkLine_PokefanM
    VMSleep 16
    ActorCommandExec 255, CasteliaCity5_Movement_WaitressCasteliacone_PokefanM
    ActorCommandExec 2, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 3, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 4, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    VMSleep 4
    ActorCommandExec 5, CasteliaCity5_Movement_WaitressCasteliacone_ClerkM67
    ActorCommandWait
    ActorSetGPosition 6, 12, 0, 47, 0
    VMCall CasteliaCity5_Event_BuyCasteliacone
    VMJump L_08FF

L_08F1:
    // "Yeah...\nThis line is way too long.[f000]븁\u0000\nBut, just between you and me,\nI hear the Champion loves them, too![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_YeahLineWayToo, 6, 0, 0
    MessageWindowCloseAll

L_08FF:
    VMJump L_0913

L_0905:
    // "Huh? Oh, here you can buy the dessert\nthat everyone in Castelia City[f000]븀\u0000\nis talking about![f000]븁\u0000\nBut it looks like I got the last one.\nThey're sold out for today![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_HuhOhHereCan_2, 6, 0, 0
    MessageWindowCloseAll

L_0913:
    ActorCommandExec 6, CasteliaCity5_Movement_ClerkF_ClerkF
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity5_Event_BuyCasteliacone:
    VMStackPushFlag EVENT_FLAG_DAILY_CASTELIA_CITY_5_CASTELIACONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0ABF
    VMStackPushFlag EVENT_FLAG_CASTELIA_CITY_5_BOUGHT_CASTELIACONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_095F
    // "Wah ha ha ha![f000]븁\u0000\nThere's a rumor the new Champion\nloves our Casteliacones.[f000]븁\u0000\nAnd suddenly an avalanche of customers\nare screaming for our ice cream![f000]븁\u0000\nI'm screaming for joy! Eeeek!\nIt's the super-popular Casteliacone![f000]븀\u0000\nHow many do you want?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_WahHaHaHa, 0, 0, 0
    FlagSet EVENT_FLAG_CASTELIA_CITY_5_BOUGHT_CASTELIACONE
    VMJump L_096B

L_095F:
    // "The Champion loves them, too!\nA Casteliacone is a perfect[f000]븀\u0000\nsouvenir of Castelia City![f000]븁\u0000\nIt's $100.\nWould you like to buy one?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_ChampionLovesThemToo, 0, 0, 0

L_096B:
    MoneyWindowDisplay 31, 1
    ListMenuAnchorTopRight 31, 5, 0, 1, 32804
    ListMenuAdd 10, 65535, 0
    ListMenuAdd 11, 65535, 1
    ListMenuAdd 12, 65535, 2
    ListMenuShow
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_09B9
    WorkSetConst 0x8023, 1
    WorkSetConst 0x8025, 100
    VMJump L_09DE

L_09B9:
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_09DE
    WorkSetConst 0x8023, 12
    WorkSetConst 0x8025, 1200
    VMJump L_09DE

L_09DE:
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_0AA7
    ItemCheckSpace ITEM_CASTELIACONE, 0x8023, 0x8027
    MoneyCheck 0x8026, 0x8025
    VMStackPush 0x8026
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0A38
    MoneyWindowClose
    // "Thank you very much![f000]븁\u0000\n...Huh? Oh, dear!\nIt looks like you don't have enough[f000]븀\u0000\nmoney. Please come again sometime.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_ThankVeryMuchHuh, 0, 2, 0
    MessageWindowCloseAll
    VMJump L_0AA1

L_0A38:
    VMStackPush 0x8027
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0A61
    MoneyWindowClose
    // "Thank you very much![f000]븁\u0000\n...Huh? Oh, dear!\nIt looks like your Bag is full.[f000]븁\u0000\nPlease come again sometime.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_ThankVeryMuchHuh_2, 0, 2, 0
    MessageWindowCloseAll
    VMJump L_0AA1

L_0A61:
    SEPlay SEQ_SE_SYS_22
    MoneySub 0x8025
    MoneyWindowUpdate
    SEWait
    // "Thank you for your business!\nPlease come again![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_ThankBusinessPleaseCome, 0, 2, 0
    MessageWindowCloseAll
    MoneyWindowClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 591
    WorkSet 0x8001, 0x8023
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_DAILY_CASTELIA_CITY_5_CASTELIACONE

L_0AA1:
    VMJump L_0AB9

L_0AA7:
    MoneyWindowClose
    // "Even though you waited in line...\nWell, please come again, OK?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_EvenThoughWaitedLine, 0, 2, 0
    LastKeyWait
    MessageWindowCloseAll

L_0AB9:
    VMJump L_0ACF

L_0ABF:
    // "You bought the last of\nour supply for today...[f000]븁\u0000\nPlease come again, OK?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity5_Text_BoughtLastOurSupply, 0, 2, 0
    LastKeyWait
    MessageWindowCloseAll

L_0ACF:
    VMStackPush EVENT_WORK_CASTELIA_CITY_5_CLERK_LINE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0B3F
    ActorCommandExec 255, CasteliaCity5_Movement_WaitressCasteliacone_Player
    ActorCommandWait
    ActorCommandExec 2, CasteliaCity5_Movement_WaitressCasteliacone_PokefanM
    ActorCommandExec 3, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 4, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    ActorCommandExec 5, CasteliaCity5_Movement_WaitressCasteliacone_ClerkF
    VMSleep 4
    ActorCommandExec 6, CasteliaCity5_Movement_WaitressCasteliacone_ClerkM67
    ActorCommandWait
    VMStackPushFlag EVENT_FLAG_DAILY_CASTELIA_CITY_5_CASTELIACONE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0B39
    WorkSetConst EVENT_WORK_CASTELIA_CITY_5_CLERK_LINE_STATE, 0
    VMJump L_0B3F

L_0B39:
    WorkSetConst EVENT_WORK_CASTELIA_CITY_5_CLERK_LINE_STATE, 1

L_0B3F:
    VMReturn
    .balign 4, 0

CasteliaCity5_Movement_ShopSells_ClerkM67:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

CasteliaCity5_Movement_ClerkLine_PokefanM:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_WALK_DOWN_8F, 12
    MoveEnd

CasteliaCity5_Movement_WaitressCasteliacone_PokefanM:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WAIT_16F, 2
    MoveEnd

CasteliaCity5_Movement_WaitressCasteliacone_ClerkF:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

CasteliaCity5_Movement_WaitressCasteliacone_ClerkM67:
    Move MOVEMENT_WALK_UP_8F, 8
    MoveEnd

CasteliaCity5_Movement_ShopSells_Player:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity5_Movement_PokefanMTrain_PokefanM:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

CasteliaCity5_Movement_ClerkF_ClerkF:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

CasteliaCity5_Movement_ClerkLine_ClerkM67:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity5_Movement_WaitressCasteliacone_Player:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
