#include "asm/field_script.inc"
#include "text/script/route_23.h"

    ScriptEntry Route23_Init_SetFlag
    ScriptEntry Route23_Trigger_AzelfAppears
    ScriptEntry Route23_Npc_AzelfBattle
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

Route23_Init_SetFlag:
    VMStackPushFlag EVENT_FLAG_ROUTE_23_HIDE_AZELF
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_ROUTE_23_AZELF_APPEARS_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_004D
    FlagSet EVENT_FLAG_ROUTE_23_HIDE_AZELF
    WorkSetConst EVENT_WORK_ROUTE_23_AZELF_APPEARS_STATE, 1

L_004D:
    VMHalt

Route23_Trigger_AzelfAppears:
    ActorsPauseAll
    // "A mysterious presence can be felt here!\nCheck the surrounding area?"
    SystemMessage Route23_Text_MysteriousPresenceCanFelt, 2
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00F8
    MessageWindowCloseAll
    FlagReset EVENT_FLAG_ROUTE_23_HIDE_AZELF
    WorkSetConst EVENT_WORK_ROUTE_23_AZELF_APPEARS_STATE, 2
    PlayerGetDirection 0x8020
    VMStackPush 0x8020
    VMStackPushConst 2
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_009B
    ActorCommandExec 255, Route23_Movement_AzelfAppears_Player
    ActorCommandWait

L_009B:
    VMSleep 30
    PVPlay 482, 0
    // "Kyuuun!"
    InfoMessage Route23_Text_Kyuuun, 1
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    PlayerGetGPosition 0x8021, 0x8022
    ActorAdd 16
    ActorSetGPosition 16, 575, 8, 90, 3
    WorkSub 0x8021, 2
    ActorMoveLinear 16, 0x8021, 6, 0x8022, 32
    ActorSetGPosition 16, 0x8021, 6, 0x8022, 2
    ActorCommandExec 16, Route23_Movement_AzelfAppears_PokemonAzelf
    ActorCommandWait
    VMSleep 16
    VMJump L_00FA

L_00F8:
    MessageWindowCloseAll

L_00FA:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route23_Npc_AzelfBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 482, 0
    // "Kyuuun!"
    ScreamMessage Route23_Text_Kyuuun, 2
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    CallWildBattle 482, 65, 1
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_014E
    FlagSet EVENT_FLAG_ROUTE_23_HIDE_AZELF
    WorkSetConst EVENT_WORK_ROUTE_23_AZELF_APPEARS_STATE, 3
    ActorDelete 16
    CallWildBattleEnd
    VMJump L_0150

L_014E:
    CallWildLose

L_0150:
    WildBattleGetResult 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_0167
    VMJump L_0171

L_0167:
    FlagSet EVENT_FLAG_ROUTE_23_AZELF_ENCOUNTERED
    VMJump L_01A1

L_0171:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_0191
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0191
    VMJump L_01A1

L_0191:
    // "Azelf went flying off somewhere..."
    SystemMessage Route23_Text_AzelfWentFlyingOff, 2
    LastKeyWait
    SystemMessageClose
    VMJump L_01A1

L_01A1:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

Route23_Movement_AzelfAppears_Player:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route23_Movement_AzelfAppears_PokemonAzelf:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
