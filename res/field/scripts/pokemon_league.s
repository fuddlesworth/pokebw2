#include "asm/field_script.inc"
#include "text/script/pokemon_league.h"

    ScriptEntry PokemonLeague_Init_ResetFlags
    ScriptEntry PokemonLeague_Init_Empty
    ScriptEntry PokemonLeague_Init_EmptySecond
    ScriptEntry PokemonLeague_Npc_VeteranPlace
    ScriptEntry PokemonLeague_Npc_VeteranPrepare
    ScriptEntry PokemonLeague_Trigger_ChallengeWarning
    ScriptEntry PokemonLeague_Event_CameraPlaceName
    ScriptEntriesEnd

PokemonLeague_Init_ResetFlags:
    FlagReset EVENT_FLAG_POKEMON_LEAGUE_BEAT_SHAUNTAL
    FlagReset EVENT_FLAG_POKEMON_LEAGUE_BEAT_GRIMSLEY
    FlagReset EVENT_FLAG_POKEMON_LEAGUE_BEAT_MARSHAL
    FlagReset EVENT_FLAG_POKEMON_LEAGUE_BEAT_CAITLIN
    VMStackPush EVENT_WORK_POKEMON_LEAGUE_CHALLENGE_WARNING_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_004D
    ObjInitNPCGPosition 1, 1, 32, 1, 46

L_004D:
    FlagSet EVENT_FLAG_0x016f
    VMHalt

PokemonLeague_Init_Empty:
    VMHalt

PokemonLeague_Init_EmptySecond:
    VMHalt

PokemonLeague_Npc_VeteranPlace:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Pokémon League is a place where you\nboth pursue strength and express it.[f000]븁\u0000\nThe way to express it is simple...[f000]븁\u0000\nYou just have to beat the Elite Four and\nthe Champion![f000]븁\u0000\nYou can start your challenge by battling\nany of the Elite Four, and if you defeat[f000]븀\u0000\nthem all, you can challenge the Champion![f000]븁\u0000\nHowever! I warn you, once you start\nyour challenge, there's no turning back.[f000]븁\u0000\nIf you enter, you must keep battling\nuntil you defeat them all...[f000]븀\u0000\nor are defeated yourself."
    ActorMessage MSGFILE_SCRIPT, PokemonLeague_Text_PokemonLeaguePlaceWhere_2, 1, 1, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokemonLeague_Npc_VeteranPrepare:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Pokémon League is every Trainer's\ngreatest challenge![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague_Text_PokemonLeagueEveryTrainers, 0, 1, 0
    PlayerGetDirection 0x8010
    VMStackPush 0x8010
    VMStackPushConst 3
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_00AC
    MessageWindowCloseAll
    ActorCommandExec 0, PokemonLeague_Movement_VeteranPrepare_VeteranM_1
    ActorCommandWait

L_00AC:
    // "You might want to prepare here.\nBecause if you lose even once,[f000]븀\u0000\nyou have to start all over again!"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague_Text_MightWantPrepareHere, 0, 1, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, PokemonLeague_Movement_VeteranPrepare_VeteranM_2
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokemonLeague_Trigger_ChallengeWarning:
    ActorsPauseAll
    ActorCommandExec 1, PokemonLeague_Movement_ChallengeWarning_VeteranM_1
    ActorCommandWait
    PlayerGetDirection 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_00F9
    ActorCommandExec 255, PokemonLeague_Movement_ChallengeWarning_Player_1
    ActorCommandWait

L_00F9:
    VMStackPushFlag EVENT_FLAG_POKEMON_LEAGUE_SEEN_CHALLENGE_WARNING
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0128
    // "The Pokémon League is a place where you\nboth pursue strength and express it.[f000]븁\u0000\nThe way to express it is simple...[f000]븁\u0000\nYou just have to beat the Elite Four and\nthe Champion![f000]븁\u0000\nYou can start your challenge by battling\nany of the Elite Four, and if you defeat[f000]븀\u0000\nthem all, you can challenge the Champion![f000]븁\u0000\nHowever! I warn you, once you start\nyour challenge, there's no turning back.[f000]븁\u0000\nYou must keep battling until you defeat\nthem all...or are defeated yourself.[f000]븁\u0000\nDo you want to go in?"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague_Text_PokemonLeaguePlaceWhere, 1, 5, 0
    FlagSet EVENT_FLAG_POKEMON_LEAGUE_SEEN_CHALLENGE_WARNING
    HollowRivalSetValue 1, 39
    VMJump L_0134

L_0128:
    // "Once you start your challenge,\nyou cannot leave until you win against all[f000]븀\u0000\nor lose! Do you want to go in?"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague_Text_OnceStartChallengeCannot, 1, 5, 0

L_0134:
    YesNoWindow 0x8010
    PlayerGetGPosition 0x8008, 0x8009
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01B7
    // "Then, proceed![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague_Text_ThenProceed, 1, 5, 0
    MessageWindowCloseAll
    VMStackPush 0x8008
    VMStackPushConst 31
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0180
    ActorCommandExec 1, PokemonLeague_Movement_ChallengeWarning_VeteranM_2
    VMJump L_01A9

L_0180:
    VMStackPush 0x8008
    VMStackPushConst 32
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01A1
    ActorCommandExec 1, PokemonLeague_Movement_ChallengeWarning_VeteranM_3
    VMJump L_01A9

L_01A1:
    ActorCommandExec 1, PokemonLeague_Movement_ChallengeWarning_VeteranM_4

L_01A9:
    ActorCommandWait
    WorkSetConst EVENT_WORK_POKEMON_LEAGUE_CHALLENGE_WARNING_STATE, 1
    VMJump L_01CF

L_01B7:
    // "Don't neglect preparation![f000]븁\u0000\nGo through the entrance there, and\nprepare as much as possible. Make sure[f000]븀\u0000\nyour Pokémon are fully recovered![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague_Text_DontNeglectPreparationGo, 1, 5, 0
    MessageWindowCloseAll
    ActorCommandExec 255, PokemonLeague_Movement_ChallengeWarning_Player_2
    ActorCommandWait

L_01CF:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PokemonLeague_Movement_ChallengeWarning_VeteranM_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

PokemonLeague_Movement_ChallengeWarning_Player_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PokemonLeague_Movement_VeteranPrepare_VeteranM_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PokemonLeague_Movement_VeteranPrepare_VeteranM_1:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PokemonLeague_Movement_ChallengeWarning_VeteranM_2:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PokemonLeague_Movement_ChallengeWarning_VeteranM_3:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PokemonLeague_Movement_ChallengeWarning_VeteranM_4:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PokemonLeague_Movement_ChallengeWarning_Player_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

PokemonLeague_Event_CameraPlaceName:
    ActorsPauseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 1055, 0, 0x150000, 0x208000, 0x4a6a0, 0x398000, 1
    EvCameraWait
    FadeInBlack
    EvCameraMoveTo 1055, 0, 0x150000, 0x208000, 0, 0x398000, 110
    CallPlaceNameDisplay
    VMSleep 96
    FadeWait
    FadeEx 3, 0, 16, 4
    EvCameraWait
    FadeExWait
    EvCameraMoveTo 6563, 0, 0x160000, 0x208000, 0x186a0, 0x398000, 1
    EvCameraWait
    FadeEx 3, 16, 0, 4
    EvCameraMoveToDefault 60
    VMSleep 40
    ActorCommandExec 255, PokemonLeague_Movement_CameraPlaceName_Player
    EvCameraWait
    ActorCommandWait
    FadeExWait
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PokemonLeague_Movement_CameraPlaceName_Player:
    Move MOVEMENT_WALK_UP_8F, 3
    MoveEnd
