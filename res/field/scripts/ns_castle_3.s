#include "asm/field_script.inc"
#include "text/script/ns_castle_3.h"

    ScriptEntry NsCastle3_Bg_BasketballCourt
    ScriptEntry NsCastle3_Bg_HomeBasketball
    ScriptEntry NsCastle3_Bg_ToyBox
    ScriptEntry NsCastle3_Bg_RubberWheels
    ScriptEntry NsCastle3_Bg_Halfpipe
    ScriptEntry NsCastle3_Bg_ArtPanel
    ScriptEntry NsCastle3_Bg_DartPanel
    ScriptEntry NsCastle3_Bg_TrainSet
    ScriptEntry NsCastle3_Bg_ToyBox_2
    ScriptEntry NsCastle3_Event_Unused
    ScriptEntry NsCastle3_Init_NStory
    ScriptEntriesEnd

NsCastle3_Init_NStory:
    ActorsPauseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 10
    WorkSet 0x8001, 0
    RTCallGlobal SCRIPT_ID(ActorPair_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    ActorWalkRoute 255, 9, 18, 0, 8, 0
    ActorNew 9, 20, 0, 251, 103, 0
    ActorDelete 254
    ActorCommandWait
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x98000, 0, 0xf5000, 40
    ActorWalkRoute 251, 8, 18, 0, 8, 0
    ActorCommandWait
    EvCameraWait
    // "N: [f000]븉\u0001\u0001This place...\nwas my entire world...[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NsCastle3_Text_NPlaceEntireWorld, 251, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 251, 9, 16, 0, 8, 0
    ActorCommandWait
    // "[f000]븉\u0001\u0001When I was little, I was abandoned\ndeep in the woods.[f000]븁\u0000\nThe ones who took me in and raised me\nwere the Pokémon who lived there.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NsCastle3_Text_WhenLittleAbandonedDeep, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 251, NsCastle3_Movement_NStory_Npc251_1
    ActorCommandWait
    // "[f000]븉\u0001\u0001Then, one day, a man appeared\nbefore me, claiming to be my father.[f000]븁\u0000\nThat...was Ghetsis.[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NsCastle3_Text_ThenOneDayMan, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 251, NsCastle3_Movement_NStory_Npc251_2
    ActorCommandWait
    // "[f000]븉\u0001\u0001The things he gave me were...\nthe name “Harmonia\"...[f000]븁\u0000\nthe knowledge a king would need...[f000]븁\u0000\nPokémon with their hearts shut so very\ntightly I couldn't even talk to them...[f000]븁\u0000\nand this room...[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NsCastle3_Text_ThingsHeGaveWere, 251, 0, 0
    MessageWindowCloseAll
    VMSleep 8
    ActorCommandExec 251, NsCastle3_Movement_NStory_Npc251_3
    ActorCommandWait
    // "[f000]븉\u0001\u0001I'll be outside...[f000]븉\u0001\u0000[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NsCastle3_Text_IllOutside, 251, 0, 0
    MessageWindowCloseAll
    EvCameraMoveToDefault 40
    ActorWalkRoute 251, 8, 20, 0, 8, 0
    VMSleep 40
    ActorCommandExec 255, NsCastle3_Movement_NStory_Npc251_1
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 251
    SEWait
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    WorkSetConst EVENT_WORK_NS_CASTLE_FOLLOW_N_STATE, 2
    FlagSet EVENT_FLAG_NS_CASTLE_SEEN_N_STORY
    FlagReset EVENT_FLAG_NS_CASTLE_2_HIDE_N_INTRODUCTION
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NsCastle3_Movement_NStory_Npc251_2:
    Move MOVEMENT_STAY_WALK_LEFT_16F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_16F, 1
    Move MOVEMENT_WAIT_16F, 1
    Move MOVEMENT_STAY_WALK_DOWN_16F, 1
    MoveEnd

NsCastle3_Movement_NStory_Npc251_3:
    Move MOVEMENT_ANIM_WAIT_END_INIT10_SE, 1
    MoveEnd

NsCastle3_Event_Unused:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NsCastle3_Bg_BasketballCourt:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a slightly dirty basketball.\nThe name “Harmonia\" is written on it."
    InfoMessage NsCastle3_Text_ItsSlightlyDirtyBasketball, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NsCastle3_Bg_HomeBasketball:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a home-style basketball hoop.\nIt's been knocked over."
    InfoMessage NsCastle3_Text_ItsHomeStyleBasketball, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NsCastle3_Bg_ToyBox:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a toy box, but its contents\nhave spilled out."
    InfoMessage NsCastle3_Text_ItsToyBoxBut, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NsCastle3_Bg_RubberWheels:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "The rubber of these wheels\nhas rotted away."
    InfoMessage NsCastle3_Text_RubberTheseWheelsHas, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NsCastle3_Bg_Halfpipe:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "A halfpipe for skateboards...[f000]븁\u0000\nIt has Pokémon scratch marks\non it here and there..."
    InfoMessage NsCastle3_Text_HalfpipeSkateboardsHasPokemon, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NsCastle3_Bg_ArtPanel:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "An art panel with a\nprinted geometric pattern."
    InfoMessage NsCastle3_Text_ArtPanelPrintedGeometric, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NsCastle3_Bg_DartPanel:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "This panel has a dart stuck in it."
    InfoMessage NsCastle3_Text_PanelHasDartStuck, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NsCastle3_Bg_TrainSet:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a set of trains and tracks.\nIt hasn't been touched in a long time."
    InfoMessage NsCastle3_Text_ItsSetTrainsTracks, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

NsCastle3_Bg_ToyBox_2:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "This toy box has been tipped over."
    InfoMessage NsCastle3_Text_ToyBoxHasBeen, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

NsCastle3_Movement_NStory_Npc251_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
