#include "app/unova_link/unova_link_key_system_flow.h"
#include "text/system/key_system.h"

// The key animations' data: the palette of each key, where the key, the plate and the key of an enabled setting
// move, and the names of the keys in each version's order. A data-only unit between key_system_net.c and
// key_system_flow.c; MWCC sorts its objects by size, and the order of the twelve positions among themselves comes
// from the declaration order through its heapsort (several orders give the ROM's; this is one). The ROM doesn't
// name the unit; the name is ours.
const KeySystemPosition sKeyOutStart = { 184, 104 };
const KeySystemPosition sShowInStart = { 128, -32 };
const KeySystemPosition sKeyOutEnd = { 184, 122 };
const u8 sKeyPalettes[KEY_SYSTEM_KEY_COUNT] = { 2, 1, 1, 1, 2 };
const u16 sKeyNameMsgs[2][KEY_SYSTEM_KEY_COUNT] = {
    { KeySystem_Text_EasyMode, KeySystem_Text_ChallengeMode, KeySystem_Text_BlackCity, KeySystem_Text_IronChamber,
      KeySystem_Text_IcebergChamber },
    { KeySystem_Text_EasyMode, KeySystem_Text_ChallengeMode, KeySystem_Text_WhiteForest, KeySystem_Text_IronChamber,
      KeySystem_Text_IcebergChamber },
};
const u16 sReceivedKeyNameMsgs[2][KEY_SYSTEM_KEY_COUNT] = {
    { KeySystem_Text_EasyMode, KeySystem_Text_ChallengeMode, KeySystem_Text_BlackCity, KeySystem_Text_IronChamber,
      KeySystem_Text_IcebergChamber },
    { KeySystem_Text_EasyMode, KeySystem_Text_ChallengeMode, KeySystem_Text_WhiteForest, KeySystem_Text_IronChamber,
      KeySystem_Text_IcebergChamber },
};
const KeySystemPosition sKeyInStart = { 184, -32 };
const KeySystemPosition sKeyInEnd = { 184, 104 };
const KeySystemPosition sShowInEnd = { 128, 104 };
const KeySystemPosition sPlateUpStart = { 128, 208 };
const KeySystemPosition sShowOutStart = { 128, 104 };
const KeySystemPosition sPlateUpEnd = { 128, 114 };
const KeySystemPosition sPlateDownEnd = { 128, 208 };
const KeySystemPosition sShowOutEnd = { 128, 288 };
const KeySystemPosition sPlateDownStart = { 128, 114 };
