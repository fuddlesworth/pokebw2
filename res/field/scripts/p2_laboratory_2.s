#include "asm/field_script.inc"
#include "text/script/p2_laboratory_2.h"

    ScriptEntry P2Laboratory2_Npc_ScientistDudley
    ScriptEntry P2Laboratory2_Bg_Memo
    ScriptEntry P2Laboratory2_Init_ResetFlags
    ScriptEntry P2Laboratory2_Init_BattleScientist
    ScriptEntry P2Laboratory2_Init_SetPosition
    ScriptEntriesEnd

P2Laboratory2_Init_ResetFlags:
    FlagReset EVENT_FLAG_P2_LABORATORY_2_HIDE_SCIENTIST_DUDLEY
    VMStackPush EVENT_WORK_P2_LABORATORY_BATTLE_SCIENTIST_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0066
    WorkSetConst 0x8020, 0
    PokemonPartyFindEx 649, 0, 0x8020, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_005C
    WorkSetConst EVENT_WORK_P2_LABORATORY_BATTLE_SCIENTIST_STATE, 1
    VMJump L_0060

L_005C:
    FlagSet EVENT_FLAG_P2_LABORATORY_2_HIDE_SCIENTIST_DUDLEY

L_0060:
    WorkSetConst 0x8020, 0

L_0066:
    VMHalt

P2Laboratory2_Init_SetPosition:
    VMStackPush EVENT_WORK_P2_LABORATORY_BATTLE_SCIENTIST_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0087
    ActorSetGPosition 0, 6, 0, 5, 1

L_0087:
    VMHalt

P2Laboratory2_Init_BattleScientist:
    ActorsPauseAll
    WorkSetConst EVENT_WORK_P2_LABORATORY_BATTLE_SCIENTIST_STATE, 2
    VMCall L_012A
    // "Battle the Scientist?"
    SystemMessage P2Laboratory2_Text_BattleScientist, 0
    YesNoWindow 0x8010
    SystemMessageClose
    VMCall L_020E
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

P2Laboratory2_Npc_ScientistDudley:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    WorkCmpConst EVENT_WORK_P2_LABORATORY_BATTLE_SCIENTIST_STATE, 2
    VMJumpIf CMP_EQ, L_00CA
    VMJump L_00FB

L_00CA:
    // "So you want to battle me?!"
    ActorMessage MSGFILE_SCRIPT, P2Laboratory2_Text_WantBattle, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00EF
    ActorMessageClose

L_00EF:
    VMCall L_020E
    VMJump L_0124

L_00FB:
    WorkCmpConst EVENT_WORK_P2_LABORATORY_BATTLE_SCIENTIST_STATE, 3
    VMJumpIf CMP_EQ, L_010E
    VMJump L_0124

L_010E:
    // "I've given you all of the Drives.\nUse them how you wish..."
    ActorMessage MSGFILE_SCRIPT, P2Laboratory2_Text_IveGivenAllDrives, 0, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0124

L_0124:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_012A:
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x68000, 0, 0x38000, 16
    EvCameraWait
    ActorCommandExec 0, P2Laboratory2_Movement_ScientistDudley_ScientistM52_1
    ActorCommandWait
    // "Oh, it's just a kid...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, P2Laboratory2_Text_OhItsJustKid, 0, 0, 0
    ActorMessageClose
    ActorCommandExec 0, P2Laboratory2_Movement_ScientistDudley_ScientistM52_2
    ActorCommandExec 255, P2Laboratory2_Movement_ScientistDudley_Player
    ActorCommandWait
    // "You... It couldn't be...[f000]븁\u0000\nThe fact that you are here means you\ncame to learn about the secret[f000]븀\u0000\nof Genesect![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, P2Laboratory2_Text_CouldntFactHereMeans, 0, 0, 0
    ActorMessageClose
    EvCameraMoveTo 9688, 0, 0xed000, 0x68000, 0, 0x48000, 8
    ActorCommandExec 0, P2Laboratory2_Movement_ScientistDudley_ScientistM52_3
    ActorCommandWait
    EvCameraWait
    // "We, Team Plasma, revived Genesect from\na Fossil.[f000]븁\u0000\nThen we enhanced the Pokémon with the\npower of science![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, P2Laboratory2_Text_WeTeamPlasmaRevived, 0, 0, 0
    ActorMessageClose
    // "It is the strongest Pokémon in history!![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, P2Laboratory2_Text_StrongestPokemonHistory, 0, 0, 1
    ActorMessageClose
    EvCameraMoveToDefault 12
    ActorCommandExec 0, P2Laboratory2_Movement_ScientistDudley_ScientistM52_3
    ActorCommandWait
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    // "But, our lord N was not interested in\nthis Genesect that was modified by the[f000]븀\u0000\npower of science![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, P2Laboratory2_Text_ButOurLordN, 0, 0, 0
    ActorMessageClose
    // "“Science damages the natural beauty\nof Pokémon! They're perfect beings!\"[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, P2Laboratory2_Text_ScienceDamagesNaturalBeauty, 0, 0, 1
    ActorMessageClose
    // "That's what he said...[f000]븁\u0000\nSo our research was halted, and this\nfacility was closed...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, P2Laboratory2_Text_ThatsWhatHeSaid, 0, 0, 0
    ActorMessageClose
    // "However!!\nThe Genesect research is all mine![f000]븁\u0000\nSo if you want to know Genesect's\nsecret, you'll have to beat me in battle![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, P2Laboratory2_Text_HoweverGenesectResearchAll, 0, 0, 1
    ActorMessageClose
    VMReturn

L_020E:
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0341
    CallTrainerBattle TRAINER_SCIENTIST_DUDLEY, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_024E
    VMCall L_0353
    CallTrainerBattleEnd
    VMJump L_0250

L_024E:
    CallTrainerLose

L_0250:
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    GameGetVersion 0x8021
    VMStackPush 0x8021
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_028B
    WorkSetConst 0x8022, 117
    WorkSetConst 0x8023, 118
    VMJump L_0297

L_028B:
    WorkSetConst 0x8022, 116
    WorkSetConst 0x8023, 119

L_0297:
    // "I've lost everything...[f000]븁\u0000\nI forgot my duty as a Scientist is\nto make the world happy.[f000]븁\u0000\nSo, this must be what I get for trying to\nmake a Pokémon into a tool for fighting...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, P2Laboratory2_Text_IveLostEverythingForgot, 0, 0, 0
    ActorMessageClose
    // "I'm going to wash my hands of this\nGenesect matter...[f000]븁\u0000\nI don't need this anymore...\nI'll give it to you.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, P2Laboratory2_Text_ImGoingWashHands, 0, 0, 0
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 0x8022
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "The item I just gave you was made\nfor Genesect.[f000]븁\u0000\nWhen it holds an item like this, it\nchanges the type of the move called[f000]븀\u0000\nTechno Blast, so it can always have[f000]븀\u0000\nan advantage.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, P2Laboratory2_Text_ItemJustGaveMade, 0, 0, 0
    ActorMessageClose
    ActorCommandExec 0, P2Laboratory2_Movement_ScientistDudley_ScientistM52_4
    ActorCommandWait
    // "There was another one in my\nother pocket...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, P2Laboratory2_Text_ThereAnotherOneOther, 0, 0, 0
    ActorMessageClose
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 0x8023
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    ActorCommandExec 0, P2Laboratory2_Movement_ScientistDudley_ScientistM52_5
    ActorCommandWait
    WorkSetConst EVENT_WORK_P2_LABORATORY_BATTLE_SCIENTIST_STATE, 3
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8021, 0
    VMJump L_0351

L_0341:
    // "There sure are some very cowardly\nTrainers, aren't there!"
    ActorMessage MSGFILE_SCRIPT, P2Laboratory2_Text_ThereSureSomeVery, 0, 0, 0
    LastKeyWait
    ActorMessageClose

L_0351:
    VMReturn

L_0353:
    ActorSetGPosition 0, 6, 0, 5, 1
    ActorSetGPosition 255, 6, 0, 6, 0
    VMReturn

P2Laboratory2_Bg_Memo:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "There is a memo stuck to the\nside of the monitor.[f000]븁\u0000\nRead it?"
    SystemMessage P2Laboratory2_Text_ThereMemoStuckSide, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0398
    // "“My lord N apparently rejected\nmy research...[f000]븀\u0000\nBut my research is necessary for[f000]븀\u0000\nTeam Plasma to reach its goal...[f000]븀\u0000\nThe strongest Pokémon...\"[f000]븁\u0000\nThe rest of the memo is torn and\nimpossible to read."
    SystemMessage P2Laboratory2_Text_LordNApparentlyRejected, 0
    LastKeyWait

L_0398:
    SystemMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

P2Laboratory2_Movement_ScientistDudley_Player:
    Move MOVEMENT_WALK_UP_8F, 3
    MoveEnd

P2Laboratory2_Movement_ScientistDudley_ScientistM52_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_WAIT_15F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    MoveEnd

P2Laboratory2_Movement_ScientistDudley_ScientistM52_2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

P2Laboratory2_Movement_ScientistDudley_ScientistM52_3:
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

P2Laboratory2_Movement_ScientistDudley_ScientistM52_4:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

P2Laboratory2_Movement_ScientistDudley_ScientistM52_5:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
