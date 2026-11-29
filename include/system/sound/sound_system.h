#ifndef POKEBW2_SYSTEM_SOUND_SOUND_SYSTEM_H
#define POKEBW2_SYSTEM_SOUND_SOUND_SYSTEM_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "nnsys/snd.h"
#include "struct_decls.h"

void GFL_SoundBGMFadeIn(u16 frames);
void GFL_SoundBGMFadeOut(u16 frames);
u32 GFL_SoundBGMGetID(void);
// Sets the volume of the BGM's tracks in trackMask
void GFL_SoundBGMSetVolume(u16 trackMask, s32 volume);
// Sets the tempo ratio of the BGM (256 is normal), and the pitch and pan of its tracks in trackMask, each that is
// not -1
void GFL_SoundBGMSetParams(u16 trackMask, s32 tempoRatio, s32 pitch, s32 pan);
// The sound handle that plays the BGM
NNSSndHandle *GFL_SoundBGMGetHandle(void);
// The sound heap, which sounds loaded for a while are loaded into above a saved level
NNSSndHeapHandle GFL_SoundGetHeap(void);
// The BGM about to play: the next one while the BGM changes with a fade, else the one playing
u32 GFL_SoundBGMGetRequestedID(void);
// Whether the sound thread is still loading the next BGM
BOOL GFL_SoundIsLoadThreadRunning(void);
// Whether the card's data transfer interrupt is enabled
BOOL GFL_IRQCartDataTransferIsEnabled(void);
// Sets the output to stereo or mono
void GFL_SoundSetStereo(BOOL stereo);
void GFL_SoundUpdate(void);
BOOL GFL_SoundBGMIsFading(void);
// The tick count of the BGM's sequence player
u32 GFL_SoundBGMGetTick(void);
BOOL GFL_SoundBGMIsPlaying(void);
// Leaves every channel of the sequence enabled
#define SND_CHANNEL_MASK_ALL 0xffff
#define SND_VOLUME_MAX 127
#define SND_PLAYER_MASK_ALL 0x3f

void GFL_SoundBGMPlay(u32 bgm, u32 channelMask);
// Plays a BGM on the BGM2 player, over the BGM's (swan's name says otherwise)
void GFL_SoundBGMStop(u32 bgm);
// Changes the BGM, fading the one playing out and the next one in over the frames given, while a thread loads it
void GFL_SoundBGMRequestChange(u32 bgm, u16 channelMask, s32 fadeOutFrames, s32 fadeInFrames);
void GFL_SoundBGMPop(void);
void GFL_SoundBGMPush(void);
void GFL_SoundBGMSetPaused(BOOL paused);
void GFL_SoundDestroyHeap(void);
void GFL_SoundInit(void);
// The player that plays a sequence
s32 GFL_SoundSequenceGetPlayerIndex(u32 seq);
// A sound player's handle
NNSSndHandle *GFL_SoundPlayerGetHandle(s32 player);
BOOL GFL_SoundPlayerIsActive(s32 player);
BOOL GFL_SoundPlayerIsActiveAny(void);
void GFL_SoundPlayerStop(s32 player);
void GFL_SoundPlayerSetVolume(s32 player, u32 volume);
// Changes each value that is not -1: the tempo ratio, and the pitch and pan of every track
void GFL_SoundPlayerSetParams(s32 player, s32 tempoRatio, s32 pitch, s32 pan);
void GFL_SoundPlayerSetVolumeEx(u32 volume, u32 playerMask);
void GFL_SoundSEPlay(u32 se);
// Plays a sound effect at a volume below 128, or at the sequence's own volume
void GFL_SoundSEPlayEx(u32 se, u32 volume);
void GFL_SEPlayKeepVol(u32 se, s32 player);
// Called once with start TRUE for a sequence, then each frame with FALSE until it returns TRUE
BOOL GFL_SoundBGMLoadStep(u32 seq, u32 *step, BOOL start);
void GFL_SoundBGMStopImmediate(void);
// Sound the musical's stage plays: names unknown
BOOL GFL_SoundBGMSetLoadedData(void *sequenceData, void *bankData, u32 seq);
// Points wave index of the loaded wave archive waveArc at wave srcIndex of srcWaveArc
BOOL GFL_SoundReplaceWave(u16 waveArc, u16 index, const SNDWaveArc *srcWaveArc, u16 srcIndex);
void GFL_SoundBGMStartSequence(u16 seq);
void GFL_SoundBGMStopSequence(void);
void GFL_SoundBGMClearLoadedData(void);
// Sets the callback that says whether a sequence may play while the sound thread is loading
void GFL_SoundSetSequenceVerifyCallback(BOOL (*callback)(u32 seq));
BOOL GFL_SoundIsPlaying(u32 seq);
void GFL_SoundStop(void);
void GFL_SoundSetVolumeControlCallbacks(void);
BOOL GFL_SoundIsVolumeControlCallbackSet(void);
// Sets the players in playerMask to full volume when on, else silences them
void GFL_SoundPlayerSetMuteStateEx(BOOL on, u32 playerMask);
// The BGM stack (snd_bgm_stack.c): the BGM player's handle and sequence at each level, with the sound heap's levels.
// GFL_SoundBGMStack_SetHeap gives it the sound heap, GFL_SoundBGMStack_Init resets it for the BGM player.
// GFL_SoundGetLastResourceID is the sequence of the current level, or 0, and GFL_SoundBGMStack_GetDepth the level.
// GFL_SoundBGMStack_LoadSequence loads a BGM's sequence, bank and waves; GFL_SoundBGMStack_SaveSequenceLevel and
// GFL_SoundBGMStack_SetLoadedSequence record the heap's level after a thread loaded the sequence and bank, and the
// waves of seq. GFL_SoundBGMStack_FreeSequence frees the current BGM's files. GFL_SoundBGMStack_Push pushes a level,
// freeing the waves of the BGM below, and GFL_SoundBGMStack_Pop pops one, loading them again
void GFL_SoundBGMStack_SetHeap(NNSSndHeapHandle *heap);
void GFL_SoundBGMStack_Init(u16 player);
u32 GFL_SoundGetLastResourceID(void);
s32 GFL_SoundBGMStack_GetDepth(void);
NNSSndHandle *GFL_SoundBGMStack_GetHandle(void);
BOOL GFL_SoundBGMStack_LoadSequence(u32 seq);
void GFL_SoundBGMStack_SaveSequenceLevel(void);
BOOL GFL_SoundBGMStack_SetLoadedSequence(u32 seq);
void GFL_SoundBGMStack_FreeSequence(void);
BOOL GFL_SoundBGMStack_Push(void);
BOOL GFL_SoundBGMStack_Pop(void);
// Loads sound sequences ahead of time, and frees them
u32 GFL_SoundBGMStack_Preload(const u32 *seqs, u32 count);
void GFL_SoundBGMStack_Unload(u32 handle);

// A stream of music, which the title screen plays
void GFL_SoundStreamInit(HeapID heapId);
void GFL_SoundStreamFree(void);
void GFL_SoundStreamUpdate(void);
// Whether GFL_SoundStreamInit has run
BOOL GFL_SoundStreamCheckInit(void);
void GFL_SoundStreamPlay(u32 stream);
void GFL_SoundStreamStop(void);
BOOL GFL_SoundStreamIsPlaying(void);
void GFL_SoundStreamFadeStop(u32 frames);

// The save's Chatot recording, which a cry of Chatot plays in place of its own
typedef struct {
    ChatotVoice *chatter;
} PokemonVoiceChatterInfo;

void PokemonVoice_CreateChatterInfo(PokemonVoiceChatterInfo *info);

// What PokemonVoice_Init is given: the wave archive of a species and form's cry, and the cry's volume with, when the
// cry is not the wave archive's (a Chatot's recording), its samples, their count, sample rate and speed, returning
// TRUE. The game's are getResourceIDFunction and getWaveInfoFunction
typedef void (*PokemonVoiceGetResourceIDFunction)(u32 species, u32 form, u32 *waveArc);
typedef BOOL (*PokemonVoiceGetWaveInfoFunction)(u32 species, u32 form, const PokemonVoiceChatterInfo *chatterInfo,
                                                void **samples, u32 *size, u32 *sampleRate, u32 *speed, s8 *volume);

void PokemonVoice_Init(u16 a0, PokemonVoiceGetResourceIDFunction getResourceID,
                       PokemonVoiceGetWaveInfoFunction getWaveInfo);
// Releases the handles whose cries have ended; called each frame
void PokemonVoice_Update(void);
void getResourceIDFunction(u32 species, u32 form, u32 *waveArc);
BOOL getWaveInfoFunction(u32 species, u32 form, const PokemonVoiceChatterInfo *chatterInfo, void **samples, u32 *size,
                         u32 *sampleRate, u32 *speed, s8 *volume);

// Cries are played through handles. A cry has a pan (64 is the center), and with chorus a second voice whose volume
// and speed are relative to the first's; reverse plays it backwards. PokemonVoice_Load only readies the cry
u32 PokemonVoice_Load(u32 species, u32 form, u32 pan, u32 chorus, u32 chorusVolume, u32 chorusSpeed, u32 reverse,
                      const PokemonVoiceChatterInfo *chatterInfo);
u32 PokemonVoice_Play(u32 species, u32 form, u32 pan, u32 chorus, u32 chorusVolume, u32 chorusSpeed, u32 reverse,
                      const PokemonVoiceChatterInfo *chatterInfo);
BOOL PokemonVoice_StartPlayback(u32 handle);
void PokemonVoice_AdjustVolume(u32 handle, s8 volume);
void PokemonVoice_AdjustSpeed(u32 handle, s32 speed);
BOOL PokemonVoice_IsPlaying(u32 handle);
BOOL PokemonVoice_IsPlayingAny(void);
// Room for count cries at once, and its release
void PokemonVoice_AllocMulti(int count, HeapID heapId);
void PokemonVoice_FreeMulti(void);
void PokemonVoice_ReleaseAll(void);
void PokemonVoice_Release(u32 handle);
// What a handle plays: its volume, speed, samples, count of samples and sample rate
s8 PokemonVoice_GetVolume(u32 handle);
int PokemonVoice_GetSpeed(u32 handle);
const s8 *PokemonVoice_GetSamples(u32 handle);
u32 PokemonVoice_GetSampleCount(u32 handle);
int PokemonVoice_GetSampleRate(u32 handle);
void PokemonVoice_ResetMasterVolume(void);
void PokemonVoice_SetMasterVolume(u32 volume);

// The microphone, which records Chatot's cry: set up, free, and record into a buffer, calling back when done
void setupMicrophone(HeapID heapId);
void ampOffFreeBlocks(void);
void SoundMicrophone_AddCount(u32 count);
BOOL SoundMicrophone_IsOverLimit(void);
// 0 once the recording has started
u32 SoundMicrophone_StartRecording(void (*callback)(u32 result, u32 *done), u32 *done);
// Saves the recording as the Chatot's
void SoundMicrophone_EncodeChatter(ChatotVoice *chatter);

// The BGM info archive: which interactive sound subsystem each BGM uses (ISS_SUBSYSTEM_*), or 0 for none
BGMInfo *BGMInfo_Create(HeapID heapId);
void BGMInfo_Free(BGMInfo *info);
u8 BGMInfo_GetInteractiveSoundSubsystem(BGMInfo *info, u16 bgm);

#endif // POKEBW2_SYSTEM_SOUND_SOUND_SYSTEM_H
