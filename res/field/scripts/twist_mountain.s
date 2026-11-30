#include "asm/field_script.inc"
#include "text/script/twist_mountain.h"

    ScriptEntry TwistMountain_Sign_Mountain
    ScriptEntry TwistMountain_Npc_Marshal
    ScriptEntry TwistMountain_Trigger_Marshal
    ScriptEntriesEnd

TwistMountain_Sign_Mountain:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Twist Mountain ahead.\nWatch out for wild Pokémon."
    MessagePlaceSign TwistMountain_Text_TwistMountainAheadWatch, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

TwistMountain_Npc_Marshal:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_005B
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm Marshal, one of the Elite Four![f000]븁\u0000\nYou look like you're a\nPokémon Trainer with potential,[f000]븀\u0000\nbut I can't let you into Twist Mountain![f000]븁\u0000\nThe inside collapsed,\nand you can't get through!"
    ParentActorMessage MSGFILE_SCRIPT, TwistMountain_Text_ImMarshalOneElite, 0, 0
    LastKeyWait
    ActorMessageClose
    FlagSet EVENT_FLAG_0x01e9
    VMJump L_0152

L_005B:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PlayerGetDirection 0x8010
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000![f000]븁\u0000\nOh, I see! So, you travel all around\nlike this and toughen yourself up, then."
    ParentActorMessage MSGFILE_SCRIPT, TwistMountain_Text_OhSeeTravelAll, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, TwistMountain_Movement_Marshal_Npc0_1
    VMSleep 10
    ActorCommandExec 255, TwistMountain_Movement_Marshal_Player_1
    ActorCommandWait
    // "Well, I suppose you have\nmany battles ahead of you.[f000]븁\u0000\nPokémon battles as a Pokémon Trainer.[f000]븁\u0000\nBattles about how you\nshould live your life...[f000]븁\u0000\nYou'll lose sometimes,\nbut I think what matters[f000]븀\u0000\nis that you do things your own way.[f000]븁\u0000\nIf you surpass what you've done before,\nyou have bested yourself."
    ParentActorMessage MSGFILE_SCRIPT, TwistMountain_Text_WellSupposeHaveMany, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_00AD
    VMJump L_00BB

L_00AD:
    ActorCommandExec 0, TwistMountain_Movement_Marshal_Npc0_2
    VMJump L_00DC

L_00BB:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_00CE
    VMJump L_00DC

L_00CE:
    ActorCommandExec 0, TwistMountain_Movement_Marshal_Npc0_3
    VMJump L_00DC

L_00DC:
    ActorCommandWait
    // "Well then. I'll be waiting for\nyour challenge at the Pokémon League![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, TwistMountain_Text_WellThenIllWaiting, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, TwistMountain_Movement_Marshal_Npc0_4
    ActorCommandWait
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0107
    VMJump L_0117

L_0107:
    ActorJumpToGPosition 0, 143, 0, 206
    VMJump L_013A

L_0117:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_012A
    VMJump L_013A

L_012A:
    ActorJumpToGPosition 0, 141, 0, 206
    VMJump L_013A

L_013A:
    ActorCommandExec 0, TwistMountain_Movement_Marshal_Npc0_5
    ActorCommandWait
    ActorDelete 0
    FlagSet EVENT_FLAG_TWIST_MOUNTAIN_HIDE_MARSHAL
    WorkSetConst EVENT_WORK_TWIST_MOUNTAIN_MARSHAL_STATE, 1

L_0152:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

TwistMountain_Trigger_Marshal:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01AD
    ActorCommandExec 0, TwistMountain_Movement_Marshal_Npc0_6
    ActorCommandWait
    ActorCommandExec 0, TwistMountain_Movement_Marshal_Npc0_4
    ActorCommandExec 255, TwistMountain_Movement_Marshal_Player_2
    ActorCommandWait
    // "I'm Marshal, one of the Elite Four![f000]븁\u0000\nYou look like you're a\nPokémon Trainer with potential,[f000]븀\u0000\nbut I can't let you into Twist Mountain![f000]븁\u0000\nThe inside collapsed,\nand you can't get through!"
    ActorMessage MSGFILE_SCRIPT, TwistMountain_Text_ImMarshalOneElite, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 255, TwistMountain_Movement_Marshal_Player_3
    ActorCommandWait
    FlagSet EVENT_FLAG_0x01e9
    VMJump L_024E

L_01AD:
    ActorCommandExec 0, TwistMountain_Movement_Marshal_Npc0_6
    ActorCommandWait
    ActorCommandExec 0, TwistMountain_Movement_Marshal_Npc0_4
    ActorCommandExec 255, TwistMountain_Movement_Marshal_Player_2
    ActorCommandWait
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000![f000]븁\u0000\nOh, I see! So, you travel all around\nlike this and toughen yourself up, then."
    ActorMessage MSGFILE_SCRIPT, TwistMountain_Text_OhSeeTravelAll, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, TwistMountain_Movement_Marshal_Npc0_7
    VMSleep 10
    ActorCommandExec 255, TwistMountain_Movement_Marshal_Player_4
    ActorCommandWait
    // "Well, I suppose you have\nmany battles ahead of you.[f000]븁\u0000\nPokémon battles as a Pokémon Trainer.[f000]븁\u0000\nBattles about how you\nshould live your life...[f000]븁\u0000\nYou'll lose sometimes,\nbut I think what matters[f000]븀\u0000\nis that you do things your own way.[f000]븁\u0000\nIf you surpass what you've done before,\nyou have bested yourself."
    ActorMessage MSGFILE_SCRIPT, TwistMountain_Text_WellSupposeHaveMany, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, TwistMountain_Movement_Marshal_Npc0_8
    ActorCommandWait
    // "Well then. I'll be waiting for\nyour challenge at the Pokémon League![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, TwistMountain_Text_WellThenIllWaiting, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, TwistMountain_Movement_Marshal_Npc0_4
    ActorCommandWait
    ActorJumpToGPosition 0, 143, 0, 206
    ActorCommandExec 255, TwistMountain_Movement_Marshal_Npc0_4
    ActorCommandExec 0, TwistMountain_Movement_Marshal_Npc0_5
    ActorCommandWait
    ActorDelete 0
    FlagSet EVENT_FLAG_TWIST_MOUNTAIN_HIDE_MARSHAL
    WorkSetConst EVENT_WORK_TWIST_MOUNTAIN_MARSHAL_STATE, 1

L_024E:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

TwistMountain_Movement_Marshal_Npc0_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

TwistMountain_Movement_Marshal_Npc0_3:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

TwistMountain_Movement_Marshal_Npc0_5:
    Move MOVEMENT_WALK_DOWN_8F, 8
    MoveEnd

TwistMountain_Movement_Marshal_Npc0_7:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

TwistMountain_Movement_Marshal_Npc0_1:
    Move MOVEMENT_WALK_DOWN_16F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

TwistMountain_Movement_Marshal_Player_3:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

TwistMountain_Movement_Marshal_Npc0_4:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

TwistMountain_Movement_Marshal_Player_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

TwistMountain_Movement_Marshal_Player_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

TwistMountain_Movement_Marshal_Npc0_8:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

TwistMountain_Movement_Marshal_Player_4:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

TwistMountain_Movement_Marshal_Npc0_6:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
