#include "asm/field_script.inc"
#include "text/script/hidden_grotto.h"

    ScriptEntry HiddenGrotto_Event_WildBattle
    ScriptEntry HiddenGrotto_Event_Leave
    ScriptEntry HiddenGrotto_Bg_Examine
    ScriptEntry HiddenGrotto_Init_CreateEvents
    ScriptEntry HiddenGrotto_Trigger_WarpOut
    ScriptEntry HiddenGrotto_Event_HiddenPokemonFound
    ScriptEntry HiddenGrotto_Init_SetPosition
    ScriptEntriesEnd

HiddenGrotto_Event_WildBattle:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0
    HiddenHollowGetParam 0, 0x8021
    HiddenHollowGetParam 1, 0x8020
    HiddenHollowGetParam 2, 0x8022
    HiddenHollowGetParam 3, 0x8023
    WorkSetConst 0x8024, 0
    WorkOr 0x8024, 8
    WorkOr 0x8024, 16
    WorkOr 0x8024, 128
    WorkOr 0x8024, 512
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0099
    WorkOr 0x8024, 64
    VMJump L_009F

L_0099:
    WorkOr 0x8024, 32

L_009F:
    FunfestMissionBroadcast 29, 0x8021
    VMStackPush 0x8021
    VMStackPushConst 590
    VMStackCmp CMP_EQ
    VMStackPush 0x8021
    VMStackPushConst 591
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_00DE
    ActorCommandExec 0x8011, HiddenGrotto_Movement_WildBattle_Actor
    ActorCommandWait
    WorkOr 0x8024, 1024
    VMJump L_00E0

L_00DE:
    ActorSetEyeToEye

L_00E0:
    CallWildBattleEx 0x8021, 0x8020, 0x8022, 0x8024
    WildBattleIsVictory 0x8025
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_010D
    ActorDelete 224
    CallWildBattleEnd
    VMJump L_010F

L_010D:
    CallWildLose

L_010F:
    HiddenHollowReset
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8020, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HiddenGrotto_Event_Leave:
    ActorsPauseAll
    WorkSetConst 0x8026, 0
    HiddenHollowGetParam 4, 0x8026
    ActorDelete 224
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 0x8026
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End_4)
    VMStackPop 0x8001
    VMStackPop 0x8000
    HiddenHollowReset
    WorkSetConst 0x8026, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HiddenGrotto_Bg_Examine:
    ActorsPauseAll
    WorkSetConst 0x8027, 0
    HiddenHollowGetParam 5, 0x8027
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 0x8027
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End_4)
    VMStackPop 0x8001
    VMStackPop 0x8000
    HiddenHollowReset
    FlagReset EVENT_FLAG_HIDDEN_GROTTO_HAS_HIDDEN_ITEM
    ObjInitPointGPosition 0, 15, 0, 31
    RecordAdd 44, 1
    WorkSetConst 0x8027, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HiddenGrotto_Init_CreateEvents:
    HiddenHollowCreateEvents
    VMCall L_01DD
    VMHalt

HiddenGrotto_Init_SetPosition:
    VMCall L_01DD
    VMHalt

L_01DD:
    WorkSetConst 0x8028, 0
    HiddenHollowGetParam 6, 0x8028
    VMStackPush 0x8028
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0206
    ObjInitPointGPosition 0, 15, 0, 12

L_0206:
    WorkSetConst 0x8028, 0
    VMReturn

HiddenGrotto_Trigger_WarpOut:
    ActorsPauseAll
    ActorCommandExec 255, HiddenGrotto_Movement_WarpOut_Player
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    HiddenHollowCallWarpOut
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

HiddenGrotto_Movement_WildBattle_Actor:
    Move MOVEMENT_STAY_JUMP_RIGHT_8F, 2
    MoveEnd

HiddenGrotto_Movement_WarpOut_Player:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

HiddenGrotto_Event_HiddenPokemonFound:
    ActorsPauseAll
    FlagSet EVENT_FLAG_EXAMINED_ROUTE_5
    JoinAvenueRecordActivity 27
    ActorNew 15, 26, 0, 251, 249, 0
    ActorWalkRoute 251, 14, 14, 1, 8, 1
    VMSleep 10
    ActorWalkRoute 255, 15, 14, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 251, HiddenGrotto_Movement_HiddenPokemonFound_Npc251_1
    ActorCommandWait
    // "Hey, a Pokémon![f000]븁\u0000\nA Pokémon that hides in a place\nlike this might be pretty amazing![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HiddenGrotto_Text_HeyPokemonPokemonHides, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 251, HiddenGrotto_Movement_HiddenPokemonFound_Npc251_2
    VMSleep 8
    ActorCommandExec 255, HiddenGrotto_Movement_HiddenPokemonFound_Player_1
    ActorCommandWait
    // "Amazing! This is a huge discovery!\nAn incredible find![f000]븁\u0000\nI'll go check a lot of other trees\nto see if there are more Hidden Grottoes![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, HiddenGrotto_Text_AmazingHugeDiscoveryIncredible, 251, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 251, 15, 23, 1, 8, 1
    VMSleep 25
    ActorCommandExec 255, HiddenGrotto_Movement_HiddenPokemonFound_Player_2
    ActorCommandWait
    ActorDelete 251
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

HiddenGrotto_Movement_HiddenPokemonFound_Npc251_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

HiddenGrotto_Movement_HiddenPokemonFound_Player_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

HiddenGrotto_Movement_HiddenPokemonFound_Player_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

HiddenGrotto_Movement_HiddenPokemonFound_Npc251_2:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
    Move MOVEMENT_DASH_UP_6F, 1
    MoveEnd
    Move MOVEMENT_STAY_IDLE_8F, 1
    MoveEnd
