#include "asm/field_script.inc"
#include "text/script/celestial_tower_3.h"

    ScriptEntry CelestialTower3_Init_SetPosition
    ScriptEntry CelestialTower3_Npc_NurseryAideIlse
    ScriptEntry CelestialTower3_Npc_SchoolKidAlberta
    ScriptEntry CelestialTower3_Trigger_SchoolKidAlberta
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

CelestialTower3_Init_SetPosition:
    VMStackPush EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE
    VMStackPushConst 3
    VMStackCmp CMP_GE
    VMStackPushFlag EVENT_FLAG_CELESTIAL_TOWER_3_HIDE_NURSERY_AIDE_ILSE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0053
    ActorSetGPosition 2, 14, 0, 7, 1

L_0053:
    VMHalt

CelestialTower3_Npc_NurseryAideIlse:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0107
    // "I'm invincible now!\n'Cause I'm full of hate![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CelestialTower3_Text_ImInvincibleNowCause, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_NURSERY_AIDE_ILSE, 0, 0
    VMCall L_01AB
    // "Why... How come?[f000]븁\u0000\nAll I wanted to do was raise the same\nPokémon as he did and battle together!"
    ParentActorMessage MSGFILE_SCRIPT, CelestialTower3_Text_WhyHowComeAll, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE, 3
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 14
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 7
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00E7
    ActorWalkRoute 2, 14, 9, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 2, CelestialTower3_Movement_NurseryAideIlse_NurseryAide_1
    ActorCommandWait
    VMJump L_0101

L_00E7:
    ActorWalkRoute 2, 14, 7, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 2, CelestialTower3_Movement_NurseryAideIlse_NurseryAide_2
    ActorCommandWait

L_0101:
    VMJump L_0128

L_0107:
    VMStackPush EVENT_WORK_CELESTIAL_TOWER_BELL_NPC_ORDER_STATE
    VMStackPushConst 3
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_0128
    // "Why... How come?[f000]븁\u0000\nAll I wanted to do was raise the same\nPokémon as he did and battle together!"
    ParentActorMessage MSGFILE_SCRIPT, CelestialTower3_Text_WhyHowComeAll, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0128:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CelestialTower3_Npc_SchoolKidAlberta:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    TrainerFlagGet TRAINER_SCHOOL_KID_ALBERTA, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0197
    TrainerBGMPlayPush TRAINER_SCHOOL_KID_ALBERTA
    // "Thanks to my little Litwick's light,\nmy victory is coming into view![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CelestialTower3_Text_ThanksLittleLitwicksLight, 0, 0
    ActorMessageClose
    CallTrainerBattle TRAINER_SCHOOL_KID_ALBERTA, 0, 0
    VMCall L_01AB
    WorkSetConst EVENT_WORK_CELESTIAL_TOWER_3_SCHOOL_KID_ALBERTA_STATE, 1
    FlagSet EVENT_FLAG_CELESTIAL_TOWER_3_TALKED_TO_SCHOOL_KID_ALBERTA
    FlagSet EVENT_FLAG_CELESTIAL_TOWER_3_HIDE_SCHOOL_KID_ALBERTA
    FlagReset EVENT_FLAG_MISTRALTON_CITY_POKEMON_CENTER_HIDE_SCHOOL_KID
    TrainerFlagSet TRAINER_SCHOOL_KID_ALBERTA
    // "Losing a battle is so draining.\nI feel really burned out somehow."
    ParentActorMessage MSGFILE_SCRIPT, CelestialTower3_Text_LosingBattleDrainingFeel, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_01A5

L_0197:
    // "Losing a battle is so draining.\nI feel really burned out somehow."
    ParentActorMessage MSGFILE_SCRIPT, CelestialTower3_Text_LosingBattleDrainingFeel, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_01A5:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_01AB:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01CA
    CallTrainerBattleEnd
    VMJump L_01CC

L_01CA:
    CallTrainerLose

L_01CC:
    VMReturn

CelestialTower3_Trigger_SchoolKidAlberta:
    ActorsPauseAll
    TrainerBGMPlayPush TRAINER_SCHOOL_KID_ALBERTA
    ActorCommandExec 3, CelestialTower3_Movement_SchoolKidAlberta_SchoolKidF
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    WorkSub 0x8022, 1
    ActorWalkRoute 3, 0x8021, 0x8022, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 255, CelestialTower3_Movement_NurseryAideIlse_NurseryAide_1
    ActorCommandWait
    // "Thanks to my little Litwick's light,\nmy victory is coming into view![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CelestialTower3_Text_ThanksLittleLitwicksLight, 3, 0, 0
    ActorMessageClose
    CallTrainerBattle TRAINER_SCHOOL_KID_ALBERTA, 0, 0
    VMCall L_01AB
    WorkSetConst EVENT_WORK_CELESTIAL_TOWER_3_SCHOOL_KID_ALBERTA_STATE, 1
    FlagSet EVENT_FLAG_CELESTIAL_TOWER_3_TALKED_TO_SCHOOL_KID_ALBERTA
    FlagSet EVENT_FLAG_CELESTIAL_TOWER_3_HIDE_SCHOOL_KID_ALBERTA
    FlagReset EVENT_FLAG_MISTRALTON_CITY_POKEMON_CENTER_HIDE_SCHOOL_KID
    TrainerFlagSet TRAINER_SCHOOL_KID_ALBERTA
    // "Losing a battle is so draining.\nI feel really burned out somehow."
    ActorMessage MSGFILE_SCRIPT, CelestialTower3_Text_LosingBattleDrainingFeel, 3, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CelestialTower3_Movement_NurseryAideIlse_NurseryAide_1:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

CelestialTower3_Movement_NurseryAideIlse_NurseryAide_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CelestialTower3_Movement_SchoolKidAlberta_SchoolKidF:
    Move MOVEMENT_SET_ANIM10_3, 1
    MoveEnd
