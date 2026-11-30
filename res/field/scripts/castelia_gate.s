#include "asm/field_script.inc"
#include "text/script/castelia_gate.h"

    ScriptEntry CasteliaGate_Bg_GateBoard
    ScriptEntry CasteliaGate_Trigger_BiancaDowsingMachine
    ScriptEntry CasteliaGate_Npc_PokemonBreederRoute4
    ScriptEntry CasteliaGate_Npc_GateAttendantNimbasa
    ScriptEntry CasteliaGate_Init_Setup
    ScriptEntry CasteliaGate_Init_Load
    ScriptEntry CasteliaGate_Npc_HarlequinHunt
    ScriptEntry CasteliaGate_Init_Enter
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

L_003A:
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0061
    ObjInitWarpGPosition 2, 9, 0, 11
    VMJump L_006B

L_0061:
    ObjInitWarpGPosition 1, 9, 0, 11

L_006B:
    VMReturn

CasteliaGate_Init_Setup:
    VMCall L_003A
    VMHalt

CasteliaGate_Init_Enter:
    VMCall L_003A
    VMHalt

CasteliaGate_Init_Load:
    VMHalt

CasteliaGate_Bg_GateBoard:
    ActorsPauseAll
    GimmickGateViewBoard 36
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaGate_Trigger_BiancaDowsingMachine:
    ActorsPauseAll
    FlagReset EVENT_FLAG_CASTELIA_GATE_HIDE_BIANCA_DOWSING_SCENE
    SEPlay SEQ_SE_KAIDAN
    ActorAdd 2
    SEWait
    BGMPlay SEQ_BGM_E_BERU
    TrainerCardGetSex 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C1
    // "Bianca: Heeey![f000]븁\u0000"
    InfoMessage CasteliaGate_Text_BiancaHeeey, 2
    VMJump L_00C6

L_00C1:
    // "Bianca: Hey there![f000]븁\u0000"
    InfoMessage CasteliaGate_Text_BiancaHeyThere, 2

L_00C6:
    MessageWindowCloseAll
    PlayerGetGPosition 0x8022, 0x8023
    WorkAdd 0x8023, 1
    ActorWalkRoute 2, 0x8022, 0x8023, 1, 8, 0
    VMSleep 8
    ActorCommandExec 255, CasteliaGate_Movement_BiancaDowsingMachine_Player
    ActorCommandWait
    // "When I saw you in the city,\nI just had to catch up with you![f000]븁\u0000\nHere, take this!\nThis is a Dowsing Machine![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaGate_Text_WhenSawCityJust, 2, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 471
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "You can use the Dowsing Machine\nto find places where items are hidden.[f000]븁\u0000\nIt's exciting to find an item while\nyou're looking for a Pokémon.[f000]븁\u0000\nOoh, good luck![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaGate_Text_CanUseDowsingMachine, 2, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 2, CasteliaGate_Movement_BiancaDowsingMachine_Npc2
    ActorCommandWait
    // "Oh![f000]븁\u0000\nIf you often use the Dowsing Machine,\nthe Habitat List, and so on,[f000]븀\u0000\nwhy don't you register them?[f000]븁\u0000\nEr...\nI think it's written in this book...[f000]븁\u0000\nI found it!\nOK. I'll read it.[f000]븁\u0000\n“You can use the registered item\njust by pressing the Y Button!\"[f000]븀\u0000\nSee? OK. Bye![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaGate_Text_OhIfOftenUse, 2, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 2, 5, 14, 1, 8, 0
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 2
    SEWait
    BGMChangeMap
    FlagSet EVENT_FLAG_CASTELIA_GATE_HIDE_BIANCA_DOWSING_SCENE
    WorkSetConst EVENT_WORK_CASTELIA_GATE_BIANCA_DOWSING_MACHINE_STATE, 1
    MedalDiscover 60
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaGate_Npc_PokemonBreederRoute4:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Pokémon Breeder on Route 4 past\nthis gate always challenges Trainers[f000]븀\u0000\nto battle when she sees them.[f000]븁\u0000\nJust what you expect from Route 4, which\nhas ruins. Discovery is so exciting!"
    // "The Pokémon Breeder on Route 4 past\nthis gate always challenges Trainers[f000]븀\u0000\nto battle when she sees them.[f000]븁\u0000\nJust what you expect from Route 4,\nwhich has a lot of buildings.[f000]븀\u0000\nChanges are so exciting!"
    ActorMessageVersioned 1024, CasteliaGate_Text_PokemonBreederRoute4, CasteliaGate_Text_PokemonBreederRoute4_2, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaGate_Npc_GateAttendantNimbasa:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Nimbasa City is at the end\nof Route 4."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaGate_Text_NimbasaCityEndRoute, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaGate_Npc_HarlequinHunt:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMStackPush EVENT_WORK_CASTELIA_CITY_WELCOME_STATE
    VMStackPushConst 6
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_031F
    // "Free-for-all! It's the Castelia\nHarlequin Hunt! You haven't visited...[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaGate_Text_FreeAllItsCastelia, 0, 0
    VMStackPush EVENT_WORK_CASTELIA_CITY_WELCOME_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_022E
    // "You still need to visit\nthis many places: Wow! Zero![f000]븁\u0000\nThat means you've completed\nthe Castelia Harlequin Hunt![f000]븁\u0000\nCongratulations!\nThis is a small commemorative gift![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaGate_Text_StillNeedVisitMany_2, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 50
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "The Castelia Harlequin Hunt is a way\nto make more people love Castelia City![f000]븁\u0000\nThat's why we generously gave you a\nBicycle at the beginning. It's the best[f000]븀\u0000\nway to get around Castelia City![f000]븁\u0000\nKeep loving Castelia City![f000]븁\u0000\nCastelia City, Castelia City,\nCastelia City! ♪ Here we go! ♪"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaGate_Text_CasteliaHarlequinHuntWay, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_CASTELIA_CITY_WELCOME_STATE, 6
    VMJump L_0319

L_022E:
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0

L_023A:
    VMStackPush 0x8025
    VMStackPushConst 3
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_0304
    VMStackPush 0x8025
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_FOUND_HARLEQUIN_MEDAL_OFFICE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0288
    // "The Medal Office![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaGate_Text_MedalOffice, 3, 0, 0
    WorkAdd 0x8024, 1
    VMJump L_02F8

L_0288:
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_FOUND_HARLEQUIN_CASTELIA_CITY_13_STATISTICS
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_02C3
    // "Passerby Analytics HQ![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaGate_Text_PasserbyAnalyticsHq, 3, 0, 0
    WorkAdd 0x8024, 1
    VMJump L_02F8

L_02C3:
    VMStackPush 0x8025
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_FOUND_HARLEQUIN_CASTELIA_CITY_15_COMPANY
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_02F8
    // "The Battle Company![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaGate_Text_BattleCompany, 3, 0, 0
    WorkAdd 0x8024, 1

L_02F8:
    WorkAdd 0x8025, 1
    VMJump L_023A

L_0304:
    WordSetNumber 0, 0x8024, 1
    // "You still need to visit\nthis many places: [f000]Ȁ\u0001\u0000![f000]븁\u0000\nSo explore Castelia City, and enjoy\nthe Castelia Harlequin Hunt!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaGate_Text_StillNeedVisitMany, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0319:
    VMJump L_032D

L_031F:
    // "The Castelia Harlequin Hunt is a way\nto make more people love Castelia City![f000]븁\u0000\nThat's why we generously gave you a\nBicycle at the beginning. It's the best[f000]븀\u0000\nway to get around Castelia City![f000]븁\u0000\nKeep loving Castelia City![f000]븁\u0000\nCastelia City, Castelia City,\nCastelia City! ♪ Here we go! ♪"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaGate_Text_CasteliaHarlequinHuntWay, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_032D:
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8024, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

CasteliaGate_Movement_BiancaDowsingMachine_Npc2:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

CasteliaGate_Movement_BiancaDowsingMachine_Player:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
