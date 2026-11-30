#include "asm/field_script.inc"
#include "text/script/plasma_frigate_11.h"

    ScriptEntry PlasmaFrigate11_Npc_CherenShadowTriad
    ScriptEntry PlasmaFrigate11_Npc_GruntCretin
    ScriptEntry PlasmaFrigate11_Npc_GruntKyuremIce
    ScriptEntry PlasmaFrigate11_Npc_GruntTerrifying
    ScriptEntry PlasmaFrigate11_Npc_GruntFrozenUnova
    ScriptEntry PlasmaFrigate11_Init_WarpPosition
    ScriptEntry PlasmaFrigate11_Init_Empty
    ScriptEntry PlasmaFrigate11_Init_EmptySecond
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

PlasmaFrigate11_Init_EmptySecond:
    VMCall L_0052
    VMHalt

PlasmaFrigate11_Init_Empty:
    VMCall L_0052
    VMHalt

PlasmaFrigate11_Init_WarpPosition:
    VMCall L_0052
    VMHalt

L_0052:
    WorkSetConst 0x8024, 0
    GameGetVersion 0x8024
    VMStackPush 0x8024
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_007F
    ObjInitWarpGPosition 3, 0, 0, 0
    VMJump L_0089

L_007F:
    ObjInitWarpGPosition 0, 0, 0, 0

L_0089:
    WorkSetConst 0x8024, 0
    VMReturn

PlasmaFrigate11_Npc_CherenShadowTriad:
    ActorsPauseAll
    WordSetLoadRivalName 1
    WordSetPlayerName 0
    VMStackPushFlag EVENT_FLAG_PLASMA_FRIGATE_11_SEEN_CHEREN_SHADOW_TRIAD
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00FD
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "[f000]Ā\u0001\u0001: Go on ahead![f000]븁\u0000\nI'm going to make them tell me\nabout the Shadow Triad![f000]븁\u0000\nIf you find Purrloin or the Shadow Triad,\nlet me know!"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate11_Text_GoAheadImGoing, 4, 0, 0
    PlayerGetDirection 0x8021
    VMStackPush 0x8021
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00E5
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_00F3

L_00E5:
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 4, PlasmaFrigate11_Movement_CherenShadowTriad_Npc4
    ActorCommandWait

L_00F3:
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_11_SEEN_CHEREN_SHADOW_TRIAD
    VMJump L_0117

L_00FD:
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    SEPlay SEQ_SE_MESSAGE
    // "You...\nWhere are the Shadow Triad?"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate11_Text_WhereShadowTriad, 4, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0117:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate11_Npc_GruntCretin:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Cretin! Don't interfere with\nTeam Plasma's conquest of Unova!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate11_Text_CretinDontInterfereTeam, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate11_Npc_GruntKyuremIce:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Struggle and squirm![f000]븁\u0000\nKyurem's ice is more powerful\nthan Reshiram's columns of fire[f000]븀\u0000\nor Zekrom's crackling lightning!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate11_Text_StruggleSquirmKyuremsIce, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate11_Npc_GruntTerrifying:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "H-he's terrifying!\nHe can't be human![f000]븁\u0000\nBut he has a silly-looking\nQwilfish hairstyle!"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate11_Text_HHesTerrifyingHe, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate11_Npc_GruntFrozenUnova:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "All of Unova will be\nfrozen with Kyurem's ice![f000]븁\u0000\nI wonder if Zinzolin will be OK...\nHe really doesn't like the cold."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate11_Text_AllUnovaWillFrozen, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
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
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PlasmaFrigate11_Movement_CherenShadowTriad_Npc4:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
    Move MOVEMENT_DASH_UP_6F, 1
    MoveEnd
