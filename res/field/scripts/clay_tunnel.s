#include "asm/field_script.inc"
#include "text/script/clay_tunnel.h"

    ScriptEntry ClayTunnel_Npc_WorkerDigHelp
    ScriptEntry ClayTunnel_Npc_WorkerDigA
    ScriptEntry ClayTunnel_Npc_WorkerDigB
    ScriptEntry ClayTunnel_Npc_WorkerRideToTunnel2
    ScriptEntry ClayTunnel_Npc_WorkerRideToTunnel3A
    ScriptEntry ClayTunnel_Npc_WorkerRideToTunnel3B
    ScriptEntry ClayTunnel_Event_FadeIn
    ScriptEntriesEnd

ClayTunnel_Npc_WorkerDigHelp:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Sigh! We've been digging and\ndigging, but...[f000]븁\u0000\nWait a minute! Do you have a Pokémon\nthat's learned Rock Smash?"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel_Text_SighWeveBeenDigging, 0, 0
    MessageWaitAdvance
    PokemonPartyHasMoveAny 0x8020, 249
    VMStackPush 0x8020
    VMStackPushConst 6
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0065
    // "Oh... It looks like none of your\nPokémon has learned Rock Smash..."
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel_Text_OhLooksLikeNone, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_01C6

L_0065:
    MessageWindowCloseAll
    ActorCommandExec 8, ClayTunnel_Movement_WorkerDigHelp_Worker26_1
    ActorCommandWait
    // "All right! We can break all the rocks\nif we work together![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel_Text_AllRightWeCan, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 8, ClayTunnel_Movement_WorkerDigHelp_Worker26_2
    VMSleep 5
    ActorCommandExec 7, ClayTunnel_Movement_WorkerDigHelp_Worker26_2
    ActorCommandExec 6, ClayTunnel_Movement_WorkerDigHelp_Worker26_2
    VMSleep 10
    FadeEx 3, 0, 16, 2
    FadeExWait
    ActorCommandWait
    ActorDelete 9
    ActorDelete 10
    ActorDelete 11
    ActorDelete 12
    ActorDelete 13
    ActorDelete 14
    ActorDelete 15
    ActorDelete 19
    ActorDelete 20
    ActorDelete 21
    VMSleep 60
    FadeEx 3, 16, 0, 2
    FadeExWait
    ActorCommandExec 8, ClayTunnel_Movement_WorkerDigHelp_Worker26_3
    VMSleep 5
    ActorCommandExec 7, ClayTunnel_Movement_WorkerDigHelp_Worker26_3
    VMSleep 5
    ActorCommandExec 6, ClayTunnel_Movement_WorkerDigHelp_Worker26_3
    ActorCommandWait
    // "Hooray! All right! Now, the tunnel\nis connected to Twist Mountain![f000]븁\u0000\nI'll call the guy who's in charge of\nthe cart and go home![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel_Text_HoorayAllRightNow, 1, 0
    MessageWindowCloseAll
    PlayerGetDirection 0x8010
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0128
    VMJump L_014A

L_0128:
    ActorCommandExec 8, ClayTunnel_Movement_WorkerDigHelp_Worker26_4
    VMSleep 12
    ActorCommandExec 6, ClayTunnel_Movement_WorkerDigHelp_Worker26_5
    ActorCommandExec 7, ClayTunnel_Movement_WorkerDigHelp_Worker26_6
    VMJump L_01B4

L_014A:
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_015D
    VMJump L_017F

L_015D:
    ActorCommandExec 8, ClayTunnel_Movement_WorkerDigHelp_Worker26_7
    ActorCommandExec 6, ClayTunnel_Movement_WorkerDigHelp_Worker26_8
    VMSleep 12
    ActorCommandExec 7, ClayTunnel_Movement_WorkerDigHelp_Worker26_9
    VMJump L_01B4

L_017F:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_0192
    VMJump L_01B4

L_0192:
    ActorCommandExec 8, ClayTunnel_Movement_WorkerDigHelp_Worker26_4
    VMSleep 12
    ActorCommandExec 6, ClayTunnel_Movement_WorkerDigHelp_Worker26_5
    ActorCommandExec 7, ClayTunnel_Movement_WorkerDigHelp_Worker26_6
    VMJump L_01B4

L_01B4:
    ActorCommandWait
    ActorDelete 8
    ActorDelete 7
    ActorDelete 6
    FlagSet EVENT_FLAG_CLAY_TUNNEL_HIDE_DIG_WORKERS

L_01C6:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ClayTunnel_Movement_WorkerDigHelp_Worker26_3:
    Move MOVEMENT_JUMP_UP_1_G8F, 2
    MoveEnd

ClayTunnel_Movement_WorkerDigHelp_Worker26_2:
    Move MOVEMENT_JUMP_UP_1_G8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_2F, 20
    MoveEnd

ClayTunnel_Movement_WorkerDigHelp_Worker26_4:
    Move MOVEMENT_WALK_DOWN_8F, 10
    MoveEnd

ClayTunnel_Movement_WorkerDigHelp_Worker26_6:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 10
    MoveEnd

ClayTunnel_Movement_WorkerDigHelp_Worker26_5:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 10
    MoveEnd

ClayTunnel_Movement_WorkerDigHelp_Worker26_7:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 10
    MoveEnd

ClayTunnel_Movement_WorkerDigHelp_Worker26_9:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_WALK_DOWN_8F, 10
    MoveEnd

ClayTunnel_Movement_WorkerDigHelp_Worker26_8:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_WALK_DOWN_8F, 10
    MoveEnd

ClayTunnel_Movement_WorkerDigHelp_Worker26_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

ClayTunnel_Npc_WorkerDigA:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Dig, dig! Dig, dig! Dig, dig!\nDig, dig! Dig, dig! Dig, dig!"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel_Text_DigDigDigDig, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ClayTunnel_Npc_WorkerDigB:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Dig, dig! Dig, dig! Dig, dig!\nDig, dig! Dig, dig! Dig, dig!"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel_Text_DigDigDigDig, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ClayTunnel_Npc_WorkerRideToTunnel2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh, Trainer!\nWant to ride this mining cart?"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel_Text_OhTrainerWantRide, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02CF
    // "Oh!\nLet's go by mining cart![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel_Text_OhLetsGoBy, 0, 0
    MessageWindowCloseAll
    FadeOutBlack
    ActorCommandExec 16, ClayTunnel_Movement_WorkerRideToTunnel2_Worker26
    FadeWait
    ActorCommandWait
    SEPlay SEQ_SE_SW_YACONROAD_01
    SEWait
    FlagSet EVENT_FLAG_CLAY_TUNNEL_HIDE_WORKER_RIDE_TO_TUNNEL_2
    FlagReset EVENT_FLAG_CLAY_TUNNEL_2_HIDE_WORKER_RIDE
    RTReserveScript SCRIPT_ID(ClayTunnel2_Event_FadeIn)
    MapChangeCore ZONE_CLAY_TUNNEL_2, 27, 0, 14, 2
    VMJump L_02DD

L_02CF:
    // "Oh! Anytime you'd like to ride it,\ntalk to me!"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel_Text_OhAnytimeYoudLike, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_02DD:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ClayTunnel_Npc_WorkerRideToTunnel3A:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh, Trainer!\nWant to ride this mining cart?"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel_Text_OhTrainerWantRide, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_034A
    // "Oh!\nLet's go by mining cart![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel_Text_OhLetsGoBy, 0, 0
    MessageWindowCloseAll
    FadeOutBlack
    ActorCommandExec 18, ClayTunnel_Movement_WorkerRideToTunnel3A_Worker26
    FadeWait
    ActorCommandWait
    SEPlay SEQ_SE_SW_YACONROAD_01
    SEWait
    FlagSet EVENT_FLAG_CLAY_TUNNEL_HIDE_WORKER_RIDE_TO_TUNNEL_3A
    FlagReset EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_A
    RTReserveScript SCRIPT_ID(ClayTunnel3_Event_FadeIn)
    MapChangeCore ZONE_CLAY_TUNNEL_3, 19, 0, 35, 1
    VMJump L_0358

L_034A:
    // "Oh! Anytime you'd like to ride it,\ntalk to me!"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel_Text_OhAnytimeYoudLike, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0358:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ClayTunnel_Npc_WorkerRideToTunnel3B:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh, Trainer!\nWant to ride this mining cart?"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel_Text_OhTrainerWantRide, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03C5
    // "Oh!\nLet's go by mining cart![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel_Text_OhLetsGoBy, 0, 0
    MessageWindowCloseAll
    FadeOutBlack
    ActorCommandExec 17, ClayTunnel_Movement_WorkerRideToTunnel2_Worker26
    FadeWait
    ActorCommandWait
    SEPlay SEQ_SE_SW_YACONROAD_01
    SEWait
    FlagSet EVENT_FLAG_CLAY_TUNNEL_HIDE_WORKER_RIDE_TO_TUNNEL_3B
    FlagReset EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_B
    RTReserveScript SCRIPT_ID(ClayTunnel3_Event_FadeIn)
    MapChangeCore ZONE_CLAY_TUNNEL_3, 56, 0, 84, 1
    VMJump L_03D3

L_03C5:
    // "Oh! Anytime you'd like to ride it,\ntalk to me!"
    ParentActorMessage MSGFILE_SCRIPT, ClayTunnel_Text_OhAnytimeYoudLike, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_03D3:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ClayTunnel_Event_FadeIn:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

ClayTunnel_Movement_WorkerRideToTunnel3A_Worker26:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

ClayTunnel_Movement_WorkerRideToTunnel2_Worker26:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
