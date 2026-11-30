#include "asm/field_script.inc"
#include "text/script/castelia_city_17.h"

    ScriptEntry CasteliaCity17_Trigger_SchoolKidNeilBattle
    ScriptEntry CasteliaCity17_Npc_JanitorWeak
    ScriptEntry CasteliaCity17_Npc_SchoolKidPresident
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

CasteliaCity17_Trigger_SchoolKidNeilBattle:
    ActorsPauseAll
    ActorCommandExec 2, CasteliaCity17_Movement_SchoolKidNeilBattle_Janitor_1
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 10
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_006B
    WorkSub 0x8022, 1
    ActorWalkRoute 2, 0x8021, 0x8022, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 2, CasteliaCity17_Movement_SchoolKidNeilBattle_Janitor_2
    ActorCommandWait
    VMJump L_0081

L_006B:
    WorkSub 0x8022, 1
    ActorWalkRoute 2, 0x8021, 0x8022, 1, 8, 1
    ActorCommandWait

L_0081:
    // "Oh! You are the Pokémon Trainer\nI met at the entrance![f000]븁\u0000\nYou've come this far. That means\nyou must be quite strong.[f000]븁\u0000\nAre you prepared to face the strongest\nperson in this building?[f000]븁\u0000\nThen, the time has come to challenge\nmy grandson, the company president![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity17_Text_OhPokemonTrainerMet, 2, 5, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    ActorCommandExec 2, CasteliaCity17_Movement_SchoolKidNeilBattle_Janitor_3
    ActorCommandExec 1, CasteliaCity17_Movement_SchoolKidNeilBattle_SchoolKidM
    ActorCommandWait
    VMStackPush 0x8021
    VMStackPushConst 11
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00E0
    WorkSub 0x8022, 1
    ActorWalkRoute 1, 0x8021, 0x8022, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 1, CasteliaCity17_Movement_SchoolKidNeilBattle_Janitor_2
    ActorCommandWait
    VMJump L_00F6

L_00E0:
    WorkSub 0x8022, 1
    ActorWalkRoute 1, 0x8021, 0x8022, 1, 8, 1
    ActorCommandWait

L_00F6:
    // "I'll show you just how much\nthis Battle Company has researched[f000]븀\u0000\nPokémon and Trainers![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity17_Text_IllShowJustHow, 1, 3, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_SCHOOL_KID_NEIL, 0, 0
    VMCall L_013E
    // "I lost...[f000]븁\u0000\nBecause you were strong,\nand I was weak.[f000]븁\u0000\nWe must do even more research\nfor Pokémon and for Trainers!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity17_Text_LostBecauseWereStrong, 1, 3, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    // "Thinking that when you win\nit's because of your Pokémon[f000]븀\u0000\nand that when you lose[f000]븀\u0000\nit's because of yourself[f000]븀\u0000\nmight make you stronger...[f000]븁\u0000\nBut enjoying yourself\nis much, much more important!"
    ActorMessage MSGFILE_SCRIPT, CasteliaCity17_Text_ThinkingWhenWinIts, 2, 5, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_CASTELIA_CITY_17_SCHOOL_KID_NEIL_BATTLE_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_013E:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_015D
    CallTrainerBattleEnd
    VMJump L_015F

L_015D:
    CallTrainerLose

L_015F:
    VMReturn

CasteliaCity17_Npc_JanitorWeak:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If you want to make a weak\nPokémon stronger, you should[f000]븀\u0000\nuse that Exp. Share.[f000]븁\u0000\nAny Pokémon that holds it receives\nExp. Points, even when it doesn't[f000]븀\u0000\nparticipate in battle!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity17_Text_IfWantMakeWeak, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaCity17_Npc_SchoolKidPresident:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My dream as president is to\nrelease a device that lets[f000]븀\u0000\npeople talk to Pokémon!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaCity17_Text_DreamPresidentReleaseDevice, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

CasteliaCity17_Movement_SchoolKidNeilBattle_Janitor_3:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    VMStackMul
    VMNop2
    RTReserveScript 1
    PokemonPartyGetSpecies 0, 15
    VMHalt
    .byte 0xfe
    .balign 4, 0

CasteliaCity17_Movement_SchoolKidNeilBattle_SchoolKidM:
    Move MOVEMENT_WALK_LEFT_8F, 2
    MoveEnd
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

CasteliaCity17_Movement_SchoolKidNeilBattle_Janitor_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

CasteliaCity17_Movement_SchoolKidNeilBattle_Janitor_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
