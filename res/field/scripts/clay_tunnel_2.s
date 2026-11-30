#include "asm/field_script.inc"
#include "text/script/clay_tunnel_2.h"

    ScriptEntry ClayTunnel2_Npc_WorkerRide
    ScriptEntry ClayTunnel2_Event_FadeIn
    ScriptEntriesEnd

ClayTunnel2_Npc_WorkerRide:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh, Trainer!\nWant to ride this mining cart?"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel2_Text_OhTrainerWantRide, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0071
    // "Oh!\nLet's go by mining cart![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel2_Text_OhLetsGoBy, 0, 0
    MessageWindowCloseAll
    FadeOutBlack
    ActorCommandExec 7, ClayTunnel2_Movement_WorkerRide_Worker26
    FadeWait
    ActorCommandWait
    SEPlay SEQ_SE_SW_YACONROAD_01
    SEWait
    FlagSet EVENT_FLAG_CLAY_TUNNEL_2_HIDE_WORKER_RIDE
    FlagReset EVENT_FLAG_CLAY_TUNNEL_HIDE_WORKER_RIDE_TO_TUNNEL_2
    RTReserveScript SCRIPT_ID(ClayTunnel_Event_FadeIn)
    MapChangeCore ZONE_CLAY_TUNNEL, 27, 0, 38, 2
    VMJump L_007F

L_0071:
    // "Oh! Anytime you'd like to ride it,\ntalk to me!"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel2_Text_OhAnytimeYoudLike, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_007F:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ClayTunnel2_Event_FadeIn:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

ClayTunnel2_Movement_WorkerRide_Worker26:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
