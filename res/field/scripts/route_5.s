#include "asm/field_script.inc"
#include "text/script/route_5.h"

    ScriptEntry Route5_Sign_PerformerStreet
    ScriptEntry Route5_Sign_Drawbridge
    ScriptEntry Route5_Sign_TrainerTips
    ScriptEntry Route5_Npc_BerrySeller
    ScriptEntry Route5_Npc_BikerCharles
    ScriptEntry Route5_Npc_AceTrainer
    ScriptEntry Route5_Npc_Backer
    ScriptEntry Route5_Npc_Backpacker
    ScriptEntry Route5_Npc_Backpacker_2
    ScriptEntry Route5_Npc_Backpacker_3
    ScriptEntry Route5_Npc_Hiker
    ScriptEntry Route5_Npc_Backer_2
    ScriptEntry Route5_Npc_Breeder
    ScriptEntry Route5_Npc_Backpacker_4
    ScriptEntry Route5_Npc_DrawbridgeWoman
    ScriptEntry Route5_Npc_CherenBattle
    ScriptEntry Route5_Init_Cheren
    ScriptEntry Route5_Trigger_BiancaHiddenGrotto
    ScriptEntry Route5_Npc_Musician
    ScriptEntry Route5_Npc_SummerKid
    ScriptEntry Route5_Npc_Woman
    ScriptEntry Route5_Init_Setup
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0

Route5_Init_Setup:
    VMCall L_00F6
    VMHalt

Route5_Init_Cheren:
    WorkSetConst 0x8025, 0
    MemoryLinkCheckFlag 0, 0x8025
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C9
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C9
    VMStackPushFlag EVENT_FLAG_0x01b6
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C9
    FlagReset EVENT_FLAG_ROUTE_5_HIDE_CHEREN_BATTLE

L_00C9:
    WorkSetConst 0x8025, 0
    VMCall L_00D7
    VMHalt

L_00D7:
    MemoryLinkCheckFlag 0, EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00F4
    FlagSet EVENT_FLAG_ROUTE_5_HIDE_CHEREN_BATTLE

L_00F4:
    VMReturn

L_00F6:
    MemoryLinkCheckFlag 0, EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_012A
    VMStackPushFlag EVENT_FLAG_ROUTE_5_HIDE_CHEREN_BATTLE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0126
    ActorDelete 21

L_0126:
    FlagSet EVENT_FLAG_ROUTE_5_HIDE_CHEREN_BATTLE

L_012A:
    VMReturn

Route5_Sign_PerformerStreet:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 5\nPerformer Street"
    MessagePlaceSign Route5_Text_Route5PerformerStreet, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route5_Sign_Drawbridge:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Driftveil Drawbridge"
    MessagePlaceSign Route5_Text_DriftveilDrawbridge, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route5_Sign_TrainerTips:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips![f000]븁\u0000\n\nThere are different Cases\nfor each type of item.[f000]븁\u0000\nItems are placed automatically in\nthe correct Case by their type.[f000]븁\u0000\nThe name of the Case tells you\nwhat type of items will be kept there.[f000]븁\u0000\nAlso, you can place anything in\nFree Space, no matter what it is.[f000]븁\u0000\nSo you can keep items you often use\nin one place."
    MessagePlaceSign Route5_Text_TrainerTipsThereDifferent, 0
    MessagePlaceSignClose
    FlagSet EVENT_FLAG_READ_TRAINER_TIPS_ROUTE_5
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route5_Trigger_BiancaHiddenGrotto:
    ActorsPauseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_KAIDAN
    ActorNew 377, 438, 2, 251, 249, 0
    SEWait
    // "Bianca: Heeey!"
    // "Bianca: Hey!"
    ActorMessageGendered 1024, Route5_Text_BiancaHeeey, Route5_Text_BiancaHey, 251, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 255, Route5_Movement_BiancaHiddenGrotto_Player_1
    ActorCommandWait
    PlayerGetGPosition 0x8020, 0x8021
    ActorCommandExec 251, Route5_Movement_BiancaHiddenGrotto_Npc251_1
    VMSleep 8
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01E0
    PlayerSetSpecialSequence 1

L_01E0:
    BGMPlay SEQ_BGM_E_BERU
    VMStackPush 0x8021
    VMStackPushConst 438
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0211
    ActorWalkRoute 255, 372, 438, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 255, Route5_Movement_BiancaHiddenGrotto_Player_2
    ActorCommandWait

L_0211:
    VMStackPush 0x8021
    VMStackPushConst 438
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_022E
    ActorCommandExec 255, Route5_Movement_BiancaHiddenGrotto_Player_2
    ActorCommandWait

L_022E:
    // "Nice timing!\nI was wanting to give you this!"
    ActorMessage MSGFILE_SCRIPT, Route5_Text_NiceTimingWantingGive, 251, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 421
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "Ta-da![f000]븁\u0000\nIt's a Hidden Machine, Fly![f000]븁\u0000\nWhen you use this move outside of battle,\nyou can go to places you want to go,[f000]븀\u0000\nlike a Pokémon Center.[f000]븁\u0000\nBy the way, [f000]Ā\u0001\u0000,\ndo you know about Hidden Grottoes?"
    // "Ta-da![f000]븁\u0000\nIt's a Hidden Machine, Fly![f000]븁\u0000\nWhen you use this move outside of battle,\nyou can go to places you want to go,[f000]븀\u0000\nlike a Pokémon Center.[f000]븁\u0000\nBy the way, [f000]Ā\u0001\u0000,\ndo you know about Hidden Grottoes?"
    ActorMessageGendered 1024, Route5_Text_TaDaItsHidden, Route5_Text_TaDaItsHidden_2, 251, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0295
    // "Great!\nYou might find one soon![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route5_Text_GreatMightFindOne, 251, 0, 0
    VMJump L_02A1

L_0295:
    // "OK! Then I'll explain![f000]븁\u0000\nSometimes you can find a grotto\namong trees where Pokémon[f000]븀\u0000\nlike to hide.[f000]븁\u0000\nThat place is called a Hidden Grotto.\nMakes sense, right?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route5_Text_OkThenIllExplain, 251, 0, 0

L_02A1:
    MessageWindowCloseAll
    VMSleep 30
    ActorCommandExec 251, Route5_Movement_BiancaHiddenGrotto_Player_1
    ActorCommandWait
    ActorCommandExec 251, Route5_Movement_BiancaHiddenGrotto_Npc251_2
    ActorCommandWait
    // "Wait![f000]븁\u0000\n...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route5_Text_Wait, 251, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 251, 372, 436, 1, 8, 1
    VMSleep 15
    ActorCommandExec 255, Route5_Movement_BiancaHiddenGrotto_Npc251_2
    ActorCommandWait
    ActorCommandExec 251, Route5_Movement_BiancaHiddenGrotto_Npc251_3
    ActorCommandWait
    VMSleep 20
    ActorCommandExec 251, Route5_Movement_BiancaHiddenGrotto_Npc251_4
    ActorCommandWait
    // "Over there![f000]븁\u0000\nI heard something from that direction![f000]븁\u0000\nI have good ears.\nHey! Come with me![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route5_Text_OverThereHeardSomething, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 255, Route5_Movement_BiancaHiddenGrotto_Player_3
    VMSleep 5
    ActorWalkRoute 251, 369, 425, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 251, Route5_Movement_BiancaHiddenGrotto_Npc251_5
    ActorCommandWait
    ActorWalkRoute 251, 374, 425, 1, 8, 0
    VMSleep 10
    ActorWalkRoute 255, 373, 425, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 251, Route5_Movement_BiancaHiddenGrotto_Npc251_6
    ActorCommandWait
    // "The sound is coming from\nsomewhere around here.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route5_Text_SoundComingFromSomewhere, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 251, Route5_Movement_BiancaHiddenGrotto_Npc251_7
    ActorCommandWait
    // "Wow! Here it is![f000]븁\u0000\nThere's a gap, and it looks like\nwe can fit through![f000]븁\u0000\nC'mon! Let's go have a look![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route5_Text_WowHereTheresGap, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 255, Route5_Movement_BiancaHiddenGrotto_Npc251_2
    ActorCommandWait
    // "Look!\nYou've found a narrow path![f000]븁\u0000\nWill you follow it?"
    SystemMessage Route5_Text_LookYouveFoundNarrow, 2
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03E8
    SystemMessageClose
    ActorCommandExec 251, Route5_Movement_BiancaHiddenGrotto_Npc251_8
    VMSleep 8
    ActorCommandExec 255, Route5_Movement_BiancaHiddenGrotto_Player_2
    ActorCommandWait
    // "This is too good to pass up! Let's go in![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route5_Text_TooGoodPassUp, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 251, Route5_Movement_BiancaHiddenGrotto_Npc251_2
    ActorCommandExec 255, Route5_Movement_BiancaHiddenGrotto_Npc251_2
    ActorCommandWait
    VMJump L_03EA

L_03E8:
    SystemMessageClose

L_03EA:
    HiddenHollowSet HIDDEN_HOLLOW_ROUTE_5, 0, 0, 0
    RTReserveScript 6
    SEPlay SEQ_SE_KAIDAN
    HiddenHollowCallWarpIn HIDDEN_HOLLOW_ROUTE_5
    BGMChangeMap
    WorkSetConst EVENT_WORK_ROUTE_5_BIANCA_HIDDEN_GROTTO_STATE, 1
    MedalDiscover 57
    MedalDiscover 85
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

Route5_Movement_BiancaHiddenGrotto_Npc251_1:
    Move MOVEMENT_WALK_LEFT_8F, 4
    MoveEnd

Route5_Movement_BiancaHiddenGrotto_Npc251_3:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route5_Movement_BiancaHiddenGrotto_Npc251_5:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

Route5_Movement_BiancaHiddenGrotto_Npc251_6:
    Move MOVEMENT_STAY_WALK_LEFT_16F, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_16F, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_STAY_WALK_DOWN_16F, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

Route5_Movement_BiancaHiddenGrotto_Npc251_7:
    Move MOVEMENT_WALK_RIGHT_16F, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_STAY_WALK_UP_16F, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_16F, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_STAY_WALK_DOWN_16F, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_WALK_LEFT_16F, 1
    Move MOVEMENT_STAY_WALK_DOWN_16F, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_STAY_WALK_UP_16F, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

Route5_Movement_BiancaHiddenGrotto_Player_3:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 3
    Move MOVEMENT_WALK_UP_8F, 10
    MoveEnd

Route5_Npc_BerrySeller:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_DAILY_ROUTE_5_BERRY_SELLER_A
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04E3
    Random EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 5

L_04E3:
    VMStackPushFlag EVENT_FLAG_DAILY_ROUTE_5_BERRY_SELLER_B
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0508
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMCall L_0522
    VMJump L_051C

L_0508:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'll keep gathering Berries. Come back\ntomorrow if you want more!"
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_IllKeepGatheringBerries, 0, 0
    LastKeyWait
    ActorMessageClose

L_051C:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0522:
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8028, 0
    WorkSetConst 0x8026, 200
    MoneyWindowDisplay 31, 1
    WorkCmpConst EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 0
    VMJumpIf CMP_EQ, L_0553
    VMJump L_0561

L_0553:
    WordSetItemNameEx 0, ITEM_POMEG_BERRY, 2, 0
    VMJump L_0606

L_0561:
    WorkCmpConst EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 1
    VMJumpIf CMP_EQ, L_0574
    VMJump L_0582

L_0574:
    WordSetItemNameEx 0, ITEM_KELPSY_BERRY, 2, 0
    VMJump L_0606

L_0582:
    WorkCmpConst EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 2
    VMJumpIf CMP_EQ, L_0595
    VMJump L_05A3

L_0595:
    WordSetItemNameEx 0, ITEM_QUALOT_BERRY, 2, 0
    VMJump L_0606

L_05A3:
    WorkCmpConst EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 3
    VMJumpIf CMP_EQ, L_05B6
    VMJump L_05C4

L_05B6:
    WordSetItemNameEx 0, ITEM_HONDEW_BERRY, 2, 0
    VMJump L_0606

L_05C4:
    WorkCmpConst EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 4
    VMJumpIf CMP_EQ, L_05D7
    VMJump L_05E5

L_05D7:
    WordSetItemNameEx 0, ITEM_GREPA_BERRY, 2, 0
    VMJump L_0606

L_05E5:
    WorkCmpConst EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 5
    VMJumpIf CMP_EQ, L_05F8
    VMJump L_0606

L_05F8:
    WordSetItemNameEx 0, ITEM_TAMATO_BERRY, 2, 0
    VMJump L_0606

L_0606:
    VMStackPushFlag EVENT_FLAG_DAILY_ROUTE_5_BERRY_SELLER_A
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_062B
    // "Hi, Trainer! Will you buy the Berries\nI gathered?[f000]븁\u0000\nFive [f000]ĉ\u0001\u0000 for just $200!\nYou want them. You'll buy them, right?"
    ActorMessage MSGFILE_SCRIPT, Route5_Text_HiTrainerWillBuy, 0, 2, 0
    VMJump L_0637

L_062B:
    // "I'll sell you five [f000]ĉ\u0001\u0000\nfor just $200.[f000]븀\u0000\nYou want them. You'll buy them, right?"
    ActorMessage MSGFILE_SCRIPT, Route5_Text_IllSellFiveJust, 0, 2, 0

L_0637:
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_08FE
    WorkCmpConst EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 0
    VMJumpIf CMP_EQ, L_0661
    VMJump L_066F

L_0661:
    ItemCheckSpace ITEM_POMEG_BERRY, 5, 0x8028
    VMJump L_0714

L_066F:
    WorkCmpConst EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 1
    VMJumpIf CMP_EQ, L_0682
    VMJump L_0690

L_0682:
    ItemCheckSpace ITEM_KELPSY_BERRY, 5, 0x8028
    VMJump L_0714

L_0690:
    WorkCmpConst EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 2
    VMJumpIf CMP_EQ, L_06A3
    VMJump L_06B1

L_06A3:
    ItemCheckSpace ITEM_QUALOT_BERRY, 5, 0x8028
    VMJump L_0714

L_06B1:
    WorkCmpConst EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 3
    VMJumpIf CMP_EQ, L_06C4
    VMJump L_06D2

L_06C4:
    ItemCheckSpace ITEM_HONDEW_BERRY, 5, 0x8028
    VMJump L_0714

L_06D2:
    WorkCmpConst EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 4
    VMJumpIf CMP_EQ, L_06E5
    VMJump L_06F3

L_06E5:
    ItemCheckSpace ITEM_GREPA_BERRY, 5, 0x8028
    VMJump L_0714

L_06F3:
    WorkCmpConst EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 5
    VMJumpIf CMP_EQ, L_0706
    VMJump L_0714

L_0706:
    ItemCheckSpace ITEM_TAMATO_BERRY, 5, 0x8028
    VMJump L_0714

L_0714:
    MoneyCheck 0x8027, 0x8026
    VMStackPush 0x8028
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0745
    MoneyWindowClose
    // "Oh! But your Bag is full!"
    ActorMessage MSGFILE_SCRIPT, Route5_Text_OhButBagFull, 0, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_08F8

L_0745:
    VMStackPush 0x8027
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0770
    MoneyWindowClose
    // "Oh! But you don't have enough money."
    ActorMessage MSGFILE_SCRIPT, Route5_Text_OhButDontHave, 0, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_08F8

L_0770:
    SEPlay SEQ_SE_SYS_22
    MoneySub 0x8026
    MoneyWindowUpdate
    SEWait
    // "Five [f000]ĉ\u0001\u0000 for $200!\nYou're a smart shopper![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route5_Text_Five200YoureSmart, 0, 2, 0
    MessageWindowCloseAll
    MoneyWindowClose
    WorkCmpConst EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 0
    VMJumpIf CMP_EQ, L_079F
    VMJump L_07C5

L_079F:
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 169
    WorkSet 0x8001, 5
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_08E2

L_07C5:
    WorkCmpConst EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 1
    VMJumpIf CMP_EQ, L_07D8
    VMJump L_07FE

L_07D8:
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 170
    WorkSet 0x8001, 5
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_08E2

L_07FE:
    WorkCmpConst EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 2
    VMJumpIf CMP_EQ, L_0811
    VMJump L_0837

L_0811:
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 171
    WorkSet 0x8001, 5
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_08E2

L_0837:
    WorkCmpConst EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 3
    VMJumpIf CMP_EQ, L_084A
    VMJump L_0870

L_084A:
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 172
    WorkSet 0x8001, 5
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_08E2

L_0870:
    WorkCmpConst EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 4
    VMJumpIf CMP_EQ, L_0883
    VMJump L_08A9

L_0883:
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 173
    WorkSet 0x8001, 5
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_08E2

L_08A9:
    WorkCmpConst EVENT_WORK_ROUTE_5_BERRY_SELLER_STATE, 5
    VMJumpIf CMP_EQ, L_08BC
    VMJump L_08E2

L_08BC:
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 174
    WorkSet 0x8001, 5
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_08E2

L_08E2:
    // "I'll keep gathering Berries. Come back\ntomorrow if you want more!"
    ActorMessage MSGFILE_SCRIPT, Route5_Text_IllKeepGatheringBerries, 0, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    MoneyWindowClose
    FlagSet EVENT_FLAG_DAILY_ROUTE_5_BERRY_SELLER_B

L_08F8:
    VMJump L_0910

L_08FE:
    MoneyWindowClose
    // "Boo!\nAnd I went to all that trouble[f000]븀\u0000\nto gather Berries."
    ActorMessage MSGFILE_SCRIPT, Route5_Text_BooWentAllTrouble, 0, 2, 0
    LastKeyWait
    MessageWindowCloseAll

L_0910:
    FlagSet EVENT_FLAG_DAILY_ROUTE_5_BERRY_SELLER_A
    VMReturn

Route5_Npc_BikerCharles:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    TrainerCardHasBadge 0x8024, 3
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0959
    // "I'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nNow, I'm having a Triple Battle\nwith the opponent in front of me!"
    // "I'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nNow, I'm having a Rotation Battle\nwith the opponent in front of me!"
    ActorMessageVersioned 1024, Route5_Text_ImHeartbreakerNameCharles, Route5_Text_ImHeartbreakerNameCharles_6, 8, 0, 0
    LastKeyWait
    ActorMessageClose
    ActorCommandExec 8, Route5_Movement_BikerCharles_Biker_1
    ActorCommandWait
    VMJump L_09D3

L_0959:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_ROUTE_5_TALKED_TO_BIKER_CHARLES
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_09CD
    // "I'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nI wanted to get the attention of a girl\nI like, so I mastered a new style of[f000]븀\u0000\nPokémon battling called Triple Battle.[f000]븁\u0000\nWant to learn about it?"
    // "I'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nI wanted to get the attention of a girl\nI like, so I mastered a new style of[f000]븀\u0000\nPokémon battling called Rotation Battle.[f000]븁\u0000\nWant to learn about it?"
    ActorMessageVersioned 1024, Route5_Text_ImHeartbreakerNameCharles_2, Route5_Text_ImHeartbreakerNameCharles_7, 8, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_09B5
    FlagSet EVENT_FLAG_ROUTE_5_TALKED_TO_BIKER_CHARLES
    // "In Triple Battles, you send out three\nPokémon at a time and battle![f000]븁\u0000\nThe rules are simple: just make all of\nyour opponent's Pokémon faint.[f000]븁\u0000\nAnd that's a rough explanation\nof Triple Battles.[f000]븁\u0000"
    // "In Rotation Battles, you send out three\nPokémon at a time and battle![f000]븁\u0000\nOne Pokémon takes the lead position,\nand the other two stand on each side.[f000]븁\u0000\nThe trick is, each turn you can change\ntheir positions...[f000]븁\u0000\nAnd that's a rough explanation\nof Rotation Battles.[f000]븁\u0000"
    ActorMessageVersioned 1024, Route5_Text_TripleBattlesSendOut, Route5_Text_RotationBattlesSendOut, 8, 0, 0
    VMCall L_09D9
    VMJump L_09C7

L_09B5:
    // "Oh, man! Getting someone's attention is\nreally hard."
    // "Oh, man! Getting someone's attention is\nreally hard."
    ActorMessageVersioned 1024, Route5_Text_OhManGettingSomeones, Route5_Text_OhManGettingSomeones_2, 8, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_09C7:
    VMJump L_09D3

L_09CD:
    VMCall L_09D9

L_09D3:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_09D9:
    // "I'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nHey! If you're a Trainer, how about a\nTriple Battle?"
    // "I'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nHey! If you're a Trainer, how about a\nRotation Battle?"
    ActorMessageVersioned 1024, Route5_Text_ImHeartbreakerNameCharles_3, Route5_Text_ImHeartbreakerNameCharles_8, 8, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0C28
    WorkSetConst 0x8029, 0
    PokemonPartyGetCount 0x8029, 2
    VMStackPush 0x8029
    VMStackPushConst 3
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0A35
    // "I hate to burst your bubble when you're\nall fired up, but...[f000]븁\u0000\nIn Triple Battles, you need three or\nmore Pokémon to battle."
    // "I hate to burst your bubble when you're\nall fired up, but...[f000]븁\u0000\nIn Rotation Battles, you need three or\nmore Pokémon to battle."
    ActorMessageVersioned 1024, Route5_Text_HateBurstBubbleWhen, Route5_Text_HateBurstBubbleWhen_2, 8, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0C22

L_0A35:
    // "You've got a good attitude, don't you![f000]븁\u0000\nI'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nI'm always at full throttle.[f000]븁\u0000"
    // "You've got a good attitude, don't you![f000]븁\u0000\nI'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nI'm always at full throttle.[f000]븁\u0000"
    ActorMessageVersioned 1024, Route5_Text_YouveGotGoodAttitude, Route5_Text_YouveGotGoodAttitude_2, 8, 0, 0
    ActorMessageClose
    VMCall L_0C42
    GameGetVersion 0x8023
    WorkCmpConst 0x8023, 22
    VMJumpIf CMP_EQ, L_0A62
    VMJump L_0A70

L_0A62:
    CallTrainerBattle TRAINER_MOTORCYCLIST_CHARLES_2, 0, 0
    VMJump L_0A91

L_0A70:
    WorkCmpConst 0x8023, 23
    VMJumpIf CMP_EQ, L_0A83
    VMJump L_0A91

L_0A83:
    CallTrainerBattle TRAINER_MOTORCYCLIST_CHARLES, 0, 0
    VMJump L_0A91

L_0A91:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0ACE
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x1558000, 0, 0x1b18000, 1
    EvCameraWait
    CallTrainerBattleEnd
    VMJump L_0AD0

L_0ACE:
    CallTrainerLose

L_0AD0:
    // "Sheesh. That's embarrassing. Getting\nschooled when I was planning to teach.[f000]븁\u0000\nStill, you have potential![f000]븁\u0000\nYou have to understand your Pokémon\nto win in a Triple Battle.[f000]븁\u0000"
    // "Sheesh. That's embarrassing. Getting\nschooled when I was planning to teach.[f000]븁\u0000\nStill, you have potential![f000]븁\u0000\nYou have to understand your Pokémon\nto win in a Rotation Battle.[f000]븁\u0000"
    ActorMessageVersioned 1024, Route5_Text_SheeshThatsEmbarrassingGetting, Route5_Text_SheeshThatsEmbarrassingGetting_2, 8, 0, 0
    ActorMessageClose
    VMCall L_0D4C
    // "I'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nRiding a bike and becoming the wind fits\na bad boy like me.[f000]븁\u0000"
    // "I'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nRiding a bike and becoming the wind fits a\nbad boy like me.[f000]븁\u0000"
    ActorMessageVersioned 1024, Route5_Text_ImHeartbreakerNameCharles_5, Route5_Text_ImHeartbreakerNameCharles_10, 8, 0, 0
    ActorMessageClose
    VMCall L_0DB6
    VMSleep 30
    EvCameraReturn 20
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    ActorCommandExec 9, Route5_Movement_BikerCharles_AceTrainerM_1
    VMSleep 8
    ActorCommandExec 255, Route5_Movement_BiancaHiddenGrotto_Npc251_4
    ActorCommandExec 13, Route5_Movement_BiancaHiddenGrotto_Player_2
    ActorCommandExec 14, Route5_Movement_BiancaHiddenGrotto_Player_2
    ActorCommandExec 15, Route5_Movement_BiancaHiddenGrotto_Player_2
    ActorCommandExec 16, Route5_Movement_BiancaHiddenGrotto_Player_2
    ActorCommandExec 17, Route5_Movement_BiancaHiddenGrotto_Player_2
    ActorCommandWait
    // "You were great![f000]븁\u0000\nCharles, too.\nHe was great to some extent, I guess![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route5_Text_WereGreatCharlesToo, 9, 0, 0
    MessageWindowCloseAll
    MultiMessage 68, 3, 3, 1
    VMSleep 10
    MultiMessage 69, 20, 13, 2
    VMSleep 10
    MultiMessage 70, 5, 20, 3
    VMSleep 30
    MessageWindowCloseNumber 1
    VMSleep 5
    MessageWindowCloseNumber 2
    VMSleep 5
    MessageWindowCloseNumber 3
    ActorCommandExec 9, Route5_Movement_BikerCharles_AceTrainerM_2
    ActorCommandExec 10, Route5_Movement_BikerCharles_BackersF_1
    ActorCommandExec 11, Route5_Movement_BikerCharles_BackpackerF_1
    ActorCommandExec 12, Route5_Movement_BikerCharles_BackpackerM_1
    ActorCommandExec 13, Route5_Movement_BikerCharles_BackpackerM_2
    ActorCommandExec 14, Route5_Movement_BikerCharles_Hiker
    ActorCommandExec 15, Route5_Movement_BikerCharles_BackersF_2
    ActorCommandExec 16, Route5_Movement_BikerCharles_PkmnBreederF
    VMSleep 30
    FadeEx 3, 0, 16, 4
    ActorCommandWait
    FadeExWait
    ActorDelete 8
    ActorDelete 9
    ActorDelete 10
    ActorDelete 11
    ActorDelete 12
    ActorDelete 13
    ActorDelete 14
    ActorDelete 15
    ActorDelete 16
    ActorDelete 17
    FlagSet EVENT_FLAG_ROUTE_5_HIDE_TRAINERS
    VMSleep 30
    FadeEx 3, 16, 0, 4
    FadeExWait

L_0C22:
    VMJump L_0C3A

L_0C28:
    // "I'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nI have some advice for you.\nChallenge is the essence of life!"
    // "I'm a heartbreaker...\nMy name... Charles.[f000]븁\u0000\nI have some advice for you.[f000]븁\u0000\nChallenge is the essence of life!"
    ActorMessageVersioned 1024, Route5_Text_ImHeartbreakerNameCharles_4, Route5_Text_ImHeartbreakerNameCharles_9, 8, 0, 0
    LastKeyWait
    ActorMessageClose

L_0C3A:
    WorkSetConst 0x8029, 0
    VMReturn

L_0C42:
    ActorCommandExec 9, Route5_Movement_BikerCharles_AceTrainerM_3
    ActorCommandExec 10, Route5_Movement_BikerCharles_BackersF_3
    ActorCommandExec 11, Route5_Movement_BikerCharles_BackpackerF_2
    ActorCommandExec 12, Route5_Movement_BikerCharles_BackpackerF_2
    ActorCommandExec 13, Route5_Movement_BikerCharles_Biker_1
    ActorCommandExec 14, Route5_Movement_BikerCharles_Biker_1
    ActorCommandExec 15, Route5_Movement_BikerCharles_Biker_1
    ActorCommandExec 16, Route5_Movement_BikerCharles_Biker_1
    ActorCommandWait
    ActorCommandExec 9, Route5_Movement_BiancaHiddenGrotto_Npc251_2
    ActorCommandExec 10, Route5_Movement_BiancaHiddenGrotto_Npc251_2
    ActorCommandExec 17, Route5_Movement_BikerCharles_Biker_1
    ActorCommandWait
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x1558000, 0, 0x1b18000, 20
    PlayerGetDirection 0x8022
    WorkCmpConst 0x8022, 0
    VMJumpIf CMP_EQ, L_0CEB
    WorkCmpConst 0x8022, 2
    VMJumpIf CMP_EQ, L_0CEB
    WorkCmpConst 0x8022, 1
    VMJumpIf CMP_EQ, L_0CEB
    VMJump L_0CFF

L_0CEB:
    ActorWalkRoute 255, 342, 433, 0, 8, 0
    VMJump L_0D30

L_0CFF:
    WorkCmpConst 0x8022, 3
    VMJumpIf CMP_EQ, L_0D12
    VMJump L_0D30

L_0D12:
    ActorCommandExec 255, Route5_Movement_BikerCharles_BackersF_3
    ActorCommandWait
    ActorWalkRoute 255, 342, 433, 0, 8, 0
    VMJump L_0D30

L_0D30:
    VMSleep 8
    ActorCommandExec 8, Route5_Movement_BikerCharles_Biker_1
    ActorCommandWait
    ActorCommandExec 255, Route5_Movement_BiancaHiddenGrotto_Npc251_8
    ActorCommandWait
    EvCameraWait
    VMReturn

L_0D4C:
    ActorWalkRoute 8, 338, 433, 0, 6, 0
    VMSleep 8
    ActorCommandExec 13, Route5_Movement_BikerCharles_BackpackerM_3
    ActorCommandExec 14, Route5_Movement_BikerCharles_AceTrainerM_1
    ActorCommandExec 15, Route5_Movement_BikerCharles_BackersF_3
    ActorCommandExec 16, Route5_Movement_BikerCharles_BackpackerF_2
    ActorCommandWait
    ActorCommandExec 14, Route5_Movement_BikerCharles_BackpackerM_3
    ActorCommandExec 15, Route5_Movement_BikerCharles_BackpackerF_2
    ActorCommandExec 17, Route5_Movement_BikerCharles_BackpackerF_2
    ActorCommandWait
    EvCameraMoveTo 9688, 0, 0xed000, 0x1528000, 0, 0x1b18000, 40
    EvCameraWait
    VMReturn

L_0DB6:
    ActorCommandExec 8, Route5_Movement_BikerCharles_Biker_2
    VMSleep 18
    ActorCommandExec 13, Route5_Movement_BikerCharles_BackpackerM_4
    ActorCommandExec 14, Route5_Movement_BikerCharles_BackpackerM_4
    ActorCommandExec 15, Route5_Movement_BikerCharles_BackpackerM_4
    ActorCommandExec 16, Route5_Movement_BikerCharles_BackpackerM_4
    ActorCommandExec 17, Route5_Movement_BikerCharles_BackpackerM_4
    ActorCommandWait
    VMReturn
    .balign 4, 0

Route5_Movement_BiancaHiddenGrotto_Npc251_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route5_Movement_BiancaHiddenGrotto_Npc251_4:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Route5_Movement_BiancaHiddenGrotto_Npc251_8:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Route5_Movement_BiancaHiddenGrotto_Player_2:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

Route5_Movement_AceTrainer_AceTrainerM:
    Move MOVEMENT_STAY_WALK_LEFT_4F, 3
    MoveEnd

Route5_Movement_BikerCharles_BackersF_3:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

Route5_Movement_BikerCharles_AceTrainerM_1:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

Route5_Movement_BikerCharles_BackpackerM_3:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

Route5_Movement_BikerCharles_BackpackerF_2:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

Route5_Movement_BikerCharles_Biker_1:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

Route5_Movement_BikerCharles_BackpackerM_4:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

Route5_Movement_BiancaHiddenGrotto_Player_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
    Move MOVEMENT_DASH_UP_6F, 1
    MoveEnd
    Move MOVEMENT_STAY_IDLE_8F, 1
    MoveEnd

Route5_Movement_BikerCharles_Biker_2:
    Move MOVEMENT_WALK_LEFT_16F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_LEFT_2F, 8
    MoveEnd
    VMStackAdd
    VMNop2
    VMStackMul
    VMReturn
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

Route5_Movement_BikerCharles_AceTrainerM_3:
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

Route5_Movement_BikerCharles_AceTrainerM_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 4
    MoveEnd

Route5_Movement_BikerCharles_BackersF_1:
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 5
    MoveEnd

Route5_Movement_BikerCharles_BackpackerF_1:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 5
    MoveEnd

Route5_Movement_BikerCharles_BackpackerM_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 5
    MoveEnd

Route5_Movement_BikerCharles_BackpackerM_2:
    Move MOVEMENT_WALK_RIGHT_8F, 8
    MoveEnd

Route5_Movement_BikerCharles_Hiker:
    Move MOVEMENT_WALK_LEFT_8F, 6
    MoveEnd

Route5_Movement_BikerCharles_BackersF_2:
    Move MOVEMENT_WALK_LEFT_8F, 6
    MoveEnd

Route5_Movement_BikerCharles_PkmnBreederF:
    Move MOVEMENT_WALK_LEFT_8F, 6
    MoveEnd

Route5_Npc_AceTrainer:
    ActorsPauseAll
    TrainerCardHasBadge 0x8024, 3
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0F41
    SEPlay SEQ_SE_MESSAGE
    ActorCommandExec 9, Route5_Movement_AceTrainer_AceTrainerM
    ActorCommandWait
    // "Am I going to lose to the heartbreaker?\nI have a girlfriend!"
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_AmGoingLoseHeartbreaker, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0F5F

L_0F41:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ActorCommandExec 9, Route5_Movement_BiancaHiddenGrotto_Player_1
    ActorCommandWait
    // "You have four Gym Badges...\nYou might be able to defeat Charles![f000]븁\u0000\nPlease beat him for me!"
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_HaveFourGymBadges, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0F5F:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route5_Npc_Backer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Because it's a battle, one person has\nto win and one person has to lose.[f000]븁\u0000\nI wish my boyfriend could just enjoy\nthe battle and not worry about losing.[f000]븀\u0000\nSometimes he gets too serious."
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_BecauseItsBattleOne, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route5_Npc_Backpacker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "There seems to be a lot to think about,\nbut it looks really fun!"
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_ThereSeemsLotThink, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route5_Npc_Backpacker_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Battling with three Pokémon.\nThat itself makes me very excited!"
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_BattlingThreePokemonItself, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route5_Npc_Backpacker_3:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Triple Battle and\nRotation Battle...[f000]븁\u0000\nThere are various styles of\nPokémon battling."
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_TripleBattleRotationBattle, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route5_Npc_Hiker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Trainer called Charles\nis quite tough to beat.[f000]븁\u0000\nIf you have four Gym Badges,\nyou might be a match for him."
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_TrainerCalledCharlesQuite, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route5_Npc_Backer_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "There are so many different Pokémon,\nit's difficult to decide which ones[f000]븀\u0000\nto battle with."
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_ThereManyDifferentPokemon, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route5_Npc_Breeder:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "There are a lot of Pokémon.\nSo I like this!"
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_ThereLotPokemonLike, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route5_Npc_Backpacker_4:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Looking at this kind of battle\nmakes me curious about the[f000]븀\u0000\nPokémon World Tournament.[f000]븀\u0000\nI hear it will be held in Driftveil City."
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_LookingKindBattleMakes, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route5_Npc_DrawbridgeWoman:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The drawbridge goes up\nwhen a ship needs to pass.[f000]븁\u0000\nThen, the Pokémon that are resting\non the bridge fly away all at once!"
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_DrawbridgeGoesUpWhen, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route5_Npc_CherenBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_ROUTE_5_CHEREN_BATTLE_DONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1090
    // "Cheren: I heard that you met\na Pokémon Trainer called N.[f000]븁\u0000\nThat's not really why I'm here, though.\nWill you battle me?"
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_CherenHeardMetPokemon, 0, 0
    FlagSet EVENT_FLAG_ROUTE_5_CHEREN_BATTLE_DONE
    VMJump L_109A

L_1090:
    // "Cheren: There's something I want\nto check by having a battle with you.[f000]븁\u0000\nHow about it?"
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_CherenTheresSomethingWant, 0, 0

L_109A:
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_11DA
    WordSetMemoryLinkPlayerName 0, 1
    // "You remind me of [f000]Ā\u0001\u0001.\nThat makes me excited about[f000]븀\u0000\nthis Pokémon battle![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_RemindMakesExcitedAbout, 0, 0
    MessageWindowCloseAll
    WorkSetConst 0x802a, 0
    WorkSetConst 0x802b, 0
    MemoryLinkGetVar 0, 0x802a
    WorkCmpConst 0x802a, 0
    VMJumpIf CMP_EQ, L_10E8
    VMJump L_10F4

L_10E8:
    WorkSetConst 0x802b, 709
    VMJump L_1132

L_10F4:
    WorkCmpConst 0x802a, 1
    VMJumpIf CMP_EQ, L_1107
    VMJump L_1113

L_1107:
    WorkSetConst 0x802b, 710
    VMJump L_1132

L_1113:
    WorkCmpConst 0x802a, 2
    VMJumpIf CMP_EQ, L_1126
    VMJump L_1132

L_1126:
    WorkSetConst 0x802b, 711
    VMJump L_1132

L_1132:
    CallTrainerBattle 0x802b, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1159
    CallTrainerBattleEnd
    VMJump L_115B

L_1159:
    CallTrainerLose

L_115B:
    WordSetMemoryLinkPlayerName 0, 1
    ActorCommandExec 21, Route5_Movement_BiancaHiddenGrotto_Npc251_4
    ActorCommandWait
    // "I talked with [f000]Ā\u0001\u0001 here before.[f000]븁\u0000\nWe all have our own brand of strength,\npeople and Pokémon both.[f000]븁\u0000\nThe strength to make our dreams\na reality, the strength to protect[f000]븀\u0000\nwhat we hold most dear...[f000]븀\u0000\nThat's what I said.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_TalkedHereBeforeWe, 0, 0
    // "I was thinking about how I hope N can see\nthe same thing...but during our battle,[f000]븀\u0000\nI came to understand something.[f000]븁\u0000\nDuring his journey, N also saw\nwhat we saw.[f000]븁\u0000\nIf I tell this story, [f000]Ā\u0001\u0001\nwill probably be happy.[f000]븁\u0000\nThank you![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_ThinkingAboutHowHope, 0, 0
    MessageWindowCloseAll
    PlayerGetDirection 0x8010
    VMStackPush 0x8010
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_11AC
    ActorWalkRoute 21, 370, 438, 0, 8, 1
    VMJump L_11BA

L_11AC:
    ActorWalkRoute 21, 370, 439, 0, 8, 0

L_11BA:
    VMSleep 20
    ActorCommandExec 255, Route5_Movement_BiancaHiddenGrotto_Player_2
    ActorCommandWait
    ActorDelete 21
    FlagSet EVENT_FLAG_ROUTE_5_HIDE_CHEREN_BATTLE
    FlagSet EVENT_FLAG_0x01b6
    VMJump L_11E8

L_11DA:
    // "Not interested?[f000]븁\u0000\nWell, I'll be here, so when you change\nyour mind, please come battle me."
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_NotInterestedWellIll, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_11E8:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route5_Npc_Musician:
    ActorsPauseAll
    ItemCheckAmount ITEM_PROP_CASE, 1, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_12D8
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    TrainerFlagGet TRAINER_MUSICIAN_PRESTON, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_12C4
    TrainerBGMPlayPush TRAINER_MUSICIAN_PRESTON
    // "Hum fiercely! My battle song!\nBattle fiercely! My Pokémon![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_HumFiercelyBattleSong_2, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_MUSICIAN_PRESTON, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1265
    TrainerFlagSet TRAINER_MUSICIAN_PRESTON
    CallTrainerBattleEnd
    VMJump L_1267

L_1265:
    CallTrainerLose

L_1267:
    MusicalIsPropOwned 84, EVENT_WORK_LOCAL_01
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_12B0
    // "In battling you, I came to understand...[f000]븁\u0000\nYou're the best!\nHere! This is for you![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_BattlingCameUnderstandYoure, 0, 0
    MessageWindowCloseAll
    WorkSetConst 0x8008, 84
    WorkSetConst 0x8009, 1
    RTCallGlobal SCRIPT_ID(Musical_Global_ReceiveProp)
    // "If you want your Pokémon to\nhold this Electric Guitar,[f000]븀\u0000\ngo to the Musical Theater![f000]븀\u0000\nCooler than cool!"
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_IfWantPokemonHold, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_12BE

L_12B0:
    // "In battling you, I came to understand...[f000]븁\u0000\nYou're the best![f000]븁\u0000\nAfter all, you have the\nElectric Guitar Prop!"
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_BattlingCameUnderstandYoure_2, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_12BE:
    VMJump L_12D2

L_12C4:
    // "If you want your Pokémon to\nhold this Electric Guitar,[f000]븀\u0000\ngo to the Musical Theater![f000]븀\u0000\nCooler than cool!"
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_IfWantPokemonHold, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_12D2:
    VMJump L_12EC

L_12D8:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hum fiercely! My battle song!\nBattle fiercely! My Pokémon![f000]븁\u0000\nHuh?\nYou don't have a Prop Case, do you?[f000]븀\u0000\nThen I won't battle you!"
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_HumFiercelyBattleSong, 0, 0
    LastKeyWait
    ActorMessageClose

L_12EC:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route5_Npc_SummerKid:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "In hot summer, I want to cool down\nwith Water-type Pokémon.[f000]븁\u0000\nOn the other hand, in cold winter,\nI want to warm up with Fire-type Pokémon."
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_HotSummerWantCool, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route5_Npc_Woman:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "A Pokémon you are proud of\nwins with your favorite move![f000]븁\u0000\nThat's when a Trainer definitely smiles."
    ParentActorMessage MSGFILE_SCRIPT, Route5_Text_PokemonProudWinsFavorite, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
