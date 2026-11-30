#include "asm/field_script.inc"
#include "text/script/opelucid_city_5.h"

    ScriptEntry OpelucidCity5_Npc_MimicGame
    ScriptEntry OpelucidCity5_Npc_MimicGameSecond
    ScriptEntry OpelucidCity5_Npc_MimicTwinsA
    ScriptEntry OpelucidCity5_Npc_MimicTwinsB
    ScriptEntry OpelucidCity5_Npc_Breeder
    ScriptEntry OpelucidCity5_Npc_PokemonCry
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8028, 0
    WorkSetConst 0x8029, 0
    WorkSetConst 0x802a, 0
    WorkSetConst 0x802b, 0
    WorkSetConst 0x802c, 0
    WorkSetConst 0x802d, 0
    WorkSetConst 0x802e, 0
    WorkSetConst 0x802f, 0

OpelucidCity5_Npc_MimicGame:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00FE
    // "Mimicking somebody is fun, isn't it?[f000]븁\u0000\nDo you want to find the one who\nmimics me among my friends?"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_MimickingSomebodyFunIsnt, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00E0
    // "OK! Here goes!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_OkHereGoes, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, OpelucidCity5_Movement_MimicGame_Npc0
    ActorCommandWait
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    VMCall L_011C
    VMJump L_00F8

L_00E0:
    // "I see..."
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_See, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    ActorCommandExec 0, OpelucidCity5_Movement_MimicGame_Npc0
    ActorCommandWait

L_00F8:
    VMJump L_0116

L_00FE:
    // "Who mimicked me?\nSpeak to that person."
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_WhoMimickedSpeakPerson, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    ActorCommandExec 0, OpelucidCity5_Movement_MimicGame_Npc0
    ActorCommandWait

L_0116:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_011C:
    PlayerGetGPosition 0x8025, 0x8026
    WorkSetConst 0x8028, 13
    WorkSetConst 0x802a, 14
    WorkSetConst 0x802c, 6
    WorkSetConst 0x802e, 19
    WorkSetConst 0x8029, 6
    WorkSetConst 0x802b, 15
    WorkSetConst 0x802d, 10
    WorkSetConst 0x802f, 10
    EvCameraInit
    EvCameraUnbind
    VMStackPush 0x8026
    VMStackPushConst 10
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0187
    EvCameraMoveTo 9688, 0, 0xed000, 0x9b000, 0, 0xa3000, 40
    VMJump L_019F

L_0187:
    EvCameraMoveTo 9688, 0, 0xed000, 0x9b000, 0, 0xa3000, 16

L_019F:
    EvCameraWait
    Random EVENT_WORK_LOCAL_01, 4
    WorkSetConst 0x8020, 3
    WorkAdd 0x8020, EVENT_WORK_LOCAL_01
    MultiMessage 0x8020, 0x8028, 0x8029, 1
    VMSleep 32
    MessageWindowCloseNumber 1
    VMSleep 16
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01EE
    WorkSetConst 0x8021, 12
    WorkSetConst 0x8022, 13
    VMJump L_0257

L_01EE:
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0213
    WorkSetConst 0x8021, 14
    WorkSetConst 0x8022, 15
    VMJump L_0257

L_0213:
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0238
    WorkSetConst 0x8021, 16
    WorkSetConst 0x8022, 17
    VMJump L_0257

L_0238:
    VMStackPush EVENT_WORK_LOCAL_01
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0257
    WorkSetConst 0x8021, 18
    WorkSetConst 0x8022, 19

L_0257:
    Random EVENT_WORK_LOCAL_02, 3
    VMStackPush EVENT_WORK_LOCAL_02
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_029A
    MultiMessage 0x8020, 0x802c, 0x802d, 2
    MultiMessage 0x8021, 0x802a, 0x802b, 3
    MultiMessage 0x8022, 0x802e, 0x802f, 4
    WorkSetConst EVENT_WORK_LOCAL_03, 0
    VMJump L_030E

L_029A:
    VMStackPush EVENT_WORK_LOCAL_02
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02D7
    MultiMessage 0x8021, 0x802c, 0x802d, 2
    MultiMessage 0x8020, 0x802a, 0x802b, 3
    MultiMessage 0x8022, 0x802e, 0x802f, 4
    WorkSetConst EVENT_WORK_LOCAL_03, 1
    VMJump L_030E

L_02D7:
    VMStackPush EVENT_WORK_LOCAL_02
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_030E
    MultiMessage 0x8021, 0x802c, 0x802d, 2
    MultiMessage 0x8022, 0x802a, 0x802b, 3
    MultiMessage 0x8020, 0x802e, 0x802f, 4
    WorkSetConst EVENT_WORK_LOCAL_03, 2

L_030E:
    VMSleep 32
    MessageWindowCloseNumber 2
    MessageWindowCloseNumber 3
    MessageWindowCloseNumber 4
    VMSleep 16
    VMStackPush 0x8026
    VMStackPushConst 10
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_033F
    EvCameraMoveToDefault 40
    VMJump L_0343

L_033F:
    EvCameraMoveToDefault 16

L_0343:
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    VMReturn

OpelucidCity5_Npc_MimicGameSecond:
    ActorsPauseAll
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_039B
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm not a mimicker.\nBut mimicking is fun."
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_ImNotMimickerBut, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    PlayerGetDirection 0x8024
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0395
    ActorCommandExec 2, OpelucidCity5_Movement_MimicGameSecond_Npc2
    ActorCommandWait

L_0395:
    VMJump L_046B

L_039B:
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_046B
    SEPlay SEQ_SE_MESSAGE
    // "Did that friend mimic me?"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_DidFriendMimic, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_045B
    VMStackPush EVENT_WORK_LOCAL_03
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03FA
    // "Correct![f000]븁\u0000\nTrainer, you're great!\nDo you want to try again?"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_CorrectTrainerYoureGreat, 0, 0, 0
    VMJump L_0406

L_03FA:
    // "Hmmm... Too bad.\nDo you want to try again?"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_HmmmTooBadWant, 0, 0, 0

L_0406:
    WorkSetConst EVENT_WORK_LOCAL_00, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0445
    // "OK! Here goes!"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_OkHereGoes, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    VMCall L_011C
    VMJump L_0455

L_0445:
    // "I see..."
    ActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_See, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0455:
    VMJump L_046B

L_045B:
    // "Which of my friends\nmimicked me?"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_WhichFriendsMimicked, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_046B:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity5_Npc_MimicTwinsA:
    ActorsPauseAll
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04C1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I want to cherish my originality."
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_WantCherishOriginality, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    PlayerGetDirection 0x8024
    VMStackPush 0x8024
    VMStackPushConst 2
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_04BB
    ActorCommandExec 3, OpelucidCity5_Movement_MimicTwinsA_Twins
    ActorCommandWait

L_04BB:
    VMJump L_0591

L_04C1:
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0591
    SEPlay SEQ_SE_MESSAGE
    // "Did that friend mimic me?"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_DidFriendMimic, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0581
    VMStackPush EVENT_WORK_LOCAL_03
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0520
    // "Correct![f000]븁\u0000\nTrainer, you're great!\nDo you want to try again?"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_CorrectTrainerYoureGreat, 0, 0, 0
    VMJump L_052C

L_0520:
    // "Hmmm... Too bad.\nDo you want to try again?"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_HmmmTooBadWant, 0, 0, 0

L_052C:
    WorkSetConst EVENT_WORK_LOCAL_00, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_056B
    // "OK! Here goes!"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_OkHereGoes, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    VMCall L_011C
    VMJump L_057B

L_056B:
    // "I see..."
    ActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_See, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_057B:
    VMJump L_0591

L_0581:
    // "Which of my friends\nmimicked me?"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_WhichFriendsMimicked, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0591:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity5_Npc_MimicTwinsB:
    ActorsPauseAll
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05E7
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "It's nicer to be mimicked\nthan to mimic somebody!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_ItsNicerMimickedThan, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    PlayerGetDirection 0x8024
    VMStackPush 0x8024
    VMStackPushConst 3
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_05E1
    ActorCommandExec 1, OpelucidCity5_Movement_MimicTwinsB_Twins
    ActorCommandWait

L_05E1:
    VMJump L_06B7

L_05E7:
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06B7
    SEPlay SEQ_SE_MESSAGE
    // "Did that friend mimic me?"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_DidFriendMimic, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06A7
    VMStackPush EVENT_WORK_LOCAL_03
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0646
    // "Correct![f000]븁\u0000\nTrainer, you're great!\nDo you want to try again?"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_CorrectTrainerYoureGreat, 0, 0, 0
    VMJump L_0652

L_0646:
    // "Hmmm... Too bad.\nDo you want to try again?"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_HmmmTooBadWant, 0, 0, 0

L_0652:
    WorkSetConst EVENT_WORK_LOCAL_00, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0691
    // "OK! Here goes!"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_OkHereGoes, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    VMCall L_011C
    VMJump L_06A1

L_0691:
    // "I see..."
    ActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_See, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_06A1:
    VMJump L_06B7

L_06A7:
    // "Which of my friends\nmimicked me?"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_WhichFriendsMimicked, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_06B7:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity5_Npc_Breeder:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You can use the target's\nlast move during a battle.[f000]븁\u0000\nThat is Mimic![f000]븁\u0000\nMy Galvantula is charming,\neven though it won't learn Mimic!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_CanUseTargetsLast, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity5_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 596, 0
    // "Bzzz... Zzz..."
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity5_Text_BzzzZzz, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

OpelucidCity5_Movement_MimicTwinsA_Twins:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

OpelucidCity5_Movement_MimicTwinsB_Twins:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

OpelucidCity5_Movement_MimicGameSecond_Npc2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

OpelucidCity5_Movement_MimicGame_Npc0:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
