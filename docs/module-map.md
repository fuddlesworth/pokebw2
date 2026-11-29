# Module map

Where each overlay's source files go. The overlay a file belongs to stays in its `delinks.txt` under `config/`; this
map is only the source layout. Overlays with a `/` split their files across more than one directory.

`src/` mirrors `include/`: a source's header is at the same path under `include/`, and every file's name starts with
its folder's name (`docs/code-organization.md`). Only `constants/`, `asm/` and the root headers (`types.h`,
`struct_decls.h`) have no sources of their own.

## app/ — application UI, one feature subdirectory each
- `bag/` — ov142
- `battle_recorder/` — ov201, ov268, ov269, ov270, ov271, ov272, ov273, ov306
- `box/` — ov255
- `c_gear/` — ov079, ov080, ov088, ov200
- `code_input/` — ov205
- `config/` — the trainer-card config panel
- `dowsing/` — ov086
- `drawing/` — the Drawing Board
- `dress_up_fitting/` — the musical's dress-up fitting
- `geonet/` — the Geonet
- `hall_of_fame_pc/` — ov256
- `mail/` — ov215
- `manual/` — ov319
- `marine_tube/` — the Marine Tube ride
- `multiboot_parent/` — the DS Download Play host of Unova Link's Memory Link (was `src/ov181`)
- `medal_box/` — ov145, ov187
- `monolith/` — ov143
- `move_tutor/` — ov258
- `mystery_gift/` — ov197
- `name_input/` — ov280, ov281
- `easy_chat/` — the Easy Chat phrase input and select
- `pokedex/` — ov296–ov304, ov313, ov314, ov315
- `party_list/` — ov165
- `pokemon_select/` — the generic Pokémon selection screen
- `pokemon_status/` — ov020, ov207
- `report/` — ov087 (the "report", i.e. the save-the-game screen)
- `research_radar/` — ov018, ov310
- `spin_trade/` — ov216
- `town_map/` — ov144
- `trainer_card/` — ov186
- `trial_house/` — the Trial House's results screen
- `ui/` — ov139, ov184
- `unity_tower/` — ov311 (the Unity Tower floor select)
- `unova_link/` — ov332 (the Key System and Memory Link, was `key_system/`)

## battle/ — the battle engine's core direct; its parts in subdirectories
- (direct) — ov166, ov167, ov169, ov171, ov172, ov213, ov285, ov286, ov287, ov288, ov289: the main loop, actions,
  conditions, events, the field, the Pokémon's parameters, the record, strings and tables, and the Pokéstar cut-in
- `server/` — the battle server, its commands and flow, the damage calculation and the handlers' work
- `client/` — the battle client, its adapter and the link between the two
- `facility/` — the battle facilities' events and tools
- `view/` — ov168's battle display (`view_core.c` and the screens, gauges, camera, stage and sprites)
- `entree_forest_capture/` — ov172's Entree Forest capture
- `ai/` — ov170
- `select/`, `handler/`, `record/` — the battle's pickers, the ability, item and move handlers, and record keeping

## communication/ — link and trade features
- (direct) — the communication entry menu, the communication player and the field's in-game trades
- `delivery/` — the beacon and infrared delivery
- `union/` — ov028, ov034, ov069, ov082
- `irc/` — ov174, ov175, ov176, ov177, ov178, ov179, ov180, ov338
- `gts/` — ov001, ov195
- `world_trade/` — ov004, ov214
- `pokemon_trade/` — ov016, ov192, ov193, ov194
- `xtransceiver/` — ov017, ov198, ov253, ov257, ov259: `comm/` (calls between players), `local/` (the scripted calls)
  and the camera, drawing and sound they share

## demo/ — intros, credits and cutscenes, one subdirectory each
- `intro/` — ov294
- `title/` — ov162, ov279 (title screen, start menu, delete-save, boot screens)
- `evolution/` — ov284
- `hall_of_fame/` — ov265
- `ending/` — ov266, ov267
- `demo_3d/` — ov293
- `scripted_demo/` — ov264
- `egg/` — ov307
- `comm_battle/` — ov305

## entralink/ — the Entralink, Entree Forest and Funfest Missions
- ov021, ov024, ov025, ov026, ov027, ov033, ov071, ov072, ov073, ov085, ov130, ov157, ov309
- `entree_forest/` — Entree Forest and its first warp
- `funfest/` — the festival's events, gimmicks and script commands
- `funfest_mission/` — the missions: their data, field side, view and app
- `hidden_hollow/` — the Hidden Hollows and their generation
- (direct) — the Entralink warp, the intrusion work, the Dream World postman, rival select, the survey's commands and
  the Unity Tower visitors

## field/ — the field system direct; commands and effects in subdirectories
- (direct) — the field's tasks and task manager, and its sound objects
- `actor/` — field actors (NPCs), the follower and the field-communication actors
- `beacon/` — the beacon view and beacon search
- `camera/` — the field camera and its scene areas
- `comm/` — the field multiplayer (other players' actors, WFBC)
- `effect/` — field-move and field visual effects (`fldeff_*`, `field_effect`, fades and transitions)
- `encounter/` — wild/trainer encounter spawning and the encounter cut-ins (`encounter_effect_*`, `battle_cutin_db`)
- `event/` — field events (`event_*`) and the field facilities (Day Care, Trial House, cruise, hidden items, forms)
- `gimmick/` — location gimmicks (gyms, bridges, frigates, the league)
- `map/` — the field map, chunks, matrix, props, symbols and zones
- `menu/` — the field menu, subscreen and message windows
- `pass_power/` — Pass Powers
- `player/` — the player character and its movement
- `rail/` — the rail/ledge movement system
- `join_avenue/` — the Join Avenue
- `script/` — the script VM and the general script commands
- `script_facility/` — the facility-specific script commands (Battle Subway, World Tournament, league, ruins)
- `weather/` — weather, lighting, fog and the lens flare

The overlays stay ov010–ov136, ov155, ov156, ov308, ov013, ov083, ov084, ov328 (field) and ov050–ov068 (facility
scripts) and ov146–ov154 (encounter cut-ins), split across the directories above.

## move_effect/ — the move-effect VM
- ov168's `move_effect/move_effect_battle_view_effect.c`, `move_effect/move_effect_battle_view_effect_vm.c`

## musical/ — the Pokémon Musical
- ov012's `musical/musical_event.c`, `musical/musical_dress_up_system.c`, `musical/musical_stage_system.c`, `musical/musical_program.c`
- ov209, ov210, ov211

## pokestar/ — Pokéstar Studios
- ov023, ov062, ov321, ov322, ov323, ov324, ov325

## system/ — ARM9 main's game code, by feature
- `game/` — the main loop and boot, the game system, data and events, the field event, VM, version, RTC, DSi,
  config, playtime and records
- `zone/` — zone and area data, spawns, weather, seasons and the field's status
- `player/` — the player's data: status, bag, mail, medals, Mystery Gift, Pass Powers, the survey and the traded and
  met players
- `battle/` — the Battle Box, battle setup, records and videos, and the Trial House's examinations
- `save_data/` — the save blocks, each with its header (`save_data_box.c`, `save_data_save_control.c`), and ov331's
  `save_data_outside.c`
- `ui/`, `sound/` (with `interactive_sound/`), `net/`, `easy_chat/`, `join_avenue/` — those features' shared code
- (direct) — the actor tool, the Funfest missions' and link festival's data, the Pokéstar record and the sine table

## tournament/ — the World Tournament and Battle Subway
- ov005, ov009, ov022, ov055, ov081, ov134, ov135, ov141, ov191, ov317, ov320, ov326, ov327
- ov033's `tournament/battle_subway/battle_subway_script.c`, `tournament/battle_subway/battle_subway_trainers.c`, and the World Tournament stadium files from `field/`
- `battle_subway/` and `world_tournament/` hold each facility's files

## wifi/ — wireless features and device drivers
- `battle_match/` — ov002, ov173, ov260, ov261, ov262, ov263, ov290, plus the Battle Championship and Live Battlematch
- `note/` — ov204
- `login/` — ov190
- `2d_map/` — ov203
- `game_sync/` — ov000, ov199
- `device/` — ov011, ov029, ov030, ov031, ov182, ov189
- `net/` — ov032, ov164, ov196
- (direct) — the Wi-Fi Club (`wifi/wifi_club.h`, `wifi/wifi_event_wifi_club.c`)

## gfl/, pml/ — libraries
- `gfl/` is the Game Freak library: `archive/`, `g3d/`, `graphics/`, `heap/`, `input/`, `net/`, `save/`, `task/` and
  `text/`, with its asserts, debug print, standard functions, math and RTC cache direct.
- `pml/` is the Pokémon library: the Pokémon's data, party, personal data, icons, graphics and voices, moves,
  evolution, trainers and regulations.

## Unclassified (81 empty overlays, no source yet)
ov006, ov007, ov019, ov037–ov049, ov138, ov158–ov161, ov163, ov183, ov188, ov202, ov206, ov212, ov217–ov252, ov254,
ov274–ov278, ov282, ov283, ov291, ov292, ov329, ov333–ov337, ov339–ov343
