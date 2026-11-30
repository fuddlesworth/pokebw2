#include "asm/field_script.inc"
#include "text/script/celestial_tower.h"

    ScriptEntry CelestialTower_Init_Setup
    ScriptEntry CelestialTower_Bg_Bell
    ScriptEntry CelestialTower_Trigger_MespritAppear
    ScriptEntry CelestialTower_Npc_PokemonMesprit
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

CelestialTower_Init_Setup:
    VMStackPushFlag EVENT_FLAG_CELESTIAL_TOWER_HIDE_MESPRIT
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_CELESTIAL_TOWER_MESPRIT_APPEARS_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0051
    FlagSet EVENT_FLAG_CELESTIAL_TOWER_HIDE_MESPRIT
    WorkSetConst EVENT_WORK_CELESTIAL_TOWER_MESPRIT_APPEARS_STATE, 1

L_0051:
    VMHalt

CelestialTower_Bg_Bell:
    ActorsPauseAll
    WordSetPlayerName 0
    // "It's the Celestial Tower bell...\nWill you ring the bell?"
    InfoMessage CelestialTower_Text_ItsCelestialTowerBell, 2
    SEPlay SEQ_SE_MESSAGE
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00F0
    VMStackPushFlag EVENT_FLAG_CELESTIAL_TOWER_BELL_RUNG
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0095
    FunfestMissionBroadcast 24, 0
    FlagSet EVENT_FLAG_CELESTIAL_TOWER_BELL_RUNG

L_0095:
    FadeBgmVolume 64, 30
    SEPlay SEQ_SE_FLD_151
    // "[f000]Ā\u0001\u0000 rang the bell..."
    InfoMessage CelestialTower_Text_RangBell, 2
    WorkSetConst 0x8023, 0
    BMCreateHandleByGPosition 0x8023, 8, 16, 7
    BMHndAudioVisualAnimPlay 0x8023, 0
    BMHndAnimWait 0x8023
    BMReleaseHandle 0x8023
    SEWait
    RestoreBgmVolume 60
    // "The sound of the bell\nreverberates through the area..."
    InfoMessage CelestialTower_Text_SoundBellReverberatesThrough, 2
    LastKeyWait
    InfoMessageClose
    VMStackPush EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00EA
    WorkSetConst EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE, 6

L_00EA:
    VMJump L_00F9

L_00F0:
    // "The bell was left untouched..."
    InfoMessage CelestialTower_Text_BellLeftUntouched, 2
    LastKeyWait
    InfoMessageClose

L_00F9:
    WorkSetConst 0x8023, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CelestialTower_Trigger_MespritAppear:
    ActorsPauseAll
    // "A mysterious presence can be felt here!\nCheck the surrounding area?"
    SystemMessage CelestialTower_Text_MysteriousPresenceCanFelt, 2
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01B0
    MessageWindowCloseAll
    FlagReset EVENT_FLAG_CELESTIAL_TOWER_HIDE_MESPRIT
    WorkSetConst EVENT_WORK_CELESTIAL_TOWER_MESPRIT_APPEARS_STATE, 2
    VMSleep 30
    PVPlay 481, 0
    // "Kyauun!"
    InfoMessage CelestialTower_Text_Kyauun, 2
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    PlayerGetGPosition 0x8021, 0x8022
    ActorAdd 0
    ActorSetGPosition 0, 24, 9, 26, 2
    WorkAdd 0x8022, 2
    ActorMoveLinear 0, 0x8021, 5, 0x8022, 48
    ActorSetGPosition 0, 0x8021, 5, 0x8022, 2
    ActorCommandExec 0, CelestialTower_Movement_MespritAppear_PokemonMesprit
    VMSleep 8
    PlayerGetDirection 0x8020
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_01A4
    ActorCommandExec 255, CelestialTower_Movement_MespritAppear_Player

L_01A4:
    ActorCommandWait
    VMSleep 16
    VMJump L_01B2

L_01B0:
    MessageWindowCloseAll

L_01B2:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CelestialTower_Npc_PokemonMesprit:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 481, 0
    // "Kyauun!"
    ScreamMessage CelestialTower_Text_Kyauun, 2
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    CallWildBattle 481, 65, 1
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0206
    FlagSet EVENT_FLAG_CELESTIAL_TOWER_HIDE_MESPRIT
    WorkSetConst EVENT_WORK_CELESTIAL_TOWER_MESPRIT_APPEARS_STATE, 3
    ActorDelete 0
    CallWildBattleEnd
    VMJump L_0208

L_0206:
    CallWildLose

L_0208:
    WildBattleGetResult 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_021F
    VMJump L_0229

L_021F:
    FlagSet EVENT_FLAG_CELESTIAL_TOWER_MESPRIT_ENCOUNTERED
    VMJump L_0259

L_0229:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_0249
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0249
    VMJump L_0259

L_0249:
    // "Mesprit went flying off somewhere..."
    SystemMessage CelestialTower_Text_MespritWentFlyingOff, 2
    LastKeyWait
    SystemMessageClose
    VMJump L_0259

L_0259:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

CelestialTower_Movement_MespritAppear_PokemonMesprit:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

CelestialTower_Movement_MespritAppear_Player:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
