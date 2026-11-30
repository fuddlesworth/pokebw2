#include "asm/field_script.inc"
#include "text/script/global_abyssal_ruins.h"

    ScriptEntry AbyssalRuins_Global_Empty
    ScriptEntry AbyssalRuins_Global_ClickSound
    ScriptEntry AbyssalRuins_Global_DullSoundFar
    ScriptEntry AbyssalRuins_Global_DullSoundEcho
    ScriptEntry AbyssalRuins_Global_DullSoundClose
    ScriptEntry AbyssalRuins_Global_TorrentWater
    ScriptEntry AbyssalRuins_Global_WallMovedA
    ScriptEntry AbyssalRuins_Global_WallMovedB
    ScriptEntriesEnd

AbyssalRuins_Global_Empty:
    VMHalt

AbyssalRuins_Global_ClickSound:
    ActorsPauseAll
    SEPlay SEQ_SE_FLD_68
    SEWait
    // "Click![f000]븁\u0000\nThe sound reverberates."
    InfoMessage GlobalAbyssalRuins_Text_ClickSoundReverberates, 2
    LastKeyWait
    InfoMessageClose
    FlagReset EVENT_FLAG_ABYSSAL_RUINS_WALL_A_MOVED
    FlagReset EVENT_FLAG_ABYSSAL_RUINS_WALL_B_MOVED
    WorkSetConst EVENT_WORK_ABYSSAL_RUINS_5_WALL_PUZZLE_STATE, 0
    WorkSetConst EVENT_WORK_ABYSSAL_RUINS_6_WALL_PUZZLE_STATE, 0
    WorkSetConst EVENT_WORK_ABYSSAL_RUINS_7_WALL_PUZZLE_STATE, 0
    ActorSetGPosition 0, 80, 3, 79, 1
    ActorSetGPosition 1, 80, 3, 77, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins_Global_DullSoundFar:
    ActorsPauseAll
    SEPlay SEQ_SE_FLD_153
    SEWait
    // "A dull sound came from far away."
    InfoMessage GlobalAbyssalRuins_Text_DullSoundCameFrom, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins_Global_DullSoundEcho:
    ActorsPauseAll
    SEPlay SEQ_SE_FLD_154
    EvCameraShake 5, 0, 3, 8, 1, 0, 1, 5
    SEWait
    // "A dull sound echoed."
    InfoMessage GlobalAbyssalRuins_Text_DullSoundEchoed, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins_Global_DullSoundClose:
    ActorsPauseAll
    SEPlay SEQ_SE_FLD_155
    EvCameraShake 8, 0, 3, 15, 1, 0, 1, 5
    SEWait
    // "The dull sound is close!"
    InfoMessage GlobalAbyssalRuins_Text_DullSoundClose, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins_Global_TorrentWater:
    ActorsPauseAll
    // "It's a torrent of water!"
    InfoMessage GlobalAbyssalRuins_Text_ItsTorrentWater, 2
    LastKeyWait
    InfoMessageClose
    SEPlay SEQ_SE_FLD_156
    EvCameraShake 10, 0, 3, 20, 1, 0, 1, 5
    SEWait
    CallDiving 2
    FlagReset EVENT_FLAG_ABYSSAL_RUINS_WALL_A_MOVED
    FlagReset EVENT_FLAG_ABYSSAL_RUINS_WALL_B_MOVED
    WorkSetConst EVENT_WORK_ABYSSAL_RUINS_5_WALL_PUZZLE_STATE, 0
    WorkSetConst EVENT_WORK_ABYSSAL_RUINS_6_WALL_PUZZLE_STATE, 0
    WorkSetConst EVENT_WORK_ABYSSAL_RUINS_7_WALL_PUZZLE_STATE, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins_Global_WallMovedA:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_ABYSSAL_RUINS_WALL_A_MOVED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_016F
    EvCameraShake 0, 1, 3, 6, 1, 0, 1, 5
    SEPlay SEQ_SE_FLD_126
    ActorCommandExec 0, AbyssalRuins_Movement_WallMovedA_Npc0
    ActorCommandExec 1, AbyssalRuins_Movement_WallMovedA_Npc0
    ActorCommandWait
    SEWait
    // "The wall moved, and you can proceed now!"
    InfoMessage GlobalAbyssalRuins_Text_WallMovedCanProceed, 2
    LastKeyWait
    InfoMessageClose
    FlagSet EVENT_FLAG_ABYSSAL_RUINS_WALL_A_MOVED
    WorkSetConst EVENT_WORK_ABYSSAL_RUINS_6_WALL_PUZZLE_STATE, 1

L_016F:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

AbyssalRuins_Global_WallMovedB:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_ABYSSAL_RUINS_WALL_B_MOVED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01C7
    EvCameraShake 0, 1, 3, 6, 1, 0, 1, 5
    SEPlay SEQ_SE_FLD_126
    ActorCommandExec 0, AbyssalRuins_Movement_WallMovedB_Npc0
    ActorCommandExec 1, AbyssalRuins_Movement_WallMovedB_Npc0
    ActorCommandWait
    SEWait
    // "The wall moved, and you can proceed now!"
    InfoMessage GlobalAbyssalRuins_Text_WallMovedCanProceed, 2
    LastKeyWait
    InfoMessageClose
    FlagSet EVENT_FLAG_ABYSSAL_RUINS_WALL_B_MOVED
    WorkSetConst EVENT_WORK_ABYSSAL_RUINS_7_WALL_PUZZLE_STATE, 1

L_01C7:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

AbyssalRuins_Movement_WallMovedA_Npc0:
    Move MOVEMENT_WALK_UP_32F, 1
    Move MOVEMENT_WALK_UP_16F, 2
    MoveEnd

AbyssalRuins_Movement_WallMovedB_Npc0:
    Move MOVEMENT_WALK_RIGHT_32F, 1
    Move MOVEMENT_WALK_RIGHT_16F, 2
    MoveEnd
