# ITB Wildlife

Standalone animal-behaviour plugin for Skyrim Special Edition, part of the Instincts The Beastmaster project. No other mod is required: only the base game, its official add-ons and one Creation Club file (Survival Mode).

## Status
Release 0.1.13 (plugin; the DLL is the 0.1.11 one). New in 0.1.13: eight wolf pups, one with every other wolf pack of the open world (they follow a wolf of the pack; before there were only four pups, all in one den in the far north-east). Fixed in 0.1.12: the Fox Kit (35 placed in the world, such as Helgen) was invisible and born dead, because it had no skin of its own (the fox race's default skin is a wolf skin) and its health came out below zero; the young hare, pigeon and sewer rat had the same health fault (none is placed in the world, but the spawn rules can use them). Since 0.1.5: an in-game menu page, a warning about the console commands `coc` and `cow` (below), and a safer way to remove the spawn points' animals (they are hidden first and deleted later one at a time, only when the engine is done with them, which a crash with a "Sewer Rat" showed was needed). The menu was opened and its switches used in game, and `coc` / `cow` to several places (interior and exterior, such as Whiterun and Rorikstead) did not crash with the birds and the spawn points on, in one session. Tested in game in earlier releases: the ambient birds (20 minutes, including a dragon fight, no crash), a plain turkey now getting the Hunterborn / Wild Instincts plucking instead of a plain Search (about 65 animals now have a loot list of their own, which those mods look for), herds, wolf packs with pups, young variants, prey that flees, the stagger caps, fire fear, farm animals, snakes, peacocks and turkeys. Other mods that change the same animals or their spawns can conflict with it. Design rules: `SPEC.md`; birds: `BIRDS-SPEC.md`.

Plugin (`Plugin/ITB Wildlife.esp`; masters: the five official files plus one Creation Club file, Survival Mode):
- Animals, dragons, atronachs, spriggans, trolls and giants with their full behaviour: races, creatures, schedule packages, factions, spells and skins, and placed spawns. Every animal species has a smaller young variant that follows its mother; wolves hunt in packs with pups.
- Ambient birds (pigeons, doves, sparrows, robins, starlings, crows) as records plus the DLL's bird module: they perch, call and fly. Settings in `birds.json`.
- Undead variants only in vanilla dungeons; giants and dragons at vanilla spawn points.
- Stagger and knockdown never exceed vanilla; wolves, bears, sabre cats, horkers and dogs are at 5% of vanilla with no knockdown.
- About 1,300 meshes, textures and sounds under `meshes/itb`, `textures/itb` and `sound/fx/itb` (not in the repository because of size; list in `Docs/assets-list.txt`).

SKSE DLL (`DLL/`, CommonLibSSE-NG): `ITBWildlife.dll` re-applies the plugin's schedules, prey behaviour and stagger caps at game start, even if a later mod overwrites them, spawns animals at the points in `points.json`, makes animals flee from torches and fire, and runs the ambient birds. Settings: `DLL/dist/SKSE/Plugins/ITBWildlife/` (`rules.json`, `points.json`, `birds.json`). It needs SKSE64 and the Address Library for SKSE Plugins. There are two builds of the DLL, chosen in the installer: the current one for Skyrim SE/AE 1.6.1170 and newer (including 1.7.x), and an older one for Skyrim VR and 1.6.1130 and older (its VR build is untested in the headset). The DLL's source code is in `DLL/` and is also a separate download with each release (`ITBWildlife-<version>-source.zip`); its licence and third-party notices are beside the DLL (`ITBWildlife-LICENSE.txt`, `ITBWildlife-THIRD-PARTY.txt`).

Everything the DLL does is written to `ITBWildlife.log` in the SKSE log folder.

**Warning: `coc` and `cow` with the birds on.** Teleporting with the console commands `coc` (center on cell) or `cow` (center on world) while the ambient birds are on has crashed the game (SkyrimSE.exe+07964F2, the engine's movement code reading a bird that was freed with its cell). With the birds switched off the same command did not crash. Switch the birds off in the menu first (SKSE Menu Framework, page "ITB Wildlife" > Settings > "Birds on"), use the command, then switch them on again. Since 0.1.10 the DLL also parks every bird, and since 0.1.11 hides every animal of the spawn points, when the console opens. In the author's tests (one session, several `coc` and `cow` trips with the birds and the spawn points on) that did not crash; it is not proven for every case, so the warning stays. Walking, doors, fast travel and loading saves have not shown this crash.

**In-game menu** (needs the SKSE Menu Framework mod; without it nothing changes and the settings stay in the JSON files). Page "ITB Wildlife": Overview (version, status, the plugins whose animals ITB changes, the plugins that overwrite ITB's records) and Settings (birds on/off, park all birds now, spawn points on/off, fear of fire on/off). The choices are saved in `Data/SKSE/Plugins/ITBWildlife/user.json`. It is untested on Skyrim VR.

## Mechanics
**Spawn system** (`points.json`, DLL). 257 fixed spawn points in the worldspaces. A point spawns its creature (or a leveled list of creatures, resolved by the engine) only when the player is outdoors, closer than 4500 units and farther than 1800 units, so nothing appears in view. One spawn per point at a time; after one is gone the point waits 24, 36 or 72 game hours before the next. A point can be limited to day (06:00 to 20:00), to night, or to months of the year (snakes: months 4 to 9). The check runs every 5 seconds. Spawns are removed when the player is more than 9000 units away, or when their window closes and the player is at least 3000 units away. Spawn points stay away from towns and cities; farm animals and city birds are the exception.

**Daily routines and feeding** (schedule packages in the plugin). Each species has its own day: hunting, looking for food (raw meat, plants, insects, fish), grazing, resting, grouping up with the herd or pack, and wandering, each at set hours. Examples: red wolves hunt at 02:00 and look for meat at 03:00; deer graze at 10:00 and 17:00 and group up at 01:00 and 13:00; foxes hunt hares at 06:00 and small prey at 20:00; horkers fish at 08:00, 14:00 and 20:00. Seasonal mating packages: foxes in April, snow bears in June, black and brown bears in July, elk in November, deer in December. Fawns and calves find and follow their mother; wolf packs hunt together with pups.

**Fear of fire and light** (DLL). A held lit torch or lantern, or a fire, lightning or poison spell cast within about 1024 units, makes predators (wolves, bears, sabre cats, trolls, ice wraiths, spriggans, spiders) back off. They return to their normal behaviour once the light is gone. Each group can be switched off in the DLL's settings.

**Stagger caps** (DLL). Every attack's stagger and knockdown is capped at the vanilla value; wolves, bears, sabre cats, horkers and dogs are at 5% of vanilla with no knockdown. The DLL re-applies the caps at every game start.

**Ambient birds** (DLL, `birds.json`). The DLL scans up to 6000 units around the player for roofs, fences, rocks and tree canopies with ray casts, and every 3 seconds may spawn a bird on one (at most 10 at a time, 900 to 2600 units away, by day, never indoors). A bird hops to another perch every so often, flies off when the player comes closer than 450 units, and is retired when the player is more than 5000 units away. Each species calls at its own interval and the calls are heard in 3D up to 2000 units.

## Layout
- `Plugin/ITB Wildlife.esp`: built plugin.
- `Source/yaml/`: the plugin as Spriggit YAML (Spriggit 0.41, Skyrim SE).
- `DLL/`: DLL source (`src/`, `ng.cmake`, `LICENSE`), the legacy build (`plugin/`) and the built DLL with its rules in `DLL/dist/`.

## Credits
See `CREDITS.md`.
