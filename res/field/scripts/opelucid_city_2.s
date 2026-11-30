#include "asm/field_script.inc"
#include "text/script/opelucid_city_2.h"

    ScriptEntry OpelucidCity2_Npc_Model229
    ScriptEntry OpelucidCity2_Npc_PokemonCry
    ScriptEntry OpelucidCity2_Init_DraydenStory
    ScriptEntry OpelucidCity2_Init_SetFlag
    ScriptEntry OpelucidCity2_Init_SetPosition
    ScriptEntriesEnd

OpelucidCity2_Init_SetFlag:
    FlagSet EVENT_FLAG_0x01ee
    VMHalt

OpelucidCity2_Init_SetPosition:
    VMStackPush EVENT_WORK_OPELUCID_CITY_2_DRAYDEN_STORY_STATE
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_003B
    ActorSetGPosition 1, 14, 0, 10, 2

L_003B:
    VMHalt

OpelucidCity2_Init_DraydenStory:
    ActorsPauseAll
    ActorCommandExec 255, OpelucidCity2_Movement_DraydenStory_Player_1
    VMSleep 32
    ActorCommandExec 0, OpelucidCity2_Movement_DraydenStory_Npc0_1
    ActorCommandWait
    // "Drayden: Let me tell you the story.\nIt's a long story, but listen closely.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity2_Text_DraydenLetTellStory, 0, 0, 0
    MessageWindowCloseAll
    // "It was two years ago when the two\ndragon Pokémon were awakened.[f000]븁\u0000\nThe white dragon Pokémon, Reshiram,\nsought what is true, with the desire[f000]븀\u0000\nto usher in a new world of goodness.[f000]븁\u0000\nAnd the black dragon Pokémon, Zekrom,\npursued what is ideal, with the desire[f000]븀\u0000\nto usher in a new world of hope.[f000]븁\u0000\nReshiram and Zekrom\nwere once a single Pokémon.[f000]븁\u0000"
    // "It was two years ago when the two\ndragon Pokémon were awakened.[f000]븁\u0000\nThe black dragon Pokémon, Zekrom,\npursued what is ideal, with the desire[f000]븀\u0000\nto usher in a new world of hope.[f000]븁\u0000\nAnd the white dragon Pokémon, Reshiram,\nsought what is true, with the desire[f000]븀\u0000\nto usher in a new world of goodness.[f000]븁\u0000\nZekrom and Reshiram\nwere once a single Pokémon.[f000]븁\u0000"
    ActorMessageVersioned 1024, OpelucidCity2_Text_TwoYearsAgoWhen_2, OpelucidCity2_Text_TwoYearsAgoWhen, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, OpelucidCity2_Movement_DraydenStory_Npc0_2
    ActorCommandWait
    // "You may wonder why it split in two.[f000]븁\u0000\nThe single dragon Pokémon had helped the\ntwin heroes bring a new region into being.[f000]븁\u0000\nBut the twin heroes--the younger\nbrother who sought ideals and the older[f000]븀\u0000\nbrother who sought the truth--sundered[f000]븀\u0000\nthe region in two as they fought to see[f000]븀\u0000\nwhich of them was right.[f000]븁\u0000\nIn that desperate hour, the single\ndragon Pokémon split its body into a[f000]븀\u0000\nwhite Pokémon and a black Pokémon,[f000]븀\u0000\neven though ideals and truth[f000]븀\u0000\ndon't need to be in opposition![f000]븁\u0000"
    // "You may wonder why it split in two.[f000]븁\u0000\nThe single dragon Pokémon had helped the\ntwin heroes bring a new region into being.[f000]븁\u0000\nBut the twin heroes--the older brother\nwho sought the truth and the[f000]븀\u0000\nyounger brother who sought ideals--[f000]븀\u0000\nsundered the region in two as they[f000]븀\u0000\nfought to see which of them was right.[f000]븁\u0000\nIn that desperate hour, the single\ndragon Pokémon split its body into a[f000]븀\u0000\nblack Pokémon and a white Pokémon,[f000]븀\u0000\neven though ideals and truth[f000]븀\u0000\ndon't need to be in opposition![f000]븁\u0000"
    ActorMessageVersioned 1024, OpelucidCity2_Text_MayWonderWhySplit_2, OpelucidCity2_Text_MayWonderWhySplit, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, OpelucidCity2_Movement_DraydenStory_Npc0_3
    ActorCommandWait
    // "As the story goes, a third\ndragon Pokémon, [f000][ff00]\u0001\u0002Kyurem[f000][ff00]\u0001\u0000,[f000]븀\u0000\nalso came into existence in that era.[f000]븁\u0000\nAnd there may be proof of this to be\nfound in a treasure passed down in my[f000]븀\u0000\nfamily for generations: the DNA Splicers.[f000]븁\u0000\nProfessor Juniper's research determined\nthat the materials in the splicers date[f000]븀\u0000\nback to the same era as the materials[f000]븀\u0000\nused in building the Dragonspiral Tower.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity2_Text_StoryGoesThirdDragon, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, OpelucidCity2_Movement_DraydenStory_Npc0_4
    ActorCommandWait
    // "Oh, the DNA Splicers\nare stored very safely.[f000]븁\u0000\nI guard them because I don't know\nwhat kind of power might lie within them.[f000]븁\u0000\nBut here's what's been bothering me...\nCould there be one more dragon Pokémon?[f000]븁\u0000\nEven if Kyurem really exists,\nwe don't know what kind of Pokémon it is.[f000]븁\u0000\nFor starters, the two Pokémon\nthe ancient Pokémon split into[f000]븀\u0000\nare both overwhelmingly powerful.[f000]븁\u0000\nSo if Kyurem exists, could it be just\na husk--a shell that was left over?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity2_Text_OhDnaSplicersStored, 0, 0, 0
    MessageWindowCloseAll
    SEPlay SEQ_SE_SW_SOURYU_RUMBLE
    EvCameraShake 0, 1, 3, 6, 0, 0, 0, 0
    // "Boom![f000]븁\u0000"
    ScreamMessage OpelucidCity2_Text_Boom, 2
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_OPELUCID_CITY_2_DRAYDEN_STORY_ACTIVE
    BGMChangeMap
    SEWait
    ActorCommandExec 0, OpelucidCity2_Movement_DraydenStory_Npc0_5
    ActorCommandWait
    ActorCommandExec 0, OpelucidCity2_Movement_DraydenStory_Npc0_2
    ActorCommandWait
    // "Drayden: Hm?[f000]븁\u0000\nWhat was that sound?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, OpelucidCity2_Text_DraydenHmWhatSound, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, OpelucidCity2_Movement_DraydenStory_Npc0_6
    ActorCommandExec 255, OpelucidCity2_Movement_DraydenStory_Player_2
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 0
    SEWait
    ActorWalkRoute 255, 9, 14, 0, 8, 0
    ActorCommandWait
    WorkSetConst EVENT_WORK_OPELUCID_CITY_2_DRAYDEN_STORY_STATE, 2
    FlagSet EVENT_FLAG_OPELUCID_CITY_2_HIDE_DRAYDEN_STORY
    FlagReset EVENT_FLAG_OPELUCID_CITY_HIDE_DRAYDEN_GYM_ENTRY
    FlagReset EVENT_FLAG_OPELUCID_CITY_HIDE_ICE_WORLD_ACTOR
    WorkSetConst EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE, 1
    RTReserveScript SCRIPT_ID(OpelucidCity_Event_PlaneToDemo)
    WorkSetConst 0x8020, 0
    GameGetVersion 0x8020
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0179
    MapChangeWarp ZONE_OPELUCID_CITY, 418, 162, 1
    VMJump L_0183

L_0179:
    MapChangeWarp ZONE_OPELUCID_CITY, 418, 164, 1

L_0183:
    WorkSetConst 0x8020, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

OpelucidCity2_Movement_DraydenStory_Player_1:
    Move MOVEMENT_WALK_UP_8F, 3
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

OpelucidCity2_Movement_DraydenStory_Npc0_1:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

OpelucidCity2_Movement_DraydenStory_Player_2:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

OpelucidCity2_Movement_DraydenStory_Npc0_6:
    Move MOVEMENT_WALK_DOWN_4F, 2
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_WALK_DOWN_4F, 3
    MoveEnd

OpelucidCity2_Npc_Model229:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    RTCallGlobal SCRIPT_ID(MoveTutor_Global_Drayden)
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

OpelucidCity2_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    PVPlay 610, 0
    // "Ax! Axew!"
    ParentActorMessage MSGFILE_SCRIPT, OpelucidCity2_Text_AxAxew, 0, 0
    PVWait
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

OpelucidCity2_Movement_DraydenStory_Npc0_3:
    Move MOVEMENT_WALK_LEFT_16F, 1
    Move MOVEMENT_WALK_RIGHT_16F, 1
    Move MOVEMENT_STAY_WALK_LEFT_16F, 1
    MoveEnd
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

OpelucidCity2_Movement_DraydenStory_Npc0_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

OpelucidCity2_Movement_DraydenStory_Npc0_4:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

OpelucidCity2_Movement_DraydenStory_Npc0_5:
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
