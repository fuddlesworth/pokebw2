#include "asm/field_script.inc"
#include "text/script/celestial_tower_4.h"

    ScriptEntry CelestialTower4_Init_SetPosition
    ScriptEntry CelestialTower4_Npc_ClerkLana
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

CelestialTower4_Init_SetPosition:
    VMStackPush EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE
    VMStackPushConst 4
    VMStackCmp CMP_GE
    VMStackPushFlag EVENT_FLAG_CELESTIAL_TOWER_4_HIDE_CLERK_LANA
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_004B
    ActorSetGPosition 1, 17, 0, 23, 0

L_004B:
    VMHalt

CelestialTower4_Npc_ClerkLana:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00FF
    // "Not hearing the peal of the bell\nmeans no happily ever after...[f000]븀\u0000\nIf we keep it from ringing,[f000]븀\u0000\nthen those two will never find happiness.[f000]븁\u0000\nThat's why I can't let you\ngo one step further![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CelestialTower4_Text_NotHearingPealBell, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_CLERK_F_LANA, 0, 0
    VMCall L_0126
    // "People who don't give any love\nshouldn't ask for any...[f000]븀\u0000\nfrom people or Pokémon."
    ParentActorMessage MSGFILE_SCRIPT, CelestialTower4_Text_PeopleWhoDontGive, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE, 4
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 17
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00DF
    ActorWalkRoute 1, 17, 21, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 1, CelestialTower4_Movement_ClerkLana_ClerkF_1
    ActorCommandWait
    VMJump L_00F9

L_00DF:
    ActorWalkRoute 1, 17, 23, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 1, CelestialTower4_Movement_ClerkLana_ClerkF_2
    ActorCommandWait

L_00F9:
    VMJump L_0120

L_00FF:
    VMStackPush EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE
    VMStackPushConst 4
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0120
    // "People who don't give any love\nshouldn't ask for any...[f000]븀\u0000\nfrom people or Pokémon."
    ParentActorMessage MSGFILE_SCRIPT, CelestialTower4_Text_PeopleWhoDontGive, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0120:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0126:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0145
    CallTrainerBattleEnd
    VMJump L_0147

L_0145:
    CallTrainerLose

L_0147:
    VMReturn
    .balign 4, 0

CelestialTower4_Movement_ClerkLana_ClerkF_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

CelestialTower4_Movement_ClerkLana_ClerkF_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
