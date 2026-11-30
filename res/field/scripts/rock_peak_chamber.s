#include "asm/field_script.inc"
#include "text/script/rock_peak_chamber.h"

    ScriptEntry RockPeakChamber_Init_Empty
    ScriptEntry RockPeakChamber_Trigger_WarpToRuins
    ScriptEntry RockPeakChamber_Event_FadeIn
    ScriptEntry RockPeakChamber_Sign_Chamber
    ScriptEntry RockPeakChamber_Bg_RockPower
    ScriptEntry RockPeakChamber_Npc_RegirockBattle
    ScriptEntriesEnd

RockPeakChamber_Init_Empty:
    VMHalt

RockPeakChamber_Trigger_WarpToRuins:
    ActorsPauseAll
    ActorCommandExec 255, RockPeakChamber_Movement_WarpToRuins_Player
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

RockPeakChamber_Movement_WarpToRuins_Player:
    Move MOVEMENT_WALK_DOWN_16F, 1
    MoveEnd

RockPeakChamber_Event_FadeIn:
    ActorsPauseAll
    FadeInBlack
    ActorCommandExec 255, RockPeakChamber_Movement_FadeIn_Player
    ActorCommandWait
    FadeWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

RockPeakChamber_Movement_FadeIn_Player:
    Move MOVEMENT_WALK_UP_16F, 2
    MoveEnd

RockPeakChamber_Sign_Chamber:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Rock Peak Chamber"
    InfoMessage RockPeakChamber_Text_RockPeakChamber, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RockPeakChamber_Bg_RockPower:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It protects this place\nwith the power of rock."
    InfoMessage RockPeakChamber_Text_ProtectsPlacePowerRock, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RockPeakChamber_Npc_RegirockBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "The Pokémon statue that exudes the\npower of rock started moving![f000]븁\u0000"
    SystemMessage RockPeakChamber_Text_PokemonStatueExudesPower, 2
    SystemMessageClose
    PlayerGetDirection 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_00BF
    VMJump L_00CD

L_00BF:
    ActorCommandExec 0, RockPeakChamber_Movement_RegirockBattle_Npc0_1
    VMJump L_0130

L_00CD:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_00E0
    VMJump L_00EE

L_00E0:
    ActorCommandExec 0, RockPeakChamber_Movement_RegirockBattle_Npc0_2
    VMJump L_0130

L_00EE:
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0101
    VMJump L_010F

L_0101:
    ActorCommandExec 0, RockPeakChamber_Movement_RegirockBattle_Npc0_3
    VMJump L_0130

L_010F:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_0122
    VMJump L_0130

L_0122:
    ActorCommandExec 0, RockPeakChamber_Movement_RegirockBattle_Npc0_4
    VMJump L_0130

L_0130:
    ActorCommandWait
    PVPlay 377, 0
    // "Zaza zari za..."
    ScreamMessage RockPeakChamber_Text_ZazaZariZa, 2
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    CallWildBattle 377, 65, 1
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0172
    FlagSet EVENT_FLAG_ROCK_PEAK_CHAMBER_HIDE_REGIROCK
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
    // "Regirock disappeared deep\ninto the ruins..."
    SystemMessage RockPeakChamber_Text_RegirockDisappearedDeepInto, 2
    LastKeyWait
    SystemMessageClose
    VMJump L_01EA

L_01A8:
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_01BB
    VMJump L_01EA

L_01BB:
    FlagSet EVENT_FLAG_ROCK_PEAK_CHAMBER_REGIROCK_ENCOUNTERED
    GameGetVersion 0x8010
    VMStackPush 0x8010
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01E0
    CallUnovaLinkKeyUnlock 3
    VMJump L_01E4

L_01E0:
    CallUnovaLinkKeyUnlock 4

L_01E4:
    VMJump L_01EA

L_01EA:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RockPeakChamber_Movement_RegirockBattle_Npc0_2:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

RockPeakChamber_Movement_RegirockBattle_Npc0_1:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

RockPeakChamber_Movement_RegirockBattle_Npc0_4:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

RockPeakChamber_Movement_RegirockBattle_Npc0_3:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd
