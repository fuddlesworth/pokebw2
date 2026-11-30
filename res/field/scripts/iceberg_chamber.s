#include "asm/field_script.inc"
#include "text/script/iceberg_chamber.h"

    ScriptEntry IcebergChamber_Init_Flags
    ScriptEntry IcebergChamber_Trigger_WarpOut
    ScriptEntry IcebergChamber_Event_FadeIn
    ScriptEntry IcebergChamber_Bg_Inscription
    ScriptEntry IcebergChamber_Bg_IceInscription
    ScriptEntry IcebergChamber_Npc_Regice
    ScriptEntriesEnd

IcebergChamber_Init_Flags:
    VMHalt

IcebergChamber_Trigger_WarpOut:
    ActorsPauseAll
    ActorCommandExec 255, IcebergChamber_Movement_WarpOut_Player
    VMSleep 4
    FadeOutBlack
    ActorCommandWait
    FadeWait
    RTReserveScript SCRIPT_ID(UndergroundRuins_Event_ChamberCutscene)
    MapChangeCore ZONE_UNDERGROUND_RUINS, 15, 0, 0, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

IcebergChamber_Movement_WarpOut_Player:
    Move MOVEMENT_WALK_DOWN_16F, 1
    MoveEnd

IcebergChamber_Event_FadeIn:
    ActorsPauseAll
    FadeInBlack
    ActorCommandExec 255, IcebergChamber_Movement_FadeIn_Player
    ActorCommandWait
    FadeWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

IcebergChamber_Movement_FadeIn_Player:
    Move MOVEMENT_WALK_UP_16F, 2
    MoveEnd

IcebergChamber_Bg_Inscription:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Iceberg Chamber"
    InfoMessage IcebergChamber_Text_IcebergChamber, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcebergChamber_Bg_IceInscription:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It protects this place\nwith the power of ice."
    InfoMessage IcebergChamber_Text_ProtectsPlacePowerIce, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IcebergChamber_Npc_Regice:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "The Pokémon statue that exudes the\npower of ice started moving![f000]븁\u0000"
    SystemMessage IcebergChamber_Text_PokemonStatueExudesPower, 2
    SystemMessageClose
    PlayerGetDirection 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_00BF
    VMJump L_00CD

L_00BF:
    ActorCommandExec 0, IcebergChamber_Movement_Regice_Npc0_1
    VMJump L_0130

L_00CD:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_00E0
    VMJump L_00EE

L_00E0:
    ActorCommandExec 0, IcebergChamber_Movement_Regice_Npc0_2
    VMJump L_0130

L_00EE:
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0101
    VMJump L_010F

L_0101:
    ActorCommandExec 0, IcebergChamber_Movement_Regice_Npc0_3
    VMJump L_0130

L_010F:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_0122
    VMJump L_0130

L_0122:
    ActorCommandExec 0, IcebergChamber_Movement_Regice_Npc0_4
    VMJump L_0130

L_0130:
    ActorCommandWait
    PVPlay 378, 0
    // "Jakiih!"
    ScreamMessage IcebergChamber_Text_Jakiih, 2
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    CallWildBattle 378, 65, 1
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0172
    FlagSet EVENT_FLAG_ICEBERG_CHAMBER_HIDE_REGICE
    ActorDelete 0x8011
    CallWildBattleEnd
    VMJump L_0174

L_0172:
    CallWildLose

L_0174:
    WildBattleGetResult 0x8010
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_0198
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0198
    VMJump L_01A8

L_0198:
    // "Regice disappeared deep\ninto the ruins..."
    SystemMessage IcebergChamber_Text_RegiceDisappearedDeepInto, 2
    LastKeyWait
    SystemMessageClose
    VMJump L_01C5

L_01A8:
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_01BB
    VMJump L_01C5

L_01BB:
    FlagSet EVENT_FLAG_ICEBERG_CHAMBER_REGICE_ENCOUNTERED
    VMJump L_01C5

L_01C5:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

IcebergChamber_Movement_Regice_Npc0_2:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

IcebergChamber_Movement_Regice_Npc0_1:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

IcebergChamber_Movement_Regice_Npc0_4:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

IcebergChamber_Movement_Regice_Npc0_3:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd
