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
    VMStackPushFlag EVENT_FLAG_0x0960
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
    ActorCommandExec 0, Movement_0288
    VMSleep 10
    ActorCommandExec 255, Movement_02D0
    ActorCommandWait
    // "Well, I suppose you have\nmany battles ahead of you.[f000]븁\u0000\nPokémon battles as a Pokémon Trainer.[f000]븁\u0000\nBattles about how you\nshould live your life...[f000]븁\u0000\nYou'll lose sometimes,\nbut I think what matters[f000]븀\u0000\nis that you do things your own way.[f000]븁\u0000\nIf you surpass what you've done before,\nyou have bested yourself."
    ParentActorMessage MSGFILE_SCRIPT, TwistMountain_Text_WellSupposeHaveMany, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_00AD
    VMJump L_00BB

L_00AD:
    ActorCommandExec 0, Movement_0254
    VMJump L_00DC

L_00BB:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_00CE
    VMJump L_00DC

L_00CE:
    ActorCommandExec 0, Movement_0260
    VMJump L_00DC

L_00DC:
    ActorCommandWait
    // "Well then. I'll be waiting for\nyour challenge at the Pokémon League![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, TwistMountain_Text_WellThenIllWaiting, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, Movement_02B0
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
    ActorCommandExec 0, Movement_026C
    ActorCommandWait
    ActorDelete 0
    FlagSet EVENT_FLAG_0x029c
    WorkSetConst EVENT_WORK_0x413b, 1

L_0152:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

TwistMountain_Trigger_Marshal:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_0x0960
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01AD
    ActorCommandExec 0, Movement_02E8
    ActorCommandWait
    ActorCommandExec 0, Movement_02B0
    ActorCommandExec 255, Movement_02C8
    ActorCommandWait
    // "I'm Marshal, one of the Elite Four![f000]븁\u0000\nYou look like you're a\nPokémon Trainer with potential,[f000]븀\u0000\nbut I can't let you into Twist Mountain![f000]븁\u0000\nThe inside collapsed,\nand you can't get through!"
    ActorMessage MSGFILE_SCRIPT, TwistMountain_Text_ImMarshalOneElite, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 255, Movement_0298
    ActorCommandWait
    FlagSet EVENT_FLAG_0x01e9
    VMJump L_024E

L_01AD:
    ActorCommandExec 0, Movement_02E8
    ActorCommandWait
    ActorCommandExec 0, Movement_02B0
    ActorCommandExec 255, Movement_02C8
    ActorCommandWait
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000![f000]븁\u0000\nOh, I see! So, you travel all around\nlike this and toughen yourself up, then."
    ActorMessage MSGFILE_SCRIPT, TwistMountain_Text_OhSeeTravelAll, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, Movement_0274
    VMSleep 10
    ActorCommandExec 255, Movement_02E0
    ActorCommandWait
    // "Well, I suppose you have\nmany battles ahead of you.[f000]븁\u0000\nPokémon battles as a Pokémon Trainer.[f000]븁\u0000\nBattles about how you\nshould live your life...[f000]븁\u0000\nYou'll lose sometimes,\nbut I think what matters[f000]븀\u0000\nis that you do things your own way.[f000]븁\u0000\nIf you surpass what you've done before,\nyou have bested yourself."
    ActorMessage MSGFILE_SCRIPT, TwistMountain_Text_WellSupposeHaveMany, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, Movement_02D8
    ActorCommandWait
    // "Well then. I'll be waiting for\nyour challenge at the Pokémon League![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, TwistMountain_Text_WellThenIllWaiting, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, Movement_02B0
    ActorCommandWait
    ActorJumpToGPosition 0, 143, 0, 206
    ActorCommandExec 255, Movement_02B0
    ActorCommandExec 0, Movement_026C
    ActorCommandWait
    ActorDelete 0
    FlagSet EVENT_FLAG_0x029c
    WorkSetConst EVENT_WORK_0x413b, 1

L_024E:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Movement_0254:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Movement_0260:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Movement_026C:
    Move MOVEMENT_WALK_DOWN_8F, 8
    MoveEnd

Movement_0274:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

Movement_0288:
    Move MOVEMENT_WALK_DOWN_16F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

Movement_0298:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

Movement_02B0:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

Movement_02C8:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Movement_02D0:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Movement_02D8:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Movement_02E0:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

Movement_02E8:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
