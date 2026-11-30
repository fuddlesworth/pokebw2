#include "asm/field_script.inc"
#include "text/script/opelucid_city.h"

    ScriptEntry OpelucidCity_Sign_Town
    ScriptEntry OpelucidCity_Sign_DraydenHouse
    ScriptEntry OpelucidCity_Sign_BattleHouse
    ScriptEntry OpelucidCity_Sign_TrainerTips
    ScriptEntry OpelucidCity_Sign_Gym
    ScriptEntry OpelucidCity_Init_Setup
    ScriptEntry OpelucidCity_Init_PlaceNpcs
    ScriptEntry OpelucidCity_Trigger_IrisArrival
    ScriptEntry OpelucidCity_Init_DraydenGuide
    ScriptEntry OpelucidCity_Trigger_FollowDrayden
    ScriptEntry OpelucidCity_Trigger_ArriveAtGym
    ScriptEntry OpelucidCity_Trigger_ShadowTriadBattle
    ScriptEntry OpelucidCity_Npc_DraydenGymEntry
    ScriptEntry OpelucidCity_Npc_ZinzolinBattle
    ScriptEntry OpelucidCity_Npc_PlasmaGruntBattle
    ScriptEntry OpelucidCity_Npc_PlasmaGruntBattle_2
    ScriptEntry OpelucidCity_Npc_PlasmaGruntM
    ScriptEntry OpelucidCity_Npc_PlasmaGruntM_2
    ScriptEntry OpelucidCity_Npc_PlasmaGruntFBattle
    ScriptEntry OpelucidCity_Npc_PlasmaGruntF
    ScriptEntry OpelucidCity_Event_PlaneToDemo
    ScriptEntry OpelucidCity_Npc_Gentleman
    ScriptEntry OpelucidCity_Npc_BlackBelt
    ScriptEntry OpelucidCity_Npc_Youngster
    ScriptEntry OpelucidCity_Npc_GymFan
    ScriptEntry OpelucidCity_Npc_Worker
    ScriptEntry OpelucidCity_Npc_Artist
    ScriptEntry OpelucidCity_Npc_BackersM
    ScriptEntry OpelucidCity_Trigger_ReturnToGym
    ScriptEntry OpelucidCity_Event_AfterGym
    ScriptEntry OpelucidCity_Event_IceWorldCutscene
    ScriptEntry OpelucidCity_Init_Type3
    ScriptEntry OpelucidCity_Init_ReturnToGym
    ScriptEntry OpelucidCity_Npc_BgmNpc
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

L_00A2:
    VMStackPushFlag EVENT_FLAG_0x01bc
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00DD
    ObjInitWarpGPosition 4, 0, 0, 0
    ObjInitWarpGPosition 5, 0, 0, 0
    ObjInitWarpGPosition 6, 0, 0, 0
    ObjInitWarpGPosition 8, 0, 0, 0

L_00DD:
    VMReturn

OpelucidCity_Init_Type3:
    VMCall L_00A2
    VMCall L_025E
    VMHalt

OpelucidCity_Init_Setup:
    VMCall L_00A2
    GameGetVersion 0x8010
    VMStackPush 0x8010
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0116
    WorkSetConst EVENT_WORK_0x4020, 205
    VMJump L_011C

L_0116:
    WorkSetConst EVENT_WORK_0x4020, 151

L_011C:
    WorkSetConst 0x8024, 0
    TrainerCardGetSex 0x8024
    VMStackPush 0x8024
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0145
    WorkSetConst EVENT_WORK_0x4021, 231
    VMJump L_014B

L_0145:
    WorkSetConst EVENT_WORK_0x4021, 240

L_014B:
    WorkSetConst 0x8024, 0
    MemoryLinkCheckFlag 15, EVENT_WORK_LOCAL_0F
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_OPELUCID_CITY_AFTER_GYM
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_0x01ee
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_01A8
    FlagReset EVENT_FLAG_OPELUCID_CITY_HIDE_DRAYDEN_GYM_ENTRY
    FlagSet EVENT_FLAG_OPELUCID_CITY_2_HIDE_DRAYDEN_STORY
    WorkSetConst EVENT_WORK_OPELUCID_CITY_RETURN_TO_GYM_STATE, 1

L_01A8:
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_OPELUCID_CITY_AFTER_GYM
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_0x01ee
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_OPELUCID_CITY_2_HIDE_DRAYDEN_STORY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0209
    FlagSet EVENT_FLAG_OPELUCID_CITY_HIDE_DRAYDEN_GYM_ENTRY
    FlagSet EVENT_FLAG_OPELUCID_CITY_2_HIDE_DRAYDEN_STORY
    WorkSetConst EVENT_WORK_OPELUCID_CITY_RETURN_TO_GYM_STATE, 2

L_0209:
    VMCall L_0215
    FlagReset EVENT_FLAG_0x01ee
    VMHalt

L_0215:
    MemoryLinkCheckFlag 15, EVENT_WORK_LOCAL_0F
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_OPELUCID_CITY_AFTER_GYM
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_025C
    FlagSet EVENT_FLAG_OPELUCID_CITY_HIDE_DRAYDEN_GYM_ENTRY
    FlagReset EVENT_FLAG_OPELUCID_CITY_2_HIDE_DRAYDEN_STORY
    WorkSetConst EVENT_WORK_OPELUCID_CITY_RETURN_TO_GYM_STATE, 0

L_025C:
    VMReturn

L_025E:
    MemoryLinkCheckFlag 15, EVENT_WORK_LOCAL_0F
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_OPELUCID_CITY_AFTER_GYM
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_02BC
    VMStackPushFlag EVENT_FLAG_OPELUCID_CITY_HIDE_DRAYDEN_GYM_ENTRY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02AE
    ActorDelete 0

L_02AE:
    FlagSet EVENT_FLAG_OPELUCID_CITY_HIDE_DRAYDEN_GYM_ENTRY
    FlagReset EVENT_FLAG_OPELUCID_CITY_2_HIDE_DRAYDEN_STORY
    WorkSetConst EVENT_WORK_OPELUCID_CITY_RETURN_TO_GYM_STATE, 0

L_02BC:
    VMReturn

OpelucidCity_Init_PlaceNpcs:
    WorkSetConst 0x8025, 0
    GameGetVersion 0x8025
    VMStackPush EVENT_WORK_OPELUCID_CITY_IRIS_ARRIVAL_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_LT
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_02FB
    DebugPrint 9
    ActorSetGPosition 13, 432, 0, 160, 2

L_02FB:
    VMStackPush EVENT_WORK_OPELUCID_CITY_DRAYDEN_GUIDE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 22
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0334
    DebugPrint 0
    ActorSetGPosition 0, 418, 65535, 169, 1
    VMJump L_056F

L_0334:
    VMStackPush EVENT_WORK_OPELUCID_CITY_DRAYDEN_GUIDE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_036D
    DebugPrint 1
    ActorSetGPosition 0, 418, 0, 169, 1
    VMJump L_056F

L_036D:
    VMStackPush EVENT_WORK_OPELUCID_CITY_DRAYDEN_GUIDE_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 22
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_03A6
    DebugPrint 2
    ActorSetGPosition 0, 418, 0, 162, 1
    VMJump L_056F

L_03A6:
    VMStackPush EVENT_WORK_OPELUCID_CITY_DRAYDEN_GUIDE_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_03DF
    DebugPrint 3
    ActorSetGPosition 0, 418, 0, 162, 1
    VMJump L_056F

L_03DF:
    VMStackPush EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 22
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0424
    DebugPrint 4
    ActorSetGPosition 0, 419, 0, 164, 1
    ActorSetGPosition 19, 418, 0, 164, 1
    VMJump L_056F

L_0424:
    VMStackPush EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0469
    DebugPrint 5
    ActorSetGPosition 0, 419, 0, 162, 1
    ActorSetGPosition 19, 418, 0, 162, 1
    VMJump L_056F

L_0469:
    VMStackPush EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMStackPush EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE
    VMStackPushConst 6
    VMStackCmp CMP_LT
    VMStackPush 0x8025
    VMStackPushConst 22
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_04BE
    DebugPrint 6
    ActorSetGPosition 0, 424, 0, 175, 0
    ActorSetGPosition 5, 429, 65535, 179, 2
    VMJump L_056F

L_04BE:
    VMStackPush EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMStackPush EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE
    VMStackPushConst 6
    VMStackCmp CMP_LT
    VMStackPush 0x8025
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0507
    DebugPrint 7
    ActorSetGPosition 0, 424, 0, 175, 0
    VMJump L_056F

L_0507:
    VMStackPush EVENT_WORK_OPELUCID_CITY_SHADOW_TRIAD_BATTLE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_053C
    DebugPrint 8
    ActorSetGPosition 8, 442, 0, 175, 2
    ActorSetGPosition 0, 398, 0, 167, 0
    VMJump L_056F

L_053C:
    VMStackPush EVENT_WORK_OPELUCID_CITY_SHADOW_TRIAD_BATTLE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_GE
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_056F
    DebugPrint 9
    ActorSetGPosition 0, 418, 0, 162, 1

L_056F:
    MemoryLinkCheckFlag 15, EVENT_WORK_LOCAL_0F
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_OPELUCID_CITY_RETURN_TO_GYM_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 22
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_05CA
    ActorSetGPosition 0, 418, 65535, 168, 1
    VMJump L_0619

L_05CA:
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_OPELUCID_CITY_RETURN_TO_GYM_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8025
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0619
    ActorSetGPosition 0, 418, 0, 168, 1

L_0619:
    WorkSetConst 0x8025, 0
    VMHalt

OpelucidCity_Trigger_IrisArrival:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    ActorCommandExec 11, OpelucidCity_Movement_IrisArrival_Npc11_1
    ActorCommandWait
    ActorCommandExec 11, OpelucidCity_Movement_IrisArrival_Npc11_2
    ActorCommandWait
    WorkSub 0x8021, 2
    ActorWalkRoute 11, 0x8021, 0x8022, 0, 8, 1
    ActorCommandWait
    // "Iris: Yahoo! I haven't seen you since\nI ran into you in Castelia City![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_IrisYahooHaventSeen, 11, 0, 0
    // "Are you here to battle Grandpa?[f000]븁\u0000\nYep! Opelucid City's Gym Leader,\nDrayden, is my grandpa.[f000]븁\u0000\nWe're not really related, though![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_HereBattleGrandpaYep, 11, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 11, OpelucidCity_Movement_IrisArrival_Npc11_3
    ActorCommandWait
    // "Oh! The Gym is that way![f000]븁\u0000\nBefore challenging it,\nyou might want to go to Route 9![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_OhGymWayBefore, 11, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 11, OpelucidCity_Movement_IrisArrival_Npc11_2
    ActorCommandWait
    // "Still, your Pokémon really respect you![f000]븁\u0000\nI feel how much fun your Pokémon are\nhaving, even from inside their Poké Balls![f000]븁\u0000\nGood luck![f000]븁\u0000"
    // "Still, your Pokémon really respect you![f000]븁\u0000\nI feel how much fun they're having,\neven from inside their Poké Balls![f000]븁\u0000\nGood luck![f000]븁\u0000"
    ActorMessageGendered 1024, OpelucidCity_Text_StillPokemonReallyRespect, OpelucidCity_Text_StillPokemonReallyRespect_2, 11, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 11, 426, 0x8022, 0, 8, 0
    ActorCommandWait
    ActorDelete 11
    WorkSetConst EVENT_WORK_OPELUCID_CITY_IRIS_ARRIVAL_STATE, 1
    FlagSet EVENT_FLAG_OPELUCID_CITY_HIDE_IRIS_PASSERBY
    FlagSet EVENT_FLAG_ARRIVED_OPELUCID_CITY
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Init_DraydenGuide:
    ActorsPauseAll
    ActorWalkRoute 255, 405, 147, 0, 8, 0
    ActorCommandWait
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x1958000, 0, 0x918000, 24
    FlagReset EVENT_FLAG_OPELUCID_CITY_HIDE_DRAYDEN_GYM_ENTRY
    FlagSet EVENT_FLAG_OPELUCID_CITY_GYM_HIDE_DRAYDEN
    SEPlay SEQ_SE_KAIDAN
    ActorAdd 0
    SEWait
    ActorWalkRoute 0, 405, 145, 0, 8, 0
    VMSleep 8
    ActorCommandExec 255, OpelucidCity_Movement_DraydenGuide_Player_1
    ActorCommandWait
    EvCameraWait
    // "Drayden: I'll show you the way.\nFollow me.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenIllShowWay, 0, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 0, 406, 154, 4, 8, 0
    VMSleep 24
    ActorCommandExec 255, OpelucidCity_Movement_DraydenGuide_Player_2
    ActorCommandWait
    EvCameraMoveToDefault 24
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    WorkSetConst 0x8026, 0
    GameGetVersion 0x8026
    VMStackPush 0x8026
    VMStackPushConst 22
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0788
    ActorSetGPosition 0, 418, 65535, 169, 1
    VMJump L_07A7

L_0788:
    VMStackPush 0x8026
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_07A7
    ActorSetGPosition 0, 418, 0, 169, 1

L_07A7:
    WorkSetConst EVENT_WORK_OPELUCID_CITY_DRAYDEN_GUIDE_STATE, 2
    WorkSetConst 0x8026, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Trigger_FollowDrayden:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    // "This way.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_Way, 0, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 0, 418, 161, 4, 8, 0
    ActorCommandWait
    ActorCommandExec 0, OpelucidCity_Movement_FollowDrayden_Npc0
    ActorCommandWait
    WorkSetConst EVENT_WORK_OPELUCID_CITY_DRAYDEN_GUIDE_STATE, 3
    WorkSetConst EVENT_WORK_OPELUCID_CITY_2_DRAYDEN_STORY_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Trigger_ArriveAtGym:
    ActorsPauseAll
    // "We're here.\nOK! Come inside.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_WereHereOkCome, 0, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 0, 418, 160, 0, 8, 0
    ActorCommandWait
    WorkSetConst 0x8027, 0
    BMCreateHandleByGPosition 0x8027, 1, 418, 159
    BMHndAudioVisualAnimPlay 0x8027, 0
    BMHndAnimWait 0x8027
    ActorCommandExec 0, OpelucidCity_Movement_ArriveAtGym_Npc0
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 0
    SEWait
    BMHndAudioVisualAnimPlay 0x8027, 1
    BMHndAnimWait 0x8027
    BMReleaseHandle 0x8027
    WorkSetConst EVENT_WORK_OPELUCID_CITY_DRAYDEN_GUIDE_STATE, 4
    FlagReset EVENT_FLAG_OPELUCID_CITY_2_HIDE_DRAYDEN_STORY
    FlagSet EVENT_FLAG_OPELUCID_CITY_HIDE_DRAYDEN_GYM_ENTRY
    WorkSetConst 0x8027, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Event_PlaneToDemo:
    ActorsPauseAll
    // "What was that?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_What, 0, 5, 0
    MessageWindowCloseAll
    FadeOutBlackQ
    FadeWait
    WorkSetConst 0x8028, 0
    GameGetVersion 0x8028
    VMStackPush 0x8028
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_08B2
    FieldClose
    Call3DDemo 14, 0
    FieldOpen
    VMJump L_08BC

L_08B2:
    FieldClose
    Call3DDemo 15, 0
    FieldOpen

L_08BC:
    WorkSetConst 0x8028, 0
    FlagSet EVENT_FLAG_0x01bc
    FlagReset EVENT_FLAG_OPELUCID_CITY_HIDE_PLASMA_GRUNTS
    FlagReset EVENT_FLAG_OPELUCID_CITY_HIDE_ZINZOLIN
    FlagSet EVENT_FLAG_OPELUCID_CITY_HIDE_RESIDENTS
    FlagSet EVENT_FLAG_OPELUCID_CITY_3_HIDE_LINEBACKER
    FlagReset EVENT_FLAG_OPELUCID_CITY_3_HIDE_LINEBACKER_WHATS_HAPPENING
    MapReplaceSetEvent 0, 1, 1
    RTReserveScript SCRIPT_ID(OpelucidCity_Event_IceWorldCutscene)
    GameGetVersion 0x8023
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_090F
    MapChangeCore ZONE_OPELUCID_CITY, 418, 0, 162, 1
    VMJump L_091B

L_090F:
    MapChangeCore ZONE_OPELUCID_CITY, 418, 0, 164, 1

L_091B:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Event_IceWorldCutscene:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    GameGetVersion 0x8023
    ActorCommandExec 255, OpelucidCity_Movement_IceWorldCutscene_Player_1
    ActorCommandWait
    EvCameraInit
    EvCameraUnbind
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_096A
    EvCameraMoveTo 9688, 0, 0xed000, 0x1a28000, 0, 0xa28000, 1
    VMJump L_0982

L_096A:
    EvCameraMoveTo 9688, 0, 0xed000, 0x1a28000, 0, 0xa48000, 1

L_0982:
    EvCameraWait
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_09A9
    ActorSetGPosition 255, 419, 0, 162, 1
    VMJump L_09B5

L_09A9:
    ActorSetGPosition 255, 419, 0, 164, 1

L_09B5:
    // "This world of ice...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_WorldIce, 0, 5, 0
    MessageWindowCloseAll
    GameGetVersion 0x8023
    VMCall L_0D6C
    // "Haxorus!\nUse Dragon Tail![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_HaxorusUseDragonTail, 0, 5, 0
    MessageWindowCloseAll
    PVPlay 612, 0
    // "Rarh raaaah!"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_RarhRaaaah, 251, 6, 0
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 251, OpelucidCity_Movement_IceWorldCutscene_Npc251_1
    VMSleep 2
    SEPlay SEQ_SE_W121_01
    ActorCommandWait
    SEWait
    ActorCommandExec 251, OpelucidCity_Movement_IceWorldCutscene_Npc251_2
    ActorCommandWait
    VMSleep 8
    ActorCommandExec 19, OpelucidCity_Movement_IceWorldCutscene_Npc251_2
    ActorCommandExec 0, OpelucidCity_Movement_IrisArrival_Npc11_1
    ActorCommandWait
    // "That's enough, Haxorus![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_ThatsEnoughHaxorus, 0, 5, 0
    MessageWindowCloseAll
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0A5C
    ActorWalkRoute 251, 419, 163, 4, 8, 1
    VMJump L_0A6A

L_0A5C:
    ActorWalkRoute 251, 419, 165, 4, 8, 1

L_0A6A:
    ActorCommandWait
    VMCall L_0E10
    // "Not only did the ice stay unbroken,\nthere's not even a scratch on it![f000]븀\u0000\nWhat's going on?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_NotOnlyDidIce, 0, 5, 0
    MessageWindowCloseAll
    // "???: I don't think that's going to work.[f000]븁\u0000"
    InfoMessage OpelucidCity_Text_DontThinkThatsGoing, 2
    MessageWindowCloseAll
    BGMPlay SEQ_BGM_E_7_SAGE
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0AF4
    ActorSetGPosition 2, 419, 0, 169, 0
    ActorSetGPosition 1, 419, 0, 170, 0
    ActorSetGPosition 4, 419, 0, 171, 0
    ActorWalkRoute 2, 417, 164, 4, 8, 1
    ActorWalkRoute 1, 418, 164, 4, 8, 1
    ActorWalkRoute 4, 419, 164, 4, 8, 1
    ActorCommandWait
    VMJump L_0B44

L_0AF4:
    ActorSetGPosition 2, 419, 0, 171, 0
    ActorSetGPosition 1, 419, 0, 172, 0
    ActorSetGPosition 4, 419, 0, 173, 0
    ActorWalkRoute 2, 417, 166, 4, 8, 1
    ActorWalkRoute 1, 418, 166, 4, 8, 1
    ActorWalkRoute 4, 419, 166, 4, 8, 1
    ActorCommandWait

L_0B44:
    ActorCommandExec 2, OpelucidCity_Movement_DraydenGuide_Player_1
    ActorCommandExec 1, OpelucidCity_Movement_DraydenGuide_Player_1
    ActorCommandExec 4, OpelucidCity_Movement_DraydenGuide_Player_1
    ActorCommandWait
    // "Drayden: I remember you from N's Castle.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenRememberFromNs, 0, 5, 0
    MessageWindowCloseAll
    ActorCommandExec 1, OpelucidCity_Movement_IceWorldCutscene_Npc1
    ActorCommandWait
    // "Zinzolin: It's bitter cold.[f000]븁\u0000\nI'm shivering.\nI'm suffering, but I'm alive![f000]븁\u0000\nIt's what the essence of life feels like!\nIt's proof of my existence![f000]븁\u0000\nBut that's enough of philosophy.\nHere are the facts for your admiration:[f000]븁\u0000\nThis ice was specially created by\nTeam Plasma's technology.[f000]븁\u0000\nAs long as we have our secret weapon,\nyou'll never be able[f000]븀\u0000\nto melt or break this ice![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_ZinzolinItsBitterCold, 1, 4, 0
    MessageWindowCloseAll
    // "Let me explain our purpose here.[f000]븁\u0000\nDrayden, hand over the DNA Splicers![f000]븁\u0000\nOpelucid City is a city where the\npast and the future are entwined.[f000]븁\u0000\nCould there be a more perfect place\nfor the splicers that connect the[f000]븀\u0000\nseparated Pokémon?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_LetExplainOurPurpose, 1, 4, 0
    MessageWindowCloseAll
    // "Drayden: Do you think someone\nwho knows what you did two years[f000]븀\u0000\nago will just hand them over quietly?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenThinkSomeoneWho, 0, 5, 0
    MessageWindowCloseAll
    // "Zinzolin: Humph.\nThat's what I thought you'd say.[f000]븁\u0000\nAt this point, I'd like to threaten\nyou with another volley of ice,[f000]븀\u0000\nbut we can't use it for a moment...[f000]븁\u0000\nSigh. It won't be enjoyable in this cold,\nbut I guess we'll just search for them.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_ZinzolinHumphThatsWhat, 1, 4, 0
    MessageWindowCloseAll
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0BF3
    ActorWalkRoute 2, 419, 171, 4, 8, 1
    ActorWalkRoute 1, 419, 172, 4, 8, 1
    ActorWalkRoute 4, 419, 173, 4, 8, 1
    ActorCommandWait
    VMJump L_0C1F

L_0BF3:
    ActorWalkRoute 2, 419, 173, 4, 8, 1
    ActorWalkRoute 1, 419, 174, 4, 8, 1
    ActorWalkRoute 4, 419, 175, 4, 8, 1
    ActorCommandWait

L_0C1F:
    BGMChangeMap
    ActorDelete 1
    // "Drayden: Those foul villains![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenThoseFoulVillains, 0, 5, 0
    ActorCommandExec 19, OpelucidCity_Movement_IrisArrival_Npc11_2
    ActorCommandExec 0, OpelucidCity_Movement_IrisArrival_Npc11_3
    ActorCommandWait
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000!\nI want you to help me![f000]븁\u0000\nWe're going to drive Team Plasma\nout of Opelucid City![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_WantHelpWereGoing, 0, 5, 0
    MessageWindowCloseAll
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0C7B
    ActorWalkRoute 0, 421, 171, 1, 8, 1
    VMJump L_0C89

L_0C7B:
    ActorWalkRoute 0, 420, 170, 1, 8, 1

L_0C89:
    VMSleep 16
    ActorCommandExec 19, OpelucidCity_Movement_DraydenGuide_Player_2
    ActorCommandWait
    ActorSetGPosition 0, 424, 0, 175, 0
    ActorSetGPosition 2, 430, 0, 168, 1
    ActorSetGPosition 4, 424, 0, 145, 1
    VMStackPush 0x8023
    VMStackPushConst 22
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0CDA
    ActorSetGPosition 5, 429, 65535, 179, 2

L_0CDA:
    BGMPlay SEQ_BGM_E_C08_ICE
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0D03
    ActorSetGPosition 255, 418, 0, 162, 1
    VMJump L_0D0F

L_0D03:
    ActorSetGPosition 255, 418, 0, 164, 1

L_0D0F:
    ActorCommandExec 255, OpelucidCity_Movement_IceWorldCutscene_Player_2
    ActorCommandWait
    EvCameraMoveToDefault 1
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    ActorDelete 19
    WorkSetConst EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE, 2
    FlagSet EVENT_FLAG_OPELUCID_CITY_HIDE_ZINZOLIN
    FlagSet EVENT_FLAG_OPELUCID_CITY_HIDE_ICE_WORLD_ACTOR
    FlagSet EVENT_FLAG_OPELUCID_CITY_ICE_WORLD_ACTIVE
    FlagReset EVENT_FLAG_OPELUCID_CITY_2_DRAYDEN_STORY_ACTIVE
    HollowRivalSetValue 1, 25
    BGMAmbienceResume
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Npc1:
    Move MOVEMENT_STAY_WALK_LEFT_16F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_16F, 1
    Move MOVEMENT_STAY_WALK_LEFT_16F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

L_0D6C:
    GameGetVersion 0x8023
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0DA1
    SpecialPokemonJump 0, 419, 0, 163, 3, 8
    SpecialPokemonAppear 0, 419, 0, 163
    VMJump L_0DB9

L_0DA1:
    SpecialPokemonJump 0, 419, 0, 165, 3, 8
    SpecialPokemonAppear 0, 419, 0, 165

L_0DB9:
    SpecialPokemonWaitFrame 0
    FadeEx 12, 0, 16, 2
    FadeExWait
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0DF0
    ActorNew 419, 163, 1, 251, 322, 0
    VMJump L_0DFE

L_0DF0:
    ActorNew 419, 165, 1, 251, 322, 0

L_0DFE:
    FadeEx 12, 16, 0, 2
    FadeExWait
    SpecialPokemonWaitAnimEnd 0
    VMReturn

L_0E10:
    GameGetVersion 0x8023
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0E37
    SpecialPokemonAppear 1, 419, 0, 163
    VMJump L_0E41

L_0E37:
    SpecialPokemonAppear 1, 419, 0, 165

L_0E41:
    SpecialPokemonWaitFrame 1
    FadeEx 12, 0, 16, 2
    FadeExWait
    ActorDelete 251
    FadeEx 12, 16, 0, 2
    FadeExWait
    SpecialPokemonWaitAnimEnd 1
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0E8C
    SpecialPokemonJump 1, 419, 3, 163, 3, 8
    VMJump L_0E9A

L_0E8C:
    SpecialPokemonJump 1, 419, 3, 165, 3, 8

L_0E9A:
    VMReturn

OpelucidCity_Movement_IceWorldCutscene_Player_1:
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Player_2:
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Npc251_1:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WAIT_4F, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WAIT_4F, 1
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WAIT_4F, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_WAIT_4F, 1
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_WAIT_4F, 1
    MoveEnd

L_0ED8:
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 404
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 145
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0F1B
    ActorCommandExec 0, OpelucidCity_Movement_IrisArrival_Npc11_3
    VMSleep 4
    ActorCommandExec 255, OpelucidCity_Movement_IrisArrival_Npc11_2
    VMJump L_0F83

L_0F1B:
    VMStackPush 0x8021
    VMStackPushConst 406
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 145
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0F58
    ActorCommandExec 0, OpelucidCity_Movement_IrisArrival_Npc11_2
    VMSleep 4
    ActorCommandExec 255, OpelucidCity_Movement_IrisArrival_Npc11_3
    VMJump L_0F83

L_0F58:
    VMStackPush 0x8021
    VMStackPushConst 405
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 146
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0F83
    ActorCommandExec 255, OpelucidCity_Movement_DraydenGuide_Player_1

L_0F83:
    ActorCommandWait
    // "Drayden: You're even better than I\nhoped. Thanks to you, we drove them off.[f000]븁\u0000\nI'm grateful to your Pokémon, also.[f000]븁\u0000\nAfter all that, the least I can do\nis heal them with this medicine.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenYoureEvenBetter, 0, 1, 0
    MessageWindowCloseAll
    SEPlay SEQ_SE_RECOVERY
    SEWait
    PokemonPartyRecoverAll
    // "Wait here a moment.\nI'll be right back.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_WaitHereMomentIll, 0, 1, 0
    MessageWindowCloseAll
    GameGetVersion 0x8023
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0FCE
    ActorCommandExec 0, OpelucidCity_Movement_IceWorldCutscene_Npc0_1
    VMJump L_0FD6

L_0FCE:
    ActorCommandExec 0, OpelucidCity_Movement_IceWorldCutscene_Npc0_2

L_0FD6:
    VMSleep 4
    VMStackPush 0x8021
    VMStackPushConst 405
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0FF5
    ActorCommandExec 255, OpelucidCity_Movement_DraydenGuide_Player_1

L_0FF5:
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 0
    SEWait
    VMSleep 8
    SEPlay SEQ_SE_KAIDAN
    ActorAdd 0
    SEWait
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1030
    ActorCommandExec 0, OpelucidCity_Movement_IceWorldCutscene_Npc0_3
    VMJump L_1038

L_1030:
    ActorCommandExec 0, OpelucidCity_Movement_IceWorldCutscene_Npc0_4

L_1038:
    ActorCommandWait
    VMStackPush 0x8021
    VMStackPushConst 404
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 145
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_1079
    ActorCommandExec 0, OpelucidCity_Movement_IrisArrival_Npc11_3
    VMSleep 4
    ActorCommandExec 255, OpelucidCity_Movement_IrisArrival_Npc11_2
    ActorCommandWait
    VMJump L_10B2

L_1079:
    VMStackPush 0x8021
    VMStackPushConst 406
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 145
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_10B2
    ActorCommandExec 0, OpelucidCity_Movement_IrisArrival_Npc11_2
    VMSleep 4
    ActorCommandExec 255, OpelucidCity_Movement_IrisArrival_Npc11_3
    ActorCommandWait

L_10B2:
    WordSetPlayerName 0
    // "Harrumph...[f000]븁\u0000\nThat's a new record for\nmaking it there and back.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_HarrumphThatsNewRecord, 0, 1, 0
    // "Look, [f000]Ā\u0001\u0000.\nThese are the DNA Splicers![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_LookTheseDnaSplicers, 0, 1, 0
    MessageWindowCloseAll
    SEPlay SEQ_SE_W234_HIKARI
    FieldEffect ITEM_DNA_SPLICERS_FUSE
    SEWait
    // "This is what they were after![f000]븁\u0000\nWe're really fortunate Team Plasma\ndidn't get their hands on them![f000]븁\u0000\nI don't know what their goal is, but I'm\nsure they're planning something wicked.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_WhatTheyWereAfter, 0, 1, 0
    MessageWindowCloseAll
    ActorAdd 8
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1110
    ActorSetGPosition 8, 403, 0, 147, 1
    VMJump L_111C

L_1110:
    ActorSetGPosition 8, 404, 0, 148, 1

L_111C:
    ActorCommandExec 8, OpelucidCity_Movement_IceWorldCutscene_Npc8_1
    ActorCommandWait
    BGMPlay SEQ_BGM_DARK_TRINITY
    VMStackPush 0x8021
    VMStackPushConst 405
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 146
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_1163
    ActorCommandExec 0, OpelucidCity_Movement_IrisArrival_Npc11_1
    ActorCommandExec 255, OpelucidCity_Movement_IceWorldCutscene_Player_3
    VMJump L_1175

L_1163:
    ActorCommandExec 255, OpelucidCity_Movement_IceWorldCutscene_Player_3
    ActorCommandExec 0, OpelucidCity_Movement_IceWorldCutscene_Player_3
    ActorCommandWait

L_1175:
    // "Shadow Triad: As we suspected...\nThe hiding place was in the Gym.[f000]븁\u0000\nWell thought out.\nIf Drayden isn't there, we can't get in.[f000]븁\u0000\nIf he is there, he's the strongest\nguard we could possibly face.[f000]븁\u0000\nIt also explains why the\nPokémon Gym was remodeled.[f000]븁\u0000\nWhatever.\nThe DNA Splicers are in our hands now.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_ShadowTriadWeSuspected, 8, 2, 0
    MessageWindowCloseAll
    // "Drayden: It's beyond my imagination to\nthink you'd use one of the Seven Sages[f000]븀\u0000\nto find out where the splicers were![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenItsBeyondImagination, 0, 1, 0
    MessageWindowCloseAll
    // "Shadow Triad: Now you know, then.[f000]븁\u0000\nWe will accomplish our goals,\nno matter what the cost.[f000]븁\u0000\nWe don't have the ability to captivate\nthe hearts of others like Lord N does.[f000]븁\u0000\nInstead, we will bend people\nto our will with brute force.[f000]븀\u0000\nTwo years was a surprisingly long wait.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_ShadowTriadNowKnow, 8, 2, 0
    MessageWindowCloseAll
    ActorAdd 9
    ActorAdd 10
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_11D8
    ActorSetGPosition 9, 408, 0, 145, 2
    ActorSetGPosition 10, 408, 0, 146, 2
    VMJump L_11F0

L_11D8:
    ActorSetGPosition 9, 403, 0, 147, 3
    ActorSetGPosition 10, 408, 0, 147, 2

L_11F0:
    ActorCommandExec 9, OpelucidCity_Movement_IceWorldCutscene_Npc8_1
    ActorCommandExec 10, OpelucidCity_Movement_IceWorldCutscene_Npc8_1
    ActorCommandWait
    VMSleep 40
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1237
    ActorCommandExec 8, OpelucidCity_Movement_IceWorldCutscene_Npc8_2
    ActorCommandExec 9, OpelucidCity_Movement_IceWorldCutscene_Npc9_1
    ActorCommandExec 10, OpelucidCity_Movement_IceWorldCutscene_Npc10_1
    VMJump L_124F

L_1237:
    ActorCommandExec 8, OpelucidCity_Movement_IceWorldCutscene_Npc8_3
    ActorCommandExec 9, OpelucidCity_Movement_IceWorldCutscene_Npc9_2
    ActorCommandExec 10, OpelucidCity_Movement_IceWorldCutscene_Npc10_2

L_124F:
    ActorCommandWait
    ActorDelete 9
    ActorDelete 10
    ActorCommandWait
    VMStackPush 0x8021
    VMStackPushConst 405
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1278
    ActorCommandExec 255, OpelucidCity_Movement_DraydenGuide_Player_1
    ActorCommandWait

L_1278:
    // "Drayden: If they've been stolen from us,\nwe'll just have to take them back![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenIfTheyveBeen, 0, 1, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    GameGetVersion 0x8023
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMStackPush 0x8021
    VMStackPushConst 405
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_12C1
    ActorCommandExec 0, OpelucidCity_Movement_IceWorldCutscene_Npc0_5
    VMJump L_134E

L_12C1:
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMStackPush 0x8021
    VMStackPushConst 405
    VMStackCmp CMP_NE
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_12F2
    ActorCommandExec 0, OpelucidCity_Movement_IceWorldCutscene_Npc0_6
    VMJump L_134E

L_12F2:
    VMStackPush 0x8023
    VMStackPushConst 22
    VMStackCmp CMP_EQ
    VMStackPush 0x8021
    VMStackPushConst 405
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_1323
    ActorCommandExec 0, OpelucidCity_Movement_IceWorldCutscene_Npc0_7
    VMJump L_134E

L_1323:
    VMStackPush 0x8023
    VMStackPushConst 22
    VMStackCmp CMP_EQ
    VMStackPush 0x8021
    VMStackPushConst 405
    VMStackCmp CMP_NE
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_134E
    ActorCommandExec 0, OpelucidCity_Movement_IceWorldCutscene_Npc0_8

L_134E:
    VMStackPush 0x8021
    VMStackPushConst 405
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_136D
    VMSleep 20
    ActorCommandExec 255, OpelucidCity_Movement_DraydenGuide_Player_2

L_136D:
    ActorCommandWait
    ActorSetGPosition 0, 398, 0, 167, 0
    ActorSetMoveCode 0, 5
    ActorSetGPosition 8, 442, 0, 175, 2
    BGMChangeMap
    WorkSetConst EVENT_WORK_OPELUCID_CITY_SHADOW_TRIAD_BATTLE_STATE, 1
    FlagSet EVENT_FLAG_OPELUCID_CITY_HIDE_SHADOW_TRIAD_ICE_WORLD
    VMReturn
    .balign 4, 0

OpelucidCity_Movement_IceWorldCutscene_Npc0_2:
    Move MOVEMENT_WALK_UP_4F, 1
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Npc0_4:
    Move MOVEMENT_WALK_DOWN_4F, 1
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Npc0_1:
    Move MOVEMENT_WALK_UP_4F, 1
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Npc0_3:
    Move MOVEMENT_WALK_DOWN_4F, 1
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Player_3:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Npc8_1:
    Move MOVEMENT_CLEAR_FACE_DIRECTION_LOCK_FLAG, 1
    Move MOVEMENT_ANIM_WAIT_END_INIT12_ANIM_WAIT_END_STOP, 1
    MoveEnd

OpelucidCity_Movement_ShadowTriadBattle_Npc8:
    Move MOVEMENT_ANIM_WAIT_END_INIT12_ANIM_WAIT_END, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Npc8_3:
    Move MOVEMENT_WALK_DOWN_4F, 2
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_DOWN_4F, 2
    Move MOVEMENT_WALK_UP_6F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_FACE_LEFT, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_WALK_UP_6F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_4F, 5
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Npc9_2:
    Move MOVEMENT_WALK_DOWN_4F, 9
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Npc10_2:
    Move MOVEMENT_WALK_RIGHT_4F, 6
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Npc0_8:
    Move MOVEMENT_WALK_DOWN_4F, 5
    Move MOVEMENT_WALK_LEFT_4F, 3
    Move MOVEMENT_WALK_DOWN_4F, 4
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Npc0_7:
    Move MOVEMENT_WALK_LEFT_4F, 3
    Move MOVEMENT_WALK_DOWN_4F, 5
    Move MOVEMENT_WALK_DOWN_4F, 4
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Npc8_2:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_WALK_UP_6F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_RIGHT_4F, 3
    Move MOVEMENT_WALK_UP_6F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_4F, 3
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_WALK_UP_6F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Npc9_1:
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_RIGHT_4F, 3
    Move MOVEMENT_WALK_UP_6F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_4F, 3
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Npc10_1:
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_RIGHT_4F, 5
    Move MOVEMENT_WALK_UP_6F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_4F, 2
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Npc0_5:
    Move MOVEMENT_WALK_RIGHT_4F, 2
    Move MOVEMENT_WALK_DOWN_4F, 3
    Move MOVEMENT_WALK_UP_6F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_4F, 3
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_DOWN_4F, 2
    Move MOVEMENT_WALK_UP_6F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Npc0_6:
    Move MOVEMENT_WALK_DOWN_4F, 4
    Move MOVEMENT_FACE_RIGHT, 1
    Move MOVEMENT_WALK_RIGHT_4F, 2
    Move MOVEMENT_WALK_UP_6F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_4F, 3
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_DOWN_4F, 2
    Move MOVEMENT_WALK_UP_6F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

OpelucidCity_Npc_BgmNpc:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    BGMPlay SEQ_BGM_DARK_TRINITY
    VMCall L_15B7
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Trigger_ShadowTriadBattle:
    ActorsPauseAll
    BGMPlay SEQ_BGM_DARK_TRINITY
    PlayerGetGPosition 0x8021, 0x8022
    PlayerGetDirection 0x8020
    WorkAdd 0x8021, 1
    ActorWalkRoute 8, 0x8021, 0x8022, 4, 4, 1
    ActorCommandWait
    VMStackPush 0x8020
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_15AB
    ActorCommandExec 255, OpelucidCity_Movement_IrisArrival_Npc11_2
    ActorCommandWait

L_15AB:
    VMCall L_15B7
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_15B7:
    // "Shadow Triad: Heh heh...[f000]븁\u0000\nYou don't really think you can take\nthe DNA Splicers back, do you?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_ShadowTriadHehHeh, 8, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_TEAM_PLASMA_SHADOW_4, 0, 0
    VMCall L_1EF9
    PlayerGetGPosition 0x8021, 0x8022
    // "Shadow Triad: Awww. How unlucky.[f000]븁\u0000\nI don't happen to be the one\nholding the DNA Splicers.[f000]븁\u0000\nI was just buying time\nfor the others to escape.[f000]븀\u0000\nCheerio, bye-bye, whatever.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_ShadowTriadAwwwHow, 8, 0, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8022
    VMStackPushConst 177
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1612
    ActorSetGPosition 0, 431, 0, 176, 3
    VMJump L_1624

L_1612:
    WorkAdd 0x8022, 1
    ActorSetGPosition 0, 431, 0, 0x8022, 3

L_1624:
    ActorSetMoveCode 0, 0
    PlayerGetGPosition 0x8021, 0x8022
    WorkCmpConst 0x8022, 173
    VMJumpIf CMP_EQ, L_1643
    VMJump L_1651

L_1643:
    ActorCommandExec 0, OpelucidCity_Movement_ShadowTriadBattle_Npc0_1
    VMJump L_16D5

L_1651:
    WorkCmpConst 0x8022, 174
    VMJumpIf CMP_EQ, L_1664
    VMJump L_1672

L_1664:
    ActorCommandExec 0, OpelucidCity_Movement_ShadowTriadBattle_Npc0_2
    VMJump L_16D5

L_1672:
    WorkCmpConst 0x8022, 175
    VMJumpIf CMP_EQ, L_1685
    VMJump L_1693

L_1685:
    ActorCommandExec 0, OpelucidCity_Movement_ShadowTriadBattle_Npc0_3
    VMJump L_16D5

L_1693:
    WorkCmpConst 0x8022, 176
    VMJumpIf CMP_EQ, L_16A6
    VMJump L_16B4

L_16A6:
    ActorCommandExec 0, OpelucidCity_Movement_ShadowTriadBattle_Npc0_4
    VMJump L_16D5

L_16B4:
    WorkCmpConst 0x8022, 177
    VMJumpIf CMP_EQ, L_16C7
    VMJump L_16D5

L_16C7:
    ActorCommandExec 0, OpelucidCity_Movement_ShadowTriadBattle_Npc0_3
    VMJump L_16D5

L_16D5:
    VMSleep 16
    ActorCommandExec 8, OpelucidCity_Movement_ShadowTriadBattle_Npc8
    ActorCommandWait
    ActorDelete 8
    BGMChangeMap
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 441
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_1712
    ActorWalkRoute 255, 440, 0x8022, 4, 8, 0
    ActorCommandWait

L_1712:
    VMStackPush 0x8022
    VMStackPushConst 177
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_173B
    ActorCommandExec 0, OpelucidCity_Movement_DraydenGuide_Player_2
    ActorCommandExec 255, OpelucidCity_Movement_DraydenGuide_Player_1
    VMJump L_174B

L_173B:
    ActorCommandExec 0, OpelucidCity_Movement_DraydenGuide_Player_1
    ActorCommandExec 255, OpelucidCity_Movement_DraydenGuide_Player_2

L_174B:
    ActorCommandWait
    WordSetPlayerName 0
    VMStackPush 0x8022
    VMStackPushConst 177
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1775
    // "Drayden: Oh no! Ah! No![f000]븁\u0000\nNo, no, it's not your fault, [f000]Ā\u0001\u0000.\nYou were impressive![f000]븁\u0000\nIt's me who's let everybody down.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenOhNoAh, 0, 3, 0
    VMJump L_1781

L_1775:
    // "Drayden: Oh no! Ah! No![f000]븁\u0000\nNo, no, it's not your fault, [f000]Ā\u0001\u0000.\nYou were impressive![f000]븁\u0000\nIt's me who's let everybody down.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenOhNoAh, 0, 4, 0

L_1781:
    MessageWindowCloseAll
    MEPlay SEQ_ME_CALL
    // "The Xtransceiver is ringing."
    SystemMessage OpelucidCity_Text_XtransceiverRinging, 2
    MEWait
    SystemMessageClose
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000 picked up the Xtransceiver.[f000]븁\u0000"
    SystemMessage OpelucidCity_Text_PickedUpXtransceiver, 2
    SystemMessageClose
    FadeOutBlackQ
    FadeWait
    CallXTransceiver 5, 0
    FadeInBlackQ
    FadeWait
    VMStackPush 0x8022
    VMStackPushConst 177
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_17CF
    // "Drayden: Augh!\nIf there were only two of me![f000]븁\u0000\nThen I could protect the town\nand chase after them, too![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenAughIfThere, 0, 3, 0
    VMJump L_17DB

L_17CF:
    // "Drayden: Augh!\nIf there were only two of me![f000]븁\u0000\nThen I could protect the town\nand chase after them, too![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenAughIfThere, 0, 4, 0

L_17DB:
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    SEPlay SEQ_SE_KAIDAN
    ActorNew 446, 175, 2, 251, 223, 0
    SEWait
    BGMPlay SEQ_BGM_E_CHEREN
    ActorCommandExec 0, OpelucidCity_Movement_IrisArrival_Npc11_2
    ActorCommandExec 255, OpelucidCity_Movement_IrisArrival_Npc11_2
    ActorCommandWait
    ActorWalkRoute 251, 442, 0x8022, 4, 4, 0
    ActorCommandWait
    VMStackPush 0x8022
    VMStackPushConst 175
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_183A
    ActorCommandExec 251, OpelucidCity_Movement_IrisArrival_Npc11_3
    ActorCommandWait

L_183A:
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    VMStackPush 0x8022
    VMStackPushConst 177
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1865
    // "Cheren: [f000]Ā\u0001\u0000.\nDrayden, glad to see you're safe as well.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_CherenDraydenGladSee, 251, 6, 0
    VMJump L_1871

L_1865:
    // "Cheren: [f000]Ā\u0001\u0000.\nDrayden, glad to see you're safe as well.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_CherenDraydenGladSee, 251, 5, 0

L_1871:
    MessageWindowCloseAll
    VMStackPush 0x8022
    VMStackPushConst 177
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1898
    // "Drayden: Hello, Cheren.\nYou have certainly grown.[f000]븁\u0000\nI hear you filled in for Lenora by\nbecoming the Gym Leader in[f000]븀\u0000\nAspertia City.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenHelloCherenHave, 0, 3, 0
    VMJump L_18A4

L_1898:
    // "Drayden: Hello, Cheren.\nYou have certainly grown.[f000]븁\u0000\nI hear you filled in for Lenora by\nbecoming the Gym Leader in[f000]븀\u0000\nAspertia City.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenHelloCherenHave, 0, 4, 0

L_18A4:
    MessageWindowCloseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    VMStackPush 0x8022
    VMStackPushConst 177
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_18D1
    // "Cheren: Thanks.\nWe should save catching up for later.[f000]븁\u0000\nI have a good idea of where\nTeam Plasma is hiding.[f000]븁\u0000\nThe place with the lowest temperature\nin the Unova region right now is[f000]븀\u0000\nan area close to Humilau City.[f000]븁\u0000\nDrayden, please protect Opelucid City.\n[f000]Ā\u0001\u0001 and I will find Team Plasma![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_CherenThanksWeShould, 251, 6, 0
    VMJump L_18DD

L_18D1:
    // "Cheren: Thanks.\nWe should save catching up for later.[f000]븁\u0000\nI have a good idea of where\nTeam Plasma is hiding.[f000]븁\u0000\nThe place with the lowest temperature\nin the Unova region right now is[f000]븀\u0000\nan area close to Humilau City.[f000]븁\u0000\nDrayden, please protect Opelucid City.\n[f000]Ā\u0001\u0001 and I will find Team Plasma![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_CherenThanksWeShould, 251, 5, 0

L_18DD:
    MessageWindowCloseAll
    VMStackPush 0x8022
    VMStackPushConst 177
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1904
    // "Drayden: Very well.\nI'll do my part--and thanks.[f000]븁\u0000\nThe chase I'll leave to you!\nBut...don't do anything reckless.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenVeryWellIll, 0, 3, 0
    VMJump L_1910

L_1904:
    // "Drayden: Very well.\nI'll do my part--and thanks.[f000]븁\u0000\nThe chase I'll leave to you!\nBut...don't do anything reckless.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenVeryWellIll, 0, 4, 0

L_1910:
    MessageWindowCloseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    VMStackPush 0x8022
    VMStackPushConst 177
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_193D
    // "Cheren: [f000]Ā\u0001\u0000!\nI could use your help, if you're willing.[f000]븁\u0000\nYou're a skilled Trainer who can go\ntoe-to-toe with Team Plasma.[f000]븀\u0000\nThat's my definition of useful.[f000]븁\u0000\nDrayden, we're off![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_CherenCouldUseHelp, 251, 6, 0
    VMJump L_1949

L_193D:
    // "Cheren: [f000]Ā\u0001\u0000!\nI could use your help, if you're willing.[f000]븁\u0000\nYou're a skilled Trainer who can go\ntoe-to-toe with Team Plasma.[f000]븀\u0000\nThat's my definition of useful.[f000]븁\u0000\nDrayden, we're off![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_CherenCouldUseHelp, 251, 5, 0

L_1949:
    MessageWindowCloseAll
    VMStackPush 0x8022
    VMStackPushConst 173
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1972
    ActorWalkRoute 251, 446, 174, 4, 4, 1
    VMJump L_19A7

L_1972:
    VMStackPush 0x8022
    VMStackPushConst 177
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1999
    ActorWalkRoute 251, 446, 176, 4, 4, 1
    VMJump L_19A7

L_1999:
    ActorWalkRoute 251, 446, 0x8022, 4, 4, 1

L_19A7:
    ActorCommandWait
    BGMChangeMap
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 251
    SEWait
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8022
    VMStackPushConst 177
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_19EA
    ActorCommandExec 0, OpelucidCity_Movement_DraydenGuide_Player_2
    ActorCommandExec 255, OpelucidCity_Movement_DraydenGuide_Player_1
    VMJump L_19FA

L_19EA:
    ActorCommandExec 0, OpelucidCity_Movement_DraydenGuide_Player_1
    ActorCommandExec 255, OpelucidCity_Movement_DraydenGuide_Player_2

L_19FA:
    ActorCommandWait
    VMStackPush 0x8022
    VMStackPushConst 177
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1A21
    // "Drayden: Humilau City, huh...[f000]븁\u0000\nIs there anything to the\nnorth of Undella Town?[f000]븁\u0000\n[f000]Ā\u0001\u0000, protect Pokémon\nfrom Team Plasma![f000]븁\u0000\nAll people should think for themselves\nabout the nature of the relationship[f000]븀\u0000\nbetween people and Pokémon.[f000]븁\u0000\nIt's not something Team Plasma gets\nto decide for everyone!"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenHumilauCityHuh, 0, 3, 0
    VMJump L_1A2D

L_1A21:
    // "Drayden: Humilau City, huh...[f000]븁\u0000\nIs there anything to the\nnorth of Undella Town?[f000]븁\u0000\n[f000]Ā\u0001\u0000, protect Pokémon\nfrom Team Plasma![f000]븁\u0000\nAll people should think for themselves\nabout the nature of the relationship[f000]븀\u0000\nbetween people and Pokémon.[f000]븁\u0000\nIt's not something Team Plasma gets\nto decide for everyone!"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenHumilauCityHuh, 0, 4, 0

L_1A2D:
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_OPELUCID_CITY_SHADOW_TRIAD_BATTLE_STATE, 2
    FlagSet EVENT_FLAG_OPELUCID_CITY_HIDE_BGM_NPC
    WorkSetConst EVENT_WORK_BRIDGE_GATE_8_JANITOR_CLEANING_STATE, 1
    FlagSet EVENT_FLAG_OPELUCID_CITY_HIDE_JANITOR_SCENE
    FlagReset EVENT_FLAG_BRIDGE_GATE_GATE_8_HIDE_JANITOR
    FlagSet EVENT_FLAG_ROUTE_6_2_HIDE_CHEREN
    WorkSetConst EVENT_WORK_HUMILAU_CITY_DNA_SPLICERS_STATE, 1
    WorkSetConst EVENT_WORK_UNDELLA_XTRANSCEIVER_SCENE_STATE, 1
    HollowRivalSetValue 1, 26
    HollowRivalSetValue 2, 7
    VMReturn
    .balign 4, 0

OpelucidCity_Movement_ShadowTriadBattle_Npc0_1:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_WALK_UP_6F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_4F, 7
    MoveEnd

OpelucidCity_Movement_ShadowTriadBattle_Npc0_2:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_RIGHT_4F, 4
    Move MOVEMENT_WALK_UP_6F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_4F, 4
    MoveEnd

OpelucidCity_Movement_ShadowTriadBattle_Npc0_3:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_RIGHT_4F, 5
    Move MOVEMENT_WALK_UP_6F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_4F, 3
    MoveEnd

OpelucidCity_Movement_ShadowTriadBattle_Npc0_4:
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_EXCLAMATION_MARK, 1
    Move MOVEMENT_WALK_RIGHT_4F, 6
    Move MOVEMENT_WALK_UP_6F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_4F, 2
    MoveEnd

OpelucidCity_Npc_DraydenGymEntry:
    ActorsPauseAll
    WordSetPlayerName 0
    TrainerCardHasBadge 0x8008, 7
    VMStackPush EVENT_WORK_OPELUCID_CITY_RETURN_TO_GYM_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1B34
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I was just reminded of Iris.[f000]븁\u0000\nYes, the Champion.\nThat Iris...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_JustRemindedIrisYes, 0, 0, 0
    MessageWindowCloseAll
    FadeOutBlack
    RTReserveScript SCRIPT_ID(OpelucidCity12_Event_IrisDraydenScene)
    FadeWait
    MapChangeCore ZONE_OPELUCID_CITY_12, 9, 0, 9, 1
    VMJump L_1C2F

L_1B34:
    VMStackPush EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE
    VMStackPushConst 4
    VMStackCmp CMP_LE
    VMJumpIf CMP_STACK, L_1B61
    SEPlay SEQ_SE_MESSAGE
    // "Drayden: They're getting tougher![f000]븁\u0000\n[f000]Ā\u0001\u0000!\nTake care of the others!"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenTheyreGettingTougher, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_1C2F

L_1B61:
    VMStackPush 0x8008
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_1B9E
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Drayden: Little by little,\nthe ice is starting to melt.[f000]븁\u0000\nIt's all thanks to you.\nAs a fellow Trainer, I heartily thank you!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenLittleByLittle, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_1C2F

L_1B9E:
    VMStackPush EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_OPELUCID_CITY_SHADOW_TRIAD_BATTLE_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_1BDB
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Drayden: The only one left is\nZinzolin of the Seven Sages![f000]븀\u0000\nWhere could he be?[f000]븁\u0000\nOh!\nWhat's going on at the Pokémon Gym?!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenOnlyOneLeft, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_1C2F

L_1BDB:
    VMStackPush EVENT_WORK_OPELUCID_CITY_SHADOW_TRIAD_BATTLE_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1C08
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Drayden: They don't seem to be in\nthis area. However, they can hide their[f000]븀\u0000\npresence, so be on guard as you look!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenTheyDontSeem, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_1C2F

L_1C08:
    VMStackPush EVENT_WORK_OPELUCID_CITY_SHADOW_TRIAD_BATTLE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_1C2F
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Drayden: Humilau City, huh...[f000]븁\u0000\nIs there anything to the\nnorth of Undella Town?[f000]븁\u0000\n[f000]Ā\u0001\u0000, protect Pokémon\nfrom Team Plasma![f000]븁\u0000\nAll people should think for themselves\nabout the nature of the relationship[f000]븀\u0000\nbetween people and Pokémon.[f000]븁\u0000\nIt's not something Team Plasma gets\nto decide for everyone!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_DraydenHumilauCityHuh, 0, 0
    LastKeyWait
    ActorMessageClose

L_1C2F:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Npc_ZinzolinBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    BGMPlayPush SEQ_BGM_E_7_SAGE
    // "Zinzolin: Oh, for crying out loud...[f000]븁\u0000\nI didn't expect to have to fight\nhampered by cold like this.[f000]븁\u0000\nWell, no matter! The fact that I'm\nshivering means I'm truly alive![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_ZinzolinOhCryingOut, 1, 0, 0
    ActorMessageClose
    CallTrainerBattle TRAINER_TEAM_PLASMA_ZINZOLIN_3, 0, 0
    VMCall L_1EF9
    // "Zinzolin: You're a strong Trainer.[f000]븁\u0000\nYou definitely are adept\nat handling Pokémon.[f000]븁\u0000\nI believe I'll take my leave, simply\nbecause I can't stand this cold.[f000]븁\u0000\nBut...imagine this...[f000]븁\u0000\nA Unova region...completely...covered...\nin...ice.[f000]븁\u0000\nTo achieve that splendor,\nwe'll do whatever it takes[f000]븀\u0000\nto obtain the DNA Splicers.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_ZinzolinYoureStrongTrainer, 1, 0, 0
    ActorMessageClose
    GameGetVersion 0x8023
    FadeEx 3, 0, 16, 4
    FadeExWait
    VMStackPush 0x8023
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1CAA
    ActorSetGPosition 0, 405, 0, 145, 1
    ActorCommandExec 255, OpelucidCity_Movement_FollowDrayden_Npc0
    ActorCommandWait
    VMJump L_1CC0

L_1CAA:
    ActorSetGPosition 0, 405, 0, 145, 1
    ActorCommandExec 255, OpelucidCity_Movement_FollowDrayden_Npc0
    ActorCommandWait

L_1CC0:
    ActorDelete 1
    ActorDelete 2
    ActorDelete 3
    ActorDelete 5
    ActorDelete 6
    ActorDelete 4
    ActorDelete 7
    FlagSet EVENT_FLAG_OPELUCID_CITY_HIDE_ZINZOLIN
    FlagSet EVENT_FLAG_OPELUCID_CITY_HIDE_PLASMA_GRUNTS
    FlagReset EVENT_FLAG_OPELUCID_CITY_HIDE_BGM_NPC
    FlagReset EVENT_FLAG_OPELUCID_CITY_HIDE_SHADOW_TRIAD_ICE_WORLD
    WorkAdd EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE, 1
    FadeEx 3, 16, 0, 4
    FadeExWait
    VMCall L_0ED8
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Npc_PlasmaGruntBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    TrainerFlagGet TRAINER_TEAM_PLASMA_GRUNT_41, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1D70
    TrainerBGMPlayPush TRAINER_TEAM_PLASMA_GRUNT_41
    // "Team Plasma: Pokémon are pawns!\nThey're a means to an end.[f000]븁\u0000\nThat's what I was taught![f000]븁\u0000\nDon't think about it too much.\nIt's easier that way![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_TeamPlasmaPokemonPawns, 2, 0, 0
    ActorMessageClose
    CallTrainerBattle TRAINER_TEAM_PLASMA_GRUNT_41, 0, 0
    VMCall L_1EF9
    WorkAdd EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE, 1
    TrainerFlagSet TRAINER_TEAM_PLASMA_GRUNT_41
    VMStackPush EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE
    VMStackPushConst 5
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_1D70
    FlagReset EVENT_FLAG_OPELUCID_CITY_HIDE_ZINZOLIN
    ActorAdd 1

L_1D70:
    VMStackPush EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE
    VMStackPushConst 5
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_1D99
    // "Team Plasma: The others were saying\nthat the only place we haven't yet[f000]븀\u0000\nsearched is the Pokémon Gym!"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_TeamPlasmaOthersWere, 2, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_1DA9

L_1D99:
    // "Team Plasma: How can this be?[f000]븁\u0000\nIs that the kind of power Pokémon have\nwhen they're not treated like objects?"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_TeamPlasmaHowCan, 2, 0, 0
    LastKeyWait
    ActorMessageClose

L_1DA9:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Npc_PlasmaGruntBattle_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    TrainerFlagGet TRAINER_TEAM_PLASMA_GRUNT_42, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1E15
    TrainerBGMPlayPush TRAINER_TEAM_PLASMA_GRUNT_42
    // "Team Plasma: This time, we'll take over\nthe Unova region![f000]븁\u0000\nYou! You're trembling already?\nFrom fear or from cold--either's good![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_TeamPlasmaTimeWell, 3, 0, 0
    ActorMessageClose
    CallTrainerBattle TRAINER_TEAM_PLASMA_GRUNT_42, 0, 0
    VMCall L_1EF9
    WorkAdd EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE, 1
    TrainerFlagSet TRAINER_TEAM_PLASMA_GRUNT_42
    VMStackPush EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE
    VMStackPushConst 5
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_1E15
    FlagReset EVENT_FLAG_OPELUCID_CITY_HIDE_ZINZOLIN
    ActorAdd 1

L_1E15:
    VMStackPush EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE
    VMStackPushConst 5
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_1E3E
    // "Team Plasma: Now that you mention it,\nI think I might have been ordered[f000]븀\u0000\nto comb the Pokémon Gym..."
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_TeamPlasmaNowMention, 3, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_1E4E

L_1E3E:
    // "Team Plasma: It's not over!\nThe others will find the DNA Splicers![f000]븀\u0000\nWhen they do, the Unova region is ours!"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_TeamPlasmaItsNot, 3, 0, 0
    LastKeyWait
    ActorMessageClose

L_1E4E:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Npc_PlasmaGruntFBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    TrainerFlagGet TRAINER_TEAM_PLASMA_GRUNT_43, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1EBA
    TrainerBGMPlayPush TRAINER_TEAM_PLASMA_GRUNT_43
    // "Team Plasma: Don't get in our way!\nYou bother![f000]븀\u0000\nBother, bother, bother![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_TeamPlasmaDontGet, 4, 0, 0
    ActorMessageClose
    CallTrainerBattle TRAINER_TEAM_PLASMA_GRUNT_43, 0, 0
    VMCall L_1EF9
    WorkAdd EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE, 1
    TrainerFlagSet TRAINER_TEAM_PLASMA_GRUNT_43
    VMStackPush EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE
    VMStackPushConst 5
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_1EBA
    FlagReset EVENT_FLAG_OPELUCID_CITY_HIDE_ZINZOLIN
    ActorAdd 1

L_1EBA:
    VMStackPush EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE
    VMStackPushConst 5
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_1EE3
    // "Team Plasma: Zinzolin said to stick to\nDrayden, because that's where we'll[f000]븀\u0000\nfind anything important!"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_TeamPlasmaZinzolinSaid, 4, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_1EF3

L_1EE3:
    // "Team Plasma: How humiliating...\nBeing bothered by a bother..."
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_TeamPlasmaHowHumiliating, 4, 0, 0
    LastKeyWait
    ActorMessageClose

L_1EF3:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_1EF9:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_1F18
    CallTrainerBattleEnd
    VMJump L_1F1A

L_1F18:
    CallTrainerLose

L_1F1A:
    VMReturn

OpelucidCity_Npc_PlasmaGruntM:
    ActorsPauseAll
    VMStackPush EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE
    VMStackPushConst 5
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_1F4B
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: I think Zinzolin was going\nto check the Pokémon Gym..."
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_TeamPlasmaThinkZinzolin, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_1F5F

L_1F4B:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: I lost.\nI didn't stand a chance...[f000]븁\u0000\nI can't believe Haxorus blasted me\nall the way over here!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_TeamPlasmaLostDidnt, 0, 0
    LastKeyWait
    ActorMessageClose

L_1F5F:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Npc_PlasmaGruntM_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Team Plasma: I've been nursing a\ngrudge for two years, old man.[f000]븁\u0000\n...Even if this is the first time\nI've battled you!"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_TeamPlasmaIveBeen, 6, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Npc_PlasmaGruntF:
    ActorsPauseAll
    VMStackPush EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE
    VMStackPushConst 5
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_1FB0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: Oh, that Drayden!\nWhere did he hide the DNA Splicers?[f000]븀\u0000\nSomewhere familiar and common, right?"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_TeamPlasmaOhDrayden, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_1FC4

L_1FB0:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma: That old guy won't hold\nback even if his opponent is a young girl."
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_TeamPlasmaOldGuy, 0, 0
    LastKeyWait
    ActorMessageClose

L_1FC4:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Trigger_ReturnToGym:
    ActorsPauseAll
    ActorCommandExec 0, OpelucidCity_Movement_IrisArrival_Npc11_1
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    PlayerGetDirection 0x8020
    WorkSub 0x8022, 2
    ActorWalkRoute 0, 0x8021, 0x8022, 0, 8, 1
    ActorCommandWait
    VMStackPush 0x8021
    VMStackPushConst 418
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_2013
    ActorCommandExec 0, OpelucidCity_Movement_DraydenGuide_Player_2
    ActorCommandWait

L_2013:
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2030
    ActorCommandExec 255, OpelucidCity_Movement_DraydenGuide_Player_1
    ActorCommandWait

L_2030:
    // "I was just reminded of Iris.[f000]븁\u0000\nYes, the Champion.\nThat Iris...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_JustRemindedIrisYes, 0, 0, 0
    MessageWindowCloseAll
    FadeOutBlack
    RTReserveScript SCRIPT_ID(OpelucidCity12_Event_IrisDraydenScene)
    FadeWait
    MapChangeCore ZONE_OPELUCID_CITY_12, 9, 0, 9, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Init_ReturnToGym:
    ActorsPauseAll
    FlagReset EVENT_FLAG_OPELUCID_CITY_HIDE_DRAYDEN_GYM_ENTRY
    ActorAdd 0
    ActorWalkRoute 255, 418, 162, 0, 8, 1
    ActorCommandWait
    WorkSetConst 0x8029, 0
    BMCreateHandleByGPosition 0x8029, 1, 418, 159
    BMHndAudioVisualAnimPlay 0x8029, 0
    BMHndAnimWait 0x8029
    SEPlay SEQ_SE_KAIDAN
    ActorSetGPosition 0, 418, 0, 159, 1
    SEWait
    ActorCommandExec 255, OpelucidCity_Movement_DraydenGuide_Player_1
    ActorCommandWait
    ActorCommandExec 0, OpelucidCity_Movement_ReturnToGym_Npc0
    ActorCommandWait
    BMHndAudioVisualAnimPlay 0x8029, 1
    BMHndAnimWait 0x8029
    BMReleaseHandle 0x8029
    // "I was just reminded of Iris.[f000]븁\u0000\nYes, the Champion.\nThat Iris...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_JustRemindedIrisYes, 0, 0, 0
    MessageWindowCloseAll
    FadeOutBlack
    RTReserveScript SCRIPT_ID(OpelucidCity12_Event_IrisDraydenScene)
    FadeWait
    MapChangeCore ZONE_OPELUCID_CITY_12, 9, 0, 9, 1
    WorkSetConst 0x8029, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

OpelucidCity_Event_AfterGym:
    ActorsPauseAll
    FadeInBlackQ
    FadeWait
    // "I wonder what kind of\nChampion she'll become."
    ActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_WonderWhatKindChampion, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorWalkRoute 0, 418, 161, 4, 8, 0
    ActorCommandWait
    ActorDelete 0
    WorkSetConst EVENT_WORK_OPELUCID_CITY_RETURN_TO_GYM_STATE, 3
    WorkSetConst EVENT_WORK_OPELUCID_CITY_AFTER_GYM, 1
    FlagSet EVENT_FLAG_OPELUCID_CITY_HIDE_DRAYDEN_GYM_ENTRY
    FlagReset EVENT_FLAG_OPELUCID_CITY_2_HIDE_DRAYDEN_STORY
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Npc_Gentleman:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_216B
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Why do Pokémon stay by our sides?[f000]븁\u0000\nIf we could talk to them, we could ask.\nI'm a bit scared about what they'd say."
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_WhyPokemonStayBy, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_2183

L_216B:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The memories of everyone who has lived\nin this city have built up over the years[f000]븀\u0000\nwithout changing much."
    // "This city changes endlessly.[f000]븁\u0000\nAnd every change is engraved in the\nmemories of the people who live here."
    ActorMessageVersioned 1024, OpelucidCity_Text_MemoriesEveryoneWhoHas, OpelucidCity_Text_CityChangesEndlesslyEvery, 14, 0, 0
    LastKeyWait
    ActorMessageClose

L_2183:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Npc_BlackBelt:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_21B8
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I reached heights I never could\nhave arrived at because I had[f000]븀\u0000\nPokémon by my side.[f000]븁\u0000\nAnd I believe my Pokémon became\ntough because they were with me!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_ReachedHeightsNeverCould, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_21D0

L_21B8:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I think some things shouldn't be\nchanged, even if it's inconvenient."
    // "I think some things must be changed\nno matter how much you love them!"
    ActorMessageVersioned 1024, OpelucidCity_Text_ThinkSomeThingsShouldnt, OpelucidCity_Text_ThinkSomeThingsMust, 12, 0, 0
    LastKeyWait
    ActorMessageClose

L_21D0:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Npc_Youngster:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2205
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "A person called N had the\nlegendary Pokémon with him,[f000]븀\u0000\nbut was he really the hero?"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_PersonCalledNHad, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_221D

L_2205:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "A world of ice.[f000]븁\u0000\nSuch beauty goes beyond old and new--\ninspirational, yet terrifying.[f000]븁\u0000\nThough, to me, there's a comfort in\nold things that you can't find in the new."
    // "A world of ice.[f000]븁\u0000\nSuch beauty goes beyond new and old--\ninspirational, yet terrifying.[f000]븁\u0000\nThough, to me, there's a coolness to new\nthings that I prize more than the old."
    ActorMessageVersioned 1024, OpelucidCity_Text_WorldIceSuchBeauty, OpelucidCity_Text_WorldIceSuchBeauty_2, 15, 0, 0
    LastKeyWait
    ActorMessageClose

L_221D:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Npc_GymFan:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_2252
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Gym Leader Drayden leads\nOpelucid City as its mayor![f000]븁\u0000\nHe's always training by wrestling\nwith his Pokémon."
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_GymLeaderDraydenLeads, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_2266

L_2252:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My Pokémon show me affection,\nso I'm not lonely![f000]븁\u0000\nAnd I return their affection even more!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_PokemonShowAffectionIm, 0, 0
    LastKeyWait
    ActorMessageClose

L_2266:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Npc_Artist:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_229B
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "There was a group that told\npeople to release their Pokémon.[f000]븁\u0000\nThey were great big liars, but it\ncreated a good opportunity to think."
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_ThereGroupToldPeople, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_22B3

L_229B:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "After that speech, my Pokémon\nand I have been thinking about[f000]븀\u0000\nwhat's true for us."
    // "After that speech, I've been thinking\nabout the ideal relationship for me and[f000]븀\u0000\nmy Pokémon as we move forward together."
    ActorMessageVersioned 1024, OpelucidCity_Text_AfterSpeechPokemonHave, OpelucidCity_Text_AfterSpeechIveBeen, 13, 0, 0
    LastKeyWait
    ActorMessageClose

L_22B3:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Npc_BackersM:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_22E8
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Unova's symbols are\nZekrom and Reshiram,[f000]븀\u0000\nbut I wonder where they are now.[f000]븁\u0000\nAre they passing along their\nancient knowledge to someone?"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity_Text_UnovasSymbolsZekromReshiram, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_2300

L_22E8:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Pursuing ideals is different from person\nto person and Pokémon to Pokémon.[f000]븁\u0000\nIn this city, it seems the ideal is\nto cherish the past."
    // "The truth people pursue is different\nfrom person to person and[f000]븀\u0000\nPokémon to Pokémon.[f000]븁\u0000\nIn this city, it seems the truth is\nconstant change."
    ActorMessageVersioned 1024, OpelucidCity_Text_PursuingIdealsDifferentFrom, OpelucidCity_Text_TruthPeoplePursueDifferent, 16, 0, 0
    LastKeyWait
    ActorMessageClose

L_2300:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Npc_Worker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The hopes of an ancient people are put\ninto this melody...[f000]븁\u0000\nI will bring them back to us now."
    // "Our hopes are put into this melody...\nI will send them to the future."
    ActorMessageVersioned 1024, OpelucidCity_Text_HopesAncientPeoplePut, OpelucidCity_Text_OurHopesPutInto, 18, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Sign_Town:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Opelucid City\nTime's Dividing Line"
    MessagePlaceSign OpelucidCity_Text_OpelucidCityTimesDividing, 1
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Sign_DraydenHouse:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Drayden's House"
    MessagePlaceSign OpelucidCity_Text_DraydensHouse, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Sign_BattleHouse:
    ActorsPauseAll
    GameGetVersion 0x8010
    VMStackPush 0x8010
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_238B
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Formerly the Battle House..."
    MessagePlaceSign OpelucidCity_Text_FormerlyBattleHouse_2, 2
    MessagePlaceSignClose
    VMJump L_239D

L_238B:
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Formerly the Battle House..."
    MessagePlaceSign OpelucidCity_Text_FormerlyBattleHouse, 2
    MessagePlaceSignClose

L_239D:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Sign_TrainerTips:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips![f000]븁\u0000\n\nMayor Drayden will teach you if he\nrecognizes you as a strong Trainer.[f000]븁\u0000\nVisit his home to learn the\nmost powerful Dragon-type move!"
    MessagePlaceSign OpelucidCity_Text_TrainerTipsMayorDrayden, 0
    MessagePlaceSignClose
    FlagSet EVENT_FLAG_READ_TRAINER_TIPS_OPELUCID_CITY
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity_Sign_Gym:
    ActorsPauseAll
    GameGetVersion 0x8010
    VMStackPush 0x8010
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_23F2
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Opelucid City Pokémon Gym\nLeader: Drayden[f000]븀\u0000\nThe Spartan Mayor"
    MessagePlaceSign OpelucidCity_Text_OpelucidCityPokemonGym_2, 2
    MessagePlaceSignClose
    VMJump L_2404

L_23F2:
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Opelucid City Pokémon Gym\nLeader: Drayden[f000]븀\u0000\nThe Spartan Mayor"
    MessagePlaceSign OpelucidCity_Text_OpelucidCityPokemonGym, 2
    MessagePlaceSignClose

L_2404:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

OpelucidCity_Movement_ReturnToGym_Npc0:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

OpelucidCity_Movement_ArriveAtGym_Npc0:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

OpelucidCity_Movement_FollowDrayden_Npc0:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

OpelucidCity_Movement_DraydenGuide_Player_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

OpelucidCity_Movement_DraydenGuide_Player_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

OpelucidCity_Movement_IrisArrival_Npc11_3:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

OpelucidCity_Movement_IrisArrival_Npc11_2:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

OpelucidCity_Movement_IrisArrival_Npc11_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

OpelucidCity_Movement_IceWorldCutscene_Npc251_2:
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
