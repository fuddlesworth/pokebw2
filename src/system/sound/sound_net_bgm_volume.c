#include "types.h"
#include "gfl/gfl_dwc_wrapper.h"
#include "gfl/gfl_sound.h"
#include "gfl/net/net_gfl_net.h"

// The BGM's volume while a Wi-Fi connection may be using the sound, as during voice chat. One function between the
// friend checks and net_err.c that belongs to neither by what it uses; the ROM has no string for the file, so the
// name is a guess.

void NetBgmVolume_Set(u16 trackMask, s32 volume) {
    if (!GFL_NetIsWifi() || DWCRap_IsVoiceChatEnabled() == 0) {
        GFL_SndBGMSetVolume(trackMask, volume);
    }
}
