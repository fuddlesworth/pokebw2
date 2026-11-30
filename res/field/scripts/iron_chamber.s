#include "asm/field_script.inc"
#include "text/script/iron_chamber.h"

    ScriptEntry IronChamber_Init_Setup
    ScriptEntry IronChamber_Trigger_LeaveToRuins
    ScriptEntry IronChamber_Event_FadeIn
    ScriptEntry IronChamber_Bg_Inscription
    ScriptEntry IronChamber_Bg_SteelPowerInscription
    ScriptEntry IronChamber_Npc_RegisteelBattle
    ScriptEntriesEnd

IronChamber_Init_Setup:
    VMHalt

IronChamber_Trigger_LeaveToRuins:
    ActorsPauseAll
    ActorCommandExec 255, IronChamber_Movement_LeaveToRuins_Player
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

IronChamber_Movement_LeaveToRuins_Player:
    Move MOVEMENT_WALK_DOWN_16F, 1
    MoveEnd

IronChamber_Event_FadeIn:
    ActorsPauseAll
    FadeInBlack
    ActorCommandExec 255, IronChamber_Movement_FadeIn_Player
    ActorCommandWait
    FadeWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

IronChamber_Movement_FadeIn_Player:
    Move MOVEMENT_WALK_UP_16F, 2
    MoveEnd

IronChamber_Bg_Inscription:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "Iron Chamber"
    InfoMessage IronChamber_Text_IronChamber, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IronChamber_Bg_SteelPowerInscription:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It protects this place\nwith the power of steel."
    InfoMessage IronChamber_Text_ProtectsPlacePowerSteel, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

IronChamber_Npc_RegisteelBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "The Pokémon statue that exudes the\npower of steel started moving![f000]븁\u0000"
    SystemMessage IronChamber_Text_PokemonStatueExudesPower, 2
    SystemMessageClose
    PlayerGetDirection 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_00BF
    VMJump L_00CD

L_00BF:
    ActorCommandExec 0, IronChamber_Movement_RegisteelBattle_Npc0_1
    VMJump L_0130

L_00CD:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_00E0
    VMJump L_00EE

L_00E0:
    ActorCommandExec 0, IronChamber_Movement_RegisteelBattle_Npc0_2
    VMJump L_0130

L_00EE:
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0101
    VMJump L_010F

L_0101:
    ActorCommandExec 0, IronChamber_Movement_RegisteelBattle_Npc0_3
    VMJump L_0130

L_010F:
    WorkCmpConst 0x8010, 3
    VMJumpIf CMP_EQ, L_0122
    VMJump L_0130

L_0122:
    ActorCommandExec 0, IronChamber_Movement_RegisteelBattle_Npc0_4
    VMJump L_0130

L_0130:
    ActorCommandWait
    PVPlay 379, 0
    // "Ji-ji-ze-ji-zoh..."
    ScreamMessage IronChamber_Text_JiJiZeJi, 2
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    CallWildBattle 379, 65, 1
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0172
    FlagSet EVENT_FLAG_IRON_CHAMBER_HIDE_REGISTEEL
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
    // "Registeel disappeared deep\ninto the ruins..."
    SystemMessage IronChamber_Text_RegisteelDisappearedDeepInto, 2
    LastKeyWait
    SystemMessageClose
    VMJump L_01C5

L_01A8:
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_01BB
    VMJump L_01C5

L_01BB:
    FlagSet EVENT_FLAG_IRON_CHAMBER_REGISTEEL_ENCOUNTERED
    VMJump L_01C5

L_01C5:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

IronChamber_Movement_RegisteelBattle_Npc0_2:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

IronChamber_Movement_RegisteelBattle_Npc0_1:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

IronChamber_Movement_RegisteelBattle_Npc0_4:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

IronChamber_Movement_RegisteelBattle_Npc0_3:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd
