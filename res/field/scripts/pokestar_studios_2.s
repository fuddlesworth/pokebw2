#include "asm/field_script.inc"
#include "text/script/pokestar_studios_2.h"

// Script plugin 10, from the zones that use this file

    ScriptEntry PokestarStudios2_Npc_ActorJumpsuit
    ScriptEntry PokestarStudios2_Npc_BackersM
    ScriptEntry PokestarStudios2_Npc_Screenwriter
    ScriptEntry PokestarStudios2_Npc_Cinematographer
    ScriptEntry PokestarStudios2_Npc_AudioEngineer
    ScriptEntry PokestarStudios2_Npc_BigGuy
    ScriptEntry PokestarStudios2_Npc_BackersF
    ScriptEntriesEnd

PokestarStudios2_Npc_ActorJumpsuit:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The jumpsuit I'm wearing is an essential\npart of creating visual effects![f000]븁\u0000\nIt may be cutting-edge technology,\nbut it's pretty embarrassing to wear!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios2_Text_JumpsuitImWearingEssential, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios2_Npc_BackersM:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hey, ya got this, kid?\nWhat we mean by VFX[f000]븀\u0000\nis visual effects.[f000]븁\u0000\nIt's a technology that lets us\nuse computers to process images.[f000]븁\u0000\nIn Pokéstar Studios movies,\nthe effects are really important!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios2_Text_HeyYaGotKid, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios2_Npc_Screenwriter:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm the screenwriter![f000]븁\u0000\nI write the scripts that become\nthe movie's stories.[f000]븁\u0000\nFeels like my head is packed\nwith nothing but stories."
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios2_Text_ImScreenwriterWriteScripts, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios2_Npc_Cinematographer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hello! I'm the cinematographer.[f000]븁\u0000\nWell, put more simply,\nI'm the cameraman."
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios2_Text_HelloImCinematographerWell, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios2_Npc_AudioEngineer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hey there! I'm the audio engineer![f000]븁\u0000\nMy job is doing things like\nrecording the actor's lines.[f000]븁\u0000\nMost of Pokéstar Studios'\ndialog is dubbed in later, so right now,[f000]븀\u0000\nI have a bit of time on my hands!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios2_Text_HeyThereImAudio, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios2_Npc_BigGuy:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm a big guy, but I work with\nsmall movie props.[f000]븁\u0000\nSometimes I even make\nthe items actors use or the[f000]븀\u0000\nfurniture on the sets!"
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios2_Text_ImBigGuyBut, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokestarStudios2_Npc_BackersF:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "C'mon... Where could it be?[f000]븁\u0000\nI'm going to get in trouble again\nif I can't find that megaphone![f000]븁\u0000\nOh, do you work in films?\nI'm working as the AD.[f000]븁\u0000\nI guess you could call the\nAD the assistant director."
    ParentActorMessage MSGFILE_SCRIPT, PokestarStudios2_Text_CmonWhereCouldIm, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
