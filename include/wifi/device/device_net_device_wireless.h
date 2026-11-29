#ifndef POKEBW2_WIFI_DEVICE_DEVICE_NET_DEVICE_WIRELESS_H
#define POKEBW2_WIFI_DEVICE_DEVICE_NET_DEVICE_WIRELESS_H

#include "types.h"
#include "gfl/net/net_gfl_net.h"

// net_devwireless.c, in overlay 30: the GFL net device for local wireless, a table of functions over net_whpipe.c

// The device table that NetDefine_LoadDevice gives for the wireless net types
const GFLNetDevTable *NetDevWireless_GetTable(void);

#endif // POKEBW2_WIFI_DEVICE_DEVICE_NET_DEVICE_WIRELESS_H
