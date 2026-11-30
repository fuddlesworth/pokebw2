#include "asm/field_script.inc"
#include "text/script/clay_tunnel_3.h"

    ScriptEntry ClayTunnel3_Npc_WorkerRideA
    ScriptEntry ClayTunnel3_Npc_WorkerRideB
    ScriptEntry ClayTunnel3_Npc_WorkerRideC
    ScriptEntry ClayTunnel3_Npc_WorkerRideD
    ScriptEntry ClayTunnel3_Npc_WorkerRideE
    ScriptEntry ClayTunnel3_Npc_WorkerRideF
    ScriptEntry ClayTunnel3_Event_FadeIn
    ScriptEntriesEnd

ClayTunnel3_Npc_WorkerRideA:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh, Trainer!\nWant to ride this mining cart?"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel3_Text_OhTrainerWantRide, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0085
    // "Oh!\nLet's go by mining cart![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel3_Text_OhLetsGoBy, 0, 0
    MessageWindowCloseAll
    FadeOutBlack
    ActorCommandExec 8, ClayTunnel3_Movement_WorkerRideA_Worker26
    FadeWait
    ActorCommandWait
    SEPlay SEQ_SE_SW_YACONROAD_01
    SEWait
    FlagSet EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_A
    FlagReset EVENT_FLAG_CLAY_TUNNEL_HIDE_WORKER_RIDE_TO_TUNNEL_3A
    RTReserveScript SCRIPT_ID(ClayTunnel_Event_FadeIn)
    MapChangeCore ZONE_CLAY_TUNNEL, 16, 0, 7, 1
    VMJump L_0093

L_0085:
    // "Oh! Anytime you'd like to ride it,\ntalk to me!"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel3_Text_OhAnytimeYoudLike, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0093:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ClayTunnel3_Npc_WorkerRideB:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh, Trainer!\nWant to ride this mining cart?"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel3_Text_OhTrainerWantRide, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0100
    // "Oh!\nLet's go by mining cart![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel3_Text_OhLetsGoBy, 0, 0
    MessageWindowCloseAll
    FadeOutBlack
    ActorCommandExec 13, ClayTunnel3_Movement_WorkerRideA_Worker26
    FadeWait
    ActorCommandWait
    SEPlay SEQ_SE_SW_YACONROAD_01
    SEWait
    FlagSet EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_B
    FlagReset EVENT_FLAG_CLAY_TUNNEL_HIDE_WORKER_RIDE_TO_TUNNEL_3B
    RTReserveScript SCRIPT_ID(ClayTunnel_Event_FadeIn)
    MapChangeCore ZONE_CLAY_TUNNEL, 24, 0, 14, 2
    VMJump L_010E

L_0100:
    // "Oh! Anytime you'd like to ride it,\ntalk to me!"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel3_Text_OhAnytimeYoudLike, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_010E:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ClayTunnel3_Npc_WorkerRideC:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh, Trainer!\nWant to ride this mining cart?"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel3_Text_OhTrainerWantRide, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0197
    // "Oh!\nLet's go by mining cart![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel3_Text_OhLetsGoBy, 0, 0
    MessageWindowCloseAll
    FadeEx 3, 0, 16, 2
    ActorCommandExec 9, ClayTunnel3_Movement_WorkerRideC_Worker26
    FadeExWait
    ActorCommandWait
    SEPlay SEQ_SE_SW_YACONROAD_01
    SEWait
    FlagSet EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_C
    FlagReset EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_D
    ActorDelete 9
    ActorAdd 12
    ActorSetGPosition 255, 26, 0, 73, 2
    VMSleep 60
    FadeEx 3, 16, 0, 2
    FadeExWait
    VMJump L_01A5

L_0197:
    // "Oh! Anytime you'd like to ride it,\ntalk to me!"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel3_Text_OhAnytimeYoudLike, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_01A5:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ClayTunnel3_Npc_WorkerRideD:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh, Trainer!\nWant to ride this mining cart?"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel3_Text_OhTrainerWantRide, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_022E
    // "Oh!\nLet's go by mining cart![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel3_Text_OhLetsGoBy, 0, 0
    MessageWindowCloseAll
    FadeEx 3, 0, 16, 2
    ActorCommandExec 12, ClayTunnel3_Movement_WorkerRideC_Worker26
    FadeExWait
    ActorCommandWait
    SEPlay SEQ_SE_SW_YACONROAD_01
    SEWait
    FlagSet EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_D
    FlagReset EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_C
    ActorDelete 12
    ActorAdd 9
    ActorSetGPosition 255, 58, 0, 90, 2
    VMSleep 60
    FadeEx 3, 16, 0, 2
    FadeExWait
    VMJump L_023C

L_022E:
    // "Oh! Anytime you'd like to ride it,\ntalk to me!"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel3_Text_OhAnytimeYoudLike, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_023C:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ClayTunnel3_Npc_WorkerRideE:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh, Trainer!\nWant to ride this mining cart?"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel3_Text_OhTrainerWantRide, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02C5
    // "Oh!\nLet's go by mining cart![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel3_Text_OhLetsGoBy, 0, 0
    MessageWindowCloseAll
    FadeEx 3, 0, 16, 2
    ActorCommandExec 10, ClayTunnel3_Movement_WorkerRideA_Worker26
    FadeExWait
    ActorCommandWait
    SEPlay SEQ_SE_SW_YACONROAD_01
    SEWait
    FlagSet EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_E
    FlagReset EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_F
    ActorDelete 10
    ActorAdd 11
    ActorSetGPosition 255, 26, 0, 48, 2
    VMSleep 60
    FadeEx 3, 16, 0, 2
    FadeExWait
    VMJump L_02D3

L_02C5:
    // "Oh! Anytime you'd like to ride it,\ntalk to me!"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel3_Text_OhAnytimeYoudLike, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_02D3:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ClayTunnel3_Npc_WorkerRideF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh, Trainer!\nWant to ride this mining cart?"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel3_Text_OhTrainerWantRide, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_035C
    // "Oh!\nLet's go by mining cart![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel3_Text_OhLetsGoBy, 0, 0
    MessageWindowCloseAll
    FadeEx 3, 0, 16, 2
    ActorCommandExec 11, ClayTunnel3_Movement_WorkerRideC_Worker26
    FadeExWait
    ActorCommandWait
    SEPlay SEQ_SE_SW_YACONROAD_01
    SEWait
    FlagSet EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_F
    FlagReset EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_E
    ActorDelete 11
    ActorAdd 10
    ActorSetGPosition 255, 47, 0, 88, 1
    VMSleep 60
    FadeEx 3, 16, 0, 2
    FadeExWait
    VMJump L_036A

L_035C:
    // "Oh! Anytime you'd like to ride it,\ntalk to me!"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel3_Text_OhAnytimeYoudLike, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_036A:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ClayTunnel3_Event_FadeIn:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ClayTunnel3_Movement_WorkerRideA_Worker26:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

ClayTunnel3_Movement_WorkerRideC_Worker26:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
