#include "asm/field_script.inc"
#include "text/script/castelia_city_2.h"

    ScriptEntry CasteliaCity2_Sign_CentralPlaza
    ScriptEntry CasteliaCity2_Sign_Casteliacones
    ScriptEntry CasteliaCity2_Trigger_ScientistEncounter
    ScriptEntry CasteliaCity2_Npc_ArtistFunfest
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

CasteliaCity2_Trigger_ScientistEncounter:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 18
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_004D
    ActorCommandExec 0, CasteliaCity2_Movement_ScientistEncounter_Npc0_1
    VMJump L_0055

L_004D:
    ActorCommandExec 0, CasteliaCity2_Movement_ScientistEncounter_Npc0_2

L_0055:
    ActorCommandWait
    ActorCommandExec 0, CasteliaCity2_Movement_ScientistEncounter_Npc0_3
    ActorCommandWait
    BGMPlay SEQ_BGM_E_ACHROMA
    // "???: Oh, it's you again![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity2_Text_OhItsAgain, 0, 0, 0
    MessageWindowCloseAll
    PlayerGetDirection 0x8020
    VMStackPush 0x8021
    VMStackPushConst 18
    VMStackCmp CMP_EQ
    VMStackPush 0x8020
    VMStackPushConst 2
    VMStackCmp CMP_NE
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00A8
    ActorCommandExec 255, CasteliaCity2_Movement_ScientistEncounter_Npc0_2
    VMJump L_00D3

L_00A8:
    VMStackPush 0x8021
    VMStackPushConst 12
    VMStackCmp CMP_EQ
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_NE
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00D3
    ActorCommandExec 255, CasteliaCity2_Movement_ScientistEncounter_Npc0_1

L_00D3:
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 18
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00FA
    WorkSub 0x8021, 1
    VMJump L_0100

L_00FA:
    WorkAdd 0x8021, 1

L_0100:
    ActorWalkRoute 0, 0x8021, 0x8022, 0, 8, 0
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 18
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0137
    ActorCommandExec 0, CasteliaCity2_Movement_ScientistEncounter_Npc0_1
    VMJump L_013F

L_0137:
    ActorCommandExec 0, CasteliaCity2_Movement_ScientistEncounter_Npc0_2

L_013F:
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    // "If it's not an inconvenience,\nmay I have a look at your Pokémon?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity2_Text_IfItsNotInconvenience, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_017C
    // "???: I appreciate your cooperation![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity2_Text_AppreciateCooperation, 0, 0, 0
    VMJump L_0188

L_017C:
    // "???: Are you sure?\nBut this is for science![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity2_Text_SureButScience, 0, 0, 0

L_0188:
    WorkSetConst 0x8023, 0
    PokemonPartyGetMemberByType 0x8023, 2
    WordSetPartyPokemonSpecies 0, 0x8023
    // "Oh![f000]븁\u0000\nHow interesting![f000]븁\u0000\nYour [f000]ā\u0001\u0000 seems to display\nmore self-confidence than others[f000]븀\u0000\nof the same species.[f000]븁\u0000\nAnd you're a Trainer with\nmerely three Badges...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity2_Text_OhHowInterestingSeems, 0, 0, 0
    MessageWindowCloseAll
    VMSleep 8
    VMStackPush 0x8021
    VMStackPushConst 12
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 9
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_01DC
    ActorCommandExec 0, CasteliaCity2_Movement_ScientistEncounter_Npc0_1
    VMJump L_0205

L_01DC:
    VMStackPush 0x8021
    VMStackPushConst 18
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01FD
    ActorCommandExec 0, CasteliaCity2_Movement_ScientistEncounter_Npc0_4
    VMJump L_0205

L_01FD:
    ActorCommandExec 0, CasteliaCity2_Movement_ScientistEncounter_Npc0_5

L_0205:
    ActorCommandWait
    // "Fantastic![f000]븁\u0000\nI'm not sure how you're doing it,\nbut you're bringing out[f000]븀\u0000\nthe power of your Pokémon![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity2_Text_FantasticImNotSure, 0, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8021
    VMStackPushConst 12
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 9
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0250
    ActorCommandExec 0, CasteliaCity2_Movement_ScientistEncounter_Npc0_3
    ActorCommandWait
    ActorCommandExec 0, CasteliaCity2_Movement_ScientistEncounter_Npc0_2
    VMJump L_0279

L_0250:
    VMStackPush 0x8021
    VMStackPushConst 18
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0271
    ActorCommandExec 0, CasteliaCity2_Movement_ScientistEncounter_Npc0_6
    VMJump L_0279

L_0271:
    ActorCommandExec 0, CasteliaCity2_Movement_ScientistEncounter_Npc0_7

L_0279:
    ActorCommandWait
    // "Oh, excuse me! I am a scientist.\nMy name is Colress.[f000]븁\u0000\nThe theme of my research is:\n“Bringing out the[f000]븀\u0000\npower of Pokémon.\"[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity2_Text_OhExcuseAmScientist, 0, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8021
    VMStackPushConst 12
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 9
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_02BA
    ActorCommandExec 0, CasteliaCity2_Movement_ScientistEncounter_Npc0_1
    VMJump L_02E3

L_02BA:
    VMStackPush 0x8021
    VMStackPushConst 18
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02DB
    ActorCommandExec 0, CasteliaCity2_Movement_ScientistEncounter_Npc0_8
    VMJump L_02E3

L_02DB:
    ActorCommandExec 0, CasteliaCity2_Movement_ScientistEncounter_Npc0_9

L_02E3:
    ActorCommandWait
    // "Bringing out the power of Pokémon![f000]븁\u0000\nIs it possible to bring out their\nmaximum power through the bond[f000]븀\u0000\nthey share with their Trainers?[f000]븁\u0000\nOr is there some other,\ndifferent method?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity2_Text_BringingOutPowerPokemon, 0, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8021
    VMStackPushConst 12
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 9
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0324
    ActorCommandExec 0, CasteliaCity2_Movement_ScientistEncounter_Npc0_2
    VMJump L_034D

L_0324:
    VMStackPush 0x8021
    VMStackPushConst 18
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0345
    ActorCommandExec 0, CasteliaCity2_Movement_ScientistEncounter_Npc0_5
    VMJump L_034D

L_0345:
    ActorCommandExec 0, CasteliaCity2_Movement_ScientistEncounter_Npc0_4

L_034D:
    ActorCommandWait
    // "I'd like to test my theory\nby battling with you.[f000]븀\u0000\nDo you find this acceptable?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity2_Text_IdLikeTestTheory, 0, 0, 0
    YesNoWindow 0x8010
    // "Either way, I'll be waiting on\nRoute 4. It's just beyond here![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity2_Text_EitherWayIllWaiting, 0, 0, 0
    MessageWindowCloseAll
    WorkSetConst 0x8023, 0
    ActorWalkRoute 0, 15, 1, 0, 8, 0
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 0
    SEWait
    BGMChangeMap
    WorkSetConst EVENT_WORK_CASTELIA_CITY_2_SCIENTIST_ENCOUNTER_STATE, 2
    FlagSet EVENT_FLAG_CASTELIA_CITY_2_HIDE_COLRESS_PASSERBY
    FlagReset EVENT_FLAG_ROUTE_4_HIDE_TEAM_PLASMA_TALKERS
    WorkSetConst EVENT_WORK_ROUTE_4_COLRESS_STATE, 1
    FlagSet EVENT_FLAG_ROUTE_4_HIDE_BOULDER_WORKERS
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity2_Sign_CentralPlaza:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Castelia City, Central Plaza\nAhead: Route 4"
    MessagePlaceSign CasteliaCity2_Text_CasteliaCityCentralPlaza, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity2_Sign_Casteliacones:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Ahead: Mode Street\nCasteliacones and Studio Castelia"
    MessagePlaceSign CasteliaCity2_Text_AheadModeStreetCasteliacones, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity2_Npc_ArtistFunfest:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_FUNFEST_MISSION_ARTIST_CASTELIA_CITY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0437
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I've got some advice for you![f000]븁\u0000\nIf you want to become strong,\nbattle lots of Trainers[f000]븀\u0000\nand know your Pokémon well![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity2_Text_IveGotSomeAdvice, 0, 0
    MessageWindowCloseAll
    WordSetFunfestMission 0, 7, 0
    SEPlay SEQ_SE_FLD_133
    // "The Funfest Mission\n“[f000]ŀ\u0001\u0000\"[f000]븀\u0000\nhas been added to the Entralink!"
    SystemMessage CasteliaCity2_Text_FunfestMissionHasBeen, 0
    SEWait
    MessageWaitAdvance
    MessageWindowCloseAll
    // "If you keep on battling,\nyou'll get stronger someday!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity2_Text_IfKeepBattlingYoull, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_FUNFEST_MISSION_ARTIST_CASTELIA_CITY
    VMJump L_044B

L_0437:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If you keep on battling,\nyou'll get stronger someday!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity2_Text_IfKeepBattlingYoull, 0, 0
    LastKeyWait
    ActorMessageClose

L_044B:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

CasteliaCity2_Movement_ScientistEncounter_Npc0_7:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

CasteliaCity2_Movement_ScientistEncounter_Npc0_6:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity2_Movement_ScientistEncounter_Npc0_9:
    Move MOVEMENT_WALK_RIGHT_16F, 1
    MoveEnd

CasteliaCity2_Movement_ScientistEncounter_Npc0_8:
    Move MOVEMENT_WALK_LEFT_16F, 1
    MoveEnd
    VMStackDiv
    VMHalt
    VMStackAdd
    VMStackAdd
    PokemonPartyGetSpecies 0, 14
    VMHalt
    Move MOVEMENT_WALK_UP_8F, 12
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

CasteliaCity2_Movement_ScientistEncounter_Npc0_5:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity2_Movement_ScientistEncounter_Npc0_4:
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

CasteliaCity2_Movement_ScientistEncounter_Npc0_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

CasteliaCity2_Movement_ScientistEncounter_Npc0_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaCity2_Movement_ScientistEncounter_Npc0_3:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
