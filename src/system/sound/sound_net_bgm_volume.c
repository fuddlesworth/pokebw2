#include "types.h"
#include "gfl/net/net_gfl_net.h"
#include "system/sound/sound_system.h"
#include "wifi/device/device_dwc_wrapper.h"

// The BGM's volume while a Wi-Fi connection may be using the sound, as during voice chat. One function between the
// friend checks and net_err.c that belongs to neither by what it uses; the ROM has no string for the file, so the
// name is a guess.

void NetBgmVolume_Set(u16 trackMask, s32 volume) {
    if (!GFL_NetIsWifi() || DWCWrapper_IsVoiceChatEnabled() == 0) {
        GFL_SoundBGMSetVolume(trackMask, volume);
    }
}
