#include "asm/field_script.inc"
#include "text/script/twist_mountain_6.h"

    ScriptEntry TwistMountain6_Bg_Ice
    ScriptEntry TwistMountain6_Init_Flags
    ScriptEntriesEnd

TwistMountain6_Bg_Ice:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a rock covered with ice.\nTouching it could make you freeze."
    InfoMessage TwistMountain6_Text_ItsRockCoveredIce, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

TwistMountain6_Init_Flags:
    FlagSet EVENT_FLAG_CLAY_TUNNEL_HIDE_WORKER_RIDE_TO_TUNNEL_3A
    FlagSet EVENT_FLAG_CLAY_TUNNEL_2_HIDE_WORKER_RIDE
    FlagSet EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_D
    FlagSet EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_F
    FlagSet EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_B
    FlagReset EVENT_FLAG_CLAY_TUNNEL_HIDE_WORKER_RIDE_TO_TUNNEL_2
    FlagReset EVENT_FLAG_CLAY_TUNNEL_HIDE_WORKER_RIDE_TO_TUNNEL_3B
    FlagReset EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_C
    FlagReset EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_E
    FlagReset EVENT_FLAG_CLAY_TUNNEL_3_HIDE_WORKER_RIDE_A
    VMHalt
    .balign 4, 0
