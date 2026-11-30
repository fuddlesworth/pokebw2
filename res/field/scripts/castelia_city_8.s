#include "asm/field_script.inc"
#include "text/script/castelia_city_8.h"

    ScriptEntry CasteliaCity8_Npc_Youngster
    ScriptEntry CasteliaCity8_Npc_VeteranM
    ScriptEntry CasteliaCity8_Npc_PilotLibertyGarden
    ScriptEntry CasteliaCity8_Event_ShowPlaceName
    ScriptEntriesEnd

CasteliaCity8_Event_ShowPlaceName:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    CallPlaceNameDisplay
    ActorCommandExec 255, CasteliaCity8_Movement_ShowPlaceName_Player
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity8_Npc_Youngster:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Liberty Garden, huh?[f000]븁\u0000\nA long time ago, an extremely rich\nperson hid a very amazing[f000]븀\u0000\nPokémon called Victini there!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity8_Text_LibertyGardenHuhLong, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity8_Npc_VeteranM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Ho ho! Trying to become stronger\nby misusing Victini's powers...[f000]븁\u0000\nTeam Plasma fell apart exactly because\nthey planned to do things like that!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity8_Text_HoHoTryingBecome, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity8_Npc_PilotLibertyGarden:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPushFlag EVENT_FLAG_0x01be
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00B2
    VMStackPushFlag EVENT_FLAG_CASTELIA_CITY_8_TALKED_TO_LIBERTY_GARDEN_PILOT
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_009E
    FlagSet EVENT_FLAG_CASTELIA_CITY_8_TALKED_TO_LIBERTY_GARDEN_PILOT
    // "It is small compared to a luxury liner.[f000]븁\u0000\nBut the size of a ship doesn't change the\nfeeling of adventure when you're out on[f000]븀\u0000\nthe open sea.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity8_Text_SmallComparedLuxuryLiner, 0, 0

L_009E:
    // "Would you like to go to Liberty Garden?"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity8_Text_WouldLikeGoLiberty, 0, 0
    YesNoWindow 0x8010
    VMJump L_00C0

L_00B2:
    // "Would you like to go\nto Liberty Garden again?"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity8_Text_WouldLikeGoLiberty_2, 0, 0
    YesNoWindow 0x8010

L_00C0:
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_010D
    // "Your timing is perfect.[f000]븁\u0000\nThe ship is about to leave.\nPlease get aboard the ship and wait.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity8_Text_TimingPerfectShipAbout, 0, 0
    MessageWindowCloseAll
    VMCall L_0129
    RTReserveScript SCRIPT_ID(LibertyGarden_Event_FadeIn)
    FlagSet EVENT_FLAG_0x01be
    FadeOutBlackQ
    FadeWait
    FieldClose
    Call3DDemo 10, 0
    FieldOpen
    MapChangeCore ZONE_LIBERTY_GARDEN, 295, 1, 748, 3
    VMJump L_0123

L_010D:
    // "If you'd like to go to Liberty Garden,\nplease let me know.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity8_Text_IfYoudLikeGo, 0, 0
    ActorMessageClose
    ActorCommandExec 1, CasteliaCity8_Movement_PilotLibertyGarden_Pilot
    ActorCommandWait

L_0123:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0129:
    WorkSetConst 0x8020, 0
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_014A
    PlayerSetSpecialSequence 1

L_014A:
    PlayerGetDirection 0x8020
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_016F
    ActorCommandExec 255, CasteliaCity8_Movement_PilotLibertyGarden_Player_1
    VMJump L_0198

L_016F:
    VMStackPush 0x8020
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0190
    ActorCommandExec 255, CasteliaCity8_Movement_PilotLibertyGarden_Player_2
    VMJump L_0198

L_0190:
    ActorCommandExec 255, CasteliaCity8_Movement_PilotLibertyGarden_Player_3

L_0198:
    ActorCommandWait
    WorkSetConst 0x8020, 0
    VMReturn
    .balign 4, 0

CasteliaCity8_Movement_PilotLibertyGarden_Pilot:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

CasteliaCity8_Movement_ShowPlaceName_Player:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity8_Movement_PilotLibertyGarden_Player_1:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 3
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

CasteliaCity8_Movement_PilotLibertyGarden_Player_2:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

CasteliaCity8_Movement_PilotLibertyGarden_Player_3:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
