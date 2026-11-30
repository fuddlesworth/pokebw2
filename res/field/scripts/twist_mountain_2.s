#include "asm/field_script.inc"
#include "text/script/twist_mountain_2.h"

    ScriptEntry TwistMountain2_Init_SeasonFlags
    ScriptEntry TwistMountain2_Npc_Worker
    ScriptEntry TwistMountain2_Npc_SnowWorker
    ScriptEntry TwistMountain2_Npc_Worker_2
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0

TwistMountain2_Init_SeasonFlags:
    RTCGetSeason 0x8020
    FlagSet EVENT_FLAG_TWIST_MOUNTAIN_2_HIDE_WORKER
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0037
    FlagReset EVENT_FLAG_TWIST_MOUNTAIN_2_HIDE_WORKER

L_0037:
    VMHalt

TwistMountain2_Npc_Worker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When you walk on snow,\nyour feet sink deeper than usual.[f000]븁\u0000\nThe sensation is so powerful\nand gripping!"
    ParentActorMessage MSGFILE_SCRIPT, TwistMountain2_Text_WhenWalkSnowFeet, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

TwistMountain2_Npc_SnowWorker:
    ActorsPauseAll
    RTCGetSeason 0x8020
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0088
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Whiteness of snow hides impurities,\nand blackness of night conceals worries."
    ParentActorMessage MSGFILE_SCRIPT, TwistMountain2_Text_WhitenessSnowHidesImpurities, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_009C

L_0088:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "In winter, snow piles up\nall over Twist Mountain.[f000]븁\u0000\nIt gets totally white!"
    ParentActorMessage MSGFILE_SCRIPT, TwistMountain2_Text_WinterSnowPilesUp, 0, 0
    LastKeyWait
    ActorMessageClose

L_009C:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

TwistMountain2_Npc_Worker_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Twist and twist, twisting mountain. ♪\nSpiraling up like a fountain. ♪"
    ParentActorMessage MSGFILE_SCRIPT, TwistMountain2_Text_TwistTwistTwistingMountain, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
