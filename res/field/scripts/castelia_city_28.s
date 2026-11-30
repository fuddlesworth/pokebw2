#include "asm/field_script.inc"
#include "text/script/castelia_city_28.h"

    ScriptEntry CasteliaCity28_Npc_PersonFriskUpstairs
    ScriptEntry CasteliaCity28_Init_PlaceActors
    ScriptEntry CasteliaCity28_Trigger_FriskUpstairs
    ScriptEntry CasteliaCity28_Npc_RichBoy
    ScriptEntry CasteliaCity28_Npc_Socialite
    ScriptEntry CasteliaCity28_Npc_WhereFromReally
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0

CasteliaCity28_Init_PlaceActors:
    VMStackPush EVENT_WORK_CASTELIA_CITY_28_FRISK_UPSTAIRS_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_004B
    ActorSetGPosition 0, 9, 0, 2, 1
    VMJump L_0057

L_004B:
    ActorSetGPosition 0, 7, 0, 2, 1

L_0057:
    VMHalt

CasteliaCity28_Npc_PersonFriskUpstairs:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_CASTELIA_CITY_28_FRISK_UPSTAIRS_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01CD
    // "Do you want to go up?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity28_Text_WantGoUp, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0194
    TrainerCardGetSex 0x8020
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0172
    PlayerGetDirection 0x8021
    VMStackPush 0x8021
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00D3
    ActorCommandExec 0, CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_1
    VMJump L_00FC

L_00D3:
    VMStackPush 0x8021
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00F4
    ActorCommandExec 0, CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_2
    VMJump L_00FC

L_00F4:
    ActorCommandExec 0, CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_3

L_00FC:
    // "I need to check you.[f000]븁\u0000\nFrisk, frisk...\nFrisk, frisk... And one more frisk...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity28_Text_NeedCheckFriskFrisk, 0, 0, 0
    ActorMessageClose
    ActorCommandWait
    VMStackPush 0x8021
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_012D
    ActorCommandExec 0, CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_4
    VMJump L_0156

L_012D:
    VMStackPush 0x8021
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_014E
    ActorCommandExec 0, CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_5
    VMJump L_0156

L_014E:
    ActorCommandExec 0, CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_6

L_0156:
    ActorCommandWait
    // "You don't seem to have\nanything suspicious.[f000]븁\u0000\nOK! You can go.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity28_Text_DontSeemHaveAnything, 0, 0, 0
    ActorMessageClose
    VMCall L_036F
    VMJump L_0188

L_0172:
    // "OK! You can go."
    ActorMessage MSGFILE_SCRIPT, CasteliaCity28_Text_OkCanGo, 0, 0, 0
    MessageWaitAdvance
    ActorMessageClose
    VMCall L_036F

L_0188:
    WorkSetConst EVENT_WORK_CASTELIA_CITY_28_FRISK_UPSTAIRS_STATE, 1
    VMJump L_01C7

L_0194:
    MessageWindowCloseAll
    PlayerGetDirection 0x8021
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_01B7
    ActorCommandExec 0, CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_7
    ActorCommandWait

L_01B7:
    // "...OK. That's fine, then."
    ActorMessage MSGFILE_SCRIPT, CasteliaCity28_Text_OkThatsFineThen, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_01C7:
    VMJump L_01DD

L_01CD:
    // "OK! You can go."
    ActorMessage MSGFILE_SCRIPT, CasteliaCity28_Text_OkCanGo, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_01DD:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity28_Trigger_FriskUpstairs:
    ActorsPauseAll
    PlayerGetDirection 0x8021
    ActorCommandExec 0, CasteliaCity28_Movement_FriskUpstairs_Npc0_1
    VMStackPush 0x8021
    VMStackPushConst 3
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_020C
    ActorCommandExec 255, CasteliaCity28_Movement_FriskUpstairs_Player_1

L_020C:
    ActorCommandWait
    // "Do you want to go up?"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity28_Text_WantGoUp, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_032E
    TrainerCardGetSex 0x8020
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_030C
    PlayerGetDirection 0x8021
    VMStackPush 0x8021
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_026D
    ActorCommandExec 0, CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_1
    VMJump L_0296

L_026D:
    VMStackPush 0x8021
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_028E
    ActorCommandExec 0, CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_2
    VMJump L_0296

L_028E:
    ActorCommandExec 0, CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_3

L_0296:
    // "I need to check you.[f000]븁\u0000\nFrisk, frisk...\nFrisk, frisk... And one more frisk...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity28_Text_NeedCheckFriskFrisk, 0, 0, 0
    ActorMessageClose
    ActorCommandWait
    VMStackPush 0x8021
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02C7
    ActorCommandExec 0, CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_4
    VMJump L_02F0

L_02C7:
    VMStackPush 0x8021
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02E8
    ActorCommandExec 0, CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_5
    VMJump L_02F0

L_02E8:
    ActorCommandExec 0, CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_6

L_02F0:
    ActorCommandWait
    // "You don't seem to have\nanything suspicious.[f000]븁\u0000\nOK! You can go.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity28_Text_DontSeemHaveAnything, 0, 0, 0
    ActorMessageClose
    VMCall L_036F
    VMJump L_0322

L_030C:
    // "OK! You can go."
    ActorMessage MSGFILE_SCRIPT, CasteliaCity28_Text_OkCanGo, 0, 0, 0
    MessageWaitAdvance
    ActorMessageClose
    VMCall L_036F

L_0322:
    WorkSetConst EVENT_WORK_CASTELIA_CITY_28_FRISK_UPSTAIRS_STATE, 1
    VMJump L_0369

L_032E:
    MessageWindowCloseAll
    PlayerGetDirection 0x8021
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0351
    ActorCommandExec 0, CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_7
    ActorCommandWait

L_0351:
    // "...OK. That's fine, then.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity28_Text_OkThatsFineThen_2, 0, 0, 0
    ActorMessageClose
    ActorCommandExec 255, CasteliaCity28_Movement_FriskUpstairs_Player_2
    ActorCommandWait

L_0369:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_036F:
    PlayerGetDirection 0x8021
    VMStackPush 0x8021
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0396
    ActorCommandExec 0, CasteliaCity28_Movement_FriskUpstairs_Npc0_2
    ActorCommandWait
    VMJump L_03A0

L_0396:
    ActorCommandExec 0, CasteliaCity28_Movement_FriskUpstairs_Npc0_3
    ActorCommandWait

L_03A0:
    VMReturn
    .balign 4, 0
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity28_Movement_FriskUpstairs_Npc0_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity28_Movement_FriskUpstairs_Npc0_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity28_Movement_FriskUpstairs_Npc0_3:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 4
    MoveEnd

CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_4:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 4
    MoveEnd

CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_5:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_3:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 4
    MoveEnd

CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_6:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity28_Movement_FriskUpstairs_Player_1:
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity28_Movement_PersonFriskUpstairs_Npc0_7:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity28_Movement_FriskUpstairs_Player_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

CasteliaCity28_Npc_RichBoy:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm invited to a party, but the person\nin front of the elevator wants[f000]븀\u0000\nto pat me down.[f000]븁\u0000\nOr is it just my imagination?"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity28_Text_ImInvitedPartyBut, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity28_Npc_Socialite:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I talked with a lot of people upstairs.\nIt was fun!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity28_Text_TalkedLotPeopleUpstairs, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity28_Npc_WhereFromReally:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Where are you from?[f000]븁\u0000\nReally? You're from Aspertia City?\nIt's a great place![f000]븀\u0000\nThat outlook is fantastic!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity28_Text_WhereFromReallyYoure, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
