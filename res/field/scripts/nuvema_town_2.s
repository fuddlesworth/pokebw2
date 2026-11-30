#include "asm/field_script.inc"
#include "text/script/nuvema_town_2.h"

    ScriptEntry NuvemaTown2_Npc_Mom
    ScriptEntry NuvemaTown2_Event_RestAtHome
    ScriptEntry NuvemaTown2_Init_PlaceNpcs
    ScriptEntry NuvemaTown2_Init_MomWelcomeHome
    ScriptEntriesEnd

NuvemaTown2_Init_PlaceNpcs:
    VMHalt

NuvemaTown2_Init_MomWelcomeHome:
    ActorsPauseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x68000, 0, 0x58000, 40
    EvCameraWait
    // "Welcome home, dear.[f000]븁\u0000\nDid you find the friend you\nwere looking for?[f000]븁\u0000\nWasn't his name something like N?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NuvemaTown2_Text_WelcomeHomeDearDid, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, NuvemaTown2_Movement_MomWelcomeHome_Npc0_1
    ActorCommandWait
    ActorCommandExec 0, NuvemaTown2_Movement_MomWelcomeHome_Npc0_2
    ActorCommandWait
    // "Huh...?[f000]븁\u0000\nExcuse me![f000]븁\u0000\nHow embarrassing!\nMistaking a visitor for my own child![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NuvemaTown2_Text_HuhExcuseHowEmbarrassing, 0, 0, 0
    MessageWindowCloseAll
    EvCameraReturn 30
    ActorWalkRoute 0, 6, 9, 0, 8, 1
    ActorCommandWait
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    VMSleep 16
    ActorCommandExec 0, NuvemaTown2_Movement_MomWelcomeHome_Npc0_3
    ActorCommandWait
    WordSetPlayerName 0
    // "You're [f000]Ā\u0001\u0000?"
    // "You're [f000]Ā\u0001\u0000?"
    ActorMessageGendered 1024, NuvemaTown2_Text_Youre, NuvemaTown2_Text_Youre_2, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C6
    // "I knew it!\nYou look just like her![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NuvemaTown2_Text_KnewLookJustLike, 0, 0, 0
    VMJump L_00D2

L_00C6:
    // "Come now! Don't say that!\nMy eyes are actually quite sharp![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NuvemaTown2_Text_ComeNowDontSay, 0, 0, 0

L_00D2:
    // "I know your mom![f000]븁\u0000\nI met her when she was working\nat the Pokémon Center[f000]븀\u0000\nand I was a Trainer.[f000]븁\u0000\nThat's right! How are your Pokémon?[f000]븁\u0000\nYou're always welcome to let\nthem rest here!"
    ActorMessage MSGFILE_SCRIPT, NuvemaTown2_Text_KnowMomMetHer, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorWalkRoute 0, 6, 5, 0, 8, 1
    ActorCommandWait
    ActorCommandExec 0, NuvemaTown2_Movement_MomWelcomeHome_Npc0_1
    ActorCommandWait
    WorkSetConst EVENT_WORK_NUVEMA_TOWN_MOM_WELCOME_HOME, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NuvemaTown2_Npc_Mom:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_LOCAL_0A
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0161
    // "My, now how are your Pokémon?\nLet them rest here for a moment![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTown2_Text_NowHowPokemonLet, 0, 0
    MessageWindowCloseAll
    FadeEx 3, 0, 16, 2
    FadeExWait
    PokemonPartyRecoverAll
    MEPlay SEQ_ME_ASA
    MEWait
    FadeEx 3, 16, 0, 2
    FadeExWait
    WorkSetConst EVENT_WORK_LOCAL_0A, 1
    VMCall L_016D
    VMJump L_0167

L_0161:
    VMCall L_016D

L_0167:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_016D:
    Random 0x8010, 100
    VMStackPush 0x8010
    VMStackPushConst 19
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_0196
    // "Great! You and your Pokémon\nlook raring to go!"
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTown2_Text_GreatPokemonLookRaring, 0, 0
    VMJump L_021C

L_0196:
    VMStackPush 0x8010
    VMStackPushConst 39
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_01B9
    // "Pokémon work so hard to help you out![f000]븁\u0000\nBe sure to be kind to them, OK!"
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTown2_Text_PokemonWorkHardHelp, 0, 0
    VMJump L_021C

L_01B9:
    VMStackPush 0x8010
    VMStackPushConst 59
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_01DC
    // "No news is good news they say.[f000]븁\u0000\nBeing happy about something\nlike that is a little difficult though.[f000]븁\u0000\nBeing a parent is tough."
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTown2_Text_NoNewsGoodNews, 0, 0
    VMJump L_021C

L_01DC:
    VMStackPush 0x8010
    VMStackPushConst 79
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_01FF
    // "Maybe I should go on a journey\nto go find my child![f000]븁\u0000\nOh, but I would feel really bad\nif they stopped by while I was gone."
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTown2_Text_MaybeShouldGoJourney, 0, 0
    VMJump L_021C

L_01FF:
    VMStackPush 0x8010
    VMStackPushConst 99
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_021C
    // "I sure wish you two could meet!"
    ParentActorMessage MSGFILE_SCRIPT, NuvemaTown2_Text_SureWishTwoCould, 0, 0

L_021C:
    LastKeyWait
    MessageWindowCloseAll
    DebugPrint 0x8010
    VMReturn

NuvemaTown2_Event_RestAtHome:
    ActorsPauseAll
    ActorSetGPosition 0, 6, 0, 7, 1
    FadeInBlackQ_01A8
    FadeWait
    WordSetPlayerName 0
    // "                                                                        "
    ActorMessage MSGFILE_SCRIPT, NuvemaTown2_Text_Empty, 0, 0, 0
    FadeEx 3, 0, 16, 2
    FadeExWait
    ActorMessageClose
    MEPlay SEQ_ME_ASA
    MEWait
    PokemonPartyRecoverAll
    FadeEx 3, 16, 0, 2
    FadeExWait
    // "                                                                                                                                                                                                                     "
    ActorMessage MSGFILE_SCRIPT, NuvemaTown2_Text_Empty_2, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

NuvemaTown2_Movement_MomWelcomeHome_Npc0_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

NuvemaTown2_Movement_MomWelcomeHome_Npc0_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

NuvemaTown2_Movement_MomWelcomeHome_Npc0_3:
    Move MOVEMENT_DASH_UP_6F, 1
    MoveEnd
    Move MOVEMENT_STAY_IDLE_8F, 1
    MoveEnd
