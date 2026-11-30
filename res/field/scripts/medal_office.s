#include "asm/field_script.inc"
#include "text/script/medal_office.h"

    ScriptEntry MedalOffice_Init_FirstMedalCeremony
    ScriptEntry MedalOffice_Init_AllMedalsCeremony
    ScriptEntry MedalOffice_Npc_MedalBoxClerk
    ScriptEntry MedalOffice_Npc_JanitorHelp
    ScriptEntry MedalOffice_Npc_Gentleman
    ScriptEntry MedalOffice_Bg_WelcomeBoard
    ScriptEntry MedalOffice_Bg_ResultsGraph
    ScriptEntry MedalOffice_Bg_MedalWall
    ScriptEntry MedalOffice_Npc_Harlequin
    ScriptEntry MedalOffice_Npc_MedalLegend
    ScriptEntry MedalOffice_Init_PlaceNpcs
    ScriptEntriesEnd

MedalOffice_Init_PlaceNpcs:
    VMStackPush EVENT_WORK_MEDAL_OFFICE_CEREMONY_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_004D
    ActorSetGPosition 4, 7, 0, 13, 0

L_004D:
    VMHalt

MedalOffice_Init_FirstMedalCeremony:
    ActorsPauseAll
    FlagReset EVENT_FLAG_MEDAL_OFFICE_HIDE_MEDAL_LEGEND
    WordSetPlayerName 0
    ActorCommandExec 1, MedalOffice_Movement_FirstMedalCeremony_ClerkF_1
    VMSleep 12
    ActorCommandExec 0, MedalOffice_Movement_FirstMedalCeremony_Janitor
    ActorCommandExec 2, MedalOffice_Movement_FirstMedalCeremony_Janitor
    ActorCommandWait
    // "[f000]Ā\u0001\u0000,\ncome here![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_ComeHere, 1, 1, 0
    ActorMessageClose
    ActorCommandExec 255, MedalOffice_Movement_FirstMedalCeremony_Player_1
    ActorCommandWait
    SEPlay SEQ_SE_FLD_87
    SEWait
    ActorAdd 4
    WorkSetConst 0x8020, 0
    BMCreateHandleByGPosition 0x8020, 1, 7, 1
    BMHndAudioVisualAnimPlay 0x8020, 0
    BMHndAnimWait 0x8020
    ActorCommandExec 4, MedalOffice_Movement_FirstMedalCeremony_Npc4_1
    ActorCommandExec 255, MedalOffice_Movement_FirstMedalCeremony_Player_2
    ActorCommandWait
    BMHndAudioVisualAnimPlay 0x8020, 1
    BMHndAnimWait 0x8020
    BMReleaseHandle 0x8020
    // "Hello, [f000]Ā\u0001\u0000!\nWell, let's go straight to the ceremony![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_HelloWellLetsGo, 4, 1, 0
    ActorMessageClose
    ActorCommandExec 4, MedalOffice_Movement_FirstMedalCeremony_Npc4_2
    VMSleep 32
    ActorCommandExec 255, MedalOffice_Movement_FirstMedalCeremony_Player_3
    VMSleep 40
    ActorCommandExec 1, MedalOffice_Movement_FirstMedalCeremony_ClerkF_2
    VMSleep 48
    ActorCommandExec 0, MedalOffice_Movement_FirstMedalCeremony_ClerkF_2
    ActorCommandExec 2, MedalOffice_Movement_FirstMedalCeremony_ClerkF_2
    ActorCommandWait
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000,\nyou achieved great results[f000]븀\u0000\nin the Medal Rally...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_AchievedGreatResultsMedal, 4, 2, 0
    MultiMessage 6, 21, 3, 1
    VMSleep 10
    MultiMessage 7, 5, 5, 2
    VMSleep 10
    MultiMessage 8, 6, 1, 3
    VMSleep 30
    MessageWindowCloseNumber 1
    VMSleep 5
    MessageWindowCloseNumber 2
    VMSleep 5
    MessageWindowCloseNumber 3
    WordSetPlayerName 0
    WordSetMedalName 1, 1
    // "To honor your achievement...\nI will present you with[f000]븀\u0000\nthe [f000][ff00]\u0001\u0002[f000]ĵ\u0001\u0001[f000][ff00]\u0001\u0000 Medal![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_HonorAchievementWillPresent, 4, 2, 0
    MessageWindowCloseAll
    MEPlay SEQ_ME_MD_FAN03
    MedalGetFieldEffectID 1, EVENT_WORK_LOCAL_0F
    PlayFieldEffect EVENT_WORK_LOCAL_0F
    MEWait
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000 received\nthe [f000][ff00]\u0001\u0002[f000]ĵ\u0001\u0001[f000][ff00]\u0001\u0000 Medal![f000]븁\u0000"
    SystemMessage MedalOffice_Text_ReceivedMedal, 2
    SystemMessageClose
    WordSetPlayerName 0
    // "The Medal Rally is far from over![f000]븁\u0000\nKeep up the good work,\nand receive many more Medals![f000]븁\u0000\nSee you!"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_MedalRallyFarFrom, 4, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_MEDAL_OFFICE_CEREMONY_STATE, 3
    MedalAcknowledge 1, 1
    FlagSet EVENT_FLAG_MEDAL_OFFICE_HIDE_MEDAL_LEGEND
    WorkSetConst 0x8020, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MedalOffice_Init_AllMedalsCeremony:
    ActorsPauseAll
    FlagReset EVENT_FLAG_MEDAL_OFFICE_HIDE_MEDAL_LEGEND
    ActorCommandExec 1, MedalOffice_Movement_FirstMedalCeremony_ClerkF_1
    VMSleep 12
    ActorCommandExec 0, MedalOffice_Movement_FirstMedalCeremony_Janitor
    ActorCommandExec 2, MedalOffice_Movement_FirstMedalCeremony_Janitor
    ActorCommandWait
    WordSetPlayerName 0
    // "Eeeeeee!\n[f000]Ā\u0001\u0000![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_Eeeeeee, 1, 1, 0
    ActorMessageClose
    ActorCommandExec 255, MedalOffice_Movement_FirstMedalCeremony_Player_1
    ActorCommandWait
    SEPlay SEQ_SE_FLD_87
    SEWait
    ActorAdd 4
    WorkSetConst 0x8021, 0
    BMCreateHandleByGPosition 0x8021, 1, 7, 1
    BMHndAudioVisualAnimPlay 0x8021, 0
    BMHndAnimWait 0x8021
    ActorCommandExec 4, MedalOffice_Movement_FirstMedalCeremony_Npc4_1
    ActorCommandExec 255, MedalOffice_Movement_FirstMedalCeremony_Player_2
    ActorCommandWait
    BMHndAudioVisualAnimPlay 0x8021, 1
    BMHndAnimWait 0x8021
    BMReleaseHandle 0x8021
    // "Welcome, [f000]Ā\u0001\u0000![f000]븁\u0000\nAt last, the time has come...[f000]븁\u0000\nThe time when you will be\nat the top of all medalists![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_WelcomeLastTimeHas, 4, 1, 0
    ActorMessageClose
    ActorCommandExec 4, MedalOffice_Movement_FirstMedalCeremony_Npc4_2
    VMSleep 32
    ActorCommandExec 255, MedalOffice_Movement_FirstMedalCeremony_Player_3
    VMSleep 40
    ActorCommandExec 1, MedalOffice_Movement_FirstMedalCeremony_ClerkF_2
    VMSleep 48
    ActorCommandExec 0, MedalOffice_Movement_FirstMedalCeremony_ClerkF_2
    ActorCommandExec 2, MedalOffice_Movement_FirstMedalCeremony_ClerkF_2
    ActorCommandWait
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000,\nyou collected ALL of the Medals...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_CollectedAllMedals, 4, 2, 0
    MultiMessage 14, 6, 0, 1
    VMSleep 10
    MultiMessage 15, 8, 5, 2
    VMSleep 10
    MultiMessage 16, 11, 10, 3
    VMSleep 30
    MessageWindowCloseNumber 1
    VMSleep 5
    MessageWindowCloseNumber 2
    VMSleep 5
    MessageWindowCloseNumber 3
    WordSetPlayerName 0
    WordSetMedalName 1, 6
    // "...To honor your achievement,\nI will present you with[f000]븀\u0000\nthe [f000][ff00]\u0001\u0002[f000]ĵ\u0001\u0001[f000][ff00]\u0001\u0000 Medal![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_HonorAchievementWillPresent_2, 4, 2, 0
    MessageWindowCloseAll
    MEPlay SEQ_ME_MD_FAN04
    MedalGetFieldEffectID 6, EVENT_WORK_LOCAL_0F
    PlayFieldEffect EVENT_WORK_LOCAL_0F
    MEWait
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000 received\nthe [f000][ff00]\u0001\u0002[f000]ĵ\u0001\u0001[f000][ff00]\u0001\u0000 Medal![f000]븁\u0000"
    SystemMessage MedalOffice_Text_ReceivedMedal, 2
    SystemMessageClose
    MultiMessage 37, 9, 8, 1
    VMSleep 10
    MultiMessage 38, 3, 3, 2
    VMSleep 10
    MultiMessage 39, 12, 12, 3
    VMSleep 30
    MessageWindowCloseNumber 1
    MultiMessage 40, 14, 5, 4
    VMSleep 10
    MessageWindowCloseNumber 2
    MultiMessage 41, 3, 20, 5
    VMSleep 10
    MessageWindowCloseNumber 3
    MultiMessage 42, 16, 15, 6
    VMSleep 30
    MessageWindowCloseNumber 4
    VMSleep 5
    MessageWindowCloseNumber 5
    VMSleep 5
    MessageWindowCloseNumber 6
    WordSetPlayerName 0
    // "The legend of [f000]Ā\u0001\u0000,\nwho collected all the Medals, will be[f000]븀\u0000\npassed down forever![f000]븁\u0000\nYou're the Top Medalist!"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_LegendWhoCollectedAll, 4, 2, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_MEDAL_OFFICE_CEREMONY_STATE, 5
    MedalAcknowledge 6, 1
    WorkSetConst 0x8021, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

MedalOffice_Movement_FirstMedalCeremony_ClerkF_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

MedalOffice_Movement_FirstMedalCeremony_Player_1:
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

MedalOffice_Movement_FirstMedalCeremony_Npc4_1:
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

MedalOffice_Movement_FirstMedalCeremony_Npc4_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_DOWN_8F, 9
    Move MOVEMENT_WALK_RIGHT_8F, 3
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

MedalOffice_Movement_FirstMedalCeremony_Player_3:
    Move MOVEMENT_WALK_LEFT_8F, 3
    Move MOVEMENT_WALK_DOWN_8F, 6
    Move MOVEMENT_WALK_RIGHT_8F, 3
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

MedalOffice_Npc_MedalLegend:
    ActorsPauseAll
    WordSetPlayerName 0
    VMStackPush EVENT_WORK_MEDAL_OFFICE_CEREMONY_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_042E
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Medal Rally is far from over![f000]븁\u0000\nKeep up the good work,\nand receive many more Medals![f000]븁\u0000\nSee you!"
    ParentActorMessage MSGFILE_SCRIPT, MedalOffice_Text_MedalRallyFarFrom, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0442

L_042E:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The legend of [f000]Ā\u0001\u0000,\nwho collected all the Medals, will be[f000]븀\u0000\npassed down forever![f000]븁\u0000\nYou're the Top Medalist!"
    ParentActorMessage MSGFILE_SCRIPT, MedalOffice_Text_LegendWhoCollectedAll, 0, 0
    LastKeyWait
    ActorMessageClose

L_0442:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MedalOffice_Npc_MedalBoxClerk:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkSetConst 0x8022, 0
    MedalGetCount 7, 0x8022
    WordSetMedalRank 1, 0x8022
    WorkSetConst 0x8023, 0
    MedalGetCount 3, 0x8023
    WordSetNumber 0, 0x8023, 3
    WorkCmpConst 0x8022, 1
    VMJumpIf CMP_EQ, L_0485
    VMJump L_0497

L_0485:
    // "Will you show me your Medal Box?[f000]븁\u0000\n...[f000]븁\u0000\nThe number of Medals you've received:\n[f000]Ȃ\u0001\u0000![f000]븁\u0000\nYour medalist rank is\n[f000]Ķ\u0001\u0001 Rank![f000]븁\u0000\nGood job!\nBut there are many more Medals!"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_WillShowMedalBox, 1, 0, 0
    VMJump L_0512

L_0497:
    WorkCmpConst 0x8022, 2
    VMJumpIf CMP_EQ, L_04AA
    VMJump L_04BC

L_04AA:
    // "Will you show me your Medal Box?[f000]븁\u0000\n...[f000]븁\u0000\nThe number of Medals you've received:\n[f000]Ȃ\u0001\u0000![f000]븁\u0000\nYour medalist rank is\n[f000]Ķ\u0001\u0001 Rank![f000]븁\u0000\nWow, great!\nKeep up the good work!"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_WillShowMedalBox_2, 1, 0, 0
    VMJump L_0512

L_04BC:
    WorkCmpConst 0x8022, 3
    VMJumpIf CMP_EQ, L_04CF
    VMJump L_04E1

L_04CF:
    // "Will you show me your Medal Box?[f000]븁\u0000\n...[f000]븁\u0000\nThe number of Medals you've received:\n[f000]Ȃ\u0001\u0000![f000]븁\u0000\nYour medalist rank is\n[f000]Ķ\u0001\u0001 Rank![f000]븁\u0000\nNot many people reach this rank![f000]븁\u0000\nYou may be a genius\nat collecting Medals!"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_WillShowMedalBox_3, 1, 0, 0
    VMJump L_0512

L_04E1:
    WorkCmpConst 0x8022, 4
    VMJumpIf CMP_EQ, L_04F4
    VMJump L_0506

L_04F4:
    // "Will you show me your Medal Box?[f000]븁\u0000\n...[f000]븁\u0000\nThe number of Medals you've received:\n[f000]Ȃ\u0001\u0000![f000]븁\u0000\nYour medalist rank is\n[f000]Ķ\u0001\u0001 Rank![f000]븁\u0000\nI've never seen\n[f000]Ķ\u0001\u0001 Rank before.[f000]븁\u0000\nI've become a big fan!"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_WillShowMedalBox_4, 1, 0, 0
    VMJump L_0512

L_0506:
    // "Will you show me your Medal Box?[f000]븁\u0000\n...[f000]븁\u0000\nThe number of Medals you've received:\n[f000]Ȃ\u0001\u0000![f000]븁\u0000\nYour medalist rank is\n[f000]Ķ\u0001\u0001 Rank![f000]븁\u0000\nThe Medal Rally has just started!"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_WillShowMedalBox_5, 1, 0, 0

L_0512:
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8022, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MedalOffice_Npc_JanitorHelp:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0

L_053C:
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_065D
    // "Hi! Is there anything\nyou want to ask me?"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_HiThereAnythingWant, 0, 4, 0
    ListMenuAnchorTopRight 31, 1, 0, 1, 32804
    ListMenuAdd 23, 65535, 0
    ListMenuAdd 24, 65535, 1
    ListMenuAdd 25, 65535, 2
    ListMenuAdd 26, 65535, 3
    ListMenuAdd 27, 65535, 4
    ListMenuAdd 28, 65535, 5
    ListMenuShow
    WorkCmpConst 0x8024, 0
    VMJumpIf CMP_EQ, L_05A9
    VMJump L_05BB

L_05A9:
    // "The Medal Rally is a competition to\nevaluate various activities of Trainers.[f000]븁\u0000\nData and records are sent from Medal\nRally participants' Medal Boxes and then[f000]븀\u0000\nevaluated by staff at the Medal Office.[f000]븁\u0000\nThe details aren't important.\nJust enjoy your journey![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_MedalRallyCompetitionEvaluate, 0, 0, 0
    VMJump L_0657

L_05BB:
    WorkCmpConst 0x8024, 1
    VMJumpIf CMP_EQ, L_05CE
    VMJump L_05E0

L_05CE:
    // "Medals are gifts from the Medal Office\nfor rally participants.[f000]븁\u0000\nIf you meet the requirements to\nreceive Medals, you can get them[f000]븀\u0000\nfrom Mr. Medal at a Pokémon Center.[f000]븁\u0000\nFor your information, there are\nfive types of Medals:[f000]븀\u0000\norange Adventure Medals,[f000]븀\u0000\nblue Battle Medals,[f000]븀\u0000\npink Entertainment Medals,[f000]븀\u0000\npurple Challenge Medals,[f000]븀\u0000\nand yellow Special Medals.[f000]븁\u0000\nAlso, the more difficult the Medals are to\nearn, the more decorative they become.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_MedalsGiftsFromMedal, 0, 0, 0
    VMJump L_0657

L_05E0:
    WorkCmpConst 0x8024, 2
    VMJumpIf CMP_EQ, L_05F3
    VMJump L_0605

L_05F3:
    // "Hint Medals are gray Medals\nfor you to see hints to obtain Medals.[f000]븁\u0000\nWhen you receive proper Medals,\nMr. Medal will collect the Hint Medals[f000]븀\u0000\nthat achieved their purpose.[f000]븁\u0000\nEven if you wanted to keep\na lot of Hint Medals, they wouldn't fit[f000]븀\u0000\nin your Medal Box anyway.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_HintMedalsGrayMedals, 0, 0, 0
    VMJump L_0657

L_0605:
    WorkCmpConst 0x8024, 3
    VMJumpIf CMP_EQ, L_0618
    VMJump L_062A

L_0618:
    // "A Medal Box is a box-shaped device\nfor storing Medals.[f000]븁\u0000\nYou can check the number of Medals,\nnames of Medals,[f000]븀\u0000\ndescriptions of Medals,[f000]븀\u0000\ndates you received them, and so on.[f000]븁\u0000\nPress START to change the shape\nof the box so that you can see[f000]븀\u0000\na lot of Medals at once, or you can[f000]븀\u0000\nchange the order of Medals.[f000]븁\u0000\nFor your information, I'm the one who\ncreated the Medal Box![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_MedalBoxBoxShaped, 0, 0, 0
    VMJump L_0657

L_062A:
    WorkCmpConst 0x8024, 4
    VMJumpIf CMP_EQ, L_063D
    VMJump L_064F

L_063D:
    // "A Favorite Medal is a Medal\nthat is shown to the public[f000]븀\u0000\nin communication.[f000]븁\u0000\nYou can recommend or brag\nabout the Medal in the Tag Log[f000]븀\u0000\nor in the Union Room.[f000]븁\u0000\nTo register your Favorite Medal,\npress the A Button after choosing[f000]븀\u0000\na Medal in your Medal Box.[f000]븁\u0000\nPress the A Button again\nto cancel it.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, MedalOffice_Text_FavoriteMedalMedalShown, 0, 0, 0
    VMJump L_0657

L_064F:
    MessageWindowCloseAll
    WorkSetConst 0x8025, 1

L_0657:
    VMJump L_053C

L_065D:
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8024, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MedalOffice_Npc_Gentleman:
    ActorsPauseAll
    VMStackPush EVENT_WORK_MEDAL_OFFICE_CEREMONY_STATE
    VMStackPushConst 1
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_069E
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Actually, I've been secretly cheering\nfor you.[f000]븁\u0000\nOf course, as a staff member at the\nMedal Office,[f000]븀\u0000\nI will judge fairly, though."
    ParentActorMessage MSGFILE_SCRIPT, MedalOffice_Text_ActuallyIveBeenSecretly, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_06F2

L_069E:
    VMStackPush EVENT_WORK_MEDAL_OFFICE_CEREMONY_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06CB
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Actually, I believed that you would be\nable to reach the goal.[f000]븁\u0000\nI was right![f000]븁\u0000\nI'll keep cheering for you.\nGood luck!"
    ParentActorMessage MSGFILE_SCRIPT, MedalOffice_Text_ActuallyBelievedWouldAble_2, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_06F2

L_06CB:
    VMStackPush EVENT_WORK_MEDAL_OFFICE_CEREMONY_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06F2
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Actually, I believed that you would be\nable to collect all the Medals.[f000]븁\u0000\nYou lived up to my expectation!\nYou're really great![f000]븁\u0000\nI'm very moved.\nThank you!"
    ParentActorMessage MSGFILE_SCRIPT, MedalOffice_Text_ActuallyBelievedWouldAble, 0, 0
    LastKeyWait
    ActorMessageClose

L_06F2:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MedalOffice_Bg_WelcomeBoard:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Welcome to the Medal Office."
    InfoMessage MedalOffice_Text_WelcomeMedalOffice, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MedalOffice_Bg_ResultsGraph:
    ActorsPauseAll
    WordSetPlayerName 0
    WorkSetConst 0x8026, 0
    MedalGetCount 3, 0x8026
    WordSetNumber 1, 0x8026, 3
    WorkSetConst 0x8027, 0
    MedalGetCount 7, 0x8027
    WordSetMedalRank 2, 0x8027
    SEPlay SEQ_SE_MESSAGE
    // "It's a graph showing the results\nof the Medal Rally.[f000]븁\u0000\n...[f000]븁\u0000\n[f000]Ā\u0001\u0000\nMedals received: [f000]Ȃ\u0001\u0001.[f000]븀\u0000\n[f000]Ķ\u0001\u0002 Rank[f000]븁\u0000\n..."
    InfoMessage MedalOffice_Text_ItsGraphShowingResults, 2
    LastKeyWait
    InfoMessageClose
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8026, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MedalOffice_Bg_MedalWall:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Many types of Medals\nare on the wall."
    InfoMessage MedalOffice_Text_ManyTypesMedalsWall, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

MedalOffice_Npc_Harlequin:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_CASTELIA_CITY_WELCOME_STATE
    VMStackPushConst 6
    VMStackCmp CMP_NE
    VMStackPushFlag EVENT_FLAG_FOUND_HARLEQUIN_MEDAL_OFFICE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_07B7
    SEPlay SEQ_SE_FLD_41
    // "I'm from the Castelia Harlequin Hunt![f000]븁\u0000\nYou found the Medal Office.\nAll riiight!"
    ParentActorMessage MSGFILE_SCRIPT, MedalOffice_Text_ImFromCasteliaHarlequin, 0, 0
    FlagSet EVENT_FLAG_FOUND_HARLEQUIN_MEDAL_OFFICE
    WorkAdd EVENT_WORK_CASTELIA_CITY_WELCOME_STATE, 1
    SEWait
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_07C5

L_07B7:
    // "You hunted for the Harlequin in the Medal\nOffice, too! Collect more Medals!"
    ParentActorMessage MSGFILE_SCRIPT, MedalOffice_Text_HuntedHarlequinMedalOffice, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_07C5:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

MedalOffice_Movement_FirstMedalCeremony_Janitor:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

MedalOffice_Movement_FirstMedalCeremony_Player_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

MedalOffice_Movement_FirstMedalCeremony_ClerkF_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
