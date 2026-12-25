# unlinker_pc — Fastfile Unlinker for Call of Duty 4 and Call of Duty: World at War

Turns the fastfiles (`.ff`) of both games back into the raw files that `linker_pc` builds them from.

`linker_pc.exe` is the last step of the mod tools: it reads the zone source and the converted assets and packs them into one fastfile.
The mod tools have no way back. This program is that way back for the PC versions of Call of Duty 4: Modern Warfare and Call of Duty:
World at War. It writes the materials, images, models, animations, effects, sounds, menus, weapons, scripts, string tables and the
compiled map into the folders and formats of the mod tools, together with the zone source that links the same fastfile again.

It is a new program, not the reconstruction of an existing one. What it knows about the formats and the rules of the linker comes from
the byte-identical source of the two linkers: [linker_pc-cod4](https://github.com/7894752/linker_pc-cod4) and
[linker_pc-cod5](https://github.com/7894752/linker_pc-cod5).

This project is not affiliated with or endorsed by Activision, Treyarch, Infinity Ward, id Software, ZeniMax or Microsoft.
"Call of Duty" and "Quake" are trademarks of their respective owners and are used here only to describe what the code is.
No game data, no original binary and no Microsoft software is part of this repository. What you unlink stays the property of its
owners.

## Status

Every fastfile was unlinked and then linked again with `linker_pc`, built from the two repositories above. The new fastfile was
compared with the original one, asset by asset and field by field.

- All **225** fastfiles of the two games were read and written completely, and `linker_pc` made a new fastfile from each of them. These are
  Call of Duty 4 (version 1.7, and files of patch 1.6, the mod tools and the demo) and World at War (version 1.7 with all map packs).
- In **169** of them every asset is the same in every field, apart from values that the linker itself leaves undefined.
- The other 56 have all assets, too, and differ in a few known things that do not change the game, for example a mark on one technique set
  that only the released linker sets. All of them, with the reasons, are in [docs/KNOWN_DIFFERENCES.md](docs/KNOWN_DIFFERENCES.md).
- Community maps and mods work as well: 94 fastfiles of 75 maps and mods were tested in the same way. 66 of them came out the same, another
  18 differ only in the error messages that the linker saves in the fastfile.

These numbers are with the option `--exact`, see below.

A detail that the program cannot bring back is never hidden: every run writes a report about it.

## Requirements

- Windows. The program needs no other files and does not use the game while it runs.
- To build it: Visual Studio with the C++ tools for x86 and the CMake that comes with it. The program was made and tested with Visual Studio
  2026 (toolset 14.50); older versions need C++20 and were not tried. Nothing else is needed, zlib is included.

## Build

```bat
cmake -A Win32 -B out
cmake --build out --config Release
```

This makes `unlinker_cod4.exe` and `unlinker_cod5.exe`. They must be 32-bit programs, because the structures of a fastfile are read as
they are in the memory of the game.

## Binaries

This repository contains no executables. Build the two programs as described above.

## Use

```bat
unlinker_cod5 "C:\Program Files (x86)\Activision\Call of Duty - World at War\zone\english\mp_dome.ff" --out unlinked
```

| In the output folder | |
|---|---|
| `raw\` | the raw files, in the folders of the mod tools |
| `zone_source\` | the zone source of the fastfile and the lists that `linker_pc` needs for its `ignore` lines |
| `loss_report\<zone>.csv` | what could not be brought back, one line for each detail |
| `loss_report\<zone>_iwd_files.txt` | images and sounds that the fastfile only names, because they are in the `.iwd` files of the game |
| `loss_report\<zone>_linker_errors.txt` | the error messages that `linker_pc` saved in the fastfile when it was made |

- A map or mod uses assets of the basic fastfiles and has only their names. Unlink these fastfiles into the same folder first; the program
  prints which ones it misses. For a multiplayer map: `code_post_gfx_mp`, `common_mp` and their `localized_` versions.
  In a command prompt:

  ```bat
  cd /d "C:\Program Files (x86)\Activision\Call of Duty - World at War\zone\english"
  for %f in (code_post_gfx_mp localized_code_post_gfx_mp common_mp localized_common_mp mp_dome) do unlinker_cod5 %f.ff --out D:\unlinked --overwrite
  ```

  The map comes last and needs `--overwrite`: some files, mostly shaders, have the same name but other content in the basic fastfiles.
  Use another folder for every map that you want to link again.

- Files that already exist are kept. `--overwrite` replaces them.
- To link the fastfile again, copy `raw` and `zone_source` into a folder with the mod tools, best a separate one: the files have the same
  names as the ones of the mod tools.

| Option | |
|---|---|
| `--out <folder>` | output folder; without it `<zone name>` in the current folder |
| `--overwrite` | replace files that are already there with other content |
| `--assets a,b` | only these asset types, for example `--assets xmodel,xanim`; without a zone source |
| `--placeholders` | also write empty files for the images and sounds in the `.iwd` files, so that `linker_pc` runs without them; the pictures of lights get the pixels that the lightmap of the map has |
| `--exact` | restore also what only makes the new fastfile the same: the order of equal models in a World at War map (this needs two entities for most models), the numbers of its script strings (some entities that only have a name), and what `linker_pc` did not find when the fastfile was made: lines of the zone source, sounds and color corrections |
| `--list` | print the asset list of the fastfile |
| `--stats` | print sizes and the number of assets |
| `--no-dump` | write nothing |
| `--compare <a.ff> <b.ff>` | compare two fastfiles asset by asset and print the differences |

## What comes back

| Assets | Files |
|---|---|
| material, techset, image | `materials`, `techsets`, `techniques`, `statemaps`, compiled shaders in `shader_bin`, `images\*.iwi` when the pixels are in the fastfile |
| xmodel, xanim, physpreset, physconstraints, destructibledef, xmodelpieces | `xmodel`, `xmodelparts`, `xmodelsurfs`, `xanim`, the collision in `collmaps` and `phys_collmaps`, `physic`, `physconstraints`, `destructibledef`, `destructiblepiece`, `xmodelpieces` |
| fx, impactfx | `fx\*.efx`, which the effects editor opens, and the tables of the impact effects |
| sound, loaded sounds, curves, driver globals | `soundaliases\*.csv`, `sound\*.wav` and the settings in `soundaliases` |
| weapon | `weapons\sp` and `weapons\mp`, `accuracy`, flame tables of World at War |
| menu | `ui` and `ui_mp`, `.menu` files |
| map | `maps\*.d3dbsp` with geometry, collision, lightmaps, light grid, portals, path nodes, water and all entities; the entities also as text, sun and reflection settings |
| rawfile, stringtable, localize, font, light definition | scripts, settings and `.csv` tables as they are, the lists of characters in `aitype` and `character`, `localizedstrings\*.str`, `fonts`, `lights` |

## What a fastfile does not contain

- **The source of a map.** Brushes and patches of the editor, their texture alignment, groups, layers and prefabs are only in the `.map`
  file. You get the compiled map, which `linker_pc` turns into the same fastfile, but you cannot edit its geometry in Radiant.
- **Baked lights.** The lightmaps are complete, but the lights they were calculated from are not there.
- **Images and streamed sounds of the `.iwd` files.** The fastfile has only their names. The files are in the `main` folder of the game
  or the mod.
- **Source code of the shaders.** Only the compiled programs.
- **The source of the assets.** Models, animations and textures come back in the format of the converted raw files, not as files for a
  modelling program or the asset manager.
- **Texts that the linker does not keep:** comments, names of sound tables, macros in menus, file names of the detail levels of a model. The
  program chooses names for them.

The complete list is in [docs/NOT_IN_THE_FASTFILE.md](docs/NOT_IN_THE_FASTFILE.md).

## How it is tested

- Round trip: fastfile, raw files, `linker_pc`, fastfile. The comparison is part of the program (`--compare`) and follows every pointer of
  every asset.
- The raw files that come with the mod tools are compared with the unlinked ones, for example materials, technique files, effects and the
  three maps with a `.d3dbsp` file.
- Synthetic fastfiles for both games contain every asset type and the rare cases that no fastfile of the games has.
- Damaged fastfiles: the program must end with an error message or a result, never with a crash. 2,000 damaged files were tried with
  this version.

The tests need the games and private tools; the build needs only this repository.

## Repository layout

```
src/core/       the program: reading a fastfile, the zone source, the rules of the linker, comparison
src/cod4/       structures of Call of Duty 4 and the code that reads and compares them
src/cod5/       the same for World at War
src/dump/       one module for each kind of raw file, shared by both games
src/zlib/       zlib 1.1.4
tools/          gen_load.py, which writes the code in src/cod4/load and src/cod5/load from the source of linker_pc
docs/           what a fastfile does not contain, known differences
COPYING         GPLv3 with id Software's additional terms
CMakeLists.txt
THIRD_PARTY_NOTICES.md
```

## License

GPL-3.0-or-later with the additional terms id Software applied to its Wolfenstein source releases: see [COPYING](COPYING). The structures
of the games descend from code that id Software published under these terms. zlib is under its own terms: see
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Credits

- Written by Jane.
- Published by Rose.

Sources:

- The reconstructed `linker_pc` of both games, see above.
- id Software: Quake III Arena and the Return to Castle Wolfenstein and Wolfenstein: Enemy Territory source releases, the base of the
  engine family.
- Jean-loup Gailly and Mark Adler: zlib 1.1.4.
