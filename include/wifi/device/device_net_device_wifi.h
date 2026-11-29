#ifndef POKEBW2_WIFI_DEVICE_DEVICE_NET_DEVICE_WIFI_H
#define POKEBW2_WIFI_DEVICE_DEVICE_NET_DEVICE_WIFI_H

#include "types.h"
#include "gfl/net/net_gfl_net.h"

// net_devwifi.c, in overlay 11: the GFL net device for Wi-Fi, a table of functions over dwc_rap.c

// The device table for Wi-Fi, which main's NetDefine_LoadDevice returns for the Wi-Fi connection types
const GFLNetDevTable *NetDevWifi_GetTable(void);

#endif // POKEBW2_WIFI_DEVICE_DEVICE_NET_DEVICE_WIFI_H
