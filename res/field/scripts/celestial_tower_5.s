#include "asm/field_script.inc"
#include "text/script/celestial_tower_5.h"

    ScriptEntry CelestialTower5_Init_Setup
    ScriptEntry CelestialTower5_Npc_MaidTammy
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

CelestialTower5_Init_Setup:
    VMHalt

CelestialTower5_Npc_MaidTammy:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00F0
    // "I can't believe those\nthree down there lost...[f000]븁\u0000\nEven so, you're not getting past me![f000]븁\u0000\nYou're fighting for that couple,\nand I'm fighting for myself![f000]븀\u0000\nYou know which is stronger, right?![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CelestialTower5_Text_CantBelieveThoseThree, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_MAID_TAMMY, 0, 0
    VMCall L_0117
    // "I see...[f000]븁\u0000\nWe were thinking only about ourselves.\nWe sure weren't thinking about the[f000]븀\u0000\nPokémon at our sides, were we?"
    ParentActorMessage MSGFILE_SCRIPT, CelestialTower5_Text_SeeWeWereThinking, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE, 5
    FlagSet EVENT_FLAG_CELESTIAL_TOWER_2_HIDE_WAITRESS_JAN
    FlagSet EVENT_FLAG_CELESTIAL_TOWER_3_HIDE_NURSERY_AIDE_ILSE
    FlagSet EVENT_FLAG_CELESTIAL_TOWER_4_HIDE_CLERK_LANA
    FlagSet EVENT_FLAG_CELESTIAL_TOWER_5_HIDE_MAID_TAMMY
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 12
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 10
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00B6
    ActorWalkRoute 2, 11, 16, 1, 8, 1
    ActorCommandWait
    VMJump L_00D6

L_00B6:
    ActorWalkRoute 2, 12, 10, 1, 8, 0
    ActorCommandWait
    ActorWalkRoute 2, 11, 16, 1, 8, 1
    ActorCommandWait

L_00D6:
    ActorWalkRoute 2, 11, 19, 1, 8, 1
    ActorCommandWait
    ActorDelete 2
    VMJump L_0111

L_00F0:
    VMStackPush EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE
    VMStackPushConst 5
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0111
    // "I see...[f000]븁\u0000\nWe were thinking only about ourselves.\nWe sure weren't thinking about the[f000]븀\u0000\nPokémon at our sides, were we?"
    ParentActorMessage MSGFILE_SCRIPT, CelestialTower5_Text_SeeWeWereThinking, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0111:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0117:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0136
    CallTrainerBattleEnd
    VMJump L_0138

L_0136:
    CallTrainerLose

L_0138:
    VMReturn
    .balign 4, 0
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
