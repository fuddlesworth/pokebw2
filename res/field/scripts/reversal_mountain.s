#include "asm/field_script.inc"
#include "text/script/reversal_mountain.h"

    ScriptEntry ReversalMountain_Init_SetRivalValue
    ScriptEntry ReversalMountain_Init_Empty
    ScriptEntry ReversalMountain_Sign_Ahead
    ScriptEntry ReversalMountain_Init_EmptySecond
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

L_002A:
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0065
    ObjInitWarpGPosition 1, 655, 65534, 289
    ObjInitWarpGPosition 3, 667, 65535, 304
    ObjInitWarpGPosition 5, 671, 65535, 299
    VMJump L_0083

L_0065:
    ObjInitWarpGPosition 0, 655, 65534, 289
    ObjInitWarpGPosition 2, 667, 65535, 304
    ObjInitWarpGPosition 4, 671, 65535, 299

L_0083:
    VMReturn

ReversalMountain_Init_SetRivalValue:
    VMCall L_002A
    VMStackPushFlag EVENT_FLAG_0x0966
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00A4
    HollowRivalSetValue 3, 5

L_00A4:
    VMHalt

ReversalMountain_Init_EmptySecond:
    VMCall L_002A
    VMHalt

ReversalMountain_Init_Empty:
    VMHalt

ReversalMountain_Sign_Ahead:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Reversal Mountain Ahead"
    MessagePlaceSign ReversalMountain_Text_ReversalMountainAhead, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
