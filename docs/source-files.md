# Source files

Each source file is one of the game's original files, as [Code organization](code-organization.md) describes. This lists
the files of every overlay that has some, with the evidence for their names; ARM9 main's and the autoloads' files, the
game's `src/gfl` and `src/system` and the libraries linked there (NitroSDK, TwlSDK, DWC and MSL), are in their
`delinks.txt` only. `tools/decomp/source_files.py --markdown` prints the tables below from the configs and the ROM:

- **Boundaries.** The linker placed one object per original file, so a file's `.text`, `.rodata`, `.data` and `.bss`
  are each one range, in the same order in every section. `tools/decomp/source_files.py OVERLAY` lists the file names
  embedded in the overlay and where they are used, and `--profile START END` scores each function boundary by whether
  the data references on both sides stay in file order and how many calls cross it. A boundary between two embedded
  names is where both scores are lowest; a boundary without a name nearby comes from the data order alone.
- **Names.** "string" means the overlay embeds the file's name (the address is that of the string, in the file's
  `.data`), which some function passes to `GFL_HeapAllocate` or an assert. "descriptive" means the ROM gives no name,
  and the file is named for what it does, never for an overlay number.
- **Status.** "complete" files link their compiled C. "partial" files link the original code until every function
  matches and the data they use is written; `docs/nonmatching-functions.md` lists the functions in C that do not match.
- Functions outside every file remain in the gaps that dsd leaves between them, in original assembly.
  A gap can also contain linker-generated metadata or alignment fill, as in ITCM below.

ITCM's 15 functions are in five complete source files in both versions, covering `0x01ff8020`-`0x01ff939c`.
The leading `0x01ff8000`-`0x01ff8020` gap contains the empty static-initializer list's zero terminator
and alignment fill: each original ROM's autoload entry points its initializer field at `0x01ff8000`,
and the startup code copies initializer pointers through the first zero. The final four bytes through
`0x01ff93a0` are zero alignment fill, and ITCM has no BSS. These ranges require no additional source
registration. Resolving the compiled objects' calls and pool references reproduces each original
ITCM image byte for byte, including the existing original-SDK assembly routines.

The DTCM and autoloads 2 and 3 start the same way: each autoload's `sinit_start` is its first byte, so its first gap is
its empty static-initializer list's zero terminator and the zero fill to its first object (autoloads 2 and 3 hold
nothing else). The zero fill that aligns a module section's end to 32 bytes is the linker's too: the DTCM's `.bss` after
its eight bytes, the end of ARM9 main's `.data` after `fs_overlay_digest.c`, and the end of overlay 81's `.data`. These
gaps stay in the link, which needs their bytes, but `tools/build/complete_report.py` leaves them out of the report's
files, after checking each against the object dsd wrote for it: they are no file to decompile. Any other gap counts as
a file still to find.

### Overlay 0

3 of 3 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `game_sync_event_game_sync.c` | `0x0214f500`–`0x0214f904` | 3 | complete | descriptive |

### Overlay 1

4 of 4 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gts_event_gts_negotiation.c` | `0x0214f500`–`0x0214f8dc` | 4 | complete | ROM's `event_gtsnego.c`, string at `0x0214f8e0` |

### Overlay 2

3 of 3 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_match_event_wifi_battle_match.c` | `0x0214f500`–`0x0214f6a0` | 3 | complete | ROM's `event_wifibattlematch.c`, string at `0x0214f6c0` |

### Overlay 3

3 of 3 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_recorder_event_battle_video.c` | `0x0214f500`–`0x0214f608` | 3 | complete | descriptive |

### Overlay 4

3 of 3 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `world_trade_event_world_trade.c` | `0x0214f500`–`0x0214f6c8` | 3 | complete | descriptive |

### Overlay 5

2 of 2 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `world_tournament_event_world_tournament_wifi.c` | `0x0214f500`–`0x0214f5c8` | 2 | complete | ROM's `event_wbt_wifi.c`, string at `0x0214f5e0` |

### Overlay 8

9 of 9 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `wifi_event_wifi_club.c` | `0x0214f500`–`0x0214fe88` | 9 | complete | ROM's `event_wificlub.c`, string at `0x0214fee0` |

### Overlay 9

3 of 3 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_subway_event_wifi_battle_subway.c` | `0x0214f500`–`0x0214f614` | 3 | complete | descriptive |

### Overlay 10

6 of 6 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `event_make.c` | `0x0214ff00`–`0x0215039c` | 6 | complete | descriptive |

### Overlay 11

1688 of 1688 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `device_net_device_wifi.c` | `0x021503c0`–`0x021505d4` | 26 | complete | ROM's `net_devwifi.c`, string at `0x021852ac` |
| `device_dwc_wrapper.c` | `0x021505d4`–`0x02152078` | 77 | complete | ROM's `dwc_rap.c`, string at `0x021852d0` |
| `device_dwc_wrapper_common.c` | `0x02152078`–`0x0215251c` | 14 | complete | ROM's `dwc_rapcommon.c`, string at `0x021853f0` |
| `cps.c` | `0x0215251c`–`0x02155e34` | 113 | complete | descriptive |
| `socl_startup.c` | `0x02155e34`–`0x02156000` | 6 | complete | descriptive |
| `socl_command.c` | `0x02156000`–`0x02156200` | 13 | complete | descriptive |
| `socl_create.c` | `0x02156200`–`0x021564cc` | 8 | complete | descriptive |
| `socl_bind.c` | `0x021564cc`–`0x021566d8` | 4 | complete | descriptive |
| `socl_read.c` | `0x021566d8`–`0x02156d8c` | 13 | complete | descriptive |
| `socl_write.c` | `0x02156d8c`–`0x0215724c` | 8 | complete | descriptive |
| `socl_shutdown.c` | `0x0215724c`–`0x021572f4` | 2 | complete | descriptive |
| `socl_close.c` | `0x021572f4`–`0x02157620` | 7 | complete | descriptive |
| `socl_cleanup.c` | `0x02157620`–`0x02157894` | 8 | complete | descriptive |
| `socl_poll.c` | `0x02157894`–`0x02157978` | 2 | complete | descriptive |
| `socl_misc.c` | `0x02157978`–`0x02157af0` | 5 | complete | descriptive |
| `socl_list.c` | `0x02157af0`–`0x02157bd0` | 9 | complete | descriptive |
| `soc.c` | `0x02157bd0`–`0x02158174` | 23 | complete | descriptive |
| `socl_ssl.c` | `0x02158174`–`0x02158250` | 3 | complete | descriptive |
| `ssl.c` | `0x02158250`–`0x0215a6b4` | 60 | complete | descriptive |
| `md5.c` | `0x0215a6b4`–`0x0215ab04` | 6 | complete | descriptive |
| `sha1.c` | `0x0215ab04`–`0x0215b1d8` | 8 | complete | descriptive |
| `ssl_rc4.c` | `0x0215b1d8`–`0x0215b274` | 2 | complete | descriptive |
| `biginteger.c` | `0x0215b274`–`0x0215bbec` | 19 | complete | descriptive |
| `wcm_system.c` | `0x0215bbec`–`0x0215c594` | 39 | complete | descriptive |
| `wcm_aplist.c` | `0x0215c594`–`0x0215cac4` | 14 | complete | descriptive |
| `wcm_cpsif.c` | `0x0215cac4`–`0x0215cd28` | 13 | complete | descriptive |
| `wcm_util.c` | `0x0215cd28`–`0x0215ce88` | 6 | complete | descriptive |
| `wcm_wmif.c` | `0x0215ce88`–`0x0215dd74` | 21 | complete | descriptive |
| `dwc_nonport.c` | `0x0215dd74`–`0x0215dda8` | 3 | complete | descriptive |
| `dwc_nasfunc.c` | `0x0215dda8`–`0x0215dffc` | 5 | complete | descriptive |
| `dwc_nastime.c` | `0x0215dffc`–`0x0215e160` | 1 | complete | descriptive |
| `dwc_common.c` | `0x0215e160`–`0x0215e344` | 5 | complete | descriptive |
| `dwc_friend.c` | `0x0215e344`–`0x0215f410` | 37 | complete | descriptive |
| `dwc_login.c` | `0x0215f410`–`0x0215fa0c` | 16 | complete | descriptive |
| `dwc_main.c` | `0x0215fa0c`–`0x02160e10` | 49 | complete | descriptive |
| `dwc_match.c` | `0x02160e10`–`0x02168818` | 161 | complete | descriptive |
| `dwc_transport.c` | `0x02168818`–`0x021694d4` | 41 | complete | descriptive |
| `dwc_auth.c` | `0x021694d4`–`0x0216a408` | 30 | complete | descriptive |
| `dwc_http_client.c` | `0x0216a408`–`0x0216b14c` | 25 | complete | descriptive |
| `dwc_conntest.c` | `0x0216b14c`–`0x0216bbe4` | 8 | complete | descriptive |
| `dwc_profanity.c` | `0x0216bbe4`–`0x0216c154` | 6 | complete | descriptive |
| `dwc_svcloc.c` | `0x0216c154`–`0x0216c520` | 5 | complete | descriptive |
| `gsAvailable.c` | `0x0216c520`–`0x0216c764` | 5 | complete | descriptive |
| `gsCore.c` | `0x0216c764`–`0x0216cac0` | 11 | complete | descriptive |
| `gsCrypt.c` | `0x0216cac0`–`0x0216cc2c` | 1 | complete | descriptive |
| `gsDebug.c` | `0x0216cc2c`–`0x0216cd94` | 5 | complete | descriptive |
| `gsLargeInt.c` | `0x0216cd94`–`0x0216dd9c` | 18 | complete | descriptive |
| `gsMemory.c` | `0x0216dd9c`–`0x0216de10` | 8 | complete | descriptive |
| `gsPlatformSocket.c` | `0x0216de10`–`0x0216e204` | 22 | complete | descriptive |
| `gsPlatformThread.c` | `0x0216e204`–`0x0216e250` | 6 | complete | descriptive |
| `gsPlatformUtil.c` | `0x0216e250`–`0x0216ea4c` | 25 | complete | descriptive |
| `gsSoap.c` | `0x0216ea4c`–`0x0216ec58` | 9 | complete | descriptive |
| `gsStringUtil.c` | `0x0216ec58`–`0x0216eea8` | 7 | complete | descriptive |
| `gsUdpEngine.c` | `0x0216eea8`–`0x0216fbe0` | 26 | complete | descriptive |
| `gsXML.c` | `0x0216fbe0`–`0x021713e0` | 50 | complete | descriptive |
| `screen.c` | `0x021713e0`–`0x021714cc` | 4 | complete | descriptive |
| `darray.c` | `0x021714cc`–`0x02171818` | 20 | complete | descriptive |
| `hashtable.c` | `0x02171818`–`0x021719fc` | 9 | complete | descriptive |
| `md5c.c` | `0x021719fc`–`0x0217241c` | 10 | complete | descriptive |
| `gp.c` | `0x0217241c`–`0x02172d68` | 21 | complete | descriptive |
| `gpi.c` | `0x02172d68`–`0x02173504` | 6 | complete | descriptive |
| `gpiBuddy.c` | `0x02173504`–`0x02174dd4` | 12 | complete | descriptive |
| `gpiBuffer.c` | `0x02174dd4`–`0x02175458` | 13 | complete | descriptive |
| `gpiCallback.c` | `0x02175458`–`0x02175750` | 4 | complete | descriptive |
| `gpiConnect.c` | `0x02175750`–`0x0217688c` | 10 | complete | descriptive |
| `gpiInfo.c` | `0x0217688c`–`0x02177cc0` | 13 | complete | descriptive |
| `gpiKeys.c` | `0x02177cc0`–`0x02178084` | 8 | complete | descriptive |
| `gpiOperation.c` | `0x02178084`–`0x02178458` | 7 | complete | descriptive |
| `gpiPeer.c` | `0x02178458`–`0x02179220` | 24 | complete | descriptive |
| `gpiProfile.c` | `0x02179220`–`0x02179834` | 20 | complete | descriptive |
| `gpiSearch.c` | `0x02179834`–`0x0217b5fc` | 7 | complete | descriptive |
| `gpiTransfer.c` | `0x0217b5fc`–`0x0217b6a8` | 2 | complete | descriptive |
| `gpiUnique.c` | `0x0217b6a8`–`0x0217b7e0` | 2 | complete | descriptive |
| `gpiUtility.c` | `0x0217b7e0`–`0x0217bb30` | 9 | complete | descriptive |
| `gbucket.c` | `0x0217bb30`–`0x0217beac` | 14 | complete | descriptive |
| `gstats.c` | `0x0217beac`–`0x0217c788` | 28 | complete | descriptive |
| `gt2Auth.c` | `0x0217c788`–`0x0217c944` | 4 | complete | descriptive |
| `gt2Buffer.c` | `0x0217c944`–`0x0217c9f4` | 6 | complete | descriptive |
| `gt2Callback.c` | `0x0217c9f4`–`0x0217ce00` | 10 | complete | descriptive |
| `gt2Connection.c` | `0x0217ce00`–`0x0217d144` | 14 | complete | descriptive |
| `gt2Main.c` | `0x0217d144`–`0x0217d3ac` | 22 | complete | descriptive |
| `gt2Message.c` | `0x0217d3ac`–`0x0217e768` | 51 | complete | descriptive |
| `gt2Socket.c` | `0x0217e768`–`0x0217ed14` | 15 | complete | descriptive |
| `gt2Utility.c` | `0x0217ed14`–`0x0217ee90` | 3 | complete | descriptive |
| `NATify.c` | `0x0217ee90`–`0x0217f490` | 7 | complete | descriptive |
| `natneg.c` | `0x0217f490`–`0x02180774` | 29 | complete | descriptive |
| `qr2.c` | `0x02180774`–`0x02181fb0` | 35 | complete | descriptive |
| `qr2regkeys.c` | `0x02181fb0`–`0x02182040` | 2 | complete | descriptive |
| `sb_crypt.c` | `0x02182040`–`0x02182220` | 5 | complete | descriptive |
| `sb_queryengine.c` | `0x02182220`–`0x021828c4` | 20 | complete | descriptive |
| `sb_server.c` | `0x021828c4`–`0x02182f64` | 36 | complete | descriptive |
| `sb_serverbrowsing.c` | `0x02182f64`–`0x021833f8` | 17 | complete | descriptive |
| `sb_serverlist.c` | `0x021833f8`–`0x02184fc8` | 55 | complete | descriptive |

### Overlay 12

1668 of 1668 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `event_irc_battle.c` | `0x021503c0`–`0x02150cf8` | 13 | complete | ROM's `event_ircbattle.c`, string at `0x0216dfa0` |
| `musical_event.c` | `0x02150cf8`–`0x02151e68` | 33 | complete | string at `0x0216dfb4` |
| `musical_dress_up_system.c` | `0x02151e68`–`0x02151f90` | 5 | complete | ROM's `musical_dressup_sys.c`, string at `0x0216dfd0` |
| `musical_stage_system.c` | `0x02151f90`–`0x021522d8` | 9 | complete | ROM's `musical_stage_sys.c`, string at `0x0216dff4` |
| `musical_program.c` | `0x021522d8`–`0x0215264c` | 15 | complete | string at `0x0216e008` |
| `event_colosseum_battle.c` | `0x0215264c`–`0x0215291c` | 3 | complete | descriptive |
| `communication_delivery_beacon.c` | `0x0215291c`–`0x02152c0c` | 22 | complete | ROM's `delivery_beacon.c`, string at `0x0216e0a8` |
| `communication_delivery_irc.c` | `0x02152c0c`–`0x02153160` | 27 | complete | ROM's `delivery_irc.c`, string at `0x0216e180` |
| `mystery_gift_pokemon.c` | `0x02153160`–`0x021535dc` | 1 | complete | descriptive |
| `entralink_intrude_work.c` | `0x021535dc`–`0x0215366c` | 12 | complete | descriptive |
| `script_system.c` | `0x0215366c`–`0x02153da4` | 41 | complete | ROM's `script_sys.c`, string at `0x0216e190` |
| `script_work.c` | `0x02153da4`–`0x02154070` | 31 | complete | string at `0x0216e1b4` |
| `script_sub_event.c` | `0x02154070`–`0x02154180` | 7 | complete | descriptive |
| `script_command_vm.c` | `0x02154180`–`0x02154948` | 59 | complete | descriptive |
| `script_plugin.c` | `0x02154948`–`0x02154a64` | 5 | complete | descriptive |
| `map_matrix.c` | `0x02154a64`–`0x02154c94` | 15 | complete | string at `0x0216e1c4` |
| `map_replace.c` | `0x02154c94`–`0x02154ea0` | 11 | complete | string at `0x0216e1d4` |
| `encounter_respawn_zone.c` | `0x02154ea0`–`0x02154f98` | 7 | complete | descriptive |
| `script_trainer_script.c` | `0x02154f98`–`0x021550a4` | 11 | complete | descriptive |
| `script_command_work.c` | `0x021550a4`–`0x021555f8` | 47 | complete | ROM's `scrcmd_work.c`, string at `0x0216e1e4` |
| `script_command_game_state.c` | `0x021555f8`–`0x02156174` | 55 | complete | descriptive |
| `script_command_pokemon.c` | `0x02156174`–`0x021574a4` | 43 | complete | ROM's `scrcmd_pokemon.c`, string at `0x0216e1f4` |
| `script_command_proc.c` | `0x021574a4`–`0x02157c20` | 21 | complete | ROM's `scrcmd_proc.c`, string at `0x0216e208` |
| `script_command_day_care.c` | `0x02157c20`–`0x021580c4` | 18 | complete | ROM's `scrcmd_sodateya.c`, string at `0x0216e218` |
| `script_command_musical.c` | `0x021580c4`–`0x021590ec` | 27 | complete | ROM's `scrcmd_musical.c`, string at `0x0216e22c` |
| `encounter_roaming.c` | `0x021590ec`–`0x02159230` | 14 | complete | ROM's `field_encount_st.c`, string at `0x0216e240` |
| `event_hm_event.c` | `0x02159230`–`0x02159bc0` | 44 | complete | descriptive |
| `script_command_network.c` | `0x02159bc0`–`0x02159d54` | 9 | complete | ROM's `scrcmd_network.c`, string at `0x0216e254` |
| `script_command_stadium.c` | `0x02159d54`–`0x0215a0b0` | 9 | complete | descriptive |
| `event_battle_lose.c` | `0x0215a0b0`–`0x0215a19c` | 2 | complete | descriptive |
| `event_game_clear.c` | `0x0215a19c`–`0x0215a7a4` | 13 | complete | descriptive |
| `event_menu.c` | `0x0215a7a4`–`0x0215aad8` | 7 | complete | descriptive |
| `event_shortcut_menu.c` | `0x0215aad8`–`0x0215b488` | 13 | complete | string at `0x0216e268` |
| `event_proc_link.c` | `0x0215b488`–`0x0215c4f8` | 37 | complete | ROM's `event_field_proclink.c`, string at `0x0216e280` |
| `event_save.c` | `0x0215c4f8`–`0x0215c6b0` | 5 | complete | descriptive |
| `event_action_call.c` | `0x0215c6b0`–`0x0215cb48` | 13 | complete | descriptive |
| `event_3d_demo.c` | `0x0215cb48`–`0x0215cd58` | 5 | complete | descriptive |
| `map_city_state.c` | `0x0215cd58`–`0x0215cda4` | 3 | complete | descriptive |
| `event_data_system.c` | `0x0215cda4`–`0x0215dabc` | 61 | complete | ROM's `eventdata_system.c`, string at `0x0216e298` |
| `actor_tool.c` | `0x0215dabc`–`0x0215ee10` | 69 | complete | descriptive |
| `map_zone_change.c` | `0x0215ee10`–`0x0215ef60` | 9 | complete | descriptive |
| `event_item_use_event.c` | `0x0215ef60`–`0x0215f23c` | 13 | complete | descriptive |
| `event_hidden_item.c` | `0x0215f23c`–`0x0215f2d0` | 4 | complete | descriptive |
| `event_calendar.c` | `0x0215f2d0`–`0x0215f440` | 11 | complete | ROM's `calender.c`, string at `0x0216e2ac` |
| `script_command_n_demo.c` | `0x0215f440`–`0x0215f55c` | 5 | complete | descriptive |
| `beacon_game_beacon_search.c` | `0x0215f55c`–`0x0215f958` | 17 | complete | ROM's `game_beacon_search.c`, string at `0x0216e2b8` |
| `beacon_game_beacon_set.c` | `0x0215f958`–`0x02160668` | 86 | complete | descriptive |
| `map_symbol_map.c` | `0x02160668`–`0x021609b4` | 12 | complete | ROM's `symbol_map.c`, string at `0x0216e2d0` |
| `event_royal_unova.c` | `0x021609b4`–`0x02160b80` | 8 | complete | descriptive |
| `script_command_unity_tower.c` | `0x02160b80`–`0x02160dc8` | 7 | complete | descriptive |
| `effect_building_enter_effect.c` | `0x02160dc8`–`0x02160eb4` | 3 | complete | descriptive |
| `town_map_util.c` | `0x02160eb4`–`0x02160ff4` | 2 | complete | descriptive |
| `script_command_phrase_select.c` | `0x02160ff4`–`0x021611e0` | 2 | complete | descriptive |
| `script_command_weather.c` | `0x021611e0`–`0x02161260` | 1 | complete | descriptive |
| `map_symbol_save_field.c` | `0x02161260`–`0x021613d0` | 8 | complete | descriptive |
| `communication_comm_player.c` | `0x021613d0`–`0x02161844` | 12 | complete | ROM's `comm_player.c`, string at `0x0216e2e4` |
| `battle_subway_comm.c` | `0x02161844`–`0x02161c88` | 27 | complete | descriptive |
| `battle_facility_event.c` | `0x02161c88`–`0x02161f6c` | 4 | complete | descriptive |
| `battle_facility_tool.c` | `0x02161f6c`–`0x02162b64` | 22 | complete | ROM's `fld_btl_inst_tool.c`, string at `0x0216e36c` |
| `event_c_gear_power_on.c` | `0x02162b64`–`0x02162c48` | 3 | complete | descriptive |
| `event_trial_house.c` | `0x02162c48`–`0x02162f44` | 6 | complete | descriptive |
| `event_ev_time.c` | `0x02162f44`–`0x021631c8` | 13 | complete | descriptive |
| `map_g3d_map.c` | `0x021631c8`–`0x02163b38` | 47 | complete | ROM's `field_g3d_map.c`, string at `0x0216e380` |
| `report_event.c` | `0x02163b38`–`0x02164330` | 20 | complete | string at `0x0216e390` |
| `event_shaymin_form.c` | `0x02164330`–`0x02164490` | 4 | complete | descriptive |
| `script_command_trial_house.c` | `0x02164490`–`0x02164838` | 16 | complete | descriptive |
| `script_command_actor_move.c` | `0x02164838`–`0x021649ec` | 4 | complete | descriptive |
| `event_season_form.c` | `0x021649ec`–`0x02164ae0` | 1 | complete | descriptive |
| `script_command_entree_forest.c` | `0x02164ae0`–`0x021652cc` | 16 | complete | descriptive |
| `event_survey.c` | `0x021652cc`–`0x02165598` | 14 | complete | descriptive |
| `script_command_special_pokemon_gimmick.c` | `0x02165598`–`0x0216598c` | 8 | complete | descriptive |
| `event_one_time_gifts.c` | `0x0216598c`–`0x021659ec` | 2 | complete | descriptive |
| `name_input_setup.c` | `0x021659ec`–`0x02165b1c` | 7 | complete | ROM's `namein_setup.c`, string at `0x0216e3a0` |
| `event_league_lift.c` | `0x02165b1c`–`0x02165eb8` | 7 | complete | descriptive |
| `event_battle_subway.c` | `0x02165eb8`–`0x02166664` | 17 | complete | descriptive |
| `actor.c` | `0x02166664`–`0x02168320` | 270 | complete | ROM's `fldmmdl.c`, string at `0x0216e5c0` |
| `funfest_mission_field.c` | `0x02168320`–`0x02168468` | 5 | complete | descriptive |
| `event_burmy_form.c` | `0x02168468`–`0x021684bc` | 1 | complete | descriptive |
| `event_battle.c` | `0x021684bc`–`0x0216919c` | 26 | complete | string at `0x0216e5dc` |
| `trainer_card_system.c` | `0x0216919c`–`0x02169c1c` | 23 | complete | ROM's `trcard_sys.c`, string at `0x0216e5ec` |
| `script_command_special_pokemon.c` | `0x02169c1c`–`0x02169c7c` | 4 | complete | descriptive |
| `move_tutor.c` | `0x02169c7c`–`0x02169e18` | 4 | complete | ROM's `waza_oshie.c`, string at `0x0216e5fc` |
| `menu_g3d_text_draw.c` | `0x02169e18`–`0x0216a190` | 7 | complete | descriptive |
| `pass_power_check.c` | `0x0216a190`–`0x0216a23c` | 2 | complete | descriptive |
| `actor_pair_system.c` | `0x0216a23c`–`0x0216a6a4` | 16 | complete | ROM's `pair_sys.c`, string at `0x0216e60c` |
| `script_command_hollow_rival.c` | `0x0216a6a4`–`0x0216a82c` | 7 | complete | descriptive |
| `script_command_key_system.c` | `0x0216a82c`–`0x0216a950` | 5 | complete | ROM's `scrcmd_keysystem.c`, string at `0x0216e618` |
| `script_command_download_data.c` | `0x0216a950`–`0x0216abc0` | 6 | complete | descriptive |
| `script_command_pedometer.c` | `0x0216abc0`–`0x0216ac28` | 3 | complete | descriptive |
| `entralink_hidden_hollow.c` | `0x0216ac28`–`0x0216acc4` | 2 | complete | descriptive |
| `script_command_join_avenue_store.c` | `0x0216acc4`–`0x0216ad3c` | 4 | complete | descriptive |
| `event_open_lcd.c` | `0x0216ad3c`–`0x0216adcc` | 3 | complete | descriptive |

### Overlay 13

2 of 2 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `beacon_event_beacon_detail.c` | `0x0216e660`–`0x0216e7a8` | 2 | complete | descriptive |

### Overlay 14

3 of 3 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pass_power_event_pass_power.c` | `0x0216e660`–`0x0216e8d8` | 3 | complete | descriptive |

### Overlay 15

2 of 2 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `medal_box_event_medal_info_beacon.c` | `0x0216e660`–`0x0216e7a8` | 2 | complete | descriptive |

### Overlay 16

2 of 2 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `event_egg_demo.c` | `0x0216e660`–`0x0216e788` | 2 | complete | descriptive |

### Overlay 17

2 of 2 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `xtransceiver_event_comm.c` | `0x0216e660`–`0x0216e7cc` | 2 | complete | descriptive |

### Overlay 18

2 of 2 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `research_radar_event_research_radar.c` | `0x0216e660`–`0x0216e744` | 2 | complete | ROM's `event_research_radar.c`, string at `0x0216e760` |

### Overlay 20

6 of 6 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `event_pokemon_status.c` | `0x0216e660`–`0x0216e9d4` | 6 | complete | ROM's `event_poke_status.c`, string at `0x0216e9e0` |

### Overlay 21

3 of 3 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `entralink_event_festival.c` | `0x0216e660`–`0x0216e884` | 3 | complete | descriptive |

### Overlay 22

10 of 10 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `world_tournament_event_world_tournament.c` | `0x0216e660`–`0x0216e978` | 10 | complete | descriptive |

### Overlay 23

41 of 41 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokestar_event_pokestar.c` | `0x0216e660`–`0x0216f838` | 41 | complete | ROM's `event_pokewood.c`, string at `0x0216f8e0` |

### Overlay 24

5 of 5 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `funfest_mission_sparkle_place.c` | `0x0216f900`–`0x0216fb98` | 5 | complete | descriptive |

### Overlay 25

17 of 17 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `funfest_mission_people.c` | `0x0216f900`–`0x0216fffc` | 17 | complete | descriptive |

### Overlay 26

5 of 5 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `funfest_mission_hollow.c` | `0x0216f900`–`0x0216fa50` | 5 | complete | descriptive |

### Overlay 27

42 of 42 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `entralink_script_command_survey.c` | `0x02170340`–`0x02170ac4` | 31 | complete | descriptive |
| `funfest_mission_data.c` | `0x02170ac4`–`0x02170e40` | 11 | complete | ROM's `fest_mission_data.c`, string at `0x021711e0` |

### Overlay 28

155 of 155 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `union_comm.c` | `0x02170340`–`0x02170ec8` | 41 | complete | string at `0x02172f20` |
| `union_main.c` | `0x02170ec8`–`0x0217110c` | 10 | complete | string at `0x02172f6c` |
| `union_receive.c` | `0x0217110c`–`0x021719dc` | 44 | complete | descriptive |
| `union_sub_proc.c` | `0x021719dc`–`0x021723ec` | 13 | complete | descriptive |
| `union_colosseum_comm.c` | `0x021723ec`–`0x02172830` | 29 | complete | descriptive |
| `union_colosseum.c` | `0x02172830`–`0x02172c94` | 18 | complete | ROM's `colosseum.c`, string at `0x02173084` |

### Overlay 29

115 of 115 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `device_dwc_wrapper_voice_chat.c` | `0x021922c0`–`0x02192ae8` | 19 | complete | descriptive |
| `vct_adpcm.c` | `0x02192ae8`–`0x02193cb0` | 8 | complete | descriptive |
| `vct_audio.c` | `0x02193cb0`–`0x02194aa4` | 14 | complete | descriptive |
| `vct_buffer.c` | `0x02194aa4`–`0x021956d4` | 25 | complete | descriptive |
| `vct_session.c` | `0x021956d4`–`0x02196680` | 30 | complete | descriptive |
| `vct_packet_pool.c` | `0x02196680`–`0x021967c0` | 4 | complete | descriptive |
| `vct_vad.c` | `0x021967c0`–`0x02196a20` | 4 | complete | descriptive |
| `vct_dsp.c` | `0x02196a20`–`0x02196dcc` | 5 | complete | descriptive |
| `vct_mixer.c` | `0x02196dcc`–`0x02196eb4` | 1 | complete | descriptive |
| `vct.c` | `0x02196eb4`–`0x021971a8` | 5 | complete | descriptive |

### Overlay 30

169 of 169 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `device_net_device_wireless.c` | `0x021730e0`–`0x0217333c` | 39 | complete | ROM's `net_devwireless.c`, string at `0x0217576c` |
| `device_net_wh_pipe.c` | `0x0217333c`–`0x02174140` | 60 | complete | ROM's `net_whpipe.c`, string at `0x02175780` |
| `device_wireless_scan.c` | `0x02174140`–`0x02175680` | 70 | complete | ROM's `wih.c`, string at `0x021757b4` |

### Overlay 31

74 of 74 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `device_net_device_irc.c` | `0x02175800`–`0x0217591c` | 24 | complete | descriptive |
| `device_net_irc.c` | `0x0217591c`–`0x02175f30` | 24 | complete | descriptive |
| `irc_link.c` | `0x02175f30`–`0x02176384` | 19 | complete | descriptive |
| `irc_spi.c` | `0x02176384`–`0x02176628` | 7 | complete | descriptive |

### Overlay 32

5 of 5 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `net_wfc_user_info_warning.c` | `0x021998c0`–`0x02199c5c` | 5 | complete | descriptive |

### Overlay 33

238 of 238 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `entralink_entree_forest.c` | `0x02176b00`–`0x02176d88` | 5 | complete | descriptive |
| `entralink_event_funfest_mission.c` | `0x02176d88`–`0x02176ec4` | 2 | complete | descriptive |
| `entralink_entree_forest_first_warp.c` | `0x02176ec4`–`0x02176f90` | 1 | complete | descriptive |
| `entralink_script_command_funfest.c` | `0x02176f90`–`0x02177370` | 13 | complete | descriptive |
| `entralink_warp.c` | `0x02177370`–`0x02177574` | 3 | complete | descriptive |
| `event_c_gear_shutdown.c` | `0x02177574`–`0x021775e8` | 2 | complete | descriptive |
| `event_phrase_input.c` | `0x021775e8`–`0x02177998` | 6 | complete | descriptive |
| `entralink_pdw_postman.c` | `0x02177998`–`0x02178448` | 47 | complete | ROM's `pdw_postman.c`, string at `0x0217c600` |
| `script_command_field_move.c` | `0x02178448`–`0x021785c4` | 6 | complete | descriptive |
| `event_sweet_scent.c` | `0x021785c4`–`0x02178908` | 8 | complete | descriptive |
| `event_fly.c` | `0x02178908`–`0x02178ca8` | 3 | complete | descriptive |
| `event_chatot.c` | `0x02178ca8`–`0x021791c0` | 10 | complete | descriptive |
| `event_fishing.c` | `0x021791c0`–`0x02179664` | 9 | complete | descriptive |
| `event_hall_of_fame_machine.c` | `0x02179664`–`0x02179868` | 8 | complete | descriptive |
| `event_pc.c` | `0x02179868`–`0x02179b54` | 8 | complete | descriptive |
| `event_pokemon_center.c` | `0x02179b54`–`0x02179dd4` | 9 | complete | descriptive |
| `event_game_manual.c` | `0x02179dd4`–`0x02179e98` | 3 | complete | string at `0x0217c610` |
| `event_abyssal_ruins.c` | `0x02179e98`–`0x02179f04` | 1 | complete | descriptive |
| `event_dive.c` | `0x02179f04`–`0x0217a1b0` | 7 | complete | descriptive |
| `actor_animation.c` | `0x0217a1b0`–`0x0217a4a0` | 12 | complete | descriptive |
| `communication_field_trade.c` | `0x0217a4a0`–`0x0217aa1c` | 11 | complete | ROM's `fld_trade.c`, string at `0x0217c624` |
| `entralink_unity_visitor.c` | `0x0217aa1c`–`0x0217ac70` | 6 | complete | descriptive |
| `event_trial_house_work.c` | `0x0217ac70`–`0x0217b468` | 19 | complete | ROM's `trial_house.c`, string at `0x0217c630` |
| `battle_subway_script.c` | `0x0217b468`–`0x0217c094` | 32 | complete | ROM's `bsubway_scr.c`, string at `0x0217c640` |
| `battle_subway_trainers.c` | `0x0217c094`–`0x0217c340` | 7 | complete | descriptive; trainer selection and team construction |

### Overlay 34

195 of 195 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `union_actor.c` | `0x02176b00`–`0x02177444` | 23 | complete | descriptive |
| `union_oneself.c` | `0x02177444`–`0x0217aa7c` | 64 | complete | string at `0x0217c6ec` |
| `union_message.c` | `0x0217aa7c`–`0x0217b68c` | 66 | complete | ROM's `union_msg.c`, string at `0x0217c85c` |
| `union_effect.c` | `0x0217b68c`–`0x0217bc84` | 32 | complete | ROM's `union_eff.c`, string at `0x0217c8b0` |
| `union_colosseum_tool.c` | `0x0217bc84`–`0x0217becc` | 10 | complete | descriptive |

### Overlay 35

109 of 109 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `event_map_change.c` | `0x0217c940`–`0x0217ed70` | 78 | complete | ROM's `event_mapchange.c`, string at `0x0217f5c0` |
| `menu_electronic_scoreboard.c` | `0x0217ed70`–`0x0217ee5c` | 4 | complete | ROM's `el_scoreboard.c`, string at `0x0217f5e4` |
| `event_season_banner.c` | `0x0217ee5c`–`0x0217f52c` | 27 | complete | descriptive |

### Overlay 36

4339 of 4339 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `map_proc.c` | `0x0217f600`–`0x0217f73c` | 3 | complete | descriptive |
| `map.c` | `0x0217f73c`–`0x021814dc` | 125 | complete | ROM's `fieldmap.c`, string at `0x021d4b20` |
| `map_event.c` | `0x021814dc`–`0x0218304c` | 55 | complete | descriptive |
| `map_build_model.c` | `0x0218304c`–`0x02184244` | 85 | complete | ROM's `field_buildmodel.c`, string at `0x021d4b2c` |
| `map_g3d_mapper.c` | `0x02184244`–`0x021856a0` | 57 | complete | ROM's `field_g3d_mapper.c`, string at `0x021d4b4c` |
| `camera.c` | `0x021856a0`–`0x02186ed0` | 84 | complete | ROM's `field_camera.c`, string at `0x021d4b88` |
| `camera_anim.c` | `0x02186ed0`–`0x021876d0` | 34 | complete | ROM's `field_camera_anime.c`, string at `0x021d4b98` |
| `menu_message_bg.c` | `0x021876d0`–`0x0218a7f8` | 177 | complete | ROM's `field_msgbg.c`, string at `0x021d4bb0` |
| `map_chunk_wb.c` | `0x0218a7f8`–`0x0218a8f8` | 2 | complete | descriptive |
| `map_chunk_gc.c` | `0x0218a8f8`–`0x0218aa7c` | 3 | complete | descriptive |
| `map_chunk_ng.c` | `0x0218aa7c`–`0x0218ab60` | 2 | complete | descriptive |
| `map_chunk_rd.c` | `0x0218ab60`–`0x0218adac` | 2 | complete | descriptive |
| `comm_black_city_white_forest.c` | `0x0218adac`–`0x0218ae38` | 7 | complete | ROM's `field_wfbc.c`, string at `0x021d4bc0` |
| `comm_actor.c` | `0x0218ae38`–`0x0218b12c` | 12 | complete | ROM's `field_comm_actor.c`, string at `0x021d4bd0` |
| `menu_event.c` | `0x0218b12c`–`0x0218b1f8` | 2 | complete | descriptive |
| `menu_talk_message_window.c` | `0x0218b1f8`–`0x0218d0e8` | 54 | complete | ROM's `talkmsgwin.c`, string at `0x021d4c24` |
| `irc_battle_menu.c` | `0x0218d0e8`–`0x0218ed18` | 65 | complete | ROM's `ircbattlemenu.c`, string at `0x021d4d24` |
| `actor_action_command.c` | `0x0218ed18`–`0x02191228` | 247 | complete | ROM's `fldmmdl_acmd.c`, string at `0x021d4d40` |
| `actor_move_code.c` | `0x02191228`–`0x021925a4` | 98 | complete | descriptive |
| `actor_event_type.c` | `0x021925a4`–`0x02192a4c` | 17 | complete | descriptive |
| `actor_move_code_pair.c` | `0x02192a4c`–`0x02193680` | 68 | complete | descriptive |
| `actor_billboard.c` | `0x02193680`–`0x021946b4` | 58 | complete | ROM's `fldmmdl_blact.c`, string at `0x021d4d50` |
| `actor_g3d_obj.c` | `0x021946b4`–`0x02195378` | 91 | complete | ROM's `fldmmdl_g3dobj.c`, string at `0x021d4d60` |
| `actor_rail_actor.c` | `0x02195378`–`0x02195590` | 9 | complete | descriptive |
| `actor_rail.c` | `0x02195590`–`0x02196208` | 64 | complete | descriptive |
| `rail_data_handle.c` | `0x02196208`–`0x02196238` | 1 | complete | descriptive |
| `rail_loader.c` | `0x02196238`–`0x0219749c` | 57 | complete | ROM's `field_rail_loader.c`, string at `0x021d4de8` |
| `actor_g3d_obj_draw.c` | `0x0219749c`–`0x02197534` | 5 | complete | descriptive |
| `weather_fog.c` | `0x02197534`–`0x02197710` | 22 | complete | ROM's `field_fog.c`, string at `0x021d4dfc` |
| `weather_zone_fog.c` | `0x02197710`–`0x02197820` | 11 | complete | ROM's `field_zonefog.c`, string at `0x021d4e08` |
| `weather_light.c` | `0x02197820`–`0x02198198` | 31 | complete | ROM's `field_light.c`, string at `0x021d4e18` |
| `menu_subscreen.c` | `0x02198198`–`0x02198bc0` | 72 | complete | ROM's `field_subscreen.c`, string at `0x021d4e28` |
| `weather_3d_bg.c` | `0x02198bc0`–`0x02199004` | 20 | complete | ROM's `field_3dbg.c`, string at `0x021d4e3c` |
| `weather.c` | `0x02199004`–`0x021993e0` | 16 | complete | string at `0x021d4e54` |
| `weather_task.c` | `0x021993e0`–`0x0219a3b4` | 91 | complete | string at `0x021d4e60` |
| `map_control_grid.c` | `0x0219a3b4`–`0x0219a47c` | 5 | complete | ROM's `fieldmap_ctrl_grid.c`, string at `0x021d4e70` |
| `player.c` | `0x0219a47c`–`0x0219ad4c` | 68 | complete | ROM's `field_player.c`, string at `0x021d4e88` |
| `player_core.c` | `0x0219ad4c`–`0x0219b7a8` | 65 | complete | ROM's `field_player_core.c`, string at `0x021d4e98` |
| `player_grid.c` | `0x0219b7a8`–`0x0219cea0` | 99 | complete | ROM's `field_player_grid.c`, string at `0x021d4eac` |
| `player_no_grid.c` | `0x0219cea0`–`0x0219e328` | 91 | complete | ROM's `field_player_nogrid.c`, string at `0x021d4ee4` |
| `map_control_no_grid_work.c` | `0x0219e328`–`0x0219e430` | 7 | complete | ROM's `fieldmap_ctrl_nogrid_work.c`, string at `0x021d4efc` |
| `map_control_hybrid.c` | `0x0219e430`–`0x0219e9d0` | 13 | complete | ROM's `fieldmap_ctrl_hybrid.c`, string at `0x021d4f44` |
| `map_ground_anim.c` | `0x0219e9d0`–`0x0219f178` | 32 | complete | ROM's `field_ground_anime.c`, string at `0x021d4f5c` |
| `event_entrance_effect.c` | `0x0219f178`–`0x0219fa10` | 25 | complete | descriptive |
| `menu.c` | `0x0219fa10`–`0x021a0a1c` | 27 | complete | ROM's `field_menu.c`, string at `0x021d4f74` |
| `encounter_pokemon_set.c` | `0x021a0a1c`–`0x021a1640` | 27 | complete | descriptive |
| `encounter.c` | `0x021a1640`–`0x021a1fdc` | 20 | complete | ROM's `field_encount.c`, string at `0x021d4f84` |
| `effect_phenomenon.c` | `0x021a1fdc`–`0x021a29d0` | 30 | complete | ROM's `effect_encount.c`, string at `0x021d4f94` |
| `map_attribute.c` | `0x021a29d0`–`0x021a2f08` | 69 | complete | descriptive |
| `camera_scene_area.c` | `0x021a2f08`–`0x021a30f8` | 12 | complete | ROM's `fld_scenearea.c`, string at `0x021d4fa8` |
| `camera_scene_area_loader.c` | `0x021a30f8`–`0x021a3664` | 20 | complete | ROM's `fld_scenearea_loader.c`, string at `0x021d4fe0` |
| `effect.c` | `0x021a3664`–`0x021a3b34` | 38 | complete | ROM's `field_effect.c`, string at `0x021d4ff8` |
| `effect_shadow.c` | `0x021a3b34`–`0x021a3de0` | 9 | complete | ROM's `fldeff_shadow.c`, string at `0x021d5008` |
| `effect_dust.c` | `0x021a3de0`–`0x021a3fd8` | 10 | complete | ROM's `fldeff_kemuri.c`, string at `0x021d5018` |
| `effect_grass.c` | `0x021a3fd8`–`0x021a4384` | 10 | complete | ROM's `fldeff_grass.c`, string at `0x021d5050` |
| `effect_surf_pokemon.c` | `0x021a4384`–`0x021a50a4` | 27 | complete | ROM's `fldeff_namipoke.c`, string at `0x021d5060` |
| `effect_phenomenon_model.c` | `0x021a50a4`–`0x021a5604` | 22 | complete | ROM's `fldeff_encount.c`, string at `0x021d50c8` |
| `effect_rock_smash.c` | `0x021a5604`–`0x021a5828` | 10 | complete | ROM's `fldeff_iwakudaki.c`, string at `0x021d50ec` |
| `effect_fishing.c` | `0x021a5828`–`0x021a5a18` | 10 | complete | ROM's `fldeff_fishing.c`, string at `0x021d5104` |
| `effect_funfest_sparkle.c` | `0x021a5a18`–`0x021a5d2c` | 18 | complete | ROM's `fldeff_fes_kira.c`, string at `0x021d5124` |
| `event_trainer_eye.c` | `0x021a5d2c`–`0x021a6668` | 39 | complete | string at `0x021d5138` |
| `script_command_trainer.c` | `0x021a6668`–`0x021a6b80` | 18 | complete | descriptive |
| `script_command_save.c` | `0x021a6b80`–`0x021a6d14` | 3 | complete | descriptive |
| `script_command_sound.c` | `0x021a6d14`–`0x021a74ac` | 37 | complete | descriptive |
| `script_command_item.c` | `0x021a74ac`–`0x021a7724` | 10 | complete | descriptive |
| `script_command_word.c` | `0x021a7724`–`0x021a7eb8` | 36 | complete | descriptive |
| `script_command_map_change.c` | `0x021a7eb8`–`0x021a82bc` | 9 | complete | descriptive |
| `script_command_menu.c` | `0x021a82bc`–`0x021a861c` | 11 | complete | descriptive |
| `script_command_message.c` | `0x021a861c`–`0x021a98c4` | 65 | complete | descriptive |
| `script_command_field_actor.c` | `0x021a98c4`–`0x021aad44` | 50 | complete | ROM's `scrcmd_fldmmdl.c`, string at `0x021d514c` |
| `script_command_gym.c` | `0x021aad44`–`0x021ab218` | 28 | complete | descriptive |
| `script_command_fade.c` | `0x021ab218`–`0x021ab73c` | 18 | complete | descriptive |
| `script_command_build_model.c` | `0x021ab73c`–`0x021abb48` | 18 | complete | descriptive |
| `script_command_place_name.c` | `0x021abb48`–`0x021abb70` | 1 | complete | descriptive |
| `script_command_shop.c` | `0x021abb70`–`0x021adc6c` | 53 | complete | ROM's `scrcmd_shop.c`, string at `0x021d51cc` |
| `script_command_net.c` | `0x021adc6c`–`0x021add94` | 6 | complete | descriptive |
| `script_command_proc_field.c` | `0x021add94`–`0x021ae394` | 17 | complete | ROM's `scrcmd_proc_fld.c`, string at `0x021d51dc` |
| `script_command_encounter.c` | `0x021ae394`–`0x021ae6d4` | 9 | complete | ROM's `scrcmd_encount.c`, string at `0x021d51f0` |
| `script_command_camera.c` | `0x021ae6d4`–`0x021aea40` | 14 | complete | descriptive |
| `script_command_field_battle.c` | `0x021aea40`–`0x021aedf4` | 9 | complete | ROM's `scrcmd_fld_battle.c`, string at `0x021d5204` |
| `script_command_pokemon_misc.c` | `0x021aedf4`–`0x021afa2c` | 27 | complete | descriptive |
| `script_command_pokemon_field.c` | `0x021afa2c`–`0x021afcd4` | 4 | complete | ROM's `scrcmd_pokemon_fld.c`, string at `0x021d5218` |
| `script_command_misc.c` | `0x021afcd4`–`0x021b0228` | 16 | complete | descriptive |
| `rail_field_rail.c` | `0x021b0228`–`0x021b2404` | 107 | complete | ROM's `field_rail.c`, string at `0x021d5238` |
| `rail_function.c` | `0x021b2404`–`0x021b3a3c` | 30 | complete | descriptive |
| `rail_attribute.c` | `0x021b3a3c`–`0x021b3bac` | 13 | complete | ROM's `rail_attr.c`, string at `0x021d525c` |
| `map_no_grid_mapper.c` | `0x021b3bac`–`0x021b3e50` | 18 | complete | ROM's `field_nogrid_mapper.c`, string at `0x021d5268` |
| `effect_emotion_bubble.c` | `0x021b3e50`–`0x021b427c` | 15 | complete | ROM's `fldeff_gyoe.c`, string at `0x021d5280` |
| `map_function.c` | `0x021b427c`–`0x021b445c` | 9 | complete | ROM's `fieldmap_func.c`, string at `0x021d5290` |
| `union_my_easy_chat.c` | `0x021b445c`–`0x021b46b0` | 4 | complete | descriptive |
| `effect_footmark.c` | `0x021b46b0`–`0x021b496c` | 10 | complete | ROM's `fldeff_footmark.c`, string at `0x021d5324` |
| `effect_reflect.c` | `0x021b496c`–`0x021b4eb4` | 15 | complete | ROM's `fldeff_reflect.c`, string at `0x021d5338` |
| `menu_place_name.c` | `0x021b4eb4`–`0x021b5b7c` | 96 | complete | ROM's `field_place_name.c`, string at `0x021d534c` |
| `funfest_mission_field_info.c` | `0x021b5b7c`–`0x021b64b0` | 26 | complete | ROM's `field_fmission_info.c`, string at `0x021d5360` |
| `entralink_funfest_gimmick.c` | `0x021b64b0`–`0x021b6824` | 18 | complete | ROM's `fes_gimmick.c`, string at `0x021d5378` |
| `menu_place_name_letter.c` | `0x021b6824`–`0x021b733c` | 39 | complete | ROM's `place_name_letter.c`, string at `0x021d53b0` |
| `camera_entrance_camera.c` | `0x021b733c`–`0x021b7f7c` | 53 | complete | ROM's `entrance_camera.c`, string at `0x021d53c4` |
| `gimmick.c` | `0x021b7f7c`–`0x021b804c` | 4 | complete | descriptive |
| `map_expansion_obj.c` | `0x021b804c`–`0x021b86d4` | 24 | complete | ROM's `fld_exp_obj.c`, string at `0x021d53d8` |
| `effect_transition.c` | `0x021b86d4`–`0x021b9494` | 45 | complete | descriptive |
| `effect_fade.c` | `0x021b9494`–`0x021ba5d0` | 43 | complete | ROM's `field_fade.c`, string at `0x021d53e8` |
| `map_height_extra.c` | `0x021ba5d0`–`0x021ba81c` | 14 | complete | ROM's `height_ex.c`, string at `0x021d53f8` |
| `player_grid_event.c` | `0x021ba81c`–`0x021bb590` | 23 | complete | ROM's `field_player_grid_event.c`, string at `0x021d5404` |
| `effect_particle.c` | `0x021bb590`–`0x021bb67c` | 8 | complete | ROM's `fld_particle.c`, string at `0x021d5420` |
| `encounter_field_3d_cutin.c` | `0x021bb67c`–`0x021bd2ac` | 54 | complete | ROM's `fld3d_ci.c`, string at `0x021d5430` |
| `event_day_care.c` | `0x021bd2ac`–`0x021be790` | 65 | complete | ROM's `sodateya.c`, string at `0x021d54a4` |
| `effect_ripple.c` | `0x021be790`–`0x021be988` | 9 | complete | ROM's `fldeff_ripple.c`, string at `0x021d54b4` |
| `effect_splash.c` | `0x021be988`–`0x021beb70` | 9 | complete | ROM's `fldeff_splash.c`, string at `0x021d54c4` |
| `field_sound_obj.c` | `0x021beb70`–`0x021bedd8` | 9 | complete | ROM's `sound_obj.c`, string at `0x021d54d4` |
| `ui_shortcut_menu.c` | `0x021bedd8`–`0x021bf914` | 24 | complete | ROM's `shortcut_menu.c`, string at `0x021d54e0` |
| `event_name_entry.c` | `0x021bf914`–`0x021bfe88` | 8 | complete | descriptive |
| `actor_field_g3d_obj.c` | `0x021bfe88`–`0x021c05d4` | 30 | complete | ROM's `field_g3dobj.c`, string at `0x021d54f0` |
| `map_tcb_camera_zoom.c` | `0x021c05d4`–`0x021c0870` | 6 | complete | ROM's `fieldmap_tcb_camera_zoom.c`, string at `0x021d5500` |
| `field_task.c` | `0x021c0870`–`0x021c0914` | 11 | complete | string at `0x021d551c` |
| `field_task_manager.c` | `0x021c0914`–`0x021c1bc4` | 52 | complete | string at `0x021d552c` |
| `weather_flash.c` | `0x021c1bc4`–`0x021c1d88` | 18 | complete | ROM's `field_flash.c`, string at `0x021d5544` |
| `effect_skill_map_effect.c` | `0x021c1d88`–`0x021c1e30` | 9 | complete | ROM's `fieldskill_mapeff.c`, string at `0x021d5554` |
| `effect_wipe_3d_obj.c` | `0x021c1e30`–`0x021c2080` | 7 | complete | ROM's `fld_wipe_3dobj.c`, string at `0x021d5568` |
| `event_pleasure_boat.c` | `0x021c2080`–`0x021c229c` | 12 | complete | ROM's `pleasure_boat.c`, string at `0x021d557c` |
| `player_slope_slip.c` | `0x021c229c`–`0x021c24b4` | 14 | complete | descriptive |
| `player_water_current.c` | `0x021c24b4`–`0x021c2788` | 18 | complete | descriptive |
| `effect_chargestone_cave_electric.c` | `0x021c2788`–`0x021c2cbc` | 23 | complete | ROM's `fldeff_d06denki.c`, string at `0x021d558c` |
| `map_land_data_patch.c` | `0x021c2cbc`–`0x021c2ddc` | 6 | complete | ROM's `land_data_patch.c`, string at `0x021d55a0` |
| `effect_cut.c` | `0x021c2ddc`–`0x021c3180` | 13 | complete | ROM's `fldeff_iaigiri.c`, string at `0x021d55c0` |
| `party_list_party_select_list.c` | `0x021c3180`–`0x021c3c34` | 30 | complete | ROM's `party_select_list.c`, string at `0x021d55f8` |
| `weather_billboard_color.c` | `0x021c3c34`–`0x021c3d9c` | 6 | complete | ROM's `field_bbd_color.c`, string at `0x021d5620` |
| `communication_comm_entry_menu.c` | `0x021c3d9c`–`0x021c5d7c` | 75 | complete | ROM's `comm_entry_menu.c`, string at `0x021d5634` |
| `effect_encounter_effect.c` | `0x021c5d7c`–`0x021c649c` | 21 | complete | ROM's `enceff.c`, string at `0x021d5648` |
| `effect_subway_train.c` | `0x021c649c`–`0x021c66e8` | 11 | complete | ROM's `fldeff_btrain.c`, string at `0x021d5654` |
| `effect_hide.c` | `0x021c66e8`–`0x021c6934` | 11 | complete | ROM's `fldeff_hide.c`, string at `0x021d5664` |
| `effect_bubble.c` | `0x021c6934`–`0x021c6cc8` | 15 | complete | ROM's `fldeff_bubble.c`, string at `0x021d56b0` |
| `effect_save_anim.c` | `0x021c6cc8`–`0x021c7028` | 12 | complete | ROM's `field_saveanime.c`, string at `0x021d56c0` |
| `map_chunk_height.c` | `0x021c7028`–`0x021c71d4` | 1 | complete | descriptive |
| `script_command_field.c` | `0x021c71d4`–`0x021c73dc` | 7 | complete | descriptive |
| `script_command_pep_quiz.c` | `0x021c73dc`–`0x021c7498` | 1 | complete | descriptive |
| `script_command_pokemon_display.c` | `0x021c7498`–`0x021c7b38` | 17 | complete | descriptive |
| `script_command_medal.c` | `0x021c7b38`–`0x021c7fd8` | 13 | complete | descriptive |
| `effect_vblank_request.c` | `0x021c7fd8`–`0x021c81f4` | 14 | complete | ROM's `fld_vreq.c`, string at `0x021d56f0` |
| `map_palace_system.c` | `0x021c81f4`–`0x021c83e8` | 6 | complete | ROM's `field_palace_sys.c`, string at `0x021d56fc` |
| `effect_go_out_effect.c` | `0x021c83e8`–`0x021c8808` | 11 | complete | ROM's `field_goout_effect.c`, string at `0x021d5710` |
| `effect_go_out_effect_data.c` | `0x021c8808`–`0x021c8954` | 9 | complete | ROM's `field_goout_effect_data.c`, string at `0x021d5728` |
| `join_avenue_map_create.c` | `0x021c8954`–`0x021c8c34` | 6 | complete | ROM's `resort_mapcreate.c`, string at `0x021d5744` |
| `entralink_hidden_hollow_generate.c` | `0x021c8c34`–`0x021c8cd0` | 1 | complete | descriptive |
| `script_command_hidden_hollow.c` | `0x021c8cd0`–`0x021c944c` | 18 | complete | descriptive |
| `effect_leaves.c` | `0x021c944c`–`0x021c97b8` | 12 | complete | ROM's `fldeff_ochiba.c`, string at `0x021d5758` |
| `script_command_leaves.c` | `0x021c97b8`–`0x021c9eb8` | 22 | complete | ROM's `scrcmd_ochiba.c`, string at `0x021d5768` |

### Overlay 50

21 of 21 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `script_facility_script_command_battle_subway.c` | `0x021e5800`–`0x021e7008` | 21 | complete | descriptive |

### Overlay 51

6 of 6 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `script_facility_script_command_pleasure_boat.c` | `0x021e5800`–`0x021e5984` | 6 | complete | descriptive |

### Overlay 52

24 of 24 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `script_facility_script_command_pokemon_league.c` | `0x021e5800`–`0x021e5b44` | 24 | complete | descriptive |

### Overlay 53

2 of 2 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `script_facility_script_command_palpark.c` | `0x021e5800`–`0x021e58a4` | 2 | complete | ROM's `scrcmd_palpark.c`, string at `0x021e58c0` |

### Overlay 54

2 of 2 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `script_facility_script_command_abyssal_ruins.c` | `0x021e5800`–`0x021e5868` | 2 | complete | descriptive |

### Overlay 55

122 of 122 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `world_tournament_script_command_world_tournament.c` | `0x021e5800`–`0x021e5b98` | 22 | complete | descriptive |
| `world_tournament_system.c` | `0x021e5b98`–`0x021e6388` | 45 | complete | ROM's `wbt_system.c`, string at `0x021e7560` |
| `world_tournament_tool.c` | `0x021e6388`–`0x021e67f4` | 25 | complete | ROM's `wbt_tool.c`, string at `0x021e7570` |
| `world_tournament_setup.c` | `0x021e67f4`–`0x021e6b04` | 11 | complete | ROM's `wbt_setup.c`, string at `0x021e757c` |
| `world_tournament_party.c` | `0x021e6b04`–`0x021e7264` | 19 | complete | ROM's `wbt_party.c`, string at `0x021e7598` |

### Overlay 56

20 of 20 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `script_facility_script_command_world_tournament_entrance.c` | `0x021e75c0`–`0x021e7ba4` | 20 | complete | descriptive |

### Overlay 57

24 of 24 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `script_facility_script_command_world_tournament_stadium.c` | `0x021e75c0`–`0x021e7c14` | 24 | complete | descriptive |

### Overlay 59

46 of 46 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `script_facility_script_command_join_avenue.c` | `0x021e58c0`–`0x021e7c70` | 43 | complete | ROM's `scrcmd_resort.c`, string at `0x021e7de0` |
| `script_facility_script_command_medal_info.c` | `0x021e7c70`–`0x021e7db4` | 3 | complete | ROM's `scrcmd_medalinfo.c`, string at `0x021e7df0` |

### Overlay 60

76 of 76 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `script_facility_script_command_join_avenue_shop.c` | `0x021e58c0`–`0x021e8a4c` | 76 | complete | ROM's `scrcmd_resort_shop.c`, string at `0x021e8bbc` |

### Overlay 61

32 of 32 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `script_facility_script_command_black_tower.c` | `0x021e5800`–`0x021e6180` | 32 | complete | descriptive |

### Overlay 62

70 of 70 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokestar_script_command_pokestar.c` | `0x021e5800`–`0x021e614c` | 36 | complete | descriptive |
| `pokestar_system.c` | `0x021e614c`–`0x021e6680` | 25 | complete | ROM's `pokewood_system.c`, string at `0x021e6a58` |
| `pokestar_setup.c` | `0x021e6680`–`0x021e6868` | 9 | complete | ROM's `pokewood_setup.c`, string at `0x021e6a6c` |

### Overlay 63

2 of 2 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `script_facility_script_command_badge_gate.c` | `0x021e5800`–`0x021e5864` | 2 | complete | descriptive |

### Overlay 64

13 of 13 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `script_facility_script_command_plasma_frigate.c` | `0x021e5800`–`0x021e5acc` | 13 | complete | descriptive |

### Overlay 65

66 of 66 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `script_facility_script_command_pokemon_center.c` | `0x021e5800`–`0x021e6684` | 66 | complete | descriptive |

### Overlay 66

17 of 17 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `script_facility_script_command_plugin14.c` | `0x021e5800`–`0x021e5ba0` | 17 | complete | descriptive |

### Overlay 67

2 of 2 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `script_facility_script_command_plugin15.c` | `0x021e5800`–`0x021e58a4` | 2 | complete | descriptive |

### Overlay 68

9 of 9 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `script_facility_script_command_plugin16.c` | `0x021e5800`–`0x021e595c` | 9 | complete | descriptive |

### Overlay 69

36 of 36 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `union_app.c` | `0x0217c940`–`0x0217cf90` | 36 | complete | string at `0x0217cfa0` |

### Overlay 70

101 of 101 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `drawing_comm.c` | `0x0217cfc0`–`0x0217d34c` | 12 | complete | descriptive |
| `drawing.c` | `0x0217d34c`–`0x0217f84c` | 89 | complete | ROM's `oekaki.c`, string at `0x0217fd38` |

### Overlay 71

10 of 10 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `funfest_mission_sparkle.c` | `0x021e8be0`–`0x021e8f98` | 10 | complete | descriptive |

### Overlay 72

16 of 16 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `funfest_mission_gimmick.c` | `0x021e8be0`–`0x021e90b8` | 16 | complete | descriptive |

### Overlay 73

7 of 7 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `entralink_rival_select.c` | `0x021e8be0`–`0x021e8d24` | 7 | complete | descriptive |

### Overlay 74

7 of 7 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `weather_sunny.c` | `0x021e90c0`–`0x021e9220` | 7 | complete | descriptive |

### Overlay 75

37 of 37 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `weather_particles.c` | `0x021e90c0`–`0x021ea0dc` | 37 | complete | descriptive |

### Overlay 76

47 of 47 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `weather_rain.c` | `0x021e90c0`–`0x021ea674` | 47 | complete | descriptive |

### Overlay 77

10 of 10 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `weather_sandstorm.c` | `0x021e90c0`–`0x021e94c8` | 10 | complete | descriptive |

### Overlay 78

19 of 19 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `weather_tint.c` | `0x021e90c0`–`0x021e9400` | 19 | complete | descriptive |

### Overlay 79

130 of 130 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `c_gear.c` | `0x021ea860`–`0x021ed7f0` | 130 | complete | ROM's `c_gear_sw.c`, string at `0x021eda48` |

### Overlay 80

11 of 11 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `c_gear_no_c_gear.c` | `0x021ea860`–`0x021eaad4` | 11 | complete | ROM's `no_gear.c`, string at `0x021eab40` |

### Overlay 81

15 of 15 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `world_tournament_subscreen.c` | `0x021ea860`–`0x021eabac` | 15 | complete | ROM's `wbt_subscreen.c`, string at `0x021eac80` |

### Overlay 82

37 of 37 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `union_sub_display.c` | `0x021ea860`–`0x021eb9fc` | 37 | complete | ROM's `union_subdisp.c`, string at `0x021eba80` |

### Overlay 83

25 of 25 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `beacon_view_common.c` | `0x021ea860`–`0x021eae24` | 25 | complete | string at `0x021eae40` |

### Overlay 84

138 of 138 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `beacon_view_setup.c` | `0x021eae60`–`0x021ec1ac` | 34 | complete | string at `0x021eec60` |
| `beacon_view.c` | `0x021ec1ac`–`0x021ecdec` | 28 | complete | descriptive |
| `beacon_view_sub.c` | `0x021ecdec`–`0x021ee9a4` | 69 | complete | descriptive |
| `beacon_view_accessor.c` | `0x021ee9a4`–`0x021eeb24` | 7 | complete | descriptive |

### Overlay 85

113 of 113 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `funfest_mission_view.c` | `0x021eae60`–`0x021ec5cc` | 61 | complete | descriptive |
| `funfest_mission_view_setup.c` | `0x021ec5cc`–`0x021ed688` | 34 | complete | ROM's `fmission_view_setup.c`, string at `0x021eda40` |
| `funfest_mission_log_accessor_view.c` | `0x021ed688`–`0x021ed950` | 18 | complete | ROM's `fmission_log_accessor_fv.c`, string at `0x021eda58` |

### Overlay 86

22 of 22 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `dowsing.c` | `0x021ea860`–`0x021eb6ac` | 22 | complete | string at `0x021eb760` |

### Overlay 87

20 of 20 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `report.c` | `0x021ea860`–`0x021eb4c8` | 20 | complete | string at `0x021eb580` |

### Overlay 88

21 of 21 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `c_gear_power_on_off.c` | `0x021ea860`–`0x021eaf94` | 21 | complete | ROM's `c_gear_power_onoff.c`, string at `0x021eb038` |

### Overlay 89

7 of 7 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_pleasure_boat_rooms.c` | `0x021eec80`–`0x021ef054` | 7 | complete | descriptive |

### Overlay 90

3 of 3 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_state.c` | `0x021eec80`–`0x021eece8` | 3 | complete | descriptive |

### Overlay 91

21 of 21 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_gym_insect.c` | `0x021eec80`–`0x021ef7c8` | 21 | complete | ROM's `gym_insect.c`, string at `0x021ef9c0` |

### Overlay 92

77 of 77 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_gym_nimbasa.c` | `0x021eec80`–`0x021eff74` | 77 | complete | ROM's `gym_elec.c`, string at `0x021f0440` |

### Overlay 93

3 of 3 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_gym_nacrene.c` | `0x021eec80`–`0x021eecc4` | 3 | complete | descriptive |

### Overlay 94

34 of 34 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_gym_mistralton.c` | `0x021eec80`–`0x021f0234` | 34 | complete | descriptive |

### Overlay 95

3 of 3 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_gym_striaton.c` | `0x021eec80`–`0x021eecbc` | 3 | complete | descriptive |

### Overlay 96

30 of 30 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_gym_driftveil.c` | `0x021eec80`–`0x021efc70` | 30 | complete | descriptive |

### Overlay 97

8 of 8 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_gym_driftveil_lift.c` | `0x021eec80`–`0x021ef110` | 8 | complete | descriptive |

### Overlay 98

11 of 11 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_gym_icirrus.c` | `0x021eec80`–`0x021ef0f8` | 11 | complete | descriptive |

### Overlay 99

35 of 35 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_gym_opelucid.c` | `0x021eec80`–`0x021efbac` | 35 | complete | descriptive |

### Overlay 100

11 of 11 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_gym_virbank.c` | `0x021eec80`–`0x021ef08c` | 11 | complete | descriptive |

### Overlay 101

43 of 43 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_gym_humilau.c` | `0x021eec80`–`0x021f042c` | 43 | complete | descriptive |

### Overlay 102

27 of 27 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_roller_coaster.c` | `0x021eec80`–`0x021f0194` | 27 | complete | descriptive |

### Overlay 103

17 of 17 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_badge_gate.c` | `0x021eec80`–`0x021ef794` | 17 | complete | descriptive |

### Overlay 104

67 of 67 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_gate.c` | `0x021eec80`–`0x021efbd8` | 48 | complete | ROM's `field_gimmick_gate.c`, string at `0x021f078c` |
| `gimmick_obj_electronic_board.c` | `0x021efbd8`–`0x021f039c` | 19 | complete | ROM's `gimmick_obj_elboard.c`, string at `0x021f07a4` |

### Overlay 105

6 of 6 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_league_statue.c` | `0x021eec80`–`0x021eee2c` | 6 | complete | descriptive |

### Overlay 106

12 of 12 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_league_lift.c` | `0x021eec80`–`0x021eee58` | 12 | complete | descriptive |

### Overlay 107

23 of 23 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_chargestone_cave.c` | `0x021eec80`–`0x021ef358` | 23 | complete | ROM's `field_gimmick_d06.c`, string at `0x021ef660` |

### Overlay 108

12 of 12 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_battle_subway.c` | `0x021eec80`–`0x021eef8c` | 12 | complete | ROM's `field_gimmick_bsubway.c`, string at `0x021ef080` |

### Overlay 109

17 of 17 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_skyarrow_bridge.c` | `0x021eec80`–`0x021ef27c` | 17 | complete | descriptive |

### Overlay 110

9 of 9 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_tubeline_bridge.c` | `0x021eec80`–`0x021eef0c` | 9 | complete | descriptive |

### Overlay 111

11 of 11 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_marine_tube.c` | `0x021eec80`–`0x021ef11c` | 11 | complete | descriptive |

### Overlay 112

11 of 11 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_aspertia_city.c` | `0x021eec80`–`0x021eef58` | 11 | complete | descriptive |

### Overlay 113

10 of 10 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_humilau.c` | `0x021eec80`–`0x021eefd8` | 10 | complete | descriptive |

### Overlay 114

9 of 9 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_underground_ruins.c` | `0x021eec80`–`0x021eeef4` | 9 | complete | descriptive |

### Overlay 115

10 of 10 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_league_center.c` | `0x021eec80`–`0x021eeed0` | 10 | complete | descriptive |

### Overlay 116

14 of 14 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_giant_chasm_6.c` | `0x021eec80`–`0x021ef1bc` | 14 | complete | descriptive |

### Overlay 117

55 of 55 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_plasma_frigate.c` | `0x021eec80`–`0x021efd00` | 55 | complete | descriptive |

### Overlay 118

6 of 6 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_plasma_frigate_deck.c` | `0x021eec80`–`0x021eed98` | 6 | complete | descriptive |

### Overlay 119

18 of 18 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_plasma_frigate_lights.c` | `0x021eec80`–`0x021ef058` | 18 | complete | descriptive |

### Overlay 120

28 of 28 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_league_champion.c` | `0x021eec80`–`0x021ef36c` | 28 | complete | descriptive |

### Overlay 121

35 of 35 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_castelia_rush.c` | `0x021eef80`–`0x021efb80` | 35 | complete | descriptive |

### Overlay 122

48 of 48 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_league_shauntal.c` | `0x021eec80`–`0x021ef8e0` | 48 | complete | descriptive |

### Overlay 123

18 of 18 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_league_grimsley.c` | `0x021eec80`–`0x021ef154` | 18 | complete | descriptive |

### Overlay 124

28 of 28 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_league_marshal.c` | `0x021eec80`–`0x021ef464` | 28 | complete | descriptive |

### Overlay 125

32 of 32 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_league_caitlin.c` | `0x021eec80`–`0x021ef234` | 32 | complete | descriptive |

### Overlay 126

4 of 4 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_underwater_effect.c` | `0x021eec80`–`0x021eee3c` | 4 | complete | descriptive |

### Overlay 127

137 of 137 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_infinity_dungeon_gimmick.c` | `0x021eec80`–`0x021efaf0` | 40 | complete | ROM's `infinity_dungeon_gimmick.c`, string at `0x021f4e20` |
| `gimmick_infinity_dungeon.c` | `0x021efaf0`–`0x021f0a64` | 34 | complete | ROM's `infinity_dungeon.c`, string at `0x021f4f04` |
| `gimmick_infinity_dungeon_rooms.c` | `0x021f0a64`–`0x021f1684` | 38 | complete | descriptive |
| `gimmick_infinity_dungeon_creator.c` | `0x021f1684`–`0x021f1c80` | 6 | complete | ROM's `infinity_dungeon_creator.c`, string at `0x021f4f18` |
| `gimmick_infinity_dungeon_retire.c` | `0x021f1c80`–`0x021f2128` | 19 | complete | ROM's `inf_dungeon_retire.c`, string at `0x021f4f60` |

### Overlay 128

6 of 6 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_passing_vehicles.c` | `0x021eec80`–`0x021eefe8` | 6 | complete | descriptive |

### Overlay 129

40 of 40 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_special_pokemon_gimmick.c` | `0x021eec80`–`0x021ef834` | 31 | complete | ROM's `sp_poke_gimmick.c`, string at `0x021f0120` |
| `gimmick_special_pokemon_event.c` | `0x021ef834`–`0x021efccc` | 9 | complete | descriptive |

### Overlay 130

20 of 20 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_funfest_levels.c` | `0x021eec80`–`0x021ef180` | 20 | complete | descriptive |

### Overlay 131

4 of 4 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_rail_slip_down.c` | `0x021eec80`–`0x021ef334` | 4 | complete | ROM's `rail_slipdown.c`, string at `0x021ef340` |

### Overlay 132

12 of 12 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_dragonspiral_tower_9.c` | `0x021eec80`–`0x021ef1c4` | 12 | complete | descriptive |

### Overlay 133

6 of 6 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_nuvema.c` | `0x021eec80`–`0x021eeeb0` | 6 | complete | descriptive |

### Overlay 134

67 of 67 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `world_tournament_stadium_gimmick.c` | `0x021eec80`–`0x021efc60` | 35 | complete | descriptive |
| `world_tournament_battle.c` | `0x021efc60`–`0x021f0994` | 32 | complete | ROM's `wbt_battle.c`, string at `0x021f0edc` |

### Overlay 135

39 of 39 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `world_tournament_make_match.c` | `0x021eec80`–`0x021efbf4` | 39 | complete | ROM's `wbt_makematch.c`, string at `0x021efc20` |

### Overlay 136

13 of 13 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_pokestar_poster.c` | `0x021eec80`–`0x021eef5c` | 13 | complete | descriptive |

### Overlay 137

261 of 261 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `join_avenue_field.c` | `0x021eec80`–`0x021f0e98` | 113 | complete | ROM's `resort_field.c`, string at `0x021f58a0` |
| `join_avenue_people.c` | `0x021f0e98`–`0x021f1710` | 46 | complete | ROM's `resort_people.c`, string at `0x021f58b0` |
| `join_avenue_data_manager.c` | `0x021f1710`–`0x021f1c24` | 30 | complete | ROM's `resort_data_manager.c`, string at `0x021f58c0` |
| `join_avenue_npc.c` | `0x021f1c24`–`0x021f1f1c` | 11 | complete | ROM's `resort_npc.c`, string at `0x021f58d8` |
| `join_avenue_system.c` | `0x021f1f1c`–`0x021f52ac` | 61 | complete | ROM's `resort_sys.c`, string at `0x021f58e8` |

### Overlay 139

120 of 120 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `ui_scene.c` | `0x021998c0`–`0x02199aa0` | 9 | complete | string at `0x0219ce20` |
| `ui_touch_bar.c` | `0x02199aa0`–`0x0219a2a4` | 41 | complete | ROM's `touchbar.c`, string at `0x0219ce2c` |
| `ui_print_message.c` | `0x0219a2a4`–`0x0219a438` | 3 | complete | descriptive |
| `ui_message_search.c` | `0x0219a438`–`0x0219a584` | 4 | complete | ROM's `msgsearch.c`, string at `0x0219ce38` |
| `ui_yes_no_menu.c` | `0x0219a584`–`0x0219af1c` | 8 | complete | ROM's `yesno_menu.c`, string at `0x0219ce44` |
| `ui_frame_list.c` | `0x0219af1c`–`0x0219cd18` | 55 | complete | ROM's `frame_list.c`, string at `0x0219ce54` |

### Overlay 140

89 of 89 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `config_panel.c` | `0x0219ce80`–`0x0219ee3c` | 89 | complete | descriptive |

### Overlay 141

42 of 42 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_subway_records.c` | `0x0219ce80`–`0x0219de68` | 42 | complete | descriptive |

### Overlay 142

196 of 196 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `bag_item_menu.c` | `0x021998c0`–`0x0219d4c0` | 125 | complete | ROM's `itemmenu.c`, string at `0x021a1640` |
| `bag_item_menu_display.c` | `0x0219d4c0`–`0x021a03d4` | 58 | complete | descriptive |
| `bag_item.c` | `0x021a03d4`–`0x021a08e0` | 13 | complete | string at `0x021a1694` |

### Overlay 143

247 of 247 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `monolith_main.c` | `0x021998c0`–`0x0219a170` | 21 | complete | descriptive |
| `monolith_tool.c` | `0x0219a170`–`0x0219aa70` | 35 | complete | string at `0x021a043c` |
| `monolith_top.c` | `0x0219aa70`–`0x0219afac` | 17 | complete | descriptive |
| `monolith_record.c` | `0x0219afac`–`0x0219b6d4` | 13 | complete | descriptive |
| `monolith_status.c` | `0x0219b6d4`–`0x0219bb80` | 9 | complete | descriptive |
| `monolith_power_select.c` | `0x0219bb80`–`0x0219d360` | 53 | complete | descriptive |
| `monolith_power_info.c` | `0x0219d360`–`0x0219d8f8` | 12 | complete | descriptive |
| `monolith_mission_select.c` | `0x0219d8f8`–`0x0219f64c` | 69 | complete | descriptive |
| `monolith_mission_info.c` | `0x0219f64c`–`0x0219fe70` | 18 | complete | descriptive |

### Overlay 144

107 of 107 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `town_map.c` | `0x0219ce80`–`0x0219f2dc` | 84 | complete | ROM's `townmap.c`, string at `0x0219f940` |
| `town_map_graphic.c` | `0x0219f2dc`–`0x0219f718` | 19 | complete | ROM's `townmap_grh.c`, string at `0x0219f94c` |
| `town_map_data.c` | `0x0219f718`–`0x0219f76c` | 4 | complete | descriptive |

### Overlay 145

83 of 83 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `medal_box.c` | `0x0219ce80`–`0x021a0610` | 74 | complete | descriptive |
| `medal_box_data_system.c` | `0x021a0610`–`0x021a0cc0` | 9 | complete | ROM's `medalbox_data_sys.c`, string at `0x021a13e8` |

### Overlay 146

30 of 30 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `encounter_event_encounter_cutin.c` | `0x021f59e0`–`0x021f5c50` | 30 | complete | descriptive |

### Overlay 147

1 of 1 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `encounter_battle_cutin_database.c` | `0x021f5c60`–`0x021f5c70` | 1 | complete | descriptive |

### Overlay 148

8 of 8 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `encounter_effect_capture.c` | `0x021f59e0`–`0x021f5d78` | 8 | complete | descriptive |

### Overlay 149

9 of 9 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `encounter_effect_model.c` | `0x021f59e0`–`0x021f5c78` | 9 | complete | descriptive |

### Overlay 150

5 of 5 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `encounter_effect_grid.c` | `0x021f5da0`–`0x021f61d8` | 5 | complete | descriptive |

### Overlay 151

8 of 8 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `encounter_effect_ripple.c` | `0x021f5da0`–`0x021f6330` | 8 | complete | descriptive |

### Overlay 152

4 of 4 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `encounter_effect_cells.c` | `0x021f6200`–`0x021f62f0` | 4 | complete | descriptive |

### Overlay 153

4 of 4 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `encounter_effect_columns.c` | `0x021f6200`–`0x021f62e4` | 4 | complete | descriptive |

### Overlay 154

9 of 9 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `encounter_effect_spread.c` | `0x021f6200`–`0x021f6480` | 9 | complete | descriptive |

### Overlay 155

17 of 17 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gimmick_face_up.c` | `0x021f59e0`–`0x021f6050` | 17 | complete | ROM's `fld_faceup.c`, string at `0x021f60a0` |

### Overlay 156

11 of 11 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pass_power.c` | `0x021f59e0`–`0x021f5e7c` | 11 | complete | descriptive |

### Overlay 157

20 of 20 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `entralink_event_funfest.c` | `0x021f59e0`–`0x021f6268` | 20 | complete | descriptive |

### Overlay 162

148 of 148 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `title.c` | `0x0219ce80`–`0x0219d914` | 24 | complete | descriptive |
| `title_start_menu.c` | `0x0219d914`–`0x021a000c` | 62 | complete | ROM's `startmenu.c`, string at `0x021a1ae0` |
| `title_game_start.c` | `0x021a000c`–`0x021a0a1c` | 22 | complete | descriptive |
| `title_boot_screens.c` | `0x021a0a1c`–`0x021a0d28` | 3 | complete | descriptive |
| `title_delete_save.c` | `0x021a0d28`–`0x021a12c0` | 27 | complete | descriptive |
| `title_background_save.c` | `0x021a12c0`–`0x021a1468` | 10 | complete | ROM's `save_control_intr.c`, string at `0x021a1aec` |

### Overlay 164

7 of 7 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `net_sync.c` | `0x021998c0`–`0x021999e8` | 7 | complete | descriptive |

### Overlay 165

267 of 267 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `party_list.c` | `0x02199a00`–`0x02199b88` | 4 | complete | descriptive |
| `party_list_system.c` | `0x02199b88`–`0x0219e678` | 89 | complete | descriptive |
| `party_list_plate.c` | `0x0219e678`–`0x0219f5ec` | 32 | complete | ROM's `plist_plate.c`, string at `0x021a4cec` |
| `party_list_message.c` | `0x0219f5ec`–`0x0219fae8` | 23 | complete | ROM's `plist_message.c`, string at `0x021a4cfc` |
| `party_list_menu.c` | `0x0219fae8`–`0x0219fef0` | 14 | complete | ROM's `plist_menu.c`, string at `0x021a4d0c` |
| `party_list_item.c` | `0x0219fef0`–`0x021a0d38` | 21 | complete | descriptive |
| `party_list_battle.c` | `0x021a0d38`–`0x021a1944` | 18 | complete | ROM's `plist_battle.c`, string at `0x021a4d1c` |
| `party_list_demo.c` | `0x021a1944`–`0x021a23e8` | 21 | complete | ROM's `plist_demo.c`, string at `0x021a4d2c` |
| `party_list_status_recover.c` | `0x021a23e8`–`0x021a30f8` | 7 | complete | descriptive |
| `dsprot_run.c` | `0x021a30f8`–`0x021a33fc` | 6 | complete | descriptive |
| `dsprot_stub_check.c` | `0x021a33fc`–`0x021a37b0` | 5 | complete | descriptive |
| `dsprot_decrypt.c` | `0x021a37b0`–`0x021a3ab0` | 5 | complete | descriptive |
| `dsprot_detect.c` | `0x021a3ab0`–`0x021a4484` | 14 | complete | descriptive |
| `dsprot_cipher.c` | `0x021a4484`–`0x021a49dc` | 8 | complete | descriptive |

### Overlay 166

10 of 10 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_event_battle_return.c` | `0x0219ce80`–`0x0219d650` | 10 | complete | ROM's `event_battle_return.c`, string at `0x0219d6c0` |

### Overlay 167

4223 of 4223 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_main.c` | `0x021998c0`–`0x0219e3cc` | 231 | complete | ROM's `btl_main.c`, string at `0x021dae80` |
| `battle_server.c` | `0x0219e3cc`–`0x0219f390` | 55 | complete | ROM's `btl_server.c`, string at `0x021dae8c` |
| `battle_server_flow.c` | `0x0219f390`–`0x021ae32c` | 997 | complete | ROM's `btl_server_flow.c`, string at `0x021dae9c` |
| `battle_server_flow_sub.c` | `0x021ae32c`–`0x021b083c` | 151 | complete | descriptive |
| `battle_handler_work.c` | `0x021b083c`–`0x021b0a1c` | 11 | complete | descriptive |
| `battle_server_command.c` | `0x021b0a1c`–`0x021b1674` | 19 | complete | descriptive |
| `battle_client.c` | `0x021b1674`–`0x021b9950` | 311 | complete | ROM's `btl_client.c`, string at `0x021daf60` |
| `battle_net.c` | `0x021b9950`–`0x021ba584` | 63 | complete | ROM's `btl_net.c`, string at `0x021daf70` |
| `battle_pokemon_param.c` | `0x021ba584`–`0x021bc6bc` | 154 | complete | ROM's `btl_pokeparam.c`, string at `0x021daf7c` |
| `battle_event.c` | `0x021bc6bc`–`0x021bd054` | 46 | complete | descriptive |
| `battle_calculation.c` | `0x021bd054`–`0x021bdaf8` | 58 | complete | ROM's `btl_calc.c`, string at `0x021daf94` |
| `battle_action.c` | `0x021bdaf8`–`0x021bdcac` | 17 | complete | descriptive |
| `handler_ability_handlers.c` | `0x021bdcac`–`0x021c26ec` | 442 | complete | descriptive |
| `handler_item_handlers.c` | `0x021c26ec`–`0x021c5b04` | 431 | complete | descriptive |
| `handler_move_handlers.c` | `0x021c5b04`–`0x021cde38` | 620 | complete | descriptive |
| `handler_common.c` | `0x021cde38`–`0x021ce10c` | 16 | complete | descriptive |
| `battle_overlay.c` | `0x021ce10c`–`0x021ce158` | 2 | complete | descriptive |
| `battle_condition.c` | `0x021ce158`–`0x021ce520` | 20 | complete | descriptive |
| `handler_pokemon_type_pair.c` | `0x021ce520`–`0x021ce604` | 8 | complete | descriptive |
| `view_core.c` | `0x021ce604`–`0x021d0c24` | 295 | complete | ROM's `btlv_core.c`, string at `0x021dafa0` |
| `view_upper_screen.c` | `0x021d0c24`–`0x021d45b0` | 124 | complete | ROM's `btlv_scu.c`, string at `0x021dafac` |
| `battle_record.c` | `0x021d45b0`–`0x021d4a1c` | 18 | complete | ROM's `btl_rec.c`, string at `0x021dafb8` |
| `battle_adapter.c` | `0x021d4a1c`–`0x021d4c64` | 17 | complete | ROM's `btl_adapter.c`, string at `0x021dafc4` |
| `battle_string.c` | `0x021d4c64`–`0x021d5968` | 33 | complete | descriptive |
| `battle_field.c` | `0x021d5968`–`0x021d5e1c` | 36 | complete | ROM's `btl_field.c`, string at `0x021dafd4` |
| `battle_pokestar_cutin.c` | `0x021d5e1c`–`0x021d6c24` | 48 | complete | ROM's `pokewood_cutin.c`, string at `0x021dafe0` |

### Overlay 168

632 of 632 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `view_stage.c` | `0x021dda60`–`0x021de0f0` | 11 | complete | ROM's `btlv_stage.c`, string at `0x021f3f20` |
| `view_field.c` | `0x021de0f0`–`0x021de6b4` | 11 | complete | ROM's `btlv_field.c`, string at `0x021f3f30` |
| `view_camera.c` | `0x021de6b4`–`0x021dec68` | 13 | complete | ROM's `btlv_camera.c`, string at `0x021f3f40` |
| `move_effect_battle_view_effect.c` | `0x021dec68`–`0x021e0de4` | 119 | complete | ROM's `btlv_effect.c`, string at `0x021f3f9c` |
| `move_effect_battle_view_effect_vm.c` | `0x021e0de4`–`0x021e67b8` | 138 | complete | ROM's `btlv_effvm.c`, string at `0x021f4174` |
| `view_multi_cell_sprite.c` | `0x021e67b8`–`0x021e982c` | 95 | complete | ROM's `btlv_mcss.c`, string at `0x021f4188` |
| `view_cell_actor.c` | `0x021e982c`–`0x021ea2a8` | 23 | complete | ROM's `btlv_clact.c`, string at `0x021f4194` |
| `view_input.c` | `0x021ea2a8`–`0x021ef794` | 127 | complete | ROM's `btlv_input.c`, string at `0x021f41c8` |
| `view_gauge.c` | `0x021ef794`–`0x021f1c84` | 58 | complete | ROM's `btlv_gauge.c`, string at `0x021f41d8` |
| `view_ball_gauge.c` | `0x021f1c84`–`0x021f2174` | 7 | complete | ROM's `btlv_b_gauge.c`, string at `0x021f41e8` |
| `view_timer.c` | `0x021f2174`–`0x021f26b8` | 8 | complete | ROM's `btlv_timer.c`, string at `0x021f41f8` |
| `view_bg.c` | `0x021f26b8`–`0x021f2cdc` | 15 | complete | ROM's `btlv_bg.c`, string at `0x021f4208` |
| `view_finger_cursor.c` | `0x021f2cdc`–`0x021f2f54` | 7 | complete | ROM's `btlv_finger_cursor.c`, string at `0x021f4214` |

### Overlay 169

1298 of 1298 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `handler_field_handlers.c` | `0x06898020`–`0x068981f0` | 36 | complete | descriptive |
| `handler_position_handlers.c` | `0x068981f0`–`0x06898bfc` | 175 | complete | descriptive |
| `handler_side_handlers.c` | `0x06898bfc`–`0x06899af0` | 261 | complete | descriptive |
| `view_lower_screen.c` | `0x06899af0`–`0x0689b938` | 428 | complete | ROM's `btlv_scd.c`, string at `0x0689e938` |
| `handler_condition_effects.c` | `0x0689b938`–`0x0689ca10` | 263 | complete | descriptive |
| `battle_tables.c` | `0x0689ca10`–`0x0689cc20` | 27 | complete | descriptive |
| `select_pokemon_select.c` | `0x0689cc20`–`0x0689ccc4` | 10 | complete | descriptive |
| `record_battle_pokemon_set.c` | `0x0689ccc4`–`0x0689d178` | 38 | complete | descriptive |
| `record_move_record.c` | `0x0689d178`–`0x0689d284` | 7 | complete | descriptive |
| `record_faint_record.c` | `0x0689d284`–`0x0689d384` | 9 | complete | descriptive |
| `select_position_pokemon.c` | `0x0689d384`–`0x0689d790` | 44 | complete | descriptive |

### Overlay 170

161 of 161 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `ai_trainer_ai.c` | `0x0217f600`–`0x02181c74` | 161 | complete | ROM's `tr_ai.c`, string at `0x02181ea0` |

### Overlay 171

40 of 40 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `select_vs_multi_list.c` | `0x021dda60`–`0x021deaec` | 40 | complete | ROM's `vs_multi_list.c`, string at `0x021dedc0` |

### Overlay 172

39 of 39 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `entree_forest_capture_capture.c` | `0x021998c0`–`0x021999a8` | 12 | complete | ROM's `pdc.c`, string at `0x0219a620` |
| `entree_forest_capture_main.c` | `0x021999a8`–`0x02199f94` | 11 | complete | ROM's `pdc_main.c`, string at `0x0219a628` |
| `entree_forest_capture_message.c` | `0x02199f94`–`0x0219a53c` | 16 | complete | ROM's `pdc_msg.c`, string at `0x0219a634` |

### Overlay 173

442 of 442 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_match_p2p_match_room.c` | `0x0219ce80`–`0x0219e0ac` | 88 | complete | descriptive |
| `battle_match_p2p_match_net.c` | `0x0219e0ac`–`0x0219e0f0` | 7 | complete | descriptive |
| `battle_match_p2p_match_room_map.c` | `0x0219e0f0`–`0x0219e108` | 2 | complete | descriptive |
| `battle_match_p2p_match.c` | `0x0219e108`–`0x021a61c0` | 332 | complete | descriptive |
| `battle_match_status.c` | `0x021a61c0`–`0x021a6268` | 13 | complete | descriptive |

### Overlay 174

86 of 86 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `irc_battle_match.c` | `0x0219ce80`–`0x0219f0b4` | 86 | complete | ROM's `ircbattlematch.c`, string at `0x0219f30c` |

### Overlay 175

90 of 90 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `irc_compatible_irc_system.c` | `0x021998c0`–`0x0219a0f8` | 48 | complete | ROM's `compatible_irc_sys.c`, string at `0x0219ace4` |
| `irc_compatible.c` | `0x0219a0f8`–`0x0219a89c` | 28 | complete | string at `0x0219acfc` |
| `irc_app_bar.c` | `0x0219a89c`–`0x0219abc4` | 14 | complete | ROM's `irc_appbar.c`, string at `0x0219ad10` |

### Overlay 176

60 of 60 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `irc_compatibility_menu.c` | `0x0219ad20`–`0x0219c278` | 60 | complete | descriptive |

### Overlay 177

79 of 79 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `irc_sync_check.c` | `0x0219ad20`–`0x0219c9d8` | 79 | complete | descriptive |

### Overlay 178

73 of 73 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `irc_rhythm_check.c` | `0x0219ad20`–`0x0219c6e4` | 73 | complete | descriptive |

### Overlay 179

53 of 53 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `irc_compatibility_result.c` | `0x0219ad20`–`0x0219c144` | 53 | complete | descriptive |

### Overlay 180

70 of 70 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `irc_ranking.c` | `0x0219ad20`–`0x0219cc4c` | 70 | complete | string at `0x0219ce40` |

### Overlay 181

220 of 220 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `multiboot_parent_system.c` | `0x0219ce80`–`0x0219eec8` | 28 | complete | ROM's `mb_parent_sys.c`, string at `0x021a4354` |
| `multiboot_parent.c` | `0x0219eec8`–`0x0219f580` | 16 | complete | ROM's `mbp.c`, string at `0x021a4650` |
| `multiboot_parent_multiboot_comm_system.c` | `0x0219f580`–`0x0219fc0c` | 47 | complete | ROM's `mb_comm_sys.c`, string at `0x021a46a8` |
| `multiboot_parent_multiboot_util_message.c` | `0x0219fc0c`–`0x021a039c` | 26 | complete | ROM's `mb_util_msg.c`, string at `0x021a46b8` |
| `multiboot_parent_data_convert_system.c` | `0x021a039c`–`0x021a092c` | 15 | complete | ROM's `mb_parent_dataconv_sys.c`, string at `0x021a46c8` |
| `mb_comm.c` | `0x021a092c`–`0x021a1698` | 18 | complete | descriptive |
| `mb_segment.c` | `0x021a1698`–`0x021a2018` | 10 | complete | descriptive |
| `mb_common.c` | `0x021a2018`–`0x021a2070` | 2 | complete | descriptive |
| `mb_gameinfo.c` | `0x021a2070`–`0x021a2654` | 14 | complete | descriptive |
| `mb_wm.c` | `0x021a2654`–`0x021a3b28` | 27 | complete | descriptive |
| `mb_cache.c` | `0x021a3b28`–`0x021a3bd4` | 3 | complete | descriptive |
| `mb_task.c` | `0x021a3bd4`–`0x021a3e44` | 7 | complete | descriptive |
| `mb_frame.c` | `0x021a3e44`–`0x021a4040` | 7 | complete | descriptive |

### Overlay 182

1113 of 1113 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `device_dwc_wrapper_util.c` | `0x021a4920`–`0x021a49d0` | 5 | complete | ROM's `dwc_raputil.c`, string at `0x021c05c0` |
| `aoss.c` | `0x021a49d0`–`0x021a6c1c` | 71 | complete | descriptive |
| `aosslink.c` | `0x021a6c1c`–`0x021a71fc` | 12 | complete | descriptive |
| `apc.c` | `0x021a71fc`–`0x021a7858` | 9 | complete | descriptive |
| `atermset.c` | `0x021a7858`–`0x021ab040` | 66 | complete | descriptive |
| `anime.c` | `0x021ab040`–`0x021ab17c` | 3 | complete | descriptive |
| `button.c` | `0x021ab17c`–`0x021ab588` | 15 | complete | descriptive |
| `comment.c` | `0x021ab588`–`0x021ab63c` | 3 | complete | descriptive |
| `common.c` | `0x021ab63c`–`0x021ab7c8` | 7 | complete | descriptive |
| `focus.c` | `0x021ab7c8`–`0x021ab90c` | 5 | complete | descriptive |
| `headline.c` | `0x021ab90c`–`0x021ab9fc` | 6 | complete | descriptive |
| `icon.c` | `0x021ab9fc`–`0x021abb10` | 3 | complete | descriptive |
| `keyboard.c` | `0x021abb10`–`0x021acd80` | 30 | complete | descriptive |
| `keyboard10.c` | `0x021acd80`–`0x021ada94` | 28 | complete | descriptive |
| `libaoss.c` | `0x021ada94`–`0x021adbc0` | 5 | complete | descriptive |
| `main.c` | `0x021adbc0`–`0x021ae084` | 15 | complete | descriptive |
| `message.c` | `0x021ae084`–`0x021ae134` | 6 | complete | descriptive |
| `move.c` | `0x021ae134`–`0x021ae3d8` | 8 | complete | descriptive |
| `rakuraku.c` | `0x021ae3d8`–`0x021ae4f4` | 7 | complete | descriptive |
| `sceneend.c` | `0x021ae4f4`–`0x021ae574` | 2 | complete | descriptive |
| `sceneinit.c` | `0x021ae574`–`0x021ae748` | 3 | complete | descriptive |
| `scenemenu.c` | `0x021ae748`–`0x021aeafc` | 14 | complete | descriptive |
| `sceneopterase.c` | `0x021aeafc`–`0x021aedb0` | 14 | complete | descriptive |
| `sceneopterase1.c` | `0x021aedb0`–`0x021aef34` | 12 | complete | descriptive |
| `sceneoptinfo.c` | `0x021aef34`–`0x021af25c` | 13 | complete | descriptive |
| `sceneoptmenu.c` | `0x021af25c`–`0x021af714` | 14 | complete | descriptive |
| `sceneoptmovcomm.c` | `0x021af714`–`0x021af8bc` | 10 | complete | descriptive |
| `sceneoptmovcomplete.c` | `0x021af8bc`–`0x021afa28` | 12 | complete | descriptive |
| `sceneoptmovconfirm.c` | `0x021afa28`–`0x021afba4` | 12 | complete | descriptive |
| `sceneoptmovconfirm1.c` | `0x021afba4`–`0x021afdec` | 12 | complete | descriptive |
| `sceneoptmovdisconnect.c` | `0x021afdec`–`0x021aff3c` | 9 | complete | descriptive |
| `sceneoptmovfailure.c` | `0x021aff3c`–`0x021b0198` | 12 | complete | descriptive |
| `sceneoptmovuser.c` | `0x021b0198`–`0x021b0420` | 12 | complete | descriptive |
| `sceneoptmovwait.c` | `0x021b0420`–`0x021b06d8` | 14 | complete | descriptive |
| `scenesetaossbutton.c` | `0x021b06d8`–`0x021b0ad0` | 18 | complete | descriptive |
| `scenesetaosscomplete.c` | `0x021b0ad0`–`0x021b0c28` | 9 | complete | descriptive |
| `scenesetaplist.c` | `0x021b0c28`–`0x021b19f4` | 28 | complete | descriptive |
| `scenesetedit32.c` | `0x021b19f4`–`0x021b2120` | 19 | complete | descriptive |
| `sceneseteditaddress.c` | `0x021b2120`–`0x021b293c` | 21 | complete | descriptive |
| `sceneseterror.c` | `0x021b293c`–`0x021b2d48` | 14 | complete | descriptive |
| `scenesetlist.c` | `0x021b2d48`–`0x021b4404` | 40 | complete | descriptive |
| `scenesetlistsave.c` | `0x021b4404`–`0x021b4588` | 9 | complete | descriptive |
| `scenesetrakubutton.c` | `0x021b4588`–`0x021b4864` | 16 | complete | descriptive |
| `scenesetrakubutton1.c` | `0x021b4864`–`0x021b4b68` | 16 | complete | descriptive |
| `scenesetrakucomplete.c` | `0x021b4b68`–`0x021b4cc8` | 9 | complete | descriptive |
| `scenesetrakuready.c` | `0x021b4cc8`–`0x021b5000` | 16 | complete | descriptive |
| `scenesetsearch.c` | `0x021b5000`–`0x021b536c` | 15 | complete | descriptive |
| `scenesetselectap.c` | `0x021b536c`–`0x021b5bb8` | 19 | complete | descriptive |
| `scenesetselectway.c` | `0x021b5bb8`–`0x021b6104` | 14 | complete | descriptive |
| `scenesettest.c` | `0x021b6104`–`0x021b63dc` | 15 | complete | descriptive |
| `scenesettestcomp.c` | `0x021b63dc`–`0x021b6588` | 9 | complete | descriptive |
| `scenesettestconfirm.c` | `0x021b6588`–`0x021b6728` | 9 | complete | descriptive |
| `scenesetusbcomplete.c` | `0x021b6728`–`0x021b688c` | 9 | complete | descriptive |
| `scenesetusbready.c` | `0x021b688c`–`0x021b6b00` | 12 | complete | descriptive |
| `scenesetusbready1.c` | `0x021b6b00`–`0x021b6f38` | 18 | complete | descriptive |
| `screen.c` | `0x021b6f38`–`0x021b70a0` | 9 | complete | descriptive |
| `scrollbar.c` | `0x021b70a0`–`0x021b74d4` | 16 | complete | descriptive |
| `search.c` | `0x021b74d4`–`0x021b77dc` | 8 | complete | descriptive |
| `setting.c` | `0x021b77dc`–`0x021b8050` | 29 | complete | descriptive |
| `sound.c` | `0x021b8050`–`0x021b8154` | 7 | complete | descriptive |
| `step.c` | `0x021b8154`–`0x021b8834` | 18 | complete | descriptive |
| `usbap.c` | `0x021b8834`–`0x021b8cf0` | 8 | complete | descriptive |
| `window.c` | `0x021b8cf0`–`0x021b93e8` | 15 | complete | descriptive |
| `dwc_mov_mbp.c` | `0x021b93e8`–`0x021b9bbc` | 19 | complete | descriptive |
| `dwc_mov_wh.c` | `0x021b9bbc`–`0x021ba768` | 45 | complete | descriptive |
| `dwc_moveid.c` | `0x021ba768`–`0x021bb18c` | 20 | complete | descriptive |
| `archive.c` | `0x021bb18c`–`0x021bb480` | 9 | complete | descriptive |
| `cell.c` | `0x021bb480`–`0x021bb8dc` | 11 | complete | descriptive |
| `cellinfo.c` | `0x021bb8dc`–`0x021bb9ac` | 5 | complete | descriptive |
| `deque.c` | `0x021bb9ac`–`0x021bba6c` | 5 | complete | descriptive |
| `effect.c` | `0x021bba6c`–`0x021bbc50` | 7 | complete | descriptive |
| `font.c` | `0x021bbc50`–`0x021bc1a8` | 15 | complete | descriptive |
| `foundation.c` | `0x021bc1a8`–`0x021bc1dc` | 3 | complete | descriptive |
| `graphics.c` | `0x021bc1dc`–`0x021bc468` | 4 | complete | descriptive |
| `heap.c` | `0x021bc468`–`0x021bc544` | 6 | complete | descriptive |
| `input.c` | `0x021bc544`–`0x021bcaac` | 15 | complete | descriptive |
| `interrupt.c` | `0x021bcaac`–`0x021bcb3c` | 3 | complete | descriptive |
| `list.c` | `0x021bcb3c`–`0x021bcbc8` | 6 | complete | descriptive |
| `obj.c` | `0x021bcbc8`–`0x021bccec` | 6 | complete | descriptive |
| `objvram.c` | `0x021bccec`–`0x021bcef8` | 3 | complete | descriptive |
| `str.c` | `0x021bcef8`–`0x021bcf38` | 2 | complete | descriptive |
| `sub.c` | `0x021bcf38`–`0x021bd0d4` | 5 | complete | descriptive |
| `task.c` | `0x021bd0d4`–`0x021bd2cc` | 10 | complete | descriptive |

### Overlay 184

1 of 1 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `ui_error_window_screen.c` | `0x0219f340`–`0x0219f4ac` | 1 | complete | descriptive |

### Overlay 185

395 of 395 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `easy_chat_input_data.c` | `0x0219ce80`–`0x0219d330` | 18 | complete | ROM's `pms_input_data.c`, string at `0x021a7460` |
| `easy_chat_input_view.c` | `0x0219d330`–`0x0219e7bc` | 67 | complete | ROM's `pms_input_view.c`, string at `0x021a7500` |
| `easy_chat_input_search.c` | `0x0219e7bc`–`0x0219ead4` | 11 | complete | ROM's `pmsi_search.c`, string at `0x021a7514` |
| `easy_chat_input_initial_data.c` | `0x0219ead4`–`0x0219eb70` | 9 | complete | descriptive |
| `easy_chat_input_view_category.c` | `0x0219eb70`–`0x0219f53c` | 31 | complete | ROM's `pmsiv_category.c`, string at `0x021a7524` |
| `easy_chat_input_view_edit.c` | `0x0219f53c`–`0x021a006c` | 32 | complete | ROM's `pmsiv_edit.c`, string at `0x021a7538` |
| `easy_chat_input_view_tool.c` | `0x021a006c`–`0x021a0270` | 9 | complete | descriptive |
| `easy_chat_input_view_menu.c` | `0x021a0270`–`0x021a0d64` | 41 | complete | ROM's `pmsiv_menu.c`, string at `0x021a7548` |
| `easy_chat_input.c` | `0x021a0d64`–`0x021a3124` | 96 | complete | ROM's `pms_input.c`, string at `0x021a7558` |
| `easy_chat_input_view_word_window.c` | `0x021a3124`–`0x021a3a14` | 23 | complete | ROM's `pmsiv_wordwin.c`, string at `0x021a7564` |
| `easy_chat_select.c` | `0x021a3a14`–`0x021a4ef0` | 44 | complete | descriptive |
| `easy_chat_select_graphic.c` | `0x021a4ef0`–`0x021a512c` | 14 | complete | ROM's `pms_select_graphic.c`, string at `0x021a7578` |

### Overlay 186

162 of 162 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `trainer_card.c` | `0x021a75a0`–`0x021a9f80` | 63 | complete | descriptive |
| `trainer_card_bmp.c` | `0x021a9f80`–`0x021aaf00` | 22 | complete | descriptive |
| `trainer_card_obj.c` | `0x021aaf00`–`0x021ab178` | 6 | complete | descriptive |
| `trainer_card_badge_view.c` | `0x021ab178`–`0x021acd20` | 71 | complete | ROM's `badge_view.c`, string at `0x021ada4c` |

### Overlay 187

37 of 37 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `medal_box_medal_info_beacon.c` | `0x021e8be0`–`0x021e8ec8` | 7 | complete | ROM's `medal_info_beacon.c`, string at `0x021ea078` |
| `medal_box_medal_info_viewer.c` | `0x021e8ec8`–`0x021e9f0c` | 30 | complete | ROM's `medal_info_viewer.c`, string at `0x021ea08c` |

### Overlay 189

497 of 497 functions are in source files. Embedded names without a file yet: `ncryption.c`.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `device_nhttp_wrapper.c` | `0x0219ce80`–`0x0219d410` | 25 | complete | ROM's `nhttp_rap.c`, string at `0x021acffc` |
| `device_nhttp_wrapper_evil_check.c` | `0x0219d410`–`0x0219d504` | 6 | complete | ROM's `nhttp_rap_evilcheck.c`, string at `0x021ad0ac` |
| `device_dpw_profile.c` | `0x0219d504`–`0x0219d550` | 1 | complete | descriptive |
| `nhttp_os.c` | `0x0219d550`–`0x0219d60c` | 8 | complete | descriptive |
| `nhttp_socket.c` | `0x0219d60c`–`0x0219d954` | 14 | complete | descriptive |
| `nhttp_stdlib.c` | `0x0219d954`–`0x0219dd94` | 16 | complete | descriptive |
| `nhttp_bgnend.c` | `0x0219dd94`–`0x0219df00` | 9 | complete | descriptive |
| `nhttp_control.c` | `0x0219df00`–`0x0219e0d8` | 6 | complete | descriptive |
| `nhttp_list.c` | `0x0219e0d8`–`0x0219e1f8` | 6 | complete | descriptive |
| `nhttp_recvbuf.c` | `0x0219e1f8`–`0x0219e538` | 9 | complete | descriptive |
| `nhttp_request.c` | `0x0219e538`–`0x0219ea14` | 8 | complete | descriptive |
| `nhttp_response.c` | `0x0219ea14`–`0x0219ec24` | 4 | complete | descriptive |
| `nhttp_thread.c` | `0x0219ec24`–`0x021a076c` | 30 | complete | descriptive |
| `d_nhttp.c` | `0x021a076c`–`0x021a0a38` | 15 | complete | descriptive |
| `d_nhttp_common.c` | `0x021a0a38`–`0x021a0e1c` | 35 | complete | descriptive |
| `d_nhttp_private.c` | `0x021a0e1c`–`0x021a1160` | 11 | complete | descriptive |
| `dwc_ghttp.c` | `0x021a1160`–`0x021a154c` | 15 | complete | descriptive |
| `ghttpBuffer.c` | `0x021a154c`–`0x021a1980` | 11 | complete | descriptive |
| `ghttpCallbacks.c` | `0x021a1980`–`0x021a1a44` | 3 | complete | descriptive |
| `ghttpCommon.c` | `0x021a1a44`–`0x021a1e0c` | 8 | complete | descriptive |
| `ghttpConnection.c` | `0x021a1e0c`–`0x021a23d8` | 10 | complete | descriptive |
| `ghttpEncryption.c` | `0x021a23d8`–`0x021a2c50` | 17 | complete | descriptive |
| `ghttpMain.c` | `0x021a2c50`–`0x021a3074` | 16 | complete | descriptive |
| `ghttpPost.c` | `0x021a3074`–`0x021a4114` | 21 | complete | descriptive |
| `ghttpProcess.c` | `0x021a4114`–`0x021a54b4` | 18 | complete | descriptive |
| `nd_api.c` | `0x021a54b4`–`0x021a59c4` | 13 | complete | descriptive |
| `nd.c` | `0x021a59c4`–`0x021a6c84` | 48 | complete | descriptive |
| `dpw_tr.c` | `0x021a6c84`–`0x021a8010` | 19 | complete | descriptive |
| `dpw_battle_tower.c` | `0x021a8010`–`0x021a893c` | 12 | complete | descriptive |
| `dwc_encsession.c` | `0x021a893c`–`0x021a90f0` | 16 | complete | descriptive |
| `crypt.c` | `0x021a90f0`–`0x021ac838` | 67 | complete | descriptive |

### Overlay 190

94 of 94 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `login.c` | `0x021b2f80`–`0x021b3a80` | 39 | complete | descriptive |
| `login_display.c` | `0x021b3a80`–`0x021b46cc` | 17 | complete | ROM's `wifilogin_disp.c`, string at `0x021b53b8` |
| `login_message.c` | `0x021b46cc`–`0x021b4da4` | 21 | complete | ROM's `wifilogin_message.c`, string at `0x021b53cc` |
| `login_logout.c` | `0x021b4da4`–`0x021b50a0` | 17 | complete | descriptive |

### Overlay 191

80 of 80 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_subway_wifi_battle_subway.c` | `0x021b5420`–`0x021b6fe0` | 74 | complete | descriptive |
| `battle_subway_wifi_battle_subway_graphic.c` | `0x021b6fe0`–`0x021b7168` | 6 | complete | ROM's `wifi_bsubway_graphic.c`, string at `0x021b734c` |

### Overlay 192

20 of 20 functions are in source files. Embedded names without a file yet: `pokemontrade_demo_common.c`.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokemon_trade_demo_common_irc.c` | `0x021b2f80`–`0x021b3938` | 18 | complete | descriptive |
| `pokemon_trade_irc_demo.c` | `0x021b3938`–`0x021b3f20` | 2 | complete | ROM's `pokemontrade_ircdemo.c`, string at `0x021b430c` |

### Overlay 193

71 of 71 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokemon_trade_demo_common.c` | `0x021b2f80`–`0x021b3858` | 20 | complete | ROM's `pokemontrade_demo_common.c`, string at `0x021b6d18` |
| `pokemon_trade_demo_up.c` | `0x021b3858`–`0x021b4234` | 4 | complete | ROM's `pokemontrade_demo_up.c`, string at `0x021b6d34` |
| `pokemon_trade_demo_down.c` | `0x021b4234`–`0x021b523c` | 20 | complete | ROM's `pokemontrade_demo_down.c`, string at `0x021b7004` |
| `pokemon_trade_demo_middle.c` | `0x021b523c`–`0x021b69d0` | 27 | complete | ROM's `pokemontrade_demo_middle.c`, string at `0x021b73cc` |

### Overlay 194

521 of 521 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokemon_trade_proc.c` | `0x021b76e0`–`0x021bbe14` | 179 | complete | ROM's `pokemontrade_proc.c`, string at `0x021c6eb0` |
| `pokemon_trade_negotiation.c` | `0x021bbe14`–`0x021be808` | 99 | complete | ROM's `pokemontrade_nego.c`, string at `0x021c6ee0` |
| `pokemon_trade_multi_cell_sprite.c` | `0x021be808`–`0x021bead8` | 11 | complete | ROM's `pokemontrade_mcss.c`, string at `0x021c6ef4` |
| `pokemon_trade_save.c` | `0x021bead8`–`0x021bfba4` | 32 | complete | ROM's `pokemontrade_save.c`, string at `0x021c6f08` |
| `pokemon_trade_message.c` | `0x021bfba4`–`0x021c1918` | 50 | complete | descriptive |
| `pokemon_trade_3d.c` | `0x021c1918`–`0x021c2a24` | 41 | complete | ROM's `pokemontrade_3d.c`, string at `0x021c6fc0` |
| `pokemon_trade_touch_bar.c` | `0x021c2a24`–`0x021c2b08` | 1 | complete | descriptive |
| `pokemon_trade_2d.c` | `0x021c2b08`–`0x021c6380` | 108 | complete | ROM's `pokemontrade_2d.c`, string at `0x021c7330` |

### Overlay 195

175 of 175 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `gts_negotiation_proc.c` | `0x021b2f80`–`0x021b4d24` | 67 | complete | descriptive |
| `gts_negotiation_display.c` | `0x021b4d24`–`0x021b66b8` | 61 | complete | ROM's `gtsnego_disp.c`, string at `0x021b7b90` |
| `gts_negotiation_message.c` | `0x021b66b8`–`0x021b7870` | 47 | complete | ROM's `gtsnego_message.c`, string at `0x021b7bb4` |

### Overlay 196

24 of 24 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `net_common_download.c` | `0x021b5420`–`0x021b5cec` | 24 | complete | string at `0x021b5d20` |

### Overlay 197

237 of 237 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `mystery_gift_mystery.c` | `0x021b5420`–`0x021b8348` | 57 | complete | ROM's `mystery.c`, string at `0x021be980` |
| `mystery_gift_mystery_graphic.c` | `0x021b8348`–`0x021b876c` | 23 | complete | ROM's `mystery_graphic.c`, string at `0x021be98c` |
| `mystery_gift_mystery_util.c` | `0x021b876c`–`0x021b99e0` | 56 | complete | ROM's `mystery_util.c`, string at `0x021be9a0` |
| `mystery_gift_mystery_album.c` | `0x021b99e0`–`0x021bd068` | 59 | complete | ROM's `mystery_album.c`, string at `0x021be9b0` |
| `mystery_gift_mystery_net.c` | `0x021bd068`–`0x021bdd34` | 40 | complete | ROM's `mystery_net.c`, string at `0x021be9c0` |
| `mystery_gift_mystery_check.c` | `0x021bdd34`–`0x021be2dc` | 2 | complete | descriptive |

### Overlay 198

35 of 35 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `comm_field.c` | `0x021b2f80`–`0x021b4444` | 35 | complete | descriptive |

### Overlay 199

256 of 256 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `game_sync_menu.c` | `0x021b2f80`–`0x021b4224` | 41 | complete | ROM's `gsync_menu.c`, string at `0x021b99e0` |
| `game_sync_message.c` | `0x021b4224`–`0x021b4870` | 17 | complete | ROM's `gsync_message.c`, string at `0x021b99f0` |
| `game_sync_download.c` | `0x021b4870`–`0x021b4b48` | 16 | complete | ROM's `gsync_download.c`, string at `0x021b9a00` |
| `game_sync_display.c` | `0x021b4b48`–`0x021b5bfc` | 36 | complete | ROM's `gsync_disp.c`, string at `0x021b9b40` |
| `game_sync_state.c` | `0x021b5bfc`–`0x021b8238` | 98 | complete | ROM's `gsync_state.c`, string at `0x021b9b50` |
| `game_sync_pdw_account_message.c` | `0x021b8238`–`0x021b88d0` | 13 | complete | ROM's `pdwacc_message.c`, string at `0x021b9b98` |
| `game_sync_pdw_account_display.c` | `0x021b88d0`–`0x021b8f4c` | 8 | complete | ROM's `pdwacc_disp.c`, string at `0x021b9bec` |
| `game_sync_pdw_account_state.c` | `0x021b8f4c`–`0x021b95ac` | 27 | complete | descriptive |

### Overlay 200

17 of 17 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `c_gear_help.c` | `0x021b2f80`–`0x021b382c` | 17 | complete | ROM's `cg_help.c`, string at `0x021b396c` |

### Overlay 201

97 of 97 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_recorder_gds_wrapper.c` | `0x021b5420`–`0x021b6104` | 24 | complete | ROM's `gds_rap.c`, string at `0x021b7ae0` |
| `battle_recorder_gds_wrapper_response.c` | `0x021b6104`–`0x021b631c` | 10 | complete | descriptive |
| `battle_recorder_overlay.c` | `0x021b631c`–`0x021b64e8` | 7 | complete | descriptive |
| `poke_net.c` | `0x021b64e8`–`0x021b7374` | 31 | complete | descriptive |
| `poke_net_gds.c` | `0x021b7374`–`0x021b7918` | 18 | complete | descriptive |
| `poke_net_ssl.c` | `0x021b7918`–`0x021b7a5c` | 7 | complete | descriptive |

### Overlay 203

170 of 170 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `2d_map_character.c` | `0x021a78c0`–`0x021a8180` | 61 | complete | ROM's `wifi_2dchar.c`, string at `0x021a9ae0` |
| `2d_map_map.c` | `0x021a8180`–`0x021a8260` | 8 | complete | ROM's `wf2dmap_map.c`, string at `0x021a9af0` |
| `2d_map_obj.c` | `0x021a8260`–`0x021a8d50` | 46 | complete | ROM's `wf2dmap_obj.c`, string at `0x021a9b00` |
| `2d_map_judge.c` | `0x021a8d50`–`0x021a8f70` | 12 | complete | descriptive |
| `2d_map_obj_draw.c` | `0x021a8f70`–`0x021a9374` | 25 | complete | ROM's `wf2dmap_objdraw.c`, string at `0x021a9b10` |
| `2d_map_scroll.c` | `0x021a9374`–`0x021a93d4` | 5 | complete | descriptive |
| `2d_map_screen_draw.c` | `0x021a93d4`–`0x021a98cc` | 9 | complete | ROM's `wf2dmap_scrdraw.c`, string at `0x021a9b24` |
| `2d_map_command_queue.c` | `0x021a98cc`–`0x021a9990` | 4 | complete | ROM's `wf2dmap_cmdq.c`, string at `0x021a9b38` |

### Overlay 204

170 of 170 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `note.c` | `0x021a9b60`–`0x021aded8` | 170 | complete | descriptive |

### Overlay 205

51 of 51 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `code_input.c` | `0x021b7380`–`0x021b7710` | 5 | complete | descriptive |
| `code_input_private.c` | `0x021b7710`–`0x021b85f8` | 21 | complete | descriptive |
| `code_input_display.c` | `0x021b85f8`–`0x021b93ec` | 25 | complete | descriptive |

### Overlay 207

164 of 164 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokemon_status_system.c` | `0x021b2f80`–`0x021b50b0` | 36 | complete | descriptive |
| `pokemon_status.c` | `0x021b50b0`–`0x021b5364` | 3 | complete | ROM's `p_status.c`, string at `0x021bb6ac` |
| `pokemon_status_sub.c` | `0x021b5364`–`0x021b6924` | 29 | complete | ROM's `p_sta_sub.c`, string at `0x021bb6b8` |
| `pokemon_status_info.c` | `0x021b6924`–`0x021b7644` | 12 | complete | ROM's `p_sta_info.c`, string at `0x021bb6c4` |
| `pokemon_status_ribbon.c` | `0x021b7644`–`0x021b8510` | 29 | complete | ROM's `p_sta_ribbon.c`, string at `0x021bb6d4` |
| `pokemon_status_skill.c` | `0x021b8510`–`0x021ba900` | 43 | complete | ROM's `p_sta_skill.c`, string at `0x021bb6e4` |
| `pokemon_status_oam.c` | `0x021ba900`–`0x021bad9c` | 10 | complete | ROM's `p_sta_oam.c`, string at `0x021bb6f4` |
| `pokemon_status_ribbon_data.c` | `0x021bad9c`–`0x021bae10` | 2 | complete | descriptive |

### Overlay 208

88 of 88 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `dress_up_fitting.c` | `0x021998c0`–`0x0219d88c` | 58 | complete | ROM's `dup_fitting.c`, string at `0x0219ddc0` |
| `dress_up_fitting_item.c` | `0x0219d88c`–`0x0219db98` | 30 | complete | ROM's `dup_fitting_item.c`, string at `0x0219ddd0` |

### Overlay 209

360 of 360 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `musical_shot_system.c` | `0x021ba140`–`0x021ba598` | 6 | complete | ROM's `musical_shot_sys.c`, string at `0x021c300c` |
| `musical_shot_photo.c` | `0x021ba598`–`0x021bad2c` | 10 | complete | ROM's `mus_shot_photo.c`, string at `0x021c3020` |
| `musical_shot_info.c` | `0x021bad2c`–`0x021bb368` | 11 | complete | ROM's `mus_shot_info.c`, string at `0x021c3034` |
| `musical_item_draw.c` | `0x021bb368`–`0x021bb9bc` | 32 | complete | ROM's `mus_item_draw.c`, string at `0x021c3044` |
| `musical_pokemon_draw.c` | `0x021bb9bc`–`0x021bbe50` | 24 | complete | ROM's `mus_poke_draw.c`, string at `0x021c3054` |
| `musical_multi_cell_sprite.c` | `0x021bbe50`–`0x021bd238` | 35 | complete | ROM's `musical_mcss.c`, string at `0x021c3064` |
| `musical_stage_obj.c` | `0x021bd238`–`0x021bd42c` | 10 | complete | ROM's `sta_act_obj.c`, string at `0x021c3074` |
| `musical_stage_light.c` | `0x021bd42c`–`0x021bd778` | 12 | complete | ROM's `sta_act_light.c`, string at `0x021c3084` |
| `musical_stage_bg.c` | `0x021bd778`–`0x021bd8f0` | 7 | complete | ROM's `sta_act_bg.c`, string at `0x021c30d0` |
| `musical_stage_pokemon.c` | `0x021bd8f0`–`0x021be9b0` | 36 | complete | ROM's `sta_act_poke.c`, string at `0x021c30e0` |
| `musical_stage_acting.c` | `0x021be9b0`–`0x021c0380` | 68 | complete | ROM's `sta_acting.c`, string at `0x021c30f0` |
| `musical_stage_effect.c` | `0x021c0380`–`0x021c051c` | 9 | complete | ROM's `sta_act_effect.c`, string at `0x021c3100` |
| `musical_stage_audience.c` | `0x021c051c`–`0x021c0ae0` | 15 | complete | ROM's `sta_act_audience.c`, string at `0x021c3114` |
| `musical_stage_button.c` | `0x021c0ae0`–`0x021c1024` | 6 | complete | ROM's `sta_act_button.c`, string at `0x021c3128` |
| `musical_stage_script.c` | `0x021c1024`–`0x021c134c` | 9 | complete | ROM's `sta_act_script.c`, string at `0x021c313c` |
| `musical_script_command.c` | `0x021c134c`–`0x021c2bec` | 70 | complete | ROM's `script_command.c`, string at `0x021c3150` |

### Overlay 210

20 of 20 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `musical_system.c` | `0x021eec80`–`0x021eef38` | 6 | complete | string at `0x021ef1a0` |
| `musical_item_data.c` | `0x021eef38`–`0x021ef188` | 14 | complete | ROM's `mus_item_data.c`, string at `0x021ef1b4` |

### Overlay 211

77 of 77 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `musical_comm_function.c` | `0x021ef1e0`–`0x021f0614` | 77 | complete | ROM's `mus_comm_func.c`, string at `0x021f06d0` |

### Overlay 213

7 of 7 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `select.c` | `0x021bb700`–`0x021bbb30` | 7 | complete | descriptive |

### Overlay 214

531 of 531 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `world_trade.c` | `0x021d3380`–`0x021d3f9c` | 36 | complete | ROM's `worldtrade.c`, string at `0x021e2a18` |
| `world_trade_box.c` | `0x021d3f9c`–`0x021d5c48` | 58 | complete | ROM's `worldtrade_box.c`, string at `0x021e2bc0` |
| `world_trade_demo.c` | `0x021d5c48`–`0x021d61dc` | 6 | complete | ROM's `worldtrade_demo.c`, string at `0x021e2bec` |
| `world_trade_deposit.c` | `0x021d61dc`–`0x021d77c8` | 59 | complete | ROM's `worldtrade_deposit.c`, string at `0x021e2ca0` |
| `world_trade_enter.c` | `0x021d77c8`–`0x021d8074` | 30 | complete | ROM's `worldtrade_enter.c`, string at `0x021e2d34` |
| `world_trade_input.c` | `0x021d8074`–`0x021daeb8` | 74 | complete | ROM's `worldtrade_input.c`, string at `0x021e2dd8` |
| `world_trade_my_pokemon.c` | `0x021daeb8`–`0x021dba8c` | 27 | complete | descriptive |
| `world_trade_partner.c` | `0x021dba8c`–`0x021dc784` | 29 | complete | descriptive |
| `world_trade_search.c` | `0x021dc784`–`0x021de3f8` | 61 | complete | ROM's `worldtrade_search.c`, string at `0x021e2f38` |
| `world_trade_status.c` | `0x021de3f8`–`0x021de510` | 3 | complete | ROM's `worldtrade_status.c`, string at `0x021e2f58` |
| `world_trade_sub_display.c` | `0x021de510`–`0x021dec14` | 17 | complete | ROM's `worldtrade_sublcd.c`, string at `0x021e2f6c` |
| `world_trade_title.c` | `0x021dec14`–`0x021dfa78` | 39 | complete | descriptive |
| `world_trade_upload.c` | `0x021dfa78`–`0x021e14e0` | 71 | complete | descriptive |
| `world_trade_adapter.c` | `0x021e14e0`–`0x021e1ab8` | 21 | complete | ROM's `worldtrade_adapter.c`, string at `0x021e308c` |

### Overlay 215

169 of 169 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `mail_tool.c` | `0x021a75a0`–`0x021a771c` | 6 | complete | ROM's `mailtool.c`, string at `0x021ab780` |
| `mail_system.c` | `0x021a771c`–`0x021a84e4` | 29 | complete | ROM's `mailsys.c`, string at `0x021ab78c` |
| `mail_view.c` | `0x021a84e4`–`0x021a8d68` | 16 | complete | ROM's `mailview.c`, string at `0x021ab798` |
| `mail_mailbox.c` | `0x021a8d68`–`0x021a8de4` | 3 | complete | descriptive |
| `mail_mailbox_main.c` | `0x021a8de4`–`0x021a9740` | 23 | complete | descriptive |
| `mail_mailbox_bmp.c` | `0x021a9740`–`0x021a9d90` | 15 | complete | descriptive |
| `mail_mailbox_obj.c` | `0x021a9d90`–`0x021aa188` | 17 | complete | descriptive |
| `mail_mailbox_sequence.c` | `0x021aa188`–`0x021aaefc` | 50 | complete | ROM's `mb_seq.c`, string at `0x021ab7a4` |
| `mail_mailbox_ui.c` | `0x021aaefc`–`0x021ab004` | 10 | complete | descriptive |

### Overlay 216

292 of 292 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `spin_trade.c` | `0x021bb700`–`0x021bb984` | 13 | complete | ROM's `guru2.c`, string at `0x021c1100` |
| `spin_trade_comm.c` | `0x021bb984`–`0x021bbc98` | 25 | complete | ROM's `guru2_comm.c`, string at `0x021c1108` |
| `spin_trade_receipt.c` | `0x021bbc98`–`0x021bd6a0` | 69 | complete | descriptive |
| `spin_trade_main.c` | `0x021bd6a0`–`0x021c08d0` | 185 | complete | ROM's `guru2_main.c`, string at `0x021c1158` |

### Overlay 253

46 of 46 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `xtransceiver_microphone_test.c` | `0x0217c940`–`0x0217d648` | 46 | complete | ROM's `mictest.c`, string at `0x0217d800` |

### Overlay 255

786 of 786 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `box.c` | `0x021bb700`–`0x021bb7e0` | 3 | complete | descriptive |
| `box_main.c` | `0x021bb7e0`–`0x021c28a8` | 163 | complete | ROM's `box2_main.c`, string at `0x021d9640` |
| `box_sequence.c` | `0x021c28a8`–`0x021cdf18` | 192 | complete | ROM's `box2_seq.c`, string at `0x021d964c` |
| `box_bmp.c` | `0x021cdf18`–`0x021cf3c0` | 58 | complete | descriptive |
| `box_obj.c` | `0x021cf3c0`–`0x021d23d8` | 130 | complete | descriptive |
| `box_ui.c` | `0x021d23d8`–`0x021d364c` | 71 | complete | ROM's `box2_ui.c`, string at `0x021d9658` |
| `box_bg_window_frame.c` | `0x021d364c`–`0x021d3b64` | 35 | complete | descriptive |
| `box_search.c` | `0x021d3b64`–`0x021d6d28` | 118 | complete | descriptive |
| `box_search_graphic.c` | `0x021d6d28`–`0x021d6f6c` | 16 | complete | string at `0x021d96c0` |

### Overlay 256

77 of 77 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `hall_of_fame_pc.c` | `0x021bb700`–`0x021bb758` | 3 | complete | descriptive |
| `hall_of_fame_pc_main.c` | `0x021bb758`–`0x021bbd10` | 17 | complete | descriptive |
| `hall_of_fame_pc_sequence.c` | `0x021bbd10`–`0x021bc714` | 21 | complete | descriptive |
| `hall_of_fame_pc_bmp.c` | `0x021bc714`–`0x021bce88` | 8 | complete | descriptive |
| `hall_of_fame_pc_obj.c` | `0x021bce88`–`0x021bd748` | 25 | complete | descriptive |
| `hall_of_fame_pc_ui.c` | `0x021bd748`–`0x021bd8e4` | 3 | complete | descriptive |

### Overlay 257

630 of 630 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `xtransceiver_camera_system.c` | `0x021998c0`–`0x0219a350` | 108 | complete | ROM's `camera_system.c`, string at `0x021b25a0` |
| `xtransceiver_ima_adpcm.c` | `0x0219a350`–`0x0219a550` | 8 | complete | descriptive |
| `xtransceiver_draw_system.c` | `0x0219a550`–`0x0219a850` | 12 | complete | ROM's `draw_system.c`, string at `0x021b25b0` |
| `comm_camera.c` | `0x0219a850`–`0x0219b5b8` | 29 | complete | ROM's `ctvt_camera.c`, string at `0x021b25c0` |
| `comm.c` | `0x0219b5b8`–`0x0219cd74` | 69 | complete | ROM's `ctvt_comm.c`, string at `0x021b25f8` |
| `comm_talk.c` | `0x0219cd74`–`0x0219ef4c` | 40 | complete | ROM's `ctvt_talk.c`, string at `0x021b2604` |
| `comm_microphone.c` | `0x0219ef4c`–`0x0219f234` | 24 | complete | ROM's `ctvt_mic.c`, string at `0x021b261c` |
| `comm_draw.c` | `0x0219f234`–`0x021a0ac4` | 15 | complete | ROM's `ctvt_draw.c`, string at `0x021b264c` |
| `comm_call.c` | `0x021a0ac4`–`0x021a22bc` | 16 | complete | ROM's `ctvt_call.c`, string at `0x021b2658` |
| `comm_game.c` | `0x021a22bc`–`0x021a7620` | 93 | complete | ROM's `ctvt_game.c`, string at `0x021b2674` |
| `comm_game_target.c` | `0x021a7620`–`0x021a78d0` | 6 | complete | descriptive |
| `comm_game_balloon.c` | `0x021a78d0`–`0x021a8090` | 12 | complete | ROM's `ctvt_game_balloon.c`, string at `0x021b2680` |
| `comm_game_camera.c` | `0x021a8090`–`0x021a9704` | 67 | complete | ROM's `ctvt_game_cam.c`, string at `0x021b2694` |
| `comm_game_camera_graphic.c` | `0x021a9704`–`0x021a98d4` | 8 | complete | ROM's `ctvt_game_cam_graphic.c`, string at `0x021b26a4` |
| `comm_system.c` | `0x021a98d4`–`0x021aafdc` | 75 | complete | ROM's `comm_tvt_sys.c`, string at `0x021b26c8` |
| `ssp_jpegdec.c` | `0x021aafdc`–`0x021ac664` | 12 | complete | descriptive |
| `ssp_exifdec.c` | `0x021ac664`–`0x021acc64` | 4 | complete | descriptive |
| `ssp_jpegenc.c` | `0x021acc64`–`0x021ae378` | 21 | complete | descriptive |
| `ssp_exifenc.c` | `0x021ae378`–`0x021af740` | 11 | complete | descriptive |

### Overlay 258

84 of 84 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `move_tutor_main.c` | `0x021998c0`–`0x0219b9a8` | 84 | complete | descriptive |

### Overlay 259

318 of 318 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `local_system.c` | `0x021998c0`–`0x02199b3c` | 11 | complete | ROM's `local_tvt_sys.c`, string at `0x021a0940` |
| `local_character.c` | `0x02199b3c`–`0x0219a8a4` | 32 | complete | ROM's `local_tvt_chara.c`, string at `0x021a0950` |
| `local_script_mode.c` | `0x0219a8a4`–`0x0219ac00` | 15 | complete | ROM's `local_tvt_scriptmode.c`, string at `0x021a0964` |
| `local_call_mode.c` | `0x0219ac00`–`0x0219b3f4` | 16 | complete | ROM's `local_tvt_callmode.c`, string at `0x021a097c` |
| `local_graphic.c` | `0x0219b3f4`–`0x0219b630` | 14 | complete | ROM's `local_tvt_graphic.c`, string at `0x021a0994` |
| `local_message.c` | `0x0219b630`–`0x0219be0c` | 29 | complete | ROM's `local_tvt_message.c`, string at `0x021a09a8` |
| `local_util.c` | `0x0219be0c`–`0x0219d558` | 51 | complete | ROM's `local_tvt_util.c`, string at `0x021a09bc` |
| `local_call_select.c` | `0x0219d558`–`0x0219e3f0` | 50 | complete | ROM's `local_tvt_callselect.c`, string at `0x021a09d0` |
| `local_call_data.c` | `0x0219e3f0`–`0x0219e70c` | 23 | complete | ROM's `local_tvt_calldata.c`, string at `0x021a09e8` |
| `local_person.c` | `0x0219e70c`–`0x0219e908` | 8 | complete | ROM's `local_tvt_person.c`, string at `0x021a0a00` |
| `local_person_support.c` | `0x0219e908`–`0x0219ee18` | 8 | complete | ROM's `local_tvt_person_support.c`, string at `0x021a0a14` |
| `local_person_mother.c` | `0x0219ee18`–`0x0219f04c` | 7 | complete | ROM's `local_tvt_person_mother.c`, string at `0x021a0a30` |
| `local_person_doctor.c` | `0x0219f04c`–`0x0219f63c` | 11 | complete | ROM's `local_tvt_person_doctor.c`, string at `0x021a0a4c` |
| `local_person_cheren.c` | `0x0219f63c`–`0x0219faac` | 9 | complete | ROM's `local_tvt_person_chelen.c`, string at `0x021a0a68` |
| `local_person_rival.c` | `0x0219faac`–`0x0219fcac` | 7 | complete | ROM's `local_tvt_person_rival.c`, string at `0x021a0a84` |
| `local_person_secret.c` | `0x0219fcac`–`0x021a039c` | 27 | complete | ROM's `local_tvt_person_secret.c`, string at `0x021a0aa0` |

### Overlay 260

376 of 376 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_match_link.c` | `0x021b2f80`–`0x021b3064` | 3 | complete | descriptive |
| `battle_match_link_random.c` | `0x021b3064`–`0x021b57dc` | 44 | complete | descriptive |
| `battle_match_link_competition.c` | `0x021b57dc`–`0x021b8cc8` | 46 | complete | descriptive |
| `battle_match_net.c` | `0x021b8cc8`–`0x021bc058` | 100 | complete | ROM's `wifibattlematch_net.c`, string at `0x021bff6c` |
| `battle_match_net_fields.c` | `0x021bc058`–`0x021bc218` | 5 | complete | descriptive |
| `sakeMain.c` | `0x021bc218`–`0x021bc478` | 16 | complete | descriptive |
| `sakeRequest.c` | `0x021bc478`–`0x021bc82c` | 8 | complete | descriptive |
| `sakeRequestModify.c` | `0x021bc82c`–`0x021bcc04` | 11 | complete | descriptive |
| `sakeRequestRead.c` | `0x021bcc04`–`0x021bd43c` | 25 | complete | descriptive |
| `dwc_sc.c` | `0x021bd43c`–`0x021bda1c` | 29 | complete | descriptive |
| `sciInterface.c` | `0x021bda1c`–`0x021bdbdc` | 7 | complete | descriptive |
| `sciMain.c` | `0x021bdbdc`–`0x021bde88` | 20 | complete | descriptive |
| `sciReport.c` | `0x021bde88`–`0x021be340` | 14 | complete | descriptive |
| `sciSerialize.c` | `0x021be340`–`0x021be474` | 4 | complete | descriptive |
| `sciWebServices.c` | `0x021be474`–`0x021beaa0` | 10 | complete | descriptive |
| `gdb.c` | `0x021beaa0`–`0x021bf63c` | 26 | complete | descriptive |
| `AuthService.c` | `0x021bf63c`–`0x021bfcd8` | 8 | complete | descriptive |

### Overlay 261

127 of 127 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_match_battle_championship_flow.c` | `0x02176b00`–`0x02177954` | 41 | complete | ROM's `battle_championship_flow.c`, string at `0x0217a868` |
| `battle_match_live_battle_match_flow.c` | `0x02177954`–`0x021795c8` | 36 | complete | ROM's `livebattlematch_flow.c`, string at `0x0217a884` |
| `battle_match_digital_card_check.c` | `0x021795c8`–`0x0217a27c` | 24 | complete | ROM's `digitalcardcheck.c`, string at `0x0217a8bc` |
| `battle_match_live_battle_match_irc.c` | `0x0217a27c`–`0x0217a7b4` | 26 | complete | ROM's `livebattlematch_irc.c`, string at `0x0217a8d4` |

### Overlay 262

90 of 90 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_match_graphic.c` | `0x021c2560`–`0x021c279c` | 14 | complete | ROM's `wifibattlematch_graphic.c`, string at `0x021c5fa0` |
| `battle_match_view.c` | `0x021c279c`–`0x021c568c` | 52 | complete | ROM's `wifibattlematch_view.c`, string at `0x021c5fbc` |
| `battle_match_util.c` | `0x021c568c`–`0x021c5cf8` | 24 | complete | ROM's `wifibattlematch_util.c`, string at `0x021c5fd4` |

### Overlay 263

14 of 14 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_match_sub_proc.c` | `0x021c2560`–`0x021c2c50` | 14 | complete | descriptive |

### Overlay 264

45 of 45 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `scripted_demo_main.c` | `0x021998c0`–`0x02199b40` | 16 | complete | ROM's `cdemo_main.c`, string at `0x0219a2c0` |
| `scripted_demo_control.c` | `0x02199b40`–`0x02199e9c` | 8 | complete | descriptive |
| `scripted_demo_script.c` | `0x02199e9c`–`0x0219a098` | 21 | complete | descriptive |

### Overlay 265

99 of 99 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `hall_of_fame_demo.c` | `0x021998c0`–`0x0219991c` | 3 | complete | descriptive |
| `hall_of_fame_main.c` | `0x0219991c`–`0x0219a1d4` | 44 | complete | descriptive |
| `hall_of_fame_sequence.c` | `0x0219a1d4`–`0x0219aadc` | 17 | complete | descriptive |
| `hall_of_fame_obj.c` | `0x0219aadc`–`0x0219b7d0` | 35 | complete | descriptive |

### Overlay 266

57 of 57 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `ending_staff_roll_main.c` | `0x0219ce80`–`0x0219e518` | 57 | complete | ROM's `staff_roll_main.c`, string at `0x0219e660` |

### Overlay 267

22 of 22 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `ending_the_end.c` | `0x0219ce80`–`0x0219d110` | 7 | complete | descriptive |
| `ending_the_end_graphic.c` | `0x0219d110`–`0x0219d46c` | 15 | complete | ROM's `the_end_graphic.c`, string at `0x0219d5c0` |

### Overlay 268

191 of 191 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_recorder_start_proc.c` | `0x021ba140`–`0x021ba4f8` | 7 | complete | descriptive |
| `battle_recorder_menu_proc.c` | `0x021ba4f8`–`0x021ba7a0` | 4 | complete | descriptive |
| `battle_recorder_record_proc.c` | `0x021ba7a0`–`0x021bc1e0` | 30 | complete | descriptive |
| `battle_recorder_battle_subway_proc.c` | `0x021bc1e0`–`0x021bd02c` | 18 | complete | descriptive |
| `battle_recorder_random_match_proc.c` | `0x021bd02c`–`0x021bd804` | 11 | complete | descriptive |
| `battle_recorder_battle_video_rank_proc.c` | `0x021bd804`–`0x021be790` | 20 | complete | descriptive |
| `battle_recorder_battle_video_search_proc.c` | `0x021be790`–`0x021bf37c` | 19 | complete | descriptive |
| `battle_recorder_code_input_proc.c` | `0x021bf37c`–`0x021bf540` | 3 | complete | descriptive |
| `battle_recorder_code_input.c` | `0x021bf540`–`0x021bf6b8` | 8 | complete | ROM's `br_codein.c`, string at `0x021c284c` |
| `battle_recorder_code_input_display.c` | `0x021bf6b8`–`0x021c004c` | 18 | complete | descriptive |
| `battle_recorder_code_input_private.c` | `0x021c004c`–`0x021c0afc` | 16 | complete | descriptive |
| `battle_recorder_battle_video_send_proc.c` | `0x021c0afc`–`0x021c0ea4` | 6 | complete | descriptive |
| `battle_recorder_battle_video_delete_proc.c` | `0x021c0ea4`–`0x021c13f8` | 11 | complete | descriptive |
| `battle_recorder_battle_video_save_proc.c` | `0x021c13f8`–`0x021c20e8` | 20 | complete | descriptive |

### Overlay 269

11 of 11 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_recorder_musical_send_proc.c` | `0x021ef1e0`–`0x021ef77c` | 11 | complete | descriptive |

### Overlay 270

27 of 27 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_recorder_musical_look_proc.c` | `0x021ef1e0`–`0x021efe00` | 27 | complete | descriptive |

### Overlay 271

293 of 293 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_recorder_core.c` | `0x021efe40`–`0x021f0770` | 30 | complete | descriptive |
| `battle_recorder_proc_system.c` | `0x021f0770`–`0x021f0a6c` | 11 | complete | ROM's `br_proc_sys.c`, string at `0x021f7b84` |
| `battle_recorder_button.c` | `0x021f0a6c`–`0x021f23b8` | 56 | complete | ROM's `br_btn.c`, string at `0x021f7c20` |
| `battle_recorder_button_data.c` | `0x021f23b8`–`0x021f266c` | 8 | complete | ROM's `br_btn_data.c`, string at `0x021f7cd8` |
| `battle_recorder_resource.c` | `0x021f266c`–`0x021f31b8` | 20 | complete | ROM's `br_res.c`, string at `0x021f7d50` |
| `battle_recorder_graphic.c` | `0x021f31b8`–`0x021f34a0` | 16 | complete | ROM's `br_graphic.c`, string at `0x021f7e10` |
| `battle_recorder_util.c` | `0x021f34a0`–`0x021f54d8` | 63 | complete | ROM's `br_util.c`, string at `0x021f7e20` |
| `battle_recorder_fade.c` | `0x021f54d8`–`0x021f5b68` | 17 | complete | ROM's `br_fade.c`, string at `0x021f7eb0` |
| `battle_recorder_sidebar.c` | `0x021f5b68`–`0x021f6224` | 18 | complete | ROM's `br_sidebar.c`, string at `0x021f7ebc` |
| `battle_recorder_net.c` | `0x021f6224`–`0x021f6a1c` | 37 | complete | ROM's `br_net.c`, string at `0x021f7ed4` |
| `battle_recorder_pokemon_search.c` | `0x021f6a1c`–`0x021f70a0` | 17 | complete | ROM's `br_pokesearch.c`, string at `0x021f7f08` |

### Overlay 272

12 of 12 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_recorder_main.c` | `0x021f7f80`–`0x021f82b8` | 12 | complete | ROM's `br_main.c`, string at `0x021f8320` |

### Overlay 273

28 of 28 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_recorder_tool.c` | `0x021e92a0`–`0x021ea074` | 28 | complete | ROM's `battle_rec_tool.c`, string at `0x021ea080` |

### Overlay 279

4 of 4 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `title_new_game.c` | `0x021e8be0`–`0x021e8c74` | 4 | complete | descriptive |

### Overlay 280

148 of 148 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `name_input.c` | `0x021d96e0`–`0x021dd28c` | 111 | complete | descriptive |
| `name_input_graphic.c` | `0x021dd28c`–`0x021dd4c8` | 14 | complete | ROM's `namein_graphic.c`, string at `0x021ddb84` |
| `name_input_data.c` | `0x021dd4c8`–`0x021dd8e4` | 23 | complete | ROM's `namein_data.c`, string at `0x021ddb98` |

### Overlay 281

6 of 6 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `name_input_profanity_words.c` | `0x021f59e0`–`0x021f5c00` | 6 | complete | ROM's `prof_word.c`, string at `0x021f5c20` |

### Overlay 284

151 of 151 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `evolution_demo.c` | `0x021e30e0`–`0x021e49b0` | 44 | complete | ROM's `shinka_demo.c`, string at `0x021e80a0` |
| `evolution_graphic.c` | `0x021e49b0`–`0x021e4dd0` | 23 | complete | ROM's `shinka_demo_graphic.c`, string at `0x021e80b0` |
| `evolution_view.c` | `0x021e4dd0`–`0x021e7824` | 56 | complete | ROM's `shinka_demo_view.c`, string at `0x021e80c8` |
| `evolution_effect.c` | `0x021e7824`–`0x021e7d9c` | 28 | complete | ROM's `shinka_demo_effect.c`, string at `0x021e80dc` |

### Overlay 285

9 of 9 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `select_app_tool.c` | `0x021f4260`–`0x021f4414` | 9 | complete | ROM's `b_app_tool.c`, string at `0x021f4420` |

### Overlay 286

99 of 99 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `select_bag_bmp.c` | `0x021f4440`–`0x021f4cc4` | 21 | complete | descriptive |
| `select_bag_item.c` | `0x021f4cc4`–`0x021f4f04` | 7 | complete | descriptive |
| `select_bag_anim.c` | `0x021f4f04`–`0x021f5354` | 5 | complete | descriptive |
| `select_bag_obj.c` | `0x021f5354`–`0x021f5b64` | 22 | complete | descriptive |
| `select_bag_main.c` | `0x021f5b64`–`0x021f6c10` | 34 | complete | ROM's `b_bag_main.c`, string at `0x021f7420` |
| `select_bag_ui.c` | `0x021f6c10`–`0x021f6d54` | 10 | complete | descriptive |

### Overlay 287

190 of 190 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `select_party_list_anim.c` | `0x021f4440`–`0x021f4f44` | 12 | complete | ROM's `b_plist_anm.c`, string at `0x021fb860` |
| `select_party_list_bmp.c` | `0x021f4f44`–`0x021f75dc` | 56 | complete | descriptive |
| `select_party_list_obj.c` | `0x021f75dc`–`0x021f8714` | 34 | complete | descriptive |
| `select_party_list_main.c` | `0x021f8714`–`0x021facd0` | 79 | complete | ROM's `b_plist_main.c`, string at `0x021fb870` |
| `select_party_list_cursor.c` | `0x021facd0`–`0x021fadac` | 9 | complete | descriptive |

### Overlay 288

74 of 74 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `select_scenario_main.c` | `0x021f4440`–`0x021f61a8` | 42 | complete | ROM's `b_scenario_main.c`, string at `0x021f7230` |
| `select_scenario_graphic.c` | `0x021f61a8`–`0x021f6db0` | 32 | complete | descriptive |

### Overlay 289

33 of 33 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `select_choice_main.c` | `0x021f4440`–`0x021f51a0` | 33 | complete | ROM's `b_choice_main.c`, string at `0x021f53fc` |

### Overlay 290

36 of 36 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_match_system.c` | `0x021fb880`–`0x021fcb4c` | 33 | complete | ROM's `wifibattlematch_sys.c`, string at `0x021fd048` |
| `battle_match_battle.c` | `0x021fcb4c`–`0x021fcf84` | 3 | complete | descriptive |

### Overlay 293

112 of 112 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `demo_3d_3d.c` | `0x021a1b20`–`0x021a1ea4` | 10 | complete | ROM's `demo3d.c`, string at `0x021ab360` |
| `demo_3d_graphic.c` | `0x021a1ea4`–`0x021a22b4` | 24 | complete | ROM's `demo3d_graphic.c`, string at `0x021ab36c` |
| `demo_3d_engine.c` | `0x021a22b4`–`0x021a298c` | 11 | complete | ROM's `demo3d_engine.c`, string at `0x021ab380` |
| `demo_3d_data.c` | `0x021a298c`–`0x021a2ba8` | 13 | complete | ROM's `demo3d_data.c`, string at `0x021ab390` |
| `demo_3d_capture.c` | `0x021a2ba8`–`0x021a2db8` | 7 | complete | descriptive |
| `demo_3d_command.c` | `0x021a2db8`–`0x021a39e4` | 36 | complete | descriptive |
| `demo_3d_command_system.c` | `0x021a39e4`–`0x021a3c00` | 7 | complete | ROM's `demo3d_cmdsys.c`, string at `0x021ab3f0` |
| `demo_3d_royal_unova_cruise.c` | `0x021a3c00`–`0x021a3d6c` | 4 | complete | ROM's `demo3d_exp_c_cruiser.c`, string at `0x021ab400` |

### Overlay 294

132 of 132 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `intro.c` | `0x021a1b20`–`0x021a1c50` | 3 | complete | descriptive |
| `intro_graphic.c` | `0x021a1c50`–`0x021a21ec` | 23 | complete | string at `0x021a4ba0` |
| `intro_command.c` | `0x021a21ec`–`0x021a305c` | 61 | complete | ROM's `intro_cmd.c`, string at `0x021a4c90` |
| `intro_script.c` | `0x021a305c`–`0x021a3068` | 1 | complete | descriptive |
| `intro_message.c` | `0x021a3068`–`0x021a355c` | 16 | complete | ROM's `intro_msg.c`, string at `0x021a4cd4` |
| `intro_multi_cell_sprite.c` | `0x021a355c`–`0x021a38a8` | 15 | complete | ROM's `intro_mcss.c`, string at `0x021a4ce0` |
| `intro_g3d.c` | `0x021a38a8`–`0x021a3bf8` | 9 | complete | string at `0x021a4cf0` |
| `intro_particle.c` | `0x021a3bf8`–`0x021a3cf4` | 4 | complete | string at `0x021a4d20` |

### Overlay 295

19 of 19 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `ending_game_clear_save.c` | `0x0219ce80`–`0x0219d460` | 13 | complete | descriptive |
| `ending_battle_lose_message.c` | `0x0219d460`–`0x0219d704` | 6 | complete | descriptive |

### Overlay 296

61 of 61 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokedex_info.c` | `0x0219d6e0`–`0x0219fa7c` | 61 | complete | ROM's `zukan_info.c`, string at `0x0219fba0` |

### Overlay 297

31 of 31 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokedex_registration.c` | `0x021f4260`–`0x021f4638` | 6 | complete | descriptive |
| `pokedex_registration_graphic.c` | `0x021f4638`–`0x021f487c` | 16 | complete | ROM's `zukan_toroku_graphic.c`, string at `0x021f4fa0` |
| `pokedex_nickname.c` | `0x021f487c`–`0x021f4e38` | 9 | complete | ROM's `zukan_nickname.c`, string at `0x021f4fb8` |

### Overlay 298

380 of 380 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokedex_detail_proc_system.c` | `0x0219fbc0`–`0x0219fcdc` | 7 | complete | ROM's `zukan_detail_procsys.c`, string at `0x021acde0` |
| `pokedex_detail_common.c` | `0x0219fcdc`–`0x021a03e8` | 39 | complete | ROM's `zukan_detail_common.c`, string at `0x021acdf8` |
| `pokedex_detail.c` | `0x021a03e8`–`0x021a0700` | 5 | complete | ROM's `zukan_detail.c`, string at `0x021ace10` |
| `pokedex_detail_graphic.c` | `0x021a0700`–`0x021a0ae0` | 23 | complete | ROM's `zukan_detail_graphic.c`, string at `0x021ace20` |
| `pokedex_detail_touch_bar_copy.c` | `0x021a0ae0`–`0x021a1268` | 39 | complete | ROM's `zknd_tbar.c`, string at `0x021ace38` |
| `pokedex_detail_touch_bar.c` | `0x021a1268`–`0x021a21f0` | 44 | complete | ROM's `zukan_detail_touchbar.c`, string at `0x021ace44` |
| `pokedex_detail_headbar.c` | `0x021a21f0`–`0x021a24e0` | 13 | complete | ROM's `zukan_detail_headbar.c`, string at `0x021ace5c` |
| `pokedex_detail_info.c` | `0x021a24e0`–`0x021a328c` | 20 | complete | descriptive |
| `pokedex_detail_map.c` | `0x021a328c`–`0x021a63d4` | 76 | complete | descriptive |
| `pokedex_detail_voice.c` | `0x021a63d4`–`0x021a79e0` | 39 | complete | ROM's `zukan_detail_voice.c`, string at `0x021ace88` |
| `pokedex_detail_form.c` | `0x021a79e0`–`0x021abf74` | 75 | complete | ROM's `zukan_detail_form.c`, string at `0x021acec4` |

### Overlay 299

94 of 94 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokedex_list.c` | `0x0219fbc0`–`0x0219fc14` | 3 | complete | descriptive |
| `pokedex_list_main.c` | `0x0219fc14`–`0x021a05dc` | 29 | complete | descriptive |
| `pokedex_list_sequence.c` | `0x021a05dc`–`0x021a0ec0` | 16 | complete | descriptive |
| `pokedex_list_bmp.c` | `0x021a0ec0`–`0x021a13f0` | 12 | complete | descriptive |
| `pokedex_list_obj.c` | `0x021a13f0`–`0x021a23a4` | 33 | complete | descriptive |
| `pokedex_list_ui.c` | `0x021a23a4`–`0x021a25c8` | 1 | complete | descriptive |

### Overlay 300

190 of 190 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokedex_search.c` | `0x0219fbc0`–`0x0219fc14` | 3 | complete | descriptive |
| `pokedex_search_main.c` | `0x0219fc14`–`0x021a08d0` | 46 | complete | ROM's `zknsearch_main.c`, string at `0x021a4800` |
| `pokedex_search_sequence.c` | `0x021a08d0`–`0x021a1ce8` | 41 | complete | descriptive |
| `pokedex_search_bmp.c` | `0x021a1ce8`–`0x021a26ac` | 25 | complete | descriptive |
| `pokedex_search_obj.c` | `0x021a26ac`–`0x021a382c` | 42 | complete | descriptive |
| `pokedex_search_ui.c` | `0x021a382c`–`0x021a3bb4` | 12 | complete | descriptive |
| `pokedex_search_list.c` | `0x021a3bb4`–`0x021a4094` | 21 | complete | descriptive |

### Overlay 301

19 of 19 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokedex_open.c` | `0x0219fbc0`–`0x021a023c` | 19 | complete | descriptive |

### Overlay 302

46 of 46 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokedex.c` | `0x021acee0`–`0x021ad624` | 19 | complete | ROM's `zukan.c`, string at `0x021ae5a0` |
| `pokedex_common.c` | `0x021ad624`–`0x021adecc` | 20 | complete | ROM's `zukan_common.c`, string at `0x021ae5a8` |
| `pokedex_search_engine.c` | `0x021adecc`–`0x021ae3dc` | 7 | complete | ROM's `zukan_search_engine.c`, string at `0x021ae5b8` |

### Overlay 303

114 of 114 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokedex_habitat.c` | `0x0219fbc0`–`0x021a1a80` | 56 | complete | descriptive |
| `pokedex_habitat_graphic.c` | `0x021a1a80`–`0x021a32d8` | 58 | complete | descriptive |

### Overlay 304

92 of 92 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokedex_area_list.c` | `0x0219fbc0`–`0x021a073c` | 34 | complete | descriptive |
| `pokedex_area_list_view.c` | `0x021a073c`–`0x021a1dac` | 58 | complete | descriptive |

### Overlay 305

82 of 82 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `comm_battle_demo.c` | `0x0219ce80`–`0x0219e39c` | 61 | complete | descriptive |
| `comm_battle_graphic.c` | `0x0219e39c`–`0x0219e74c` | 21 | complete | ROM's `comm_btl_demo_graphic.c`, string at `0x0219ec1c` |

### Overlay 306

73 of 73 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_recorder_record_select.c` | `0x0219ce80`–`0x0219e9a0` | 52 | complete | ROM's `btl_rec_sel.c`, string at `0x0219ef20` |
| `battle_recorder_record_select_graphic.c` | `0x0219e9a0`–`0x0219ed40` | 21 | complete | ROM's `btl_rec_sel_graphic.c`, string at `0x0219ef30` |

### Overlay 307

97 of 97 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `egg_demo.c` | `0x021ddbc0`–`0x021de730` | 38 | complete | descriptive |
| `egg_graphic.c` | `0x021de730`–`0x021dead0` | 21 | complete | ROM's `egg_demo_graphic.c`, string at `0x021df7e0` |
| `egg_view.c` | `0x021dead0`–`0x021df528` | 38 | complete | ROM's `egg_demo_view.c`, string at `0x021df7f4` |

### Overlay 308

79 of 79 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `beacon_detail.c` | `0x0219f960`–`0x021a055c` | 30 | complete | descriptive |
| `beacon_detail_graphic.c` | `0x021a055c`–`0x021a07d0` | 14 | complete | ROM's `beacon_detail_gra.c`, string at `0x021a1a60` |
| `beacon_detail_sub.c` | `0x021a07d0`–`0x021a17c0` | 35 | complete | descriptive |

### Overlay 309

87 of 87 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `funfest_mission_app.c` | `0x0219ce80`–`0x0219e938` | 34 | complete | descriptive |
| `funfest_mission_app_graphic.c` | `0x0219e938`–`0x0219ecd8` | 21 | complete | ROM's `fmission_app_gra.c`, string at `0x021a06f0` |
| `funfest_mission_app_draw.c` | `0x0219ecd8`–`0x0219fbc0` | 26 | complete | descriptive |
| `funfest_mission_log_accessor_app.c` | `0x0219fbc0`–`0x021a014c` | 6 | complete | ROM's `fmission_log_accessor_fapp.c`, string at `0x021a0720` |

### Overlay 310

734 of 734 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `research_radar.c` | `0x0219ce80`–`0x0219d3c0` | 23 | complete | descriptive |
| `research_radar_research_top.c` | `0x0219d3c0`–`0x0219e470` | 96 | complete | ROM's `research_top.c`, string at `0x021a77ec` |
| `research_radar_research_list.c` | `0x0219e470`–`0x021a0f60` | 186 | complete | ROM's `research_list.c`, string at `0x021a77fc` |
| `research_radar_research_graph.c` | `0x021a0f60`–`0x021a4394` | 204 | complete | ROM's `research_graph.c`, string at `0x021a780c` |
| `research_radar_research_common.c` | `0x021a4394`–`0x021a47dc` | 49 | complete | ROM's `research_common.c`, string at `0x021a7820` |
| `research_radar_research_list_recovery.c` | `0x021a47dc`–`0x021a4820` | 9 | complete | ROM's `research_list_recovery.c`, string at `0x021a7834` |
| `research_radar_queue.c` | `0x021a4820`–`0x021a490c` | 13 | complete | ROM's `queue.c`, string at `0x021a7850` |
| `research_radar_bg_font.c` | `0x021a490c`–`0x021a4ae0` | 7 | complete | ROM's `bg_font.c`, string at `0x021a7858` |
| `research_radar_circle_graph.c` | `0x021a4ae0`–`0x021a5a88` | 64 | complete | ROM's `circle_graph.c`, string at `0x021a7864` |
| `research_radar_arrow.c` | `0x021a5a88`–`0x021a605c` | 25 | complete | ROM's `arrow.c`, string at `0x021a7874` |
| `research_radar_research_data.c` | `0x021a605c`–`0x021a6100` | 6 | complete | descriptive |
| `research_radar_percentage.c` | `0x021a6100`–`0x021a63e0` | 24 | complete | ROM's `percentage.c`, string at `0x021a787c` |
| `research_radar_palette_anim.c` | `0x021a63e0`–`0x021a6848` | 28 | complete | ROM's `palette_anime.c`, string at `0x021a788c` |

### Overlay 311

70 of 70 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `unity_tower_floor_select.c` | `0x0219ce80`–`0x0219e088` | 53 | complete | ROM's `un_select.c`, string at `0x0219e988` |
| `unity_tower_floor_select_graphic.c` | `0x0219e088`–`0x0219e3f4` | 17 | complete | ROM's `un_select_graphic.c`, string at `0x0219e994` |

### Overlay 312

49 of 49 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `geonet.c` | `0x0217c940`–`0x0217eb9c` | 49 | complete | descriptive |

### Overlay 313

28 of 28 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `trial_house_award.c` | `0x0219ce80`–`0x0219d9a8` | 14 | complete | descriptive |
| `trial_house_award_graphic.c` | `0x0219d9a8`–`0x0219dbe4` | 14 | complete | ROM's `th_award_graphic.c`, string at `0x0219ddc0` |

### Overlay 314

33 of 33 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokedex_regional_pokedex_award.c` | `0x0219ce80`–`0x0219d6a4` | 16 | complete | ROM's `chihou_zukan_award.c`, string at `0x0219db80` |
| `pokedex_regional_pokedex_award_graphic.c` | `0x0219d6a4`–`0x0219da10` | 17 | complete | ROM's `chihou_zukan_award_graphic.c`, string at `0x0219db98` |

### Overlay 315

33 of 33 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokedex_national_pokedex_award.c` | `0x0219ce80`–`0x0219d73c` | 16 | complete | ROM's `zenkoku_zukan_award.c`, string at `0x0219dc40` |
| `pokedex_national_pokedex_award_graphic.c` | `0x0219d73c`–`0x0219daa8` | 17 | complete | ROM's `zenkoku_zukan_award_graphic.c`, string at `0x0219dc58` |

### Overlay 316

103 of 103 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokemon_select.c` | `0x0219ce80`–`0x0219f6d0` | 80 | complete | ROM's `psel.c`, string at `0x0219fe00` |
| `pokemon_select_graphic.c` | `0x0219f6d0`–`0x0219fa84` | 23 | complete | ROM's `psel_graphic.c`, string at `0x0219fe08` |

### Overlay 317

21 of 21 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `battle_subway_subway_map.c` | `0x0219ce80`–`0x0219d16c` | 6 | complete | descriptive |
| `battle_subway_subway_map_graphic.c` | `0x0219d16c`–`0x0219d4c8` | 15 | complete | ROM's `subway_map_graphic.c`, string at `0x0219d600` |

### Overlay 318

22 of 22 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `marine_tube_board.c` | `0x0219ce80`–`0x0219d16c` | 4 | complete | descriptive |
| `marine_tube_board_message.c` | `0x0219d16c`–`0x0219d324` | 6 | complete | descriptive |
| `marine_tube_board_graphic.c` | `0x0219d324`–`0x0219d550` | 12 | complete | string at `0x0219d640` |

### Overlay 319

115 of 115 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `manual.c` | `0x0219ce80`–`0x0219d1e0` | 4 | complete | descriptive |
| `manual_graphic.c` | `0x0219d1e0`–`0x0219d41c` | 14 | complete | string at `0x0219f8e0` |
| `manual_data.c` | `0x0219d41c`–`0x0219d62c` | 22 | complete | string at `0x0219f8f4` |
| `manual_common.c` | `0x0219d62c`–`0x0219d838` | 6 | complete | string at `0x0219f904` |
| `manual_touch_bar.c` | `0x0219d838`–`0x0219df70` | 21 | complete | ROM's `manual_touchbar.c`, string at `0x0219f914` |
| `manual_list.c` | `0x0219df70`–`0x0219ebc8` | 19 | complete | string at `0x0219f928` |
| `manual_top.c` | `0x0219ebc8`–`0x0219eff4` | 10 | complete | string at `0x0219f938` |
| `manual_category.c` | `0x0219eff4`–`0x0219f168` | 4 | complete | string at `0x0219f948` |
| `manual_title.c` | `0x0219f168`–`0x0219f388` | 4 | complete | string at `0x0219f95c` |
| `manual_explain.c` | `0x0219f388`–`0x0219f6f8` | 11 | complete | string at `0x0219f96c` |

### Overlay 320

66 of 66 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `world_tournament_list.c` | `0x0219ce80`–`0x0219eb70` | 50 | complete | descriptive |
| `world_tournament_list_graphic.c` | `0x0219eb70`–`0x0219edb4` | 16 | complete | ROM's `wbt_list_graphic.c`, string at `0x0219f140` |

### Overlay 321

51 of 51 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokestar_count.c` | `0x0219ce80`–`0x0219dc04` | 34 | complete | descriptive |
| `pokestar_count_graphic.c` | `0x0219dc04`–`0x0219de5c` | 17 | complete | ROM's `pkwd_count_graphic.c`, string at `0x0219e2a0` |

### Overlay 322

117 of 117 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokestar_book.c` | `0x0219ce80`–`0x021a02a8` | 101 | complete | descriptive |
| `pokestar_book_graphic.c` | `0x021a02a8`–`0x021a04fc` | 16 | complete | ROM's `pkwd_book_graphic.c`, string at `0x021a0c8c` |

### Overlay 323

77 of 77 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokestar_select_screen.c` | `0x0219ce80`–`0x0219e6cc` | 63 | complete | ROM's `pkwd_selectscreen.c`, string at `0x0219ee44` |
| `pokestar_select_screen_graphic.c` | `0x0219e6cc`–`0x0219e908` | 14 | complete | ROM's `pkwd_selectscreen_graphic.c`, string at `0x0219ee58` |

### Overlay 324

74 of 74 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokestar_briefing.c` | `0x0219ce80`–`0x0219efec` | 74 | complete | ROM's `pkwd_briefing.c`, string at `0x0219fc4c` |

### Overlay 325

81 of 81 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pokestar_record_monitor.c` | `0x0219ce80`–`0x0219f098` | 65 | complete | descriptive |
| `pokestar_record_monitor_graphic.c` | `0x0219f098`–`0x0219f2dc` | 16 | complete | ROM's `pkwd_record_monitor_graphic.c`, string at `0x0219f7d8` |

### Overlay 326

198 of 198 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `world_tournament_win_record.c` | `0x0219ce80`–`0x0219e234` | 47 | complete | descriptive |
| `world_tournament_win_record_graphic.c` | `0x0219e234`–`0x0219e478` | 16 | complete | ROM's `win_record_graphic.c`, string at `0x021a36c0` |
| `world_tournament_download.c` | `0x0219e478`–`0x021a0a84` | 34 | complete | descriptive |
| `world_tournament_download_util.c` | `0x021a0a84`–`0x021a24ac` | 66 | complete | descriptive |
| `world_tournament_download_save.c` | `0x021a24ac`–`0x021a2afc` | 19 | complete | ROM's `t_download_save.c`, string at `0x021a3748` |
| `world_tournament_download_graphic.c` | `0x021a2afc`–`0x021a2d40` | 16 | complete | ROM's `t_download_graphic.c`, string at `0x021a375c` |

### Overlay 327

60 of 60 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `world_tournament_download_system.c` | `0x021b5d80`–`0x021b60a4` | 15 | complete | ROM's `wbt_download_sys.c`, string at `0x021b7320` |
| `world_tournament_download_net_graphic.c` | `0x021b60a4`–`0x021b62f0` | 12 | complete | ROM's `wbt_download_net_graphic.c`, string at `0x021b7354` |
| `world_tournament_download_net_util.c` | `0x021b62f0`–`0x021b70d4` | 33 | complete | ROM's `wbt_download_net_util.c`, string at `0x021b7370` |

### Overlay 328

66 of 66 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `pass_power_app.c` | `0x0219ce80`–`0x0219e9d8` | 50 | complete | descriptive |
| `pass_power_app_graphic.c` | `0x0219e9d8`–`0x0219ec1c` | 16 | complete | ROM's `gpower_app_graphic.c`, string at `0x0219efa0` |

### Overlay 330

5 of 5 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `entree_forest_capture_event_return.c` | `0x0219ce80`–`0x0219d1b4` | 5 | complete | ROM's `event_pdc_return.c`, string at `0x0219d1e0` |

### Overlay 331

14 of 14 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `save_outside.c` | `0x021bea20`–`0x021beea4` | 14 | complete | string at `0x021beec0` |

### Overlay 332

384 of 384 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `unova_link_key_system_main.c` | `0x021beee0`–`0x021c0120` | 53 | complete | ROM's `key_system_main.c`, string at `0x021c92c0` |
| `unova_link_key_system_graphic.c` | `0x021c0120`–`0x021c054c` | 22 | complete | ROM's `key_system_graphic.c`, string at `0x021c92d8` |
| `unova_link_key_system_util.c` | `0x021c054c`–`0x021c1dd0` | 82 | complete | ROM's `key_system_util.c`, string at `0x021c92f0` |
| `unova_link_key_system_net.c` | `0x021c1dd0`–`0x021c2b18` | 35 | complete | ROM's `key_system_net.c`, string at `0x021c9394` |
| `unova_link_key_system_flow.c` | `0x021c2b18`–`0x021c45bc` | 48 | complete | descriptive |
| `unova_link_key_system_flow_sub.c` | `0x021c45bc`–`0x021c53dc` | 33 | complete | descriptive |
| `unova_link_data_convert_flow.c` | `0x021c53dc`–`0x021c6e14` | 38 | complete | ROM's `data_convert_flow.c`, string at `0x021c944c` |
| `unova_link_black_white_save_block.c` | `0x021c6e14`–`0x021c6e80` | 4 | complete | descriptive |
| `unova_link_black_white_save_convert.c` | `0x021c6e80`–`0x021c7028` | 3 | complete | ROM's `wb_save_convert.c`, string at `0x021c9468` |
| `unova_link_cygnus_flow.c` | `0x021c7028`–`0x021c8b34` | 66 | complete | ROM's `cygnus_flow.c`, string at `0x021c947c` |

### Overlay 338

6 of 6 functions are in source files.

| File | `.text` (Black 2) | Functions | Status | Name |
| --- | --- | --- | --- | --- |
| `irc_infrared_check.c` | `0x0217c940`–`0x0217cb10` | 6 | complete | descriptive |
