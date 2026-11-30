#include "asm/field_script.inc"
#include "text/script/nacrene_city_11.h"

    ScriptEntry NacreneCity11_Event_LenoraBurghCutscene
    ScriptEntriesEnd

NacreneCity11_Event_LenoraBurghCutscene:
    ActorsPauseAll
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9698, 0, 0xecf56, 0x58000, 0x5500f, 0x58000, 1
    EvCameraWait
    ActorCommandExec 255, NacreneCity11_Movement_LenoraBurghCutscene_Player
    ActorCommandWait
    FadeInBlackQ
    EvCameraReturn 60
    EvCameraWait
    FadeWait
    ActorCommandExec 1, NacreneCity11_Movement_LenoraBurghCutscene_Npc1_1
    ActorCommandWait
    ActorCommandExec 0, NacreneCity11_Movement_LenoraBurghCutscene_Npc0_1
    ActorCommandWait
    // "Lenora: Why hello, Burgh.[f000]븁\u0000\nWhat's up?\nSuffering from artist's block again?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_LenoraWhyHelloBurgh, 0, 0, 0
    MessageWindowCloseAll
    // "Burgh: Hmm...\nBones, perhaps...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_BurghHmmBonesPerhaps, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, NacreneCity11_Movement_LenoraBurghCutscene_Npc0_2
    ActorCommandWait
    // "Lenora: Bones...?[f000]븁\u0000\nThis is a museum,\nso of course we have bones.[f000]븁\u0000\nWhat are you looking for?\nYour next motif?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_LenoraBonesMuseumCourse, 0, 0, 0
    MessageWindowCloseAll
    // "Burgh: Maybe...[f000]븁\u0000\nOr maybe not...[f000]븁\u0000\nMany Bug-type Pokémon have\nhard coverings, right?[f000]븀\u0000\nTheir so-called exoskeletons.[f000]븁\u0000\nSo I don't quite understand bones.\nNot at all, actually.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_BurghMaybeMaybeNot, 1, 0, 0
    MessageWindowCloseAll
    // "Lenora: So, did you think you would\nunderstand something about bones[f000]븀\u0000\nif you came here?[f000]븁\u0000\nSure thing!\nMake yourself at home![f000]븁\u0000\nIf you'd like, I can have my husband\nexplain them to you.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_LenoraDidThinkWould, 0, 0, 0
    MessageWindowCloseAll
    // "Burgh: Mmm...[f000]븁\u0000\nWell, for starters, what do bones\nmean to you?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_BurghMmmWellStarters, 1, 0, 0
    MessageWindowCloseAll
    // "Lenora: When I was little, my dad\nworked in a mine, and he would always[f000]븀\u0000\nbring home bones he dug up.[f000]븁\u0000\nI was just a child, but I was brought\nunder the spell of bones.[f000]븁\u0000\nWhat did the bones look like\nwhen they were part of a living being?[f000]븁\u0000\nWhy are they shaped the way they are?\nThings like that captivated me.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_LenoraWhenLittleDad, 0, 0, 0
    MessageWindowCloseAll
    // "Burgh: Oohhh...\nI kind of understand.[f000]븁\u0000\nI'm also fascinated by the functional,\nefficient designs of Bug-type Pokémon,[f000]븀\u0000\nsuch as the shape of their legs.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_BurghOohhhKindUnderstand, 1, 0, 0
    MessageWindowCloseAll
    // "???: Hey there!\nWhat's everyone all gathered up for?[f000]븁\u0000"
    InfoMessage NacreneCity11_Text_HeyThereWhatsEveryone, 1
    InfoMessageClose
    ActorCommandExec 2, NacreneCity11_Movement_LenoraBurghCutscene_Npc1_1
    ActorCommandWait
    ActorCommandExec 1, NacreneCity11_Movement_LenoraBurghCutscene_Npc1_2
    ActorCommandWait
    // "Burgh: What brings you here?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_BurghWhatBringsHere, 1, 0, 0
    MessageWindowCloseAll
    // "Clay: Found a Fossil\nin Twist Mountain.[f000]븁\u0000\nI came to have Lenora look at it and see\nif ya wanted to keep it here or somethin'.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_ClayFoundFossilTwist, 2, 0, 0
    MessageWindowCloseAll
    // "Burgh: Clay.\nWhat do bones mean to you?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_BurghClayWhatBones, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 2, NacreneCity11_Movement_LenoraBurghCutscene_Npc2_1
    ActorCommandWait
    // "Clay: Hmm?\nWell now...[f000]븁\u0000\nNo matter who ya are or when ya die,\nbones are all that'll be left of ya.[f000]븁\u0000\nWhen ya think about it, it's amazin'.\nEven if ya die, ya can make money![f000]븀\u0000\nSome Fossils are worth a lot, ya know![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_ClayHmmWellNow, 2, 0, 0
    MessageWindowCloseAll
    // "Lenora: I can't tell if you're kidding,\nbut of course you would think that way.[f000]븁\u0000\nBurgh is trying hard to think\nabout what bones mean to him.[f000]븁\u0000\nDon't be so flippant![f000]븁\u0000\nSo what kind of Fossil have you got\nthere? Let me see.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_LenoraCantTellIf, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 2, NacreneCity11_Movement_LenoraBurghCutscene_Npc2_2
    VMSleep 8
    ActorCommandExec 1, NacreneCity11_Movement_LenoraBurghCutscene_Npc2_2
    ActorCommandWait
    // "Clay: Here ya go![f000]븁\u0000\nWhaddaya think?[f000]븁\u0000\nIt's gotta be worth a mint\nas a specimen or as a collectible![f000]븀\u0000\nWhich is it?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_ClayHereYaGo, 2, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, NacreneCity11_Movement_LenoraBurghCutscene_Npc0_3
    ActorCommandWait
    ActorCommandExec 2, NacreneCity11_Movement_LenoraBurghCutscene_Npc1_2
    ActorCommandExec 1, NacreneCity11_Movement_LenoraBurghCutscene_Npc1_2
    ActorCommandWait
    VMSleep 60
    // "Lenora: Well, I mean this in a good way,\nbut it's an ordinary Fossil.[f000]븁\u0000\nIf it isn't worth much as a specimen,\nyou can't sell it for much.[f000]븁\u0000\nBut I'm curious about the soil\nattached to the Fossil...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_LenoraWellMeanGood, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, NacreneCity11_Movement_LenoraBurghCutscene_Npc0_2
    ActorCommandWait
    // "Burgh: What do you mean?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_BurghWhatMean, 1, 0, 0
    MessageWindowCloseAll
    // "Lenora: It's very subtle,\nbut it's a bit different from the soil[f000]븀\u0000\nI usually see from Twist Mountain.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_LenoraItsVerySubtle, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 2, NacreneCity11_Movement_LenoraBurghCutscene_Npc2_3
    ActorCommandWait
    // "Clay: That so?[f000]븁\u0000\nGuess my Twist Mountain\nstill has unlimited potential![f000]븁\u0000\nAll right!\nI'll keep on diggin' my Clay Tunnel![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_ClayGuessTwistMountain, 2, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 2, NacreneCity11_Movement_LenoraBurghCutscene_Npc2_4
    VMSleep 10
    ActorCommandExec 0, NacreneCity11_Movement_LenoraBurghCutscene_Npc0_4
    ActorCommandExec 1, NacreneCity11_Movement_LenoraBurghCutscene_Npc0_4
    ActorCommandWait
    EvCameraMoveTo 9688, 0, 0xed000, 0x58000, 0, 0x98000, 30
    EvCameraWait
    // "Here, Burgh![f000]븁\u0000\nThat plain ol' Fossil's yours![f000]븁\u0000\nHave a look at it\nand think about what bones mean to ya.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_HereBurghPlainOl, 2, 2, 0
    MessageWindowCloseAll
    EvCameraReturn 30
    ActorCommandExec 2, NacreneCity11_Movement_LenoraBurghCutscene_Npc2_5
    ActorCommandWait
    EvCameraWait
    VMSleep 30
    ActorCommandExec 0, NacreneCity11_Movement_LenoraBurghCutscene_Npc2_1
    ActorCommandExec 1, NacreneCity11_Movement_LenoraBurghCutscene_Npc1_2
    ActorCommandWait
    // "Burgh: Thank you, Lenora.[f000]븁\u0000\nI guess it's OK that I have\nmy own perspective on what[f000]븀\u0000\nbones mean to me, right?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_BurghThankLenoraGuess, 1, 0, 0
    MessageWindowCloseAll
    // "Lenora: Why not?[f000]븁\u0000\nYou, me, Clay...\nWe all have a different way of thinking[f000]븀\u0000\nabout what bones mean to us.[f000]븁\u0000\nIt would be kind of creepy if we all felt\nthe exact same way, right?[f000]븁\u0000\nAnyway, I feel sorry for this Fossil.[f000]븁\u0000\nIt's just resting, minding its own\nbusiness, and everyone is saying[f000]븀\u0000\nthis and that about it.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_LenoraWhyNotClay, 0, 0, 0
    MessageWindowCloseAll
    // "Burgh: I know.[f000]븁\u0000\nI'll thank this Fossil\nby using it as a motif[f000]븀\u0000\nfor one of my works.[f000]븁\u0000\nSee you, Lenora.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, NacreneCity11_Text_BurghKnowIllThank, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, NacreneCity11_Movement_LenoraBurghCutscene_Npc1_3
    EvCameraMoveTo 9698, 0, 0xecf56, 0x58000, 0x5500f, 0x58000, 30
    VMSleep 8
    ActorCommandExec 0, NacreneCity11_Movement_LenoraBurghCutscene_Npc0_4
    FadeOutBlack
    FadeWait
    ActorCommandWait
    EvCameraWait
    RTReserveScript SCRIPT_ID(NacreneCity2_Event_AfterCutscene)
    EvCameraRebind
    EvCameraEnd
    MapChangeCore ZONE_NACRENE_CITY_2, 12, 3, 6, 0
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

NacreneCity11_Movement_LenoraBurghCutscene_Npc1_1:
    Move MOVEMENT_WALK_UP_8F, 6
    MoveEnd
    Move MOVEMENT_WALK_DOWN_16F, 1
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

NacreneCity11_Movement_LenoraBurghCutscene_Npc2_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

NacreneCity11_Movement_LenoraBurghCutscene_Npc0_4:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

NacreneCity11_Movement_LenoraBurghCutscene_Npc2_3:
    Move MOVEMENT_STAY_WALK_DOWN_16F, 1
    MoveEnd

NacreneCity11_Movement_LenoraBurghCutscene_Npc1_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

NacreneCity11_Movement_LenoraBurghCutscene_Npc2_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

NacreneCity11_Movement_LenoraBurghCutscene_Npc0_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

NacreneCity11_Movement_LenoraBurghCutscene_Npc0_2:
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_STAY_WALK_22F_INIT, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

NacreneCity11_Movement_LenoraBurghCutscene_Player:
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

NacreneCity11_Movement_LenoraBurghCutscene_Npc2_5:
    Move MOVEMENT_WALK_DOWN_8F, 4
    MoveEnd

NacreneCity11_Movement_LenoraBurghCutscene_Npc1_3:
    Move MOVEMENT_WALK_DOWN_8F, 6
    MoveEnd

NacreneCity11_Movement_LenoraBurghCutscene_Npc0_3:
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_DOWN_8F, 3
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

NacreneCity11_Movement_LenoraBurghCutscene_Npc2_4:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_DOWN_16F, 1
    Move MOVEMENT_RISE_INIT, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
