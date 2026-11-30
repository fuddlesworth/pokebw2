#include "asm/field_script.inc"
#include "text/script/dragonspiral_tower_9.h"

// Script plugin 14, from the zones that use this file

    ScriptEntry DragonspiralTower9_Init_Version
    ScriptEntry DragonspiralTower9_Trigger_StoneReaction
    ScriptEntry DragonspiralTower9_Npc_LegendaryDragon
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

DragonspiralTower9_Init_Version:
    GameGetVersion 0x8020
    VMStackPushFlag EVENT_FLAG_DRAGONSPIRAL_TOWER_9_HIDE_LEGENDARY_DRAGON
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_005C
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0056
    WorkSetConst EVENT_WORK_0x4020, 365
    VMJump L_005C

L_0056:
    WorkSetConst EVENT_WORK_0x4020, 364

L_005C:
    VMHalt

DragonspiralTower9_Trigger_StoneReaction:
    ActorsPauseAll
    GameGetVersion 0x8020
    SEPlay SEQ_SE_END_02
    EvCameraShake 4, 0, 4, 5, 1, 0, 1, 3
    SEWait
    VMSleep 30
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0160
    // "The Dark Stone...\nIt's trembling inside the Bag![f000]븁\u0000\nTake the Dark Stone\nout of the Bag?"
    SystemMessage DragonspiralTower9_Text_DarkStoneItsTrembling, 2
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_013D
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 16
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_00E5
    ActorWalkRoute 255, 16, 0x8022, 0, 8, 0
    ActorCommandWait
    ActorCommandExec 255, DragonspiralTower9_Movement_StoneReaction_Player_1
    ActorCommandWait

L_00E5:
    ItemSub ITEM_DARK_STONE, 1, 0x8010
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x108000, 0, 0xa8000, 30
    EvCameraWait
    VMSleep 8
    CallDT9ReleaseEvent
    BGMPlayEx 1002, 6
    FlagReset EVENT_FLAG_DRAGONSPIRAL_TOWER_9_HIDE_LEGENDARY_DRAGON
    WorkSetConst EVENT_WORK_DRAGONSPIRAL_TOWER_9_STONE_REACTION_STATE, 2
    WorkSetConst EVENT_WORK_0x4020, 365
    // "The Dark Stone draws in the aura of\nthe surroundings and converts it into[f000]븀\u0000\na powerful force, which is...now...[f000]븁\u0000\nBeing released!"
    SystemMessage DragonspiralTower9_Text_DarkStoneDrawsAura, 2
    MessageWaitAdvance
    MessageWindowCloseAll
    VMCall L_022D
    VMJump L_015A

L_013D:
    MessageWindowCloseAll
    ActorCommandExec 255, DragonspiralTower9_Movement_StoneReaction_Player_2
    ActorCommandWait
    VMSleep 8
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000 was pushed back\nby a mysterious force..."
    SystemMessage DragonspiralTower9_Text_PushedBackByMysterious, 2
    LastKeyWait
    MessageWindowCloseAll

L_015A:
    VMJump L_0227

L_0160:
    // "The Light Stone...\nIt's trembling inside the Bag![f000]븁\u0000\nTake the Light Stone\nout of the Bag?"
    SystemMessage DragonspiralTower9_Text_LightStoneItsTrembling, 2
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_020A
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 16
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_01B2
    ActorWalkRoute 255, 16, 0x8022, 0, 8, 0
    ActorCommandWait
    ActorCommandExec 255, DragonspiralTower9_Movement_StoneReaction_Player_1
    ActorCommandWait

L_01B2:
    ItemSub ITEM_LIGHT_STONE, 1, 0x8010
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x108000, 0, 0xa8000, 30
    EvCameraWait
    VMSleep 8
    CallDT9ReleaseEvent
    BGMPlayEx 1002, 6
    FlagReset EVENT_FLAG_DRAGONSPIRAL_TOWER_9_HIDE_LEGENDARY_DRAGON
    WorkSetConst EVENT_WORK_DRAGONSPIRAL_TOWER_9_STONE_REACTION_STATE, 2
    WorkSetConst EVENT_WORK_0x4020, 364
    // "The Light Stone draws in the aura of\nthe surroundings and converts it into[f000]븀\u0000\na powerful force, which is...now...[f000]븁\u0000\nBeing released!"
    SystemMessage DragonspiralTower9_Text_LightStoneDrawsAura, 2
    MessageWaitAdvance
    MessageWindowCloseAll
    VMCall L_022D
    VMJump L_0227

L_020A:
    MessageWindowCloseAll
    ActorCommandExec 255, DragonspiralTower9_Movement_StoneReaction_Player_2
    ActorCommandWait
    VMSleep 8
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000 was pushed back\nby a mysterious force..."
    SystemMessage DragonspiralTower9_Text_PushedBackByMysterious_2, 2
    LastKeyWait
    MessageWindowCloseAll

L_0227:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_022D:
    FadeOutBlackQ
    FadeWait
    GameGetVersion 0x8020
    DebugPrint 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_025C
    FieldClose
    Call3DDemo 9, 0
    FieldOpen
    VMJump L_0266

L_025C:
    FieldClose
    Call3DDemo 8, 0
    FieldOpen

L_0266:
    ActorAdd 0
    FadeInBlackQ
    FadeWait
    BGMChangeMapEx 6
    EvCameraRebind
    EvCameraEnd
    VMReturn

DragonspiralTower9_Npc_LegendaryDragon:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    WorkSetConst 0x8023, 0
    PlayerGetDirection 0x8023
    WorkCmpConst 0x8023, 1
    VMJumpIf CMP_EQ, L_029B
    VMJump L_02A9

L_029B:
    ActorCommandExec 255, DragonspiralTower9_Movement_LegendaryDragon_Player_1
    VMJump L_02EB

L_02A9:
    WorkCmpConst 0x8023, 3
    VMJumpIf CMP_EQ, L_02BC
    VMJump L_02CA

L_02BC:
    ActorCommandExec 255, DragonspiralTower9_Movement_LegendaryDragon_Player_2
    VMJump L_02EB

L_02CA:
    WorkCmpConst 0x8023, 2
    VMJumpIf CMP_EQ, L_02DD
    VMJump L_02EB

L_02DD:
    ActorCommandExec 255, DragonspiralTower9_Movement_LegendaryDragon_Player_3
    VMJump L_02EB

L_02EB:
    ActorCommandWait
    WorkSetConst 0x8023, 0
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xe5000, 0x108000, 0, 0xb9000, 6
    EvCameraWait
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0336
    ActorCommandExec 0, DragonspiralTower9_Movement_LegendaryDragon_Work00_1
    VMJump L_033E

L_0336:
    ActorCommandExec 0, DragonspiralTower9_Movement_LegendaryDragon_Work00_2

L_033E:
    ActorCommandWait
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8024, 1
    WorkOr 0x8024, 16
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0388
    PVPlay 644, 0
    // "Bazzazzazzash!"
    ScreamMessage DragonspiralTower9_Text_Bazzazzazzash, 0
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    CallWildBattle 644, 70, 0x8024
    VMJump L_03A1

L_0388:
    PVPlay 643, 0
    // "Preeeeaah!"
    ScreamMessage DragonspiralTower9_Text_Preeeeaah, 0
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    CallWildBattle 643, 70, 0x8024

L_03A1:
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03D6
    ActorDelete 0
    FlagSet EVENT_FLAG_DRAGONSPIRAL_TOWER_9_HIDE_LEGENDARY_DRAGON
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveToDefault 1
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    CallWildBattleEnd
    VMJump L_03D8

L_03D6:
    CallWildLose

L_03D8:
    WorkSetConst 0x8024, 0
    WildBattleGetResult 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_03F5
    VMJump L_03FF

L_03F5:
    FlagSet EVENT_FLAG_DRAGONSPIRAL_TOWER_9_LEGENDARY_DRAGON_ENCOUNTERED
    VMJump L_0456

L_03FF:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_041F
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_041F
    VMJump L_0456

L_041F:
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0446
    // "Zekrom went flying off somewhere..."
    SystemMessage DragonspiralTower9_Text_ZekromWentFlyingOff, 2
    LastKeyWait
    SystemMessageClose
    VMJump L_0450

L_0446:
    // "Reshiram went flying off somewhere..."
    SystemMessage DragonspiralTower9_Text_ReshiramWentFlyingOff, 2
    LastKeyWait
    SystemMessageClose

L_0450:
    VMJump L_0456

L_0456:
    VMStackPushFlag EVENT_FLAG_DRAGONSPIRAL_TOWER_9_LEGENDARY_DRAGON_DONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_046F
    VMCall L_0475

L_046F:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0475:
    ActorNew 16, 20, 0, 251, 103, 0
    ActorWalkRoute 251, 16, 14, 0, 8, 1
    ActorCommandWait
    ActorCommandExec 255, DragonspiralTower9_Movement_LegendaryDragon_Player_4
    ActorCommandWait
    GameGetVersion 0x8020
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_04B4
    VMJump L_04EB

L_04B4:
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04D9
    // "N: [f000]븉\u0001\u0001Zekrom has recognized\nyou as the new hero.[f000]븁\u0000\nThat's right! As a Trainer with a will\nstrong enough to change the world![f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DragonspiralTower9_Text_NZekromHasRecognized, 251, 0, 0
    VMJump L_04E5

L_04D9:
    // "N: [f000]븉\u0001\u0001Reshiram has recognized\nyou as the new hero.[f000]븁\u0000\nThat's right! As a Trainer with a will\nstrong enough to change the world![f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DragonspiralTower9_Text_NReshiramHasRecognized, 251, 0, 0

L_04E5:
    VMJump L_057F

L_04EB:
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_04FE
    VMJump L_0535

L_04FE:
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0523
    // "N: [f000]븉\u0001\u0001You showed Zekrom\nthe strength of your Pokémon.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DragonspiralTower9_Text_NShowedZekromStrength, 251, 0, 0
    VMJump L_052F

L_0523:
    // "N: [f000]븉\u0001\u0001You showed Reshiram\nthe strength of your Pokémon.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DragonspiralTower9_Text_NShowedReshiramStrength, 251, 0, 0

L_052F:
    VMJump L_057F

L_0535:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_0548
    VMJump L_057F

L_0548:
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_056D
    // "N: [f000]븉\u0001\u0001You're walking away from\na battle with Zekrom?[f000]븀\u0000\nWhat an amusing Trainer.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DragonspiralTower9_Text_NYoureWalkingAway, 251, 0, 0
    VMJump L_0579

L_056D:
    // "N: [f000]븉\u0001\u0001You're walking away from\na battle with Reshiram?[f000]븀\u0000\nWhat an amusing Trainer.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DragonspiralTower9_Text_NYoureWalkingAway_2, 251, 0, 0

L_0579:
    VMJump L_057F

L_057F:
    // "[f000]븉\u0001\u0001I have something to tell you.[f000]븁\u0000\nGo to the Giant Chasm!\nKyurem has returned.[f000]븁\u0000\nThat's what my friend\nhas told me.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DragonspiralTower9_Text_HaveSomethingTellGo, 251, 0, 0
    MessageWindowCloseAll
    VMSleep 20
    WordSetPlayerName 0
    // "[f000]븉\u0001\u0001[f000]Ā\u0001\u0000![f000]븁\u0000\nThe world that you desire\nfor Pokémon and humans...[f000]븁\u0000\nI look forward to seeing how\nfull of love that world is.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DragonspiralTower9_Text_WorldDesirePokemonHumans, 251, 0, 0
    MessageWindowCloseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x108000, 0, 0x118000, 32
    ActorCommandExec 251, DragonspiralTower9_Movement_LegendaryDragon_Npc251_1
    EvCameraWait
    ActorCommandWait
    ActorCommandExec 251, DragonspiralTower9_Movement_LegendaryDragon_Npc251_2
    ActorCommandWait
    // "[f000]븉\u0001\u0001Someday...[f000]븁\u0000\nPokémon and humans will be bound\ntogether without Poké Balls.[f000]븁\u0000\nThey will simply trust\nand help one another.[f000]븀\u0000\nMake that kind of world.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, DragonspiralTower9_Text_SomedayPokemonHumansWill, 251, 0, 0
    MessageWindowCloseAll
    EvCameraReturn 40
    ActorWalkRoute 251, 16, 23, 0, 8, 1
    EvCameraWait
    ActorCommandWait
    ActorDelete 251
    FlagSet EVENT_FLAG_DRAGONSPIRAL_TOWER_9_LEGENDARY_DRAGON_DONE
    FlagSet EVENT_FLAG_NS_CASTLE_5_HIDE_DRAGONSPIRAL_GUIDE
    FlagReset EVENT_FLAG_GIANT_CHASM_6_HIDE_KYUREM_AFTER
    EvCameraRebind
    EvCameraEnd
    VMReturn
    .balign 4, 0
    Move MOVEMENT_FLY_UP_INIT, 1
    MoveEnd

DragonspiralTower9_Movement_LegendaryDragon_Work00_2:
    Move 191, 1
    MoveEnd

DragonspiralTower9_Movement_LegendaryDragon_Work00_1:
    Move 191, 1
    MoveEnd

DragonspiralTower9_Movement_LegendaryDragon_Player_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

DragonspiralTower9_Movement_LegendaryDragon_Player_3:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

DragonspiralTower9_Movement_LegendaryDragon_Player_1:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

DragonspiralTower9_Movement_StoneReaction_Player_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

DragonspiralTower9_Movement_LegendaryDragon_Player_4:
    Move MOVEMENT_STAY_WALK_DOWN_16F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

DragonspiralTower9_Movement_LegendaryDragon_Npc251_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

DragonspiralTower9_Movement_StoneReaction_Player_2:
    Move MOVEMENT_STAY_WALK_UP_4F, 2
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

DragonspiralTower9_Movement_LegendaryDragon_Npc251_1:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_DOWN_16F, 1
    Move MOVEMENT_WAIT_16F, 3
    Move MOVEMENT_ANIM_WAIT_END_INIT10_SE, 1
    MoveEnd
