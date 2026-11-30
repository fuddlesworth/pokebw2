#include "asm/field_script.inc"
#include "text/script/castelia_city_7.h"

    ScriptEntry CasteliaCity7_Sign_CafeSonata
    ScriptEntry CasteliaCity7_Trigger_MeowthFlash
    ScriptEntry CasteliaCity7_Npc_PersonMeowthFlash
    ScriptEntry CasteliaCity7_Npc_RoughneckWaiting
    ScriptEntry CasteliaCity7_Npc_RoughneckMultiMessage
    ScriptEntriesEnd

CasteliaCity7_Sign_CafeSonata:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Café Sonata"
    MessagePlaceSign CasteliaCity7_Text_CafeSonata, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity7_Trigger_MeowthFlash:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    PlayerGetGPosition 0x8020, 0x8021
    // "Where did I put those sunglasses?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity7_Text_WhereDidPutThose, 0, 3, 1
    ActorMessageClose
    WorkCmpConst 0x8020, 14
    VMJumpIf CMP_EQ, L_0065
    VMJump L_007D

L_0065:
    ActorCommandExec 255, CasteliaCity7_Movement_MeowthFlash_Player
    ActorCommandExec 0, CasteliaCity7_Movement_MeowthFlash_Npc0_1
    ActorCommandWait
    VMJump L_0129

L_007D:
    WorkCmpConst 0x8020, 15
    VMJumpIf CMP_EQ, L_0090
    VMJump L_00A8

L_0090:
    ActorCommandExec 255, CasteliaCity7_Movement_MeowthFlash_Player
    ActorCommandExec 0, CasteliaCity7_Movement_MeowthFlash_Npc0_2
    ActorCommandWait
    VMJump L_0129

L_00A8:
    WorkCmpConst 0x8020, 16
    VMJumpIf CMP_EQ, L_00BB
    VMJump L_00D3

L_00BB:
    ActorCommandExec 255, CasteliaCity7_Movement_MeowthFlash_Player
    ActorCommandExec 0, CasteliaCity7_Movement_MeowthFlash_Npc0_3
    ActorCommandWait
    VMJump L_0129

L_00D3:
    WorkCmpConst 0x8020, 17
    VMJumpIf CMP_EQ, L_00E6
    VMJump L_00FE

L_00E6:
    ActorCommandExec 255, CasteliaCity7_Movement_MeowthFlash_Player
    ActorCommandExec 0, CasteliaCity7_Movement_MeowthFlash_Npc0_4
    ActorCommandWait
    VMJump L_0129

L_00FE:
    WorkCmpConst 0x8020, 18
    VMJumpIf CMP_EQ, L_0111
    VMJump L_0129

L_0111:
    ActorCommandExec 255, CasteliaCity7_Movement_MeowthFlash_Player
    ActorCommandExec 0, CasteliaCity7_Movement_MeowthFlash_Npc0_5
    ActorCommandWait
    VMJump L_0129

L_0129:
    // "Ah, I found them.[f000]븁\u0000\nAnd you've really got to have more\nlight to see your way by.[f000]븁\u0000\nTake this--it'll help you see in\ndark places.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity7_Text_AhFoundThemYouve, 0, 3, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 397
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "If you use the move Flash, the accuracy\nof the opponent's moves goes down.[f000]븁\u0000\nWhen you use it twice, the rate to get\nhit by a move will be about half.[f000]븁\u0000\n'Cause it means more light![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity7_Text_IfUseMoveFlash, 0, 3, 0
    MessageWindowCloseAll
    WorkCmpConst 0x8020, 15
    VMJumpIf CMP_EQ, L_0178
    VMJump L_0188

L_0178:
    ActorCommandExec 0, CasteliaCity7_Movement_MeowthFlash_Npc0_6
    ActorCommandWait
    VMJump L_01F1

L_0188:
    WorkCmpConst 0x8020, 16
    VMJumpIf CMP_EQ, L_019B
    VMJump L_01AB

L_019B:
    ActorCommandExec 0, CasteliaCity7_Movement_MeowthFlash_Npc0_7
    ActorCommandWait
    VMJump L_01F1

L_01AB:
    WorkCmpConst 0x8020, 17
    VMJumpIf CMP_EQ, L_01BE
    VMJump L_01CE

L_01BE:
    ActorCommandExec 0, CasteliaCity7_Movement_MeowthFlash_Npc0_8
    ActorCommandWait
    VMJump L_01F1

L_01CE:
    WorkCmpConst 0x8020, 18
    VMJumpIf CMP_EQ, L_01E1
    VMJump L_01F1

L_01E1:
    ActorCommandExec 0, CasteliaCity7_Movement_MeowthFlash_Npc0_9
    ActorCommandWait
    VMJump L_01F1

L_01F1:
    WorkSetConst EVENT_WORK_CASTELIA_CITY_7_MEOWTH_FLASH_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

CasteliaCity7_Movement_MeowthFlash_Player:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

CasteliaCity7_Movement_MeowthFlash_Npc0_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity7_Movement_MeowthFlash_Npc0_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity7_Movement_MeowthFlash_Npc0_3:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity7_Movement_MeowthFlash_Npc0_4:
    Move MOVEMENT_WALK_RIGHT_8F, 3
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity7_Movement_MeowthFlash_Npc0_5:
    Move MOVEMENT_WALK_RIGHT_8F, 4
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity7_Movement_MeowthFlash_Npc0_6:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity7_Movement_MeowthFlash_Npc0_7:
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity7_Movement_MeowthFlash_Npc0_8:
    Move MOVEMENT_WALK_LEFT_8F, 3
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity7_Movement_MeowthFlash_Npc0_9:
    Move MOVEMENT_WALK_LEFT_8F, 4
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity7_Npc_PersonMeowthFlash:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_CASTELIA_CITY_7_MEOWTH_FLASH_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02D9
    // "Meow!\nHow did you find me?![f000]븁\u0000\nYou are something else!\nSo, I'm going to give you something. This![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity7_Text_MeowHowDidFind, 0, 3, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 397
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "If you use the move Flash, the accuracy\nof the opponent's moves goes down.[f000]븁\u0000\nWhen you use it twice, the rate to get\nhit by a move will be about half.[f000]븁\u0000\n'Cause it means more light!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity7_Text_IfUseMoveFlash_2, 0, 3, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_CASTELIA_CITY_7_MEOWTH_FLASH_STATE, 1
    VMJump L_02E9

L_02D9:
    // "If you use the move Flash, the accuracy\nof the opponent's moves goes down.[f000]븁\u0000\nWhen you use it twice, the rate to get\nhit by a move will be about half.[f000]븁\u0000\n'Cause it means more light!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity7_Text_IfUseMoveFlash_2, 0, 3, 0
    LastKeyWait
    MessageWindowCloseAll

L_02E9:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity7_Npc_RoughneckWaiting:
    ActorsPauseAll
    VMCall L_030B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity7_Npc_RoughneckMultiMessage:
    ActorsPauseAll
    VMCall L_030B
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_030B:
    SEPlay SEQ_SE_MESSAGE
    MultiMessage 5, 22, 21, 1
    VMSleep 20
    MultiMessage 6, 15, 12, 2
    VMSleep 20
    MessageWindowCloseNumber 1
    VMSleep 10
    MultiMessage 7, 22, 21, 3
    VMSleep 20
    MessageWindowCloseNumber 2
    VMSleep 10
    MultiMessage 8, 15, 12, 4
    VMSleep 20
    MessageWindowCloseNumber 3
    VMSleep 10
    MultiMessage 9, 22, 21, 5
    VMSleep 20
    MessageWindowCloseNumber 4
    VMSleep 10
    MultiMessage 10, 15, 12, 6
    VMSleep 20
    MessageWindowCloseNumber 5
    VMSleep 10
    MultiMessage 11, 22, 21, 7
    VMSleep 20
    MessageWindowCloseNumber 6
    VMSleep 10
    MultiMessage 12, 15, 12, 8
    VMSleep 20
    MessageWindowCloseNumber 7
    VMSleep 10
    MessageWindowCloseNumber 8
    VMReturn
    .balign 4, 0
