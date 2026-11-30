#include "asm/field_script.inc"
#include "text/script/humilau_city_6.h"

    ScriptEntry HumilauCity6_Npc_Socialite
    ScriptEntry HumilauCity6_Npc_Mienfoo
    ScriptEntry HumilauCity6_Bg_HomeVideo
    ScriptEntry HumilauCity6_Bg_Expensive
    ScriptEntry HumilauCity6_Trigger_Scolding
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0

HumilauCity6_Npc_Socialite:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_HUMILAU_CITY_6_TALKED_TO_SOCIALITE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0051
    PedometerGet EVENT_WORK_0x400e
    DebugPrint EVENT_WORK_0x400e

L_0051:
    VMStackPushFlag EVENT_FLAG_DAILY_HUMILAU_CITY_6_SOCIALITE_A
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_007E
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "But if you change your mind,\nI don't mind asking you to walk[f000]븀\u0000\nwith my Mienfoo again."
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity6_Text_ButIfChangeMind, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_032A

L_007E:
    VMStackPushFlag EVENT_FLAG_DAILY_HUMILAU_CITY_6_SOCIALITE_A
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_HUMILAU_CITY_6_TALKED_TO_SOCIALITE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_01E3
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hey, you!\nWould you walk with my dear Mienfoo?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity6_Text_HeyWouldWalkDear, 1, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01CD
    WorkSetConst EVENT_WORK_0x400e, 0
    // "Oh my!\nYou're very understanding![f000]븁\u0000\nWonderful. Please walk a lot\nwith my cute Mienfoo![f000]븁\u0000\nBut...\nPlease don't go out of this house![f000]븁\u0000\nIt's dangerous outside.\nAll right. Take good care of my Mienfoo![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity6_Text_OhYoureVeryUnderstanding, 1, 0, 0
    MessageWindowCloseAll
    PlayerGetDirection 0x8020
    WorkCmpConst 0x8020, 0
    VMJumpIf CMP_EQ, L_00F5
    VMJump L_0111

L_00F5:
    ActorCommandExec 255, HumilauCity6_Movement_Socialite_Player_1
    ActorWalkRoute 0, 5, 4, 0, 8, 0
    VMJump L_016F

L_0111:
    WorkCmpConst 0x8020, 1
    VMJumpIf CMP_EQ, L_0124
    VMJump L_0140

L_0124:
    ActorCommandExec 255, HumilauCity6_Movement_Socialite_Player_1
    ActorWalkRoute 0, 5, 2, 0, 8, 0
    VMJump L_016F

L_0140:
    WorkCmpConst 0x8020, 2
    VMJumpIf CMP_EQ, L_0153
    VMJump L_016F

L_0153:
    ActorCommandExec 255, HumilauCity6_Movement_Socialite_Player_2
    ActorWalkRoute 0, 7, 2, 0, 8, 0
    VMJump L_016F

L_016F:
    ActorCommandWait
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    WorkSet 0x8000, 0
    WorkSet 0x8001, 4
    WorkSet 0x8002, 0
    WorkSet 0x8003, 0
    WorkSet 0x8004, 2
    RTCallGlobal SCRIPT_ID(ActorPair_Global_Start)
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    PedometerStart
    WorkSetConst EVENT_WORK_0x400f, 1
    FlagSet EVENT_FLAG_HUMILAU_CITY_6_TALKED_TO_SOCIALITE
    VMJump L_01DD

L_01CD:
    // "Oh my![f000]븁\u0000\nYou turned down my request.\nYou're mean.[f000]븁\u0000\nSome people say that I should walk\nmy Mienfoo myself.[f000]븁\u0000\nBut, it's impossible, because I've never\ncarried anything heavier than[f000]븀\u0000\na Poké Ball![f000]븁\u0000\n...But if you change your mind,\nI don't mind asking you to walk[f000]븀\u0000\nmy Mienfoo again."
    ActorMessage MSGFILE_SCRIPT, HumilauCity6_Text_OhTurnedDownRequest, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_01DD:
    VMJump L_032A

L_01E3:
    VMStackPush EVENT_WORK_0x400e
    VMStackPushConst 365
    VMStackCmp CMP_LT
    VMStackPushFlag EVENT_FLAG_HUMILAU_CITY_6_TALKED_TO_SOCIALITE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_02AC
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkSetConst 0x8025, 0
    // "You've just started walking.\nPlease walk more![f000]븁\u0000\n...Whaaat?[f000]븁\u0000\nYou're not going to say\nyou will quit in the middle of[f000]븀\u0000\nwalking my cute Mienfoo, are you?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity6_Text_YouveJustStartedWalking, 1, 4, 0
    ListMenuAnchorTopRight 31, 5, 0, 1, 32805
    ListMenuAdd 6, 65535, 0
    ListMenuAdd 7, 65535, 1
    ListMenuShow
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0296
    // "Oh my!\nWhat's the matter with you?[f000]븁\u0000\nIt looks like my cute Mienfoo still\nwants to walk![f000]븁\u0000\nIn that case, I can't give you a\nthank-you gift.[f000]븁\u0000\n...But if you change your mind,\nI don't mind asking you to walk[f000]븀\u0000\nwith my Mienfoo again.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity6_Text_OhWhatsMatterLooks, 1, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 2
    WorkSet 0x8001, 0
    RTCallGlobal SCRIPT_ID(ActorPair_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMCall L_0330
    PedometerEnd
    WorkSetConst EVENT_WORK_0x400f, 0
    FlagSet EVENT_FLAG_DAILY_HUMILAU_CITY_6_SOCIALITE_A
    FlagReset EVENT_FLAG_HUMILAU_CITY_6_TALKED_TO_SOCIALITE
    VMJump L_02A6

L_0296:
    // "Of course![f000]븁\u0000\nPlease walk my cute Mienfoo\nuntil it is totally satisfied."
    ActorMessage MSGFILE_SCRIPT, HumilauCity6_Text_CoursePleaseWalkCute, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_02A6:
    VMJump L_032A

L_02AC:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh my![f000]븁\u0000\nMy cute Mienfoo\nlooks very tough now.[f000]븁\u0000\nThank you very much\nfor walking my Mienfoo.[f000]븁\u0000\nI'll give this to you\nas a token of my appreciation.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity6_Text_OhCuteMienfooLooks, 1, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 88
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 2
    WorkSet 0x8001, 0
    RTCallGlobal SCRIPT_ID(ActorPair_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMCall L_0330
    // "Please walk my cute Mienfoo again!"
    ActorMessage MSGFILE_SCRIPT, HumilauCity6_Text_PleaseWalkCuteMienfoo, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    PedometerEnd
    WorkSetConst EVENT_WORK_0x400f, 0
    FlagSet EVENT_FLAG_DAILY_HUMILAU_CITY_6_SOCIALITE_A
    FlagSet EVENT_FLAG_DAILY_HUMILAU_CITY_6_SOCIALITE_B
    FlagReset EVENT_FLAG_HUMILAU_CITY_6_TALKED_TO_SOCIALITE

L_032A:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0330:
    PlayerGetGPosition 0x8021, 0x8022
    PlayerGetDirection 0x8020
    ActorGetGPosition 0, 0x8023, 0x8024
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0383
    ActorCommandExec 0, HumilauCity6_Movement_Socialite_Npc0_1
    VMJump L_0633

L_0383:
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_03C4
    ActorCommandExec 0, HumilauCity6_Movement_Socialite_Npc0_2
    VMJump L_0633

L_03C4:
    VMStackPush 0x8020
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0405
    ActorCommandExec 0, HumilauCity6_Movement_Socialite_Npc0_3
    VMJump L_0633

L_0405:
    VMStackPush 0x8020
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 8
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0446
    ActorCommandExec 0, HumilauCity6_Movement_Socialite_Npc0_4
    VMJump L_0633

L_0446:
    VMStackPush 0x8020
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0487
    ActorCommandExec 0, HumilauCity6_Movement_Socialite_Npc0_5
    VMJump L_0633

L_0487:
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_04C8
    ActorCommandExec 0, HumilauCity6_Movement_Socialite_Npc0_6
    VMJump L_0633

L_04C8:
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 6
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0509
    ActorCommandExec 0, HumilauCity6_Movement_Socialite_Npc0_7
    VMJump L_0633

L_0509:
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_054A
    ActorCommandExec 0, HumilauCity6_Movement_Socialite_Npc0_8
    VMJump L_0633

L_054A:
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0593
    ActorCommandExec 0, HumilauCity6_Movement_Socialite_Npc0_9
    ActorCommandExec 255, HumilauCity6_Movement_Socialite_Player_3
    VMJump L_0633

L_0593:
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_05DC
    ActorCommandExec 0, HumilauCity6_Movement_Socialite_Npc0_10
    ActorCommandExec 255, HumilauCity6_Movement_Socialite_Player_4
    VMJump L_0633

L_05DC:
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0625
    ActorCommandExec 0, HumilauCity6_Movement_Socialite_Npc0_11
    ActorCommandExec 255, HumilauCity6_Movement_Socialite_Player_4
    VMJump L_0633

L_0625:
    ActorWalkRoute 0, 5, 3, 1, 8, 0

L_0633:
    ActorCommandWait
    VMReturn
    .balign 4, 0
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

HumilauCity6_Movement_Socialite_Player_3:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

HumilauCity6_Movement_Socialite_Player_4:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

HumilauCity6_Movement_Socialite_Npc0_1:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

HumilauCity6_Movement_Socialite_Npc0_2:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

HumilauCity6_Movement_Socialite_Npc0_3:
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

HumilauCity6_Movement_Socialite_Npc0_4:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 3
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

HumilauCity6_Movement_Socialite_Npc0_5:
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

HumilauCity6_Movement_Socialite_Npc0_6:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

HumilauCity6_Movement_Socialite_Npc0_7:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

HumilauCity6_Movement_Socialite_Npc0_8:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

HumilauCity6_Movement_Socialite_Npc0_9:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

HumilauCity6_Movement_Socialite_Npc0_10:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

HumilauCity6_Movement_Socialite_Npc0_11:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

HumilauCity6_Npc_Mienfoo:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_0x0966
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_DAILY_HUMILAU_CITY_6_SOCIALITE_A
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_076F
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 619, 0
    // "...Yeep?"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity6_Text_Yeep, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    VMJump L_08B0

L_076F:
    VMStackPushFlag EVENT_FLAG_DAILY_HUMILAU_CITY_6_SOCIALITE_A
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_DAILY_HUMILAU_CITY_6_SOCIALITE_B
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_07B4
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 619, 0
    // "Yeeeep. ♪"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity6_Text_Yeeeep, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    VMJump L_08B0

L_07B4:
    VMStackPushFlag EVENT_FLAG_DAILY_HUMILAU_CITY_6_SOCIALITE_A
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_DAILY_HUMILAU_CITY_6_SOCIALITE_B
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_07F9
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 619, 0
    // "Yeep!"
    ParentActorMessage MSGFILE_SCRIPT, HumilauCity6_Text_Yeep_2, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    VMJump L_08B0

L_07F9:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    DebugPrint EVENT_WORK_0x400e
    WordSetPlayerName 0
    PedometerGet EVENT_WORK_0x400e
    PVPlay 619, 0
    VMStackPush EVENT_WORK_0x400e
    VMStackPushConst 99
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_0835
    // "The steps of the Mienfoo walking\nwith [f000]Ā\u0001\u0000 are somewhat clumsy."
    SystemMessage HumilauCity6_Text_StepsMienfooWalkingSomewhat, 2
    PVWait
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_08B0

L_0835:
    VMStackPush EVENT_WORK_0x400e
    VMStackPushConst 199
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_085A
    // "The steps of the Mienfoo walking\nwith [f000]Ā\u0001\u0000 are still clumsy."
    SystemMessage HumilauCity6_Text_StepsMienfooWalkingStill, 2
    PVWait
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_08B0

L_085A:
    VMStackPush EVENT_WORK_0x400e
    VMStackPushConst 299
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_087F
    // "The steps of the Mienfoo walking\nwith [f000]Ā\u0001\u0000 are getting smooth."
    SystemMessage HumilauCity6_Text_StepsMienfooWalkingGetting, 2
    PVWait
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_08B0

L_087F:
    VMStackPush EVENT_WORK_0x400e
    VMStackPushConst 364
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_08A4
    // "The steps of the Mienfoo walking\nwith [f000]Ā\u0001\u0000 are light!"
    SystemMessage HumilauCity6_Text_StepsMienfooWalkingLight, 2
    PVWait
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_08B0

L_08A4:
    // "The steps of the Mienfoo walking\nwith [f000]Ā\u0001\u0000 are very light![f000]븁\u0000\nMienfoo seems to be\nsatisfied with the walk!"
    SystemMessage HumilauCity6_Text_StepsMienfooWalkingVery, 2
    PVWait
    LastKeyWait
    MessageWindowCloseAll

L_08B0:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity6_Bg_HomeVideo:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    VMStackPushFlag EVENT_FLAG_HUMILAU_CITY_6_TALKED_TO_SOCIALITE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_08DF
    // "Is this a home video?\nMienfoo is in it!"
    SystemMessage HumilauCity6_Text_HomeVideoMienfoo, 2
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_091A

L_08DF:
    ActorCommandExec 1, HumilauCity6_Movement_HomeVideo_Socialite
    ActorCommandWait
    SEPlay SEQ_SE_SYS_58
    // "Hey, you!"
    ScreamMessage HumilauCity6_Text_Hey, 2
    SEWait
    MessageWaitAdvance
    InfoMessageClose
    ActorCommandExec 255, HumilauCity6_Movement_Socialite_Player_2
    ActorCommandWait
    // "What are you doing?[f000]븁\u0000\nIn front of my very eyes,\nyou disrupt Mienfoo's walk...[f000]븁\u0000\nOn top of that, you got engrossed\nin watching TV.[f000]븀\u0000\nWhat nerve![f000]븁\u0000\nStop taking a break, and walk\nmy Mienfoo![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity6_Text_WhatDoingFrontVery, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, HumilauCity6_Movement_Socialite_Player_2
    ActorCommandWait

L_091A:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity6_Bg_Expensive:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    VMStackPushFlag EVENT_FLAG_HUMILAU_CITY_6_TALKED_TO_SOCIALITE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0949
    // "A somewhat expensive-looking...\nbut ordinary trash can."
    SystemMessage HumilauCity6_Text_SomewhatExpensiveLookingBut, 2
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_09A2

L_0949:
    ActorCommandExec 1, HumilauCity6_Movement_Expensive_Socialite
    ActorCommandWait
    SEPlay SEQ_SE_SYS_58
    // "Hey, you!"
    ScreamMessage HumilauCity6_Text_Hey, 2
    SEWait
    MessageWaitAdvance
    InfoMessageClose
    ActorWalkRoute 1, 7, 5, 1, 4, 1
    ActorCommandExec 255, HumilauCity6_Movement_Expensive_Player
    ActorCommandWait
    // "What are you doing?[f000]븁\u0000\nYou have the audacity to check\nthe trash can in my house.[f000]븁\u0000\nIt's not good for the education of\nmy Mienfoo.[f000]븁\u0000\nNo matter how many times you check,\nthe trash can is empty![f000]븁\u0000\nPlease focus on walking![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity6_Text_WhatDoingHaveAudacity, 1, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 1, 6, 3, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 1, HumilauCity6_Movement_Socialite_Player_2
    ActorCommandWait

L_09A2:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HumilauCity6_Trigger_Scolding:
    ActorsPauseAll
    SEPlay SEQ_SE_SYS_58
    ActorCommandExec 1, HumilauCity6_Movement_Scolding_Socialite
    ActorCommandWait
    // "Hey, you!"
    ScreamMessage HumilauCity6_Text_Hey, 2
    SEWait
    MessageWaitAdvance
    InfoMessageClose
    ActorWalkRoute 1, 5, 6, 1, 4, 1
    ActorCommandExec 255, HumilauCity6_Movement_Scolding_Player_1
    ActorCommandWait
    // "What are you doing?[f000]븁\u0000\nI can understand very well\nthat my Mienfoo is so cute[f000]븀\u0000\nthat you want to take it out,[f000]븀\u0000\nbut you can't do that![f000]븁\u0000\nIt's dangerous outside![f000]븁\u0000\nWill you take responsibility\nif my Mienfoo gets hurt?[f000]븁\u0000\nPlease walk INSIDE the room![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HumilauCity6_Text_WhatDoingCanUnderstand, 1, 0, 0
    MessageWindowCloseAll
    ActorPairSetMoveEnable 1
    ActorWalkRoute 1, 6, 3, 1, 8, 0
    ActorCommandExec 255, HumilauCity6_Movement_Scolding_Player_2
    ActorCommandWait
    ActorCommandExec 1, HumilauCity6_Movement_Socialite_Player_2
    ActorCommandWait
    ActorPairSetMoveEnable 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

HumilauCity6_Movement_Scolding_Player_2:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

HumilauCity6_Movement_HomeVideo_Socialite:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

HumilauCity6_Movement_Scolding_Socialite:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0

HumilauCity6_Movement_Expensive_Socialite:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

HumilauCity6_Movement_Scolding_Player_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

HumilauCity6_Movement_Socialite_Player_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

HumilauCity6_Movement_Expensive_Player:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

HumilauCity6_Movement_Socialite_Player_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
