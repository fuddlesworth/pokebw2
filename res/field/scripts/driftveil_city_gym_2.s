#include "asm/field_script.inc"
#include "text/script/driftveil_city_gym_2.h"

    ScriptEntry DriftveilCityGym2_Bg_LiftSwitch
    ScriptEntry DriftveilCityGym2_Event_LiftArrive
    ScriptEntry DriftveilCityGym2_Event_LiftArriveClay
    ScriptEntry DriftveilCityGym2_Bg_GymStatue
    ScriptEntry DriftveilCityGym2_Npc_Guide
    ScriptEntriesEnd

DriftveilCityGym2_Event_LiftArrive:
    ActorsPauseAll
    DriftveilLiftPlaceAtBottom 0
    FadeInBlack
    DriftveilLiftCallMove 0
    FadeWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym2_Event_LiftArriveClay:
    ActorsPauseAll
    ActorNew 7, 4, 1, 251, 227, 0
    DriftveilLiftPlaceAtBottom 1
    FadeInBlack
    FadeWait
    DriftveilLiftCallMove 2
    WorkSetConst EVENT_WORK_LOCAL_00, 1
    ActorCommandExec 251, DriftveilCityGym2_Movement_LiftArriveClay_Npc251_1
    VMSleep 20
    ActorCommandExec 255, DriftveilCityGym2_Movement_LiftArriveClay_Player_1
    ActorCommandWait
    // "Clay: Good dancers are crucial\nfer puttin' on a good show![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DriftveilCityGym2_Text_ClayGoodDancersCrucial, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 251, DriftveilCityGym2_Movement_LiftArriveClay_Npc251_2
    VMSleep 20
    ActorCommandExec 255, DriftveilCityGym2_Movement_LiftArriveClay_Player_2
    ActorCommandWait
    ActorDelete 251
    WorkSetConst EVENT_WORK_DRIFTVEIL_CITY_TEAM_PLASMA_ARRIVAL_STATE, 4
    FlagReset EVENT_FLAG_DRIFTVEIL_CITY_HIDE_CLAY_PASSERBY
    ObjInitPointGPosition 2, 31, 0, 0
    HollowRivalSetValue 1, 11
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym2_Bg_LiftSwitch:
    ActorsPauseAll
    PlayerGetDirection 0x8010
    DebugPrint EVENT_WORK_LOCAL_00
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LOCAL_00
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0105
    SEPlay SEQ_SE_MESSAGE
    WordSetPlayerName 0
    SEPlay SEQ_SE_FLD_61
    // "[f000]Ā\u0001\u0000 pressed the\nswitch on the elevator!"
    InfoMessage DriftveilCityGym2_Text_PressedSwitchElevator, 2
    SEWait
    MessageWaitAdvance
    MessageWindowCloseAll
    FadeOutBlack
    DriftveilLiftCallMove 1
    FadeWait
    RTReserveScript SCRIPT_ID(DriftveilCityGym_Event_FreightSetup)
    MapChangeCore ZONE_DRIFTVEIL_CITY_GYM, 12, 0, 87, 0

L_0105:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym2_Bg_GymStatue:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    TrainerCardHasBadge 0x8008, 4
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_013B
    // "Driftveil Pokémon Gym[f000]븁\u0000\nGym Leader: Clay\nCertified Trainers:[f000]븀\u0000\n[f000]Ā\u0001\u0001"
    InfoMessage DriftveilCityGym2_Text_DriftveilPokemonGymGym, 2
    VMJump L_0140

L_013B:
    // "Driftveil Pokémon Gym[f000]븁\u0000\nGym Leader: Clay\nCertified Trainers:[f000]븀\u0000\n[f000]Ā\u0001\u0000, [f000]Ā\u0001\u0001"
    InfoMessage DriftveilCityGym2_Text_DriftveilPokemonGymGym_2, 2

L_0140:
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCityGym2_Npc_Guide:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Welcome to the Driftveil Pokémon Gym![f000]븁\u0000\nIn this Gym, elevators are provided for\nyour use."
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCityGym2_Text_WelcomeDriftveilPokemonGym, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

DriftveilCityGym2_Movement_LiftArriveClay_Npc251_2:
    Move MOVEMENT_WALK_DOWN_8F, 10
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

DriftveilCityGym2_Movement_LiftArriveClay_Player_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

DriftveilCityGym2_Movement_LiftArriveClay_Npc251_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

DriftveilCityGym2_Movement_LiftArriveClay_Player_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
