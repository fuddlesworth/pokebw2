// The ROM names this file pm_voice.c.
#include "types.h"
#include "constants/species.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "nitro/os.h"
#include "nitro/snd.h"
#include "nnsys/snd.h"
#include "pml/pml_chatot_voice.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"

// The cries of the Pokémon, each a wave archive of one 8-bit wave that is read whole and played through NitroSystem's
// wave output, with a second channel for the chorus. Handle 0 has a buffer of its own; PokemonVoice_AllocMulti gives
// two more handles theirs. The name is the ROM's string.

#define POKEMON_VOICE_HANDLE_MAX 3
#define POKEMON_VOICE_BUFFER_SIZE 0x5c30
// The last species number that has a cry; the numbers from POKEMON_VOICE_DIRECT_MIN are cries played by their number
#define POKEMON_VOICE_SPECIES_MAX 684
#define POKEMON_VOICE_DIRECT_MIN 652
#define POKEMON_VOICE_DEFAULT_RATE 13379
#define POKEMON_VOICE_DEFAULT_SPEED 25825
#define POKEMON_VOICE_PAN_CENTER 64
#define POKEMON_VOICE_VOLUME_MAX 127
// The volume of a Chatot's recording, whose sample rate is its count of samples
#define CHATTER_VOLUME 120
// The archive with each cry's data
#define ARCID_POKEMON_VOICE_DATA 191

typedef struct {
    BOOL playing;
    void *buffer;
    u32 size;
    u32 sampleRate;
    void *samples;
    NNSSndWaveOutHandle handle;
    NNSSndWaveOutHandle chorusHandle;
    s8 volume;
    s8 chorusVolume;
    u8 channel : 4;
    u8 chorusChannel : 4;
    u32 speed;
    s32 chorusSpeed;
    u8 pan;
    BOOL chorus;
    // Whether buffer is from the heap
    BOOL allocated;
} PokemonVoiceEntry;

typedef struct {
    u16 unk0;
    PokemonVoiceEntry entries[POKEMON_VOICE_HANDLE_MAX];
    u16 nextHandle;
    u16 handleCount;
    PokemonVoiceGetResourceIDFunction getResourceID;
    PokemonVoiceGetWaveInfoFunction getWaveInfo;
    u8 masterVolume;
} PokemonVoiceSystem;

// NitroSDK's SNDWaveData
typedef struct {
    u8 format;
    u8 loop;
    u16 rate;
    u16 timer;
    u16 loopStart;
    u32 loopLength;
} PokemonVoiceWaveData;

// A cry's entry in the data archive
typedef struct {
    u16 unk0;
    u16 volume;
} PokemonVoiceData;

typedef struct {
    u16 channel;
    u16 chorusChannel;
} PokemonVoiceChannels;

// The wave archive of a form's cry
typedef struct {
    u16 species;
    u16 form;
    u16 waveArc;
} PokemonVoiceFormEntry;

static u8 PokemonVoice_CalculationVolume(u8 volume);
static u32 PokemonVoice_AcquireHandle(void);
static void PokemonVoice_Reset(PokemonVoiceEntry *entry);
static void PokemonVoice_ResetEx(PokemonVoiceEntry *entry);
static BOOL PokemonVoice_LoadWaveArc(PokemonVoiceEntry *entry, u32 waveArc);
static BOOL PokemonVoice_StartPlaybackCore(PokemonVoiceEntry *entry);
static void PokemonVoice_ReleaseCore(PokemonVoiceEntry *entry);
static void PokemonVoice_ReverseSamples(u8 *samples, u32 size);

static const PokemonVoiceChannels POKEMON_VOICE_DEFAULT_CHANNEL_LIST[POKEMON_VOICE_HANDLE_MAX] = {
    { 15, 14 },
    { 13, 12 },
    { 11, 10 },
};

// clang-format off
static const PokemonVoiceFormEntry POKEMON_VOICE_EXTRA_ENTRIES[] = {
    { SPECIES_SHAYMIN, 1, 685 },
    { SPECIES_KYUREM, 1, 686 },
    { SPECIES_KYUREM, 2, 687 },
    { SPECIES_TORNADUS, 1, 688 },
    { SPECIES_THUNDURUS, 1, 689 },
    { SPECIES_LANDORUS, 1, 690 },
};

// clang-format on

static PokemonVoiceSystem sSystem;
static u8 sBuffer[POKEMON_VOICE_BUFFER_SIZE];

void PokemonVoice_Init(u16 a0, PokemonVoiceGetResourceIDFunction getResourceID,
                       PokemonVoiceGetWaveInfoFunction getWaveInfo) {
    PokemonVoiceEntry *entry;
    int i;

    sSystem.unk0 = a0;
    sSystem.masterVolume = POKEMON_VOICE_VOLUME_MAX;
    for (i = 0; i < POKEMON_VOICE_HANDLE_MAX; i++) {
        entry = &sSystem.entries[i];
        entry->playing = FALSE;
        entry->channel = POKEMON_VOICE_DEFAULT_CHANNEL_LIST[i].channel;
        entry->chorusChannel = POKEMON_VOICE_DEFAULT_CHANNEL_LIST[i].chorusChannel;
        PokemonVoice_ResetEx(entry);
        if (i == 0) {
            entry->buffer = sBuffer;
            entry->samples = sBuffer;
        }
    }
    sSystem.handleCount = 1;
    sSystem.nextHandle = 0;
    sSystem.getResourceID = getResourceID;
    sSystem.getWaveInfo = getWaveInfo;
}

void PokemonVoice_ReleaseAll(void) {
    PokemonVoiceEntry *entry;
    int i;

    for (i = 0; i < POKEMON_VOICE_HANDLE_MAX; i++) {
        entry = &sSystem.entries[i];
        if (entry->playing == TRUE) {
            PokemonVoice_ReleaseCore(entry);
        }
    }
}

void PokemonVoice_Update(void) {
    PokemonVoiceEntry *entry;
    BOOL playing;
    BOOL chorusPlaying;
    int i;

    for (i = 0; i < sSystem.handleCount; i++) {
        entry = &sSystem.entries[i];
        if (entry->playing == TRUE) {
            playing = NNS_SndWaveOutIsPlaying(entry->handle);
            if (entry->chorus == TRUE) {
                chorusPlaying = NNS_SndWaveOutIsPlaying(entry->chorusHandle);
            } else {
                chorusPlaying = FALSE;
            }
            if (!playing && !chorusPlaying) {
                PokemonVoice_ReleaseCore(entry);
            }
        }
    }
}

BOOL PokemonVoice_IsPlayingAny(void) {
    int i;

    for (i = 0; i < POKEMON_VOICE_HANDLE_MAX; i++) {
        if (sSystem.entries[i].playing == TRUE) {
            return TRUE;
        }
    }
    return FALSE;
}

void PokemonVoice_AllocMulti(int count, HeapID heapId) {
    PokemonVoiceEntry *entry;
    int i;

    PokemonVoice_ReleaseAll();
    if (count > POKEMON_VOICE_HANDLE_MAX - 1) {
        count = POKEMON_VOICE_HANDLE_MAX - 1;
    }
    for (i = 1; i < count + 1; i++) {
        entry = &sSystem.entries[i];
        if (entry->buffer == NULL) {
            entry->buffer = GFL_HeapAllocate(heapId, POKEMON_VOICE_BUFFER_SIZE, TRUE, "pm_voice.c", 261);
            entry->samples = entry->buffer;
            entry->allocated = TRUE;
        }
    }
    sSystem.handleCount = count + 1;
    sSystem.nextHandle = 0;
}

void PokemonVoice_FreeMulti(void) {
    PokemonVoiceEntry *entry;
    int i;

    PokemonVoice_ReleaseAll();
    for (i = 0; i < sSystem.handleCount; i++) {
        entry = &sSystem.entries[i];
        if (entry->buffer != NULL && entry->allocated == TRUE) {
            GFL_HeapFree(entry->buffer);
            PokemonVoice_ResetEx(entry);
        }
    }
    sSystem.handleCount = 1;
    sSystem.nextHandle = 0;
}

void PokemonVoice_SetMasterVolume(u32 volume) {
    sSystem.masterVolume = volume;
}

void PokemonVoice_ResetMasterVolume(void) {
    sSystem.masterVolume = POKEMON_VOICE_VOLUME_MAX;
}

static u8 PokemonVoice_CalculationVolume(u8 volume) {
    return volume * sSystem.masterVolume / POKEMON_VOICE_VOLUME_MAX;
}

// The next handle in turn, stopping what it plays
static u32 PokemonVoice_AcquireHandle(void) {
    u16 handle = sSystem.nextHandle;

    if (sSystem.entries[handle].playing == TRUE) {
        PokemonVoice_ReleaseCore(&sSystem.entries[handle]);
    }
    if (sSystem.nextHandle < sSystem.handleCount - 1) {
        sSystem.nextHandle++;
    } else {
        sSystem.nextHandle = 0;
    }
    return handle;
}

static void PokemonVoice_Reset(PokemonVoiceEntry *entry) {
    entry->sampleRate = POKEMON_VOICE_DEFAULT_RATE;
    entry->size = 0;
    entry->speed = POKEMON_VOICE_DEFAULT_SPEED;
    entry->pan = POKEMON_VOICE_PAN_CENTER;
    entry->volume = 0;
    entry->chorusVolume = 0;
    entry->chorusSpeed = 0;
    entry->chorus = FALSE;
    entry->samples = entry->buffer;
}

static void PokemonVoice_ResetEx(PokemonVoiceEntry *entry) {
    entry->buffer = NULL;
    entry->allocated = FALSE;
    PokemonVoice_Reset(entry);
}

// Reads a wave archive into the entry's buffer and takes its first wave
static BOOL PokemonVoice_LoadWaveArc(PokemonVoiceEntry *entry, u32 waveArc) {
    const NNSSndArcWaveArcInfo *info;
    SNDWaveArc *arc;
    PokemonVoiceWaveData *wave;
    u32 size;
    int read;

    info = NNS_SndArcGetWaveArcInfo(waveArc);
    if (info == NULL) {
        return FALSE;
    }
    size = NNS_SndArcGetFileSize(info->fileId);
    if (size == 0) {
        return FALSE;
    }
    read = NNS_SndArcReadFile(info->fileId, entry->buffer, size, 0);
    if (read == -1) {
        return FALSE;
    }
    if (read != size) {
        return FALSE;
    }
    arc = entry->buffer;
    wave = (PokemonVoiceWaveData *)((u8 *)arc + arc->waveOffset[0]);
    SND_GetWaveDataCount(arc);
    size = arc->fileHeader.fileSize - arc->waveOffset[0];
    size -= sizeof(PokemonVoiceWaveData);
    entry->samples = wave + 1;
    entry->size = size;
    entry->sampleRate = wave->rate;
    entry->speed = ((u64)SND_TIMER_CLOCK << 15) / wave->rate / wave->timer;
    return TRUE;
}

static BOOL PokemonVoice_StartPlaybackCore(PokemonVoiceEntry *entry) {
    int volume;

    if (entry->buffer == NULL) {
        return FALSE;
    }
    if (entry->size == 0) {
        return FALSE;
    }
    entry->handle = NNS_SndWaveOutAllocChannel(entry->channel);
    if (entry->handle == NULL) {
        return FALSE;
    }
    if (!NNS_SndWaveOutStart(entry->handle, NNS_SND_WAVE_FORMAT_PCM8, entry->samples, FALSE, 0, entry->size,
                             entry->sampleRate, PokemonVoice_CalculationVolume(entry->volume), entry->speed,
                             entry->pan)) {
        return FALSE;
    }
    if (entry->chorus == TRUE) {
        entry->chorusHandle = NNS_SndWaveOutAllocChannel(entry->chorusChannel);
        if (entry->chorusHandle == NULL) {
            return FALSE;
        }
        volume = entry->volume + entry->chorusVolume;
        if (volume < 0) {
            volume = 0;
        }
        if (volume > POKEMON_VOICE_VOLUME_MAX) {
            volume = POKEMON_VOICE_VOLUME_MAX;
        }
        if (!NNS_SndWaveOutStart(entry->chorusHandle, NNS_SND_WAVE_FORMAT_PCM8, entry->samples, FALSE, 0, entry->size,
                                 entry->sampleRate, PokemonVoice_CalculationVolume(volume),
                                 entry->speed + entry->chorusSpeed, entry->pan)) {
            return FALSE;
        }
    }
    entry->playing = TRUE;
    return TRUE;
}

static void PokemonVoice_ReleaseCore(PokemonVoiceEntry *entry) {
    NNS_SndWaveOutStop(entry->handle);
    NNS_SndWaveOutWaitForChannelStop(entry->handle);
    NNS_SndWaveOutFreeChannel(entry->handle);
    if (entry->chorus == TRUE) {
        NNS_SndWaveOutStop(entry->chorusHandle);
        NNS_SndWaveOutWaitForChannelStop(entry->chorusHandle);
        NNS_SndWaveOutFreeChannel(entry->chorusHandle);
    }
    entry->playing = FALSE;
    PokemonVoice_Reset(entry);
}

u32 PokemonVoice_Play(u32 species, u32 form, u32 pan, u32 chorus, u32 chorusVolume, u32 chorusSpeed, u32 reverse,
                      const PokemonVoiceChatterInfo *chatterInfo) {
    u16 handle;

    // Waits until the sound thread has loaded the next BGM
    while (GFL_SoundIsLoadThreadRunning() == TRUE) {
        OS_Sleep(2);
    }
    handle = PokemonVoice_Load(species, form, pan, chorus, chorusVolume, chorusSpeed, reverse, chatterInfo);
    PokemonVoice_StartPlayback(handle);
    return handle;
}

u32 PokemonVoice_Load(u32 species, u32 form, u32 pan, u32 chorus, u32 chorusVolume, u32 chorusSpeed, u32 reverse,
                      const PokemonVoiceChatterInfo *chatterInfo) {
    PokemonVoiceEntry *entry;
    u32 handle;
    u32 waveArc;

    sSystem.getResourceID(species, form, &waveArc);
    handle = PokemonVoice_AcquireHandle();
    entry = &sSystem.entries[handle];
    if (entry->playing == TRUE) {
        PokemonVoice_ReleaseCore(entry);
    }
    if (!sSystem.getWaveInfo(species, form, chatterInfo, &entry->samples, &entry->size, &entry->sampleRate,
                             &entry->speed, &entry->volume)) {
        PokemonVoice_LoadWaveArc(entry, waveArc);
    }
    if (reverse) {
        PokemonVoice_ReverseSamples(entry->samples, entry->size);
    }
    entry->pan = pan;
    entry->chorus = chorus;
    entry->chorusVolume = chorusVolume;
    entry->chorusSpeed = chorusSpeed;
    return handle;
}

BOOL PokemonVoice_StartPlayback(u32 handle) {
    if (!PokemonVoice_StartPlaybackCore(&sSystem.entries[handle])) {
        PokemonVoice_ReleaseCore(&sSystem.entries[handle]);
        return FALSE;
    }
    return TRUE;
}

void PokemonVoice_AdjustVolume(u32 handle, s8 volume) {
    PokemonVoiceEntry *entry = &sSystem.entries[handle];
    int newVolume;

    if (!entry->playing) {
        return;
    }
    newVolume = entry->volume + volume;
    if (newVolume < 0) {
        newVolume = 0;
    }
    if (newVolume > POKEMON_VOICE_VOLUME_MAX) {
        newVolume = POKEMON_VOICE_VOLUME_MAX;
    }
    entry->volume = newVolume;
    NNS_SndWaveOutSetVolume(entry->handle, PokemonVoice_CalculationVolume(entry->volume));
    if (entry->chorus == TRUE) {
        newVolume = entry->volume + entry->chorusVolume;
        if (newVolume < 0) {
            newVolume = 0;
        }
        if (newVolume > POKEMON_VOICE_VOLUME_MAX) {
            newVolume = POKEMON_VOICE_VOLUME_MAX;
        }
        // BUG: the chorus's volume is set on the cry's own channel, so the chorus keeps its volume
#ifdef BUGFIX
        NNS_SndWaveOutSetVolume(entry->chorusHandle, PokemonVoice_CalculationVolume(newVolume));
#else
        NNS_SndWaveOutSetVolume(entry->handle, PokemonVoice_CalculationVolume(newVolume));
#endif
    }
}

void PokemonVoice_AdjustSpeed(u32 handle, s32 speed) {
    PokemonVoiceEntry *entry = &sSystem.entries[handle];

    if (!entry->playing) {
        return;
    }
    entry->speed += speed;
    NNS_SndWaveOutSetSpeed(entry->handle, entry->speed);
    if (entry->chorus == TRUE) {
        NNS_SndWaveOutSetSpeed(entry->chorusHandle, entry->speed + entry->chorusSpeed);
    }
}

s8 PokemonVoice_GetVolume(u32 handle) {
    PokemonVoiceEntry *entry = &sSystem.entries[handle];

    if (entry->playing == FALSE) {
        return 0;
    }
    return entry->volume;
}

int PokemonVoice_GetSpeed(u32 handle) {
    PokemonVoiceEntry *entry = &sSystem.entries[handle];

    if (entry->playing == FALSE) {
        return POKEMON_VOICE_DEFAULT_SPEED;
    }
    return entry->speed;
}

const s8 *PokemonVoice_GetSamples(u32 handle) {
    PokemonVoiceEntry *entry = &sSystem.entries[handle];

    if (entry->playing == FALSE) {
        return NULL;
    }
    return entry->samples;
}

u32 PokemonVoice_GetSampleCount(u32 handle) {
    PokemonVoiceEntry *entry = &sSystem.entries[handle];

    if (entry->playing == FALSE) {
        return 0;
    }
    return entry->size;
}

int PokemonVoice_GetSampleRate(u32 handle) {
    PokemonVoiceEntry *entry = &sSystem.entries[handle];

    if (entry->playing == FALSE) {
        return POKEMON_VOICE_DEFAULT_RATE;
    }
    return entry->sampleRate;
}

void PokemonVoice_Release(u32 handle) {
    if (sSystem.entries[handle].playing == TRUE) {
        PokemonVoice_ReleaseCore(&sSystem.entries[handle]);
    }
}

BOOL PokemonVoice_IsPlaying(u32 handle) {
    return sSystem.entries[handle].playing;
}

static void PokemonVoice_ReverseSamples(u8 *samples, u32 size) {
    u32 i;
    u8 sample;

    for (i = 0; i < size / 2; i++) {
        sample = samples[i];
        samples[i] = samples[size - 1 - i];
        samples[size - 1 - i] = sample;
    }
}

// The game's PokemonVoiceGetResourceIDFunction: the wave archive of a species and form
void getResourceIDFunction(u32 species, u32 form, u32 *waveArc) {
    const PokemonVoiceFormEntry *entry;
    u32 i;

    if (species < 1 || species > POKEMON_VOICE_SPECIES_MAX) {
        *waveArc = 1;
        return;
    }
    if (species >= POKEMON_VOICE_DIRECT_MIN && species <= POKEMON_VOICE_SPECIES_MAX) {
        *waveArc = species;
        return;
    }
    for (i = 0; i < NELEMS(POKEMON_VOICE_EXTRA_ENTRIES); i++) {
        entry = &POKEMON_VOICE_EXTRA_ENTRIES[i];
        if (entry->species == species && form == entry->form) {
            *waveArc = entry->waveArc;
            return;
        }
    }
    *waveArc = species;
}

// The game's PokemonVoiceGetWaveInfoFunction: gives the cry's volume, and for a Chatot with a recording the recording,
// at a random speed
BOOL getWaveInfoFunction(u32 species, u32 form, const PokemonVoiceChatterInfo *chatterInfo, void **samples, u32 *size,
                         u32 *sampleRate, u32 *speed, s8 *volume) {
    PokemonVoiceData data;

    if (species < 1 || species > POKEMON_VOICE_SPECIES_MAX) {
        species = 1;
    }
    GFL_ArcSystemRead(&data, ARCID_POKEMON_VOICE_DATA, species);
    *volume = data.volume;
    if (chatterInfo == NULL) {
        return FALSE;
    }
    if (species == SPECIES_CHATOT && form == 0 && doesChatotExist(chatterInfo->chatter) == TRUE) {
        ChatotVoice_Decode(*samples, getChatterVoice(chatterInfo->chatter));
        *size = CHATOT_VOICE_DECODED_SIZE;
        *sampleRate = CHATOT_VOICE_DECODED_SIZE;
        *volume = CHATTER_VOLUME;
        *speed = GFL_RandomLC(0x2000) + 0x8000;
        return TRUE;
    }
    return FALSE;
}

void PokemonVoice_CreateChatterInfo(PokemonVoiceChatterInfo *info) {
    info->chatter = getChatterBlockAddress(SaveControl_GetInstance());
}
