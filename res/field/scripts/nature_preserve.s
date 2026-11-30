#include "asm/field_script.inc"
#include "text/script/nature_preserve.h"

    ScriptEntry NaturePreserve_Npc_HaxorusBattle
    ScriptEntry NaturePreserve_Npc_PilotReturn
    ScriptEntry NaturePreserve_Event_FadeIn
    ScriptEntriesEnd

NaturePreserve_Event_FadeIn:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    CallPlaceNameDisplay
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NaturePreserve_Npc_HaxorusBattle:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 612, 0
    // "Gwaooooogh!"
    ScreamMessage NaturePreserve_Text_Gwaooooogh, 2
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    WorkSetConst 0x8020, 0
    WorkOr 0x8020, 2
    WorkOr 0x8020, 128
    CallWildBattleEx 612, 60, 0, 0x8020
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_007E
    FlagSet EVENT_FLAG_NATURE_PRESERVE_HIDE_HAXORUS
    ActorDelete 1
    CallWildBattleEnd
    VMJump L_0080

L_007E:
    CallWildLose

L_0080:
    WildBattleGetResult 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_0097
    VMJump L_00A1

L_0097:
    FlagSet EVENT_FLAG_NATURE_PRESERVE_HAXORUS_ENCOUNTERED
    VMJump L_00D1

L_00A1:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_00C1
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_00C1
    VMJump L_00D1

L_00C1:
    // "The dark Haxorus vanished\ninto the preserve..."
    SystemMessage NaturePreserve_Text_DarkHaxorusVanishedInto, 2
    LastKeyWait
    SystemMessageClose
    VMJump L_00D1

L_00D1:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NaturePreserve_Npc_PilotReturn:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "It's a hop, skip, and a jump by my plane!\nWant to go back to Mistralton City?"
    ActorMessage MSGFILE_SCRIPT, NaturePreserve_Text_ItsHopSkipJump, 0, 2, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_012A
    // "OK! Let's hit the runway![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NaturePreserve_Text_OkLetsHitRunway, 0, 2, 0
    MessageWindowCloseAll
    FadeOutBlackQ
    FadeWait
    RTReserveScript SCRIPT_ID(MistraltonCity3_Event_FadeIn)
    MapChangeCore ZONE_MISTRALTON_CITY_3, 14, 0, 19, 1
    VMJump L_013A

L_012A:
    // "Roger!\nTalk to me when you're ready!"
    ActorMessage MSGFILE_SCRIPT, NaturePreserve_Text_RogerTalkWhenYoure, 0, 2, 0
    LastKeyWait
    MessageWindowCloseAll

L_013A:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
