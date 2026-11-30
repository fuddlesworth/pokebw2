#include "asm/field_script.inc"
#include "text/script/village_bridge.h"

    ScriptEntry VillageBridge_Sign_Bridge
    ScriptEntry VillageBridge_Sign_Bridge_2
    ScriptEntry VillageBridge_Sign_Restaurant
    ScriptEntry VillageBridge_Npc_Derleth
    ScriptEntry VillageBridge_Npc_Aickman
    ScriptEntry VillageBridge_Npc_Russo
    ScriptEntry VillageBridge_Npc_Koontz
    ScriptEntry VillageBridge_Npc_Stonewall
    ScriptEntry VillageBridge_Trigger_StonewallBattle
    ScriptEntry VillageBridge_Npc_Man
    ScriptEntry VillageBridge_Npc_Artist
    ScriptEntry VillageBridge_Npc_Backpacker
    ScriptEntry VillageBridge_Npc_ThirstyRunner
    ScriptEntry VillageBridge_Init_Position
    ScriptEntry VillageBridge_Npc_Lass
    ScriptEntry VillageBridge_Npc_Gentleman
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0

VillageBridge_Init_Position:
    VMStackPush EVENT_WORK_VILLAGE_BRIDGE_STONEWALL_BATTLE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0083
    ActorSetRailPosition 8, 8, 2, 12

L_0083:
    VMHalt

VillageBridge_Sign_Bridge:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Village Bridge"
    MessagePlaceSign VillageBridge_Text_VillageBridge, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge_Sign_Bridge_2:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Village Bridge"
    MessagePlaceSign VillageBridge_Text_VillageBridge, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge_Sign_Restaurant:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Village Bridge Restaurant\nVillage Sandwiches are our specialty!"
    MessagePlaceSign VillageBridge_Text_VillageBridgeRestaurantVillage, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge_Npc_Derleth:
    ActorsPauseAll
    InteractiveSoundSwitchQuery 0x8010, 1
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_013D
    VMStackPush EVENT_WORK_LOCAL_0A
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_011F
    InteractiveSoundSwitchEnable 1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Derleth: Fweet fweet...\nFweeeeeet fweet fweet..."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_DerlethFweetFweetFweeeeeet, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0137

L_011F:
    InteractiveSoundSwitchEnable 1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Derleth: Fwee... Fwee...\nFffweeet fweet..."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_DerlethFweeFweeFffweeet, 0, 0
    LastKeyWait
    ActorMessageClose

L_0137:
    VMJump L_018C

L_013D:
    VMStackPush EVENT_WORK_LOCAL_0A
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0174
    InteractiveSoundSwitchDisable 1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Derleth: What is piercing my mind is\na sad sound.[f000]븁\u0000\nWhat is piercing my heart is\na cold night wind."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_DerlethWhatPiercingMind, 0, 0
    LastKeyWait
    ActorMessageClose
    WorkSetConst EVENT_WORK_LOCAL_0A, 1
    VMJump L_018C

L_0174:
    InteractiveSoundSwitchDisable 1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Derleth: The only things that come out\nof my mouth are my whistle tunes and[f000]븀\u0000\ncomplaints about my life.[f000]븁\u0000\nThis bridge is a meeting place for people\nlike me who like to complain."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_DerlethOnlyThingsCome, 0, 0
    LastKeyWait
    ActorMessageClose

L_018C:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge_Npc_Aickman:
    ActorsPauseAll
    InteractiveSoundSwitchQuery 0x8010, 3
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01FC
    VMStackPush EVENT_WORK_LOCAL_0B
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01DE
    InteractiveSoundSwitchEnable 3
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Aickman: How about this? This sound!\nDoesn't it get to your heart? Your mind?"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_AickmanHowAboutSound, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_01F6

L_01DE:
    InteractiveSoundSwitchEnable 3
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Aickman: This is my best friend, my pal.\nIt knows all my sorrow, all my tears."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_AickmanBestFriendPal, 0, 0
    LastKeyWait
    ActorMessageClose

L_01F6:
    VMJump L_024B

L_01FC:
    VMStackPush EVENT_WORK_LOCAL_0B
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0233
    InteractiveSoundSwitchDisable 3
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Aickman: I know my sound doesn't fit\nthis city, this town.[f000]븁\u0000\nBut I... I cannot change\nmy life, my style."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_AickmanKnowSoundDoesnt, 0, 0
    LastKeyWait
    ActorMessageClose
    WorkSetConst EVENT_WORK_LOCAL_0B, 1
    VMJump L_024B

L_0233:
    InteractiveSoundSwitchDisable 3
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Aickman: Y-you have great sparkles...\nSparkles in your eyes.[f000]븁\u0000\nPlease make our hopes, our dreams,\ncome true for us.[f000]븁\u0000\nGo grab the glory--go take on the world!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_AickmanYHaveGreat, 0, 0
    LastKeyWait
    ActorMessageClose

L_024B:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge_Npc_Russo:
    ActorsPauseAll
    InteractiveSoundSwitchQuery 0x8010, 2
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02BB
    VMStackPush EVENT_WORK_LOCAL_0C
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_029D
    InteractiveSoundSwitchEnable 2
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Russo: La la la la la..."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_RussoLaLaLa, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_02B5

L_029D:
    InteractiveSoundSwitchEnable 2
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Russo: Testing...\nCheck one, check two, check, check, yup."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_RussoTestingCheckOne, 0, 0
    LastKeyWait
    ActorMessageClose

L_02B5:
    VMJump L_030A

L_02BB:
    VMStackPush EVENT_WORK_LOCAL_0C
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02F2
    InteractiveSoundSwitchDisable 2
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Russo: Ahem, ahem!\nNow, something's not quite right.[f000]븁\u0000\nThis here microphone's all screwy.\nI can sing real good, promise!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_RussoAhemAhemNow, 0, 0
    LastKeyWait
    ActorMessageClose
    WorkSetConst EVENT_WORK_LOCAL_0C, 1
    VMJump L_030A

L_02F2:
    InteractiveSoundSwitchDisable 2
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Russo: Now, you're the first person in an\nawful long time who's hung around to[f000]븀\u0000\nlisten and hear what I was singin' about.[f000]븁\u0000\nMuch obliged!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_RussoNowYoureFirst, 0, 0
    LastKeyWait
    ActorMessageClose

L_030A:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge_Npc_Koontz:
    ActorsPauseAll
    InteractiveSoundSwitchQuery 0x8010, 4
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_037A
    VMStackPush EVENT_WORK_LOCAL_0D
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_035C
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Koontz: Singing gives life to my spirit.\nWill you listen to the voice of my spirit?"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_KoontzSingingGivesLife, 0, 0
    LastKeyWait
    ActorMessageClose
    InteractiveSoundSwitchEnable 4
    VMJump L_0374

L_035C:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Koontz: Oh, you want to listen to my song\nafter all! Yes!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_KoontzOhWantListen, 0, 0
    LastKeyWait
    ActorMessageClose
    InteractiveSoundSwitchEnable 4

L_0374:
    VMJump L_03C9

L_037A:
    VMStackPush EVENT_WORK_LOCAL_0D
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03B1
    InteractiveSoundSwitchDisable 4
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Koontz: Huh? Are you leaving already?\nI am always here."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_KoontzHuhLeavingAlready, 0, 0
    LastKeyWait
    ActorMessageClose
    WorkSetConst EVENT_WORK_LOCAL_0D, 1
    VMJump L_03C9

L_03B1:
    InteractiveSoundSwitchDisable 4
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Koontz: My song...\nDon't you like it?"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_KoontzSongDontLike, 0, 0
    LastKeyWait
    ActorMessageClose

L_03C9:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge_Npc_Stonewall:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I've steadily extended my win streak\nfor two years... And now it's over...[f000]븁\u0000\nBut I have a strong will.\nI declare that I'll try again[f000]븀\u0000\nto have a 1,000-win streak![f000]븁\u0000\nI won't battle you next time, though.\nYou'll just break my streak."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_IveSteadilyExtendedWin, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_03EB:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_040A
    CallTrainerBattleEnd
    VMJump L_040C

L_040A:
    CallTrainerLose

L_040C:
    VMReturn

VillageBridge_Trigger_StonewallBattle:
    ActorsPauseAll
    PlayerGetDirection 0x8010
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0427
    VMJump L_0435

L_0427:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_1
    VMJump L_0456

L_0435:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_0448
    VMJump L_0456

L_0448:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_2
    VMJump L_0456

L_0456:
    ActorCommandWait
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_3
    ActorCommandWait
    PlayerGetRailPosition 0x8023, 0x8024, 0x8025
    WorkCmpConst 0x8025, 5
    VMJumpIf CMP_EQ, L_047D
    VMJump L_048B

L_047D:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_4
    VMJump L_056A

L_048B:
    WorkCmpConst 0x8025, 6
    VMJumpIf CMP_EQ, L_049E
    VMJump L_04AC

L_049E:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_5
    VMJump L_056A

L_04AC:
    WorkCmpConst 0x8025, 7
    VMJumpIf CMP_EQ, L_04BF
    VMJump L_04CD

L_04BF:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_6
    VMJump L_056A

L_04CD:
    WorkCmpConst 0x8025, 8
    VMJumpIf CMP_EQ, L_04E0
    VMJump L_04E6

L_04E0:
    VMJump L_056A

L_04E6:
    WorkCmpConst 0x8025, 9
    VMJumpIf CMP_EQ, L_04F9
    VMJump L_0507

L_04F9:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_7
    VMJump L_056A

L_0507:
    WorkCmpConst 0x8025, 10
    VMJumpIf CMP_EQ, L_051A
    VMJump L_0528

L_051A:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_8
    VMJump L_056A

L_0528:
    WorkCmpConst 0x8025, 11
    VMJumpIf CMP_EQ, L_053B
    VMJump L_0549

L_053B:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_9
    VMJump L_056A

L_0549:
    WorkCmpConst 0x8025, 12
    VMJumpIf CMP_EQ, L_055C
    VMJump L_056A

L_055C:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_10
    VMJump L_056A

L_056A:
    ActorCommandWait
    PlayerGetDirection 0x8010
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0583
    VMJump L_0591

L_0583:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_11
    VMJump L_05B2

L_0591:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_05A4
    VMJump L_05B2

L_05A4:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_12
    VMJump L_05B2

L_05B2:
    ActorCommandWait
    // "Wait! Waaait![f000]븁\u0000\nI've been waiting for this day!\nYou're the 1,000th opponent![f000]븁\u0000\nI've got a 999-win streak.\nBe my battle opponent!"
    ActorMessage MSGFILE_SCRIPT, VillageBridge_Text_WaitWaaaitIveBeen, 8, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0719
    // "Gwa ha ha!\nEven though you're just a fledgling,[f000]븀\u0000\nyou'll still be my 1,000th win in a row![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, VillageBridge_Text_GwaHaHaEven, 8, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_GENTLEMAN_STONEWALL, 0, 0
    VMCall L_03EB
    WorkSetConst EVENT_WORK_VILLAGE_BRIDGE_STONEWALL_BATTLE_STATE, 1
    // "I've steadily extended my win streak\nfor two years... And now it's over...[f000]븁\u0000\nBut I have a strong will.\nI declare that I'll try again[f000]븀\u0000\nto have a 1,000-win streak![f000]븁\u0000\nI won't battle you next time, though.\nYou'll just break my streak."
    ActorMessage MSGFILE_SCRIPT, VillageBridge_Text_IveSteadilyExtendedWin, 8, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    PlayerGetRailPosition 0x8023, 0x8024, 0x8025
    WorkCmpConst 0x8025, 5
    VMJumpIf CMP_EQ, L_0624
    VMJump L_0632

L_0624:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_13
    VMJump L_0711

L_0632:
    WorkCmpConst 0x8025, 6
    VMJumpIf CMP_EQ, L_0645
    VMJump L_0653

L_0645:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_14
    VMJump L_0711

L_0653:
    WorkCmpConst 0x8025, 7
    VMJumpIf CMP_EQ, L_0666
    VMJump L_0674

L_0666:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_15
    VMJump L_0711

L_0674:
    WorkCmpConst 0x8025, 8
    VMJumpIf CMP_EQ, L_0687
    VMJump L_0695

L_0687:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_16
    VMJump L_0711

L_0695:
    WorkCmpConst 0x8025, 9
    VMJumpIf CMP_EQ, L_06A8
    VMJump L_06B6

L_06A8:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_17
    VMJump L_0711

L_06B6:
    WorkCmpConst 0x8025, 10
    VMJumpIf CMP_EQ, L_06C9
    VMJump L_06D7

L_06C9:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_18
    VMJump L_0711

L_06D7:
    WorkCmpConst 0x8025, 11
    VMJumpIf CMP_EQ, L_06EA
    VMJump L_06F8

L_06EA:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_19
    VMJump L_0711

L_06F8:
    WorkCmpConst 0x8025, 12
    VMJumpIf CMP_EQ, L_070B
    VMJump L_0711

L_070B:
    VMJump L_0711

L_0711:
    ActorCommandWait
    VMJump L_0913

L_0719:
    // "I understand. I've got a 999-win streak!\nIt's natural to be intimidated.[f000]븁\u0000\nBut I can't let you go further\nunless you battle me![f000]븁\u0000\nAnd there's definitely no way around me.\nNope. You shouldn't use Surf[f000]븀\u0000\nto cross the river, for example."
    ActorMessage MSGFILE_SCRIPT, VillageBridge_Text_UnderstandIveGot999, 8, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    PlayerGetDirection 0x8010
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0740
    VMJump L_0756

L_0740:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_20
    ActorCommandExec 255, VillageBridge_Movement_StonewallBattle_Gentleman_20
    VMJump L_077F

L_0756:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_0769
    VMJump L_077F

L_0769:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_21
    ActorCommandExec 255, VillageBridge_Movement_StonewallBattle_Gentleman_21
    VMJump L_077F

L_077F:
    ActorCommandWait
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0794
    VMJump L_07A2

L_0794:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_22
    VMJump L_07C3

L_07A2:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_07B5
    VMJump L_07C3

L_07B5:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_23
    VMJump L_07C3

L_07C3:
    ActorCommandWait
    PlayerGetRailPosition 0x8023, 0x8024, 0x8025
    WorkCmpConst 0x8025, 5
    VMJumpIf CMP_EQ, L_07E0
    VMJump L_07EE

L_07E0:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_24
    VMJump L_08CD

L_07EE:
    WorkCmpConst 0x8025, 6
    VMJumpIf CMP_EQ, L_0801
    VMJump L_080F

L_0801:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_25
    VMJump L_08CD

L_080F:
    WorkCmpConst 0x8025, 7
    VMJumpIf CMP_EQ, L_0822
    VMJump L_0830

L_0822:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_26
    VMJump L_08CD

L_0830:
    WorkCmpConst 0x8025, 8
    VMJumpIf CMP_EQ, L_0843
    VMJump L_0849

L_0843:
    VMJump L_08CD

L_0849:
    WorkCmpConst 0x8025, 9
    VMJumpIf CMP_EQ, L_085C
    VMJump L_086A

L_085C:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_27
    VMJump L_08CD

L_086A:
    WorkCmpConst 0x8025, 10
    VMJumpIf CMP_EQ, L_087D
    VMJump L_088B

L_087D:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_28
    VMJump L_08CD

L_088B:
    WorkCmpConst 0x8025, 11
    VMJumpIf CMP_EQ, L_089E
    VMJump L_08AC

L_089E:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_29
    VMJump L_08CD

L_08AC:
    WorkCmpConst 0x8025, 12
    VMJumpIf CMP_EQ, L_08BF
    VMJump L_08CD

L_08BF:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_30
    VMJump L_08CD

L_08CD:
    ActorCommandWait
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_08E2
    VMJump L_08F0

L_08E2:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_31
    VMJump L_0911

L_08F0:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_0903
    VMJump L_0911

L_0903:
    ActorCommandExec 8, VillageBridge_Movement_StonewallBattle_Gentleman_32
    VMJump L_0911

L_0911:
    ActorCommandWait

L_0913:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge_Npc_Man:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My favorite thing nowadays\nis to compete in the PWT!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_FavoriteThingNowadaysCompete, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge_Npc_Artist:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Practice as if it were a real game! Play\nin a real game as if it were a practice!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_PracticeIfWereReal, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge_Npc_Backpacker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'll cross all the bridges\nin the Unova region![f000]븁\u0000\nEven the Marine Tube from Undella Town!\nHmm! I am so looking forward to it!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_IllCrossAllBridges, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge_Npc_Gentleman:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I tried to ask for directions, but\nit turned out I was talking to a[f000]븀\u0000\nPokémon Trainer![f000]븁\u0000\nYou need to be careful, too."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_TriedAskDirectionsBut, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

VillageBridge_Npc_ThirstyRunner:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_THIRSTY_NPC_FRESH_WATER_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0A87
    // "[f000]븉\u0001\u0002Oh... Oh...\nSo...thirsty...[f000]븁\u0000\nI met you on\nthe Tubeline Bridge...[f000]븁\u0000\nG-g-give me...\nFresh Water...?[f000]븉\u0001\u0000"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_OhOhThirstyMet, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0A73
    ItemSub ITEM_FRESH_WATER, 1, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0A5F
    MessageWindowCloseAll
    SEPlay SEQ_SE_ARDEMO_01
    SEWait
    // "Refreshed!![f000]븁\u0000\nI'm 100% rehydrated!\nI feel better now! Thank you![f000]븁\u0000\nI'll dash to the next bridge!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_RefreshedIm100Rehydrated, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8028, 0
    PlayerGetRailPosition 0x8026, 0x8027, 0x8028
    VMStackPush 0x8027
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0A31
    ActorCommandExec 18, VillageBridge_Movement_ThirstyRunner_BackersM_1
    VMJump L_0A39

L_0A31:
    ActorCommandExec 18, VillageBridge_Movement_ThirstyRunner_BackersM_2

L_0A39:
    VMSleep 20
    ActorCommandExec 255, VillageBridge_Movement_ThirstyRunner_Player
    ActorCommandWait
    ActorDelete 18
    WorkSetConst EVENT_WORK_THIRSTY_NPC_FRESH_WATER_STATE, 4
    FlagSet EVENT_FLAG_VILLAGE_BRIDGE_HIDE_THIRSTY_RUNNER
    FlagReset EVENT_FLAG_MARVELOUS_BRIDGE_HIDE_THIRSTY_RUNNER
    VMJump L_0A6D

L_0A5F:
    // "[f000]븉\u0001\u0002But... You don't have Fresh Water...\nI appreciate the thought, though...[f000]븉\u0001\u0000"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_ButDontHaveFresh, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0A6D:
    VMJump L_0A81

L_0A73:
    // "[f000]븉\u0001\u0002Thank...[f000]븁\u0000\nWhat?\nOh...[f000]븁\u0000\nWithout Fresh Water...\nI can't run on bridges anymore.[f000]븉\u0001\u0000"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_ThankWhatOhWithout, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0A81:
    VMJump L_0AA8

L_0A87:
    VMStackPush EVENT_WORK_THIRSTY_NPC_FRESH_WATER_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0AA8
    // "Refreshed!![f000]븁\u0000\nI'm 100% rehydrated!\nI feel better now! Thank you![f000]븁\u0000\nI'll dash to the next bridge!"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_RefreshedIm100Rehydrated, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0AA8:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

VillageBridge_Movement_ThirstyRunner_BackersM_1:
    Move MOVEMENT_STAY_WALK_UP_4F, 4
    Move MOVEMENT_WALK_UP_4F, 1
    Move MOVEMENT_WALK_RIGHT_4F, 13
    MoveEnd

VillageBridge_Movement_ThirstyRunner_BackersM_2:
    Move MOVEMENT_STAY_WALK_RIGHT_4F, 4
    Move MOVEMENT_WALK_RIGHT_4F, 13
    MoveEnd

VillageBridge_Movement_ThirstyRunner_Player:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_4:
    Move MOVEMENT_STAY_WALK_UP_4F, 2
    Move MOVEMENT_WALK_UP_4F, 3
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_5:
    Move MOVEMENT_STAY_WALK_UP_4F, 2
    Move MOVEMENT_WALK_UP_4F, 2
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_6:
    Move MOVEMENT_STAY_WALK_UP_4F, 2
    Move MOVEMENT_WALK_UP_4F, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_7:
    Move MOVEMENT_STAY_WALK_DOWN_4F, 2
    Move MOVEMENT_WALK_DOWN_4F, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_8:
    Move MOVEMENT_STAY_WALK_DOWN_4F, 2
    Move MOVEMENT_WALK_DOWN_4F, 2
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_9:
    Move MOVEMENT_STAY_WALK_DOWN_4F, 2
    Move MOVEMENT_WALK_DOWN_4F, 3
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_10:
    Move MOVEMENT_STAY_WALK_DOWN_4F, 2
    Move MOVEMENT_WALK_DOWN_4F, 4
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_24:
    Move MOVEMENT_WALK_DOWN_4F, 3
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_25:
    Move MOVEMENT_WALK_DOWN_4F, 2
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_26:
    Move MOVEMENT_WALK_DOWN_4F, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_27:
    Move MOVEMENT_WALK_UP_4F, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_28:
    Move MOVEMENT_WALK_UP_4F, 2
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_29:
    Move MOVEMENT_WALK_UP_4F, 3
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_30:
    Move MOVEMENT_WALK_UP_4F, 4
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_13:
    Move MOVEMENT_WALK_DOWN_8F, 7
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_14:
    Move MOVEMENT_WALK_DOWN_8F, 6
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_15:
    Move MOVEMENT_WALK_DOWN_8F, 5
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_16:
    Move MOVEMENT_WALK_DOWN_8F, 4
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_17:
    Move MOVEMENT_WALK_DOWN_8F, 3
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_18:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_19:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_20:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_21:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_11:
    Move MOVEMENT_WALK_RIGHT_4F, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_12:
    Move MOVEMENT_WALK_LEFT_4F, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_23:
    Move MOVEMENT_WALK_RIGHT_4F, 2
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_22:
    Move MOVEMENT_WALK_LEFT_4F, 2
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_2:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_1:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd
    VMStackDiv
    VMHalt
    PokemonPartyGetSpecies 0, 14
    VMHalt
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_WALK_LEFT_16F, 1
    MoveEnd
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WAIT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_32:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_31:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_16F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

VillageBridge_Movement_StonewallBattle_Gentleman_3:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
    Move MOVEMENT_DASH_UP_6F, 1
    MoveEnd
    Move MOVEMENT_STAY_IDLE_8F, 1
    MoveEnd

VillageBridge_Npc_Lass:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_VILLAGE_BRIDGE_TALKED_TO_LASS
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0CD7
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Keep somebody's secret.\nOtherwise, your secret will be out."
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_KeepSomebodysSecretOtherwise, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0D68

L_0CD7:
    VMStackPushFlag EVENT_FLAG_VILLAGE_BRIDGE_9_SEEN_CUTSCENE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0D54
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    VMStackPush 0x8005
    VMStackPush 0x8006
    WorkSet 0x8000, 158
    WorkSet 0x8001, 5
    WorkSet 0x8002, 468
    WorkSet 0x8003, 29
    WorkSet 0x8004, 30
    WorkSet 0x8005, 30
    RTGetTextFile 0x8006
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpaceFlag)
    VMStackPop 0x8006
    VMStackPop 0x8005
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_0D68

L_0D54:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I hear a sound from somewhere.\nSometimes it sounds sad.[f000]븀\u0000\nSometimes it sounds a little goofy...[f000]븀\u0000\nDo you think it could be a ghost?"
    ParentActorMessage MSGFILE_SCRIPT, VillageBridge_Text_HearSoundFromSomewhere, 0, 0
    LastKeyWait
    ActorMessageClose

L_0D68:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
